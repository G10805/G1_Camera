// SPDX-License-Identifier: MediaTekProprietary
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
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h> 
#include <unistd.h> 
#include <pthread.h>
#include <linux/videodev2.h>
#include <linux/v4l2-controls.h>
#include "video/videodev2.h"
#include "video/v4l2-controls.h"
#include <android/log.h>

#include "mtk_venc_test.h"
#include "ut_v4l2.h"

#include <sys/time.h>
#include "val_types_public.h"
#define VENC_DEV_NAME "mtk-vcodec-enc"

#define MIN_OUT_BUF_NUM 2
#define MIN_CAP_BUF_NUM 2
#define MAX_PATH_SIZE 128
#define MAX_NAME_SIZE 64   // Example value  

#define V4L2_PIX_FMT_MM21    v4l2_fourcc('M', 'M', '2', '1')
#define TAG "DVR_ENC"
#define ALOG(level, tag, ...) __android_log_print(level, tag, __VA_ARGS__)

// Global static flag to track initialization
static bool is_initialized = false;

static unsigned char* cameraBuf = NULL;
struct test_ctx g_test_ctx;  
static int framecount =0;
struct ut_ctx *g_ctx=NULL;

struct fmt_map {
	const char *name;
	__u32 fourcc;
};

struct mtk_venc_multi_ref {
	__u32	multi_ref_en;
	__u32 	intra_period;
	__u32 	superp_period;
	__u32 	superp_ref_type;
	__u32 	ref0_distance;
	__u32 	ref1_dsitance;
	__u32 	max_distance;
	__u32   reserved;
};

struct mtk_venc_vui_info {
	__u32	aspect_ratio_idc;
	__u32 	sar_width;
	__u32 	sar_height;
	__u32   reserved;
};

struct test_ctx {
	struct ut_ctx *ut_ctx;

	__u32 out_fourcc;
	__u32 cap_fourcc;

	int pic_width;
	int pic_height;
	int bitrate;
	int framerate;
	int gop;
	int prepend_hdr;
	int svp_mode;
	int non_refp;
	int operation_rate;
	__u32 hier_ref_layer;
	__u32 hier_ref_type;
	struct mtk_venc_multi_ref multi_ref;
	struct mtk_venc_vui_info vui_info;
	int multi_slice_mode;     // 0: singnle slice mode (default); 1: Max MBs; 2: Max Bytes
	int slice_header_spacing; // depend on multi_slice_mode selected

	bool last_frame;
	int loop;
	int loopcnt;
	int file_frame_cnt;
	FILE *fp;

	int wpp_mode;
	int low_latency_mode;
	int b_frm_num;
	int i_qp;
	int p_qp;
	int b_qp;
	int bitrate_mode;
	int minqp;
	int maxqp;
	int i_p_qp_delta;
	int enc_scenario;
	int roi;
	int profile;
	int level;
};

#define ERR(fmt, arg...)					\
do {								\
	printf("(%s:%d)" fmt, __func__, __LINE__, ##arg);	\
} while (0)

#define RET(x)					\
do {						\
	if ((x) != 0) {				\
		goto err;			\
	}					\
} while (0)

	
static const struct fmt_map fmtlist[] = {
	{"h264", V4L2_PIX_FMT_H264},
	{"h265", V4L2_PIX_FMT_HEVC},
	{"heif", V4L2_PIX_FMT_HEIF},
	{"mpg4", V4L2_PIX_FMT_MPEG4},
	{"MM21", V4L2_PIX_FMT_MM21},
	{"yuv420M", V4L2_PIX_FMT_YUV420M},
	{"yuv420", V4L2_PIX_FMT_YUV420},
	{"p010", V4L2_PIX_FMT_P010S},
	{"rgb24", V4L2_PIX_FMT_RGB24},
	{"bgr24", V4L2_PIX_FMT_BGR24},
	{"rgba32", V4L2_PIX_FMT_RGB32},
	{"abgr32", V4L2_PIX_FMT_BGR32},
	{"rgba1010102", V4L2_PIX_FMT_RGBA1010102},
	{"afbc_nv12", V4L2_PIX_FMT_NV12_AFBC},
	{"afbc_nv12_10", V4L2_PIX_FMT_NV12_10B_AFBC},
	{"afbc_rgba", V4L2_PIX_FMT_RGB32_AFBC},
	{"afbc_rgba_10", V4L2_PIX_FMT_RGBA1010102_AFBC},
	{"nv12", V4L2_PIX_FMT_NV12},
	{"nv21", V4L2_PIX_FMT_NV21},
	{"yv12", V4L2_PIX_FMT_YVU420},
	{NULL, 0}
};

static int framenum = 0;
int ut_ioctl(struct ut_ctx *ctx, unsigned long req, void *data);

static __u32 fmt_to_fourcc(const char *fmt)
{
	int i;
	for (i = 0; fmtlist[i].name; i++)
		if (strcmp(fmt, fmtlist[i].name) == 0)
			return fmtlist[i].fourcc;
	return 0;
}

static void test_fin(struct test_ctx *test_ctx, int ret)
{
	struct ut_ctx *ctx = test_ctx->ut_ctx;
	ut_destroy_ctx(test_ctx->ut_ctx);
	if (test_ctx->fp) {
		if (fclose(test_ctx->fp) == 0) {
			test_ctx->fp = NULL;
		}
	}
}

static int venc_v4l2_set_fmt(struct test_ctx *test_ctx, __u32 buf_type)
{
	struct ut_ctx *ut_ctx = test_ctx->ut_ctx;
	struct v4l2_format *fmt;
	int width, height;

	width = test_ctx->pic_width;
	height = test_ctx->pic_height;
	fmt = ut_get_fmt(ut_ctx, buf_type);
	if (!V4L2_TYPE_IS_OUTPUT(buf_type)) {
		fmt->fmt.pix_mp.pixelformat = test_ctx->cap_fourcc;
		fmt->fmt.pix_mp.width = width;
		fmt->fmt.pix_mp.height = height;
		fmt->fmt.pix_mp.num_planes = 1;
		fmt->fmt.pix_mp.plane_fmt[0].bytesperline = 0;
		fmt->fmt.pix_mp.plane_fmt[0].sizeimage = 12 * 1024 * 1024;
		ut_v4l2_set_fmt(ut_ctx, buf_type);
	} else {
		fmt->fmt.pix_mp.pixelformat = test_ctx->out_fourcc;
		fmt->fmt.pix_mp.width = width;
		fmt->fmt.pix_mp.height = height;
		fmt->fmt.pix_mp.num_planes = 1;
		ut_v4l2_set_fmt(ut_ctx, buf_type);
	}
	return 0;
}

int venc_process_cap_task(void *data)
{

        // Name the thread
       pthread_setname_np(pthread_self(), "venc_cap_dvr");

	struct test_ctx *test_ctx = data;
	struct ut_ctx *ctx = test_ctx->ut_ctx;
	int ret;

	do {
		RET(ut_v4l2_q_all_buf(ctx, CAP));
		ret = ut_v4l2_poll(ctx, CAP);
		if (ret == -1 && test_ctx->last_frame == true)
		{
			return 0;
		}
		ret = ut_v4l2_dq_all_buf(ctx, CAP);
		if (ret == UT_RET_EOS) {
			return 0;
		}
                usleep(10000);
		RET(ret);
	} while (1);
err:
	return -1;
}

int ut_v4l2_process_sec_enc_task(struct ut_ctx *ctx)
{
	int ret;
	bool out_finish = false;

	do {
		ret = ut_v4l2_poll(ctx, CAP);
		if (ret == UT_RET_SRC_NOT_SUPPORT)
			return 0;
		RET(ret);

		RET(ut_v4l2_dq_all_buf(ctx, OUT));
		ret = ut_v4l2_dq_all_buf(ctx, CAP);
		if (ret == UT_RET_EOS)
			return 0;
		RET(ret);

		if (out_finish == false) {
			ret = ut_v4l2_q_buf(ctx, OUT);
			if (ret == UT_RET_NO_FILE) {
				out_finish = true;
			} else {
				RET(ret);
			}
		}
		RET(ut_v4l2_q_buf(ctx, CAP));
	} while (1);
err:
	return -1;
}

static int venc_v4l2_set_crop(struct test_ctx *test_ctx, __u32 buf_type)
{
	struct ut_ctx *ut_ctx = test_ctx->ut_ctx;
	struct v4l2_crop *crop;
	int width, height;

	width = test_ctx->pic_width;
	height = test_ctx->pic_height;
	crop = ut_get_crop(ut_ctx, buf_type);
	crop->c.left = 0;
	crop->c.top = 0;
	crop->c.width = width;
	crop->c.height = height;
	RET(ut_v4l2_set_crop(ut_ctx, OUT));
	return 0;
err:
	return -1;
}

static int venc_v4l2_set_secure_ctrl(struct test_ctx *test_ctx)
{
	struct ut_ctx *ut_ctx = test_ctx->ut_ctx;
	struct v4l2_control *ctrl;

	ctrl = ut_get_ctrl(ut_ctx);

	ctrl->id = V4L2_CID_MPEG_MTK_SEC_ENCODE;
	ctrl->value = 0;

	RET(ut_v4l2_set_ctrl(ut_ctx));
	
	return 0;
err:
	return -1;
}

static int venc_v4l2_set_ctrl(struct test_ctx *test_ctx)
{
	struct ut_ctx *ut_ctx = test_ctx->ut_ctx;
	struct v4l2_control *ctrl;
	int prepend_hdr;

	ctrl = ut_get_ctrl(ut_ctx);
	if (test_ctx->cap_fourcc == V4L2_PIX_FMT_H264) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_H264_PROFILE;
		ctrl->value = test_ctx->profile;
		RET(ut_v4l2_set_ctrl(ut_ctx));

		ctrl->id = V4L2_CID_MPEG_VIDEO_H264_LEVEL;
		ctrl->value = test_ctx->level;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	} else if (test_ctx->cap_fourcc == V4L2_PIX_FMT_HEVC) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_HEVC_PROFILE;
		ctrl->value = V4L2_MPEG_VIDEO_HEVC_PROFILE_MAIN;
		RET(ut_v4l2_set_ctrl(ut_ctx));

		ctrl->id = V4L2_CID_MPEG_VIDEO_HEVC_LEVEL;
		ctrl->value = V4L2_MPEG_VIDEO_HEVC_LEVEL_4;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	} else if (test_ctx->cap_fourcc == V4L2_PIX_FMT_MPEG4) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_MPEG4_PROFILE;
		ctrl->value = V4L2_MPEG_VIDEO_MPEG4_PROFILE_SIMPLE;
		RET(ut_v4l2_set_ctrl(ut_ctx));

		ctrl->id = V4L2_CID_MPEG_VIDEO_MPEG4_LEVEL;
		ctrl->value = V4L2_MPEG_VIDEO_MPEG4_LEVEL_3;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	prepend_hdr = test_ctx->prepend_hdr;
	ctrl->id = V4L2_CID_MPEG_VIDEO_HEADER_MODE;
	switch (prepend_hdr) {
		case 0:
			ctrl->value = V4L2_MPEG_VIDEO_HEADER_MODE_SEPARATE;
			break;
		case 1:
			ctrl->value = V4L2_MPEG_VIDEO_HEADER_MODE_JOINED_WITH_1ST_FRAME;
			break;
	}
	RET(ut_v4l2_set_ctrl(ut_ctx));

	ctrl->id = V4L2_CID_MPEG_VIDEO_BITRATE;
	ctrl->value = test_ctx->bitrate;
	RET(ut_v4l2_set_ctrl(ut_ctx));

	ctrl->id = V4L2_CID_MPEG_VIDEO_GOP_SIZE;
	ctrl->value = test_ctx->gop;
	RET(ut_v4l2_set_ctrl(ut_ctx));

	ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_NONREFP;
	ctrl->value = test_ctx->non_refp;
	RET(ut_v4l2_set_ctrl(ut_ctx));

	ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_OPERATION_RATE;
	ctrl->value = test_ctx->operation_rate;
	RET(ut_v4l2_set_ctrl(ut_ctx));

	ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_WPP_MODE;
	ctrl->value = test_ctx->wpp_mode;;
	ut_v4l2_set_ctrl(ut_ctx);
	
	if (test_ctx->low_latency_mode == 1) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_LOW_LATENCY_MODE;
		ctrl->value = 1;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->b_frm_num > 0) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_B_FRAMES;
		ctrl->value = test_ctx->b_frm_num;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->roi == 1) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_QP_CONTROL_MODE;
		ctrl->value = 3;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->i_qp >= 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_I_FRAME_QP;
		ctrl->value = test_ctx->i_qp;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->p_qp >= 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_P_FRAME_QP;
		ctrl->value = test_ctx->p_qp;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->b_qp >= 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_B_FRAME_QP;
		ctrl->value = test_ctx->b_qp;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->bitrate_mode >= 0) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_BITRATE_MODE;
		ctrl->value = V4L2_MPEG_VIDEO_BITRATE_MODE_CQ;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->minqp >= 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_MIN_QP;
		ctrl->value = test_ctx->minqp;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->maxqp != 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_MAX_QP;
		ctrl->value = test_ctx->maxqp;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->i_p_qp_delta != 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_I_P_QP_DELTA;
		ctrl->value = test_ctx->i_p_qp_delta;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	if (test_ctx->enc_scenario >= 0) {
		ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_SCENARIO;
		ctrl->value = test_ctx->enc_scenario;
		RET(ut_v4l2_set_ctrl(ut_ctx));
	} 

	ctrl->id = V4L2_CID_MPEG_MTK_ENCODE_RC_FRAME_LEVEL_QP;
	ctrl->value = 30;
	RET(ut_v4l2_set_ctrl(ut_ctx));

	ctrl->id = V4L2_CID_MPEG_VIDEO_MULTI_SLICE_MODE;
	switch (test_ctx->multi_slice_mode) {
		case 0:
			ctrl->value = V4L2_MPEG_VIDEO_MULTI_SLICE_MODE_SINGLE;
			break;
		case 1:
			ctrl->value = V4L2_MPEG_VIDEO_MULTI_SLICE_MODE_MAX_MB;
			break;
		case 2:
			ctrl->value = V4L2_MPEG_VIDEO_MULTI_SLICE_MODE_MAX_BYTES;
			break;
		default:
			break;
	}
	RET(ut_v4l2_set_ctrl(ut_ctx));
	if (test_ctx->multi_slice_mode == 1) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_MULTI_SLICE_MAX_MB;
		ctrl->value = test_ctx->slice_header_spacing; // Max MBs in one slice, the unit is MB
		RET(ut_v4l2_set_ctrl(ut_ctx));
	} else if (test_ctx->multi_slice_mode == 2) {
		ctrl->id = V4L2_CID_MPEG_VIDEO_MULTI_SLICE_MAX_BYTES;
		ctrl->value = test_ctx->slice_header_spacing; // Max Bytes in one slice, the unit is byte
		RET(ut_v4l2_set_ctrl(ut_ctx));
	}

	return 0;
err:
	return -1;
}

static int venc_v4l2_set_ext_ctrl(struct test_ctx *test_ctx)
{
	struct ut_ctx *ut_ctx = test_ctx->ut_ctx;
	struct v4l2_ext_control ext_control;
	struct v4l2_ext_controls *ext_controls;
    unsigned int val[2];

	if (test_ctx->hier_ref_layer > 1) {
        val[0] = test_ctx->hier_ref_layer;
        val[1] = test_ctx->hier_ref_type;
		ext_control.id = V4L2_CID_MPEG_VIDEO_ENABLE_TSVC;
		ext_control.size = sizeof(val);
		ext_control.p_u32 = val;

        printf("DEBUG %s %d p_u32[0]: %d, p_u32[1]: %d\n", __func__, __LINE__, ext_control.p_u32[0], ext_control.p_u32[1]);
    	ext_controls = ut_get_ext_ctrls(ut_ctx);
    	ext_controls->ctrl_class = V4L2_CTRL_CLASS_MPEG;
    	ext_controls->count = 1;
    	ext_controls->controls = &ext_control;
        printf("%s hier_ref_layer: %d, hier_ref_type: %d, ctrl_class: %d\n",
            __func__, test_ctx->hier_ref_layer, test_ctx->hier_ref_type,
            ext_controls->ctrl_class);

        RET(ut_v4l2_set_ext_ctrls(ut_ctx));

	}

    if (test_ctx->multi_ref.multi_ref_en == 1) {
		ext_control.id = V4L2_CID_MPEG_MTK_ENCODE_MULTI_REF;
		ext_control.size = sizeof(struct mtk_venc_multi_ref);
		ext_control.p_u32 = &test_ctx->multi_ref;
    	ext_controls = ut_get_ext_ctrls(ut_ctx);
    	ext_controls->ctrl_class = V4L2_CTRL_CLASS_MPEG;
    	ext_controls->count = 1;
    	ext_controls->controls = &ext_control;

    	RET(ut_v4l2_set_ext_ctrls(ut_ctx));
    }

	if (test_ctx->vui_info.aspect_ratio_idc == 255) { // Extended_SAR
		ext_control.id = V4L2_CID_MPEG_VIDEO_H264_VUI_SAR_ENABLE;
		ext_control.size = sizeof(struct mtk_venc_vui_info);
		ext_control.p_u32 = &test_ctx->vui_info;
		ext_controls = ut_get_ext_ctrls(ut_ctx);
		ext_controls->ctrl_class = V4L2_CTRL_CLASS_MPEG;
		ext_controls->count = 1;
		ext_controls->controls = &ext_control;

		RET(ut_v4l2_set_ext_ctrls(ut_ctx));
	}

	return 0;
err:
    printf("errno: %s\n", strerror(errno));
	return -1;
}

static int venc_v4l2_set_param(struct test_ctx *test_ctx, __u32 buf_type)
{
	struct ut_ctx *ut_ctx = test_ctx->ut_ctx;
	struct v4l2_streamparm *sparm;

	sparm = ut_get_sparm(ut_ctx, buf_type);
	sparm->parm.output.timeperframe.denominator = test_ctx->framerate;
	sparm->parm.output.timeperframe.numerator = 1;
	RET(ut_v4l2_set_param(ut_ctx, OUT));
	return 0;
err:
	return -1;
}
extern void ut_v4l2_init_time(struct ut_ctx *ctx);
int venc_buf_to_buf(void *user_data, struct ut_buf *buf)
{
	struct test_ctx *test_ctx = (struct test_ctx *)user_data;
	struct v4l2_format *fmt;
	struct v4l2_pix_format_mplane *pix_mp;
	int align_width, align_height, channel;
	
	fmt = ut_get_fmt(test_ctx->ut_ctx, OUT);
	pix_mp = &fmt->fmt.pix_mp;
	align_width = pix_mp->width;
	align_height = pix_mp->height;
	channel = 3;  

	if(buf == NULL)
		return -1;

	if (buf->va[0] == NULL) {
		printf("Error: Buffer is NULL!\n");
		return -1;
	}
	if(cameraBuf != NULL)
	{
		memcpy(buf->va[0],cameraBuf,align_width * align_height *channel);
		buf->planes[0].bytesused = align_width * align_height * channel;
	}
	return 0;
}
//for dump RGB Frames
void utilWriteRGB(const char* fileName, uint8_t* bgr, int width, int height)
{
	FILE* file = fopen(fileName, "a+");
	if (!file) {
		printf("Failed to open BMP file: %s\n", fileName);
		exit(EXIT_FAILURE);
	}

	uint32_t headers[13];
	int extraBytes = 4 - ((width * 3) % 4);  // row padding
	if (extraBytes == 4) extraBytes = 0;

	int paddedSize = ((width * 3) + extraBytes) * height;
	headers[0] = paddedSize + 54;           // bfSize
	headers[1] = 0;                         // bfReserved
	headers[2] = 54;                        // bfOffBits
	headers[3] = 40;                        // biSize
	headers[4] = width;
	headers[5] = height;

	headers[7] = 0;                         // biCompression
	headers[8] = paddedSize;                // biSizeImage
	headers[9] = 0;                         // biXPelsPerMeter
	headers[10] = 0;                        // biYPelsPerMeter
	headers[11] = 0;                        // biClrUsed
	headers[12] = 0;                        // biClrImportant
	printf("before fwrite \n");
	fwrite("BM", 1, 2, file);
	printf("after fwrite \n");
	fwrite(headers, 4, 13, file);
	//  Write RGB pixel data
	uint8_t padding[3] = {0, 0, 0};
	for (int y = 0; y < height; y++) {

		fwrite(bgr + (width * 3 * y), 3, width, file);  // Write row data
		fwrite(padding, 1, extraBytes, file);           // Write padding
	}
	fclose(file);
}

int initialize_venc(struct test_ctx *test_ctx)
{
	int i;
    __u32 buf_type = CAP;	
    __u32 buf_type_out = OUT;

	g_ctx = ut_create_ctx();
	if (!g_ctx)
		return -1;

	test_ctx->loop = 1;
	test_ctx->loopcnt = 0;
	test_ctx->file_frame_cnt = 0;
	test_ctx->fp = NULL;

	ut_set_dev_name(g_ctx, VENC_DEV_NAME);
	ut_set_buf_num(g_ctx, MIN_OUT_BUF_NUM, OUT);
	ut_set_buf_num(g_ctx, MIN_CAP_BUF_NUM, CAP);
	ut_set_mem_type(g_ctx, V4L2_MEMORY_DMABUF, OUT);
	ut_set_mem_type(g_ctx, V4L2_MEMORY_DMABUF, CAP);

	ut_set_out_file_path(g_ctx, "output.h265");
	test_ctx->out_fourcc = fmt_to_fourcc("bgr24");
	test_ctx->cap_fourcc = fmt_to_fourcc("h265");
	test_ctx->pic_width = 1920;
	test_ctx->pic_height = 720;
	test_ctx->bitrate = 3000000;
	test_ctx->framerate =30;
	test_ctx->gop = 5;
	test_ctx->prepend_hdr =1;
	test_ctx->ut_ctx = g_ctx;
	test_ctx->last_frame = false;
	test_ctx->multi_slice_mode=0;

	g_ctx = g_test_ctx.ut_ctx;
	if(g_ctx == NULL)
	{
		printf("ctx is NULL\n");
		return -1; 
	}

	g_ctx = g_test_ctx.ut_ctx;
	 if (OPEN_TEE == g_test_ctx.svp_mode) {
		if (ut_load_optee(g_ctx, g_test_ctx.out_fourcc)) {
			printf("ut_load_optee fail\n");
			return -2;
		}
	}

	RET(ut_set_buf_handle(g_ctx,&g_test_ctx, venc_buf_to_buf, OUT));
	RET(ut_v4l2_open_dev(g_ctx));
	if (ut_v4l2_enum_check(g_ctx, g_test_ctx.out_fourcc, OUT) ||
	    ut_v4l2_enum_check(g_ctx, g_test_ctx.cap_fourcc, CAP)) {
		goto err;
	}
	RET(venc_v4l2_set_secure_ctrl(&g_test_ctx));
	RET(venc_v4l2_set_param(&g_test_ctx, OUT));
	RET(venc_v4l2_set_fmt(&g_test_ctx, CAP));
	RET(venc_v4l2_set_fmt(&g_test_ctx, OUT));
	RET(venc_v4l2_set_ctrl(&g_test_ctx));
	RET(venc_v4l2_set_ext_ctrl(&g_test_ctx));
	RET(ut_v4l2_alloc_buf(g_ctx, CAP));
	RET(ut_v4l2_q_buf(g_ctx, CAP));
	RET(ut_ioctl(g_ctx, VIDIOC_STREAMON, &buf_type));
	RET(ut_v4l2_alloc_buf(g_ctx, OUT));
	RET(ut_v4l2_q_buf(g_ctx, OUT));
	RET(ut_ioctl(g_ctx, VIDIOC_STREAMON, &buf_type_out));
	RET(ut_start_thread(g_ctx, (void*)venc_process_cap_task, &g_test_ctx));

	is_initialized = true; // Set flag on successful initialization
        ALOG(ANDROID_LOG_INFO, TAG, "Encoder initialized successfully");

	return 0;
err:
	return -1;
}

int mtk_deinit_test()
{

   if (!is_initialized) {
        ALOG(ANDROID_LOG_INFO, TAG, "Skipping deinit: encoder not initialized");
        return 0;
    }


    int cap_ret = 0;
    int out_ret = 0;
  // cap_ret = ut_stop_thread(g_ctx);
    ut_v4l2_stream_off(g_ctx, OUT);
    ut_v4l2_free_buf(g_ctx, OUT);
    ut_v4l2_stream_off(g_ctx, CAP);
    ut_v4l2_free_buf(g_ctx, CAP);
    ut_v4l2_close_dev(g_ctx);
    if (OPEN_TEE == g_test_ctx.svp_mode)
        ut_release_optee(g_ctx);
    test_fin(&g_test_ctx, out_ret | cap_ret);

    framecount = 0; //reset framecount

    is_initialized = false; // Reset flag after deinit
    ALOG(ANDROID_LOG_INFO, TAG, "Encoder deinitialized successfully");

    return (out_ret | cap_ret) ? -1 : 0;
}

int mtk_v4l2_venc_test(unsigned char *inBuf)
{
	cameraBuf=inBuf;
	if(framecount == 0){
	    initialize_venc(&g_test_ctx);	       
	}
	framecount ++;
	RET(ut_v4l2_process_out_task(g_ctx));
	return 0;
err:
	return -1;
}

