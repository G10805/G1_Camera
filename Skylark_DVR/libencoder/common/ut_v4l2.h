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

#ifndef _UT_V4L2_H_
#define _UT_V4L2_H_

#ifdef __ANDROID__
//#define USE_ION_BUF
#define USE_DMA_BUF_HEAP
#endif // __ANDROID__

#include <linux/videodev2.h>
#include <linux/v4l2-controls.h>
#include "video/videodev2.h"
#include "video/v4l2-controls.h"
#include "val_types_public.h"
#if 0//defined(USE_ION_BUF)
#include <linux/ion_drv.h>
#include <linux/mtk_ion.h>
#include <ion/ion.h>
#include <ion.h>
#include "linux/ion_4.19.h"
#include "linux/dma-buf.h"
#endif

#define OUT V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE
#define CAP V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE

#define VENC_DEV_NAME "mtk-vcodec-enc"
#define VDEC_DEV_NAME "mtk-vcodec-dec"

#define QP_MAP_SIZE (120 * 68)
#ifndef ERROR_FD
#define ERROR_FD (-1)
#endif

struct ut_ctx;
static unsigned int debug = 0;

enum ut_ret_type {
	UT_RET_OK = 0,
	UT_RET_FAIL = -1,
	UT_RET_NO_FILE = -2,
	UT_RET_NO_FREE_BUF = -3,
	UT_RET_EOS = -4,
	UT_RET_RES_CHANGE = -5,
	UT_RET_SRC_NOT_SUPPORT = -6,
	UT_RET_WAIT_SEQ_HEADER = -7,
};

enum Ut_Chip_Name_Type {
	UT_CHIP_NAME_MT2701 = 0,
	UT_CHIP_NAME_MT2712,
};

struct ut_buf {
	int idx;
	struct v4l2_plane planes[VIDEO_MAX_PLANES];
	int n_plane;
	unsigned char *va[VIDEO_MAX_PLANES];
#if defined(USE_ION_BUF) || defined(USE_DMA_BUF_HEAP)
	ion_user_handle_t ion_buf_handle[VIDEO_MAX_PLANES];
	ion_user_handle_t ion_buf_handle_sec[VIDEO_MAX_PLANES];
	unsigned long secure_handle[VIDEO_MAX_PLANES];
#endif
	struct ut_buf *next_free;
	int general_fd;
};

extern enum Ut_Chip_Name_Type ut_chip_name;

typedef int (*ut_buf_handle) (void *user_data, struct ut_buf *buf);
typedef int (*ut_hash_handle) (void *user_data, struct ut_buf *buf);

int ut_set_venc_roi(struct ut_ctx *ctx, int roi, int qp);
void ut_alloc_qpmap(struct ut_ctx *ctx);
void ut_release_optee(struct ut_ctx *ctx);

/* util */
struct ut_ctx *ut_create_ctx(void);
void ut_destroy_ctx(struct ut_ctx *ctx);
int ut_start_thread(struct ut_ctx *ctx, void *(*task) (void *), void *user_data);
long ut_stop_thread(struct ut_ctx *ctx);

/* set */
int ut_set_buf_num(struct ut_ctx *ctx, int num, __u32 buf_type);
int ut_set_secure_mode(struct ut_ctx *ctx, int mode);
int ut_set_jpeg_mode(struct ut_ctx *ctx, int mode);
int ut_set_mem_type(struct ut_ctx *ctx, enum v4l2_memory mem_type, __u32 buf_type);
int ut_set_dev_path(struct ut_ctx *ctx, const char *path);
int ut_set_dev_name(struct ut_ctx *ctx, const char *name);
int ut_set_in_file_path(struct ut_ctx *ctx, const char *path);
int ut_set_out_file_path(struct ut_ctx *ctx, const char *path);
int ut_set_in_md5_path(struct ut_ctx *ctx, const char *path);
int ut_set_out_md5_path(struct ut_ctx *ctx, const char *path);
int ut_set_debug_level(struct ut_ctx *ctx, int level);
int ut_set_perf_test(struct ut_ctx *ctx, int test_perf);

int ut_load_tlc(struct ut_ctx *ctx, __u32 fourcc);
void ut_release_tlc(struct ut_ctx *ctx);
int ut_load_optee(struct ut_ctx *ctx, __u32 fourcc);
int ut_load_tlc_enc(struct ut_ctx *ctx, __u32 fourcc);
void ut_release_tlc_enc(struct ut_ctx *ctx);

int ut_set_buf_handle(struct ut_ctx *ctx, void *user_data, ut_buf_handle handle,
		__u32 buf_type);
int ut_set_check_hash_handle(struct ut_ctx *ctx, void *user_data, ut_buf_handle handle);
int ut_set_gen_hash_handle(struct ut_ctx *ctx, void *user_data, ut_buf_handle handle);

/* get */
int ut_get_out_data_num(struct ut_ctx *ctx);
int ut_get_in_data_num(struct ut_ctx *ctx);
int ut_get_buf_num(struct ut_ctx *ctx, __u32 buf_type);
int ut_get_fmtdesc_num(struct ut_ctx *ctx, __u32 buf_type);
int ut_get_debug_level(struct ut_ctx *ctx);
int ut_get_fd(struct ut_ctx *ctx);
struct ut_buf_ctx* ut_get_ctx(struct ut_ctx *ctx,__u32 buf_type);
int ut_get_fd(struct ut_ctx *ctx);
struct ut_buf *ut_get_buf_list(struct ut_ctx *ctx,__u32 buf_type);
const char *ut_get_out_md5_path(struct ut_ctx *ctx);
const char *ut_get_in_md5_path(struct ut_ctx *ctx);
const char *ut_get_out_file_path(struct ut_ctx *ctx);
const char *ut_get_in_file_path(struct ut_ctx *ctx);
const char *ut_get_dev_path(struct ut_ctx *ctx);
const char *ut_get_dev_name(struct ut_ctx *ctx);
enum v4l2_memory ut_get_mem_type(struct ut_ctx *ctx, __u32 buf_type);
struct v4l2_format *ut_get_fmt(struct ut_ctx *ctx, __u32 buf_type);
struct v4l2_crop *ut_get_crop(struct ut_ctx *ctx, __u32 buf_type);
struct v4l2_streamparm *ut_get_sparm(struct ut_ctx *ctx, __u32 buf_type);
struct v4l2_control *ut_get_ctrl(struct ut_ctx *ctx);
struct v4l2_ext_controls *ut_get_ext_ctrls(struct ut_ctx *ctx);
struct v4l2_selection *ut_get_selection(struct ut_ctx *ctx, __u32 buf_type);
struct v4l2_fmtdesc *ut_get_fmtdesc(struct ut_ctx *ctx, int idx, __u32 buf_type);
int ut_get_num_planes(struct ut_ctx *ctx, __u32 buf_type);
/* v4l2 */
int ut_v4l2_open_dev(struct ut_ctx *ctx);
void ut_v4l2_close_dev(struct ut_ctx *ctx);
int ut_v4l2_poll(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_poll_all(struct ut_ctx *ctx);
int ut_v4l2_enum_fmt(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_enum_check(struct ut_ctx *ctx, __u32 pixfmt, __u32 buf_type);
int ut_v4l2_set_fmt(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_get_fmt(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_try_fmt(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_set_param(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_set_crop(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_querycap(struct ut_ctx *ctx);
int ut_v4l2_set_ctrl(struct ut_ctx *ctx);
int ut_v4l2_set_ext_ctrls(struct ut_ctx *ctx);
int ut_v4l2_sub_event(struct ut_ctx *ctx);
int ut_v4l2_get_ctrl(struct ut_ctx *ctx);
int ut_v4l2_get_crop(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_get_selection(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_q_buf(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_alloc_buf(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_q_all_buf(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_dq_buf(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_dq_all_buf(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_stream_on(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_stream_off(struct ut_ctx *ctx, __u32 buf_type);
int ut_v4l2_process_cap_task(struct ut_ctx *ctx);
int ut_v4l2_process_out_task(struct ut_ctx *ctx);
int ut_v4l2_process_sec_task(struct ut_ctx *ctx);
void ut_v4l2_free_buf(struct ut_ctx *ctx, __u32 buf_type);
extern void ut_v4l2_init_time(struct ut_ctx *ctx);
extern int64_t get_time_ms(void);
void ut_send_buf(unsigned char *buf,size_t *size);
/* debug */
struct ut_buf *ut_v4l2_get_buf(struct ut_ctx *ctx, int idx, __u32 buf_type);
void ut_get_chipname(void);
int isAospIon();



#define FGETS(args...) do { if (NULL == fgets(args)) { printf("fgets error\n"); } } while (0)
#define FCLOSE(arg, ...) do { if (0 != fclose(arg)) { printf("fclose error\n"); } } while (0)
#define SNPRINTF(args...) do { if (0 > snprintf(args)) { printf("snprintf error\n"); } } while (0)
#define SPRINTF(args...) do { if (0 > sprintf(args)) { printf("sprintf error\n"); } } while (0)
#define SSCANF(args...) do { if (0 > sscanf(args)) { printf("sscanf error\n"); } } while (0)
#endif
