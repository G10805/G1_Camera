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
#ifdef DEBUG_FPS
#include <sys/time.h>
#endif

#include "assert.h"

#include "VideoCapture.h"

bool isCamStreamON = false;

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

#ifdef WRITE_TO_FILE
static int frameCount = 0;
#define MAX_FRAME_COUNT 6
#endif

#if SUPPORT_CAPTURE_MPLANE
#define V4L2_PIX_FMT_MT21    v4l2_fourcc('M', 'M', '2', '1') /* Mediatek Block Mode  */

#define SUPPORTED_BUF_TYPE_VIDEO_CAPTURE V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE
#else
#define SUPPORTED_BUF_TYPE_VIDEO_CAPTURE V4L2_BUF_TYPE_VIDEO_CAPTURE
#endif

static const char *v4l2_format_name(unsigned int fourcc) {
    static char name[5];
    unsigned int i;

    for (i = 0; i < 4; ++i) {
        name[i] = fourcc & 0xff;
        fourcc >>= 8;
    }

    name[4] = '\0';
    return name;
}

VideoCapture::VideoCapture(const char* deviceName) : mDeviceName(deviceName) {
}

// NOTE:  This developmental code does not properly clean up resources in case of failure
//        during the resource setup phase.  Of particular note is the potential to leak
//        the file descriptor.  This must be fixed before using this code for anything but
//        experimentation.
bool VideoCapture::open() {
    // If we want a polling interface for getting frames, we would use O_NONBLOCK
//    int mDeviceFd = open(deviceName, O_RDWR | O_NONBLOCK, 0);
    ALOGD("VideoCapture:%s, CameraId: %s",__func__,mDeviceName);
    mDeviceFd = ::open(mDeviceName, O_RDWR, 0);
    if (mDeviceFd < 0) {
        ALOGE("failed to open device %s (%d = %s)", mDeviceName, errno, strerror(errno));
        return false;
    }

    v4l2_capability caps;
    {
        int result = ioctl(mDeviceFd, VIDIOC_QUERYCAP, &caps);
        if (result  < 0) {
            ALOGE("failed to get device caps for %s (%d = %s)", mDeviceName, errno, strerror(errno));
            return false;
        }
    }

    // Report device properties
    ALOGI("Open Device: %s (fd=%d)", mDeviceName, mDeviceFd);
    ALOGI("  Driver: %s", caps.driver);
    ALOGI("  Card: %s", caps.card);
    ALOGI("  Version: %u.%u.%u",
            (caps.version >> 16) & 0xFF,
            (caps.version >> 8)  & 0xFF,
            (caps.version)       & 0xFF);
    ALOGI("  All Caps: %08X", caps.capabilities);
    ALOGI("  Dev Caps: %08X", caps.device_caps);

    // Enumerate the available capture formats (if any)
    ALOGI("Supported capture formats:");
    v4l2_fmtdesc formatDescriptions;
    formatDescriptions.type = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    for (int i=0; true; i++) {
        formatDescriptions.index = i;
        if (ioctl(mDeviceFd, VIDIOC_ENUM_FMT, &formatDescriptions) == 0) {
            ALOGI("  %2d: %s 0x%08X 0x%X %s",
                   i,
                   formatDescriptions.description,
                   formatDescriptions.pixelformat,
                   formatDescriptions.flags,
                   v4l2_format_name(formatDescriptions.pixelformat)
            );
        } else {
            // No more formats available
            break;
        }
    }

    // Verify we can use this device for video capture
    if ((caps.capabilities & V4L2_CAP_STREAMING) == 0) {
        ALOGE("Streaming not supported by %s.", mDeviceName);
        return false;
    }
    if (((caps.capabilities & V4L2_CAP_VIDEO_CAPTURE) == 0) &&
        ((caps.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) == 0)) {
        ALOGE("Capture not supported by %s.", mDeviceName);
        return false;
    }

    // Set our desired output format
    v4l2_format format;
    format.type = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
#if SUPPORT_CAPTURE_MPLANE
    format.fmt.pix_mp.width = 1280;
    format.fmt.pix_mp.height = 720;
    format.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_UYVY;
    format.fmt.pix_mp.field = V4L2_FIELD_NONE;
    format.fmt.pix_mp.num_planes = 1;
    format.fmt.pix_mp.flags = 0;

    for (int i = 0; i < format.fmt.pix_mp.num_planes; i++) {
        format.fmt.pix_mp.plane_fmt[i].bytesperline = 0;
        format.fmt.pix_mp.plane_fmt[i].sizeimage = 0;
    }
#else
    format.fmt.pix.pixelformat = V4L2_PIX_FMT_UYVY;
    format.fmt.pix.width = 1280;                     // TODO:  Can we avoid hard coding dimensions?
    format.fmt.pix.height = 720;                    // For now, this works with available hardware
    format.fmt.pix.field = V4L2_FIELD_NONE;    // TODO:  Do we need to specify this?
    ALOGI("Requesting format %c%c%c%c (0x%08X)",
          ((char*)&format.fmt.pix.pixelformat)[0],
          ((char*)&format.fmt.pix.pixelformat)[1],
          ((char*)&format.fmt.pix.pixelformat)[2],
          ((char*)&format.fmt.pix.pixelformat)[3],
          format.fmt.pix.pixelformat);
#endif
    if (ioctl(mDeviceFd, VIDIOC_S_FMT, &format) < 0) {
        ALOGE("VIDIOC_S_FMT: %s", strerror(errno));
    }

    // Report the current output format
    format.type = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(mDeviceFd, VIDIOC_G_FMT, &format) == 0) {

#if SUPPORT_CAPTURE_MPLANE
        mPlaneCount = format.fmt.pix_mp.num_planes;
        mFormat = format.fmt.pix_mp.pixelformat;
        mWidth = format.fmt.pix_mp.width;
        mHeight = format.fmt.pix_mp.height;
        mStride = format.fmt.pix_mp.plane_fmt[0].bytesperline;
        ALOGI("Current output format: fmt=%s %ux%u, %u planes",
            v4l2_format_name(format.fmt.pix_mp.pixelformat),
            format.fmt.pix_mp.width, format.fmt.pix_mp.height,
            format.fmt.pix_mp.num_planes);

        for (int i = 0; i < format.fmt.pix_mp.num_planes; i++) {
            ALOGI(" * Stride %u, buffer size %u",
                    format.fmt.pix_mp.plane_fmt[i].bytesperline,
                    format.fmt.pix_mp.plane_fmt[i].sizeimage);
        }
#else
        mPlaneCount = 1;
        mFormat = format.fmt.pix.pixelformat;
        mWidth  = format.fmt.pix.width;
        mHeight = format.fmt.pix.height;
        mStride = format.fmt.pix.bytesperline;

        ALOGI("Current output format: fmt=0x%X, %ux%u, pitch=%d",
               format.fmt.pix.pixelformat,
               format.fmt.pix.width,
               format.fmt.pix.height,
               format.fmt.pix.bytesperline
        );
#endif
    } else {
        ALOGE("VIDIOC_G_FMT: %s", strerror(errno));
        return false;
    }

    // Make sure we're initialized to the STOPPED state
    mRunMode = STOPPED;
    mFrameReady = false;

    // Ready to go!
    return true;
}

void VideoCapture::close() {
    ALOGD("VideoCapture::close");
    // Stream should be stopped first!
    assert(mRunMode == STOPPED);

    if (isOpen()) {
        ALOGD("closing video device file handled %d", mDeviceFd);
        ::close(mDeviceFd);
        mDeviceFd = -1;
    }
}

bool VideoCapture::isStreamRunning() {
    return (mRunMode == RUN);
}

bool VideoCapture::startStream(std::function<void(VideoCapture*, v4l2_buffer*, void*)> callback) {
    ALOGD("VideoCapture:%s, CameraId: %s",__func__,mDeviceName);

    // Set the state of our background thread
    int i;
    int prevRunMode = mRunMode.fetch_or(RUN);
    if (prevRunMode & RUN) {
        // The background thread is already running, so we can't start a new stream
        ALOGE("Already in RUN state, so we can't start a new streaming thread");
        return false;
    }

    // Tell the L4V2 driver to prepare our streaming buffers
    v4l2_requestbuffers bufrequest;
    bufrequest.type = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    bufrequest.memory = V4L2_MEMORY_MMAP;
    bufrequest.count = 3;
    if (ioctl(mDeviceFd, VIDIOC_REQBUFS, &bufrequest) < 0) {
        ALOGE("VIDIOC_REQBUFS: %s", strerror(errno));
        return false;
    }
    mBufRequestCount = bufrequest.count > 3 ? 3 : bufrequest.count;

    mBufferInfo[QUE].type   = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    mBufferInfo[QUE].memory = V4L2_MEMORY_MMAP;
    mBufferInfo[DEQ].type   = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    mBufferInfo[DEQ].memory = V4L2_MEMORY_MMAP;

    v4l2_buffer bufreq;
#if SUPPORT_CAPTURE_MPLANE
    struct v4l2_plane planes[VIDEO_MAX_PLANES];
#endif

    // Get the information on the buffer that was created for us
    for (i = 0; i < mBufRequestCount; i++) {
        memset(&bufreq, 0, sizeof(bufreq));

        bufreq.type     = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
        bufreq.memory   = V4L2_MEMORY_MMAP;
        bufreq.index    = i;
#if SUPPORT_CAPTURE_MPLANE
        memset(planes, 0, sizeof(planes));
        bufreq.length   = VIDEO_MAX_PLANES;
        bufreq.m.planes = planes;
#endif
        if (ioctl(mDeviceFd, VIDIOC_QUERYBUF, &bufreq) < 0) {
            ALOGE("VIDIOC_QUERYBUF: %s", strerror(errno));
            return false;
        }

        for (int planeIndex = 0; planeIndex < mPlaneCount; ++planeIndex) {
            unsigned int length;
            unsigned int offset;
#if SUPPORT_CAPTURE_MPLANE
            length = bufreq.m.planes[planeIndex].length;
            offset = bufreq.m.planes[planeIndex].m.mem_offset;
#else
            offset = bufreq.m.offset;
            length = bufreq.length;
#endif
            ALOGI("Buffer[%d][%d] : offset: %d, length: %d", i, planeIndex, offset, length);

            // Get a pointer to the buffer contents by mapping into our address space
            mPixelBuffer[i][planeIndex] = mmap(
                    NULL,
                    length,
                    PROT_READ | PROT_WRITE,
                    MAP_SHARED,
                    mDeviceFd,
                    offset
            );
            if( mPixelBuffer[i][planeIndex] == MAP_FAILED) {
                ALOGE("mmap: %s", strerror(errno));
                return false;
            }
            memset(mPixelBuffer[i][planeIndex], 0, length);
            mPixelBufferLength[i][planeIndex] = length;
            ALOGI("Buffer mapped at %p, length %d", mPixelBuffer[i][planeIndex], mPixelBufferLength[i][planeIndex]);
        }

#if SUPPORT_CAPTURE_MPLANE
        bufreq.type     = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
        bufreq.memory   = V4L2_MEMORY_MMAP;
        bufreq.index    = i;
        bufreq.length   = mPlaneCount;
        bufreq.m.planes = planes;
        ALOGI("IOCTL VIDIOC_QBUF, length=%d, plen=%d", bufreq.length, bufreq.m.planes[0].length);
#endif
        // Queue the first capture buffer
        if (ioctl(mDeviceFd, VIDIOC_QBUF, &bufreq) < 0) {
            ALOGE("VIDIOC_QBUF: %s", strerror(errno));
            return false;
        }
    }

    // Start the video stream
    int type = mBufferInfo[0].type;
    if (ioctl(mDeviceFd, VIDIOC_STREAMON, &type) < 0) {
        ALOGE("VIDIOC_STREAMON: %s", strerror(errno));
        return false;
    }

    isCamStreamON = true;

    // Remember who to tell about new frames as they arrive
    mCallback = callback;

    // Fire up a thread to receive and dispatch the video frames
    mCaptureThread = std::thread([this](){ collectFrames(); });

    ALOGD("Stream started.");
#ifdef WRITE_TO_FILE
    remove("/sdcard/evs.yuv");
#endif
    return true;
}


void VideoCapture::stopStream() {
    ALOGD("VideoCapture:%s, CameraId: %s",__func__,mDeviceName);

    isCamStreamON = false;
    usleep(100 * 1000); // Added to ensure the other dependent thread stops properly

    int i;
    // Tell the background thread to stop
    int prevRunMode = mRunMode.fetch_or(STOPPING);
    if (prevRunMode == STOPPED) {
        // The background thread wasn't running, so set the flag back to STOPPED
        mRunMode = STOPPED;
    } else if (prevRunMode & STOPPING) {
        ALOGE("stopStream called while stream is already stopping.  Reentrancy is not supported!");
        return;
    } else {
        ALOGD("waiting for Capture thread stopped.");
        // Block until the background thread is stopped
        if (mCaptureThread.joinable()) {
            mCaptureThread.join();
        }

        // Stop the underlying video stream (automatically empties the buffer queue)
        int type = mBufferInfo[0].type;
        if (ioctl(mDeviceFd, VIDIOC_STREAMOFF, &type) < 0) {
            ALOGE("VIDIOC_STREAMOFF: %s", strerror(errno));
        }

        ALOGD("Capture thread stopped.");
    }

    // Unmap the buffers we allocated
    for (i = 0; i < mBufRequestCount; i++) {
        for (int planeIndex = 0; planeIndex < mPlaneCount; ++planeIndex) {
            munmap(mPixelBuffer[i][planeIndex], mPixelBufferLength[i][planeIndex]);
        }
    }

    // Tell the L4V2 driver to release our streaming buffers
    v4l2_requestbuffers bufrequest;
    bufrequest.type = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    bufrequest.memory = V4L2_MEMORY_MMAP;
    bufrequest.count = 0;
    if(ioctl(mDeviceFd, VIDIOC_REQBUFS, &bufrequest) < 0) {
        ALOGE("%d VIDIOC_REQBUF: %s",__LINE__, strerror(errno));
    }

    // Drop our reference to the frame delivery callback interface
    mCallback = nullptr;
    mBufRequestCount = 0;
}


void VideoCapture::markFrameReady() {
    mFrameReady = true;
};


bool VideoCapture::returnFrame(int idx) {
    // We're giving the frame back to the system, so clear the "ready" flag
    mFrameReady = false;

#if SUPPORT_CAPTURE_MPLANE
    struct v4l2_plane planes[VIDEO_MAX_PLANES];
    memset(planes, 0, sizeof planes);
    memset(&mBufferInfo[QUE], 0, sizeof(v4l2_buffer));
    mBufferInfo[QUE].type     = SUPPORTED_BUF_TYPE_VIDEO_CAPTURE;
    mBufferInfo[QUE].memory   = V4L2_MEMORY_MMAP;
    mBufferInfo[QUE].length   = mPlaneCount;
    mBufferInfo[QUE].m.planes = planes;
#endif
    mBufferInfo[QUE].index = idx;
    // Requeue the buffer to capture the next available frame
    if (ioctl(mDeviceFd, VIDIOC_QBUF, &mBufferInfo[QUE]) < 0) {
        ALOGE("%d VIDIOC_QBUF: %s", __LINE__, strerror(errno));
//        DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_ERROR);
        return false;
    }

    return true;
}

// This runs on a background thread to receive and dispatch video frames
void VideoCapture::collectFrames() {
    int index;
#ifdef DEBUG_FPS
    int cnt = 0;
    struct timeval begin, end;
#endif
    // Run until our atomic signal is cleared
    while (mRunMode == RUN) {
        // Wait for a buffer to be ready
#if SUPPORT_CAPTURE_MPLANE
        struct v4l2_plane planes[VIDEO_MAX_PLANES];
        memset(planes, 0, sizeof planes);
        mBufferInfo[DEQ].length = VIDEO_MAX_PLANES;
        mBufferInfo[DEQ].m.planes = planes;
#endif

#ifdef DEBUG_FPS
        if (cnt == 0) {
            gettimeofday(&begin, NULL);
        }
#endif
        if (ioctl(mDeviceFd, VIDIOC_DQBUF, &mBufferInfo[DEQ]) < 0) {
            ALOGE("VIDIOC_DQBUF: %s", strerror(errno));
            // DLOGE("%d:%d", DTC_CAMERA_CAPTURE, DTC_STATUS_ERROR);
            break;
        }

#ifdef DEBUG_FPS
        cnt++;
        if (cnt >= 30) {
            gettimeofday(&end, NULL);
            ALOGE("Camera fps [%d]",(int) (30.0 / ((end.tv_sec * 1000 + end.tv_usec / 1000 - begin.tv_sec * 1000 - begin.tv_usec / 1000) * 1.0 / 1000)));
            cnt = 0;
        }
#endif
        index = mBufferInfo[DEQ].index;
        markFrameReady();

        // If a callback was requested per frame, do that now
        if (mCallback) {
#if SUPPORT_CAPTURE_MPLANE
#ifdef WRITE_TO_FILE

    if (frameCount < MAX_FRAME_COUNT) {
        int fd = ::open("/sdcard/evs.yuv", O_CREAT | O_WRONLY | O_APPEND,
                      S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH);
        for (int i = 0; i < mPlaneCount; i++) {
            uint8_t *data = (uint8_t *)mPixelBuffer[index][i];
            struct v4l2_buffer *bufInfo = &mBufferInfo[DEQ];
            unsigned int length;

            length = bufInfo->m.planes[i].bytesused;

            data += bufInfo->m.planes[i].data_offset;
            length -= bufInfo->m.planes[i].data_offset;

            if(fd != -1){
                ALOGI("WRITE frame=%d, planes[%d].offset=%u, used=%u, len=%u", frameCount, i,
                     bufInfo->m.planes[i].data_offset, bufInfo->m.planes[i].bytesused, length);
                int ret = write(fd, data, length);
                if (ret < 0) {
                    ALOGI("WRITE FAILED frame=%d -------", frameCount);
                }
            }
        }
        ::close(fd);
        frameCount++;
    }
#endif
            mCallback(this, &mBufferInfo[DEQ], mPixelBuffer[index]);
#else
            mCallback(this, &mBufferInfo[DEQ], mPixelBuffer[index][0]);
#endif
        }
    }

    // Mark ourselves stopped
    ALOGD("VideoCapture thread ending");
    mRunMode = STOPPED;
}

} // namespace implementation
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
