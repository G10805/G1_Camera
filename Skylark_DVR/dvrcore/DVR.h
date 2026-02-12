#ifndef DVR_H
#define DVR_H

#include <binder/IBinder.h>
#include <binder/Status.h>
#include <thread>
#include <mutex>
#include <queue>
#include <atomic>

#include <com/visteon/dvraidl/IVideoCallback.h>
#include <com/visteon/dvraidl/ILivePreviewCallback.h>
//#include <com/visteon/dvraidl/IVideoCallbackService.h>
#include <com/visteon/dvraidl/BnVideoCallbackService.h>


// Namespace alias
namespace cpp_aidl = com::visteon::dvraidl;

class DVR : public cpp_aidl::BnVideoCallbackService {
public:
    DVR();
    virtual ~DVR();

// One-time initialization function
    void init();

// Control thread execution
    void start();
    void stop();

// Called from the main pipeline to provide the frame FD  
    void deliverFrameToDVR(int buf_fd);

    // IVideoCallbackService methods
    android::binder::Status registerVideoFrameListener(const android::sp<cpp_aidl::IVideoCallback>& callback) override;
    android::binder::Status unregisterVideoFrameListener() override;
    android::binder::Status registerLivePreviewListener(const android::sp<cpp_aidl::ILivePreviewCallback>& callback) override;
    android::binder::Status unregisterLivePreviewListener() override;
    unsigned char *outDataBuf;

private:
    void processFrames();
    void sendFrames();

    std::atomic<int> latestFrameFd;
    std::atomic<bool> running;
    std::thread workerThread;
    std::thread senderThread;
    android::sp<cpp_aidl::IVideoCallback> mCallback;
    android::sp<cpp_aidl::ILivePreviewCallback> mLivePreviewCallback;
    bool mLivePreviewEnabled;
    std::mutex queueMutex;
    std::queue<std::vector<uint8_t>> frameQueue;
};

#endif // DVR_H
