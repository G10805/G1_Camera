#include "DVR.h"
#include <unistd.h>
#include <iostream>
#include <vector>
#include <binder/Status.h>
#include <android/log.h>
#include <string>
#include <sstream>
#include <pthread.h>
#include "MdpConverter.h"
#include <DVRMetaDataClient.hpp>
#include <DVREmbMetaDataClient.hpp>

// Namespace alias
namespace cpp_aidl = com::visteon::dvraidl;

// Including the C header with extern "C" for correct linkage
extern "C" {
#include "mtk_venc_test.h"
#include "ut_v4l2.h"
}

#define WIDTH   2560
#define HEIGHT  1920
#define RESIZE_WIDTH    1920
#define RESIZE_HEIGHT   720
#define FRAME_SIZE      4.2 * 1024 * 1024

#define DEBUG_OFF         0
#define DUMP_FRAME_NUMBER 10
#define USLEEP_COUNTER    30000
#define TAG "DVR_CORE"

#define ALOG(level, tag, ...) __android_log_print(level, tag, __VA_ARGS__)

DVR::DVR() : latestFrameFd(-1), running(false), mCallback(nullptr), mLivePreviewCallback(nullptr), mLivePreviewEnabled(false) {
    ALOG(ANDROID_LOG_INFO, TAG, "DVR constructed");
}

DVR::~DVR() {
    stop(); // Ensure threads are stopped when object is destroyed
}

void DVR::init() {
    ALOG(ANDROID_LOG_INFO, TAG, "DVR initialization (MDP, encoder, etc.)");
}

void DVR::start() {
    if (!running) {
        running = true;
        workerThread = std::thread(&DVR::processFrames, this);
        pthread_setname_np(workerThread.native_handle(), "dvrprocess");
        senderThread = std::thread(&DVR::sendFrames, this);
        pthread_setname_np(senderThread.native_handle(), "dvrsendframe");
        ALOG(ANDROID_LOG_INFO, TAG, "DVR threads started");
    }
}

void DVR::stop() {
    if (running) {
        running = false;
        if (workerThread.joinable()) {
            workerThread.join();
            ALOG(ANDROID_LOG_INFO, TAG, "Worker thread stopped");
        }
        if (senderThread.joinable()) {
            senderThread.join();
            ALOG(ANDROID_LOG_INFO, TAG, "Sender thread stopped");
        }

       //stop and cleanup encoding stuff as S2R mode may not execute if encoder is busy.
        int ret;
        ret = mtk_deinit_test();
        if (ret != 0) {
            ALOG(ANDROID_LOG_ERROR, TAG, "Failed to deinitialize encoder: %d", ret);
        } else {
            ALOG(ANDROID_LOG_INFO, TAG, "Encoder stopped successfully");
        }

        latestFrameFd = -1; // Reset FD

    }
}

void DVR::deliverFrameToDVR(int buf_fd) {
    latestFrameFd = buf_fd;
    ALOG(ANDROID_LOG_INFO, TAG, "Received frame FD: %d", buf_fd);
}

android::binder::Status DVR::registerVideoFrameListener(const android::sp<cpp_aidl::IVideoCallback>& callback) {
    ALOG(ANDROID_LOG_INFO, TAG, "Registering video frame listener");
    mCallback = callback;
    return android::binder::Status::ok();
}

android::binder::Status DVR::unregisterVideoFrameListener() {
    ALOG(ANDROID_LOG_INFO, TAG, "Unregistering video frame listener");
    mCallback = nullptr;
    return android::binder::Status::ok();
}

android::binder::Status DVR::registerLivePreviewListener(const android::sp<cpp_aidl::ILivePreviewCallback>& callback) {
    ALOG(ANDROID_LOG_INFO, TAG, "Registering live preview listener");
    mLivePreviewCallback = callback;
    return android::binder::Status::ok();
}

android::binder::Status DVR::unregisterLivePreviewListener() {
    ALOG(ANDROID_LOG_INFO, TAG, "Unregistering live preview listener");
    mLivePreviewCallback = nullptr;
    mLivePreviewEnabled = false;
    return android::binder::Status::ok();
}

void DVR::processFrames() {
    // Initialize MDP converter
    MdpConverter* mdpConverter = MdpConverter::getInstance(WIDTH, HEIGHT);
    auto client = std::make_shared<DVRMetaDataClient>();
    auto clientEmb = std::make_shared<DVREmbMetaDataClient>();

    outDataBuf = (unsigned char *)malloc(FRAME_SIZE);
        if (outDataBuf == nullptr) {
           ALOG(ANDROID_LOG_INFO, TAG, "Memory allocation failed\n");
        }

    static int FrameCount = 0;

   // Buffer for encoded H.265 output
    const size_t MAX_ENCODED_SIZE = 256 * 1024; // 256KB, for safer side as if all goes blue
    unsigned char* outBuf = new unsigned char[MAX_ENCODED_SIZE]();

    while (running) {
    //will go through the set of executaions only if any of the callback either Livepreview or Recording is active	    
      if ((latestFrameFd != -1) && ((mCallback != nullptr) || (mLivePreviewCallback != nullptr) )) {
            ALOG(ANDROID_LOG_DEBUG, TAG, "Processing frame FD: %d", latestFrameFd.load());

            // Resize using MDP
            mdpConverter->resizeBGR888(RESIZE_WIDTH, RESIZE_HEIGHT);
            FrameCount++;
            ALOG(ANDROID_LOG_DEBUG, TAG, "Frame No: %d", FrameCount);

            if (FrameCount == DUMP_FRAME_NUMBER) {
                utilWriteRGB("/data/resize_image_1.rgb", (uint8_t*)mdpConverter->resizeBuf(), RESIZE_WIDTH, RESIZE_HEIGHT);
            }
            ALOG(ANDROID_LOG_DEBUG, TAG, "Frame resized successfully!");

       //if Livepreview callbacks are present send the resized FDs to callback api from different process.
	    
	if ( mLivePreviewCallback != nullptr) {
                int resizeFd = mdpConverter->resize_fd;
		android::base::unique_fd fd(dup(resizeFd));
                ::android::os::ParcelFileDescriptor pfd(std::move(fd));
                mLivePreviewCallback->onLivePreviewFrameReceived(pfd, RESIZE_WIDTH, RESIZE_HEIGHT, 0);
                ALOG(ANDROID_LOG_DEBUG, TAG, "Sent live preview FD: %d", resizeFd);
            }
            
	    // Get input buffer from MDP
	    if((mCallback != nullptr)){
            unsigned char* inBuf = (unsigned char*)mdpConverter->resizeBuf();
            if (!inBuf) {
                ALOG(ANDROID_LOG_ERROR, TAG, "Failed to get input buffer from MDP");
                usleep(2000);
                continue;
            }
//Vhal data embedded
	        memset(outDataBuf, 0, FRAME_SIZE);
		std::string metaData="";
		if (client != nullptr)
                        metaData = client->getMetaData();
		if (clientEmb != nullptr)
                        clientEmb->put_text_onFrame_wrapper(inBuf, outDataBuf,metaData);

            // Encode using mtk_v4l2_venc_test
            int status = mtk_v4l2_venc_test(outDataBuf);
            ALOG(ANDROID_LOG_DEBUG, TAG, "Encoder returned status: %d", status);
            if (status != 0) {
                ALOG(ANDROID_LOG_ERROR, TAG, "Encoding failed: status=%d", status);
            }

            // Retrieve encoded buffer and size
            size_t encodedSize = 0;
            ut_send_buf(outBuf, &encodedSize);
            if (encodedSize == 0 || encodedSize > MAX_ENCODED_SIZE) {
                ALOG(ANDROID_LOG_ERROR, TAG, "Invalid encoded size: %zu", encodedSize);
            }

          // Debug: Print first 10 bytes of encoded data (need to remove it later)
#if DEBUG_OFF
            std::stringstream byteStream;
            for (size_t i = 0; i < std::min(encodedSize, size_t(10)); ++i) {
                char buf[8];
                snprintf(buf, sizeof(buf), "%02x ", outBuf[i]);
                byteStream << buf;
            }
            ALOG(ANDROID_LOG_DEBUG, TAG, "Post-encoding: First 10 bytes of outBuf: %s", byteStream.str().c_str());
#endif

            // Log the size
            ALOG(ANDROID_LOG_DEBUG, TAG, "Encoded H.265 frame size: %zu bytes", encodedSize);

            // Queue the encoded H.265 frame
            std::vector<uint8_t> h265Frame(outBuf, outBuf + encodedSize);
            ALOG(ANDROID_LOG_DEBUG, TAG, "Queueing H.265 frame %d (%zu bytes)", FrameCount, h265Frame.size());
            {
                std::lock_guard<std::mutex> lock(queueMutex);
                frameQueue.push(h265Frame);
            }

#if DEBUG_OFF
            FILE* fp = fopen("/data/output.h265", "ab");
            if (fp == nullptr) {
                ALOG(ANDROID_LOG_ERROR, TAG, "Failed to open /data/output.h265 for appending");
            } else {
                size_t written = fwrite(h265Frame.data(), 1, h265Frame.size(), fp);
                if (written != h265Frame.size()) {
                    ALOG(ANDROID_LOG_ERROR, TAG, "Failed to write frame to /data/output.h265, wrote %zu of %zu bytes", written, h265Frame.size());
                } else {
                    ALOG(ANDROID_LOG_DEBUG, TAG, "Appended frame %d (%zu bytes) to /data/output.h265", FrameCount, written);
                }
                fclose(fp);
            }
#endif
	  } 
            latestFrameFd = -1; // Reset after queuing
            memset(outBuf, 0, MAX_ENCODED_SIZE); // Clear for next frame

	} else {
		 usleep(3000); // 3ms delay when no frames available
        }
    }

    delete[] outBuf; // Clean up
}

//just keep sending encoded data via AIDL whenever callback triggers and data is really availabe
void DVR::sendFrames() {
    while (running) {
        std::vector<uint8_t> h265Frame;
        bool hasData = false;
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (!frameQueue.empty()) {
                h265Frame = frameQueue.front();
                frameQueue.pop();
                hasData = true;
            }
        }
        if (hasData && mCallback != nullptr) {
            android::binder::Status status = mCallback->onVideoFrameReceived(h265Frame, 0, h265Frame.size(), 0);
            if (!status.isOk()) {
                ALOG(ANDROID_LOG_ERROR, TAG, "AIDL callback failed: %s", status.toString8().string());
            } else {
                ALOG(ANDROID_LOG_DEBUG, TAG, "Frame sent via AIDL callback");
            }
        }
        usleep(USLEEP_COUNTER); // Avoid busy-waiting when queue is empty, and also simulate for 30fps
    }
}
