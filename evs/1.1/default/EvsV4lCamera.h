/*
 * Copyright (C) 2016 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSV4LCAMERA_H
#define ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSV4LCAMERA_H

#include <android/hardware/automotive/evs/1.0/types.h>
#include <android/hardware/automotive/evs/1.0/IEvsCamera.h>
#include <ui/GraphicBuffer.h>

#include <thread>
#include <functional>

#include "VideoCapture.h"
#include "EvsAudio.h"

#define MAX_DISPLAY_COUNT 2

using ::android::hardware::automotive::evs::V1_0::IEvsCamera;
namespace V1_0 = ::android::hardware::automotive::evs::V1_0;
using EvsResult = V1_0::EvsResult;
using BufferDesc = V1_0::BufferDesc;
using CameraDesc = V1_0::CameraDesc;

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {


// From EvsEnumerator.h
class EvsEnumerator;
class EvsAudio;

class EvsV4lCamera : public IEvsCamera {
public:
    // Methods from ::android::hardware::automotive::evs::V1_0::IEvsCamera follow.
    Return<void> getCameraInfo(getCameraInfo_cb _hidl_cb)  override;
    Return <EvsResult> setMaxFramesInFlight(uint32_t bufferCount) override;
    Return <EvsResult> startVideoStream(const ::android::sp<V1_0::IEvsCameraStream>& stream) override;
    Return<void> doneWithFrame(const BufferDesc& buffer) override;
    Return<void> doneWithFrame(const BufferDesc& buffer, uint32_t dispIndex);
    Return<void> stopVideoStream() override;
    Return <int32_t> getExtendedInfo(uint32_t opaqueIdentifier) override;
    Return <EvsResult> setExtendedInfo(uint32_t opaqueIdentifier, int32_t opaqueValue) override;

    // Implementation details
    EvsV4lCamera(const char *deviceName);
    virtual ~EvsV4lCamera() override;
    void forceShutdown();

    const CameraDesc& getDesc() { return mDescription; };
    __u32   getFormat()      { return mVideo.getV4LFormat(); };
    __u32   getWidth()          { return mVideo.getWidth(); };
    __u32   getHeight()         { return mVideo.getHeight(); };
    __u32   getStride()         { return mVideo.getStride(); };
    __u32   getPlaneCount()     { return mVideo.getPlaneCount(); };
    void*   getBuffer(int index){ return mBuffers[index].handle; };

private:
    void forwardFrame(v4l2_buffer* tgt, void* data);

    sp <V1_0::IEvsCameraStream> mStream = nullptr;  // The callback used to deliver each frame

    VideoCapture          mVideo;   // Interface to the v4l device
    EvsAudio              mAudio;

    CameraDesc mDescription = {};   // The properties of this camera
    uint32_t mUsage  = 0;           // Values from from Gralloc.h

    struct BufferRecord {
        void* handle;
        bool inUse[MAX_DISPLAY_COUNT];

        explicit BufferRecord(void* h) : handle(h) {
            for(int i =0; i < MAX_DISPLAY_COUNT; i++)
                inUse[i] = false;
        };
    };

    std::vector <BufferRecord> mBuffers;    // Graphics buffers to transfer images
    unsigned mFramesAllowed;                // How many buffers are we currently using
    unsigned mFramesInUse;                  // How many buffers are currently outstanding
    unsigned mSkipFrame;                    // How many frames to be skipped before actual display

    // Synchronization necessary to deconflict the capture thread from the main service thread
    // Note that the service interface remains single threaded (ie: not reentrant)
    std::mutex mAccessLock;
};

} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android

#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSV4LCAMERA_H
