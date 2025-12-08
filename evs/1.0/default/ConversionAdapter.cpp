/*
 * ConversionAdapter.cpp
 *
 *  Created on: 18-Feb-2019
 *      Author: neeraj
 */

#include "ConversionAdapter.h"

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

#ifdef EVS_CODE_DEBUG
#define MDP_DEBUG  ALOGE
#else
#define MDP_DEBUG  ALOGV
#endif

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

ConversionAdapter::ConversionAdapter(int videoNodeIndex) {

    int ret = -1;
     mDeviceName = new char[50];
    ret = findVideoNodeByName((char *)"mtk-mdp", videoNodeIndex, (char*)mDeviceName);
    if (ret) {
        ALOGE("can not find mdp node\n");
    }

}
ConversionAdapter::~ConversionAdapter() {
    delete[] mDeviceName;
}

int ConversionAdapter::open() {
    ALOGI("ConversionAdapter:: Open dev=%s", mDeviceName);
    int mdpFd = -1;
    int ret = -1;

    mdpFd = ::open(mDeviceName, O_RDWR, 0);
    if (mdpFd < 0) {
        ALOGE("failed to open MDP device %s (%d = %s)", mDeviceName, errno, strerror(errno));
        return ret;
    }
    mMdpDeviceFd = mdpFd;

    return mdpFd;
}

void ConversionAdapter::close() {
    ALOGI("ConversionAdapter:: close dev=%s", mDeviceName);
    // Stream should be stopped first!
    //assert(mRunMode == STOPPED);
    if(mMdpDeviceFd < 1) {
        ALOGE("MDP %s Fd already closed",__func__);
        return;
    }
    if (mMdpDeviceFd > 0) {
        ALOGE("closing mdp device  %d", mMdpDeviceFd);
        ::close(mMdpDeviceFd);
        mMdpDeviceFd = -1;
    }

}

int ConversionAdapter::findVideoNodeByName(char *name, int index, char *videoNode) {
    int i;
    int fd = -1;
    char dev_path[64];
    struct v4l2_capability cap;
    int matchCount = -1;

    for (i = 0; i < 100; i++) {
        sprintf(dev_path, "/dev/video%d", i);
        MDP_DEBUG("enumerate %s\n", dev_path);
        if(access(dev_path, F_OK) !=0) {
            MDP_DEBUG("Can not access %s, will break\n", dev_path);
            break;
        }

        fd = ::open(dev_path, O_RDWR, 0);
        if (fd < 0) {
            MDP_DEBUG("can not open %s: %s\n", dev_path, strerror(errno));
            continue;
        }
        memset(&cap, 0, sizeof(cap));
        if(ioctl(fd, VIDIOC_QUERYCAP, &cap) == 0){
            if(strlen((char *)cap.driver)!=0) {
                MDP_DEBUG("cap.driver is %s", cap.driver);
                if (strstr((char *)cap.driver, name)) {
                    matchCount++;
                    ALOGI("find %d match device node %s", matchCount, dev_path);
                    memcpy(videoNode, dev_path, strlen(dev_path)+1);
                    if (fd > 0) {
                        ::close(fd);
                        fd = -1;
                    }

                    if (matchCount != index) {
                       continue;
                    }
                    return 0;
                }
                MDP_DEBUG("%s did not match %s\n", dev_path, videoNode);
                if (fd > 0) {
                    ::close(fd);
                    fd = -1;
                }
                continue;
            }
        } else {
            MDP_DEBUG("%s query capability fail", dev_path);
            if (fd > 0) {
                ::close(fd);
                fd = -1;
            }
        }
    }
    ALOGE("enumerate all node, but not match %s\n", videoNode);
    return -1;
}


int ConversionAdapter::setFormat(__u32 inWidth, __u32 inHeight, __u32 inPixFormat,
        __u32 outWidth, __u32 outHeight, __u32 outPixFormat) {
    ALOGI("ConversionAdapter::setFormat dev=%s", mDeviceName);
    if(mMdpDeviceFd < 1) {
        ALOGE("MDP %s Fd already closed",__func__);
        return -1;
    }
    int ret = -1;
    v4l2_format inFormat;

    memset(&inFormat, 0, sizeof(inFormat));

    inFormat.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    inFormat.fmt.pix_mp.pixelformat = inPixFormat;
    inFormat.fmt.pix_mp.num_planes = 1;
    inFormat.fmt.pix_mp.field = V4L2_FIELD_NONE;
    inFormat.fmt.pix_mp.width = inWidth;
    inFormat.fmt.pix_mp.height = inHeight;

    v4l2_format outFormat;
    memset(&outFormat, 0, sizeof(outFormat));

    outFormat.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
#ifdef USE_HW_SCALING
    outFormat.fmt.pix_mp.width = outWidth;
    outFormat.fmt.pix_mp.height = outHeight;
#else
    outFormat.fmt.pix_mp.width = inWidth;
    outFormat.fmt.pix_mp.height = inHeight;
#endif
    outFormat.fmt.pix_mp.pixelformat = outPixFormat;
    outFormat.fmt.pix_mp.field = V4L2_FIELD_NONE;
    outFormat.fmt.pix_mp.num_planes = 1;

    ret = ioctl(mMdpDeviceFd, VIDIOC_S_FMT, inFormat);
    if (ret < 0) {
        ALOGE("mdp input VIDIOC_S_FMT: %s", strerror(errno));
        return ret;
    }

    memset(&inFormat, 0, sizeof(struct v4l2_format));
    inFormat.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    ret = ioctl(mMdpDeviceFd, VIDIOC_G_FMT, &inFormat);
    if (ret == 0) {
        ALOGI("mdp input Current  format: fmt=0x%X %ux%u, %u planes",
                inFormat.fmt.pix_mp.pixelformat, inFormat.fmt.pix_mp.width,
                inFormat.fmt.pix_mp.height, inFormat.fmt.pix_mp.num_planes);

        for (int i = 0; i < inFormat.fmt.pix_mp.num_planes; i++) {
            ALOGI(" * mdp input Stride %u, buffer size %u",
                    inFormat.fmt.pix_mp.plane_fmt[i].bytesperline,
                    inFormat.fmt.pix_mp.plane_fmt[i].sizeimage);
        }
    } else {
        ALOGE("mdp input VIDIOC_G_FMT: %s", strerror(errno));
    }

    ret = ioctl(mMdpDeviceFd, VIDIOC_S_FMT, &outFormat);
    if (ret < 0) {
        ALOGE("mdp output VIDIOC_S_FMT: %s", strerror(errno));
        return ret;
    }

    // Report the current output format
    memset(&outFormat, 0, sizeof(struct v4l2_format));
    outFormat.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    ret = ioctl(mMdpDeviceFd, VIDIOC_G_FMT, &outFormat);
    if (ret == 0) {
        ALOGI("mdp output Current format: fmt=0x%X %ux%u",
                outFormat.fmt.pix_mp.pixelformat, outFormat.fmt.pix_mp.width,
                outFormat.fmt.pix_mp.height);
    } else {
        ALOGE("mdp output VIDIOC_G_FMT: %s", strerror(errno));
    }
    mInWidth = inWidth;
    mInHeight = inHeight;
    mOutWidth = outWidth; 
    mOutHeight = outHeight;

    return 0;
}

int ConversionAdapter::startStream() {
    ALOGI("ConversionAdapter::startStream dev=%s", mDeviceName);

    v4l2_requestbuffers bufrequest;
    int ret;

    //request buffer for mdp input
    memset(&bufrequest, 0, sizeof(v4l2_requestbuffers));

    bufrequest.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    bufrequest.memory = V4L2_MEMORY_USERPTR;
    bufrequest.count = 3;
    ret = ioctl(mMdpDeviceFd, VIDIOC_REQBUFS, &bufrequest);
    if (ret < 0) {
        ALOGE("mdp input VIDIOC_REQBUFS: %s", strerror(errno));
        return ret;
    }
    ALOGI("mdp input request %d buffers", bufrequest.count);

    //request buffer for mdp output
    memset(&bufrequest, 0, sizeof(v4l2_requestbuffers));

    bufrequest.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    bufrequest.memory = V4L2_MEMORY_USERPTR;
    bufrequest.count = 3;
    ret = ioctl(mMdpDeviceFd, VIDIOC_REQBUFS, &bufrequest);
    if (ret < 0) {
        ALOGE("mdp output VIDIOC_REQBUFS: %s", strerror(errno));
        return ret;
    }
    ALOGI("mdp output request %d buffers", bufrequest.count);

    //streamon mdp input
    int mdptype = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    ret = ioctl(mMdpDeviceFd, VIDIOC_STREAMON, &mdptype);
    if (ret < 0) {
        ALOGE("mdp input VIDIOC_STREAMON: %s", strerror(errno));
        return ret;
    }
    ALOGI("mdp streamon input");

    //streamon mdp output
    mdptype = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    ret = ioctl(mMdpDeviceFd, VIDIOC_STREAMON, &mdptype);
    if (ret < 0) {
        ALOGE("mdp output VIDIOC_STREAMON: %s", strerror(errno));
        return ret;
    }
    ALOGI("mdp streamon output");

    return 0;
}

int ConversionAdapter::stopStream() {
    ALOGI("ConversionAdapter::stopStream dev=%s", mDeviceName);
    if(mMdpDeviceFd < 1) {
        ALOGE("MDP %s Fd already closed",__func__);
        return -1;
    }
    int ret = -1;
    int type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    //streamoff mdp input
    ret = ioctl(mMdpDeviceFd, VIDIOC_STREAMOFF, &type);
    if (ret < 0) {
        ALOGE("mdp input VIDIOC_STREAMOFF: %s", strerror(errno));
    }
    ALOGI("mdp fd %d input streamoff", mMdpDeviceFd);

    type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    ret = ioctl(mMdpDeviceFd, VIDIOC_STREAMOFF, &type);
    if (ret < 0) {
        ALOGE("mdp output VIDIOC_STREAMOFF: %s", strerror(errno));
    }
    ALOGI("mdp fd %d output streamoff", mMdpDeviceFd);

    // Tell the L4V2 driver to release our streaming buffers
    v4l2_requestbuffers mdpinbufrequest;
    mdpinbufrequest.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    mdpinbufrequest.memory = V4L2_MEMORY_USERPTR;
    mdpinbufrequest.count = 0;
    ret = ioctl(mMdpDeviceFd, VIDIOC_REQBUFS, &mdpinbufrequest);
    if (ret < 0) {
        ALOGE("request 0 buffers for mdp input fail");
    }

    v4l2_requestbuffers mdpoutbufrequest;
    mdpoutbufrequest.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    mdpoutbufrequest.memory = V4L2_MEMORY_USERPTR;
    mdpoutbufrequest.count = 0;
    ret = ioctl(mMdpDeviceFd, VIDIOC_REQBUFS, &mdpoutbufrequest);
    if (ret < 0) {
        ALOGE("request 0 buffers for mdp output fail");
    }

    return 0;

}

int ConversionAdapter::convertFrame(int inputindex, const void *mdpInputPtr,
        int outputindex, void *mdpOutputPtr) {
    ALOGV("ConversionAdapter:: dev=%s", mDeviceName);
    struct v4l2_buffer mdp_input;
    struct v4l2_buffer mdp_output;
    //static void *buff = NULL;
    int ret = -1;
    struct v4l2_plane in_planes[VIDEO_MAX_PLANES];
    struct v4l2_plane out_planes[VIDEO_MAX_PLANES];

    memset(in_planes, 0, sizeof(in_planes));
    memset(out_planes, 0, sizeof(out_planes));
    memset(&mdp_input, 0, sizeof(mdp_input));
    memset(&mdp_output, 0, sizeof(mdp_output));

    mdp_input.m.planes = in_planes;
    mdp_output.m.planes = out_planes;

    mdp_input.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    mdp_input.index = inputindex;
    mdp_input.field = V4L2_FIELD_NONE;
    mdp_input.memory = V4L2_MEMORY_USERPTR;
#if SUPPORT_CAPTURE_MPLANE
    void **dataPtr = (void **)mdpInputPtr;
    mdp_input.length = 2;
    mdp_input.m.planes[0].bytesused = mInWidth * mInHeight;
    mdp_input.m.planes[0].length = mInWidth * mInHeight;
    mdp_input.m.planes[0].data_offset = 0;
    mdp_input.m.planes[0].m.userptr = (unsigned long) dataPtr[0];
    mdp_input.m.planes[1].bytesused = mInWidth * mInHeight / 2;
    mdp_input.m.planes[1].length = mInWidth * mInHeight / 2;
    mdp_input.m.planes[1].data_offset = 0;
    mdp_input.m.planes[1].m.userptr = (unsigned long) dataPtr[1];
    MDP_DEBUG("mdp input qbuf index=%d, ptr[0]=%p, ptr[1]=%p", inputindex, dataPtr[0], dataPtr[1]);
#else
    mdp_input.length = 1;
    mdp_input.m.planes[0].bytesused = mInWidth * mInHeight * 2;
    mdp_input.m.planes[0].length = mInWidth * mInHeight * 2;
    mdp_input.m.planes[0].data_offset = 0;
    mdp_input.m.planes[0].m.userptr = (unsigned long) mdpInputPtr;
    MDP_DEBUG("mdp input qbuf index=%d, ptr=%p, userptr %lx", inputindex, mdpInputPtr,
            mdp_input.m.planes[0].m.userptr);
#endif // SUPPORT_CAPTURE_MPLANE

    ret = ioctl(mMdpDeviceFd, VIDIOC_QBUF, &mdp_input);

    if (ret < 0) {
        ALOGE("mdp input VIDIOC_QBUF return %d : %s", ret, strerror(errno));
        return ret;
    }

    mdp_output.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    mdp_output.index = outputindex;
    mdp_output.memory = V4L2_MEMORY_USERPTR;
    mdp_output.field = V4L2_FIELD_NONE;
    mdp_output.length = 1;
#ifdef USE_HW_SCALING
    mdp_output.m.planes[0].bytesused = mOutWidth * mOutHeight * 3;
#else
    mdp_output.m.planes[0].bytesused = mInWidth * mInHeight * 3;
#endif
    mdp_output.m.planes[0].length = mdp_output.m.planes[0].bytesused;
    mdp_output.m.planes[0].data_offset = 0;
    mdp_output.m.planes[0].m.userptr = (unsigned long) mdpOutputPtr;
    MDP_DEBUG("mdp output qbuf index=%d, ptr=%p", outputindex, mdpOutputPtr);
    ret = ioctl(mMdpDeviceFd, VIDIOC_QBUF, &mdp_output);
    if (ret < 0) {
        ALOGE("mdp output VIDIOC_QBUF return %d : %s", ret, strerror(errno));
        return ret;
    }

    mdp_input.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    mdp_input.memory = V4L2_MEMORY_USERPTR;
    ret = ioctl(mMdpDeviceFd, VIDIOC_DQBUF, &mdp_input);
    if (ret < 0) {
        ALOGE("mdp intput VIDIOC_DQBUF return %d: %s", ret, strerror(errno));
        return ret;
    }

    mdp_output.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    mdp_output.memory = V4L2_MEMORY_USERPTR;
    ret = ioctl(mMdpDeviceFd, VIDIOC_DQBUF, &mdp_output);
    if (ret < 0) {
        ALOGE("mdp output VIDIOC_QBUF return %d: %s", ret, strerror(errno));
        return ret;
    }
    return 0;
}

} /* namespace implementation */
} /* namespace V1_0 */
} /* namespace evs */
} /* namespace automotive */
} /* namespace hardware */
} /* namespace android */
