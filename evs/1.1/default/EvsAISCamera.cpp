/*
 * Copyright (c) 2019 Qualcomm Technologies, Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - Qualcomm Technologies, Inc.
 * Not a contribution.
 *
 * Copyright (C) 2016 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "EvsAISCamera.h"
#include "EvsDisplay.h"
#include "EvsEnumerator.h"
#include "bufferCopy.h"

#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>
#include <gralloc_priv.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include "android-base/macros.h"
#include <sys/resource.h>
#include <cutils/sched_policy.h>
#include <unistd.h>
#include <sched.h>
#ifndef USE_HW_SCALING
#include "libyuv.h"
#endif

#ifdef DEBUG_FPS
#include <sys/time.h>
#endif

using android::hardware::automotive::vehicle::V2_0::SubscribeFlags;
using android::hardware::automotive::vehicle::V2_0::SubscribeOptions;

using android::base::GetProperty;

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {


// Arbitrary limit on number of graphics buffers allowed to be allocated
// Safeguards against unreasonable resource consumption and provides a testable limit
static const unsigned MAX_BUFFERS_IN_FLIGHT = 100;


EvsAISCamera::EvsAISCamera(const char *deviceName,
        uint32_t frameWidth,
        uint32_t frameHeight,
        uint32_t frameFormat) :
        mFramesAllowed(0),
        mFramesInUse(0), mSkipFrame(0) {
    ALOGE("EvsAISCamera instantiated");

    mVHalService = IVehicle::getService();
    if (!subscribeToVHal()) {
            ALOGE("subscribeToVHal failed.");
    }

    int camera_id = EvsEnumerator::getQcarcamCamera(deviceName);
    mDescription.v1.cameraId = deviceName;
    mAisFrameWidth = frameWidth;
    mAisFrameHeight = frameHeight;
    mAisFrameFormat = frameFormat;

    // Initialize qcarcam camera
    mQcarcamContext = qcarcam_open((qcarcam_input_desc_t)camera_id);
    if (mQcarcamContext == 0)
    {
        ALOGE("qcarcam_open() failed");
    }
    else
    {
        ALOGE("qcarcam_open() success for stream %d qcarcam_context = %p", camera_id, mQcarcamContext);
        mMultiCamQLock.lock();
        sQcarcamCameraArray[camera_id].cameraId = deviceName;
        sQcarcamCameraArray[camera_id].qcarcam_context = mQcarcamContext;
        pCurrentRecord = &sQcarcamCameraArray[camera_id];
        mMultiCamQLock.unlock();
    }
    mRunMode = STOPPED;

    // NOTE:  Our current spec says only support NV21 -- can we stick to that with software
    // conversion?  Will this work with the hardware texture units?
    // TODO:  Settle on the one official format that works on all platforms
    // TODO:  Get NV21 working?  It is scrambled somewhere along the way right now.
//    mFormat = HAL_PIXEL_FORMAT_YCRCB_420_SP;    // 420SP == NV21
    //mFormat = HAL_PIXEL_FORMAT_YCBCR_422_I;
//TODO:: Remove this RGBA conversion once the EVS display HAL start supporting
//UYVY rendering
#ifdef ENABLE_RGBA_CONVERSION
    mFormat = HAL_PIXEL_FORMAT_RGBA_8888;
#else
    mFormat = mAisFrameFormat;//HAL_PIXEL_FORMAT_RGB_888; //mAisFrameFormat;
#endif

    // How we expect to use the gralloc buffers we'll exchange with our client
    mUsage  = GRALLOC_USAGE_HW_TEXTURE     |
              GRALLOC_USAGE_SW_READ_RARELY |
              GRALLOC_USAGE_SW_WRITE_OFTEN;
}


EvsAISCamera::~EvsAISCamera() {
    ALOGE("EvsAISCamera being destroyed");
    forceShutdown();
}

bool EvsAISCamera::unsubscribeToVHal() {
    if(mVHalService != nullptr) {
        StatusCode status = mVHalService->unsubscribe(this, (int32_t) VehicleProperty::SVS_CAMERA_LOCK_STATUS_RES_V);
        if (status != StatusCode::OK) {
            ALOGE("VHAL unsubscribe failed with code %d.", status);
        }else {
            ALOGD("VHAL unSubscription success");
        }
    } else {
       ALOGD("%s mVHalService nullptr", __func__);
    }
    return true;
}

bool EvsAISCamera::subscribeToVHal() {
    if (mVHalService == nullptr) {
            return false;
    }
    ALOGD("VhalComm subscribeToVhal Entry");
	// Register for vehicle state change callbacks we care about
	// Changes in these values are what will trigger a reconfiguration of the EVS pipeline
	SubscribeOptions optionsData[] = {
	{
			// Register for SVS-LVDS property
		.propId = static_cast<int32_t>(VehicleProperty::SVS_CAMERA_LOCK_STATUS_RES_V ),
		.flags  = SubscribeFlags::EVENTS_FROM_CAR
	},
	};
	hidl_vec <SubscribeOptions> options;
	options.setToExternal(optionsData, arraysize(optionsData));
	StatusCode status = mVHalService->subscribe(this, options);
	if (status != StatusCode::OK) {
		ALOGW("VHAL subscription for failed with code %d.", status);
		return false;
	} else if(status == StatusCode::OK)	{
		 ALOGW("VHAL subscription for success with code trigger %d.", status);
	}

	ALOGD("VhalComm subscribeToVhal Exit");
	return true;
}

//
// This gets called if another caller "steals" ownership of the camera
//
void EvsAISCamera::forceShutdown()
{
    ALOGE("EvsAISCamera shutdown");

    if (!mQcarcamContext) {
        ALOGD("Ignoring this call when camera has been lost.");
        return;
    }
    // Make sure our output stream is cleaned up
    // (It really should be already)
    stopVideoStream();

    // Close qcarcam
    qcarcam_ret_t ret;
    ALOGD("EvsAISCamera being destroyed");
    // Close AIS camera stream
    ret = qcarcam_close(this->mQcarcamContext);
    if (ret != QCARCAM_RET_OK)
        ALOGD("qcarcam_close() failed");
    // Remove mQcarcamContext from Client Record
    mMultiCamQLock.lock();
    ALOGD("Removing mQcarcamContext = %p from Q", this->mQcarcamContext);
    gQcarCamClientData *pRecord = findEventQByHndl(this->mQcarcamContext);
    if (pRecord != NULL)
        pRecord->qcarcam_context = NOT_IN_USE;
    mMultiCamQLock.unlock();
    this->mQcarcamContext = NOT_IN_USE;
    pCurrentRecord = nullptr;

    unsubscribeToVHal();
    // Drop all the graphics buffers we've been using
    release_qcarcam();
}

int EvsAISCamera::getStrideMultiplayer(uint32_t mFormat)
{
    int stride_val = 1;
    switch(mFormat)
    {
        case HAL_PIXEL_FORMAT_RGBA_8888:
            stride_val = 4;
            break;
        case HAL_PIXEL_FORMAT_CbYCrY_422_I:
            stride_val = 2;
            break;
        case HAL_PIXEL_FORMAT_RGB_888:
            stride_val = 3;
            break;
        default:
            stride_val = 1;
    }
    return stride_val;
}

// Methods from ::android::hardware::automotive::evs::V1_0::IEvsCamera follow.
Return<void> EvsAISCamera::getCameraInfo(getCameraInfo_cb _hidl_cb) {
    ALOGE("getCameraInfo");

    // Send back our self description
    _hidl_cb(mDescription.v1);
    return Void();
}


Return<EvsResult> EvsAISCamera::setMaxFramesInFlight(uint32_t bufferCount) {
    ALOGE("setMaxFramesInFlight bufferCount = %d",bufferCount);
    std::lock_guard<std::mutex> lock(mAccessLock);
    // If we've been displaced by another owner of the camera, then we can't do anything else
    if (!mQcarcamContext) {
        ALOGD("Ignoring setMaxFramesInFlight call when camera has been lost.");
        return EvsResult::OWNERSHIP_LOST;
    }

    // We cannot function without at least one video buffer to send data
    if (bufferCount < 1) {
        ALOGE("Ignoring setMaxFramesInFlight with less than one buffer requested");
        return EvsResult::INVALID_ARG;
    }

    // Update our internal state
    if (!setAvailableFrames_Locked(bufferCount)) {
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }

    int ret = 0, i;
    if (bufferCount >= MIN_AIS_BUF_CNT)
        p_buffers_output.n_buffers = bufferCount;
    else
        p_buffers_output.n_buffers = MIN_AIS_BUF_CNT;
    p_buffers_output.color_fmt = getHalToQcarcamFormat(mAisFrameFormat);
    p_buffers_output.buffers = (qcarcam_buffer_t *)calloc(p_buffers_output.n_buffers, sizeof(*p_buffers_output.buffers));
    if (p_buffers_output.buffers == 0)
    {
        ALOGE("alloc qcarcam_buffer failed");
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }
    gfx_bufs = (sp<GraphicBuffer>*)calloc(p_buffers_output.n_buffers, sizeof(sp<GraphicBuffer>));
    if (gfx_bufs == 0)
    {
        ALOGE("alloc gfx_bufs failed");
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }
    qcarcam_mmap_buffer = (test_util_buffer_t*)calloc(p_buffers_output.n_buffers, sizeof(test_util_buffer_t));
    if (qcarcam_mmap_buffer == 0)
    {
        ALOGE("alloc qcarcam_mmap_buffer failed");
        free(gfx_bufs);
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }
    const int graphicsUsage  = android::GraphicBuffer::USAGE_HW_TEXTURE | android::GraphicBuffer::USAGE_SW_WRITE_OFTEN;
    const int nativeBufferFormat = mAisFrameFormat;
    for (i = 0; i < (int)p_buffers_output.n_buffers; ++i)
    {
        p_buffers_output.buffers[i].n_planes = 1;
        p_buffers_output.buffers[i].planes[0].width = mAisFrameWidth;
        p_buffers_output.buffers[i].planes[0].height = mAisFrameHeight;

        p_buffers_output.buffers[i].planes[0].stride = mAisFrameWidth*getStrideMultiplayer(mAisFrameFormat);
        p_buffers_output.buffers[i].planes[0].size = p_buffers_output.buffers[i].planes[0].height * p_buffers_output.buffers[i].planes[0].stride;

        ALOGD("%dx%d %d %d", p_buffers_output.buffers[i].planes[0].width, p_buffers_output.buffers[i].planes[0].height, p_buffers_output.buffers[i].planes[0].stride, p_buffers_output.buffers[i].planes[0].size);

        gfx_bufs[i] = NULL;
        gfx_bufs[i] = new GraphicBuffer(p_buffers_output.buffers[i].planes[0].width,
                p_buffers_output.buffers[i].planes[0].height,
                nativeBufferFormat,
                graphicsUsage);

        struct private_handle_t * private_hndl = (struct private_handle_t *)(gfx_bufs[i]->getNativeBuffer()->handle);
        ALOGE("%d %p\n",i, private_hndl);
        p_buffers_output.buffers[i].planes[0].p_buf = (void*)(uintptr_t)(private_hndl->fd);

        qcarcam_mmap_buffer[i].size = p_buffers_output.buffers[i].planes[0].size;

        qcarcam_mmap_buffer[i].ptr = mmap(NULL, qcarcam_mmap_buffer[i].size,
                        PROT_READ | PROT_WRITE, MAP_SHARED,
                        private_hndl->fd, 0);
        if (qcarcam_mmap_buffer[i].ptr)
            ALOGE("mmap success\n");
    }
    ALOGE(" calling qcarcam_s_buffers");
    p_buffers_output.flags = 0;
    ret = qcarcam_s_buffers(mQcarcamContext, &p_buffers_output);
    if (ret != QCARCAM_RET_OK)
    {
        ALOGE("qcarcam_s_buffers failed!");
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }
    else
    {
        ALOGE("qcarcam_s_buffers success");
    }
    return EvsResult::OK;
}


Return<EvsResult> EvsAISCamera::startVideoStream(const ::android::sp<V1_0::IEvsCameraStream>& stream)  {
    ALOGE("startVideoStream");
    mStream = stream;
    setpriority(PRIO_PROCESS, 0, -18);
    // If we've been displaced by another owner of the camera, then we can't do anything else
    if (!mQcarcamContext) {
        ALOGD("Ignoring startVideoStream call when camera has been lost.");
        return EvsResult::OWNERSHIP_LOST;
    }
    // Fire up a thread to read the GPIO pin value
    int prevRunMode = mRunMode.fetch_or(RUN);
    if (prevRunMode & RUN) {
        // The background thread is already running, so we can't start a new stream
        ALOGE("Already in RUN state, so we can't start a new streaming thread");
        return EvsResult::OK;
    }
    mSkipFrame = 0;
    mDumpFrameCnt = 0;
    //mPrevFieldType = 0;
    mGpioPinThread = std::thread([this](){ getGpioPinValue(); });

    return EvsResult::OK;
}


Return<void> EvsAISCamera::doneWithFrame(const BufferDesc_1_0& buffer)  {
    return doneWithFrame(buffer, 0);
}

Return<void> EvsAISCamera::doneWithFrame(const BufferDesc_1_0& buffer, uint32_t displayIndex)  {
    ALOGV("%s EvsAISCamera[%s] doneWithFrame, dispIdx=%u",__func__,mDescription.v1.cameraId.c_str(), displayIndex);

    std::lock_guard <std::mutex> lock(mAccessLock);

    if (buffer.memHandle == nullptr) {
        ALOGE("ignoring doneWithFrame called with null handle");
    } else if (buffer.bufferId >= mBuffers.size()) {
        ALOGE("ignoring doneWithFrame called with invalid bufferId %d (max is %zu)",
                buffer.bufferId, mBuffers.size()-1);
    } else if (!mBuffers[buffer.bufferId].inUse) {
        ALOGE("ignoring doneWithFrame called on frame %d which is already free",
                buffer.bufferId);
    } else {
        // Mark the frame as available
        mBuffers[buffer.bufferId].inUse = false;
        mFramesInUse--;

        // If this frame's index is high in the array, try to move it down
        // to improve locality after mFramesAllowed has been reduced.
        if (buffer.bufferId >= mFramesAllowed) {
            // Find an empty slot lower in the array (which should always exist in this case)
            for (auto&& rec : mBuffers) {
                if (rec.handle == nullptr) {
                    rec.handle = mBuffers[buffer.bufferId].handle;
                    mBuffers[buffer.bufferId].handle = nullptr;
                    break;
                }
            }
        }
    }

    return Void();
}


Return<void> EvsAISCamera::stopVideoStream()  {
    ALOGE("stopVideoStream");
    // Tell the background thread to stop
    int prevRunMode = mRunMode.fetch_or(STOPPING);
    if (prevRunMode == STOPPED) {
        // The background thread wasn't running, so set the flag back to STOPPED
        mRunMode = STOPPED;
    } else if (prevRunMode & STOPPING) {
        ALOGE("stopStream called while stream is already stopping.  Reentrancy is not supported!");
        return Void();
    }

    if (!mQcarcamContext) {
        ALOGD("%s Ignoring qcarcam_stop call when camera has been lost.", __func__);
    } else {
        // Stop AIS stream
        qcarcam_ret_t ret = QCARCAM_RET_OK;
        ret = qcarcam_stop(mQcarcamContext);
        if (ret != QCARCAM_RET_OK) {
            ALOGE("qcarcam_stop() failed");
        }
       /* if(qcarcamstartcheck!=true){
        ALOGD("%s return because qcaramstart is not success", __func__);
        return Void();
        }
        */
    }

    mSkipFrame = 0;
    mDumpFrameCnt = 0;

    if (!pCurrentRecord) {
        ALOGE("pCurrentRecord is null");
        return Void();
    }

    //pCurrentRecord->gCV.notify_one();
    // Block until the background thread is stopped
    if (mGpioPinThread.joinable()) {
        mGpioPinThread.join();
        ALOGD("%s Gpio thread stopped.", __func__);
    } else {
        ALOGD("%s Gpio thread not joinable.", __func__);
    }

    if (mCaptureThread.joinable()) {
        pCurrentRecord->gCV.notify_one();
        mCaptureThread.join();
        ALOGD("%s Capture thread stopped.", __func__);
    } else {
        ALOGD("%s Capture thread not joinable.", __func__);
    }
   
    //qcarcamstartcheck=false;


    if (mStream != nullptr) {
        std::unique_lock <std::mutex> lock(mAccessLock);

        // Send one last NULL frame to signal the actual end of stream
        BufferDesc_1_0 nullBuff = {};
        auto result = mStream->deliverFrame(nullBuff);
        if (!result.isOk()) {
            ALOGE("Error delivering end of stream marker");
        }

        // Drop our reference to the client's stream receiver
        mStream = nullptr;
    }
    ALOGD("%s return", __func__);

    return Void();
}


Return<int32_t> EvsAISCamera::getExtendedInfo(uint32_t /*opaqueIdentifier*/)  {
    ALOGE("getExtendedInfo");
    // Return zero by default as required by the spec
    return 0;
}


Return<EvsResult> EvsAISCamera::setExtendedInfo(uint32_t /*opaqueIdentifier*/,
                                                int32_t /*opaqueValue*/)  {
    ALOGE("setExtendedInfo");
    // Return zero by default as required by the spec
    return EvsResult::OK;
}


bool EvsAISCamera::setAvailableFrames_Locked(unsigned bufferCount) {
    if (bufferCount < 1) {
        ALOGE("Ignoring request to set buffer count to zero");
        return false;
    }
    if (bufferCount > MAX_BUFFERS_IN_FLIGHT) {
        ALOGE("Rejecting buffer request in excess of internal limit");
        return false;
    }

    // Is an increase required?
    if (mFramesAllowed < bufferCount) {
        // An increase is required
        unsigned needed = bufferCount - mFramesAllowed;
        ALOGE("Allocating %d buffers for camera frames", needed);

        unsigned added = increaseAvailableFrames_Locked(needed);
        if (added != needed) {
            // If we didn't add all the frames we needed, then roll back to the previous state
            ALOGE("Rolling back to previous frame queue size");
            decreaseAvailableFrames_Locked(added);
            return false;
        } else {
            ALOGE("Added Frames is equal to Needed frame");
        }
    } else if (mFramesAllowed > bufferCount) {
        // A decrease is required
        unsigned framesToRelease = mFramesAllowed - bufferCount;
        ALOGE("Returning %d camera frame buffers", framesToRelease);

        unsigned released = decreaseAvailableFrames_Locked(framesToRelease);
        if (released != framesToRelease) {
            // This shouldn't happen with a properly behaving client because the client
            // should only make this call after returning sufficient outstanding buffers
            // to allow a clean resize.
            ALOGE("Buffer queue shrink failed -- too many buffers currently in use?");
        }
    }

    return true;
}


unsigned EvsAISCamera::increaseAvailableFrames_Locked(unsigned numToAdd) {
    // Acquire the graphics buffer allocator
    GraphicBufferAllocator &alloc(GraphicBufferAllocator::get());

    unsigned added = 0;

    while (added < numToAdd) {
        unsigned pixelsPerLine;
        buffer_handle_t memHandle = nullptr;

        status_t result = alloc.allocate(mAisFrameWidth,
                                         mAisFrameHeight,
                                         mFormat, 1,
                                         mUsage,
                                         &memHandle, &pixelsPerLine, 0, "EvsAISCamera");
        if (result != NO_ERROR) {
            ALOGE("Error %d allocating %d x %d graphics buffer",
                  result,
                  mAisFrameWidth,
                  mAisFrameHeight);
            break;
        }
        if (!memHandle) {
            ALOGE("We didn't get a buffer handle back from the allocator");
            break;
        }
        if (mStride) {
            if (mStride != pixelsPerLine) {
                ALOGE("We did not expect to get buffers with different strides!");
            } else {
                ALOGE("mStride is avaiable: PixelsPerLine are equals!!!!");
            }
        } else {
            // Gralloc defines stride in terms of pixels per line
            mStride = pixelsPerLine;
            ALOGE("mstride = %d\n",mStride);
        }
        // Find a place to store the new buffer
        bool stored = false;
        for (auto&& rec : mBuffers) {
            if (rec.handle == nullptr) {
                // Use this existing entry
                rec.handle = memHandle;
                rec.inUse = false;
                stored = true;
                break;
            }
        }
        if (!stored) {
            // Add a BufferRecord wrapping this handle to our set of available buffers
            mBuffers.emplace_back(memHandle);
        }

        mFramesAllowed++;
        added++;
    }

    return added;
}


unsigned EvsAISCamera::decreaseAvailableFrames_Locked(unsigned numToRemove) {
    // Acquire the graphics buffer allocator
    GraphicBufferAllocator &alloc(GraphicBufferAllocator::get());

    unsigned removed = 0;

    for (auto&& rec : mBuffers) {
        // Is this record not in use, but holding a buffer that we can free?
        if ((rec.inUse == false) && (rec.handle != nullptr)) {
            // Release buffer and update the record so we can recognize it as "empty"
            alloc.free(rec.handle);
            rec.handle = nullptr;

            mFramesAllowed--;
            removed++;

            if (removed == numToRemove) {
                break;
            }
        }
    }

    return removed;
}

/**
 * Qcarcam event callback function
 * @param hndl
 * @param event_id
 * @param p_payload
 */
void EvsAISCamera::evs_ais_event_cb(qcarcam_hndl_t hndl, qcarcam_event_t event_id, qcarcam_event_payload_t *p_payload)
{
    int q_size = 0;
    switch (event_id)
    {
        case QCARCAM_EVENT_FRAME_READY:
            //ALOGI("received QCARCAM_EVENT_FRAME_READY");
            break;
        case QCARCAM_EVENT_INPUT_SIGNAL:
            ALOGE("%s QCARCAM_EVENT_INPUT_SIGNAL", __func__);
            break;
        case QCARCAM_EVENT_ERROR:
            ALOGE("%s QCARCAM_EVENT_ERROR", __func__);
            if (p_payload->uint_payload == QCARCAM_CONN_ERROR)
            {
                ALOGD("%s QCARCAM_CONN_ERROR", __func__);
            }
            if (p_payload->uint_payload == QCARCAM_FATAL_ERROR)
            {
                ALOGD("%s QCARCAM_FATAL_ERROR", __func__);
                gQcarCamClientData *pRecord = findEventQByHndl(hndl);
                sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(pRecord->cameraId);
                mCamera->restart();
            }
            if (p_payload->uint_payload == QCARCAM_IFE_OVERFLOW_ERROR)
            {
                ALOGD("%s QCARCAM_IFE_OVERFLOW_ERROR", __func__);
                gQcarCamClientData *pRecord = findEventQByHndl(hndl);
                sp<EvsAISCamera> mCamera = EvsEnumerator::getEvsAISCameraById(pRecord->cameraId);
                mCamera->restart();

            }
            break;
        default:
            ALOGE("%s Received unsupported event %d", __func__, event_id);
            break;
    }

    //TODO::Protect with semaphore
    // This stream should be already in Queue
    mMultiCamQLock.lock();
    gQcarCamClientData *pRecord = findEventQByHndl(hndl);
    if (!pRecord) {
            ALOGE("ERROR::Requested qcarcam_hndl %p not found", hndl);
            mMultiCamQLock.unlock();
            return;
    }
    else {
        //ALOGI("Found qcarcam_hndl in the list");
    }
    mMultiCamQLock.unlock();

    // Push the event into queue
    if (pRecord)
    {
        std::unique_lock<std::mutex> lk(pRecord->gEventQLock);
        q_size = pRecord->sQcarcamList.size();
        if (q_size < 3)
        {
            pRecord->sQcarcamList.emplace_back(event_id, p_payload);
            ALOGE("%s Pushed event id %d to Event Queue", __func__, (int)event_id);
        }
        else {
            ALOGV("Max events are Queued in event Q");
        }
        lk.unlock();
        pRecord->gCV.notify_one();
    } else {
        ALOGE("%s gQcarCamClientData is nullptr", __func__);
    }
}

void EvsAISCamera::release_qcarcam() {
    ALOGD("Release Buffers");
    if (mBuffers.size() > 0) {
        GraphicBufferAllocator& alloc(GraphicBufferAllocator::get());
        for (auto&& rec : mBuffers) {
            if (rec.inUse) {
                ALOGE("Error - releasing buffer despite remote ownership");
            }
            alloc.free(rec.handle);
            rec.handle = nullptr;
        }
        mBuffers.clear();
    }
}

void EvsAISCamera::restart() {
    if(mRunMode == RUN) {
        ALOGD("EvsAISCamera:: %s camera", __func__);
        stopVideoStream();
        release_qcarcam();
        mFramesAllowed = 0;
        mFramesInUse=0;
        setMaxFramesInFlight(p_buffers_output.n_buffers);
        usleep(100000);
        startVideoStream(mStream);
    } else {
        ALOGD("EvsAISCamera::%s not restarting as stream stopped", __func__);
    }
}

gQcarCamClientData* EvsAISCamera::findEventQByHndl(const qcarcam_hndl_t qcarcam_hndl) {
    // Find the named camera
    int i = 0;
    for (i=0; i<MAX_AIS_CAMERAS; i++) {
        if (sQcarcamCameraArray[i].qcarcam_context == qcarcam_hndl) {
            // Found a match!
            return &sQcarcamCameraArray[i];
        } else {
            ALOGV("qcarcam_context in Record[%d] %p didnot match with requested hndl %p", i, sQcarcamCameraArray[i].qcarcam_context, qcarcam_hndl);
        }
    }
    ALOGE("ERROR qcarcam_context = %p did not match!!\n",qcarcam_hndl);

    // We didn't find a match
    return nullptr;
}

static bool isPinLocked = false;
void EvsAISCamera::getGpioPinValue() {
  ALOGE("getGpioPinValue() thread started");
    if(mDescription.v1.cameraId == "/dev/video18") { //TODO
        VehiclePropValue reqPropVal{};
        reqPropVal.prop = (int32_t) VehicleProperty::SVS_CAMERA_LOCK_STATUS_REQ_V;
        reqPropVal.value.bytes = hidl_vec<uint8_t> {0};
        reqPropVal.status = VehiclePropertyStatus::AVAILABLE;
        isPinLocked = false;
        mVHalService->set(reqPropVal);
        while(mRunMode == RUN) {
			if (isPinLocked) {
				ALOGD("pinlocked: %d",isPinLocked);
				break;
			} else {
				ALOGV("sleep");
				usleep(15 * 1000);
				mVHalService->set(reqPropVal);
			}
        } //while(mRunMode == RUN)
    }


    int ret = 0;
    qcarcam_param_value_t param{};
    param.ptr_value = (void *)&EvsAISCamera::evs_ais_event_cb;
    ret = qcarcam_s_param(mQcarcamContext, QCARCAM_PARAM_EVENT_CB, &param);

    param.uint_value = QCARCAM_EVENT_FRAME_READY | QCARCAM_EVENT_INPUT_SIGNAL | QCARCAM_EVENT_ERROR;
    ret = qcarcam_s_param(mQcarcamContext, QCARCAM_PARAM_EVENT_MASK, &param);

    if(mDescription.v1.cameraId != "/dev/video18") {
        qcarcam_frame_rate_t frameRate{};
        frameRate.frame_drop_mode = QCARCAM_KEEP_ALL_FRAMES;
        //frameRate.frame_drop_mode = QCARCAM_KEEP_ALL_FRAMES;
        param.frame_rate_config = frameRate;
        ret = qcarcam_s_param(mQcarcamContext, QCARCAM_PARAM_FRAME_RATE, &param);

        ALOGD("QCARCAM_PARAM_FRAME_RATE: mode= %d, ret= %d", param.frame_rate_config.frame_drop_mode, ret);
    }

    ret = qcarcam_start(mQcarcamContext);
    if (ret != QCARCAM_RET_OK)
    {
        ALOGE("qcarcam_start() failed");
       // return EvsResult::UNDERLYING_SERVICE_ERROR;
    }
    else
    {
        ALOGE("qcarcam_start() success");
        //qcarcamstartcheck=true;
    }

    // Set the state of our background thread
/*    int prevRunMode = mRunMode.fetch_or(RUN);
    if (prevRunMode & RUN) {
        // The background thread is already running, so we can't start a new stream
        ALOGE("Already in RUN state, so we can't start a new streaming thread");
    //    return EvsResult::OK;
    }*/

    // Fire up a thread to receive and dispatch the qcarcam frames
    mCaptureThread = std::thread([this](){ collectFrames(); });

}
// This runs on a background thread to receive and dispatch qcarcam frames
void EvsAISCamera::collectFrames() {
#ifdef DEBUG_FPS
    int cnt = 0;
    struct timeval begin, end;
#endif
    int q_size = 0;
    qcarcam_ret_t ret;
    ALOGE("collectFrames thread running");

    if (!this->pCurrentRecord) {
        ALOGE("ERROR::Requested qcarcam_hndl not found in the list");
        ALOGI("VideoCapture thread ending");
        mRunMode = STOPPED;
        return;
    }
    // Run until our atomic signal is cleared
    while (mRunMode == RUN) {

        if (!this->pCurrentRecord) {
            ALOGE("ERROR::Requested qcarcam_hndl not found in the list in while");
            ALOGI("VideoCapture thread ending");
            mRunMode = STOPPED;
            return;
        }
        // Wait for a buffer to be ready
        std::unique_lock<std::mutex> lk(this->pCurrentRecord->gEventQLock);
        this->pCurrentRecord->gCV.wait(lk);

        if ((mRunMode == STOPPED) || (!this->pCurrentRecord)) {
            lk.unlock();
            ALOGE("ERROR::Requested pCurrentRecord or mRunMode not favorable");
            continue;
        }
        // fetch events from event Q
        q_size = this->pCurrentRecord->sQcarcamList.size();
        ALOGE("EVSAISCamera:: %s Received %d events in the Event Queue", __func__, q_size);
        if (q_size) {
            this->pCurrentRecord->sQcarcamList.pop_front();
            lk.unlock();
#ifdef DEBUG_FPS
        if (cnt == 0) {
            gettimeofday(&begin, NULL);
        }
#endif
            ret = qcarcam_get_frame(mQcarcamContext, &frame_info, 500000000, 0);
#ifdef DEBUG_FPS
        cnt++;
        if (cnt >= 60) {
            gettimeofday(&end, NULL);
            ALOGD("Camera fps [%d]",(int) (60.0 / ((end.tv_sec * 1000 + end.tv_usec / 1000 - begin.tv_sec * 1000 - begin.tv_usec / 1000) * 1.0 / 1000)));
            cnt = 0;
        }
#endif
            if (QCARCAM_RET_OK != ret) {
                ALOGE("qcarcam_get_frame failed 0x%p ret %d\n", mQcarcamContext, ret);
            } else {
                ALOGD("EvsAISCamera:: %s qcarcam_get_frame BufferId %d\n", __func__, frame_info.idx);
                if (GetProperty("vendor.evs.camera.dump","default")=="ON") {
                   dumpqcarcamFrame(&frame_info);
                }
                sendFramesToApp(&frame_info);
                ret = qcarcam_release_frame(mQcarcamContext, frame_info.idx);
                if (QCARCAM_RET_OK != ret) {
                    ALOGE("qcarcam_release_frame() %d failed", frame_info.idx);
                }
            }
        } else {
            ALOGE("EVSAISCamera:: %s Event Q is empty", __func__);
            lk.unlock();
        }
    }

    // Mark ourselves stopped
    ALOGI("VideoCapture thread ending");
    mRunMode = STOPPED;
}

void EvsAISCamera::dumpqcarcamFrame(qcarcam_frame_info_t *frame_info)
{
    FILE *fp;
    size_t numBytesWritten = 0;
    size_t numByteToWrite = 0;
    unsigned char *pBuf = 0;
    char filename[128];

    if (mDumpFrameCnt > 10)
        return;

    snprintf(filename, sizeof(filename), "%s_%d","/data/evs/evs_frame",mDumpFrameCnt);

    if (NULL == frame_info)
    {
        ALOGE("Enpty frame info");
        return;
    }

    if (!qcarcam_mmap_buffer[frame_info->idx].ptr)
    {
        ALOGE("buffer is not mapped");
        return;
    }

    fp = fopen(filename, "w+");

    ALOGD("dumping qcarcam frame %s numbytes %d", filename,
        qcarcam_mmap_buffer[frame_info->idx].size);

    if (0 != fp)
    {
        pBuf = (unsigned char *)qcarcam_mmap_buffer[frame_info->idx].ptr;
        numByteToWrite = qcarcam_mmap_buffer[frame_info->idx].size;

        numBytesWritten = fwrite(pBuf, 1, numByteToWrite, fp);

        if (numBytesWritten != numByteToWrite)
        {
            ALOGE("error no data written to file");
        }
        fclose(fp);
    }
    else
    {
        ALOGE("failed to open file");
        return;
    }
    mDumpFrameCnt++;
}

void EvsAISCamera::sendFramesToApp(qcarcam_frame_info_t *frame_info)
{
    bool readyForFrame = false;
    size_t idx = 0;

    void *pData = NULL;

    if (!qcarcam_mmap_buffer[frame_info->idx].ptr)
    {
        ALOGE("buffer is not mapped");
        return;
    }

    pData = (void *)qcarcam_mmap_buffer[frame_info->idx].ptr;

    // Lock scope for updating shared state
    {
        std::lock_guard<std::mutex> lock(mAccessLock);

        // Are we allowed to issue another buffer?
        if (mFramesInUse >= mFramesAllowed) {
            // Can't do anything right now -- skip this frame
            ALOGE("Skipped a frame because too many are in flight mFramesInUse = %d, mFramesAllowed = %d\n", mFramesInUse, mFramesAllowed);
        } else {
            // Identify an available buffer to fill
            for (idx = 0; idx < mBuffers.size(); idx++) {
                if (!mBuffers[idx].inUse) {
                    if (mBuffers[idx].handle != nullptr) {
                        // Found an available record, so stop looking
                        break;
                    }
                }
            }
            if (idx >= mBuffers.size()) {
                // This shouldn't happen since we already checked mFramesInUse vs mFramesAllowed
                ALOGE("Failed to find an available buffer slot\n");
            } else if(mSkipFrame < 4) {
                ALOGE("%s Skipped initial 4 frames %d", __func__, frame_info->idx);
                readyForFrame = false;
                mSkipFrame ++;
            } else {
                // We're going to make the frame busy
                mBuffers[idx].inUse = true;
                mFramesInUse++;
                readyForFrame = true;
            }
        }
    }

    if (!readyForFrame) {
        // We need to return the vide buffer so it can capture a new frame
        //mVideo.markFrameConsumed();
        ALOGE("Frame is not ready");
    } else {
        // Assemble the buffer description we'll transmit below
        BufferDesc_1_0 buff = {};
        buff.width      = p_buffers_output.buffers[frame_info->idx].planes[0].width;
        buff.height     = p_buffers_output.buffers[frame_info->idx].planes[0].height;
        buff.stride     = p_buffers_output.buffers[frame_info->idx].planes[0].width*getStrideMultiplayer(mFormat);
        buff.format     = mFormat;
        buff.usage      = mUsage;
        buff.bufferId   = frame_info->idx ; // idx;

/* Defect 830884-  RVC/FVC camera feed significant frame drop observed. 
The buffer id passed is zero always and hence the display buffer was updated with the camera buffer content of array 0. 
The contents in array 1 to 4 were missed.By passing the frame_info->idx, all the array content were passed in order and frame was not dropped.*/

        buff.pixelSize  = 2; //TODO: update dynamically based on camera format
        buff.memHandle  = mBuffers[idx].handle;

        // Lock our output buffer for writing
        void *targetPixels = nullptr;
        GraphicBufferMapper &mapper = GraphicBufferMapper::get();
        mapper.lock(buff.memHandle,
                GRALLOC_USAGE_SW_WRITE_OFTEN | GRALLOC_USAGE_SW_READ_RARELY,
                android::Rect(buff.width, buff.height),
                (void **) &targetPixels);

        // If we failed to lock the pixel buffer, we're about to crash, but log it first
        if (!targetPixels) {
            ALOGE("Camera failed to gain access to image buffer for writing");
            return;
        }
        else {
            // Transfer the video image into the output buffer, making any needed
            // format conversion along the way
#ifdef ENABLE_RGBA_CONVERSION
        fillRGBAFromUYVY(buff, (uint8_t*)targetPixels, pData);
#else
       // fillTargetBufferFromRAW12ToMonoRGB888((uint8_t*)targetPixels, pData, buff.width, buff.height);
        //fillTargetBuffer((uint8_t*)targetPixels, pData, qcarcam_mmap_buffer[frame_info->idx].size);
#endif
        }
        //ALOGI("Target buffer is ready");
        // Unlock the output buffer
        mapper.unlock(buff.memHandle);

        ALOGD("buff.stride = %u buff.mUsage = %u, buff.idx = %d",buff.stride,  buff.usage, buff.bufferId);
        ALOGD("Sending %p as id %d", buff.memHandle.getNativeHandle(), buff.bufferId);

        // Issue the (asynchronous) callback to the client -- can't be holding the lock
        // No client to deliver frame, so process itself
        std::map<const std::string, wp<EvsDisplay>> displayMap = EvsEnumerator::getDisplaysForCamera(mDescription.v1.cameraId);
        std::map<const std::string, wp<EvsDisplay>>::iterator it = displayMap.begin();
#ifdef DEBUG_EVS_CAM_CRASH        
        while(0 == displayMap.size())
        {
		ALOGE("%s No Display Found for the Camera, keep on checking for display", __func__);
		displayMap = EvsEnumerator::getDisplaysForCamera(mDescription.v1.cameraId);
        	it = displayMap.begin();
	} 
#endif
        while (it != displayMap.end()) {
            ::android::sp<EvsDisplay> pActiveDisplay = it->second.promote();
            if (pActiveDisplay != nullptr || pActiveDisplay.get() != nullptr) {
                bool success = pActiveDisplay->deliverFrame(buff);
                if (success) {
                    // We're going to make the frame busy
  //                  mBuffers[idx].inUse = true;
                    ALOGD("Frame delivery to Display=%u", pActiveDisplay->getIndex());
                } else {
                    ALOGD("Frame delivery to Display=%u failed", pActiveDisplay->getIndex());
                    mBuffers[idx].inUse = false;
                }
            }
            it++;
        }
//        mFramesInUse++;
    }

}

void EvsAISCamera::fillTargetBuffer(uint8_t* tgt, void* imgData, unsigned size) {
    uint32_t* src = (uint32_t*)imgData;
    uint32_t* dst = (uint32_t*)tgt;

    memcpy(dst, src, size);
}

void EvsAISCamera::fillTargetBufferFromRAW12ToMonoRGB888(uint8_t* tgt, void* imgData, uint32_t width, uint32_t height)
{
    size_t stride_rgb888 = 0;
    size_t stride = 0;
    //size_t cnt = 0;
    //size_t i = 0;
    size_t x = 0;
    size_t y = 0;
    uint8_t* sptr = (uint8_t *)imgData;
    uint8_t* tptr = (uint8_t *)tgt;
    uint8_t* sptrt = NULL;
    uint8_t* tptrt = NULL;


    stride      = (((((width * 3) / 2) + 15) / 16) * 16);
    stride_rgb888  = ((((width + 127) / 128) * 128) * 3);

    for(y = 0; y < height; y++)
    {
        for(x = 0; x < (width / 2); x++)
        {
            tptrt = (tptr + ((y * stride_rgb888) + ((x * 6))));
            sptrt = (sptr + ((y * stride) + ((x * 3))));

            *tptrt++ = *sptrt;
            *tptrt++ = *sptrt;
            *tptrt++ = *sptrt++;

            *tptrt++ = *sptrt;
            *tptrt++ = *sptrt;
            *tptrt   = *sptrt;
        }
    }

    return ;
}

#ifdef ENABLE_RGBA_CONVERSION
// Limit the given value to the provided range.  :)
float EvsAISCamera::clamp(float v, float min, float max) {
    if (v < min) return min;
    if (v > max) return max;
    return v;
}


uint32_t EvsAISCamera::yuvToRgbx(const unsigned char Y, const unsigned char Uin, const unsigned char Vin) {
    // Don't use this if you want to see the best performance.  :)
    // Better to do this in a pixel shader if we really have to, but on actual
    // embedded hardware we expect to be able to texture directly from the YUV data
    float U = Uin - 128.0f;
    float V = Vin - 128.0f;

    float Rf = Y + 1.140f*V;
    float Gf = Y - 0.395f*U - 0.581f*V;
    float Bf = Y + 2.032f*U;
    unsigned char R = (unsigned char)clamp(Rf, 0.0f, 255.0f);
    unsigned char G = (unsigned char)clamp(Gf, 0.0f, 255.0f);
    unsigned char B = (unsigned char)clamp(Bf, 0.0f, 255.0f);

    return ((R & 0xFF))       |
           ((G & 0xFF) << 8)  |
           ((B & 0xFF) << 16) |
           0xFF000000;  // Fill the alpha channel with ones
}

void EvsAISCamera::fillRGBAFromUYVY(const BufferDesc& tgtBuff, uint8_t* tgt, void* imgData) {
    unsigned width = tgtBuff.width;
    unsigned height = tgtBuff.height;
    uint32_t* src = (uint32_t*)imgData;
    uint32_t* dst = (uint32_t*)tgt;

    for (unsigned r=0; r<height; r++) {
        for (unsigned c=0; c<width/2; c++) {
            // Note:  we're walking two pixels at a time here (even/odd)
            uint32_t srcPixel = *src++;

            uint8_t U  = (srcPixel)       & 0xFF;
            uint8_t Y1 = (srcPixel >> 8)  & 0xFF;
            uint8_t V  = (srcPixel >> 16) & 0xFF;
            uint8_t Y2 = (srcPixel >> 24) & 0xFF;

            // On the RGB output, we're writing one pixel at a time
            *(dst+0) = yuvToRgbx(Y1, U, V);
            *(dst+1) = yuvToRgbx(Y2, U, V);
            dst += 2;
        }
    }
}
#endif /* ENABLE_RGBA_CONVERSION */
qcarcam_color_fmt_t EvsAISCamera::getHalToQcarcamFormat(uint32_t halFormat) {
    switch(halFormat) {
        case HAL_PIXEL_FORMAT_CbYCrY_422_I:
            return QCARCAM_FMT_UYVY_8;
        case HAL_PIXEL_FORMAT_YCBCR_422_I:
            return QCARCAM_FMT_YUYV_8;
        case HAL_PIXEL_FORMAT_RGB_888:
            return QCARCAM_FMT_RGB_888;
        case HAL_PIXEL_FORMAT_RAW8:
            return QCARCAM_FMT_MIPIRAW_8;
        case HAL_PIXEL_FORMAT_RAW10:
            return QCARCAM_FMT_MIPIRAW_10;
        case HAL_PIXEL_FORMAT_RAW12:
            return QCARCAM_FMT_MIPIRAW_12;
        default: ALOGE("Unsupported HAL format, default set to QCARCAM_FMT_UYVY_8");
                 return QCARCAM_FMT_UYVY_8;
    }
}

//------------------- Callback from IVehicleCallback -----------

// Methods from ::android::hardware::automotive::vehicle::V2_0::IVehicleCallback follow.
Return<void> EvsAISCamera::onPropertyEvent(const hidl_vec <VehiclePropValue> & values) {
    VehiclePropValue parameter = values[0];
    ALOGD("BYTES.SIZE : %zu", parameter.value.bytes.size());
    if(parameter.value.bytes.size() < 2){
        ALOGE("Invalid Msg length: %zu, expected 2", parameter.value.bytes.size());
    } else {
	ALOGE("byte[0]= %u, byte[1]= %u",parameter.value.bytes[0], parameter.value.bytes[1]);
	if(parameter.value.bytes[0] == 0) {
	    isPinLocked = parameter.value.bytes[1] == 1;
        }
    }
    return Return<void>();
}

Return<void> EvsAISCamera::onPropertySet(const VehiclePropValue & value) {
    // Ignore the direct set calls (we don't expect to make any anyway)
    ALOGD("[%s] propId=%#x", __func__, value.prop);
    return Return<void>();
}

Return<void> EvsAISCamera::onPropertySetError(StatusCode      errorCode,
                                int32_t         propId,
                                int32_t         /* areaId */) {
    // We don't set values, so we don't listen for set errors
    ALOGD("[%s] propId=%#x, error=%d", __func__, propId, errorCode);
    return Return<void>();
}



} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
