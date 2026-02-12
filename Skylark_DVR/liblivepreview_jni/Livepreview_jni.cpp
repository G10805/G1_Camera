#include "Livepreview_jni.hpp"
#include <android/native_window_jni.h>
#include <android/log.h>
#include <jni.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <chrono>
#include <thread>
#include <sys/mman.h>
#include <mutex>
#include <sstream>
#include <com/visteon/dvraidl/ILivePreviewCallback.h>
#include <com/visteon/dvraidl/BnLivePreviewCallback.h>
#include <com/visteon/dvraidl/IVideoCallbackService.h>
#include <binder/IServiceManager.h>
//#include <binder/ParcelFileDescriptor.h>

// Custom logging macros
#define EOL_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "LivePreview_Renderer", __VA_ARGS__)
#define EOL_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "LivePreview_Renderer", __VA_ARGS__)

using namespace com::visteon::dvraidl;

// ==== Globals ====
constexpr int DST_WIDTH = 1920;
constexpr int DST_HEIGHT = 720;

ANativeWindow* gNativeWindow = nullptr;
std::thread renderThread;
std::mutex renderMutex;
bool rendering = false;
uint8_t rgbaResizedFrame[DST_WIDTH * DST_HEIGHT * 4];
android::sp<IVideoCallbackService> gService = nullptr; // Cached AIDL service

// ==== Rendering Loop ====
void renderFrame() {
    static int skipCount = 0;
    while (rendering) {
        {
            std::lock_guard<std::mutex> lock(renderMutex);
            if (!gNativeWindow || !rendering) {
                if (++skipCount % 10 == 0) {
                    EOL_LOGI("No native window or rendering stopped, skipping render");
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(33)); // 30 FPS
                continue;
            }

            ANativeWindow_Buffer buffer;
            if (ANativeWindow_lock(gNativeWindow, &buffer, nullptr) < 0) {
                if (++skipCount % 10 == 0) {
                    EOL_LOGE("Failed to lock native window");
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(33)); // 30 FPS
                continue;
            }

            uint8_t* dst = static_cast<uint8_t*>(buffer.bits);
            for (int y = 0; y < DST_HEIGHT; ++y) {
                memcpy(dst + y * buffer.stride * 4, rgbaResizedFrame + y * DST_WIDTH * 4, DST_WIDTH * 4);
            }

            static int frameCount = 0;
            EOL_LOGI("Frame number: %d", ++frameCount);

            ANativeWindow_unlockAndPost(gNativeWindow);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(33)); // 30 FPS
    }
    EOL_LOGI("Render thread stopped");
}

// ==== AIDL Frame Callback ====
class FrameCallback : public BnLivePreviewCallback {
public:
    android::binder::Status onLivePreviewFrameReceived(const ::android::os::ParcelFileDescriptor& fd, [[maybe_unused]] int width, [[maybe_unused]] int height, [[maybe_unused]] int64_t timestamp) override {
        if (!rendering) return android::binder::Status::ok();

        int fd_val = fd.get();
        char* RGBBuffer = static_cast<char*>(mmap(nullptr, DST_WIDTH * DST_HEIGHT * 3, PROT_READ | PROT_WRITE, MAP_SHARED, fd_val, 0));
        if (RGBBuffer == MAP_FAILED) {
            EOL_LOGE("mmap failed for FD: %d", fd_val);
            return android::binder::Status::ok();
        }

        std::lock_guard<std::mutex> lock(renderMutex);
        // Convert BGR888 to RGBA8888
        for (int i = 0; i < DST_WIDTH * DST_HEIGHT; i++) {
            rgbaResizedFrame[i*4 + 0] = RGBBuffer[i*3 + 2]; // R
            rgbaResizedFrame[i*4 + 1] = RGBBuffer[i*3 + 1]; // G
            rgbaResizedFrame[i*4 + 2] = RGBBuffer[i*3 + 0]; // B
            rgbaResizedFrame[i*4 + 3] = 255;               // A
        }
        munmap(RGBBuffer, DST_WIDTH * DST_HEIGHT * 3);
        static int frameCount = 0;
        std::ostringstream oss;
        oss << std::this_thread::get_id();
        EOL_LOGI("Rendered live preview frame, FD: %d, Frame: %d, Thread: %s", fd_val, ++frameCount, oss.str().c_str());
        return android::binder::Status::ok();
    }
    
//will use it later by adding JNI interface for this, its just for setting value when liveprevie toggle button active.
    android::binder::Status setLivePreview(bool enable) override {
        std::lock_guard<std::mutex> lock(renderMutex);
        rendering = enable;
        EOL_LOGI("Live preview %s", enable ? "enabled" : "disabled");
        if (enable && !renderThread.joinable()) {
            renderThread = std::thread(renderFrame);
            pthread_setname_np(renderThread.native_handle(), "renderThread");
            EOL_LOGI("Render thread started");
        } else if (!enable && renderThread.joinable()) {
            renderThread.join();
            EOL_LOGI("Render thread joined");
        }
        return android::binder::Status::ok();
    }

    android::IBinder* onAsBinder() override {
        return BnLivePreviewCallback::onAsBinder();
    }
};

// ==== JNI Entrypoints ====
extern "C"
JNIEXPORT void JNICALL
Java_com_visteon_dvr_LivePreview_nativeSetSurface(JNIEnv* env, jobject, jobject surface, jint width, jint height) {
    EOL_LOGI("nativeSetSurface called with surface size: %d x %d", width, height);

    // Stop existing render thread
    {
       // std::lock_guard<std::mutex> lock(renderMutex);
          std::unique_lock<std::mutex> lock(renderMutex);
        if (renderThread.joinable()) {
            rendering = false;
            lock.unlock();
            renderThread.join();
            EOL_LOGI("Render thread stopped before setting new surface");
            lock.lock();
        }
    }

    // Register new AIDL callback
    android::sp<FrameCallback> callback = nullptr;
    {
        std::lock_guard<std::mutex> lock(renderMutex);
        callback = new FrameCallback();
        
            android::String16 instance("VideoCallbackService");
            android::sp<android::IServiceManager> sm = android::defaultServiceManager();
            android::sp<android::IBinder> binder = sm->getService(instance);
            if (binder == nullptr) {
                EOL_LOGE("Failed to get VideoCallbackService");
                return;
            }
            gService = IVideoCallbackService::asInterface(binder);
            if (gService == nullptr) {
                EOL_LOGE("Failed to get IVideoCallbackService interface");
                return;
            }
        
        gService->registerLivePreviewListener(callback);
        EOL_LOGI("Live preview callback registered");
    }

    // Handle surface
    {
        std::lock_guard<std::mutex> lock(renderMutex);
        if (surface != nullptr) {
            if (gNativeWindow) {
                ANativeWindow_release(gNativeWindow);
                gNativeWindow = nullptr;
            }
            gNativeWindow = ANativeWindow_fromSurface(env, surface);
            ANativeWindow_setBuffersGeometry(gNativeWindow, width, height, WINDOW_FORMAT_RGBA_8888);
            EOL_LOGI("Surface set");
            // Enable rendering
            rendering = true;
            renderThread = std::thread(renderFrame);
            pthread_setname_np(renderThread.native_handle(), "renderThread");
            EOL_LOGI("Render thread started");
        }
    }
}


// This should take care of cleanup whenever close of livepreview triggered
extern "C"
JNIEXPORT void JNICALL
Java_com_visteon_dvr_LivePreview_nativeReleaseLivePreview(JNIEnv* /* env */, jobject) {
   // std::lock_guard<std::mutex> lock(renderMutex);
    std::unique_lock<std::mutex> lock(renderMutex);
    if (gNativeWindow) {
        ANativeWindow_release(gNativeWindow);
        gNativeWindow = nullptr;
        EOL_LOGI("Surface released");
    }
    rendering = false;
    if (renderThread.joinable()) {
        lock.unlock();
        renderThread.join();
        lock.lock();
        EOL_LOGI("Render thread joined");
    }
    if (gService) {
        gService->unregisterLivePreviewListener();
        EOL_LOGI("Live preview callback unregistered");
    }
}
