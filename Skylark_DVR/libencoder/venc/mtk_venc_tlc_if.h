#ifndef _MTK_VENC_TLC_IF_H_
#define _MTK_VENC_TLC_IF_H_

typedef unsigned int uint32_t;

typedef struct __MTK_VENC_TLC_IF {
    void *pMtkSecVencTlcLib;
    void *pTlcHandle;

    void* (*tlcHandleCreate)();
    void (*tlcHandleRelease)(void *);

    int (*tlcOpen)(void *pHandle);
    void (*tlcClose)(void *pHandle);

    int (*tlcDumpSecMem)(void *pTlcHandle,  uint32_t sec_handle, void *pMemOutput, uint32_t length);
    int (*tlcFillSecMem)(void *pTlcHandle,  void *pMemInput, uint32_t sec_handle, uint32_t length);
} MTK_VENC_TLC_IF;


int h264_load_enc_tlc(MTK_VENC_TLC_IF* pMtkSecVencIf);
void release_enc_tlc(MTK_VENC_TLC_IF* pMtkSecVencIf);

#endif
