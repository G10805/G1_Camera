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

#include "EvsDisplay.h"
#include "EvsEnumerator.h"
#include "EvsV4lCamera.h"

#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>
#include <gui/bufferqueue/1.0/H2BGraphicBufferProducer.h>
#include <gui/Surface.h>
#include <ui/GraphicBuffer.h>
#include <cutils/properties.h>
#include <string.h>

#include <utils/SystemClock.h>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <android-base/stringprintf.h>
#include <SystemRVCAnim.hpp>
#include <pdczone.h>
#ifndef USE_HW_SCALING
#include "libyuv.h"
#endif

//Added for timer
#include <chrono>
#include <ctime>

float steeringValue;
float prevSteeringValue;
bool GuidanceRunning;
int GuidanceDirection;
int PDcPresence;
int PDcHuRearNoOfSen;
int PDcHuFrontNoOfSen;
int PDcHuVisualZoneRearRHSensState;
int PDcHuVisualZoneRearMidRHSensState;
int PDcHuVisualZoneRearMidLHSensState;
int PDcHuVisualZoneRearLHSensState;
int PDcHuVisualZoneFrontRHSensState;
int PDcHuVisualZoneFrontMidRHSensState;
int PDcHuVisualZoneFrontMidLHSensState;
int PDcHuVisualZoneFrontLHSensState;
int PDcHuVisualZoneRearMidRH_LHSensState;

int PDcVariant;
int PDcHuState;
int PDcHuFrontState;
int PDcHuProxRearRHSensStateStatus;
int PDcHuProxRearMidRHSensStateStatus;
int PDcHuProxRearLHSensStateStatus;
int PDcHuProxRearMidLHSensStateStatus;
int PDcHuProxFrontRHSensStateStatus;
int PDcHuProxFrontLHSensStateStatus;
int PDcHuProxFrontMidRHSensStateStatus;
int PDcHuProxFrontMidLHSensStateStatus;

int PDcHuProxRearRHSensState=255;
int PDcHuProxRearLHSensState=255;
int PDcHuProxRearMidRHSensState;
int PDcHuProxRearMidLHSensState;
int PDcHuProxFrontRHSensState;
int PDcHuProxFrontLHSensState;
int PDcHuProxFrontMidRHSensState;
int PDcHuProxFrontMidLHSensState;
int zonevalue;
int PDcConfigState;
bool PDcRunning;
    
bool PDCRear2zonestate;
bool PDCRear3zonestate;
bool PDCRear4zonestate;
bool PDCFront2zonestate;

int pdcrearfault;
int pdcfrontfault;
int pdcautolearnstate;

void processVhalProperty(VehiclePropValue propValue);  

#ifdef VISION_CORE
// flags for condition variable
int enableWrite;
int enableRead;
#endif

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {


using ::android::base::StringAppendF;
using ::android::base::WriteStringToFd;
using ::android::hardware::graphics::bufferqueue::V1_0::utils::H2BGraphicBufferProducer;

void getVehiclePropCallback(StatusCode, const VehiclePropValue&);
std::function <void (StatusCode, const VehiclePropValue&)> fvhalCallback = getVehiclePropCallback;
VehiclePropValue finalPropVal;

void getVehiclePropCallback(StatusCode status, const VehiclePropValue& propValue) {
    if(status == StatusCode::NOT_AVAILABLE){
        ALOGI("EvsDisplay::getVehiclePropCallback::status not available");

    } else if( status == StatusCode::OK){
        ALOGV("EvsDisplay::getVehiclePropCallback::propId = 0x%x start", propValue.prop);
    }
    finalPropVal = propValue;
    return;
}

EvsDisplay::EvsDisplay() {
    EvsDisplay(PRIMARY_DISPLAY_ID);
}

EvsDisplay::EvsDisplay(const char *displayName) :
        mTimeCreatedMs(android::uptimeMillis()) {
    ALOGD("EvsDisplay[%s] instantiated", displayName);
     subscribeToVHal();
    // Set up our self description
    // NOTE:  These are arbitrary values chosen for testing
    mInfo.displayId             = displayName;
    mInfo.vendorFlags           = 3870;
    if(strcmp(displayName, PRIMARY_DISPLAY_ID) == 0) {
        mIndex = 0;
    } else {
        mIndex = 1;
    }

    // Buffer index used by Vision-Write/Display thread
    mHeldBuffer = -1;
    mReadyBuffer = -1;

#ifdef VISION_CORE
    // Buffer index used by Undistorted Buffer
    mHeldUndistortBuffer = -1;
    mReadyUndistortBuffer = -1;

    mVisionWriteThreadRunning = false; // Flag indicating if the vision write thread is running
    mVisionReadThreadRunning = false; // Flag indicating if the vision read thread is running

    // Vision Write Thread must always start before Vision Read Thread
    enableWrite = ENABLE;
    enableRead = DISABLE;

#endif

#ifdef USE_HW_CONVERSION
    mConversionAdapter = new ConversionAdapter(mIndex);
#endif
    RVC_PDCConfig();
    steeringValue = 0;
    prevSteeringValue = -1;
    PDcRunning = false;
    GuidanceRunning = false;
}

EvsDisplay::~EvsDisplay() {
    ALOGD("EvsDisplay[%s] being destroyed, Index=%d", mInfo.displayId.c_str(), mIndex); 
    forceShutdown();
#ifdef USE_HW_CONVERSION
    delete mConversionAdapter;
#endif

}


/**
 * This gets called if another caller "steals" ownership of the display
 */
void EvsDisplay::forceShutdown()
{
    {
    ALOGD("EvsDisplay[%s] forceShutdown()", mInfo.displayId.c_str());
	PDcRunning = false;
	GuidanceRunning = false;
    std::lock_guard<std::mutex> lock(mAccessLock);

    // If the buffer isn't being held by a remote client, release it now as an
    // optimization to release the resources more quickly than the destructor might
    // get called.
    if (mBuffer.memHandle) {
        // Report if we're going away while a buffer is outstanding
        if (mFrameBusy) {
            ALOGE("EvsGlDisplay going down while client is holding a buffer");
        }

        // Drop the graphics buffer we've been using
        GraphicBufferAllocator& alloc(GraphicBufferAllocator::get());
        alloc.free(mBuffer.memHandle);
        mBuffer.memHandle = nullptr;

        mGlWrapper.shutdown();
    }

    // Put this object into an unrecoverable error state since somebody else
    // is going to own the display now.
    mRequestedState = EvsDisplayState::DEAD;
    property_set("vendor.evs.display.state", "stopped");
#ifdef SEND_BROADCAST
    if (mClientSurface != nullptr) {
        if (mNotifyThread.joinable()) {
            mNotifyThread.join();
        }
        mNotifyThread = std::thread([this](){ notifyDisplayState(); });
        if (mNotifyThread.joinable()) {
            mNotifyThread.join();
        }
    }
#endif
    removeOutputSurfaceLocked(true);
    }

#ifdef VISION_CORE
    if (mVisionWriteThread.joinable()) {
        mVisionWriteThread.join();
	    ALOGD("Vision-Write Thread joined");
    } else {
        ALOGD("Vision-Write Thread not joined");
    }

    if (mVisionReadThread.joinable()) {
        mVisionReadThread.join();
	    ALOGD("Vision-Read Thread joined");
    } else {
	    ALOGD("Vision-Read Thread not joined");
    }    
#endif

    if (mFrameThread.joinable()) {
        mFrameThread.join();
        ALOGD("Display Thread joined");
    } else {
        ALOGD("Display Thread not joined");
    }

    if(mFrameThread1.joinable()){
	    mFrameThread1.join();
	    ALOGD("Guidance Thread joined");
    } else {
	    ALOGD("Guidance Thread not joined");
    }
	
    if(mFrameThread2.joinable()){
	    mFrameThread2.join();
	    ALOGD("PDC Thread joined");
    } else {
	    ALOGD("PDC Thread not joined");
    }
}


/**
 * Returns basic information about the EVS display provided by the system.
 * See the description of the DisplayDesc structure for details.
 */
Return<void> EvsDisplay::getDisplayInfo(getDisplayInfo_cb _hidl_cb)  {
    ALOGD("EvsDisplay[%s] getDisplayInfo", mInfo.displayId.c_str());

    // Send back our self description
    _hidl_cb(mInfo);
    return Void();
}


/**
 * Clients may set the display state to express their desired state.
 * The HAL implementation must gracefully accept a request for any state
 * while in any other state, although the response may be to ignore the request.
 * The display is defined to start in the NOT_VISIBLE state upon initialization.
 * The client is then expected to request the VISIBLE_ON_NEXT_FRAME state, and
 * then begin providing video.  When the display is no longer required, the client
 * is expected to request the NOT_VISIBLE state after passing the last video frame.
 */
Return<EvsResult> EvsDisplay::setDisplayState(EvsDisplayState state) {
    ALOGD("EvsDisplay[%s] setDisplayState", mInfo.displayId.c_str());
    std::lock_guard<std::mutex> lock(mAccessLock);

    return setDisplayStateLocked(state);

}
Return<EvsResult> EvsDisplay::setDisplayStateLocked(EvsDisplayState state) {
    if (mRequestedState == EvsDisplayState::DEAD) {
        // This object no longer owns the display -- it's been superceeded!
        return EvsResult::OWNERSHIP_LOST;
    }

    // Ensure we recognize the requested state so we don't go off the rails
    if (state >= EvsDisplayState::NUM_STATES) {
        return EvsResult::INVALID_ARG;
    }

    if (mClientSurface == nullptr) {
        // switch to self produced window
        switch (state) {
        case EvsDisplayState::NOT_VISIBLE:
            mGlWrapper.hideWindow();
            break;
        case EvsDisplayState::VISIBLE:
            mGlWrapper.showWindow();
            break;
        default:
            break;
        }
    }

    // Record the requested state
    mRequestedState = state;

#ifdef SEND_BROADCAST
    if (mNotifyThread.joinable()) {
        mNotifyThread.join();
    }
    mNotifyThread = std::thread([this](){ notifyDisplayState(); });
    if (mNotifyThread.joinable()) {
        mNotifyThread.join();
    }
#endif
    //char evsDispStateProp[PROPERTY_VALUE_MAX];
    char evsDispStateProp[PROPERTY_VALUE_MAX] = "";
    property_get("vendor.evs.display.state", evsDispStateProp, "");
    if (mRequestedState == DisplayState::VISIBLE) {
        // set evs state to first time running
        if (strcmp(evsDispStateProp, "") == 0) {
            property_set("vendor.evs.display.state", "first_run");
        } else {
            property_set("vendor.evs.display.state", "running");
        }
    } else {
        property_set("vendor.evs.display.state", "stopped");
    }

    return EvsResult::OK;
}

#ifdef SEND_BROADCAST
void EvsDisplay::notifyDisplayState() {
    // VW-Regio specific Broadcast Action
    if (mRequestedState == DisplayState::VISIBLE) {
        system("am broadcast -a android.visteon.intent.action.REAR_CAMERA_STATE_CHANGED --ez state 1 --user 0");
    } else {
        system("am broadcast -a android.visteon.intent.action.REAR_CAMERA_STATE_CHANGED --ez state 0 --user 0");
    }
}
#endif

int EvsDisplay::gpioRead() {
    char file_path[256] = "/sys/class/gpio/gpio507/value";
    int gpio_value = 0;
    FILE *fd = NULL;

    fd = fopen(file_path, "r");
    if(fd) {
        if(fscanf(fd,"%d", &gpio_value) != 0) {
          ALOGE("Failed to read GPIO value from file");
         }
    }
    else {
        ALOGE("file open failed");
    }
    if(fd != NULL){	    
    fclose(fd);
    }
    return gpio_value;
}

/**
 * The HAL implementation should report the actual current state, which might
 * transiently differ from the most recently requested state.  Note, however, that
 * the logic responsible for changing display states should generally live above
 * the device layer, making it undesirable for the HAL implementation to
 * spontaneously change display states.
 */
Return<EvsDisplay::EvsDisplayState> EvsDisplay::getDisplayState()  {
    ALOGV("EvsDisplay[%s] getDisplayState", mInfo.displayId.c_str());
    std::lock_guard<std::mutex> lock(mAccessLock);
    if (!EvsEnumerator::isSystemBooted()) {
        return (gpioRead() == 1) ? EvsDisplayState::VISIBLE : EvsDisplayState::NOT_VISIBLE;
    } else {
        //char propValueStr[PROPERTY_VALUE_MAX];
        char propValueStr[PROPERTY_VALUE_MAX] = "";
        property_get("vendor.sys.intent.BOOT_COMPLETED", propValueStr, "");
        if (atoi(propValueStr) == 1) {
            return mRequestedState;
        } else {
            return (gpioRead() == 1) ? EvsDisplayState::VISIBLE : EvsDisplayState::NOT_VISIBLE;
        }
    }
}


/**
 * This call returns a handle to a frame buffer associated with the display.
 * This buffer may be locked and written to by software and/or GL.  This buffer
 * must be returned via a call to returnTargetBufferForDisplay() even if the
 * display is no longer visible.
 */
Return<void> EvsDisplay::getTargetBuffer(getTargetBuffer_cb _hidl_cb)  {
    ALOGV("getTargetBuffer");
    std::lock_guard<std::mutex> lock(mAccessLock);

    if (mRequestedState == EvsDisplayState::DEAD) {
        ALOGE("Rejecting buffer request from object that lost ownership of the display.");
        BufferDesc nullBuff = {};
        _hidl_cb(nullBuff);
        return Void();
    }
    if (mClientSurface != nullptr) {
        ALOGE("Rejecting buffer request as buffer is created by client.");
        BufferDesc nullBuff = {};
        _hidl_cb(nullBuff);
        return Void();
    }

    // If we don't already have a buffer, allocate one now
    if (!mBuffer.memHandle) {
        // Initialize our display window
        // NOTE:  This will cause the display to become "VISIBLE" before a frame is actually
        // returned, which is contrary to the spec and will likely result in a black frame being
        // (briefly) shown.
        if (!mGlWrapper.initialize()) {
            // Report the failure
            ALOGE("Failed to initialize GL display");
            BufferDesc nullBuff = {};
            _hidl_cb(nullBuff);
            return Void();
        }

        // Assemble the buffer description we'll use for our render target
        mBuffer.width       = mGlWrapper.getWidth();
        mBuffer.height      = mGlWrapper.getHeight();
        mBuffer.format      = HAL_PIXEL_FORMAT_RGBA_8888;
        mBuffer.usage       = GRALLOC_USAGE_HW_RENDER | GRALLOC_USAGE_HW_COMPOSER;
        mBuffer.bufferId    = 0x3870;  // Arbitrary magic number for self recognition
        mBuffer.pixelSize   = 4;

        // Allocate the buffer that will hold our displayable image
        buffer_handle_t handle = nullptr;
        GraphicBufferAllocator& alloc(GraphicBufferAllocator::get());
        status_t result = alloc.allocate(mBuffer.width, mBuffer.height,
                                         mBuffer.format, 1,
                                         mBuffer.usage, &handle,
                                         &mBuffer.stride,
                                         0, "EvsGlDisplay");
        if (result != NO_ERROR) {
            ALOGE("Error %d allocating %d x %d graphics buffer",
                  result, mBuffer.width, mBuffer.height);
            BufferDesc nullBuff = {};
            _hidl_cb(nullBuff);
            mGlWrapper.shutdown();
            return Void();
        }
        if (!handle) {
            ALOGE("We didn't get a buffer handle back from the allocator");
            BufferDesc nullBuff = {};
            _hidl_cb(nullBuff);
            mGlWrapper.shutdown();
            return Void();
        }

        mBuffer.memHandle = handle;
        ALOGD("Allocated new buffer %p with stride %u",
              mBuffer.memHandle.getNativeHandle(), mBuffer.stride);
        mFrameBusy = false;
    }

    // Do we have a frame available?
    if (mFrameBusy) {
        // This means either we have a 2nd client trying to compete for buffers
        // (an unsupported mode of operation) or else the client hasn't returned
        // a previously issued buffer yet (they're behaving badly).
        // NOTE:  We have to make the callback even if we have nothing to provide
        ALOGE("getTargetBuffer called while no buffers available.");
        BufferDesc nullBuff = {};
        _hidl_cb(nullBuff);
        return Void();
    } else {
        // Mark our buffer as busy
        mFrameBusy = true;

        // Send the buffer to the client
        ALOGV("Providing display buffer handle %p as id %d",
              mBuffer.memHandle.getNativeHandle(), mBuffer.bufferId);
        _hidl_cb(mBuffer);
        return Void();
    }
}

Return<EvsResult> EvsDisplay::setOutputSurface(const CameraDesc& cameraId, const sp<android::HGraphicBufferProducer>& producer) {
    ALOGD("setOutputSurface: display = %s, camera = %s,  %s",mInfo.displayId.c_str(), cameraId.cameraId.c_str(),
            (producer == nullptr || producer.get() == nullptr) ? "remove": "add");

    std::lock_guard<std::mutex> lock(mAccessLock);
    mCameraId = cameraId.cameraId;
    // sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);

#ifdef VISION_CORE
    Vision *mVision = Vision::getInstance();
#endif

    if (mFrameThread.joinable()) {
        mFrameThreadRunning = false;
        mFrameThread.join();
    }

    if (producer == nullptr || producer.get() == nullptr) {
        ALOGI(" removeSurface: producer cleared for display=%s, camera=%s",mInfo.displayId.c_str(), cameraId.cameraId.c_str());
        removeOutputSurfaceLocked();
        return EvsResult::INVALID_ARG;
    }

    sp<BGraphicBufferProducer> gbp = new H2BGraphicBufferProducer(producer);
    if (gbp == nullptr || gbp.get() == nullptr) {
        ALOGD("removeSurface: gbp lost for display=%s, camera=%s",mInfo.displayId.c_str(), cameraId.cameraId.c_str());
        removeOutputSurfaceLocked();
        return EvsResult::OWNERSHIP_LOST;
    }

    mReadyBuffer = -1;
#ifdef VISION_CORE
    mReadyUndistortBuffer = -1;
    enableWrite = ENABLE;
    enableRead = DISABLE;
#endif

    EvsEnumerator::putDisplayForCamera(mInfo.displayId, cameraId.cameraId.c_str());

    mClientSurface = new android::Surface(gbp, true);
    mClientSurface->setScalingMode(NATIVE_WINDOW_SCALING_MODE_SCALE_TO_WINDOW);
    mClientSurface->setMaxDequeuedBufferCount(MAX_MDP_BUFFERS + 1);
    ANativeWindow* nativeWindow(mClientSurface.get());
    sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);
    ANativeWindow_setBuffersGeometry(nativeWindow, mCamera->getWidth(), mCamera->getHeight(), HAL_PIXEL_FORMAT_RGB_888);

#ifdef USE_HW_CONVERSION
    mConversionAdapter->open();

    ANativeWindow_Buffer displayBuffer;
    android::status_t status = mClientSurface->lock(&displayBuffer, nullptr);
    if (status != NO_ERROR) {
        ALOGE("removeSurface: failed set format, display=%s (%d)",mInfo.displayId.c_str() , status);
        return EvsResult::OWNERSHIP_LOST;
    }
    if(mCamera == nullptr || mCamera.get() == nullptr) {
        ALOGD("[%s] No camera associated for display = %s",__func__, mInfo.displayId.c_str());
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }
    ALOGD("%s Display %ux%u, Camera %ux%u", __func__,
                        displayBuffer.width, displayBuffer.height,
                        mCamera->getWidth(), mCamera->getHeight());

    mClientStride = displayBuffer.stride;
    mClientWidth  = displayBuffer.width;
    mClientHeight = displayBuffer.height;
    mConversionAdapter->setFormat(mCamera->getWidth(), mCamera->getHeight(), mCamera->getFormat(),
            displayBuffer.stride, displayBuffer.height, V4L2_PIX_FMT_RGB24);
    mClientSurface->unlockAndPost();
    mConversionAdapter->startStream();
#endif

#ifdef VISION_CORE
    mVision->setWriteAllowed(isCamStreamON);

    if(!(mVision->visionInitStatus())) {return EvsResult::UNDERLYING_SERVICE_ERROR;} 

    // Start VisionCore WRITE thread
    mVisionWriteThreadRunning = true;
    mVisionWriteThread = std::thread([this](){ visionCore_writeBuffer(); });
    if(!(mVisionWriteThread.joinable())){
        mVisionWriteThreadRunning = false;
        ALOGE("[%s] : Vision write thread creation failed",__func__);
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }

    // Start VisionCore PROCESS-READ thread
    mVisionReadThreadRunning = true;
    mVisionReadThread = std::thread([this](){ visionCore_processNreadBuffer(); });
    if(!(mVisionReadThread.joinable())){
        mVisionReadThreadRunning = false;
        ALOGE("[%s] : Vision read thread creation failed",__func__);
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }

    // Start DISPLAY thread
    mFrameThreadRunning = true;
    mFrameThread = std::thread([this](){ collectUndistortedFrames(); });
    if(!(mFrameThread.joinable())){
        mFrameThreadRunning = false;
        ALOGE("[%s] : Display thread creation failed",__func__);
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }
#else
    mFrameThreadRunning = true;
    mFrameThread = std::thread([this](){ collectFrames(); });
#endif
  
    property_set("vendor.conf.evs.display.enabled", "1");

    return setDisplayStateLocked(EvsDisplayState::VISIBLE);
}

Return<EvsResult> EvsDisplay::setGuidanceSurface(const sp<HGraphicBufferProducer>& Guidanceproducer, int32_t width, int32_t height) { 
    SystemRVCAnim *SysObj=SystemRVCAnim::getInstance();
    if (Guidanceproducer == nullptr || Guidanceproducer.get() == nullptr) { 
        ALOGI("removeSurface: Guidanceproducer cleared ");
    	  SysObj->releaseguidanceresource();     
        SysObj->clearguidance();
	      GuidanceRunning = false;
	  if(mFrameThread1.joinable()){
            mFrameThread1.join();
        } else {
            ALOGD("mFrameThread2 not joined");
        }
        return EvsResult::INVALID_ARG;
    }
    sp<BGraphicBufferProducer> gbprvc = new H2BGraphicBufferProducer(Guidanceproducer);
    if (gbprvc == nullptr || gbprvc.get() == nullptr) {
        ALOGD("removeSurface: gbprvc lost ");
        return EvsResult::OWNERSHIP_LOST;
    }
    
    VehiclePropValue reqPropVal = {},resultPropVal = {};
    reqPropVal.prop = (int32_t) VehicleProperty::EPAS2__SteerAngEPAS_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    steeringValue=resultPropVal.value.floatValues[0];
    
    reqPropVal.prop = (int32_t) VehicleProperty::EPAS2__SteerAngEPAsDir_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    GuidanceDirection=resultPropVal.value.int32Values[0];
    ALOGD("RVCguidance setGuidanceSurface, steeringValue: %f guidanceDirection:%d ",steeringValue,GuidanceDirection);
    
    mClientGuidanceSurface = new android::Surface(gbprvc,  true);
    mClientGuidanceSurface->setScalingMode(NATIVE_WINDOW_SCALING_MODE_SCALE_TO_WINDOW);
    GuidanceRunning = true;
    mFrameThread1 = std::thread(&EvsDisplay::initRVCGuidance,this,mClientGuidanceSurface, width, height);

    return EvsResult::OK;
 
}

Return<EvsResult> EvsDisplay::setPDCSurface( const sp<HGraphicBufferProducer>& PDCproducer, int32_t width, int32_t height, int32_t config){ 
    if (PDCproducer == nullptr || PDCproducer.get() == nullptr) {
      ALOGD("removeSurface: PDCproducer cleared ");
      PDcRunning = false;
	  if(mFrameThread2.joinable()){
       mFrameThread2.join();
      } else {
	    ALOGD("mFrameThread2 not joined");
	  }
        pdczone *pdcobj = pdczone::getInstance();
        pdcobj->releaseresource();
        return EvsResult::INVALID_ARG;
    }
      
    ALOGD("evs hal PDC setPDCSurface");
    sp<BGraphicBufferProducer> gbpPDC = new H2BGraphicBufferProducer(PDCproducer);
    if (gbpPDC == nullptr || gbpPDC.get() == nullptr) {
        ALOGE("removeSurface: gbpPDC lost ");
        return EvsResult::OWNERSHIP_LOST;
    }
    
    VehiclePropValue reqPropVal = {},resultPropVal = {};
    reqPropVal.prop = (int32_t) VehicleProperty::PDC2__PDcHuProxRearLHSensStateStatus_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxRearLHSensStateStatus=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC2__PDcHuProxRearMidLHSensStateStatus_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxRearMidLHSensStateStatus=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC2__PDcHuProxRearMidRHSensStateStatus_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxRearMidRHSensStateStatus=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC2__PDcHuProxRearRHSensStateStatus_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxRearRHSensStateStatus=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC3__PDcHuProxFrontRHSensStateStatus_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxFrontRHSensStateStatus=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC3__PDcHuProxFrontLHSensStateStatus_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxFrontLHSensStateStatus=resultPropVal.value.int32Values[0];

    
    reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearRHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuVisualZoneRearRHSensState=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearMidRHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuVisualZoneRearMidRHSensState=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearMidLHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuVisualZoneRearMidLHSensState=resultPropVal.value.int32Values[0];
  
    reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearLHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuVisualZoneRearLHSensState=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontRHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuVisualZoneFrontRHSensState=resultPropVal.value.int32Values[0];

    reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontLHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuVisualZoneFrontLHSensState=resultPropVal.value.int32Values[0];
    
    reqPropVal.prop = (int32_t) VehicleProperty::PDC2__PDcHuProxRearRHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxRearRHSensState=resultPropVal.value.int32Values[0];
    
    reqPropVal.prop = (int32_t) VehicleProperty::PDC2__PDcHuProxRearLHSensState_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcHuProxRearLHSensState=resultPropVal.value.int32Values[0];
    
	reqPropVal.prop = (int32_t) VehicleProperty::PDC1__PDcPresence_RX_V;
    getGuidanceParameters(reqPropVal, resultPropVal); 
    PDcPresence=resultPropVal.value.int32Values[0];
	
    mClientPDCsurface = new android::Surface(gbpPDC, true);
    PDcRunning = true;
    ALOGD("PDC started %d %d %d",width,height,config);
    mFrameThread2 = std::thread(&EvsDisplay::initPDC,this,mClientPDCsurface, width, height, config); 

    return EvsResult::OK;  
            
}
 
 void EvsDisplay::initRVCGuidance(sp<android::Surface> mClientGuidanceSurface, int width, int height)
{
    
    
    ALOGD("initRVCGuidance start thread %d %d",width,height);
    SystemRVCAnim *SysObj=SystemRVCAnim::getInstance();
    ANativeWindow* nativeWindow(mClientGuidanceSurface.get());
    ANativeWindow_setBuffersGeometry(nativeWindow, width, height, HAL_PIXEL_FORMAT_RGB_888);
    SysObj->ConfigRVCGuidance(RvcOverlaytype,RvcCamcalib);
    SysObj->initWindow((static_cast<EGLNativeWindowType>(nativeWindow)),RvcCamcalib);
   
 
     while(GuidanceRunning) {
     if(GuidanceDirection==1){  
     
	 ALOGV("Guidance CounterClockwiseDirect(angle positive means left is the inner curve), Steering Value is +ve: %f %d",steeringValue,GuidanceDirection);
         SysObj->SetSteeringAngle(steeringValue);
     }
     else if(GuidanceDirection==0){
	 
	      ALOGV("Guidance ClockwiseDirect(angle negative means right is the inner curve), Steering Value is -ve: %f %d",-steeringValue,GuidanceDirection);
              SysObj->SetSteeringAngle(-steeringValue);
	  
     } else{
     
       ALOGD("Guidance direction not recevid so no movemnt in guidance");
     }
    
     if(pdcautolearnstate==255){
     PDcHuProxRearRHSensState=255;
     PDcHuProxRearLHSensState=255;
     ALOGE("[%s] : PDC Auto learning failed so set obstacle detetction value to 255 means all regions will be updated %d",__func__,pdcautolearnstate);
     
     }
     
     if(PDcHuProxRearRHSensState<PDcHuProxRearLHSensState){
     
     zonevalue=PDcHuProxRearRHSensState;
     SysObj->setobstacleZoneDetectRange(zonevalue);
     
     }else{
     
     zonevalue=PDcHuProxRearLHSensState;
     SysObj->setobstacleZoneDetectRange(zonevalue);
     
     } 
   
     ALOGE("Guidance pdc obstacle detected value on left sensor %d and on right sensor %d",PDcHuProxRearLHSensState,PDcHuProxRearRHSensState);
    } 
   ALOGD("Guidance Done");
}


void EvsDisplay::initPDC(sp<android::Surface> mClientPDCsurface, int width, int height, int config){

    ALOGD("initPDC started %d %d %d",width,height,config);
    pdczone *pdcobj = pdczone::getInstance();
    PDcConfigState = 0;
    ANativeWindow* nativeWindow(mClientPDCsurface.get());
    pdcobj->pdcwindowinit(static_cast<EGLNativeWindowType>(nativeWindow),PDC_varient);

    switch (config) {
		case 0: rearSensors();// REAR only
			break;

		case 1: rearSensors();// Front and Rear
			frontSensors();
			break;
		case 2: frontSensors();// Front Only
			break;
		default:
			rearSensors();
			break;
    }
    
  
    while(PDcRunning){
        ALOGE("PDC Conifguration value is, %d",PDcConfigState);
        switch(PDcConfigState) {
	    case 0:
        case 1: 
        pdcobj->Draw2RearsensorPDC(PDcHuVisualZoneRearRHSensState,
                                               PDcHuVisualZoneRearLHSensState,pdcrearfault,pdcfrontfault);
		    ALOGV("PDC -- 2 Rear Sensors");
		    break;
	    case 3: pdcobj->Draw4RearsensorPDC(PDcHuVisualZoneRearRHSensState,
                                               PDcHuVisualZoneRearMidRHSensState,
                                               PDcHuVisualZoneRearMidLHSensState,
                                               PDcHuVisualZoneRearLHSensState);
		    ALOGV("PDC -- 4 Rear Sensors");
		    break;
	    case 5: pdcobj->Draw2RearS_2Fronts(PDcHuVisualZoneRearRHSensState,
                                               PDcHuVisualZoneRearLHSensState,
                                               PDcHuVisualZoneFrontRHSensState,
                                               PDcHuVisualZoneFrontLHSensState,pdcrearfault,pdcfrontfault);
		    ALOGV("PDC -- 2 Rear Sensors, 2 Front Sensors");
		    break;
	    case 7: pdcobj->Draw4RearS_2Fronts(PDcHuVisualZoneRearRHSensState,
                                               PDcHuVisualZoneRearMidRHSensState,
                                               PDcHuVisualZoneRearMidLHSensState,
                                               PDcHuVisualZoneRearLHSensState,
                                               PDcHuVisualZoneFrontRHSensState,
                                               PDcHuVisualZoneFrontLHSensState);
		    ALOGV("PDC -- 4 Rear Sensors, 2 Front Sensors");
		    break;
	    default: ALOGE("PDC Conifguration Invalid, %d",PDcConfigState);
		     break;
        }
    }
    ALOGD("PDC Done");
     
}

void EvsDisplay::rearSensors() {
        switch (RVCPDcHuRearNoOfSen)
        {
        case 0: // 2sensor
                if (PDcHuProxRearLHSensStateStatus == 0 &&
                    PDcHuProxRearRHSensStateStatus == 0) {
			PDCRear2zonestate = true;
			PDcConfigState = PDcConfigState + 1;		
                }
        break;
        case 1: // 3 sensor
		break;
        case 2: // 4 sensors
                if (PDcHuProxRearLHSensStateStatus == 0 &&
                    PDcHuProxRearMidLHSensStateStatus == 0 &&
                    PDcHuProxRearMidRHSensStateStatus == 0 &&
                    PDcHuProxRearRHSensStateStatus == 0) {
			PDCRear4zonestate = true;
			PDcConfigState = PDcConfigState + 3;
		}
        break;
        default:
        PDCRear2zonestate = true;
        PDcConfigState=1;
		break;
        }
}

void EvsDisplay::frontSensors() {
	switch (RVCPDcHuFrontNoOfSen) {
            case 0: // 2 sensors
                    if (PDcHuProxFrontRHSensStateStatus == 0 &&
                        PDcHuProxFrontLHSensStateStatus == 0) {
			    PDCFront2zonestate = true;
			    PDcConfigState = PDcConfigState + 4;
		    }
		    break;
	    default:
                break;
	}
}


bool EvsDisplay::subscribeToVHal() {
    if(pVHalService == NULL){
	  ALOGV("Not able to register VHAL service");
    } else {
	SubscribeOptions optionsData[] = 
    { 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::EPAS2__SteerAngEPAsDir_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::EPAS2__SteerAngEPAS_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC_HU_Event_Config_Info__PDcHuRearNoOfSen_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC_HU_Event_Config_Info__PDcHuFrontNoOfSen_RX_V), 
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneRearRHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneRearMidRHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneRearMidLHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneRearLHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneFrontRHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneFrontMidRHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneFrontMidLHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuVisualZoneFrontLHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
	    	{ 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcVariant_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
		    { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuFrontState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC2__PDcHuProxRearRHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC2__PDcHuProxRearMidRHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC2__PDcHuProxRearLHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC2__PDcHuProxRearMidLHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
		    { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC3__PDcHuProxFrontRHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
		    { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC3__PDcHuProxFrontLHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC3__PDcHuProxFrontMidRHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC3__PDcHuProxFrontMidLHSensStateStatus_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        }, 
		    { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcPresence_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC2__PDcHuProxRearRHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC2__PDcHuProxRearLHSensState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuFaultState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
        { 
            .propId = static_cast<int32_t>(VehicleProperty::PDC1__PDcHuFrontFaultState_RX_V),
            .flags = SubscribeFlags::EVENTS_FROM_CAR 
        },
    };
	 mVehicleCallback = new VehicleCallbackNotifier(this);
	 hidl_vec < SubscribeOptions > options;
    options.setToExternal(optionsData, arraysize(optionsData));
    StatusCode status = pVHalService->subscribe(mVehicleCallback, options);
    if (status != StatusCode::OK) {
        ALOGE("EvsDisplay :: PDC & Guidance VHAL subscription failed with code %d.", status);
        return false;
    }
	}
 
   ALOGD("PDC & Guidance VHAL subscription DONE");
	return true;
 
}
void EvsDisplay::getVehicleProperty(VehiclePropValue vHalPropInVal, VehiclePropValue& vHalPropOutVal) {

 
 std::lock_guard<std::mutex> lock(mAccessLock);
    if (mConfigService == nullptr)
    {
        ALOGW("EvsDisplay::getVehicleProperty()::mConfigService is null");
    }
    else
    {
        ALOGV("EvsDisplay::getVehicleProperty::propId = 0x%x start",vHalPropInVal.prop);
        memset(&finalPropVal,0,sizeof(finalPropVal));
		
		mConfigService->get(vHalPropInVal, fvhalCallback);      

    vHalPropOutVal = finalPropVal;
    ALOGW("EvsDisplay::getVehicleProperty end");

    }
}

void EvsDisplay::getGuidanceParameters(VehiclePropValue vHalPropInVal, VehiclePropValue& vHalPropOutVal) {


 std::lock_guard<std::mutex> lock(mAccessLock);
    if (pVHalService == nullptr) {
        ALOGW("EvsDisplay::getVehicleProperty()::mConfigService is null");
    } else {
        ALOGV("EvsDisplay::getVehicleProperty::propId = 0x%x start",vHalPropInVal.prop);
        memset(&finalPropVal,0,sizeof(finalPropVal));

        pVHalService->get(vHalPropInVal, fvhalCallback);

        vHalPropOutVal = finalPropVal;
        ALOGI("EvsDisplay::getGuidance Parameters done");

    }
}
    
bool EvsDisplay::RVC_PDCConfig(){

 VehiclePropValue reqPropVal = {},resultPropVal = {};
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_IOCIVI_PDC_REARNOOFSENSOR;
  getVehicleProperty(reqPropVal, resultPropVal);  
  RVCPDcHuRearNoOfSen=resultPropVal.value.int32Values[0];
  ALOGD("EvsDisplay :: [%s] CCF_IVI_IOCIVI_PDC_REARNOOFSENSOR propId=%#x value=%d", __func__, resultPropVal.prop,resultPropVal.value.int32Values[0]);
  
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_IOCIVI_PDC_FRONTNOOFSENSOR;
  getVehicleProperty(reqPropVal, resultPropVal);  
  RVCPDcHuFrontNoOfSen=resultPropVal.value.int32Values[0];
  ALOGD("EvsDisplay :: [%s] CCF_IVI_IOCIVI_PDC_FRONTNOOFSENSOR propId=%#x value=%d", __func__, resultPropVal.prop,resultPropVal.value.int32Values[0]);
  
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_IOCIVI_RVC_RVCOVERLAYTYPE;
  getVehicleProperty(reqPropVal, resultPropVal);  
  RvcOverlaytype=resultPropVal.value.int32Values[0];
  ALOGD("EvsDisplay :: [%s] CCF_IVI_IOCIVI_RVC_RVCOVERLAYTYPE propId=%#x value=%d", __func__, resultPropVal.prop,resultPropVal.value.int32Values[0]);
  
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_IOCIVI_RVC_RVCROTATION;
  getVehicleProperty(reqPropVal, resultPropVal);  
  Rvcrotataion=resultPropVal.value.int32Values[0];
  ALOGD("EvsDisplay :: [%s] CCF_IVI_IOCIVI_RVC_RVCROTATION propId=%#x value=%d", __func__, resultPropVal.prop,resultPropVal.value.int32Values[0]);
  
 
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_IOCIVI_RVC_RVCCAMTYP;
  getVehicleProperty(reqPropVal, resultPropVal);  
  Rvccamtype=resultPropVal.value.int32Values[0];
  ALOGD("EvsDisplay :: [%s] CCF_IVI_IOCIVI_RVC_RVCCAMTYP propId=%#x value=%d", __func__, resultPropVal.prop,resultPropVal.value.int32Values[0]);
  
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_IOCIVI_RVC_RVCCAMCALIB;
  getVehicleProperty(reqPropVal, resultPropVal);  
  RvcCamcalib=resultPropVal.value.int32Values[0];
  ALOGD("EvsDisplay :: [%s] CCF_IVI_IOCIVI_RVC_RVCCAMCALIB propId=%#x value=%d", __func__, resultPropVal.prop,resultPropVal.value.int32Values[0]);
  
  reqPropVal.prop = (int32_t) ConfigProperty::CCF_IVI_SOCIVIIC_HMI_VEHASSETID;
  getVehicleProperty(reqPropVal, resultPropVal);  
  PDC_varient=resultPropVal.value.stringValue.c_str();
  ALOGD("EvsDisplay :: [%s] CCF_IVI_SOCIVIIC_HMI_VEHASSETID propId=%#x value=%s", __func__, resultPropVal.prop,resultPropVal.value.stringValue.c_str());

  return true;

}

void EvsDisplay::removeOutputSurfaceLocked(bool shutdown) {
    if(!shutdown) {
        mClientSurface = nullptr;
    }
#ifdef VISION_CORE
    mVisionWriteThreadRunning = false;
    mVisionReadThreadRunning = false;
#endif
    mFrameThreadRunning = false;
    EvsEnumerator::removeDisplayForCamera(mInfo.displayId, mCameraId);
    setDisplayStateLocked(EvsDisplayState::NOT_VISIBLE);

#ifdef USE_HW_CONVERSION
    mConversionAdapter->stopStream();
    mConversionAdapter->close();
#endif

    if(!shutdown) {
        property_set("vendor.conf.evs.display.enabled", "0");
    }
}

bool EvsDisplay::deliverFrame(const BufferDesc& cameraBuffer) {
    std::lock_guard<std::mutex> lock(mAccessLock);
    ALOGD("EVSVision :: [%s] delivering camera frame", __func__);

    /*if (cameraBuffer.memHandle == nullptr) {
        ALOGD("received last frame");
        // Signal that the last frame has been received and the stream is stopped
        mFrameThreadRunning = false;
    } else*/ {
        // Do we already have a "ready" frame?
        if (mReadyBuffer >= 0) {
            // Send the previously saved buffer back to the camera unused
            sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);
            mCamera->doneWithFrame(mBuffers[mReadyBuffer], mIndex, true /*frameDrop*/);

            // We'll reuse the same ready buffer index
        } else if (mHeldBuffer >= 0) {
            // The client is holding a buffer, so use the other slot for "on deck"
            mReadyBuffer = 1 - mHeldBuffer;
        } else {
            // This is our first buffer, so just pick a slot
            mReadyBuffer = 0;
        }

        ALOGV("[%s] Idx=%d displayId=%s Ready=%d",__func__, cameraBuffer.bufferId, mInfo.displayId.c_str(), mReadyBuffer);
        // Save this frame until our client is interested in it
        mBuffers[mReadyBuffer] = cameraBuffer;
    }
#ifdef VISION_CORE
    return mVisionWriteThreadRunning;
#else
    return mFrameThreadRunning;
#endif
}

/**
 * FISH-EYE CORRECTION.
 * 
 * Vision Core module gets the fish-eye distorted camera input,
 * process it and return the distortion corrected image back to
 * EVS Display pipeline
 * 
 * Modified by knavjeet@visteon.com
 * 
 */
#ifdef VISION_CORE
void EvsDisplay::visionCore_writeBuffer() {
    ALOGD("EVSVision :: [%s] VisionCore Write thread START", __func__);
    mHeldBuffer = -1;
    sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);

    Vision *mVision = Vision::getInstance();

    while(mVisionWriteThreadRunning) {
        ALOGD("EVSVision :: [%s] VisionCore Write thread RUNNING", __func__);
        while (mVisionWriteThreadRunning &&
               mReadyBuffer < 0 &&
               !(mCamera == nullptr || mCamera.get() == nullptr) &&
               !(mVision == nullptr)) {
            ALOGV("EVSVision :: [%s] VisionCore collected mReadyBuffer not ready", __func__);
            usleep(10 * 1000);
        }

        if (!mVisionWriteThreadRunning) break;

        if (mHeldBuffer >= 0) {
            ALOGE("EVSVision :: [%s] Ignored call for new frame while Vision Core still holding the old one.", __func__);
        } else {
            std::lock_guard<std::mutex> lock(mAccessLock);
            // Move the ready buffer into the held position, and clear the ready position
            mHeldBuffer = mReadyBuffer;
            mReadyBuffer = -1;
        }
        
        const BufferDesc& cameraBuffer = mBuffers[mHeldBuffer];
        const VisionBufferDesc& visionBuffer = {cameraBuffer.bufferId, mCamera->getBuffer(cameraBuffer.bufferId)};

#ifdef DEBUG_FPS
        if (visionWriteFrameCnt == 0) {
            gettimeofday(&beginVisionWrite, NULL);
        }
#endif
        {
        std::unique_lock<std::mutex> lock(mAccessLock);
        cv.wait(lock, [](){return enableWrite;});
        enableWrite = DISABLE;
        enableRead = ENABLE;  
        lock.unlock(); 
        cv.notify_all();
        }

        // Write distorted frame to Vision Core
        if(mVisionWriteThreadRunning && !(mVision == nullptr)){
            if(mVision->writeBufferToGPU(visionBuffer) == true)
            {
                isVisionFrameReady=true;
            }
            else
            {
                isVisionFrameReady=false;
                ALOGE("EVSVision :: [%s]  write to GPU buffer unsuccessful", __func__);
                break;
            }
        }
        else{
            mVisionWriteThreadRunning = false;
            break;
        }

#ifdef DEBUG_FPS
        visionWriteFrameCnt++;
        if (visionWriteFrameCnt >= 60) {
            gettimeofday(&endVisionWrite, NULL);
            ALOGI("WRITE fps [%d]\n", (int)(60.0 / ((endVisionWrite.tv_sec * 1000 + endVisionWrite.tv_usec / 1000 - beginVisionWrite.tv_sec * 1000 - beginVisionWrite.tv_usec / 1000) * 1.0 / 1000)));
            visionWriteFrameCnt = 0;
        }
#endif
        // Send the buffer back to the underlying camera
        ALOGV("EVSVision :: [%s] calling doneWithFrame DisplayId=%s , mIndex = %d",__func__, mInfo.displayId.c_str(),mIndex);
        if(mCamera == nullptr || mCamera.get() == nullptr || mClientSurface == nullptr || mClientSurface.get() == nullptr) {
            ALOGD("[%s] No camera associated for display = %s",__func__, mInfo.displayId.c_str());
            mVisionWriteThreadRunning = false;
            mVisionReadThreadRunning = false;
            mFrameThreadRunning = false;
            break;
        }
        
        mCamera->doneWithFrame(cameraBuffer, mIndex);
        
        // Clear the held position
        if(mVisionWriteThreadRunning) {
            std::lock_guard<std::mutex> lock(mAccessLock);
            mHeldBuffer = -1;
        }
    }

    // Release both camera buffer positions
    if(mCamera != nullptr && mCamera.get() != nullptr) {
        for (int i = 0; i < 2; ++i) {
            mCamera->doneWithFrame(mBuffers[i], mIndex);
        }
    }

    ALOGD("EVSVision :: [%s] VisionCore Write thread END",__func__);
}

void EvsDisplay::visionCore_processNreadBuffer() {
    ALOGD("EVSVision :: [%s] VisionCore Read thread START", __func__);
    sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);
    Vision *mVision = Vision::getInstance();

    // ADDED : To avoid processing empty frame which results in green frame when RVC starts
    while(!isVisionFrameReady){
        if (!mVisionWriteThreadRunning) break;
        ALOGV("Waiting for write thread to upload first frame for distortion correction");
        usleep(2*1000);
    }

    while(mVisionReadThreadRunning) {
        ALOGD("EVSVision :: [%s] VisionCore Read thread RUNNING", __func__);
        if((mVision == nullptr) || !mFrameThreadRunning || !mVisionWriteThreadRunning) {
            ALOGD("EVSVision :: [%s] Stop Vision READ thread",__func__);
            mVisionReadThreadRunning = false;
            break;
        }

        if (!mVisionReadThreadRunning) break; 

#ifdef DEBUG_FPS
        if (visionReadFrameCnt == 0) {
            gettimeofday(&beginVisionRead, NULL);
        }
#endif
        {
        std::unique_lock<std::mutex> lock(mAccessLock);
        if (!cv.wait_for(lock, std::chrono::milliseconds(50), []{ return enableRead; })) {
            ALOGD("EVSVision :: [%s] Not ready to read", __func__);
            continue;
		}
        enableRead = DISABLE;
        enableWrite = ENABLE;
        lock.unlock();
        cv.notify_all();
        }

        if(mVisionReadThreadRunning){
            // Process and read undistorted frame from Vision Core
            const VisionBufferDesc& visionUndistortBuffer = mVision->processNReadBufferFromGPU();
            if(visionUndistortBuffer.buffer == nullptr) continue;
            
            // deliver undistorted frame data to be used by display
            auto result = deliverUndistortedFrame(visionUndistortBuffer);
            if(!result){
                mVisionReadThreadRunning = false;
                ALOGE("EVSVision :: [%s] Undistorted frame not delivered", __func__);
                break;
            }
        }
        else{
            ALOGE("EVSVision :: [%s] Vision Read thread is ending", __func__);
            break;
        }

#ifdef DEBUG_FPS
        visionReadFrameCnt++;
        if (visionReadFrameCnt >= 60) {
            gettimeofday(&endVisionRead, NULL);
            ALOGI("READ fps [%d]\n", (int)(60.0 / ((endVisionRead.tv_sec * 1000 + endVisionRead.tv_usec / 1000 - beginVisionRead.tv_sec * 1000 - beginVisionRead.tv_usec / 1000) * 1.0 / 1000)));
            visionReadFrameCnt = 0;
        }
#endif
        if(mCamera == nullptr || mCamera.get() == nullptr || mClientSurface == nullptr || mClientSurface.get() == nullptr){
            ALOGV("EVSVision :: [%s] Stop Vision READ thread as camera/clientSurface is not available",__func__);
            mVisionReadThreadRunning = false;
            break;
        }
    }
    ALOGD("EVSVision :: [%s] VisionCore Read thread END",__func__);
}

bool EvsDisplay::deliverUndistortedFrame(const VisionBufferDesc& camUndistortBuff) {
    std::lock_guard<std::mutex> lock(mAccessLock);
    ALOGD("EVSVision :: [%s] delivering visionCore undistorted frame to display", __func__);
    {
        // Do we already have a "ready" undistorted frame?
        if (mReadyUndistortBuffer >= 0) {
            // Send the previously saved undistorted frame unused back to the Vision Core
            // We'll reuse the same ready undistorted frame buffer index
            ALOGV("EVSVision :: [%s] Send the previously saved undistorted frame unused back to the Vision Core", __func__);
        } else if (mHeldUndistortBuffer >= 0) {
            ALOGV("EVSVision :: [%s] Display is holding a undistorted frame buffer, so use the other slot", __func__);
            mReadyUndistortBuffer = 1 - mHeldUndistortBuffer;
        } else {
            // This is our first undistorted frame buffer, so just pick a slot
            mReadyUndistortBuffer = 0;
        }

        mVisionBuffers[mReadyUndistortBuffer] = camUndistortBuff;
    }
    return mFrameThreadRunning;  
}

void EvsDisplay::collectUndistortedFrames()
{
    ALOGD("EVSVision :: [%s] Display thread START", __func__);
    mHeldUndistortBuffer = -1;
    sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);

    Vision *mVision = Vision::getInstance();

    while(mFrameThreadRunning) {
        ALOGD("EVSVision :: [%s] Display thread RUNNING", __func__);
        while (mFrameThreadRunning && mReadyUndistortBuffer < 0) {
            ALOGV("EVSVision :: [%s] display collected mReadyUndistortBuffer not ready", __func__);
            usleep(10 * 1000);
        }
        if (!mFrameThreadRunning) break;

        if((mVision == nullptr) || !mVisionReadThreadRunning || !mVisionWriteThreadRunning) {
            ALOGD("EVSVision :: [%s] Stop Display thread",__func__);
            mFrameThreadRunning = false;
            break;
        }

        if (mHeldUndistortBuffer >= 0) {
            ALOGE("EVSVision :: [%s] Ignored call for new frame while still holding the old one.", __func__);
        } else {
            std::lock_guard<std::mutex> lock(mAccessLock);
            // Move the ready buffer into the held position, and clear the ready position
            mHeldUndistortBuffer = mReadyUndistortBuffer;
            mReadyUndistortBuffer = -1;
        }

        const VisionBufferDesc& visionBuffer = mVisionBuffers[mHeldUndistortBuffer];
        deliverUndistortedFrameInternal(visionBuffer);

        if(mCamera == nullptr || mCamera.get() == nullptr) {
            ALOGD("[%s] No camera associated for display = %s",__func__, mInfo.displayId.c_str());
            mFrameThreadRunning = false;
            break;
        }

        // Clear the held position
        if(mFrameThreadRunning) {
            std::lock_guard<std::mutex> lock(mAccessLock);
            mHeldUndistortBuffer = -1;
        }
    }
    ALOGD("EVSVision :: [%s] Display thread END", __func__);
}

#else // Default EVSDisplay Implementation

void EvsDisplay::collectFrames() {
    mHeldBuffer = -1;
    sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);

    while(mFrameThreadRunning) {
        while (mFrameThreadRunning && mReadyBuffer < 0) {
            usleep(10 * 1000);
            ALOGV("display collected mReadyBuffer not ready");
        }
        if (!mFrameThreadRunning) break;

        if (mHeldBuffer >= 0) {
            ALOGE("Ignored call for new frame while still holding the old one.");
        } else {
            std::lock_guard<std::mutex> lock(mAccessLock);

            // Move the ready buffer into the held position, and clear the ready position
            mHeldBuffer = mReadyBuffer;
            mReadyBuffer = -1;
        }
        const BufferDesc& cameraBuffer = mBuffers[mHeldBuffer];
        ALOGV("EvsDisplay[%s] idx=%d, DisplayId=%s, held=%d", __func__, cameraBuffer.bufferId, mInfo.displayId.c_str(), mHeldBuffer);
        deliverFrameInternal(cameraBuffer);

        // Send the buffer back to the underlying camera
        ALOGV("calling doneWithFrame DisplayId=%s , mIndex = %d",mInfo.displayId.c_str(),mIndex);
        if(mCamera == nullptr || mCamera.get() == nullptr) {
            ALOGD("[%s] No camera associated for display = %s",__func__, mInfo.displayId.c_str());
            mFrameThreadRunning = false;
            break;
        }
        mCamera->doneWithFrame(cameraBuffer, mIndex);

        // Clear the held position
        if(mFrameThreadRunning) {
            std::lock_guard<std::mutex> lock(mAccessLock);
            mHeldBuffer = -1;
        }

    }
    ALOGV("collectFrames thread closed");
    if(mCamera != nullptr && mCamera.get() != nullptr) {
        for (int i = 0; i < 2; ++i) {
            mCamera->doneWithFrame(mBuffers[i], mIndex);
        }
    }
}
#endif // VISION_CORE

#ifdef VISION_CORE
bool EvsDisplay::deliverUndistortedFrameInternal(const VisionBufferDesc& camUndistortBuff) {
#else
bool EvsDisplay::deliverFrameInternal(const BufferDesc& cameraBuffer) {
    ALOGV("%s Camera width=%u, height=%u, format=%u, stride=%u, pixelSize=%u", __func__,
            cameraBuffer.width, cameraBuffer.height,
            cameraBuffer.format, cameraBuffer.stride,
            cameraBuffer.pixelSize);
#endif

#ifdef DEBUG_FPS
    if (displayFrameCnt == 0) {
        gettimeofday(&displayBegin, NULL);
    }
#endif

    if (mClientSurface == nullptr || mClientSurface.get() == nullptr) {
        ALOGI("removeSurface: producer is null for display=%s",mInfo.displayId.c_str());
        removeOutputSurfaceLocked();
        return false;
    }

    sp<EvsV4lCamera> mCamera = EvsEnumerator::getEvsCameraById(mCameraId);
#ifdef VISION_CORE
    const void* cameraData = camUndistortBuff.buffer;
#else
    const void* cameraData = mCamera->getBuffer(cameraBuffer.bufferId);
#endif

    if (cameraData != nullptr) {
        ANativeWindow_Buffer displayBuffer;
        android::status_t status = mClientSurface->lock(&displayBuffer, nullptr);
        if (status != NO_ERROR) {
            ALOGE("fillSurface: failed to lock buffer for display=%s (%d)",mInfo.displayId.c_str() , status);
            //std::lock_guard<std::mutex> lock(mAccessLock);
           // removeOutputSurfaceLocked();
            return false;
        }
        ALOGV("%s Display width=%u, height=%u, format=%u, stride=%u", __func__,
                displayBuffer.width, displayBuffer.height,
                displayBuffer.format, displayBuffer.stride);

#ifdef USE_HW_SCALING
        if (mClientStride == displayBuffer.stride) {
            int errorMdp = mConversionAdapter->convertFrame(
#ifndef VISION_CORE
                cameraBuffer.bufferId, cameraData,
                cameraBuffer.bufferId, displayBuffer.bits);
#else
                camUndistortBuff.bufferId, cameraData,
                camUndistortBuff.bufferId, displayBuffer.bits);
#endif
            if (errorMdp) {
                mConversionAdapter->close();
                usleep(5 * 1000);
                mConversionAdapter->open();
                mClientStride = displayBuffer.stride;
                mClientWidth  = displayBuffer.width;
                mClientHeight = displayBuffer.height;
                mConversionAdapter->setFormat(mCamera->getWidth(), mCamera->getHeight(), mCamera->getFormat(),
                    displayBuffer.stride, displayBuffer.height, V4L2_PIX_FMT_RGB24);
                mConversionAdapter->startStream();
            }
        } else {
            if (mConversionAdapter->isOpen()) {
                ALOGD("Resizing for new dimension, %dx%d, stride=%u",
                        displayBuffer.width, displayBuffer.height, displayBuffer.stride);
                mConversionAdapter->close();
                usleep(2 * 1000);
                mConversionAdapter->open();
                mClientStride = displayBuffer.stride;
                mClientWidth  = displayBuffer.width;
                mClientHeight = displayBuffer.height;
                mConversionAdapter->setFormat(mCamera->getWidth(), mCamera->getHeight(), mCamera->getFormat(),
                    displayBuffer.stride, displayBuffer.height, V4L2_PIX_FMT_RGB24);
                mConversionAdapter->startStream();
            }
        }

#ifdef WRITE_TO_FILE
        static int count_frame=0;
        if(count_frame < 200 && ((count_frame % 10) == 0)) {
              char file_name[50];
              FILE *fp;
              sprintf(file_name, "/data/vendor/evs/src_frame%d.png", count_frame);

              ALOGE("create %s", file_name);
              if ((fp = fopen(file_name, "w")) == NULL)
                  ALOGE("create %s failed", file_name);
              else{
                  fwrite((uint8_t *)srcPixels,cameraBuffer.stride*cameraBuffer.height*3, 1, fp);
                 fclose(fp);
                }
          }
          count_frame++;
#endif // WRITE_TO_FILE
#else
        int r = libyuv::ARGBScale(reinterpret_cast<uint8_t*>(srcPixels),
                cameraBuffer.stride * 4, // src_stride_argb
                cameraBuffer.width, // src_width,
                cameraBuffer.height, // src_height,
                reinterpret_cast<uint8_t*>(displayBuffer.bits), // dst_argb,
                displayBuffer.stride * 4, // dst_stride_argb,
                displayBuffer.width, // dst_width,
                displayBuffer.height, // dst_height,
                libyuv::kFilterNone); // filtering
        if (r != 0) {
            ALOGE("Conversion failed %d", r);
        }
#endif // USE_HW_SCALING
        mClientSurface->unlockAndPost();

#ifdef DEBUG_FPS
    displayFrameCnt++;
    if (displayFrameCnt >= 60) {
        gettimeofday(&displayEnd, NULL);
        ALOGE("Display[%s] fps [%d]\n",mInfo.displayId.c_str(), (int)(60.0 / ((displayEnd.tv_sec * 1000 + displayEnd.tv_usec / 1000 - displayBegin.tv_sec * 1000 - displayBegin.tv_usec / 1000) * 1.0 / 1000)));
        displayFrameCnt = 0;
    }
#endif
    } else {
        ALOGE("NO camera buffer");
    }

    return true;
}
/**
 * This call tells the display that the buffer is ready for display.
 * The buffer is no longer valid for use by the client after this call.
 */
Return<EvsResult> EvsDisplay::returnTargetBufferForDisplay(const BufferDesc& buffer)  {
    ALOGV("returnTargetBufferForDisplay %p", buffer.memHandle.getNativeHandle());
    if (mClientSurface != nullptr) {
        deliverFrame(buffer);
        return EvsResult::OK;
    }

    std::lock_guard<std::mutex> lock(mAccessLock);
    // Nobody should call us with a null handle
    if (!buffer.memHandle.getNativeHandle()) {
        ALOGE ("returnTargetBufferForDisplay called without a valid buffer handle.\n");
        return EvsResult::INVALID_ARG;
    }
    if (buffer.bufferId != mBuffer.bufferId) {
        ALOGE ("Got an unrecognized frame returned.\n");
        return EvsResult::INVALID_ARG;
    }
    if (!mFrameBusy) {
        ALOGE ("A frame was returned with no outstanding frames.\n");
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }

    mFrameBusy = false;

    // If we've been displaced by another owner of the display, then we can't do anything else
    if (mRequestedState == EvsDisplayState::DEAD) {
        return EvsResult::OWNERSHIP_LOST;
    }

    // If we were waiting for a new frame, this is it!
    if (mRequestedState == EvsDisplayState::VISIBLE_ON_NEXT_FRAME) {
        mRequestedState = EvsDisplayState::VISIBLE;
        mGlWrapper.showWindow();
    }

    // Validate we're in an expected state
    if (mRequestedState != EvsDisplayState::VISIBLE) {
        // Not sure why a client would send frames back when we're not visible.
        ALOGW ("Got a frame returned while not visible - ignoring.\n");
    } else {
        // Update the texture contents with the provided data
        if (!mGlWrapper.updateImageTexture(mBuffer)) {
            return EvsResult::UNDERLYING_SERVICE_ERROR;
        }

        // Put the image on the screen
        mGlWrapper.renderImageToScreen();
    }

    return EvsResult::OK;
}



std::string EvsDisplay::toString(const char* indent) {
    std::string buffer;
    std::string double_indent(indent);
    double_indent += indent;

    const auto timeElapsedMs = android::uptimeMillis() - mTimeCreatedMs;
    StringAppendF(&buffer, "%sCreated: @%" PRId64 " (elapsed %" PRId64 " ms)\n",
                           indent, mTimeCreatedMs, timeElapsedMs);


#ifdef USE_HW_SCALING
    StringAppendF(&buffer, "%sHardware scaling ENABLED\n", indent);
#else
    StringAppendF(&buffer, "%sHardware scaling DISABLED\n", indent);
#endif

    StringAppendF(&buffer,
           "%sResolution: %ux%u, stride=%u\n",
           indent, mClientWidth, mClientHeight, mClientStride
       );

    StringAppendF(&buffer,
           "%sState: %u\n"
           "%sCamera: %s\n"
           "%sFrameThreadRunning: %s\n"
           "%sFrameBusy: %u\n"
           "%sHeldBuffer: %u\n"
           "%sReadyBuffer: %u\n",
           indent, mRequestedState,
           indent, mCameraId.c_str(),
           indent, mFrameThreadRunning ? "true" : "false",
           indent, mFrameBusy,
           indent, mHeldBuffer,
           indent, mReadyBuffer
       );

    StringAppendF(&buffer,
           "%sBuffers: %u\n", indent, static_cast<int>(sizeof(mBuffers)/sizeof(BufferDesc)));
    int idx = 0;
    for (auto&& rec : mBuffers) {
        StringAppendF(&buffer, "%s[%d] id=%u\n",
                double_indent.c_str(), idx, rec.bufferId);
        idx++;
    }

    return buffer;
}


Return<void> VehicleCallbackNotifier::onPropertySet(__attribute__((unused)) const VehiclePropValue& propValue) {

        ALOGV("onPropertySet Callback entered in EVS %d",propValue.prop);
        //TODO: Notify callback propValue to client
        return Void();
}

Return<void> VehicleCallbackNotifier::onPropertySetError(__attribute__((unused)) ::android::hardware::automotive::vehicle::V2_0::StatusCode errorCode,__attribute__((unused))  int32_t propId,__attribute__((unused)) int32_t areaId) {

        ALOGV("onPropertySetError Callback entered in EVS %d %d %d ",errorCode,propId,areaId);
        //TODO: Notify callback errorcode to client
        return Void();
}

void processVhalProperty(VehiclePropValue propValue) {
 ALOGV("EvsDisplay processVhalProperty of Guidance and PDC");
    if (propValue.status != VehiclePropertyStatus::AVAILABLE) {
        ALOGE("EvsDisplay :: [%s] propId=%#x status not Valid, returning.", __func__, propValue.prop);
        return;
    }
     switch (propValue.prop) {
    case (int32_t) VehicleProperty::EPAS2__SteerAngEPAS_RX_V:
        ALOGV("EvsDisplay :: [%s] EPAS2__SteerAngEPAS_RX_V propId=%#x value=%f", __func__, propValue.prop,propValue.value.floatValues[0]);
        steeringValue= propValue.value.floatValues[0];
        break;
    case (int32_t) VehicleProperty::EPAS2__SteerAngEPAsDir_RX_V:
        ALOGV("EvsDisplay :: [%s] EPAS2__SteerAngEPAsDir_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        GuidanceDirection= propValue.value.int32Values[0];
        break;
    case (int32_t) VehicleProperty::PDC_HU_Event_Config_Info__PDcHuRearNoOfSen_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC_HU_Event_Config_Info__PDcHuRearNoOfSen_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuRearNoOfSen=propValue.value.int32Values[0];
        break;

    case (int32_t) VehicleProperty::PDC_HU_Event_Config_Info__PDcHuFrontNoOfSen_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC_HU_Event_Config_Info__PDcHuFrontNoOfSen_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuFrontNoOfSen=propValue.value.int32Values[0];
        break;
    
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearRHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneRearRHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuVisualZoneRearRHSensState=propValue.value.int32Values[0];
        break;
    
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearMidRHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneRearMidRHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuVisualZoneRearMidRHSensState=propValue.value.int32Values[0];
        break;
        
        
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearMidLHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneRearMidLHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuVisualZoneRearMidLHSensState=propValue.value.int32Values[0];
        break;
    
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearLHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneRearLHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuVisualZoneRearLHSensState=propValue.value.int32Values[0];
        break;
        
        
        
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontRHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneRearRHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuVisualZoneFrontRHSensState=propValue.value.int32Values[0];
       
        break;
    
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontMidRHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneFrontMidRHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuVisualZoneFrontMidRHSensState=propValue.value.int32Values[0];
        break;
        
     case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontMidLHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneFrontMidLHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
      PDcHuVisualZoneFrontMidLHSensState=propValue.value.int32Values[0];
        break;
    
    case (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontLHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuVisualZoneFrontLHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuVisualZoneFrontLHSensState=propValue.value.int32Values[0];
        break; 
        
     case (int32_t) VehicleProperty::PDC1__PDcVariant_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcVariant_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcVariant=propValue.value.int32Values[0];
        break;        
    
    case (int32_t) VehicleProperty::PDC1__PDcHuState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuState=propValue.value.int32Values[0];
        break; 
        
        
    case (int32_t) VehicleProperty::PDC1__PDcHuFrontState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC1__PDcHuFrontState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuFrontState=propValue.value.int32Values[0];
        break;
    
    case (int32_t) VehicleProperty::PDC2__PDcHuProxRearRHSensStateStatus_RX_V:
        ALOGE("EvsDisplay :: [%s] PDC2__PDcHuProxRearRHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuProxRearRHSensStateStatus=propValue.value.int32Values[0];
        break; 
        
    case (int32_t) VehicleProperty::PDC2__PDcHuProxRearMidRHSensStateStatus_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC2__PDcHuProxRearMidRHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuProxRearMidRHSensStateStatus=propValue.value.int32Values[0];
        break;  
        
     case (int32_t) VehicleProperty::PDC2__PDcHuProxRearLHSensStateStatus_RX_V:
        ALOGE("EvsDisplay :: [%s] PDC2__PDcHuProxRearLHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuProxRearLHSensStateStatus=propValue.value.int32Values[0];
        break; 
        
          
     case (int32_t) VehicleProperty::PDC2__PDcHuProxRearMidLHSensStateStatus_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC2__PDcHuProxRearMidLHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuProxRearMidLHSensStateStatus=propValue.value.int32Values[0];
        break; 
        
      case (int32_t) VehicleProperty::PDC3__PDcHuProxFrontRHSensStateStatus_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC3__PDcHuProxFrontRHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuProxFrontRHSensStateStatus=propValue.value.int32Values[0];
        break; 
        
        case (int32_t) VehicleProperty::PDC3__PDcHuProxFrontLHSensStateStatus_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC3__PDcHuProxFrontLHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuProxFrontLHSensStateStatus=propValue.value.int32Values[0];
        break;   
        
        
        case (int32_t) VehicleProperty::PDC3__PDcHuProxFrontMidRHSensStateStatus_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC3__PDcHuProxFrontMidRHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuProxFrontMidRHSensStateStatus=propValue.value.int32Values[0];
        break;
        
        case (int32_t) VehicleProperty::PDC3__PDcHuProxFrontMidLHSensStateStatus_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC3__PDcHuProxFrontMidLHSensStateStatus_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
       PDcHuProxFrontMidLHSensStateStatus=propValue.value.int32Values[0];
        break;
        
        case (int32_t) VehicleProperty::PDC1__PDcPresence_RX_V:
        ALOGE("EvsDisplay :: [%s] PDC1__PDcPresence_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcPresence=propValue.value.int32Values[0];
        break; 
        
        case (int32_t) VehicleProperty::PDC2__PDcHuProxRearRHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC2__PDcHuProxRearRHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuProxRearRHSensState=propValue.value.int32Values[0];
        break;
         
        case (int32_t) VehicleProperty::PDC2__PDcHuProxRearLHSensState_RX_V:
        ALOGV("EvsDisplay :: [%s] PDC2__PDcHuProxRearLHSensState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        PDcHuProxRearLHSensState=propValue.value.int32Values[0];
        break;     
        
        case (int32_t) VehicleProperty::PDC1__PDcHuFaultState_RX_V:
        ALOGE("EvsDisplay :: [%s] PDC1__PDcHuFaultState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        pdcrearfault=propValue.value.int32Values[0];
        break;   
        
        case (int32_t) VehicleProperty::PDC1__PDcHuFrontFaultState_RX_V:
        ALOGE("EvsDisplay :: [%s] PDC1__PDcHuFrontFaultState_RX_V propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        pdcfrontfault=propValue.value.int32Values[0];
        break;     
        
        case (int32_t) VehicleProperty::VHAL_AL_PDC_LEARNING_INFO:
        ALOGE("EvsDisplay :: [%s] VHAL_AL_PDC_LEARNING_INFO propId=%#x value=%d", __func__, propValue.prop,propValue.value.int32Values[0]);
        pdcautolearnstate=propValue.value.int32Values[0];
        break;
                      
        default:
        ALOGE("EvsDisplay :: [%s] Unknown RVC+PDC propId=%#x", __func__, propValue.prop);
        break;
    }


}

Return<void> VehicleCallbackNotifier::onPropertyEvent(const hidl_vec<VehiclePropValue> & values) {
    for (uint32_t index = 0; index < values.size(); index++) {
        VehiclePropValue parameter = values[index];
        ALOGV("RVC+PDC :: [%s] propId=%#x", __func__, parameter.prop);
        processVhalProperty(parameter);
    }
    return Return<void>();
}
bool EvsDisplay::unsubscribeTOVhal() {
     if(pVHalService == NULL){
	  ALOGV("Not able to register VHAL service");
    } else {
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::EPAS2__SteerAngEPAS_RX_V);   
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC_HU_Event_Config_Info__PDcHuRearNoOfSen_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC_HU_Event_Config_Info__PDcHuFrontNoOfSen_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearRHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearMidRHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearMidLHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneRearLHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontRHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontMidRHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontMidLHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuVisualZoneFrontLHSensState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcVariant_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcHuFrontState_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC2__PDcHuProxRearRHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC2__PDcHuProxRearMidRHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC2__PDcHuProxRearLHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC2__PDcHuProxRearMidLHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC3__PDcHuProxFrontRHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC3__PDcHuProxFrontLHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC3__PDcHuProxFrontMidRHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC3__PDcHuProxFrontMidLHSensStateStatus_RX_V);
 pVHalService->unsubscribe(mVehicleCallback, (int32_t) VehicleProperty::PDC1__PDcPresence_RX_V);
	}
 
   ALOGD("PDC & Guidance VHAL unsubscription DONE");
	return true;
 
}


} // namespace implementation
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
