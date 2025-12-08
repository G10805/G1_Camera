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
#include "EvsAISCamera.h"
#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>
#include <gui/bufferqueue/1.0/H2BGraphicBufferProducer.h>
#include <gui/Surface.h>
#include <ui/GraphicBuffer.h>
#include <string.h>
#include <sys/resource.h>
#include <cutils/sched_policy.h>
#include <gralloc_priv.h>
#include <jpeglib.h>
#include <SystemRVCAnim.hpp>
#ifndef USE_HW_SCALING
#include "libyuv.h"
#include <gui/ISurfaceComposer.h>
#include <gui/Surface.h>
#include <gui/SurfaceComposerClient.h>

#endif

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {
using android::base::GetProperty;
using ::android::hardware::graphics::bufferqueue::V1_0::utils::H2BGraphicBufferProducer;
using ::android::hardware::Void;
sp<SurfaceComposerClient> mFlingers;
sp<SurfaceControl> mFlingerSurfaceControls;
sp<Surface> mFlingerSurfaces;
int EvsDisplay::screenshotVar = 0;
void RvcGuidance();
float steeringValue;
android::sp<IVehicle>   pVHalService;
sp<IVehicleCallback> mVehicleCallback;

void getVehiclePropCallback(StatusCode, const VehiclePropValue&);
std::function <void (StatusCode, const VehiclePropValue&)> fvhalCallback = getVehiclePropCallback;
VehiclePropValue propVal;

void getVehiclePropCallback(StatusCode status, const VehiclePropValue& propValue) {
    if(status == StatusCode::NOT_AVAILABLE){
        ALOGI("EvsDisplay::getVehiclePropCallback::status not available");

    } else if( status == StatusCode::OK){
        ALOGV("EvsDisplay::getVehiclePropCallback::propId = 0x%x start", propValue.prop);
    }
    propVal = propValue;
    return;
}


EvsDisplay::EvsDisplay() {
    EvsDisplay(PRIMARY_DISPLAY_ID);
}

EvsDisplay::EvsDisplay(const char *displayName) {
    ALOGD("EvsDisplay[%s] instantiated", displayName);

    // Set up our self description
    // NOTE:  These are arbitrary values chosen for testing
    mInfo.displayId             = displayName;
    mInfo.vendorFlags           = 3870;
    mHeldBuffer = -1;
    mReadyBuffer = -1;
    GuidaneRunning=false;
}

EvsDisplay::~EvsDisplay() {
    ALOGD("EvsDisplay[%s] being destroyed, Index=%d", mInfo.displayId.c_str(), mIndex);
    forceShutdown();
}


/**
 * This gets called if another caller "steals" ownership of the display
 */
void EvsDisplay::forceShutdown()
{
    {
    ALOGD("EvsDisplay[%s] forceShutdown()", mInfo.displayId.c_str());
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
    ALOGD("Display mFrameThread waiting");
    if (mFrameThread.joinable()) {
        mFrameThread.join();
    }
    ALOGD("Display mFrameThread joined");
    if (mScreenshotThread.joinable()) {
        ALOGD("processScreenshot thread joined in forceshutdown");
        mScreenshotThread.join();
    }
    ALOGD("guidance mFrameThread waiting");
    if (mFrameThread1.joinable()) {
        mFrameThread1.join();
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

    return mRequestedState;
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
        BufferDesc_1_0 nullBuff = {};
        _hidl_cb(nullBuff);
        return Void();
    }
    if (mClientSurface != nullptr) {
        ALOGE("Rejecting buffer request as buffer is created by client.");
        BufferDesc_1_0 nullBuff = {};
        _hidl_cb(nullBuff);
        return Void();
    }

   
    if (!mBuffer.memHandle) {
        
        if (!mGlWrapper.initialize()) {
            
            ALOGE("Failed to initialize GL display");
            BufferDesc_1_0 nullBuff = {};
            _hidl_cb(nullBuff);
            return Void();
        }

       
        mBuffer.width       = mGlWrapper.getWidth();
        mBuffer.height      = mGlWrapper.getHeight();
        mBuffer.format      = HAL_PIXEL_FORMAT_RGBA_8888;
        mBuffer.usage       = GRALLOC_USAGE_HW_RENDER | GRALLOC_USAGE_HW_COMPOSER;
        mBuffer.bufferId    = 0x3870;  // Arbitrary magic number for self recognition
        mBuffer.pixelSize   = 4;

       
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
            BufferDesc_1_0 nullBuff = {};
            _hidl_cb(nullBuff);
            mGlWrapper.shutdown();
            return Void();
        }
        if (!handle) {
            ALOGE("We didn't get a buffer handle back from the allocator");
            BufferDesc_1_0 nullBuff = {};
            _hidl_cb(nullBuff);
            mGlWrapper.shutdown();
            return Void();
        }

        mBuffer.memHandle = handle;
        ALOGD("Allocated new buffer %p with stride %u",
              mBuffer.memHandle.getNativeHandle(), mBuffer.stride);
        mFrameBusy = false;
    }

   
    if (mFrameBusy) {
        
        ALOGE("getTargetBuffer called while no buffers available.");
        BufferDesc_1_0 nullBuff = {};
        _hidl_cb(nullBuff);
        return Void();
    } else {
       
        mFrameBusy = true;

       
        ALOGV("Providing display buffer handle %p as id %d",
              mBuffer.memHandle.getNativeHandle(), mBuffer.bufferId);
        _hidl_cb(mBuffer);
        return Void();
    }
}

Return<EvsResult> EvsDisplay::setOutputSurface(const CameraDesc& cameraId, const sp<HGraphicBufferProducer>& producer) {
    std::lock_guard<std::mutex> lock(mAccessLock);
    bool isRemove = (producer == nullptr || producer.get() == nullptr);
    ALOGD("setOutputSurface: display = %s, camera = %s,  %s",mInfo.displayId.c_str(), cameraId.v1.cameraId.c_str(), isRemove? "remove":"add");

    if(!isRemove && mSurfaceAlreadySet) {
        ALOGW("EvsDisplay::setOutputSurface: surface already set, ignoring call");
        return EvsResult::INVALID_ARG;
    }

    if (!isRemove) {
        setpriority(PRIO_PROCESS, 0, -19);
        //set_sched_policy(0, SP_TOP_APP);
    }  else {
        mSurfaceAlreadySet = false;
    }

    mCameraId = cameraId.v1.cameraId;

    if (mFrameThread.joinable()) {
        ALOGD("[%s]  Before mFrameThread join", __func__);
        mFrameThreadRunning = false;
        cv_frame.notify_one();
        mFrameThread.join();
        ALOGD("[%s]  After mFrameThread join", __func__);
    }
     
     

    if (isRemove) {
        ALOGI("removeSurface: producer cleared for display=%s, camera=%s", mInfo.displayId.c_str(), cameraId.v1.cameraId.c_str());
        removeOutputSurfaceLocked();
        return EvsResult::INVALID_ARG;
    }

    sp<BGraphicBufferProducer> gbp = new H2BGraphicBufferProducer(producer);
    if (gbp == nullptr || gbp.get() == nullptr) {
        ALOGD("removeSurface: gbp lost for display=%s, camera=%s",mInfo.displayId.c_str(), cameraId.v1.cameraId.c_str());
        removeOutputSurfaceLocked();
        return EvsResult::OWNERSHIP_LOST;
    }
    
    mReadyBuffer = -1;
    EvsEnumerator::putDisplayForCamera(mInfo.displayId, cameraId.v1.cameraId.c_str());

    mClientSurface = new android::Surface(gbp, /*controlledByApp*/ true);
    ANativeWindow* nativeWindow(mClientSurface.get());

    sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(mCameraId);
    if(mCameraId == "/dev/video16" || mCameraId == "/dev/video17"){
        int32_t actualFeedHeight = (static_cast<int32_t>(mCamera->getHeight()));
        android_native_rect_t rect = {0, 14, static_cast<int32_t>(mCamera->getWidth()), actualFeedHeight};
        native_window_set_crop(nativeWindow, &rect);
    }
    ANativeWindow_setBuffersGeometry(nativeWindow, mCamera->getWidth(), mCamera->getHeight(), HAL_PIXEL_FORMAT_CbYCrY_422_I);
    
   /* ANativeWindow_Buffer displayBuffer;
    android::status_t status = mClientSurface->lock(&displayBuffer, nullptr);
    if (status != NO_ERROR) {
        ALOGE("removeSurface: failed set format, display=%s (%d)",mInfo.displayId.c_str() , status);
        return EvsResult::OWNERSHIP_LOST;
    }
    ALOGD("%s Display %ux%u stride:%u, format:%u", __func__,
                        displayBuffer.width, displayBuffer.height,
                        displayBuffer.stride, displayBuffer.format);
    mClientSurface->unlockAndPost();
*/
    mSurfaceAlreadySet = true;
    mFrameThreadRunning = true;
    mFrameThread = std::thread([this](){ collectFrames(); });

    return setDisplayStateLocked(EvsDisplayState::VISIBLE);
}

Return<EvsResult> EvsDisplay::setGuidanceSurface(const sp<HGraphicBufferProducer>& rvcguidanceproducer){
 //std::lock_guard<std::mutex> lock(mAccessLock);
 SystemRVCAnim *SysObj=SystemRVCAnim::getInstance();
     ALOGD("evs hal rvcguidance setGuidanceSurface");
  
   if (mFrameThread1.joinable()) {
        ALOGD("[%s]  Before mFrameThread1 join", __func__);
         GuidaneRunning=false; 
        mFrameThread1.join();
        ALOGD("[%s]  After mFrameThread1 join", __func__);
    }
    if (rvcguidanceproducer == nullptr || rvcguidanceproducer.get() == nullptr) { 
        ALOGI("removeSurface: Guidanceproducer cleared ");
    	  SysObj->ClearGuidanceResource();
        return EvsResult::INVALID_ARG;
         
    }
    
 sp<BGraphicBufferProducer> gbprvc = new H2BGraphicBufferProducer(rvcguidanceproducer);
    if (gbprvc == nullptr || gbprvc.get() == nullptr) {
        ALOGD("removeSurface: gbprvc lost ");
        return EvsResult::OWNERSHIP_LOST;
    }
    mClientGuidanceSurface = new android::Surface(gbprvc, /*controlledByApp*/ true);
    GuidaneRunning=true;
     mFrameThread1 = std::thread(&EvsDisplay::initRVCGuidance,this,mClientGuidanceSurface);

     return EvsResult::OK;

}

void EvsDisplay::initRVCGuidance(sp<android::Surface> mClientGuidanceSurface)
{

    int variant;
    pVHalService = android::hardware::automotive::vehicle::V2_2::IVehicle::getService();
    if(pVHalService == NULL){
	  ALOGV("Not able to register VHAL service");
	  variant = 0;
    } else {
        const auto PROP = (int32_t)VehicleProperty::ABSOLUTE_ANGLE_V;
    	mVehicleCallback = new VehicleCallbackNotifier(this);
    	hidl_vec<SubscribeOptions> options = {
        	SubscribeOptions{.propId = PROP, .flags = SubscribeFlags::EVENTS_FROM_CAR}};

    	StatusCode res = pVHalService->subscribe(mVehicleCallback, options);

	VehiclePropValue reqPropVal = {},resultPropVal = {};
    	reqPropVal.prop = (int32_t) VehicleProperty::S220_HW_VARIANT_INFO_RESP_TO_HOST_V;
	ALOGE("RVC Guidance getVehicleProperty::propId = 0x%x start",reqPropVal.prop);
	memset(&propVal,0,sizeof(propVal));
        pVHalService->get(reqPropVal, fvhalCallback);
        resultPropVal = propVal;
	variant = resultPropVal.value.int32Values[0];
	if(variant == 1 && mCameraId == "/dev/video17"){//W502 FVC
	    variant = 33;
	}
	ALOGI("RVC Guidance Vehicle Variant Info: %d", variant);
    }
    ALOGD("initRVCGuidance start thred ");
    ANativeWindow* nativeWindow(mClientGuidanceSurface.get());
    sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(mCameraId);
    native_window_set_buffers_format(nativeWindow, HAL_PIXEL_FORMAT_RGBA_8888);
    SystemRVCAnim *SysObj=SystemRVCAnim::getInstance();
    SysObj->initWindow(static_cast<EGLNativeWindowType>(nativeWindow),variant);
    //SysObj->Testangle();
    while(GuidaneRunning)
    {
    SysObj->SetSteeringAngle(steeringValue);
    ALOGV("Rvc Guidance steering value, Value: %f",steeringValue);
    }

}

void EvsDisplay::removeOutputSurfaceLocked(bool shutdown) {
    if(!shutdown) {
        mClientSurface = nullptr;
    }
    mFrameThreadRunning = false;
    EvsEnumerator::removeDisplayForCamera(mInfo.displayId, mCameraId);
    setDisplayStateLocked(EvsDisplayState::NOT_VISIBLE);

}

bool EvsDisplay::deliverFrame(const BufferDesc_1_0& cameraBuffer) {
    std::lock_guard<std::mutex> lock(mFrameProcessLock);
    {
        if (mReadyBuffer >= 0) {
            // Send the previously saved buffer back to the camera unused
            sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(mCameraId);
            mCamera->doneWithFrame(mBuffers[mReadyBuffer], mIndex);

            // We'll reuse the same ready buffer index
        } else if (mHeldBuffer >= 0) {
            // The client is holding a buffer, so use the other slot for "on deck"
            mReadyBuffer = 1 - mHeldBuffer;
        } else {
            // This is our first buffer, so just pick a slot
            mReadyBuffer = 0;
        }

        ALOGD("[%s] Notifying to Display cameraBuffer.bufferId=%d displayId=%s Ready=%d",__func__, cameraBuffer.bufferId, mInfo.displayId.c_str(), mReadyBuffer);
        // Save this frame until our client is interested in it
        mBuffers[mReadyBuffer] = cameraBuffer;
        cv_frame.notify_one();
    }
    return mFrameThreadRunning;
}

void EvsDisplay::processScreenshot() {

    ALOGD("[%s] thread called", __func__);
    ANativeWindow_Buffer displayBuffer;

    if (mClientSurface == nullptr || mClientSurface.get() == nullptr) {
        ALOGI("EvsDisplay::%s: producer is null for display=%s",__func__, mInfo.displayId.c_str());
        screenshotVar = 0;
        return;
    }

    android::status_t status = mClientSurface->lock(&displayBuffer, nullptr);
    if (status != NO_ERROR) {
        ALOGE("EvsDisplay::[%s]: Screenshot error, failed to lock buffer for display=%s (%d)", __func__, mInfo.displayId.c_str(), status);
        screenshotVar = 0;
        return ;
    }

    int stride = displayBuffer.stride;
    int width = displayBuffer.width;
    int height = displayBuffer.height;
 
    void* inputData = (void*) malloc(displayBuffer.stride * displayBuffer.height * 2);

    //NOTE: INCASE of FVC and RVC input data is received as half of Camera so need to strech while writing to file/RAM
    //In case of SVS no manipulation is required on input data
    if (mCameraId == "/dev/video16" || mCameraId == "/dev/video17") {
        memcpy(inputData, displayBuffer.bits, (displayBuffer.stride * displayBuffer.height * 2));
        //copyMatchedInterleavedFormats(displayBuffer.width, displayBuffer.height, displayBuffer.bits, displayBuffer.stride*2,
          //   inputData, displayBuffer.stride, mCameraPixelSize, 1);
    }else {
       memcpy(inputData, displayBuffer.bits, (displayBuffer.stride * displayBuffer.height * 2));
    }
    status = mClientSurface->unlockAndPost();
    if (status != NO_ERROR) {
        ALOGE("EvsDisplay::[%s]: Screenshot error, failed to unlock for display=%s (%d)", __func__, mInfo.displayId.c_str(), status);
        screenshotVar = 0;
        return ;
    }

    screenshotVar = 0;

    void* outputData = (void*) malloc(stride * height * 4);

    int r = libyuv::ConvertToARGB(reinterpret_cast<uint8_t*>(inputData),
                  cameraSize,
                  reinterpret_cast<uint8_t*>(outputData),
                  stride * 4,
                  0,
                  0,
                  width,
                  height,
                  width,
                  height,
                  libyuv::kRotate0,
                  libyuv::FOURCC_UYVY);

    if (r != 0) {
        ALOGE("Conversion failed %d", r);
    }

    unsigned char *data = reinterpret_cast<unsigned char*>(outputData);
    int row_stride = stride * 4;
    FILE *outfile;                /* target file */
    JSAMPROW row_pointer[1];      /* pointer to JSAMPLE row[s] */

    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr       jerr;
    ALOGE("EvsDisplay::creating file to save jpeg");

    if ((outfile = fopen(mStoragePath.c_str(), "wb")) == NULL) {
        ALOGE( "EvsDisplay can't open the file");
    }
    std::string permissionCmd = "chmod 644 " + mStoragePath;
    system(permissionCmd.c_str());
    system("sync");

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);
    jpeg_stdio_dest(&cinfo, outfile);

    cinfo.image_width      = width;
    cinfo.image_height     = height;
    cinfo.input_components = 4;
    cinfo.in_color_space   = JCS_EXT_BGRA;

    jpeg_set_defaults(&cinfo);
    jpeg_set_quality (&cinfo, 100, true);
    jpeg_start_compress(&cinfo, true);

    while( cinfo.next_scanline < cinfo.image_height ) {
        row_pointer[0] = &data[cinfo.next_scanline * row_stride];
        jpeg_write_scanlines(&cinfo, row_pointer, 1);
    }
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    if(outfile != NULL){
        fclose(outfile);
    }

    free(inputData);
    free(outputData);

    if (mCallback != nullptr) {
        ALOGD("Calling callback with storagepath and result\n");
        mCallback->onCaptureCompleted(mStoragePath, EvsResult::OK);
    } else {
        ALOGD("Screenshot callback not registered");
    }

}

Return<EvsResult> EvsDisplay::takeScreenshot(const hidl_string& displayId, const hidl_string& storagePath, const sp<::android::hardware::automotive::evs::V1_1::IEvsScreenshotCallback>& callback) {

    ALOGD("[%s]Display : %s", __func__, displayId.c_str());
    if (!mFrameDeliveredToDisplay) {
        ALOGE("[%s]Display:%s frame not received from camera yet", __func__, displayId.c_str());
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }

    if (callback == nullptr) {
        ALOGW("[%s] no callback", __func__);
    }

    if (callback != nullptr) {
        mCallback = callback;
    }

    if (mScreenshotThread.joinable()) {
        ALOGD("processScreenshot thread joined");
        mScreenshotThread.join();
    }

    mStoragePath = storagePath;
    ALOGD("Storage Path: %s", mStoragePath.c_str());
    screenshotVar = 1;

    mScreenshotThread = std::thread([this](){ processScreenshot(); });

    ALOGD("screenshotVar = %d", screenshotVar);
    ALOGD("[%s]--", __func__);

    return EvsResult::OK;
}

void EvsDisplay::collectFrames() {
    //setpriority(PRIO_PROCESS, 0, -10);
    //set_sched_policy(0, SP_TOP_APP);
    mDumpFrameCnt = 0;
    mHeldBuffer = -1;
    sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(mCameraId);
    {
        std::unique_lock<std::mutex> framelock(mframeLock);
        if (mFrameThreadRunning && mReadyBuffer< 0) {
            ALOGE("EvsDisplay::[%s] waiting for frame delivery from camera", __func__);
            cv_frame.wait(framelock);
        }
    }

    while(mFrameThreadRunning) {
        if (!mFrameThreadRunning) break;

        if (mHeldBuffer >= 0) {
            ALOGE("Ignored call for new frame while still holding the old one.");
        } else {
            std::lock_guard<std::mutex> lock(mFrameProcessLock);
            ALOGE("EvsDisplay::[%s] Notified frame delivery from display", __func__);
            // Move the ready buffer into the held position, and clear the ready position
            mHeldBuffer = mReadyBuffer;
            mReadyBuffer = -1;
        }
        const BufferDesc_1_0& cameraBuffer = mBuffers[mHeldBuffer];
        ALOGD("EvsDisplay[%s] idx=%d, DisplayId=%s, held=%d", __func__, cameraBuffer.bufferId, mInfo.displayId.c_str(), mHeldBuffer);
        bool isFrameDelivered;
        isFrameDelivered = deliverFrameInternal(cameraBuffer);
        if (!mFrameDeliveredToDisplay) {
            mFrameDeliveredToDisplay = isFrameDelivered;
        }

        // Send the buffer back to the underlying camera
        ALOGD("calling doneWithFrame DisplayId=%s , mIndex = %d",mInfo.displayId.c_str(),mIndex);
        if(mCamera == nullptr || mCamera.get() == nullptr) {
            ALOGD("[%s] No camera associated for display = %s",__func__, mInfo.displayId.c_str());
            mFrameThreadRunning = false;
            break;
        }

        mCamera->doneWithFrame(cameraBuffer, mIndex);
        // Clear the held position
        if(mFrameThreadRunning) {
            std::lock_guard<std::mutex> lock(mFrameProcessLock);
            mHeldBuffer = -1;
        }

        std::unique_lock<std::mutex> framelock(mframeLock);
        ALOGV("EvsDisplay::[%s] waiting for frame delivery from camera", __func__);
        if (mFrameThreadRunning && mReadyBuffer< 0) {
            cv_frame.wait(framelock);
        }
    }

    if(mCamera != nullptr && mCamera.get() != nullptr) {
        for (int i = 0; i < 2; ++i) {
            mCamera->doneWithFrame(mBuffers[i], mIndex);
        }
    }

    mDumpFrameCnt =0;
}

bool EvsDisplay::deliverFrameInternal(const BufferDesc_1_0& cameraBuffer) {
    ALOGV("%s Camera width=%u, height=%u, format=%u, stride=%u, pixelSize=%u", __func__,
            cameraBuffer.width, cameraBuffer.height,
            cameraBuffer.format, cameraBuffer.stride,
            cameraBuffer.pixelSize);
    mCameraPixelSize = cameraBuffer.pixelSize;
#ifdef DEBUG_FPS
    if (displayFrameCnt == 0) {
        gettimeofday(&displayBegin, NULL);
    }
#endif

    if (mClientSurface == nullptr || mClientSurface.get() == nullptr) {
        ALOGD("removeSurface: producer is null for display=%s",mInfo.displayId.c_str());
        removeOutputSurfaceLocked();
        return false;
    }

    sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(mCameraId);
    void* cameraData = mCamera->getBuffer(cameraBuffer.bufferId);

    if (cameraData != nullptr && screenshotVar != 1) {
        ANativeWindow_Buffer displayBuffer;
        android::status_t status = mClientSurface->lock(&displayBuffer, nullptr);

        if (status != NO_ERROR) {
            ALOGE("fillSurface: failed to lock buffer for display=%s (%d)",mInfo.displayId.c_str() , status);
            //std::lock_guard<std::mutex> lock(mAccessLock);
            //removeOutputSurfaceLocked();
            return false;
        }

       cameraSize = mCamera->getBufferSize(cameraBuffer.bufferId);
       size_t displaySize = displayBuffer.stride * displayBuffer.height * 2;
       ALOGD("%s Display width=%u, height=%u, format=%u, stride=%u, DisplaySize=%lu,", __func__,
                displayBuffer.width, displayBuffer.height,
                displayBuffer.format, displayBuffer.stride, (unsigned long)displaySize);
       ALOGD("%s Camera width=%u, height=%u, format=%u, stride=%u, CameraSize=%lu", __func__,
                cameraBuffer.width, cameraBuffer.height,
                cameraBuffer.format, cameraBuffer.stride, (unsigned long)cameraSize);
       if(mCameraId == "/dev/video16" || mCameraId == "/dev/video17"){
           /*copyMatchedInterleavedFormats(
                               std::min((unsigned int)displayBuffer.width, cameraBuffer.width),
                               std::min((unsigned int)displayBuffer.height, cameraBuffer.height),
                               cameraData, cameraBuffer.stride,
                               displayBuffer.bits, displayBuffer.stride,
                               cameraBuffer.pixelSize, 0);*/
		   memcpy(displayBuffer.bits, cameraData, cameraSize);				   
       }else {
           memcpy(displayBuffer.bits, cameraData, cameraSize);
      }

#ifdef WRITE_TO_FILE
       if (GetProperty("vendor.evs.disp.dump","default")=="ON") {
        if(mDumpFrameCnt < 10) {
              char file_name[50];
              FILE *fp;
              sprintf(file_name, "/data/evs/evs_disp_frame%d.yuv", mDumpFrameCnt);

              ALOGE("create %s", file_name);
              if ((fp = fopen(file_name, "w")) == NULL)
                  ALOGE("create %s failed", file_name);
              else {
                 fwrite(displayBuffer.bits, displaySize, 1, fp);
                 fclose(fp);
              }
          }
          mDumpFrameCnt++;
       }
#endif // WRITE_TO_FILE
        mClientSurface->unlockAndPost();

#ifdef DEBUG_FPS
    displayFrameCnt++;
    if (displayFrameCnt >= 60) {
        gettimeofday(&displayEnd, NULL);
        ALOGD("Display[%s] fps [%d]\n",mInfo.displayId.c_str(), (int)(60.0 / ((displayEnd.tv_sec * 1000 + displayEnd.tv_usec / 1000 - displayBegin.tv_sec * 1000 - displayBegin.tv_usec / 1000) * 1.0 / 1000)));
        displayFrameCnt = 0;
    }
#endif
    } else {
        ALOGE("NO camera buffer");
    }

    return true;
}

void EvsDisplay::copyMatchedInterleavedFormats(
        unsigned int width, unsigned int height,
        void* src, unsigned srcStridePixels,
        void* dst, unsigned dstStridePixels,
        unsigned pixelSize, int flag) {
    std::lock_guard<std::mutex> lock(mAccessLock);
    ALOGV("[%s], pixelSize=%d", __func__, pixelSize);
    if(flag) {
        for (unsigned row = 0; row < height/2; row++) {
            // Copy the entire row of pixel data
            memcpy(dst, src, width * pixelSize);
            dst = (uint8_t*) dst + dstStridePixels * 2;

            memcpy(dst, src, width * pixelSize);
            dst = (uint8_t*) dst + dstStridePixels * 2;

            // Advance to the next row (keeping in mind that stride here is in units of pixels)
            src = (uint8_t*) src + srcStridePixels; //qcarcam stride is already in bytes
        }
    } else {
        for (unsigned row = 0; row < height/2; row++) {
            // Copy the entire row of pixel data
            memcpy(dst, src, width * pixelSize);
            dst = (uint8_t*) dst + dstStridePixels * 2;

            // Advance to the next row (keeping in mind that stride here is in units of pixels)
            src = (uint8_t*) src + srcStridePixels; //qcarcam stride is already in bytes
        }
    }
}

/**
 * This call tells the display that the buffer is ready for display.
 * The buffer is no longer valid for use by the client after this call.
 */
Return<EvsResult> EvsDisplay::returnTargetBufferForDisplay(const BufferDesc_1_0& buffer)  {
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


Return<void> VehicleCallbackNotifier::onPropertyEvent(const hidl_vec<VehiclePropValue>& propValues) {
    ALOGE("onPropertyEvent Callback entered in EVS");
    for (size_t _hidl_index = 0; _hidl_index < propValues.size(); _hidl_index++) {
	VehiclePropValue parameter = propValues[_hidl_index];
	if(parameter.prop != 0){
	    if(parameter.prop == (int32_t)VehicleProperty::ABSOLUTE_ANGLE_V){
		steeringValue = parameter.value.floatValues[0];
	        ALOGI("Steering Value: %f",steeringValue);
	    }
	}
    }
   // mEvsDisplayInstance->setRVCGuidanceAngle();
    return Void();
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

} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
