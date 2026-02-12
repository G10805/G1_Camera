#include "mtk_venc_tlc_if.h"
#include <dlfcn.h>
#include <stddef.h>
#include <stdio.h>

#define H264_SEC_VENC_TLC_LIB_NAME "AVCSecureVencCA.so"

#define H264_SEC_VENC_TLC_CREATE_NAME "MtkH264SecVenc_tlcHandleCreate"
#define H264_SEC_VENC_TLC_RELEASE_NAME "MtkH264SecVenc_tlcHandleRelease"

#define H264_SEC_VENC_TLC_OPEN_NAME "MtkH264SecVenc_tlcOpen"
#define H264_SEC_VENC_TLC_CLOSE_NAME "MtkH264SecVenc_tlcClose"

#define H264_SEC_VENC_SEC_MEM_ALLOCATE_NAME "H264SecVencAllocateIonBuffer"
#define H264_SEC_VENC_SEC_MEM_FREE_NAME "H264SecVencFreeIonBuffer"

#define H264_SEC_VENC_TLC_DUMP_SECMEM_NAME "MtkH264SecVenc_tlcDumpSecMem"
#define H264_SEC_VENC_TLC_FILL_SECMEM_NAME "MtkH264SecVenc_tlcFillSecMem"

#define LOAD_SYM(func, prototype, name, lib) \
    do{\
        if (!func) { \
            func = prototype dlsym(lib, name); \
            if (!func) {\
                printf(name "dlsym FAILED\n"); \
                goto err;\
            }\
        }\
    }while(0)

int h264_load_enc_tlc(MTK_VENC_TLC_IF* pMtkSecVencIf)
{
    if (!pMtkSecVencIf->pMtkSecVencTlcLib) {
        pMtkSecVencIf->pMtkSecVencTlcLib = dlopen(H264_SEC_VENC_TLC_LIB_NAME, RTLD_NOW);
        if (!pMtkSecVencIf->pMtkSecVencTlcLib) {
            printf("pH264SecVencTlcLib open FAILED: [%s]\n", dlerror());
            goto err;
        }
        else {
            printf("pH264SecVencTlcLib open OK\n");
        }
    }
    void * lib = pMtkSecVencIf->pMtkSecVencTlcLib;
    LOAD_SYM(pMtkSecVencIf->tlcHandleCreate,
        (void* (*)()), H264_SEC_VENC_TLC_CREATE_NAME, lib);
    LOAD_SYM(pMtkSecVencIf->tlcHandleRelease,
        (void (*)(void *)), H264_SEC_VENC_TLC_RELEASE_NAME, lib);
    LOAD_SYM(pMtkSecVencIf->tlcOpen,
        (int (*)(void *)), H264_SEC_VENC_TLC_OPEN_NAME, lib);
    LOAD_SYM(pMtkSecVencIf->tlcClose,
        (void (*)(void *)), H264_SEC_VENC_TLC_CLOSE_NAME, lib);
    LOAD_SYM(pMtkSecVencIf->tlcDumpSecMem,
        (int (*)(void*,  uint32_t, void*, uint32_t)), H264_SEC_VENC_TLC_DUMP_SECMEM_NAME, lib);
    LOAD_SYM(pMtkSecVencIf->tlcFillSecMem,
        (int (*)(void*,  void*, uint32_t, uint32_t)), H264_SEC_VENC_TLC_FILL_SECMEM_NAME, lib);

    //initialize
    pMtkSecVencIf->pTlcHandle = pMtkSecVencIf->tlcHandleCreate();

    return 0;
err:
    printf("%s FAILED \n", __func__);
    return -1;
}

void release_enc_tlc(MTK_VENC_TLC_IF* pMtkSecVencIf)
{
    if (pMtkSecVencIf->pMtkSecVencTlcLib)
    {
        if(pMtkSecVencIf->pTlcHandle){
            pMtkSecVencIf->tlcHandleRelease(pMtkSecVencIf->pTlcHandle);
            pMtkSecVencIf->pTlcHandle = NULL;
        }
        dlclose(pMtkSecVencIf->pMtkSecVencTlcLib);
        pMtkSecVencIf->pMtkSecVencTlcLib = NULL;
    }
}

