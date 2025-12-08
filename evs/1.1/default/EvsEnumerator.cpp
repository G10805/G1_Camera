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

#include "EvsEnumerator.h"
#include "EvsAISCamera.h"
#include <dirent.h>
#include "EvsDisplay.h"
#include <string.h>
#include <gralloc_priv.h>

#ifdef STOP_FAST_RVC
#include "FastRvcHelper.h"
#endif

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {


// NOTE:  All members values are static so that all clients operate on the same state
//        That is to say, this is effectively a singleton despite the fact that HIDL
//        constructs a new instance for each client.
std::list<EvsEnumerator::CameraRecord>   EvsEnumerator::sCameraList;
std::list<EvsEnumerator::DisplayRecord> EvsEnumerator::sDisplayList;
std::multimap<const std::string, const std::string> EvsEnumerator::dInfoMap;

EvsEnumerator::EvsEnumerator() {
    ALOGD("EvsEnumerator created");

#ifdef STOP_FAST_RVC
    FastRvcHelper rvcHelper;
    rvcHelper.checkDiagPropForRVC();
#endif
    mClientCnt = 0;
  /*  
  int ret = 0;
    ret = evsQcarcamInit();
   
    if (ret == QCARCAM_RET_OK)
    {
        ALOGD("qcarcam_initialize successfully");
        mQcarcamInitialized = true;
        ret = evsQcarcamQueryInputs();
        if (ret != QCARCAM_RET_OK)
        {
            ALOGE("evsQcarcamQueryInputs failed %d", ret);
        }
        evsQcarcamDeInit();
    }
    else
    {
        ALOGE("qcarcam_initialize failed %d", ret);
        mQcarcamInitialized = false;
    }
    */
}

EvsEnumerator::~EvsEnumerator() {
    ALOGD("EvsEnumerator being destroyed");
    std::unique_lock<std::mutex> lock(mInitStatusLock);
    if(mQcarcamInitialized) {
	ALOGE("qcarcam uninitialize");
        qcarcam_uninitialize();
        mQcarcamInitialized = false;
    }
    lock.unlock();
    if (m_pAisInputList)
        free(m_pAisInputList);
}

// Methods from ::android::hardware::automotive::evs::V1_0::IEvsEnumerator follow.
Return<void> EvsEnumerator::getCameraList(getCameraList_cb _hidl_cb)  {
    ALOGD("getCameraList");

    int ret = 0;
    if (sCameraList.size() < 1) {
        std::unique_lock<std::mutex> lock(mInitStatusLock);
        /* Try to initialize qcarcam if previous initialization has failed */
        if (false == mQcarcamInitialized)
        {
           ret = evsQcarcamInit(); 
		   if (ret != QCARCAM_RET_OK)
           {
               ALOGE("qcarcam_initialize failed %d", ret);
               //mQcarcamInitialized = false;
               lock.unlock();
               return Void();
		   }
		   else
		   {
               ALOGD("qcarcam_initialize successfully");
               mQcarcamInitialized = true;
		   }
        }
		
        ret = evsQcarcamQueryInputs();
        if (ret != QCARCAM_RET_OK)
        {
            ALOGE("evsQcarcamQueryInputs failed %d", ret);
            lock.unlock();
		    evsQcarcamDeInit();
            return Void();
        }
		
	    lock.unlock();		  
  	    evsQcarcamDeInit();
    }

    const unsigned numCameras = sCameraList.size();

    // Build up a packed array of CameraDesc for return
    hidl_vec<V1_0::CameraDesc> hidlCameras;
    hidlCameras.resize(numCameras);
    unsigned i = 0;
    for (const auto& cam : sCameraList) {
        hidlCameras[i++] = cam.desc;
    }

    // Send back the results
    ALOGD("reporting %zu cameras available", hidlCameras.size());
    _hidl_cb(hidlCameras);

    // HIDL convention says we return Void if we sent our result back via callback
    return Void();
}

Return<sp<V1_0::IEvsCamera>> EvsEnumerator::openCamera(const hidl_string& cameraId) {
    ALOGD("openCamera %s", cameraId.c_str());
    uint32_t frameWidth;
    uint32_t frameHeight;
    uint32_t frameFormat;
    int ret = 0;

    //std::unique_lock<std::mutex> lock(mInitStatusLock);
    /* Try to initialize qcarcam if previous initialization has failed */
     std::unique_lock<std::mutex> lock(mClientCntLock);
     if (0 == mClientCnt) {
        ret = evsQcarcamInit();
        if (ret == QCARCAM_RET_OK)
        {
            ALOGD("qcarcam_initialize successfully");
            mQcarcamInitialized = true;
            ret = evsQcarcamQueryInputs();
            if (ret != QCARCAM_RET_OK)
            {
                ALOGE("evsQcarcamQueryInputs failed %d", ret);
                // Uninitialize qcarcam only if its first client
                if (0 == mClientCnt)
            	evsQcarcamDeInit();
                lock.unlock();
                return nullptr;
            }
        }
        else
        {
            ALOGE("qcarcam_initialize failed %d", ret);
            mQcarcamInitialized=false;
            lock.unlock();
            return nullptr;
        }
    }
    

    // Is this a recognized camera id?
    CameraRecord *pRecord = findCameraById(cameraId);
    if (!pRecord) {
        ALOGE("Requested camera %s not found", cameraId.c_str());
        if (0 == mClientCnt)
        evsQcarcamDeInit();
        lock.unlock();
        return nullptr;
    }

#ifdef STOP_FAST_RVC
    if (isSystemBooted()) {
    FastRvcHelper rvcHelper;
    bool ret = false;
    int maxtry = 100;
    do {
        ret = rvcHelper.requestShutdown();
        maxtry--;
    } while(ret != true && maxtry > 0);
    }
#endif

    // Has this camera already been instantiated by another caller?
    sp<EvsAISCamera> pActiveCamera = pRecord->activeInstance.promote();

    if (pActiveCamera != nullptr) {
#ifdef SUPPORT_CAM_INSTANCES_WITH_MULTIPLE_CLIENT
    ALOGD("Sending the same instance");
    return pActiveCamera;
#else
        ALOGW("Killing previous camera because of new caller");
        //closeCamera(pActiveCamera);
        closeCamera_impl(pActiveCamera);
#endif
    }

    if (!m_pAisInputList) {
        ALOGE("m_pAisInputList is not initialized");
        return nullptr;
    }

    int stream_id = getQcarcamCamera(cameraId.c_str());
    for (uint32_t i = 0; i < mNumAisInputs; i++) {
        if (stream_id == m_pAisInputList[i].desc) {
            frameWidth = m_pAisInputList[i].res[0].width;
            frameHeight = m_pAisInputList[i].res[0].height;
            frameFormat = getQcarcamToHalFormat(m_pAisInputList[i].color_fmt[0]);
        }
    }

    ALOGD("frameWidth =%d, frameHeight =%d", frameWidth, frameHeight);
    // Construct a camera instance for the caller
    pActiveCamera = new EvsAISCamera(cameraId.c_str(), frameWidth, frameHeight, frameFormat);

    pRecord->activeInstance = pActiveCamera;
    if (pActiveCamera == nullptr) {
        ALOGE("Failed to allocate new EvsV4lCamera object for %s\n", cameraId.c_str());
    // Uninitialize qcarcam only if its first client
        if (0 == mClientCnt)
        evsQcarcamDeInit();
        lock.unlock();
        return nullptr;
    }
    mClientCnt++;
    lock.unlock();
    return pActiveCamera;
}

Return<void> EvsEnumerator::closeCamera(const ::android::sp<V1_0::IEvsCamera>& pCamera) {
    ALOGD("EvsEnumerator:: closeCamera");

    if (pCamera == nullptr) {
        ALOGE("Ignoring call to closeCamera with null camera ptr");
        return Void();
    }
    closeCamera_impl(pCamera);
    // Get the camera id so we can find it in our list
    std::unique_lock<std::mutex> lock(mClientCntLock);
    mClientCnt = (mClientCnt > 0)?(mClientCnt-1):0;
    // Uninitialize qcarcam only if its last client
    if (0 == mClientCnt) {
        evsQcarcamDeInit();
    }
    lock.unlock();

    return Void();
}

Return<sp<V1_0::IEvsDisplay>> EvsEnumerator::openDisplay() {
    ALOGV("openDisplay");
    evsQcarcamDeInit();
    ALOGE("in openDisplay evsQcarcamDeInit done");
    sp<V1_1::IEvsDisplay> ret_1_1 = openDisplay_v_1_1(PRIMARY_DISPLAY_ID);
    sp<V1_0::IEvsDisplay> ret_1_0 = static_cast<sp<V1_0::IEvsDisplay>>(ret_1_1.get());
    return ret_1_0;
}

Return<sp<V1_1::IEvsDisplay>> EvsEnumerator::openDisplay_v_1_1(const hidl_string& displayId) {
    ALOGD("openDisplay1_1: displayID= %s",displayId.c_str());
    int ret = 0;
    ret = evsQcarcamInit();
    ALOGE("in openDisplay_v_1_1 evsQcarcamInit done");
    if (ret == QCARCAM_RET_OK)
    {
        ALOGD("qcarcam_initialize successfully");
        mQcarcamInitialized = true;
        ret = evsQcarcamQueryInputs();
        if (ret != QCARCAM_RET_OK)
        {
            ALOGE("evsQcarcamQueryInputs failed %d", ret);
        }
        evsQcarcamDeInit();
    }
    else
    {
        ALOGE("qcarcam_initialize failed %d", ret);
        mQcarcamInitialized = false;
    }
    
    DisplayRecord *dRecord = findDisplayById(displayId);
    if (!dRecord) {
        ALOGW("Requested display %s not found, inserting", displayId.c_str());
        sDisplayList.emplace_back(displayId.c_str());
        dRecord = findDisplayById(displayId);
    }

    // If we already have a display active, then we need to shut it down so we can
    // give exclusive access to the new caller.
    sp<EvsDisplay> pActiveDisplay = dRecord->activeInstance.promote();
    if (pActiveDisplay != nullptr) {
        ALOGD("Killing previous display because of new caller: %s",dRecord->desc.displayId.c_str());
        closeDisplay(pActiveDisplay);
    }

    // Create a new display interface and return it
    pActiveDisplay = new EvsDisplay(displayId.c_str());
    dRecord->activeInstance = pActiveDisplay;
  
    if (pActiveDisplay == nullptr) {
        ALOGE("Failed to allocate new Display for %s\n", displayId.c_str());
    }

    ALOGD("Returning new EvsDisplay object %p", pActiveDisplay.get());
    return pActiveDisplay;
}

Return<void> EvsEnumerator::closeDisplay(const ::android::sp<V1_0::IEvsDisplay>& pDisplay) {
    ALOGD("EvsEnumerator::closeDisplay");

   if (pDisplay == nullptr) {
        ALOGE("Ignoring call to closeDisplay with null display ptr");
        return Void();
    }

    // Get the display id so we can find it in our list
    std::string displayId;
    pDisplay->getDisplayInfo([&displayId](V1_0::DisplayDesc desc) {
                               displayId = desc.displayId;
                           }
    );

// Find the named display
    DisplayRecord *dRecord = findDisplayById(displayId);

    // Is the display being destroyed actually the one we think is active?
    if (!dRecord) {
        ALOGE("Asked to close a device whose name isn't recognized");
    } else {
        sp<EvsDisplay> pActiveDisplay = dRecord->activeInstance.promote();

        if (pActiveDisplay == nullptr) {
            ALOGE("Somehow a display is being destroyed when the enumerator didn't know one existed");
        } else {
            // Drop the active display
            pActiveDisplay->forceShutdown();
            dRecord->activeInstance = nullptr;
        }
    }

    //Device to be removed from list dynamically
    for (auto it = sDisplayList.begin(); it != sDisplayList.end();) {
        if (it->desc.displayId == displayId) {
            ALOGD("Removing %s from sDisplayList",it->desc.displayId.c_str());
            it = sDisplayList.erase(it);
        } else {
            ++it;
        }
    } 

    return Void();
}


Return<EvsEnumerator::EvsDisplayState> EvsEnumerator::getDisplayState()  {
    ALOGV("getDisplayState");
    return getDisplayState_1_1(PRIMARY_DISPLAY_ID);
}

Return<EvsEnumerator::EvsDisplayState> EvsEnumerator::getDisplayState_1_1(const hidl_string& displayId)  {
    ALOGD("getDisplayState_1_1: displayId=%s", displayId.c_str());

    // Do we still have a display object we think should be active?
    DisplayRecord *dRecord = findDisplayById(displayId);

    // Is the display being destroyed actually the one we think is active?
    if (!dRecord) {
        ALOGE("Asked to get state of a device whose name isn't recognized");
    } else {
        sp<EvsDisplay> pActiveDisplay = dRecord->activeInstance.promote();
        if (pActiveDisplay != nullptr) return pActiveDisplay->getDisplayState();
    }
    return EvsDisplayState::NOT_OPEN;
}
void EvsEnumerator::closeCamera_impl(const ::android::sp<V1_0::IEvsCamera>& pCamera) {
    // Get the camera id so we can find it in our list
    std::string cameraId;
    pCamera->getCameraInfo([&cameraId](V1_0::CameraDesc desc) {
                               cameraId = desc.cameraId;
                           }
    );
    // Find the named camera
    CameraRecord *pRecord = findCameraById(cameraId);

    // Is the display being destroyed actually the one we think is active?
    if (!pRecord) {
        ALOGE("Asked to close a camera whose name isn't recognized");
    } else {
        sp<EvsAISCamera> pActiveCamera = pRecord->activeInstance.promote();
        if (pActiveCamera == nullptr) {
            ALOGE("Somehow a camera is being destroyed when the enumerator didn't know one existed");
        } else if (pActiveCamera != pCamera) {
            // This can happen if the camera was aggressively reopened, orphaning this previous instance
            ALOGW("Ignoring close of previously orphaned camera - why did a client steal?");
        } else {
            // Drop the active camera
            std::map<const std::string, wp<EvsDisplay>> displayMap = getDisplaysForCamera(cameraId);
            int size = displayMap.size();
            ALOGD("Size in closeCamera: %d",size);
            if(size > 0) {
                ALOGD("Don't close the active camera");
            } else {
                pActiveCamera->forceShutdown();
                pRecord->activeInstance = nullptr;
            }
        }
    }

    return;
}
EvsEnumerator::CameraRecord* EvsEnumerator::findCameraById(const std::string& cameraId) {

#ifdef DEBUG_EVS_CAM_CRASH 		
	ALOGE("%s cameraID:[%s] \n", __func__ , cameraId.c_str());
#endif
    
    // Find the named camera
    for (auto &&cam : sCameraList) {
#ifdef DEBUG_EVS_CAM_CRASH 		
		ALOGE("%s cameraID List:[%s] \n", __func__ , cam.desc.cameraId.c_str() );
#endif
        if (cam.desc.cameraId == cameraId) {
            // Found a match!
#ifdef DEBUG_EVS_CAM_CRASH		
			ALOGE("%s Match found \n", __func__ );
#endif
			return &cam;
        }
    }

    // We didn't find a match
    return nullptr;
}
EvsEnumerator::DisplayRecord* EvsEnumerator::findDisplayById(const std::string& displayId) {
    
    for (auto &&display : sDisplayList) {
        if(display.desc.displayId == displayId) {
            return &display;
        }
    }
    // We didn't find a match
    return nullptr;
}

void EvsEnumerator::removeDisplayForCamera(const std::string& displayId, const std::string& cameraId) {

    CameraRecord *pRecord = findCameraById(cameraId);
    if (!pRecord) {
        ALOGE("Requested camera %s not found", cameraId.c_str());
    } else {
        //traverse dInfoMap to find out the display to be closed
        std::multimap<const std::string, const std::string>::iterator it;
        for(it=dInfoMap.begin(); it!=dInfoMap.end();) {
            if(it->second == displayId) {
                ALOGD("Pair removed: %s ---> %s",cameraId.c_str(),displayId.c_str());
                it = dInfoMap.erase(it);
            } else {
                ++it;
            }
        }

        int count = dInfoMap.count(cameraId);
        //if there's no camera present, erase it from dInfoMap and call shutdown
        if(count <= 0) {
            sp<EvsAISCamera> pCameraInstance = pRecord->activeInstance.promote();
            if (pCameraInstance != nullptr) {
                ALOGD("removeDisplayForCamera shutdown");
                pCameraInstance->forceShutdown();
            }
            pRecord->activeInstance = nullptr;
        }
    }

#ifdef DEBUG_EVS_CAM_MAPPING
    std::multimap<const std::string, const std::string>::iterator it;
    ALOGD("dInfoMap after Removing Display:");
    for(it=dInfoMap.begin(); it!=dInfoMap.end(); ++it) {
        ALOGD("%s ---> %s",it->first.c_str(),it->second.c_str());
    }
#endif
}

sp<EvsAISCamera> EvsEnumerator::getEvsAISCameraById(const std::string& cameraId) {
    CameraRecord *pRecord = findCameraById(cameraId);
    return pRecord ? pRecord->activeInstance.promote() : nullptr;
}

void EvsEnumerator::putDisplayForCamera(const std::string& displayId, const std::string& cameraId) {
    std::multimap<const std::string, const std::string>::iterator it;

    dInfoMap.insert(std::pair<const std::string,const std::string>(cameraId,displayId));

#ifdef DEBUG_EVS_CAM_MAPPING
    ALOGD("Contents in dInfoMap:");
    for(it=dInfoMap.begin(); it!=dInfoMap.end(); ++it) {
        ALOGD("%s ---> %s",it->first.c_str(),it->second.c_str());
    }
#endif
}

std::map<const std::string, ::android::wp<EvsDisplay>> EvsEnumerator::getDisplaysForCamera(const std::string& cameraId) {

    std::multimap<const std::string, const std::string>::iterator it;
    std::map<const std::string, ::android::wp<EvsDisplay>> dInstanceMap;

#ifdef DEBUG_EVS_CAM_MAPPING
    ALOGD("Camera %s is associated with : ", cameraId.c_str());
#endif

    for(it = dInfoMap.begin(); it!=dInfoMap.end(); ++it) {
       if(it->first != cameraId) {
           continue;
       }
#ifdef DEBUG_EVS_CAM_MAPPING
        ALOGD("  --%s",it->second.c_str());
#endif
        auto displayId = it->second;
        DisplayRecord *dRecord = findDisplayById(displayId);
        if (!dRecord) {
            ALOGE("[%s] Requested display %s not found for camera[%s]", __func__, displayId.c_str(), cameraId.c_str());
            //dInstanceMap.insert(std::pair<const std::string, ::android::wp<EvsDisplay>>(NULL,nullptr));
        } else {
            dInstanceMap.insert(std::pair<const std::string, ::android::wp<EvsDisplay>>(displayId,dRecord->activeInstance));
        }
    }
    return dInstanceMap;
}

int EvsEnumerator::getQcarcamCamera(const char* cameraId) {
    if(strcmp(cameraId,"/dev/video16") == 0) {
        return 0;
    } else if(strcmp(cameraId,"/dev/video18") == 0) {
        return 2;
    } else if(strcmp(cameraId,"/dev/video17") == 0) {
        return 1;
    } else {
        return 5;
    }
}

uint32_t EvsEnumerator::getQcarcamToHalFormat(qcarcam_color_fmt_t qcarcamFormat)
{
    switch(qcarcamFormat)
    {
        case QCARCAM_FMT_UYVY_8:
        case QCARCAM_FMT_UYVY_10:
        case QCARCAM_FMT_UYVY_12:
            return HAL_PIXEL_FORMAT_CbYCrY_422_I;
        case QCARCAM_FMT_YUYV_8:
        case QCARCAM_FMT_YUYV_10:
        case QCARCAM_FMT_YUYV_12:
            return HAL_PIXEL_FORMAT_YCBCR_422_I;
        case QCARCAM_FMT_RGB_888:
            return HAL_PIXEL_FORMAT_RGB_888;
        case QCARCAM_FMT_MIPIRAW_8:
            return HAL_PIXEL_FORMAT_RAW8;
        case QCARCAM_FMT_MIPIRAW_10:
            return HAL_PIXEL_FORMAT_RAW10;
        case QCARCAM_FMT_MIPIRAW_12:
            return HAL_PIXEL_FORMAT_RAW12;
        default: ALOGE("Unsupported HAL format");
            return -1;
    }
}

int EvsEnumerator::evsQcarcamInit(void)
{
    int ret = 0;
    ALOGE("qcarcam evsQcarcamInit ");
    qcarcam_init_t qcarcam_init={};
    qcarcam_init.version = QCARCAM_VERSION;

    // Initialize qcarcam
    ret = qcarcam_initialize(&qcarcam_init);
    ALOGE("evs qcarcam_initialize return value is %d ",ret);
    return ret;
}
void EvsEnumerator::evsQcarcamDeInit(void)
{
    ALOGE("qcarcam deinit enter");
    std::unique_lock<std::mutex> lock(mInitStatusLock);
   // if (mQcarcamInitialized) {
        qcarcam_uninitialize();
        mQcarcamInitialized = false;
        ALOGE("qcarcam deinit done");
   // }
    lock.unlock();
}
int EvsEnumerator::evsQcarcamQueryInputs(void)
{
    unsigned captureCount = 0;
    /*query qcarcam*/
    char camera_name[20];
    unsigned int queryNumInputs = 0;
    int i, ret = 0;

    ret = qcarcam_query_inputs(NULL, 0, &queryNumInputs);
    if (QCARCAM_RET_OK != ret || queryNumInputs == 0)
    {
        ALOGE("Failed qcarcam_query_inputs number of inputs with ret %d", ret);
        m_pAisInputList = NULL;
    }
    else
    {
        m_pAisInputList = (qcarcam_input_t *)calloc(queryNumInputs, sizeof(*m_pAisInputList));
        if (m_pAisInputList)
        {
            ret = qcarcam_query_inputs(m_pAisInputList, queryNumInputs, &mNumAisInputs);
            if (QCARCAM_RET_OK != ret || mNumAisInputs != queryNumInputs)
            {
                ALOGE("Failed qcarcam_query_inputs with ret %d", ret);
            }
            else
            {
                ALOGE("--- QCarCam Queried Inputs ----");
                for (i = 0; i < (int)mNumAisInputs; i++)
                {
                    ALOGE("%d: input_id=%d, res=%dx%d fmt=0x%08x", i, m_pAisInputList[i].desc,
                            m_pAisInputList[i].res[0].width, m_pAisInputList[i].res[0].height,
                            m_pAisInputList[i].color_fmt[0]);
                    snprintf(camera_name, sizeof(camera_name), "%d",m_pAisInputList[i].desc);
                    if(m_pAisInputList[i].desc == 0){
                        sCameraList.emplace_back("/dev/video16");
                    } else if(m_pAisInputList[i].desc == 2) {
                        sCameraList.emplace_back("/dev/video18");
                    } else if(m_pAisInputList[i].desc == 1) {
                        sCameraList.emplace_back("/dev/video17");
                    } else {
                        sCameraList.emplace_back("/dev/video15");
                    }
                    captureCount++;
                }
            }
        }
    }
    ALOGE("Found %d qualified video capture devices found\n", captureCount);
    return ret;
}


} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
