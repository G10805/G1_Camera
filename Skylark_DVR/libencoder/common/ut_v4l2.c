/* Copyright Statement:
 *
 * This software/firmware and related documentation ("MediaTek Software") are
 * protected under relevant copyright laws. The information contained herein
 * is confidential and proprietary to MediaTek Inc. and/or its licensors.
 * Without the prior written permission of MediaTek inc. and/or its licensors,
 * any reproduction, modification, use or disclosure of MediaTek Software,
 * and information contained herein, in whole or in part, shall be strictly prohibited.
*/
/* MediaTek Inc. (C) 2016. All rights reserved.
 * Author: Rick Chang <rick.chang@mediatek.com>
 *
 * BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
 * THAT THE SOFTWARE/FIRMWARE AND ITS DOCUMENTATIONS ("MEDIATEK SOFTWARE")
 * RECEIVED FROM MEDIATEK AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER ON
 * AN "AS-IS" BASIS ONLY. MEDIATEK EXPRESSLY DISCLAIMS ANY AND ALL WARRANTIES,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR NONINFRINGEMENT.
 * NEITHER DOES MEDIATEK PROVIDE ANY WARRANTY WHATSOEVER WITH RESPECT TO THE
 * SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY, INCORPORATED IN, OR
 * SUPPLIED WITH THE MEDIATEK SOFTWARE, AND RECEIVER AGREES TO LOOK ONLY TO SUCH
 * THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO. RECEIVER EXPRESSLY ACKNOWLEDGES
 * THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES
 * CONTAINED IN MEDIATEK SOFTWARE. MEDIATEK SHALL ALSO NOT BE RESPONSIBLE FOR ANY MEDIATEK
 * SOFTWARE RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
 * STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND MEDIATEK'S ENTIRE AND
 * CUMULATIVE LIABILITY WITH RESPECT TO THE MEDIATEK SOFTWARE RELEASED HEREUNDER WILL BE,
 * AT MEDIATEK'S OPTION, TO REVISE OR REPLACE THE MEDIATEK SOFTWARE AT ISSUE,
 * OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE CHARGE PAID BY RECEIVER TO
 * MEDIATEK FOR SUCH MEDIATEK SOFTWARE AT ISSUE.
*/
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <poll.h>
#include <linux/videodev2.h>
#include <sys/eventfd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <assert.h>
#include "ut_v4l2.h"
#include "mtk_venc_tlc_if.h"
#include "val_types_public.h"
#include "val_api_public.h"
#include "mtk_vcodec_optee_if.h"


#ifdef USE_DMA_BUF_HEAP
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#endif

/* for normal buffer */
#define ION_SYSTEM_HEAP_NAME	"ion_system_heap"
#define MTK_ION_MM_HEAP_NAME	"mtk_ion_mm_heap"
/* for security buffer */
#define MTK_ION_SVP_HEAP_NAME	"ion_svp_heap"

#define MAX_PATH_SIZE 300
#define MAX_NAME_SIZE 300
#if VCODEC_ON_FPGA
#define TIMEOUT (5000 * 1000)
#else
#define TIMEOUT (1000 )
#endif
#define vdec_driver_support 1

#define FRAME_BUF 262144

static unsigned char gOutBuf[FRAME_BUF];
size_t gSize =0;
static unsigned frameCount =0;

enum Ut_Chip_Name_Type ut_chip_name = UT_CHIP_NAME_MT2701;

enum ut_attr_type {
	UT_ATTR_Q_EMPTY = 1
};
#define ION_DEVICE  "/dev/ion"
#define VCU_DEVICE  "/dev/vcu"

//#define DMA_BUF_HEAP_NAME  "/dev/mtk_mm"
#define DMA_BUF_HEAP_NAME  "/dev/dma_heap/mtk_mm"
#define DMA_BUF_SVP_HEAP_NAME  "/dev/dma_heap/mtk_svp"

struct ut_buf_ctx {
	struct v4l2_format fmt;
	struct v4l2_crop crop;
	struct v4l2_streamparm sparm;
	struct v4l2_selection sel;
	struct v4l2_fmtdesc *fmtdesc;
	int fmtdesc_num;
	enum v4l2_memory mem_type;
	struct ut_buf *buf_list;
	struct ut_buf *free_list;
	int buf_num;
	ut_buf_handle buf_handle;
	void *user_data;
};

struct ut_ctx {
	int dev_fd;
	char dev_path[MAX_PATH_SIZE];
	char dev_name[MAX_NAME_SIZE];

	pthread_t thread;
	bool start_thread;

	char in_file_path[MAX_PATH_SIZE];
	char out_file_path[MAX_PATH_SIZE];
	bool out_file;

	bool check_hash;
	char check_hash_path[MAX_PATH_SIZE];
	void *check_udata;
	ut_hash_handle check_handle;

	bool gen_hash;
	char gen_hash_path[MAX_PATH_SIZE];
	void *gen_udata;
	ut_hash_handle gen_handle;

	int in_data_num;
	int out_data_num;
	int attr;
	int fps;
	long long time_start;
	long long time_end;
	long long start_play_time;
	long long times_minus;
	long long last_virtual_time;
	int cur_tid;
	int qp_map_fd;
	char *qp_map_va;
	int roi;
    int qp_map_qp;

	struct v4l2_control ctrl;
	struct v4l2_ext_controls ext_controls;
	struct v4l2_capability cap;

	struct ut_buf_ctx out_ctx;
	struct ut_buf_ctx cap_ctx;

	int svp_mode;
	int is_jpeg;
	int test_perf;
	MTK_VENC_TLC_IF mtk_venc_tlc_if;
	MTK_VCODEC_OPTEE_IF mtk_vcodec_optee_if;
};

static int i4UTIonDevFd = -1;
static unsigned int mHeapId = -1;
static int i4UTVCUDevFd = -1;
static int i4IonStatus = -1;
static int i4DMAHeapFd = -1;

#define UT_LOG(level, fmt, arg...)		\
do {						\
	if (debug >= (level))			\
		printf(fmt , ## arg);		\
} while (0)

#define UT_ERR(fmt, arg...)					\
do {								\
	printf("(%s:%d)" fmt, __func__, __LINE__, ##arg);	\
} while (0)

#define UT_WARN(fmt, arg...)					\
do {								\
	printf("*** WARNING: " fmt, ##arg);	\
} while (0)

#define RET(x)					\
do {						\
	if ((x) != 0) {				\
		goto err;			\
	}					\
} while (0)

//UT_ERR("\'%s\' fail.\n", #x);	

struct ut_buf *ut_get_buf_list(struct ut_ctx *ctx,__u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx=V4L2_TYPE_IS_OUTPUT(buf_type) ?&ctx->out_ctx : &ctx->cap_ctx;
	return buf_ctx->buf_list;
}

void ut_get_chipname(void)
{
	FILE *stream;
	char buf[1024] = { 0 };
	int ret;

	stream = popen("cat /proc/device-tree/model", "r");

	if (NULL == stream) {
		perror("popen fail\n");
		exit(1);
	}

	ret = fread(buf, sizeof(buf), sizeof(char), stream);
	if (ret <= 0) {
		UT_ERR("fread fail. (%d)", ret);
	}
	pclose(stream);

	if (strstr(buf, "2701")) {
		ut_chip_name = UT_CHIP_NAME_MT2701;
	} else if (strstr(buf, "2712")) {
		ut_chip_name = UT_CHIP_NAME_MT2712;
	} else {
		UT_LOG(0,"Use default chip name MT2712.\n");
		ut_chip_name = UT_CHIP_NAME_MT2712;
	}
}

int64_t get_time_ms(void)
{
	int64_t time = 0;
	struct timeval tv;

	gettimeofday(&tv, NULL);
	time = (int64_t)(tv.tv_sec * 1000LL + tv.tv_usec / 1000);
	return time;
}

static void ut_fourcc2str(__u32 fmt, char *str)
{
	char a = fmt & 0xFF;
	char b = (fmt >> 8) & 0xFF;
	char c = (fmt >> 16) & 0xFF;
	char d = (fmt >> 24) & 0xFF;

	sprintf(str, "%c%c%c%c", a, b, c, d);
}

static void ut_show_fmt(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_format *fmt = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.fmt : &ctx->cap_ctx.fmt;
	char name[128];

	ut_fourcc2str(fmt->fmt.pix_mp.pixelformat, name);
	UT_LOG(1, "(%d) wxh: %dx%d, format: %s\n",
	       buf_type, fmt->fmt.pix_mp.width, fmt->fmt.pix_mp.height, name);
}

struct ut_ctx *ut_create_ctx(void)
{
	struct ut_ctx *ctx;
	ctx = calloc(1, sizeof(*ctx));
	if (!ctx) {
		UT_ERR("Out of memory.\n");
		return NULL;
	}
	ctx->dev_fd = -1;
	return ctx;
}

void ut_destroy_ctx(struct ut_ctx *ctx)
{
	if (ctx) {
		if (ctx->out_ctx.fmtdesc)
			free(ctx->out_ctx.fmtdesc);
		if (ctx->cap_ctx.fmtdesc)
			free(ctx->cap_ctx.fmtdesc);
		free(ctx);
	}
}

int ut_get_in_data_num(struct ut_ctx *ctx)
{
	return ctx->in_data_num;
}

int ut_get_out_data_num(struct ut_ctx *ctx)
{
	return ctx->out_data_num;
}

int ut_get_fd(struct ut_ctx *ctx)
{
	return ctx->dev_fd;
}

int ut_set_buf_num(struct ut_ctx *ctx, int num, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;

	buf_ctx->buf_num = num;
	return 0;
}

int ut_get_buf_num(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;

	return buf_ctx->buf_num;
}

int ut_get_num_planes(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
				? &ctx->out_ctx : &ctx->cap_ctx;

	return buf_ctx->fmt.fmt.pix_mp.num_planes;
}


int ut_get_fmtdesc_num(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;

	return buf_ctx->fmtdesc_num;
}
struct ut_buf_ctx* ut_get_ctx(struct ut_ctx *ctx,__u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
		            ? &ctx->out_ctx : &ctx->cap_ctx;
	return buf_ctx;
}

int ut_set_secure_mode(struct ut_ctx *ctx, int mode)
{
    ctx->svp_mode = mode;
    UT_LOG(0, "ctx->svp_mode:%d\n", ctx->svp_mode);
    return 0;
}

int ut_set_jpeg_mode(struct ut_ctx *ctx, int mode)
{
    ctx->is_jpeg = mode;
    UT_LOG(0, "ctx->is_jpeg:%d\n", ctx->is_jpeg);
    return 0;
}

int ut_set_venc_roi(struct ut_ctx *ctx, int roi, int qp)
{
    ctx->roi = roi;
    ctx->qp_map_qp = qp;
    return 0;
}

int ut_set_mem_type(struct ut_ctx *ctx, enum v4l2_memory mem_type, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;

	buf_ctx->mem_type = mem_type;
	return 0;
}

enum v4l2_memory ut_get_mem_type(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;

	return buf_ctx->mem_type;
}

int ut_set_dev_path(struct ut_ctx *ctx, const char *path)
{
	strncpy(ctx->dev_path, path, MAX_PATH_SIZE);
	return 0;
}

int ut_set_dev_name(struct ut_ctx *ctx, const char *name)
{
	strncpy(ctx->dev_name, name, MAX_NAME_SIZE);
	return 0;
}

const char *ut_get_dev_path(struct ut_ctx *ctx)
{
	return ctx->dev_path;
}

const char *ut_get_dev_name(struct ut_ctx *ctx)
{
	return ctx->dev_name;
}

int ut_set_in_file_path(struct ut_ctx *ctx, const char *path)
{
	strncpy(ctx->in_file_path, path, MAX_PATH_SIZE);
	return 0;
}

const char *ut_get_in_file_path(struct ut_ctx *ctx)
{
	return ctx->in_file_path;
}

int ut_set_out_file_path(struct ut_ctx *ctx, const char *path)
{
	strncpy(ctx->out_file_path, path, MAX_PATH_SIZE);
	ctx->out_file = true;
	return 0;
}

const char *ut_get_out_file_path(struct ut_ctx *ctx)
{
	return ctx->out_file_path;
}

int ut_set_in_md5_path(struct ut_ctx *ctx, const char *path)
{
	strncpy(ctx->check_hash_path, path, MAX_PATH_SIZE);
	ctx->check_hash = true;
	return 0;
}

const char *ut_get_in_md5_path(struct ut_ctx *ctx)
{
	return ctx->check_hash_path;
}

int ut_set_out_md5_path(struct ut_ctx *ctx, const char *path)
{
	strncpy(ctx->gen_hash_path, path, MAX_PATH_SIZE);
	ctx->gen_hash = true;
	return 0;
}

const char *ut_get_out_md5_path(struct ut_ctx *ctx)
{
	return ctx->gen_hash_path;
}

int ut_set_debug_level(struct ut_ctx *ctx, int level)
{
	debug = level;
	return 0;
}

int ut_set_perf_test(struct ut_ctx *ctx, int test_perf)
{
	ctx->test_perf = test_perf;
	return 0;
}
int ut_get_debug_level(struct ut_ctx *ctx)
{
	return debug;
}

int ut_set_buf_handle(struct ut_ctx *ctx, void *user_data, ut_buf_handle handle,
		__u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	buf_ctx->user_data = user_data;
	buf_ctx->buf_handle = handle;
	return 0;
}

int ut_set_check_hash_handle(struct ut_ctx *ctx, void *user_data, ut_hash_handle handle)
{
	ctx->check_udata = user_data;
	ctx->check_handle = handle;
	return 0;
}

int ut_set_gen_hash_handle(struct ut_ctx *ctx, void *user_data, ut_hash_handle handle)
{
	ctx->gen_udata = user_data;
	ctx->gen_handle = handle;
	return 0;
}

int ut_ioctl(struct ut_ctx *ctx, unsigned long req, void *data)
{
	int ret;

	ret = ioctl(ctx->dev_fd, req, data);
	if (ret == -1) {
		if (errno == EAGAIN)
			return -errno;
		return -1;
	}
	return 0;
}

static int ut_check_src_change(struct ut_ctx *ctx)
{
	struct v4l2_event e = { 0 };
	__u32 change;
	enum ut_ret_type ret = UT_RET_OK;
	RET(ut_ioctl(ctx, VIDIOC_DQEVENT, &e));

	switch (e.type) {
		case V4L2_EVENT_SOURCE_CHANGE:
			change = e.u.src_change.changes;
			if (change & V4L2_EVENT_SRC_CH_RESOLUTION) {
				UT_LOG(1, "Got resolution change.\n");
				ret = UT_RET_RES_CHANGE;
			}
			break;
		case V4L2_EVENT_EOS:
			UT_LOG(0, "Vdec not support the source, stop playing it.\n");
			ret = UT_RET_SRC_NOT_SUPPORT;
			break;
		default:
			UT_ERR("Unknown event type: %d.\n", e.type);
			goto err;
	}

	return ret;
err:
	return -1;
}

static void ut_show_revent(short revent, __u32 buf_type)
{
	switch (revent) {
	case POLLIN:
		UT_LOG(3, "(%d)POLLIN\n", buf_type);
		break;
	case POLLOUT:
		UT_LOG(3, "(%d)POLLOUT\n", buf_type);
		break;
	case POLLERR:
		UT_LOG(3, "(%d)POLLERR\n", buf_type);
		break;
	case POLLPRI:
		UT_LOG(3, "(%d)POLLPRI\n", buf_type);
		break;
	default:
		UT_LOG(3, "(%d)UNKNOWN\n", buf_type);
		break;
	}
}

int ut_v4l2_poll(struct ut_ctx *ctx, __u32 buf_type)
{
	struct pollfd pfd;
	short wait_event = V4L2_TYPE_IS_OUTPUT(buf_type) ? POLLOUT : POLLIN;
	int ret;
	UT_LOG(3, "ut_v4l2_poll (%d)\n", buf_type);

	pfd.fd = ctx->dev_fd;
	pfd.events = POLLERR;
	pfd.events |= wait_event;

	if (!V4L2_TYPE_IS_OUTPUT(buf_type))
		pfd.events |= POLLPRI;

again:
	ret = poll(&pfd, 1, TIMEOUT);
	if (ret == -1) {
		UT_ERR("poll fail. (%s).\n", strerror(errno));
		return -1;
	}
	if (ret == 0) {
		return -1;
	}
	ut_show_revent(pfd.revents, buf_type);
	if (pfd.revents & POLLERR)
		return -1;

	if (pfd.revents & POLLPRI) {
		ret = ut_check_src_change(ctx);
		if (ret != 0)
			return ret;
	}

	if ((pfd.revents & wait_event) == wait_event)
		return 0;
	goto again;
}

int ut_v4l2_poll_all(struct ut_ctx *ctx)
{
	struct pollfd pfd;
	int ret;

	pfd.fd = ctx->dev_fd;
	pfd.events = POLLIN | POLLOUT | POLLPRI | POLLERR;

again:
	ret = poll(&pfd, 1, TIMEOUT);
	if (ret == -1) {
		UT_ERR("poll fail. (%s).\n", strerror(errno));
		return -1;
	}
	if (ret == 0) {
		UT_ERR("poll fail. (TIMEOUT).\n");
		return -1;
	}
	ut_show_revent(pfd.revents, 0);
	if (pfd.revents & POLLERR)
		return -1;

	if (pfd.revents & POLLPRI) {
		ret = ut_check_src_change(ctx);
		if (ret != 0)
			return ret;
	}

	if (pfd.revents & POLLOUT)
		return 0;

    UT_LOG(2, "poll again.");
	goto again;
}


struct v4l2_format *ut_get_fmt(struct ut_ctx *ctx, __u32 buf_type)
{
	return V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.fmt : &ctx->cap_ctx.fmt;
}

struct v4l2_crop *ut_get_crop(struct ut_ctx *ctx, __u32 buf_type)
{
	return V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.crop : &ctx->cap_ctx.crop;
}

struct v4l2_selection *ut_get_selection(struct ut_ctx *ctx, __u32 buf_type)
{
	return V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.sel : &ctx->cap_ctx.sel;
}

struct v4l2_fmtdesc *ut_get_fmtdesc(struct ut_ctx *ctx, int idx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx : &ctx->cap_ctx;

	if (idx >= buf_ctx->fmtdesc_num)
		return NULL;
	return &buf_ctx->fmtdesc[idx];
}

struct v4l2_streamparm *ut_get_sparm(struct ut_ctx *ctx, __u32 buf_type)
{
	return V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.sparm : &ctx->cap_ctx.sparm;
}

int ut_v4l2_enum_check(struct ut_ctx *ctx, __u32 pixfmt, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type) ?
		&ctx->out_ctx : &ctx->cap_ctx;
	char name[128];
	int i;

	if (!buf_ctx->fmtdesc)
		RET(ut_v4l2_enum_fmt(ctx, buf_type));

	for (i = 0; i < buf_ctx->fmtdesc_num; i++) {
		struct v4l2_fmtdesc *f = &buf_ctx->fmtdesc[i];

		if (f->pixelformat == pixfmt)
			return 0;
	}

	ut_fourcc2str(pixfmt, name);
	UT_WARN("(%d) %s not support!\n", buf_type, name);
err:
	return -1;
}

int ut_v4l2_enum_fmt(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type) ?
		&ctx->out_ctx : &ctx->cap_ctx;
	int i;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	if (buf_ctx->fmtdesc) {
		free(buf_ctx->fmtdesc);
		buf_ctx->fmtdesc = NULL;
	}

	for (i = 0;; i++) {
		struct v4l2_fmtdesc fmt;
		struct v4l2_fmtdesc *new;
		char name[128];

		fmt.index = i;
		fmt.type = buf_type;
		if (ut_ioctl(ctx, VIDIOC_ENUM_FMT, &fmt))
			break;

		UT_LOG(2, "index: %u, ", fmt.index);
		UT_LOG(2, "type: %d, ", fmt.type);
		ut_fourcc2str(fmt.pixelformat, name);
		UT_LOG(2, "pixelformat: %s\n", name);

		new = realloc(buf_ctx->fmtdesc, (i + 1) * sizeof(fmt));
		RET(new == NULL);
		new[i] = fmt;
		buf_ctx->fmtdesc = new;
	}
	buf_ctx->fmtdesc_num = i;

	return 0;
err:
	return -1;
}

int ut_v4l2_set_fmt(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_format *fmt = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.fmt : &ctx->cap_ctx.fmt;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	fmt->type = buf_type;

	RET(ut_ioctl(ctx, VIDIOC_S_FMT, fmt));

	return 0;
err:
	return -1;
}

int ut_v4l2_get_fmt(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_format *fmt = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.fmt : &ctx->cap_ctx.fmt;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	fmt->type = buf_type;
	RET(ut_ioctl(ctx, VIDIOC_G_FMT, fmt));

	ut_show_fmt(ctx, buf_type);

	return 0;
err:
	return -1;
}

int ut_v4l2_try_fmt(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_format *fmt = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.fmt : &ctx->cap_ctx.fmt;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	fmt->type = buf_type;
	RET(ut_ioctl(ctx, VIDIOC_TRY_FMT, fmt));

	ut_show_fmt(ctx, buf_type);

	return 0;
err:
	return -1;
}

int ut_v4l2_set_param(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_streamparm *sparm = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.sparm : &ctx->cap_ctx.sparm;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	sparm->type = buf_type;
	RET(ut_ioctl(ctx, VIDIOC_S_PARM, sparm));

	return 0;
err:
	return -1;
}

int ut_v4l2_set_crop(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_crop *crop = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.crop : &ctx->cap_ctx.crop;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	crop->type = buf_type;
	RET(ut_ioctl(ctx, VIDIOC_S_CROP, crop));

	return 0;
err:
	return -1;
}

int ut_v4l2_set_selection(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_selection *sel = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.sel : &ctx->cap_ctx.sel;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	sel->type = V4L2_TYPE_IS_OUTPUT(buf_type) ? V4L2_BUF_TYPE_VIDEO_OUTPUT
						 : V4L2_BUF_TYPE_VIDEO_CAPTURE;
	RET(ut_ioctl(ctx, VIDIOC_S_SELECTION, sel));

	return 0;
err:
	return -1;
}

int ut_v4l2_sub_event(struct ut_ctx *ctx)
{
	struct v4l2_event_subscription sub = { 0 };

	UT_LOG(2, "%s\n", __func__);

	sub.type = V4L2_EVENT_SOURCE_CHANGE;
	RET(ut_ioctl(ctx, VIDIOC_SUBSCRIBE_EVENT, &sub));

	if(!ctx->is_jpeg) {
	sub.type = V4L2_EVENT_EOS;
	RET(ut_ioctl(ctx, VIDIOC_SUBSCRIBE_EVENT, &sub));
	}

	return 0;
err:
	return -1;
}

int ut_v4l2_querycap(struct ut_ctx *ctx)
{
	struct v4l2_capability *cap = &ctx->cap;

	UT_LOG(2, "-> %s()\n", __func__);

	memset(cap, 0, sizeof(*cap));

	RET(ut_ioctl(ctx, VIDIOC_QUERYCAP, cap));

	UT_LOG(2, "Driver Info:\n");
	UT_LOG(2, "\tDriver name   : %s\n", cap->driver);
	UT_LOG(2, "\tCard type     : %s\n", cap->card);
	UT_LOG(2, "\tBus info      : %s\n", cap->bus_info);
	UT_LOG(2, "\tDriver version: %d.%d.%d\n",
			cap->version >> 16,
			(cap->version >> 8) & 0xff,
			cap->version & 0xff);
	UT_LOG(2, "\tCapabilities  : 0x%08X\n", cap->capabilities);

	return 0;
err:
	return -1;
}

int ut_v4l2_set_ctrl(struct ut_ctx *ctx)
{
	struct v4l2_control *ctrl = &ctx->ctrl;

	UT_LOG(2, "-> %s()\n", __func__);

	RET(ut_ioctl(ctx, VIDIOC_S_CTRL, ctrl));

	return 0;
err:
	return -1;
}

int ut_v4l2_set_ext_ctrls(struct ut_ctx *ctx)
{
	struct v4l2_ext_controls *ext_controls = &ctx->ext_controls;

	UT_LOG(2, "-> %s()\n", __func__);

	RET(ut_ioctl(ctx, VIDIOC_S_EXT_CTRLS, ext_controls));

	return 0;
err:
	return -1;
}

int ut_v4l2_get_ctrl(struct ut_ctx *ctx)
{
	struct v4l2_control *ctrl = &ctx->ctrl;

	UT_LOG(2, "%s\n", __func__);

	RET(ut_ioctl(ctx, VIDIOC_G_CTRL, ctrl));

	return 0;
err:
	return -1;
}

struct v4l2_control *ut_get_ctrl(struct ut_ctx *ctx)
{
	return &ctx->ctrl;
}

struct v4l2_ext_controls *ut_get_ext_ctrls(struct ut_ctx *ctx)
{
	return &ctx->ext_controls;
}

int ut_v4l2_get_crop(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_crop *crop = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.crop : &ctx->cap_ctx.crop;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	crop->type = buf_type;
	RET(ut_ioctl(ctx, VIDIOC_G_CROP, crop));

	return 0;
err:
	return -1;
}

int ut_v4l2_get_selection(struct ut_ctx *ctx, __u32 buf_type)
{
	struct v4l2_selection *sel = V4L2_TYPE_IS_OUTPUT(buf_type) ?
	    &ctx->out_ctx.sel : &ctx->cap_ctx.sel;

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	sel->type = V4L2_TYPE_IS_OUTPUT(buf_type) ? V4L2_BUF_TYPE_VIDEO_OUTPUT
						 : V4L2_BUF_TYPE_VIDEO_CAPTURE;
	RET(ut_ioctl(ctx, VIDIOC_G_SELECTION, sel));

	return 0;
err:
	return -1;
}

int ut_v4l2_find_and_open_dev(struct ut_ctx *ctx)
{
	int i;
	int ret;
	char path[MAX_PATH_SIZE];

	for (i = 0;; i++) {
		ret = snprintf(path, MAX_PATH_SIZE, "/dev/video%d", i);
		RET(ret < 0 || ret >= MAX_PATH_SIZE);

		ctx->dev_fd = open(path,
				   O_RDWR | O_NONBLOCK | O_CLOEXEC);
		RET(ctx->dev_fd == -1);

		ret = ut_v4l2_querycap(ctx);
		if (!ret && !strncmp((const char*)ctx->cap.driver,
				     ctx->dev_name,
				     sizeof(ctx->cap.driver))) {
			//UT_LOG(0, "Find \'%s\' in \'%s\'\n", ctx->cap.driver,
			//				     path);
			return 0;
		}
		close(ctx->dev_fd);
	}
err:
	return -1;
}

pid_t gettid() {
	return syscall(SYS_gettid);
}

void ut_v4l2_init_time(struct ut_ctx *ctx)
{
	ctx->start_play_time = get_time_ms();
}


int ut_v4l2_open_dev(struct ut_ctx *ctx)
{
	int dev_fd = -1;

	UT_LOG(2, "%s\n", __func__);

	ctx->cur_tid = gettid();

	if (ctx->dev_path[0] == 0)
		return ut_v4l2_find_and_open_dev(ctx);

	dev_fd = open(ctx->dev_path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
	if (dev_fd == -1) {
		UT_ERR("Open device \'%s\' fail.\n", ctx->dev_path);
		return -1;
	}

	ctx->dev_fd = dev_fd;
	return 0;
}

void ut_v4l2_close_dev(struct ut_ctx *ctx)
{
	if (ctx->dev_fd == -1)
		return;

	close(ctx->dev_fd);
}

static int ut_mmap_buf(int fd, struct ut_buf *buf, __u32 buf_type)
{
	struct v4l2_plane *planes = buf->planes;
	int i;

	for (i = 0; i < buf->n_plane; i++) {
		buf->va[i] = (unsigned char *)mmap(NULL,
						   planes[i].length,
						   PROT_READ | PROT_WRITE,
						   MAP_SHARED, fd,
						   planes[i].m.mem_offset);
		RET(buf->va[i] == MAP_FAILED);
	}
	return 0;
err:
	return -1;
}

static int ut_munmap_buf(struct ut_buf *buf)
{
	int i;

	for (i = 0; i < buf->n_plane; i++) {
		if (buf->va[i]) {
			RET(munmap(buf->va[i], buf->planes[i].length));
			buf->va[i] = NULL;
		}
	}
	return 0;
err:
	return -1;
}

static int ut_get_buf_mmap(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	struct v4l2_buffer v4l2_buf = { 0 };
	int n_plane = buf_ctx->fmt.fmt.pix_mp.num_planes;
	int i;

	for (i = 0; i < buf_ctx->buf_num; i++) {
		struct ut_buf *buf = &buf_ctx->buf_list[i];

		buf->n_plane = n_plane;
		v4l2_buf.index = i;
		v4l2_buf.type = buf_type;
		v4l2_buf.memory = V4L2_MEMORY_MMAP;
		v4l2_buf.m.planes = buf->planes;
		v4l2_buf.length = n_plane;
		RET(ut_ioctl(ctx, VIDIOC_QUERYBUF, &v4l2_buf));
		RET(ut_mmap_buf(ctx->dev_fd, buf, buf_type));
	}
	return 0;
err:
	return -1;
}

static int ut_put_buf_mmap(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	int i;

	for (i = 0; i < buf_ctx->buf_num; i++)
		RET(ut_munmap_buf(&buf_ctx->buf_list[i]));
	return 0;
err:
	return -1;
}

#if defined(USE_DMA_BUF_HEAP)
//return buffer va
static void *alloc_ion_buffer(unsigned int size, unsigned int alignment, int *dmabuf_fd, ion_user_handle_t *pIonBufhandle)
{
    int share_fd = -1, retVal = -1;
    void *mmap_va = 0;
    //just size alignment ,iova addr & pa default 4K aligned
    unsigned int aligned_size = size;

    //avoid memory leak for unmap
    assert(aligned_size == size);

    struct dma_heap_allocation_data heap_data = {
        .len = aligned_size,
        .fd_flags = O_RDWR | O_CLOEXEC,
    };
    int dma_heap_fd = ERROR_FD;

    dma_heap_fd = open(DMA_BUF_HEAP_NAME, O_RDONLY | O_CLOEXEC);
    if (dma_heap_fd < 0) {
        UT_ERR("open %s failed <%s>\n", DMA_BUF_HEAP_NAME,strerror(dma_heap_fd));
        goto err;
    }

    if (ioctl(dma_heap_fd, DMA_HEAP_IOCTL_ALLOC, &heap_data))
        goto err;

    share_fd = heap_data.fd;
    //UT_LOG(0,"%s, size 0x%x, share_fd %d\n", DMA_BUF_HEAP_NAME, heap_data.len, share_fd);
    close(dma_heap_fd);
    *dmabuf_fd = share_fd;
    *pIonBufhandle = -1;

    mmap_va = mmap(NULL, aligned_size, PROT_READ|PROT_WRITE, MAP_SHARED, share_fd, 0);
    if (mmap_va == MAP_FAILED) {
        UT_LOG(0, "<%s>: Failed: mmap: %s\n",  __func__, strerror(errno));
        goto err;
    }
    return mmap_va;

err:
    if (dma_heap_fd >= 0)
        close(dma_heap_fd);

    return mmap_va;
}

static unsigned long alloc_ion_buffer_sec(unsigned int size, unsigned int alignment, int *dmabuf_fd, ion_user_handle_t *ion_buf_handle_sec)
{
    int sec_fd = -1, ret = -1;
    unsigned int aligned_size = size;
    unsigned long secure_handle = 0;
    int dma_heap_fd = ERROR_FD;
#ifdef USE_SEC
    struct sec_handle_obj secHandleObj;

    //avoid memory leak for unmap
    assert(aligned_size == size);

    struct dma_heap_allocation_data heap_data = {
        .len = aligned_size,
        .fd_flags = O_RDWR | O_CLOEXEC,
    };

    dma_heap_fd = open(DMA_BUF_SVP_HEAP_NAME, O_RDONLY | O_CLOEXEC);
    if (dma_heap_fd < 0) {
        UT_ERR("open %s failed <%s>\n", DMA_BUF_HEAP_NAME,strerror(dma_heap_fd));
        goto err;
    }

    if (ioctl(dma_heap_fd, DMA_HEAP_IOCTL_ALLOC, &heap_data))
        goto err;

    sec_fd = heap_data.fd;
    //UT_LOG(0,"%s, size 0x%x, share_fd %d\n", DMA_BUF_SVP_HEAP_NAME, heap_data.len, sec_fd);
    *dmabuf_fd = sec_fd;

    //to do, get sec_handle
    if(i4UTVCUDevFd < 0) {
        i4UTVCUDevFd = open(VCU_DEVICE, O_RDWR);
        if (i4UTVCUDevFd < 0) {
            UT_LOG(0, "<%s>: [ERROR] cannot open VCU device. %s\n",  __func__, strerror(errno));
            goto err;
        }
    }

    secHandleObj.fd = sec_fd;
    UT_LOG(0, "get Sec_handle, fd: %d, LINE:%d\n", sec_fd , __LINE__);
    ret = ioctl(i4UTVCUDevFd, VCU_GET_SEC_HANDLE, &secHandleObj);
    if (ret < 0) {
        UT_LOG(0, "<%s>: Invalid data, fd: %d, %d\n",  __func__, sec_fd, ret);
        goto err;
    }
    //PA in ION stores secure handle
    secure_handle = secHandleObj.iova;
    if( secure_handle == 0) {
        UT_LOG(0, "VCU_GET_SEC_HANDLE failed!! Allocate(%d) but get null\n",sec_fd);
        goto err;
    }
    UT_LOG(0, "VCU_GET_SEC_HANDLE!! Allocate(%d) secure_handle:%ld,isSec:%d\n",sec_fd, secure_handle, secHandleObj.is_sec);

err:
    if (dma_heap_fd >= 0)
        close(dma_heap_fd);
#else
    UT_ERR("Unknown sec type.\n");
#endif
    return secure_handle;
}


static int ut_alloc_dma_buf(struct ut_ctx *ctx, struct ut_buf *buf,__u32 buf_type)
{
    struct v4l2_plane *planes = buf->planes;
    int i;
    
    for (i = 0; i < buf->n_plane; i++) {
           buf->va[i] = alloc_ion_buffer(planes[i].length, 4096, &planes[i].m.fd, &buf->ion_buf_handle[i]);
           RET((buf->va[i] == NULL) || (buf->va[i] == (void *)-1));
    }
    return 0;
err:
    return -1;
}
static int ut_munmap_dma_buf(struct ut_ctx *ctx, struct ut_buf *buf)
{
    int i;
    for (i = 0; i < buf->n_plane; i++) {
        if (buf->va[i]) {
            UT_LOG(1, "dma free buf fd %d ,va %p size 0x%x\n",
                buf->planes[i].m.fd, buf->va[i], buf->planes[i].length);
            RET(munmap(buf->va[i], buf->planes[i].length));
            buf->va[i] = NULL;
        }

        if (buf->planes[i].m.fd >= 0)
        {
            //UT_LOG(0, "close buf[%d] fd %d\n", i, buf->planes[i].m.fd);
            close(buf->planes[i].m.fd);
        }
    }
    return 0;
err:
    return -1;
}
#else
#error "should not be here must select dma or ion heap"
#endif

static int ut_get_buf_dma(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	struct v4l2_buffer v4l2_buf = { 0 };
	int n_plane = buf_ctx->fmt.fmt.pix_mp.num_planes;
	int i;

	for (i = 0; i < buf_ctx->buf_num; i++) {
		struct ut_buf *buf = &buf_ctx->buf_list[i];

		buf->n_plane = n_plane;
		v4l2_buf.index = i;
		v4l2_buf.type = buf_type;
		v4l2_buf.memory = V4L2_MEMORY_DMABUF;
		v4l2_buf.m.planes = buf->planes;
		v4l2_buf.length = n_plane;
		RET(ut_ioctl(ctx, VIDIOC_QUERYBUF, &v4l2_buf));
		RET(ut_alloc_dma_buf(ctx, buf, buf_type));
	}
	return 0;
err:
	return -1;
}

static int ut_put_buf_dma(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	int i;

	for (i = 0; i < buf_ctx->buf_num; i++)
		RET(ut_munmap_dma_buf(ctx, &buf_ctx->buf_list[i]));
	return 0;
err:
	return -1;
}

void ut_alloc_qpmap(struct ut_ctx *ctx)
{
    ion_user_handle_t qp_map_ion_handle;
    ctx->qp_map_va = alloc_ion_buffer(QP_MAP_SIZE, 128, &ctx->qp_map_fd, &qp_map_ion_handle);
    if(ctx->qp_map_va)
    {
        memset(ctx->qp_map_va, 0, QP_MAP_SIZE);
    }
    unsigned char qp_map[QP_MAP_SIZE] = {};
    memset(qp_map, 0, QP_MAP_SIZE);

    unsigned int i, j;
    unsigned int tmp = 0;
    for (i = 0; i < 40 ; i++) {
        for (j = 0; j < 40 ; j++) {
            qp_map[tmp + j] = ctx->qp_map_qp;
        }
        tmp += 120;
    }

    memcpy(ctx->qp_map_va, qp_map, QP_MAP_SIZE);
}


static int ut_get_buf_mem(struct ut_ctx *ctx, enum v4l2_memory mem_type,
			  __u32 buf_type)
{
	switch (mem_type) {
	case V4L2_MEMORY_MMAP:
		RET(ut_get_buf_mmap(ctx, buf_type));
		break;
	case V4L2_MEMORY_DMABUF:
#if defined(USE_ION_BUF) || defined(USE_DMA_BUF_HEAP)
		RET(ut_get_buf_dma(ctx, buf_type));
		break;
#endif
	case V4L2_MEMORY_USERPTR:
	case V4L2_MEMORY_OVERLAY:
	default:
		UT_ERR("Unknown memory type.\n");
		goto err;
	}
	return 0;
err:
	return -1;
}

static int ut_put_buf_mem(struct ut_ctx *ctx, enum v4l2_memory mem_type,
			  __u32 buf_type)
{
	switch (mem_type) {
	case V4L2_MEMORY_MMAP:
		RET(ut_put_buf_mmap(ctx, buf_type));
		break;
	case V4L2_MEMORY_DMABUF:
#if defined(USE_ION_BUF) || defined(USE_DMA_BUF_HEAP)
		RET(ut_put_buf_dma(ctx, buf_type));
		break;
#endif
	case V4L2_MEMORY_USERPTR:
	case V4L2_MEMORY_OVERLAY:
	default:
		UT_ERR("Unknown memory type.\n");
		goto err;
	}
	return 0;
err:
	return -1;
}

void ut_v4l2_free_buf(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx =
	    V4L2_TYPE_IS_OUTPUT(buf_type) ? &ctx->out_ctx : &ctx->cap_ctx;
	struct v4l2_requestbuffers reqbuf = { 0 };

	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	if (!buf_ctx->buf_list)
		return;

	if (ctx->qp_map_va != NULL) {
		munmap(ctx->qp_map_va, QP_MAP_SIZE);
		ctx->qp_map_va= NULL;

		close(ctx->qp_map_fd);
	}

	ut_put_buf_mem(ctx, buf_ctx->mem_type, buf_type);
	free(buf_ctx->buf_list);
	buf_ctx->buf_list = NULL;
	buf_ctx->free_list = NULL;

	reqbuf.count = 0;
	reqbuf.memory = buf_ctx->mem_type;
	reqbuf.type = buf_type;
	ut_ioctl(ctx, VIDIOC_REQBUFS, &reqbuf);
}

static struct ut_buf *ut_get_free_buf(struct ut_buf_ctx *buf_ctx)
{

	return buf_ctx->free_list;
}

static void ut_push_free_buf(struct ut_buf_ctx *buf_ctx, struct ut_buf *buf)
{
	buf->next_free = buf_ctx->free_list;
	buf_ctx->free_list = buf;
}

static void ut_pop_free_buf(struct ut_buf_ctx *buf_ctx)
{
	buf_ctx->free_list = buf_ctx->free_list->next_free;
}

static int ut_init_buf_list(struct ut_buf_ctx *buf_ctx)
{
	struct ut_buf *buf_list = buf_ctx->buf_list;
	int i;

	RET(buf_list == NULL);
	for (i = 0; i < buf_ctx->buf_num; i++) {
		struct ut_buf *buf = &buf_list[i];
		buf->idx = i;
		ut_push_free_buf(buf_ctx, buf);
	}
	return 0;
err:
	return -1;
}

int ut_v4l2_alloc_buf(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	struct ut_buf *buf_list;
	struct v4l2_requestbuffers reqbuf = { 0 };
	long time_s, time_e;

	buf_list = calloc(buf_ctx->buf_num, sizeof(*buf_list));
	if (!buf_list) {
		UT_ERR("Out of memory.\n");
		return -1;
	}

	reqbuf.count = buf_ctx->buf_num;
	reqbuf.memory = buf_ctx->mem_type;
	reqbuf.type = buf_type;
	RET(ut_ioctl(ctx, VIDIOC_REQBUFS, &reqbuf));
	buf_ctx->buf_list = buf_list;
	RET(ut_init_buf_list(buf_ctx));
	RET(ut_get_buf_mem(ctx, buf_ctx->mem_type, buf_type));

	time_e = get_time_ms();
	UT_LOG(1, "tid %d alloc %d %s buffer time %ld ms\n",
		ctx->cur_tid,
		reqbuf.count,
		(buf_type == OUT) ? "output" : "capture",
		time_e - time_s);

	return 0;
err:
	free(buf_list);
	if (!buf_ctx->buf_list)
		return -1;
	reqbuf.count = 0;
	ut_ioctl(ctx, VIDIOC_REQBUFS, &reqbuf);
	buf_ctx->buf_list = NULL;
	buf_ctx->free_list = NULL;
	return -1;
}

static int ut_fill_buf(struct ut_ctx *ctx, struct ut_buf *buf)
{
    int ret = 0;
	struct ut_buf_ctx *buf_ctx = &ctx->out_ctx;

	UT_LOG(2, "%s (%d)\n", __func__, ctx->in_data_num);

	if (ctx->test_perf == 0 || (ctx->test_perf == 1 && ctx->in_data_num < 10)) {
		if (buf_ctx->buf_handle)
		{
			ret = buf_ctx->buf_handle(buf_ctx->user_data, buf);
		}
	
	}
	

	 if (OPEN_TEE == ctx->svp_mode) {
		if(0 == strncmp(ut_get_dev_name(ctx), "mtk-vcodec-dec", strlen("mtk-vcodec-dec")))
		{
			
			if (ret == 0 && ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVdecFillSecMem != NULL) {
				ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVdecFillSecMem(
					buf->secure_handle[0], (void*)buf->va[0],
					buf->planes[0].bytesused, 0);
			}
			else if (NULL == ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVdecFillSecMem) {
				UT_ERR("pfnMtk_OpteeVdecFillSecMem is NULL");
				return -1;
			}
		}

		if(0 == strncmp(ut_get_dev_name(ctx), "mtk-vcodec-enc", strlen("mtk-vcodec-enc")))
		{
			
			for (int i = 0; i < buf->n_plane; i++) {
				UT_LOG(2, "%s call mtkvideo fill sec mem,buf->n_plane is %d\n", __func__,buf->n_plane);

				if (ret == 0 && ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem != NULL) {
					ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem (
						buf->secure_handle[i], (void*)buf->va[i],
						buf->planes[i].bytesused, 0);
				} else if (NULL == ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem) {
					UT_ERR("pfnMtk_OpteeVencFillSecMem is NULL");
					return -1;
				}
			}
		}
	 }
	UT_LOG(2, "%s (%d)\n", __func__, ctx->in_data_num);
	return ret;
}
// This function only use for dump encoded frame
static int ut_buf_to_file(struct ut_ctx *ctx, struct ut_buf *buf)
{

#if 0
	FILE *f;  
	char path[MAX_PATH_SIZE] = "output.h265"; // Set a fixed output file name  
	int i, ret;  
	static int written_bytes = 0; 
	static int frameCount =0;

	f = fopen(path, "ab");  
	if (!f) {  
		UT_ERR("Open file '%s' fail", path);  
		return -1;  
	}  

	for (i = 0; i < buf->n_plane; i++) {  
		ret = fwrite(buf->va[i], 1, buf->planes[i].bytesused, f);  
		written_bytes += ret;  
		if (ret <= 0) {  
		UT_ERR("fwrite fail. (%d)", ret);  
		fclose(f); // Close file on error  
		return -1; // Exit with error  
		}  
	}  

	/*  if(written_bytes >= ONE_FRAME)
	{
	written_bytes =0;
	frameCount++;
	return UT_RET_EOS;
	}*/

#endif
#if 0
	FILE *f;
	char path[MAX_PATH_SIZE];
	int i, ret;
	static int frameCount = 0;
	static int written_bytes = 0;
	sprintf(path,"output_%d.h265",frameCount);

	if (!strchr(path, '%')) {
		if (ctx->out_data_num == 0)
			ret = remove(path);
			if (ret < 0) {
				UT_ERR("Remove path \'%s\' fail", path);
			}
		f = fopen(path, "ab");
	} else
		f = fopen(path, "wb");
		

	if (!f) {
		UT_ERR("Open file \'%s\' fail", path);
		return -1;
	}

	/*	if(written_bytes >= ONE_FRAME)
	{
	written_bytes =0;
	frameCount++;
	return UT_RET_EOS;
	}*/

	for (i = 0; i < buf->n_plane; i++) {
		RET(buf->va[i] == NULL);
		ret = fwrite(buf->va[i], 1, buf->planes[i].bytesused, f);
		frameCount++;
		written_bytes += ret; 
		if (ret <= 0) {
			UT_ERR("fwrite fail. (%d)", ret);
			goto err;
		}
	}


	FCLOSE(f);
	return 0;
err:
	FCLOSE(f);
	return -1;
#endif
	return 0;
}
void ut_send_buf(unsigned char *buf,size_t *size)
{
	if(buf != NULL)
	{
		*size =gSize;
		memcpy(buf,gOutBuf,gSize);
	}
	else
		printf("\n Buf is NULL in ut_send_buf\n");
}

static int ut_output_buf(struct ut_ctx *ctx, struct ut_buf *buf)
{
	struct ut_buf_ctx *buf_ctx = &ctx->cap_ctx;
    int i;

	UT_LOG(2, "%s (%d)\n", __func__, ctx->out_data_num);
	// copy sec buf to output
	if (OPEN_TEE == ctx->svp_mode) {
		if(0 == strncmp(ut_get_dev_name(ctx), "mtk-vcodec-dec", strlen("mtk-vcodec-dec"))) {
			if (ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVdecFillSecMem != NULL) {
				for (i = 0; i < buf->n_plane; i++) {
					ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVdecFillSecMem(
						buf->secure_handle[i], (void*)buf->va[i],
						buf->planes[i].bytesused, 1);
				}
			} else {
				UT_ERR("pfnMtk_OpteeVdecFillSecMem is NULL");
				return -1;
			}
		}
		else if(0 == strncmp(ut_get_dev_name(ctx), "mtk-vcodec-enc", strlen("mtk-vcodec-enc"))){
			UT_LOG(1, "SVP get output data size(%d)\n", buf->planes[0].bytesused);
			if (ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem != NULL) {
				ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem(
					buf->secure_handle[0], (void*)buf->va[0],
					buf->planes[0].bytesused, 1);
			} else {
				UT_ERR("pfnMtk_OpteeVencFillSecMem is NULL");
				return -1;
			}
		}
	}

	if (buf_ctx->buf_handle)
	{ 
		return buf_ctx->buf_handle(buf_ctx->user_data, buf);
	}
	else{
		if((buf->planes[0].bytesused != 0) && (buf->planes[0].bytesused <= FRAME_BUF)  && (buf->va[0]) )
		{
                       memset(gOutBuf,0,FRAME_BUF);
		       memcpy(gOutBuf,buf->va[0],buf->planes[0].bytesused);
		       gSize=buf->planes[0].bytesused;
		
		}
		return ut_buf_to_file(ctx, buf);
	}

}
static int ut_process_buf(struct ut_ctx *ctx, struct ut_buf *buf)
{
	if (ctx->out_file)
		RET(ut_output_buf(ctx, buf));
	return 0;
err:
	return -1;
}

struct ut_buf *ut_v4l2_get_buf(struct ut_ctx *ctx, int idx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	struct ut_buf *buf = NULL;

	RET(idx >= buf_ctx->buf_num);
	buf = &buf_ctx->buf_list[idx];
err:
	return buf;
}

int ut_v4l2_q_buf(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx = V4L2_TYPE_IS_OUTPUT(buf_type)
	    ? &ctx->out_ctx : &ctx->cap_ctx;
	struct v4l2_buffer v4l2_buf = {0};
	struct ut_buf *buf;
	int ret = 0;

	UT_LOG(2, "(%d) %s %s\n", buf_type, __func__, V4L2_TYPE_IS_OUTPUT(buf_type) ? "output": "capture");

	buf = ut_get_free_buf(buf_ctx);
	if (buf == NULL) {
		UT_LOG(2, "(%d) %s no free buf\n", buf_type, __func__);
		return UT_RET_NO_FREE_BUF;
	}
	UT_LOG(2, "(%d) %s\n", buf_type, __func__);
	if (V4L2_TYPE_IS_OUTPUT(buf_type)) {
		ret = ut_fill_buf(ctx, buf);
        if (ret == UT_RET_NO_FILE) {
            v4l2_buf.index = buf->idx;
            v4l2_buf.type = buf_type;
            v4l2_buf.m.planes = buf->planes;
            v4l2_buf.memory = buf_ctx->mem_type;
            v4l2_buf.length = buf->n_plane;
            v4l2_buf.reserved = 0xFFFFFFFF;
            v4l2_buf.reserved2 = 0xFFFFFFFF;
            RET(ut_ioctl(ctx, VIDIOC_QBUF, &v4l2_buf));

            goto end;
        }

        v4l2_buf.reserved = 0xFFFFFFFF;
		v4l2_buf.reserved2 = 0xFFFFFFFF;
 
		RET(ret == -1);
		ctx->in_data_num++;
	} else {
		int i;
		for (i = 0; i < buf->n_plane; i++)
		{
			buf->planes[i].bytesused = 0;
		}
		v4l2_buf.reserved2 = 0xFFFFFFFF;
	}

	v4l2_buf.index = buf->idx;
	v4l2_buf.type = buf_type;
	v4l2_buf.m.planes = buf->planes;
	v4l2_buf.memory = buf_ctx->mem_type;
	v4l2_buf.length = buf->n_plane;
	// virtual timestamp for calc multislice fps
	v4l2_buf.timestamp.tv_sec = ctx->in_data_num;

	

	RET(ut_ioctl(ctx, VIDIOC_QBUF, &v4l2_buf));
end:
	ut_pop_free_buf(buf_ctx);
	return ret;
err:
	return -1;
}

void print_ut_buf(struct ut_buf *buf) {
	if (!buf) {
		printf("ut_buf: NULL\n");
		return;				        
	}
	for (int i = 0; i < buf->n_plane; i++) {
		printf("ut_buf -> Plane[%d] data address: %p\n", i, buf->va[i]);
	}
	printf("ut_buf -> General FD: %d\n", buf->general_fd);
	printf("ut_buf -> Next Free: %p\n", buf->next_free);
}


void print_ut_buf_ctx(struct ut_buf_ctx *buf_ctx) {
	if (!buf_ctx) {
		printf("ut_buf_ctx: NULL\n");
		return;
	}
	printf("ut_buf_ctx -> Format Type: %d\n", buf_ctx->fmt.type);
	printf("ut_buf_ctx -> Crop Left: %d, Top: %d, Width: %d, Height: %d\n",
	buf_ctx->crop.c.left, buf_ctx->crop.c.top,
	buf_ctx->crop.c.width, buf_ctx->crop.c.height);
	printf("ut_buf_ctx -> Stream Parameters Type: %d\n", buf_ctx->sparm.type);
	printf("ut_buf_ctx -> Selection Target: %d\n", buf_ctx->sel.target);
	printf("ut_buf_ctx -> Number of Format Descriptors: %d\n", buf_ctx->fmtdesc_num);
	printf("ut_buf_ctx -> Memory Type: %d\n", buf_ctx->mem_type);
	printf("ut_buf_ctx -> Buffer Count: %d\n", buf_ctx->buf_num);
	printf("ut_buf_ctx -> Buffer Handle: %p\n", buf_ctx->buf_handle);
	printf("ut_buf_ctx -> User Data: %p\n", buf_ctx->user_data);
	printf("ut_buf_ctx -> Buffers List:\n");
	struct ut_buf *buf = buf_ctx->buf_list;
	while (buf) {
		print_ut_buf(buf);
		buf = buf->next_free;
	}
	printf("ut_buf_ctx -> Free Buffers List:\n");
	buf = buf_ctx->free_list;
	while (buf) {
		print_ut_buf(buf);
		buf = buf->next_free;
	}
}

void print_ut_ctx(struct ut_ctx *ctx) {
	if (!ctx) {
		printf("ut_ctx: NULL\n");
		return;
	}
	printf("Device FD: %d\n", ctx->dev_fd);
	printf("Device Path: %s\n", ctx->dev_path);
	printf("Device Name: %s\n", ctx->dev_name);
	printf("Start Thread: %d\n", ctx->start_thread);
	printf("Input File Path: %s\n", ctx->in_file_path);
	printf("Output File Path: %s\n", ctx->out_file_path);
	printf("Output File: %d\n", ctx->out_file);
	printf("Check Hash: %d\n", ctx->check_hash);
	printf("Check Hash Path: %s\n", ctx->check_hash_path);
	printf("Gen Hash: %d\n", ctx->gen_hash);
	printf("Gen Hash Path: %s\n", ctx->gen_hash_path);
	printf("Input Data Num: %d\n", ctx->in_data_num);
	printf("Output Data Num: %d\n", ctx->out_data_num);
	printf("Attributes: %d\n", ctx->attr);
	printf("FPS: %d\n", ctx->fps);
	printf("Start Time: %lld\n", ctx->time_start);
	printf("End Time: %lld\n", ctx->time_end);
	printf("Start Play Time: %lld\n", ctx->start_play_time);
	printf("Times Minus: %lld\n", ctx->times_minus);
	printf("Last Virtual Time: %lld\n", ctx->last_virtual_time);
	printf("Current TID: %d\n", ctx->cur_tid);
	printf("QP Map FD: %d\n", ctx->qp_map_fd);
	printf("ROI: %d\n", ctx->roi);
	printf("QP Map QP: %d\n", ctx->qp_map_qp);
	printf("SVP Mode: %d\n", ctx->svp_mode);
	printf("Is JPEG: %d\n", ctx->is_jpeg);
	printf("Test Performance: %d\n", ctx->test_perf);
	printf("\n--- Out Context ---\n");
	print_ut_buf_ctx(&ctx->out_ctx);
	printf("\n--- Cap Context ---\n");
	print_ut_buf_ctx(&ctx->cap_ctx);

}

int ut_v4l2_q_all_buf(struct ut_ctx *ctx, __u32 buf_type)
{
	int ret;
	do {
		ret = ut_v4l2_q_buf(ctx, buf_type);
		if (ret == UT_RET_NO_FREE_BUF)
			return 0;
		if (ret == UT_RET_NO_FILE)
			return ret;
		RET(ret);
	} while (1);
err:
	return -1;
}

int ut_v4l2_dq_buf(struct ut_ctx *ctx, __u32 buf_type)
{
	struct ut_buf_ctx *buf_ctx =V4L2_TYPE_IS_OUTPUT(buf_type) ? &ctx->out_ctx : &ctx->cap_ctx;
	struct v4l2_buffer v4l2_buf = { 0 };
	struct ut_buf *buf;
	struct v4l2_plane planes[VIDEO_MAX_PLANES] = { 0 };
	int i, ret = 0;

	UT_LOG(2, "buf_type_%d %s\n", buf_type, __func__);

	v4l2_buf.type = buf_type;
	v4l2_buf.m.planes = planes;
	v4l2_buf.memory = buf_ctx->mem_type;
	v4l2_buf.length = buf_ctx->fmt.fmt.pix_mp.num_planes;
	ret = ut_ioctl(ctx, VIDIOC_DQBUF, &v4l2_buf);
	RET(v4l2_buf.flags & V4L2_BUF_FLAG_ERROR);
	if (ret == -EAGAIN) {
		UT_LOG(2, "Got EAGAIN.\n");
		return ret;
	}
	RET(ret);

	buf = &buf_ctx->buf_list[v4l2_buf.index];
	for (i = 0; i < buf->n_plane; i++)
		buf->planes[i].bytesused = planes[i].bytesused;

	if (V4L2_TYPE_IS_OUTPUT(buf_type))
		goto end;

	RET(ut_process_buf(ctx, buf));
	ctx->out_data_num++;

	if (buf_type == CAP) {
		// bypass the slice belong to the same frame
		if (ctx->last_virtual_time != v4l2_buf.timestamp.tv_sec)
			ctx->fps ++;
		ctx->last_virtual_time = v4l2_buf.timestamp.tv_sec;

		if (ctx->time_start == 0) {
			ctx->fps = 1;
			ctx->time_start = get_time_ms();
			UT_LOG(1, "tid %d 1st pic output delay = %lld ms\n",
				ctx->cur_tid, ctx->time_start - ctx->start_play_time);
		} else {
			ctx->time_end = get_time_ms();
			if (ctx->time_end - ctx->time_start >= 1000LL) {
				ctx->time_start = ctx->time_end;
				UT_LOG(1, "dev_name: %s, tid:%d fps = %d\n", ctx->dev_name, ctx->cur_tid, ctx->fps);
				ctx->fps = 0;
			}

		}
	}

end:
	ut_push_free_buf(buf_ctx, buf);
	return ret;
err:
	return -1;
}

int ut_v4l2_dq_all_buf(struct ut_ctx *ctx, __u32 buf_type)
{
	int ret;
	do {
		ret = ut_v4l2_dq_buf(ctx, buf_type);
		if (ret == -EAGAIN)
			return 0;
		if (ret == UT_RET_EOS)
			return ret;
		RET(ret);
	} while (1);
err:
	return -1;
}

int ut_v4l2_stream_on(struct ut_ctx *ctx, __u32 buf_type)
{
	UT_LOG(2, "(%d) %s\n", buf_type, __func__);
	RET(ut_ioctl(ctx, VIDIOC_STREAMON, &buf_type));
	return 0;
err:
	return -1;
}

int ut_v4l2_stream_off(struct ut_ctx *ctx, __u32 buf_type)
{
	UT_LOG(2, "(%d) %s\n", buf_type, __func__);

	RET(ut_ioctl(ctx, VIDIOC_STREAMOFF, &buf_type));
	return 0;
err:
	return -1;
}

int ut_v4l2_process_cap_task(struct ut_ctx *ctx)
{
	int ret;
	UT_LOG(2, "%s\n", __func__);

	do {
		RET(ut_v4l2_q_all_buf(ctx, CAP));
		ret = ut_v4l2_poll(ctx, CAP);
		if (ret == UT_RET_RES_CHANGE) {
			RET(ut_v4l2_dq_all_buf(ctx, CAP));
			RET(ut_v4l2_stream_off(ctx, CAP));
			ut_v4l2_free_buf(ctx, CAP);
			RET(ut_v4l2_get_fmt(ctx, CAP));
			RET(ut_v4l2_alloc_buf(ctx, CAP));
			RET(ut_v4l2_stream_on(ctx, CAP));
			continue;
		}
		if (ret == UT_RET_SRC_NOT_SUPPORT) {
			return 0;
		}

		RET(ret);
		ret = ut_v4l2_dq_all_buf(ctx, CAP);
		
		if (ret == UT_RET_EOS) {
			return 0;
		}
		RET(ret);
	} while (1);
err:
	return -1;
}

int ut_v4l2_process_out_task(struct ut_ctx *ctx)
{
	int ret;

	UT_LOG(2, "%s\n", __func__);

	//do {
		ret = ut_v4l2_q_all_buf(ctx, OUT);
		if (ret == UT_RET_NO_FILE)
			return 0;
		RET(ret);
		RET(ut_v4l2_poll(ctx, OUT));
		RET(ut_v4l2_dq_all_buf(ctx, OUT));
	
	//} while (1);
err:
	return 0;
}

int ut_v4l2_process_sec_task(struct ut_ctx *ctx)
{
	int ret;
	int out_fin = 0;

	do {
		RET(ut_v4l2_q_all_buf(ctx, CAP));
		ret = ut_v4l2_poll_all(ctx);
		if (ret == UT_RET_RES_CHANGE) {
			RET(ut_v4l2_dq_all_buf(ctx, CAP));
			RET(ut_v4l2_stream_off(ctx, CAP));
			ut_v4l2_free_buf(ctx, CAP);
			RET(ut_v4l2_get_fmt(ctx, CAP));
			RET(ut_v4l2_alloc_buf(ctx, CAP));
			RET(ut_v4l2_stream_on(ctx, CAP));
			ret = ut_v4l2_q_buf(ctx, CAP);
                      if (ret == UT_RET_NO_FREE_BUF)
                        UT_LOG(2, "%s, %d\n", __func__, __LINE__);
			continue;
		}
		if (ret == UT_RET_SRC_NOT_SUPPORT) {
			return 0;
		}
		RET(ret);

		RET(ut_v4l2_dq_all_buf(ctx, OUT));
		ret = ut_v4l2_dq_all_buf(ctx, CAP);
		if (ret == UT_RET_EOS)
			return 0;
		RET(ret);

		if (out_fin == 0) {
			ret = ut_v4l2_q_buf(ctx, OUT);
			if (ret == UT_RET_NO_FILE) {
				out_fin = 1;
			}
			RET(ret);
		}
		ret = ut_v4l2_q_buf(ctx, CAP);
               if (ret == UT_RET_NO_FREE_BUF)
		       UT_LOG(2, "%s, %d\n", __func__, __LINE__);
	} while (1);
err:
	return -1;
}

int ut_start_thread(struct ut_ctx *ctx, void *(*task) (void *), void *user_data)
{
	int ret = -1;
	pthread_attr_t attr;

	UT_LOG(2, "%s\n", __func__);

	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
	RET(pthread_create(&ctx->thread, &attr, task, user_data));

	ctx->start_thread = true;
	ret = 0;
err:
	pthread_attr_destroy(&attr);
	return ret;
}

long ut_stop_thread(struct ut_ctx *ctx)
{
	void *ret;

	if (!ctx->start_thread)
		return 0;
	UT_LOG(2, "+%s\n", __func__);
	pthread_join(ctx->thread, &ret);
	ctx->start_thread = false;

	UT_LOG(2, "-%s\n", __func__);

	return (long)ret;
}

int ut_enc_tlc_test(struct ut_ctx *ctx)
{
	int fd;
	ion_user_handle_t ion_handle;
	unsigned long sec_handle = alloc_ion_buffer_sec(1024, 1024, &fd, &ion_handle);
	const int vaLength = 1024;
	const int vaAlignment = 1024;
	void *va1 = memalign(vaAlignment, vaLength);
	void *va2 = memalign(vaAlignment, vaLength);
	MTK_VENC_TLC_IF* pVencIF = &ctx->mtk_venc_tlc_if;
	int result = 0;
	char* output = NULL;

	if (!sec_handle || !va1 || !va2) {
		printf("sec_handle 0x%lx, va1 %p, va2 %p \n",
			sec_handle, va1, va2);
		free(va1);
		free(va2);
		return -1;
	}

	memset((char *)va1, 0xCD, vaLength);
	output = (char*)va1;
	printf("va1: 0x%x 0x%x 0x%x 0x%x\n", output[0], output[1], output[2], output[3]);
	memset((char *)va2, 0x0, vaLength);
	output = (char*)va2;
	printf("va2: 0x%x 0x%x 0x%x 0x%x\n", output[0], output[1], output[2], output[3]);

	pVencIF->pTlcHandle = pVencIF->tlcHandleCreate();
	pVencIF->tlcOpen(pVencIF->pTlcHandle);
	pVencIF->tlcFillSecMem(pVencIF->pTlcHandle, va1, sec_handle, vaLength);
	pVencIF->tlcDumpSecMem(pVencIF->pTlcHandle, sec_handle, va2, vaLength);
	if (*(char *)va1 != *(char *)va2){
		printf("[ERR] mismatch va2: 0x%x 0x%x 0x%x 0x%x\n",
			output[0], output[1], output[2], output[3]);
		result = -2;
	}
	free(va1);
	free(va2);
	pVencIF->tlcClose(pVencIF->pTlcHandle);
	pVencIF->tlcHandleRelease(pVencIF->pTlcHandle);

	return result;
}
int ut_load_tlc_enc(struct ut_ctx *ctx, __u32 fourcc)
{
	switch (fourcc) {
		case V4L2_PIX_FMT_H264:
		case V4L2_PIX_FMT_YUV420:
			if (h264_load_enc_tlc(&ctx->mtk_venc_tlc_if)) {
				printf("h264_load_enc_tlc fail\n");
				goto err;
			}
			printf("h264_load_enc_tlc OK\n");
			//TODO: Move ut_enc_tlc_test() to later stage
			if(ut_enc_tlc_test(ctx)) goto err;
			printf("ut_enc_tlc_test OK\n");
			break;
		default:
			UT_LOG(1, "tlc not exist\n");
			goto err;
	}

	return 0;
err:
	return -1;
}


void ut_release_tlc_enc(struct ut_ctx *ctx)
{
	release_enc_tlc(&ctx->mtk_venc_tlc_if);
}

int ut_load_optee(struct ut_ctx *ctx, __u32 fourcc)
{
	switch (fourcc) {
		case V4L2_PIX_FMT_H264:
		case V4L2_PIX_FMT_HEVC:
		case V4L2_PIX_FMT_VP9:
		case V4L2_PIX_FMT_AV1:
		case V4L2_PIX_FMT_YUV420M:
		case V4L2_PIX_FMT_YUV420:
		case V4L2_PIX_FMT_NV12:
		case V4L2_PIX_FMT_NV21:
		case V4L2_PIX_FMT_RGB32_AFBC:
		case V4L2_PIX_FMT_RGB32:
		case V4L2_PIX_FMT_RGBA1010102_AFBC:
			/*if (vcodec_load_optee(&ctx->mtk_vcodec_optee_if)) {
				UT_ERR("vcodec_load_optee fail\n");
				goto err;
			}*/
			break;
		default:
			UT_LOG(1, "0x%lx is not support in SVP\n", fourcc);
			goto err;
	}
	{
		// mtee function test
		int fd;
		ion_user_handle_t ion_handle;
		void *va_1 = memalign(1024, 1024);
		void *va_2 = memalign(1024, 1024);
		unsigned long sec_handle = alloc_ion_buffer_sec(1024, 1024, &fd, &ion_handle);
		int *output = (int *)va_1;

		if (va_1 != NULL) {
			memset((char *)va_1, 0xCC, 1024);
		}
		printf("vdec va_1(0xcc): 0x%x 0x%x 0x%x 0x%x\n", output[0], output[1], output[2], output[3]);
		output = (int *)va_2;
		printf("vdec va_2: 0x%x 0x%x 0x%x 0x%x\n", output[0], output[1], output[2], output[3]);

		memset((char *)va_1, 0xaa, 1024);
		printf("venc va_1(0xcc): 0x%x 0x%x 0x%x 0x%x\n", output[0], output[1], output[2], output[3]);
		output = (int *)va_2;
		printf("venc va_2: 0x%x 0x%x 0x%x 0x%x\n", output[0], output[1], output[2], output[3]);

		if (ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem != NULL)
		{
			ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem(sec_handle, (void*)va_1, 16, 0);
			ctx->mtk_vcodec_optee_if.pfnMtk_OpteeVencFillSecMem(sec_handle, (void*)va_2, 16, 1);

			output = (int *)va_2;
			printf("venc va_2 copy output (0xaa): 0x%x 0x%x 0x%x 0x%x,should be 0xaa\n", output[0], output[1], output[2], output[3]);
		}
#if 0//defined(USE_ION_BUF)
		ion_free(i4UTIonDevFd, sec_handle);
#endif
		free(va_1);
		free(va_2);
	}

	return 0;
err:
	return -1;
}

void ut_release_optee(struct ut_ctx *ctx)
{
	vcodec_release_optee(&ctx->mtk_vcodec_optee_if);
}
