/* Copyright Statement:
 *
 * This software/firmware and related documentation ("MediaTek Software") are
 * protected under relevant copyright laws. The information contained herein
 * is confidential and proprietary to MediaTek Inc. and/or its licensors.
 * Without the prior written permission of MediaTek inc. and/or its licensors,
 * any reproduction, modification, use or disclosure of MediaTek Software,
 * and information contained herein, in whole or in part, shall be strictly prohibited.
 */
/* MediaTek Inc. (C) 2010. All rights reserved.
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
 *
 * The following software/firmware and/or related documentation ("MediaTek Software")
 * have been modified by MediaTek Inc. All revisions are subject to any receiver's
 * applicable license agreements with MediaTek Inc.
 */

#include <stdio.h>
#include "mtk_vcodec_optee_if.h"

int vcodec_load_optee(MTK_VCODEC_OPTEE_IF* pMtkOpteeIf)
{
        // open TEE lib
    if (NULL == pMtkOpteeIf->pMtkVcodecOpteeLib) {
        pMtkOpteeIf->pMtkVcodecOpteeLib = dlopen(MTK_SEC_VCODEC_OP_TEE_LIB_NAME, RTLD_NOW);
        if (pMtkOpteeIf->pMtkVcodecOpteeLib == NULL) {
            printf("[ERROR] SecVdecMtkLib open failed: [%s]\n", dlerror());
            goto err;
        } else {
            printf("SecVcodecMtkLib open OK\n");
        }
    }


    if (NULL == pMtkOpteeIf->pfnMtk_OpteeVdecFillSecMem)
    {
        pMtkOpteeIf->pfnMtk_OpteeVdecFillSecMem = (Mtk_OPTEE_Vdec_FillSecMem_Ptr *) dlsym(pMtkOpteeIf->pMtkVcodecOpteeLib,
            MTK_SEC_VDEC_OPTEE_FILL_NAME);
        if (NULL == pMtkOpteeIf->pfnMtk_OpteeVdecFillSecMem)
        {
            printf("pfnMtk_OpteeVdecFillSecMem dlsym FAILED\n");
            goto err;
        }
    }

    if (NULL == pMtkOpteeIf->pfnMtk_OpteeVencFillSecMem)
    {
        pMtkOpteeIf->pfnMtk_OpteeVencFillSecMem = (Mtk_OPTEE_Venc_FillSecMem_Ptr *) dlsym(pMtkOpteeIf->pMtkVcodecOpteeLib,
            MTK_SEC_VENC_OPTEE_FILL_NAME);
        if (NULL == pMtkOpteeIf->pfnMtk_OpteeVencFillSecMem)
        {
            printf("pfnMtk_OpteeVencFillSecMem dlsym FAILED\n");
            goto err;
        }
    }

    return 0;
err:
    return -1;
}

void vcodec_release_optee(MTK_VCODEC_OPTEE_IF* pMtkMOpteeIf)
{
    pMtkMOpteeIf->pfnMtk_OpteeVdecFillSecMem = NULL;
    pMtkMOpteeIf->pfnMtk_OpteeVencFillSecMem = NULL;

    if (NULL != pMtkMOpteeIf->pMtkVcodecOpteeLib)
    {
        dlclose(pMtkMOpteeIf->pMtkVcodecOpteeLib);
        pMtkMOpteeIf->pMtkVcodecOpteeLib = NULL;
    }
}

