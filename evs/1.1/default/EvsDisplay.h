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

#ifndef ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSDISPLAY_H
#define ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSDISPLAY_H

#include <android/hardware/automotive/evs/1.0/IEvsDisplay.h>
#include <android/hardware/automotive/evs/1.1/IEvsDisplay.h>
#include <android/hardware/graphics/bufferqueue/1.0/IGraphicBufferProducer.h>
#include <gui/IGraphicBufferProducer.h>
#include <thread>
#include <gui/bufferqueue/1.0/H2BGraphicBufferProducer.h>
#include "bufferCopy.h"
#include <SystemRVCAnim.hpp>
#include "GlWrapper.h"
#include <android/hardware/automotive/vehicle/2.2/IVehicle.h>
#include <android/hardware/automotive/vehicle/2.0/IVehicleCallback.h>
#include <android/hardware/automotive/vehicle/2.2/types.h>


namespace V1_0 = ::android::hardware::automotive::evs::V1_0;
namespace V1_1 = ::android::hardware::automotive::evs::V1_1;
using EvsResult = V1_0::EvsResult;
using DisplayDesc = V1_0::DisplayDesc;
using ::android::hardware::automotive::evs::V1_1::IEvsScreenshotCallback;

using BufferDesc_1_0  = ::android::hardware::automotive::evs::V1_0::BufferDesc;
using CameraDesc = ::android::hardware::automotive::evs::V1_0::CameraDesc;

using android::hardware::automotive::vehicle::V2_0::IVehicle;
using android::hardware::automotive::vehicle::V2_0::IVehicleCallback;
using android::hardware::automotive::vehicle::V2_2::VehicleProperty;
using android::hardware::automotive::vehicle::V2_0::VehiclePropertyStatus;
using android::hardware::automotive::vehicle::V2_0::VehiclePropValue;
using android::hardware::automotive::vehicle::V2_0::StatusCode;
using android::hardware::automotive::vehicle::V2_0::SubscribeOptions;
using android::hardware::automotive::vehicle::V2_0::SubscribeFlags;
using ::android::hardware::hidl_vec;
using ::android::hardware::Void;

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {

class EvsEnumerator;

class EvsDisplay : public IEvsDisplay {
public:
    typedef ::android::IGraphicBufferProducer BGraphicBufferProducer;
    typedef ::android::hardware::graphics::bufferqueue::V1_0::IGraphicBufferProducer HGraphicBufferProducer;
    typedef ::android::hardware::automotive::evs::V1_0::DisplayState EvsDisplayState;

    // Methods from ::android::hardware::automotive::evs::V1_0::IEvsDisplay follow.
    Return<void> getDisplayInfo(getDisplayInfo_cb _hidl_cb)  override;
    Return<EvsResult> setDisplayState(EvsDisplayState state)  override;
    Return<EvsDisplayState> getDisplayState()  override;
    Return<void> getTargetBuffer(getTargetBuffer_cb _hidl_cb)  override;
    Return<EvsResult> returnTargetBufferForDisplay(const BufferDesc_1_0& buffer)  override;
    Return<EvsResult> setOutputSurface(const CameraDesc& cameraId, const sp<HGraphicBufferProducer>& producer);
    Return<EvsResult> takeScreenshot(const hidl_string& displayId, const hidl_string& storagePath, const sp<::android::hardware::automotive::evs::V1_1::IEvsScreenshotCallback>& callback) override;
    Return<EvsResult> setGuidanceSurface(const sp<HGraphicBufferProducer>& rvcguidanceproducer)  override;

    //New
    Return<void>            getDisplayInfo_1_1(getDisplayInfo_1_1_cb _info_cb) override {return Return<void>();};
     
    // Implementation details
    EvsDisplay(const char *deviceName);
    EvsDisplay();
    virtual ~EvsDisplay() override;

    void forceShutdown();   // This gets called if another caller "steals" ownership of the display
    bool deliverFrame(const BufferDesc_1_0& buffer);
    Return<EvsResult> setDisplayStateLocked(EvsDisplayState state);
    void initRVCGuidance(sp<android::Surface> mClientGuidanceSurface);
    int getIndex() { return mIndex; }
    bool GuidaneRunning;    
   // float steeringValue;

private:
    volatile bool mFrameDeliveredToDisplay = false;
    std::mutex mFrameProcessLock;
    std::mutex mframeLock;
    std::condition_variable cv_frame;
    static int screenshotVar;
    uint32_t        mIndex;
    DisplayDesc     mInfo           = {};
    BufferDesc_1_0      mBuffer         = {};       // A graphics buffer into which we'll store images

    bool            mFrameBusy      = false;    // A flag telling us our buffer is in use
    EvsDisplayState mRequestedState = EvsDisplayState::NOT_VISIBLE;
    size_t cameraSize;

    GlWrapper       mGlWrapper;
    sp<android::Surface> mClientSurface;
    sp<android::Surface> mClientGuidanceSurface;
    int             mClientStride, mClientWidth, mClientHeight;
    int             mCameraPixelSize;
    std::mutex      mAccessLock;
    bool            mSurfaceAlreadySet = false;

#ifdef SEND_BROADCAST
    std::thread     mNotifyThread;
    void notifyDisplayState();
#endif
    std::thread     mFrameThread;
     std::thread     mFrameThread1;
    std::thread     mScreenshotThread;
    bool            mFrameThreadRunning = false;

    std::string     mCameraId;
    std::string     mStoragePath;
    BufferDesc_1_0      mBuffers[2];
    int             mHeldBuffer = -1;   // Index of the one currently held by the client
    int             mReadyBuffer = -1;  // Index of the newest available buffer
    unsigned mDumpFrameCnt;
    void collectFrames();
    bool deliverFrameInternal(const BufferDesc_1_0& buffer);
    void removeOutputSurfaceLocked(bool shutdown = false);
    void processScreenshot();

    void copyMatchedInterleavedFormats(
            unsigned int width, unsigned int height,
            void* src, unsigned srcStridePixels,
            void* dst, unsigned dstStridePixels,
            unsigned pixelSize, int flag);

    sp<IEvsScreenshotCallback> mCallback = nullptr;
    char varS220[10] = "S220";
    char varS237[10] = "S237";
#ifdef DEBUG_FPS
    int displayFrameCnt = 0;
    struct timeval displayBegin, displayEnd;
#endif
};
struct VehicleCallbackNotifier : public IVehicleCallback {
    // Methods from IVehicleCallback follow.
    Return<void> onPropertyEvent(const hidl_vec<::android::hardware::automotive::vehicle::V2_0::VehiclePropValue>& propValues) override;
    Return<void> onPropertySet(__attribute__((unused)) const ::android::hardware::automotive::vehicle::V2_0::VehiclePropValue& propValue) override;
    Return<void> onPropertySetError(__attribute__((unused)) ::android::hardware::automotive::vehicle::V2_0::StatusCode errorCode,__attribute__((unused))  int32_t propId,__attribute__((unused))  int32_t areaId) override;
    // Methods from ::android::hidl::base::V1_0::IBase follow.

    EvsDisplay *mEvsDisplayInstance;
    VehicleCallbackNotifier(EvsDisplay *evsDisplayInst)  {
        mEvsDisplayInstance = evsDisplayInst;
    }

};

} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android

#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_1_EVSDISPLAY_H
