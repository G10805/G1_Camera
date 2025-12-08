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
#include <stdio.h>
#include <stdlib.h>
#include <error.h>
#include <errno.h>
#include <memory.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <cutils/log.h>
#include <string.h>
#include <utils/SystemClock.h>

#include "EvsV4lCamera.h"
#include "EvsDisplay.h"
#include "EvsEnumerator.h"

#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <android-base/stringprintf.h>
#include <climits>

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {


using ::android::base::StringAppendF;
using ::android::base::WriteStringToFd;


int EvsV4lCamera::sBrightnessLevel = 0;
int EvsV4lCamera::sContrastLevel = 0;

EvsV4lCamera::EvsV4lCamera(const char *deviceName) :
        mVideo(deviceName),
        mFramesAllowed(0),
        mFramesInUse(0),
        mTimeCreatedMs(android::uptimeMillis()) {
    ALOGD("EvsV4lCamera[%s] instantiated", deviceName);

    mDescription.cameraId = deviceName;

    // Initialize the video device
    if (!mVideo.open()) {
        ALOGE("Failed to open v4l device %s\n", deviceName);
    }

    // How we expect to use the gralloc buffers we'll exchange with our client
    mUsage  = GRALLOC_USAGE_HW_TEXTURE     |
              GRALLOC_USAGE_SW_READ_RARELY |
              GRALLOC_USAGE_SW_WRITE_OFTEN;
}


EvsV4lCamera::~EvsV4lCamera() {
    ALOGD("EvsV4lCamera[%s] being destroyed",mDescription.cameraId.c_str());
    forceShutdown();
}


//
// This gets called if another caller "steals" ownership of the camera
//
void EvsV4lCamera::forceShutdown()
{
    ALOGD("EvsV4lCamera[%s] shutdown",mDescription.cameraId.c_str());

    // Make sure our output stream is cleaned up
    // (It really should be already)
    stopVideoStream();

    // Note:  Since stopVideoStream is blocking, no other threads can now be running

    // Close our video capture device
    mVideo.close();

    // Drop all the graphics buffers we've been using
    if (mBuffers.size() > 0) {
        for (auto&& rec : mBuffers) {
            for(int i = 0; i < MAX_DISPLAY_COUNT; i++) {
                if (rec.inUse[i]) {
                    ALOGW("Error - releasing buffer despite remote ownership");
                }
                rec.handle = nullptr;
            }
        }
        mBuffers.clear();
    }
}


// Methods from ::android::hardware::automotive::evs::V1_0::IEvsCamera follow.
Return<void> EvsV4lCamera::getCameraInfo(getCameraInfo_cb _hidl_cb) {
    ALOGD("EvsV4lCamera[%s] getCameraInfo",mDescription.cameraId.c_str());

    // Send back our self description
    _hidl_cb(mDescription);
    return Void();
}


Return<EvsResult> EvsV4lCamera::setMaxFramesInFlight(uint32_t /*bufferCount*/) {
    return EvsResult::OK;
}

Return<EvsResult> EvsV4lCamera::startVideoStream(const ::android::sp<IEvsCameraStream>& stream)  {
    ALOGD("EvsV4lCamera[%s] startVideoStream",mDescription.cameraId.c_str());
    std::lock_guard<std::mutex> lock(mAccessLock);

   /* if (!EvsEnumerator::isSystemBooted()) {
        ALOGE("skip %s before boot.", __func__);
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }*/

    if (mVideo.isStreamRunning() ) {
        ALOGE("skip startVideoStream call when a stream is already running.");
        return EvsResult::STREAM_ALREADY_RUNNING;
    }
    // If we've been displaced by another owner of the camera, then we can't do anything else
    if (!mVideo.isOpen()) {
        ALOGW("ignoring startVideoStream call when camera has been lost.");
        //DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_ERROR);
        return EvsResult::OWNERSHIP_LOST;
    }
    if (mStream.get() != nullptr) {
        ALOGE("ignoring startVideoStream call when a stream is already running.");
        //DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_ERROR);
        return EvsResult::STREAM_ALREADY_RUNNING;
    }

    // Choose which image transfer function we need
    // Map from V4L2 to Android graphic buffer format
    const uint32_t videoSrcFormat = mVideo.getV4LFormat();
    ALOGI("Configuring to accept %4.4s camera data", (char*)&videoSrcFormat);
    mSkipFrame = 0;

    // Record the user's callback for use when we have a frame ready
    mStream = stream;

    // Set up the video stream with a callback to our member function forwardFrame()
    if (!mVideo.startStream([this](VideoCapture*, v4l2_buffer* tgt, void* data) {
                                this->forwardFrame(tgt, data);
                            })
    ) {
        mStream = nullptr;  // No need to hold onto this if we failed to start
        ALOGE("underlying camera start stream failed");
        //DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_ERROR);
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }
    mFramesAllowed = mVideo.getBufferCount();
        ALOGD("[%s] mFramesAllowed: %d",__func__,mFramesAllowed);
    if (mFramesAllowed < 1) {
        ALOGE("Failed to start stream because we couldn't get a graphics buffer");
        //DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_ERROR);
        return EvsResult::BUFFER_NOT_AVAILABLE;
    }
    unsigned int add = mFramesAllowed - mBuffers.size();
    for (unsigned int i = 0; i < add; ++i) {
        mBuffers.emplace_back(mVideo.getBuffer(i));
    }

    /*if (!EvsEnumerator::EvsDTCLogging()) {
        ALOGE("EvsDTCLogging %s faile.", __func__);
        return EvsResult::UNDERLYING_SERVICE_ERROR;
    }*/
    //DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_OK);
    return EvsResult::OK;
}


Return<void> EvsV4lCamera::doneWithFrame(const BufferDesc& buffer)  {
    return doneWithFrame(buffer, 0);
}

Return<void> EvsV4lCamera::doneWithFrame(const BufferDesc& buffer, uint32_t displayIndex, bool frameDrop)  {
    ALOGV("%s EvsV4lCamera[%s] doneWithFrame, dispIdx=%u",__func__,mDescription.cameraId.c_str(), displayIndex);
    std::lock_guard <std::mutex> lock(mAccessLock);

    // If we've been displaced by another owner of the camera, then we can't do anything else
    if (!mVideo.isOpen()) {
        ALOGW("ignoring doneWithFrame call when camera has been lost.");
        if (mBuffers.size() > 0) {
            for (auto&& rec : mBuffers) {
                for(int i = 0; i < MAX_DISPLAY_COUNT; i++) {
                    rec.inUse[i] = false;
                    rec.handle = nullptr;
                }
            }
            mBuffers.clear();
        }
    } else {
        if (mStream != nullptr && buffer.memHandle == nullptr) {
            ALOGE("ignoring doneWithFrame called with null handle");
        } else if (buffer.bufferId >= mBuffers.size()) {
            ALOGE("ignoring doneWithFrame called with invalid bufferId %d (max is %zu)",
                  buffer.bufferId, mBuffers.size()-1);
        } else if (!mBuffers[buffer.bufferId].inUse[displayIndex]) {
            ALOGE("ignoring doneWithFrame called on frame %d which is already free",
                  buffer.bufferId);
        } else {
            // Mark the frame as available
            mBuffers[buffer.bufferId].inUse[displayIndex] = false;
            bool inUse = false;
            for(int i = 0; i < MAX_DISPLAY_COUNT; i++) {
                if (mBuffers[buffer.bufferId].inUse[i] == true) {
                    inUse = true;
                    break;
                }
            }
            if (!inUse) {
                mFramesInUse--;
            }
            if (frameDrop){
                mBuffers[buffer.bufferId].inUse[displayIndex] = true;
            }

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
    }

    return Void();
}


Return<void> EvsV4lCamera::stopVideoStream() {
    ALOGD("EvsV4lCamera[%s] stopVideoStream",mDescription.cameraId.c_str());

    isCamStreamON = false;
    // usleep(200 * 1000);

    EvsV4lCamera::sBrightnessLevel = 0;
    EvsV4lCamera::sContrastLevel = 0;
    //Stop the stream if there is no other display connected to the camera
    //else don't do anything
    std::map<const std::string, wp<EvsDisplay>> displayMap = EvsEnumerator::getDisplaysForCamera(mDescription.cameraId);
    int size = displayMap.size();
    ALOGD("Size : %d",size);
    if(size > 1) {
         ALOGD("Skip stop Video Stream, in use by other client");
    } else {
        mSkipFrame = UINT_MAX;
        // Tell the capture device to stop (and block until it does)
        mVideo.stopStream();
        mFramesAllowed = 0;

        if (mStream != nullptr) {
            std::unique_lock <std::mutex> lock(mAccessLock);

            // Send one last NULL frame to signal the actual end of stream
            BufferDesc nullBuff = {};
            auto result = mStream->deliverFrame(nullBuff);
            if (!result.isOk()) {
                ALOGE("Error delivering end of stream marker");
            }

            // Drop our reference to the client's stream receiver
            mStream = nullptr;
        }
    }
    return Void();
}


#define KEY_EXT_INFO_BRIGHTNESS  (99)
#define KEY_EXT_INFO_CONTRAST (11)
Return<int32_t> EvsV4lCamera::getExtendedInfo(uint32_t opaqueIdentifier)  {
    ALOGV("getExtendedInfo");

    if (opaqueIdentifier == KEY_EXT_INFO_BRIGHTNESS) {
        return EvsV4lCamera::sBrightnessLevel;
    }

    if (opaqueIdentifier == KEY_EXT_INFO_CONTRAST) {
        return EvsV4lCamera::sContrastLevel;
    }
    // Return zero by default as required by the spec
    return 0;
}


Return<EvsResult> EvsV4lCamera::setExtendedInfo(uint32_t opaqueIdentifier,
                                                int32_t opaqueValue)  {
    ALOGV("setExtendedInfo");
    std::lock_guard<std::mutex> lock(mAccessLock);

    // If we've been displaced by another owner of the camera, then we can't do anything else
    if (!mVideo.isOpen()) {
        ALOGW("ignoring setExtendedInfo call when camera has been lost.");
        return EvsResult::OWNERSHIP_LOST;
    }

    if (opaqueIdentifier == KEY_EXT_INFO_BRIGHTNESS) {
        EvsV4lCamera::sBrightnessLevel = opaqueValue;
        ALOGD("Brightness = %d", opaqueValue);
        return EvsResult::OK;
    }

    if (opaqueIdentifier == KEY_EXT_INFO_CONTRAST) {
        EvsV4lCamera::sContrastLevel = opaqueValue;
        ALOGD("Contrast = %d", opaqueValue);
        return EvsResult::OK;
    }
    // We don't store any device specific information in this implementation
    return EvsResult::INVALID_ARG;
}

// This is the async callback from the video camera that tells us a frame is ready
void EvsV4lCamera::forwardFrame(v4l2_buffer* pV4lBuff, void* pData) {
    bool readyForFrame = false;
    size_t idx = 0;
    int index = pV4lBuff->index;

    // Lock scope for updating shared state
    {
        std::lock_guard<std::mutex> lock(mAccessLock);

        // Are we allowed to issue another buffer?
        if (mFramesInUse >= mFramesAllowed) {
            // Can't do anything right now -- skip this frame
            ALOGV("Skipped a frame because too many are in flight\n");
        } else {
            // Identify an available buffer to fill
            for (idx = 0; idx < mBuffers.size(); idx++) {
                bool inUse = false;
                for(int i = 0; i < MAX_DISPLAY_COUNT; i++) {
                    if (mBuffers[idx].inUse[i] == true) {
                        inUse = true;
                        break;
                    }
                }
                if (!inUse) {
                    if (mBuffers[idx].handle != nullptr) {
                        // Found an available record, so stop looking
                        break;
                    }
                }
            }
            if (idx >= mBuffers.size()) {
                // This shouldn't happen since we already checked mFramesInUse vs mFramesAllowed
                ALOGE("Failed to find an available buffer slot\n, idx=%zu",idx);
            } else if (mSkipFrame > 0 ) {
                ALOGI("skip frame=%u", mSkipFrame);
                readyForFrame = false;
                mSkipFrame--;
            } else {
                mBuffers[idx].handle = pData;
                readyForFrame = true;
            }
        }
    }

    if (!readyForFrame) {
        // We need to return the vide buffer so it can capture a new frame
        mVideo.markFrameConsumed(index);
    } else {
        // Assemble the buffer description we'll transmit below
        BufferDesc buff = {};
        buff.width      = mVideo.getWidth();
        buff.height     = mVideo.getHeight();
        buff.stride     = mVideo.getStride();
        buff.pixelSize  = 3;
        buff.format     = mVideo.getV4LFormat();
        buff.usage      = mUsage;
        buff.bufferId   = idx;

        // Give the video frame back to the underlying device for reuse
        // Note that we do this before making the client callback to give the underlying
        // camera more time to capture the next frame.
        mVideo.markFrameConsumed(index);

        // Issue the (asynchronous) callback to the client -- can't be holding the lock
        if (mStream != nullptr && mStream.get() != nullptr) {
            auto result = mStream->deliverFrame(buff);
            if (result.isOk()) {
                ALOGV("Delivered %p as id %d", buff.memHandle.getNativeHandle(), buff.bufferId);
            } else {
                // This can happen if the client dies and is likely unrecoverable.
                // To avoid consuming resources generating failing calls, we stop sending
                // frames.  Note, however, that the stream remains in the "STREAMING" state
                // until cleaned up on the main thread.
                ALOGE("Frame delivery call failed in the transport layer.");

                // Since we didn't actually deliver it, mark the frame as available
                std::lock_guard<std::mutex> lock(mAccessLock);
                mBuffers[idx].inUse[0] = false;
                mFramesInUse--;
            }
        } else {
            // No client to deliver frame, so process itself
            std::map<const std::string, wp<EvsDisplay>> displayMap = EvsEnumerator::getDisplaysForCamera(mDescription.cameraId);
            std::map<const std::string, wp<EvsDisplay>>::iterator it = displayMap.begin();
            while(0 == displayMap.size())
            {
		        ALOGE("%s No Display Found for the Camera, keep on checking for display", __func__);
		        displayMap = EvsEnumerator::getDisplaysForCamera(mDescription.cameraId);
        	    it = displayMap.begin();
	        }
            while (it != displayMap.end()) {
                ::android::sp<EvsDisplay> pActiveDisplay = it->second.promote();
                if (pActiveDisplay != nullptr || pActiveDisplay.get() != nullptr) {
                    int displayIdx = pActiveDisplay->getIndex();
                    // We're going to make the frame busy
                    mBuffers[idx].inUse[displayIdx] = true;
                    bool success = pActiveDisplay->deliverFrame(buff);
                    ALOGV("Frame delivery to Display=%u", displayIdx);
                    if (!success) {
                        ALOGD("Frame delivery to Display=%u failed", displayIdx);
                        mBuffers[idx].inUse[displayIdx] = false;
                    }
                }
                mFramesInUse++;
                it++;
            }
        }
    }
}

std::string EvsV4lCamera::toString(const char* indent) {
    std::string buffer;
    std::string double_indent(indent);
    double_indent += indent;

    const auto timeElapsedMs = android::uptimeMillis() - mTimeCreatedMs;
    StringAppendF(&buffer, "%sCreated: @%" PRId64 " (elapsed %" PRId64 " ms)\n",
                           indent, mTimeCreatedMs, timeElapsedMs);

//    TODO Dump camera and display link usages
//    for (auto&& client : mClients) {
//        auto handle = client.promote();
//        if (!handle) {
//            continue;
//        }
//
//        StringAppendF(&buffer, "%sClient %p\n",
//                               indent, handle.get());
//        buffer += handle->toString(double_indent.c_str());
//    }


    StringAppendF(&buffer,
           "%sResolution: %ux%u, stride=%u, fmt=%u, planes=%u\n",
           indent, getWidth(), getHeight(), getStride(), getFormat(), getPlaneCount()
       );

    StringAppendF(&buffer,
           "%sFramesAllowed: %u\n"
           "%sFramesInUse: %u\n"
           "%sSkipFrame: %u\n",
           indent, mFramesAllowed,
           indent, mFramesInUse,
           indent, mSkipFrame
       );

    StringAppendF(&buffer,
           "%sBuffers: %u\n", indent, static_cast<int>(mBuffers.size()));
    int idx = 0;
    for (auto&& rec : mBuffers) {
        for(int i = 0; i < MAX_DISPLAY_COUNT; i++) {
            StringAppendF(&buffer, "%s[%d][%d] inUse=%d\n",
                    double_indent.c_str(), idx, i, rec.inUse[i]);
        }
        idx++;
    }

    return buffer;
}


} // namespace implementation
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
