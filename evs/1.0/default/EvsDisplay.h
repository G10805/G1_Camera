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

#include <Vision.h>
#include <android/hardware/automotive/evs/1.0/IEvsDisplay.h>
#include <android/hardware/graphics/bufferqueue/1.0/IGraphicBufferProducer.h>
#include <gui/IGraphicBufferProducer.h>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <SystemRVCAnim.hpp>
#include <pdczone.h>
#ifdef USE_HW_CONVERSION
#include "ConversionAdapter.h"
#else
#include "bufferCopy.h"
#endif

#include "GlWrapper.h"
#include <android/hardware/automotive/vehicle/2.2/IVehicle.h>
#include <android/hardware/automotive/vehicle/2.0/IVehicleCallback.h>
#include <android/hardware/automotive/vehicle/2.2/types.h>
#include <vendor/visteon/system/vsthostconfiguration/1.0/types.h>
#include <vendor/visteon/system/vsthostconfiguration/1.0/IVstConfigInterface.h>
#define MAX_MDP_BUFFERS 3
using vendor::visteon::system::vsthostconfiguration::V1_0::ConfigProperty;
using vendor::visteon::system::vsthostconfiguration::V1_0::IVstConfigInterface;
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
namespace V1_0 {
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
    Return<EvsResult> returnTargetBufferForDisplay(const BufferDesc& buffer)  override;
    Return<EvsResult> setOutputSurface(const CameraDesc& cameraId, const sp<HGraphicBufferProducer>& producer)  override;
    Return<EvsResult> setGuidanceSurface(const sp<HGraphicBufferProducer>& Guidanceproducer, int32_t width, int32_t height)  override;
    Return<EvsResult> setPDCSurface( const sp<HGraphicBufferProducer>& PDCproducer, int32_t width, int32_t height, int32_t config)  override;
     
    // Implementation details
    EvsDisplay(const char *deviceName);
    EvsDisplay();
    virtual ~EvsDisplay() override;
   
    
    void forceShutdown();   // This gets called if another caller "steals" ownership of the display
    bool deliverFrame(const BufferDesc& buffer);
    int gpioRead();
    Return<EvsResult> setDisplayStateLocked(EvsDisplayState state);

    int getIndex() { return mIndex; }

    // Returns a string showing the current status
    std::string toString(const char* indent = "");
    void initRVCGuidance(sp<android::Surface> mClientGuidanceSurface, int width, int height);
    
    
    void initPDC(sp<android::Surface> mClientPDCsurface, int width, int height, int config);
    void RenderPDC();
    bool subscribeToVHal();
    bool unsubscribeTOVhal();
    android::sp<IVehicle>   pVHalService=android::hardware::automotive::vehicle::V2_2::IVehicle::getService();
    android::sp<IVstConfigInterface> mConfigService=vendor::visteon::system::vsthostconfiguration::V1_0::IVstConfigInterface::getService();
    sp<IVehicleCallback> mVehicleCallback;
    void getVehicleProperty(VehiclePropValue vHalPropInVal, VehiclePropValue& vHalPropOutVal); 
    void getGuidanceParameters(VehiclePropValue vHalPropInVal, VehiclePropValue& vHalPropOutVal); 
    bool RVC_PDCConfig();
    int RvcCamcalib=0;
    string PDC_varient;
    int RvcOverlaytype=0;
    int Rvccamtype=0;
    int Rvcrotataion=0;
    int RVCPDcHuFrontNoOfSen=0;
    int RVCPDcHuRearNoOfSen=0;
private:
    uint32_t        mIndex;
    DisplayDesc     mInfo           = {};
    BufferDesc      mBuffer         = {};       // A graphics buffer into which we'll store images

    bool            mFrameBusy      = false;    // A flag telling us our buffer is in use
    EvsDisplayState mRequestedState = EvsDisplayState::NOT_VISIBLE;

    GlWrapper       mGlWrapper;
#ifdef USE_HW_CONVERSION
    ConversionAdapter*   mConversionAdapter;
#endif
    sp<android::Surface> mClientSurface;
    sp<android::Surface> mClientGuidanceSurface;
    sp<android::Surface> mClientPDCsurface;
    int             mClientStride, mClientWidth, mClientHeight,pdcvarient;

    // Time this object was created
    int64_t mTimeCreatedMs;

    std::mutex      mAccessLock;
    std::condition_variable cv;

#ifdef SEND_BROADCAST
    std::thread     mNotifyThread;
    void notifyDisplayState();
#endif
    std::thread     mFrameThread;
    std::thread     mFrameThread1;
    std::thread     mFrameThread2;
    bool            mFrameThreadRunning = false;
    int rvcsurfacewidth,rvcsurfaceheight;
    int pdcsurfacewidth,pdcsurfaceheight;
    int mpdcVarient;

#ifdef VISION_CORE
    std::thread                 mVisionInitThread;
    std::thread                 mVisionWriteThread;
    std::atomic<bool>           mVisionWriteThreadRunning ;
    std::thread                 mVisionReadThread;
    std::atomic<bool>           mVisionReadThreadRunning ;

    VisionBufferDesc mVisionBuffers[2];
    int             mHeldUndistortBuffer = -1;
    int             mReadyUndistortBuffer = -1;

    bool            isVisionFrameReady = false;

    // Thread modes to manage synchronization
    enum VisionThreadModes {
        DISABLE     = 0,
        ENABLE      = 1,
    };

    /**
     * Starts the vision core for writing operations.
     * 
     * This method initiates the vision core for writing operations within the EvsDisplay subsystem.
     * It involves starting a thread responsible for writing data or performing write-related tasks
     * within the vision core.
     */
    void visionCore_writeBuffer();

    /**
     * Starts the vision core for process frame and read operations.
     * 
     * This method initiates the vision core for process & read operations within the EvsDisplay
     * subsystem. It involves starting a thread responsible for process the frame updated to vision
     * core, read it back to EVSDisplay.
     */
    void visionCore_processNreadBuffer();

    /**
     * Delivers updated undistorted frame buffer for EVS Display to use.
     * 
     * This method is responsible for delivering the undistorted frame data. It keeps on updating
     * the  undistorted frame data whenever new data is processed by vision core. Updated frame data
     * gets used by EVS Display.
     */
    bool deliverUndistortedFrame(const VisionBufferDesc& camUndistortBuff);

    /**
     * Collects undistorted frame buffer and deliver to EVS Display.
     * 
     * This method is responsible for collecting the updated undistorted frame buffer which gets 
     * processed and holded. It makes sure that Collectd undistorted frame buffer gets delivered
     * to the EVS Display & to further nodes of the pipeline.
     */
    void collectUndistortedFrames();

    /**
     * Delivers undistorted frame buffer and deliver to EVS Display.
     * 
     * This method is responsible for delivering the updated undistorted frame buffer to EVSDisplay
     * pipeline via MDP node. 
     */
    bool deliverUndistortedFrameInternal(const VisionBufferDesc& camUndistortBuff);

#ifdef DEBUG_FPS
    int visionWriteFrameCnt = 0;
    struct timeval beginVisionWrite, endVisionWrite;

    int visionReadFrameCnt = 0;
    struct timeval beginVisionRead, endVisionRead;
#endif // DEBUG_FPS
#endif // VISION_CORE

    std::string     mCameraId;
    BufferDesc      mBuffers[2];
    int             mHeldBuffer = -1;   // Index of the one currently held by the client
    int             mReadyBuffer = -1;  // Index of the newest available buffer
    void collectFrames();
    void pdcThread();
    bool deliverFrameInternal(const BufferDesc& buffer);
    void removeOutputSurfaceLocked(bool shutdown = false);
    void frontSensors(); 
    void rearSensors();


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
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android

#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSDISPLAY_H
