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

#include <cutils/properties.h>
#include "EvsEnumerator.h"
#include "EvsV4lCamera.h"
#include <dirent.h>
#include "EvsDisplay.h"
#include <string.h>

#include <android-base/chrono_utils.h>
#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <android-base/stringprintf.h>
#include <log/log_dtc.h>

#ifdef STOP_FAST_RVC
#include "FastRvcHelper.h"
#endif

namespace {

    const char* kSingleIndent = "\t";
    const char* kDumpOptionAll = "all";
    const char* kDumpDeviceCamera = "camera";
    const char* kDumpDeviceDisplay = "display";

    const char* kDumpCameraCommandCurrent = "--current";

    const int kDumpCameraMinNumArgs = 4;
    const int kOptionDumpDeviceTypeIndex = 1;
    const int kOptionDumpCameraTypeIndex = 2;
    const int kOptionDumpCameraCommandIndex = 3;

}


namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

using ::android::base::EqualsIgnoreCase;
using ::android::base::StringAppendF;
using ::android::base::StringPrintf;
using ::android::base::WriteStringToFd;


// NOTE:  All members values are static so that all clients operate on the same state
//        That is to say, this is effectively a singleton despite the fact that HIDL
//        constructs a new instance for each client.
std::list<EvsEnumerator::CameraRecord>   EvsEnumerator::sCameraList;
std::list<EvsEnumerator::DisplayRecord> EvsEnumerator::sDisplayList;
std::multimap<const std::string, const std::string> EvsEnumerator::dInfoMap;

EvsEnumerator::EvsEnumerator() {
    ALOGD("EvsEnumerator created");
     EvsDTCLogging();
    unsigned videoCount   = 0;
    unsigned captureCount = 0;

    // For every video* entry in the dev folder, see if it reports suitable capabilities
    // WARNING:  Depending on the driver implementations this could be slow, especially if
    //           there are timeouts or round trips to hardware required to collect the needed
    //           information.  Platform implementers should consider hard coding this list of
    //           known good devices to speed up the startup time of their EVS implementation.
    //           For example, this code might be replaced with nothing more than:
    //                   sCameraList.emplace_back("/dev/video0");
    //                   sCameraList.emplace_back("/dev/video1");
    ALOGI("Starting dev/video* enumeration");
    DIR* dir = opendir("/dev");
    if (!dir) {
        LOG_FATAL("Failed to open /dev folder\n");
    }

#ifdef STOP_FAST_RVC
    FastRvcHelper rvcHelper;
    rvcHelper.checkDiagPropForRVC();
#endif

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // We're only looking for entries starting with 'video'
        if (strncmp(entry->d_name, "video", 5) == 0) {
            std::string deviceName("/dev/");
            deviceName += entry->d_name;
            videoCount++;
            if (qualifyCaptureDevice(deviceName.c_str())) {
                sCameraList.emplace_back(deviceName.c_str());
                ALOGI("Found %s qualified video capture device", deviceName.c_str());
                captureCount++;
            }
        }
    }
      
    
    ALOGI("Found %d qualified video capture devices of %d checked\n", captureCount, videoCount);
     closedir(dir);
}

bool EvsEnumerator::EvsDTCLogging(){
   std::string dtc_hw_fault = "";
   android::sp<IVehicle> mVHalService;
   mVHalService = IVehicle::getService();
    ALOGD("EvsDTCLogging logging fault DTC and setting vhal prop->VHAL_RVC_DTCUPDATE");
char file_path[256] = "/sys/module/max96701/parameters/max9288_lflt_int_count";
    int fault_value=0;
    FILE *fd = NULL;
 
    if ((fd = fopen(file_path, "r")) != NULL) {
	  if ( fscanf(fd, "%d", &fault_value) != 0) {
		ALOGE("failed to read the fault value from the file");
                }  
      fclose(fd);
    }else{
     ALOGE( "EvsDTCLogging can't open the DTC filepath");
    } 
     
   VehiclePropValue reqPropVal{};
    reqPropVal.prop = (int32_t) VehicleProperty::VHAL_RVC_DTCUPDATE;
    switch(fault_value){
     case normal:
	   reqPropVal.value.int32Values  = hidl_vec<int32_t> {1};
	   reqPropVal.status = VehiclePropertyStatus::AVAILABLE;
       mVHalService->set(reqPropVal);
     ALOGD("EvsDTCLogging No fault in RVC %d",fault_value);
     break;
     case cktopen:
	   reqPropVal.value.int32Values  = hidl_vec<int32_t> {4};
	   reqPropVal.status = VehiclePropertyStatus::AVAILABLE;
       mVHalService->set(reqPropVal);
     ALOGD("EvsDTCLogging cktopen fault in RVC %d",fault_value);
     dtc_hw_fault = DTC_CKT_OPEN;
     DTCLOGE("%s ", dtc_hw_fault.c_str());
     break;
     case shortGND:
	   reqPropVal.value.int32Values  = hidl_vec<int32_t> {3};
	   reqPropVal.status = VehiclePropertyStatus::AVAILABLE;
       mVHalService->set(reqPropVal);
     ALOGD("EvsDTCLogging shortGND fault in RVC %d",fault_value);
     dtc_hw_fault = DTC_SHORT_GND;
     DTCLOGE("%s ", dtc_hw_fault.c_str());
     break;
     case shortBAT:
	   reqPropVal.value.int32Values  = hidl_vec<int32_t> {2};
	   reqPropVal.status = VehiclePropertyStatus::AVAILABLE;
       mVHalService->set(reqPropVal);
     ALOGD("EvsDTCLogging shortBAT fault in RVC %d",fault_value);
     dtc_hw_fault = DTC_SHORT_BAT;
     DTCLOGE("%s ", dtc_hw_fault.c_str());
     break;
     case linklock:
	   reqPropVal.value.int32Values  = hidl_vec<int32_t> {5};
	   reqPropVal.status = VehiclePropertyStatus::AVAILABLE;
     mVHalService->set(reqPropVal);
     ALOGD("EvsDTCLogging linklock fault in RVC %d",fault_value);
     break;
     default:
      break;
   }
   return true;

}
// Methods from ::android::hardware::automotive::evs::V1_0::IEvsEnumerator follow.
Return<void> EvsEnumerator::getCameraList(getCameraList_cb _hidl_cb)  {
    ALOGD("getCameraList");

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

    // Is this a recognized camera id?
    CameraRecord *pRecord = findCameraById(cameraId);
    if (!pRecord) {
        ALOGE("Requested camera %s not found", cameraId.c_str());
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
    sp<EvsV4lCamera> pActiveCamera = pRecord->activeInstance.promote();
    if (pActiveCamera != nullptr) {
#ifdef SUPPORT_CAM_INSTANCES_WITH_MULTIPLE_CLIENT
        ALOGD("Sending the same instance");
        return pActiveCamera;
#else
     ALOGD("Killing previous camera because of new caller");
     closeCamera(pActiveCamera);
#endif
    }

    // Construct a camera instance for the caller
    pActiveCamera = new EvsV4lCamera(cameraId.c_str());
    pRecord->activeInstance = pActiveCamera;
    if (pActiveCamera == nullptr) {
        ALOGE("Failed to allocate new EvsV4lCamera object for %s\n", cameraId.c_str());
    }

    return pActiveCamera;
}

Return<void> EvsEnumerator::closeCamera(const ::android::sp<V1_0::IEvsCamera>& pCamera) {
    ALOGV("closeCamera");

    if (pCamera == nullptr) {
        ALOGE("Ignoring call to closeCamera with null camera ptr");
        return Void();
    }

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
        sp<EvsV4lCamera> pActiveCamera = pRecord->activeInstance.promote();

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

    return Void();
}

Return<sp<V1_0::IEvsDisplay>> EvsEnumerator::openDisplay() {
    ALOGV("openDisplay");
    EvsDTCLogging();
    const hidl_string displayId = PRIMARY_DISPLAY_ID;

    ALOGD("openDisplay1_1: displayID= %s",displayId.c_str());
    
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
    ALOGD("closeDisplay");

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
    const hidl_string displayId = PRIMARY_DISPLAY_ID;
    ALOGV("getDisplayState_1_1: displayId=%s", displayId.c_str());

    // Do we still have a display object we think should be active?
    DisplayRecord *dRecord = findDisplayById(displayId);

    // Is the display being destroyed actually the one we think is active?
    if (!dRecord) {
        ALOGE("Asked to get state of a device whose name isn't recognized");
        sp<V1_0::IEvsDisplay> display = openDisplay();
        EvsEnumerator::EvsDisplayState state = display->getDisplayState();
        closeDisplay(display);
        return state;
    } else {
        sp<EvsDisplay> pActiveDisplay = dRecord->activeInstance.promote();
        if (pActiveDisplay != nullptr) return pActiveDisplay->getDisplayState();
    }
    return EvsDisplayState::NOT_OPEN;
}


bool EvsEnumerator::qualifyCaptureDevice(const char* deviceName) {
    class FileHandleWrapper {
    public:
        FileHandleWrapper(int fd)   { mFd = fd; }
        ~FileHandleWrapper()        { if (mFd > 0) close(mFd); }
        operator int() const        { return mFd; }
    private:
        int mFd = -1;
    };


    FileHandleWrapper fd = open(deviceName, O_RDWR, 0);
    if (fd < 0) {
        return false;
    }

    v4l2_capability caps;
    int result = ioctl(fd, VIDIOC_QUERYCAP, &caps);
    if (result  < 0) {
        return false;
    }
    if ((caps.capabilities & V4L2_CAP_STREAMING) == 0) {
        return false;
    }
    if (((caps.capabilities & V4L2_CAP_VIDEO_CAPTURE) == 0) &&
        ((caps.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) == 0)) {
        return false;
    }

    // Enumerate the available capture formats (if any)
    for (int type = 0; type < 2; ++type) {
        v4l2_fmtdesc formatDescription;
        formatDescription.type = (type == 0 ? V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE : V4L2_BUF_TYPE_VIDEO_CAPTURE);

        ALOGW("Checking %s format on %s", (formatDescription.type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) ? "CAPTURE_MPLANE" : "CAPTURE", deviceName);
        for (int i=0; true; i++) {
            formatDescription.index = i;
            if (ioctl(fd, VIDIOC_ENUM_FMT, &formatDescription) == 0) {
                switch (formatDescription.pixelformat)
                {
                    case V4L2_PIX_FMT_UYVY:     return true;
                    case V4L2_PIX_FMT_YUYV:     return true;
                    case V4L2_PIX_FMT_NV21:     return true;
                    case V4L2_PIX_FMT_NV16:     return true;
                    case V4L2_PIX_FMT_YVU420:   return true;
                    case V4L2_PIX_FMT_RGB32:    return true;
#ifdef V4L2_PIX_FMT_ARGB32  // introduced with kernel v3.17
                    case V4L2_PIX_FMT_ARGB32:   return true;
                    case V4L2_PIX_FMT_XRGB32:   return true;
#endif // V4L2_PIX_FMT_ARGB32
                    default:                    break;
                }
            } else {
                // No more formats available
                break;
            }
        }
    }

    // If we get here, we didn't find a usable output format
    return false;
}


EvsEnumerator::CameraRecord* EvsEnumerator::findCameraById(const std::string& cameraId) {
    // Find the named camera
    for (auto &&cam : sCameraList) {
        if (cam.desc.cameraId == cameraId) {
            // Found a match!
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
            sp<EvsV4lCamera> pCameraInstance = pRecord->activeInstance.promote();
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

sp<EvsV4lCamera> EvsEnumerator::getEvsCameraById(const std::string& cameraId) {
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

    for(it = dInfoMap.find(cameraId); it!=dInfoMap.end(); ++it) {
#ifdef DEBUG_EVS_CAM_MAPPING
        ALOGD("  --%s",it->second.c_str());
#endif
        auto displayId = it->second;
        DisplayRecord *dRecord = findDisplayById(displayId);
        if (!dRecord) {
            ALOGE("[%s] Requested display %s not found for camera[%s]", __func__, displayId.c_str(), cameraId.c_str());
//            dInstanceMap.insert(std::pair<const std::string, ::android::wp<EvsDisplay>>(NULL,nullptr));
        } else {
            dInstanceMap.insert(std::pair<const std::string, ::android::wp<EvsDisplay>>(displayId,dRecord->activeInstance));
        }
    }
    return dInstanceMap;
}

bool EvsEnumerator::isSystemBooted() {
    //char propValueStr[PROPERTY_VALUE_MAX];
    char propValueStr[PROPERTY_VALUE_MAX] = "";
   
    property_get("vendor.sys.intent.BOOT_COMPLETED", propValueStr, "");
    return atoi(propValueStr) == 1;
}

Return<void> EvsEnumerator::debug(const hidl_handle& fd,
                               const hidl_vec<hidl_string>& options) {
    if (fd.getNativeHandle() != nullptr && fd->numFds > 0) {
        cmdDump(fd->data[0], options);
    } else {
        ALOGE("Given file descriptor is not valid.");
    }

    return {};
}


void EvsEnumerator::cmdDump(int fd, const hidl_vec<hidl_string>& options) {
    if (options.size() == 0) {
        WriteStringToFd("No option is given.\n", fd);
        cmdHelp(fd);
        return;
    }

    const std::string option = options[0];
    if (EqualsIgnoreCase(option, "--help")) {
        cmdHelp(fd);
    } else if (EqualsIgnoreCase(option, "--list")) {
        cmdList(fd, options);
    } else if (EqualsIgnoreCase(option, "--dump")) {
        cmdDumpDevice(fd, options);
    } else {
        WriteStringToFd(StringPrintf("Invalid option: %s\n", option.c_str()),
                        fd);
    }
}


void EvsEnumerator::cmdHelp(int fd) {
    WriteStringToFd("--help: shows this help.\n"
                    "--list [all|camera|display]: lists camera or display devices or both "
                    "available to EVS manager.\n"
                    "--dump camera [all|device_id] --[current|collected|custom] [args]\n"
                    "\tcurrent: shows the current status\n"
                    "\tcollected: shows 10 most recent periodically collected camera usage "
                    "statistics\n"
                    "\tcustom: starts/stops collecting the camera usage statistics\n"
                    "\t\tstart [interval] [duration]: starts collecting usage statistics "
                    "at every [interval] during [duration].  Interval and duration are in "
                    "milliseconds.\n"
                    "\t\tstop: stops collecting usage statistics and shows collected records.\n"
                    "--dump display [all|device_id] --[current|collected|custom]\n"
                    "\tcurrent: shows the current status\n"
                    "--dump all: dumps everything it can\n", fd);
}


void EvsEnumerator::cmdList(int fd, const hidl_vec<hidl_string>& options) {
    bool listCameras = true;
    bool listDisplays = true;
    if (options.size() > 1) {
        const std::string option = options[1];
        const bool listAll = EqualsIgnoreCase(option, kDumpOptionAll);
        listCameras = listAll || EqualsIgnoreCase(option, kDumpDeviceCamera);
        listDisplays = listAll || EqualsIgnoreCase(option, kDumpDeviceDisplay);
        if (!listCameras && !listDisplays) {
            WriteStringToFd(StringPrintf("Unrecognized option, %s, is ignored.\n",
                                         option.c_str()),
                            fd);

            // Nothing to show, return
            return;
        }
    }

    std::string buffer;
    if (listCameras) {
        StringAppendF(&buffer,"Camera devices available to EVS service:\n");
        if (sCameraList.size() < 1) {
            // Camera devices may not be enumerated yet.
            LOG(WARNING) << "No camera device is available to EVS.";
        }

        for (const auto& cam : sCameraList) {
            StringAppendF(&buffer, "%s%s\n", kSingleIndent, cam.desc.cameraId.c_str());
        }

        StringAppendF(&buffer, "%sCamera devices currently in use:\n", kSingleIndent);
        for (const auto& cam : sCameraList) {
            CameraRecord *pRecord = findCameraById(cam.desc.cameraId);
            if (!pRecord) continue;
            // Has this camera already been instantiated by another caller?
            sp<EvsV4lCamera> pActiveCamera = pRecord->activeInstance.promote();
            if (pActiveCamera != nullptr) {
                StringAppendF(&buffer, "%s%s\n", kSingleIndent, pActiveCamera->getDesc().cameraId.c_str());
            }
        }
        StringAppendF(&buffer, "\n");
    }

    if (listDisplays) {
        StringAppendF(&buffer,"Display devices available to EVS service:\n");
        if (sDisplayList.size() < 1) {
            LOG(WARNING) << "No display device is available to EVS.";
        }

        for (auto &&display : sDisplayList) {
            StringAppendF(&buffer, "%s%s\n", kSingleIndent, display.desc.displayId.c_str());
        }

        StringAppendF(&buffer, "%sDisplay devices currently in use:\n", kSingleIndent);
        for (auto &&display : sDisplayList) {
            DisplayRecord *dRecord = findDisplayById(display.desc.displayId);
            if (!dRecord) continue;

            sp<EvsDisplay> pActiveDisplay = dRecord->activeInstance.promote();
            if (pActiveDisplay != nullptr) {
                StringAppendF(&buffer, "%s%s\n", kSingleIndent, display.desc.displayId.c_str());
            }
        }
        StringAppendF(&buffer, "\n");
    }

    WriteStringToFd(buffer, fd);
}

void EvsEnumerator::cmdDumpDevice(int fd, const hidl_vec<hidl_string>& options) {
    // Dumps both cameras and displays if the target device type is not given
    bool dumpCameras = false;
    bool dumpDisplays = false;
    const auto numOptions = options.size();
    if (numOptions > kOptionDumpDeviceTypeIndex) {
        const std::string target = options[kOptionDumpDeviceTypeIndex];
        const bool listAll = EqualsIgnoreCase(target, kDumpOptionAll);
        dumpCameras = listAll || EqualsIgnoreCase(target, kDumpDeviceCamera);
        dumpDisplays = listAll || EqualsIgnoreCase(target, kDumpDeviceDisplay);
        if (!dumpCameras && !dumpDisplays) {
            WriteStringToFd(StringPrintf("Unrecognized option, %s, is ignored.\n",
                                         target.c_str()),
                            fd);
            cmdHelp(fd);
            return;
        }
    } else {
        WriteStringToFd(StringPrintf("Necessary arguments are missing.  "
                                     "Please check the usages:\n"),
                        fd);
        cmdHelp(fd);
        return;
    }

    if (dumpCameras) {
        // --dump camera [all|device_id] --[current|collected|custom] [args]
        if (numOptions < kDumpCameraMinNumArgs) {
            WriteStringToFd(StringPrintf("Necessary arguments are missing.  "
                                         "Please check the usages:\n"),
                            fd);
            cmdHelp(fd);
            return;
        }

        const std::string deviceId = options[kOptionDumpCameraTypeIndex];
        CameraRecord *pRecord = findCameraById(deviceId);
        const bool dumpAllCameras = EqualsIgnoreCase(deviceId,
                                                     kDumpOptionAll);
        if (!dumpAllCameras && pRecord == nullptr) {
            // Unknown camera identifier
            WriteStringToFd(StringPrintf("Given camera ID %s is unknown or not active.\n",
                                         deviceId.c_str()),
                            fd);
            return;
        }

        const std::string command = options[kOptionDumpCameraCommandIndex];
        std::string cameraInfo;
        if (EqualsIgnoreCase(command, kDumpCameraCommandCurrent)) {
            // Active stream configuration from each active HalCamera objects
            if (!dumpAllCameras) {
                // Has this camera already been instantiated by another caller?
                sp<EvsV4lCamera> pActiveCamera = pRecord->activeInstance.promote();
                if (pActiveCamera != nullptr) {
                    StringAppendF(&cameraInfo, "HalCamera: %s\n%s",
                                               deviceId.c_str(),
                                               pActiveCamera->toString(kSingleIndent).c_str());
                } else {
                    StringAppendF(&cameraInfo, "HalCamera: Object not found for %s\n",
                                               deviceId.c_str());
                }
            } else {
                StringAppendF(&cameraInfo, "HalCamera: dumping all\n");
                for (auto &&cam : sCameraList) {
                    sp<EvsV4lCamera> pActiveCamera = cam.activeInstance.promote();
                    if (pActiveCamera != nullptr) {
                        StringAppendF(&cameraInfo, "HalCamera: %s\n%s",
                                               cam.desc.cameraId.c_str(),
                                               pActiveCamera->toString(kSingleIndent).c_str());
                    } else {
                        StringAppendF(&cameraInfo, "HalCamera: Object not found for %s\n",
                                cam.desc.cameraId.c_str());
                    }
                }
            }
        } else {
            WriteStringToFd(StringPrintf("Unknown command: %s\n"
                                         "Please check the usages:\n", command.c_str()),
                            fd);
            cmdHelp(fd);
            return;
        }

        // Outputs the report
        WriteStringToFd(cameraInfo, fd);
    }

    if (dumpDisplays) {
        std::string displayInfo;
        StringAppendF(&displayInfo, "HalDisplay: dumping all\n");
        for (auto &&display : sDisplayList) {
            sp<EvsDisplay> pActiveDisplay = display.activeInstance.promote();
            if (pActiveDisplay != nullptr) {
                StringAppendF(&displayInfo, "HalDisplay: %s\n%s",
                                    display.desc.displayId.c_str(),
                                    pActiveDisplay->toString(kSingleIndent).c_str());
            } else {
                StringAppendF(&displayInfo, "HalDisplay: Object not found for %s\n",
                        display.desc.displayId.c_str());
            }
        }
        WriteStringToFd(displayInfo, fd);
    }
}

} // namespace implementation
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android
