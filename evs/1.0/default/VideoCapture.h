
#ifndef ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_VIDEO_CAPTURE_H
#define ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_VIDEO_CAPTURE_H

#include <atomic>
#include <thread>
#include <functional>
#include <linux/videodev2.h>

extern bool isCamStreamON;

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

enum{
    QUE,
    DEQ,
    BUF_TYPE,
};

#define MAX_PLANES_SUPPORTED 2

#define DTC_CAMERA_CAPTURE (0x001A40)
#define DTC_STATUS_ERROR (2)
#define DTC_STATUS_OK (1)

class VideoCapture {
public:
    VideoCapture(const char *deviceName);
    bool open();
    void close();

    bool startStream(std::function<void(VideoCapture*, v4l2_buffer*, void*)> callback = nullptr);
    void stopStream();
    bool isStreamRunning();

    // Valid only after open()
    __u32   getWidth()          { return mWidth; };
    __u32   getHeight()         { return mHeight; };
    __u32   getStride()         { return mStride; };
    __u32   getV4LFormat()      { return mFormat; };
    __u32   getPlaneCount()     { return mPlaneCount; };
    __u32   getBufferCount()    { return mBufRequestCount; };
    void*   getBuffer(int index){ return mPixelBuffer[index];}

    bool isFrameReady()         { return mFrameReady; };
    void markFrameConsumed(int idx)    { returnFrame(idx); };

    bool isOpen()               { return mDeviceFd >= 0; };

private:
    void collectFrames();
    void markFrameReady();
    bool returnFrame(int idx);

    int mDeviceFd = -1;
    const char* mDeviceName;

    v4l2_buffer mBufferInfo[BUF_TYPE] = {};
    void* mPixelBuffer[VIDEO_MAX_PLANES][MAX_PLANES_SUPPORTED] = {};
    int mPixelBufferLength[VIDEO_MAX_PLANES][MAX_PLANES_SUPPORTED] = {};
    int mPlaneCount = 0;
    int mBufRequestCount = 0;

    __u32   mFormat = 0;
    __u32   mWidth  = 0;
    __u32   mHeight = 0;
    __u32   mStride = 0;

    std::function<void(VideoCapture*, v4l2_buffer*, void*)> mCallback;

    std::thread mCaptureThread;             // The thread we'll use to dispatch frames
    std::atomic<int> mRunMode;              // Used to signal the frame loop (see RunModes below)
    std::atomic<bool> mFrameReady;          // Set when a frame has been delivered

    // Careful changing these -- we're using bit-wise ops to manipulate these
    enum RunModes {
        STOPPED     = 0,
        RUN         = 1,
        STOPPING    = 2,
    };
};

} // namespace implementation
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_VIDEO_CAPTURE_H

