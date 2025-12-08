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

#ifndef ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSCAMERAENUMERATOR_H
#define ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSCAMERAENUMERATOR_H

#include <android/hardware/automotive/evs/1.0/IEvsEnumerator.h>
#include <android/hardware/automotive/evs/1.0/IEvsCamera.h>

#include <list>
#include <map>

#include <android/hardware/automotive/vehicle/2.2/IVehicle.h>
#include <android/hardware/automotive/vehicle/2.0/IVehicleCallback.h>
#include <android/hardware/automotive/vehicle/2.2/types.h>
#define DTC_STATUS_LOG (2)
#define DTC_STATUS_CLEAR (1)
#define DTC_CKT_OPEN  "0xB1C2F13:2"
#define DTC_SHORT_GND "0xB1C2F11:2"
#define DTC_SHORT_BAT "0xB1C2F12:2"
#define linklock 5
#define cktopen  4
#define shortGND 3
#define shortBAT 2
#define normal   1

using android::hardware::automotive::vehicle::V2_0::IVehicle;
using android::hardware::automotive::vehicle::V2_0::IVehicleCallback;
using android::hardware::automotive::vehicle::V2_2::VehicleProperty;
using android::hardware::automotive::vehicle::V2_0::VehiclePropertyStatus;
using android::hardware::automotive::vehicle::V2_0::VehiclePropValue;
using android::hardware::automotive::vehicle::V2_0::StatusCode;
using android::hardware::automotive::vehicle::V2_0::SubscribeOptions;
using android::hardware::automotive::vehicle::V2_0::SubscribeFlags;

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

class EvsV4lCamera;    // from EvsCamera.h
class EvsDisplay;    // from EvsDisplay.h

class EvsEnumerator : public IEvsEnumerator {
public:
    typedef ::android::hardware::automotive::evs::V1_0::DisplayState EvsDisplayState;

    // Methods from ::android::hardware::automotive::evs::V1_0::IEvsEnumerator follow.
    Return<void> getCameraList(getCameraList_cb _hidl_cb)  override;
    Return<sp<V1_0::IEvsCamera>> openCamera(const hidl_string& cameraId) override;
    Return<void> closeCamera(const ::android::sp<V1_0::IEvsCamera>& carCamera)  override;
    Return<sp<V1_0::IEvsDisplay>> openDisplay() override;
    Return<void> closeDisplay(const ::android::sp<V1_0::IEvsDisplay>& display)  override;
    Return<EvsDisplayState> getDisplayState()  override;

    // Methods from ::android.hidl.base::V1_0::IBase follow.
    Return<void> debug(const hidl_handle& fd, const hidl_vec<hidl_string>& options) override;

    // Implementation details
    EvsEnumerator();
    

private:
    struct CameraRecord {
        V1_0::CameraDesc          desc;
        wp<EvsV4lCamera>    activeInstance;

        CameraRecord(const char *cameraId) : desc() { desc.cameraId = cameraId; }
    };
    struct DisplayRecord {
        V1_0::DisplayDesc       desc;
        wp<EvsDisplay>    activeInstance;

        DisplayRecord(const char *displayId) : desc() { desc.displayId = displayId; }
    };

    static std::multimap<const std::string, const std::string> dInfoMap;
    static bool qualifyCaptureDevice(const char* deviceName);
    static CameraRecord* findCameraById(const std::string& cameraId);
    static DisplayRecord* findDisplayById(const std::string& displayId);


    // NOTE:  All members values are static so that all clients operate on the same state
    //        That is to say, this is effectively a singleton despite the fact that HIDL
    //        constructs a new instance for each client.
    //        Because our server has a single thread in the thread pool, these values are
    //        never accessed concurrently despite potentially having multiple instance objects
    //        using them.
    static std::list<CameraRecord> sCameraList;
    static std::list<DisplayRecord> sDisplayList;

    // LSHAL dump
    void cmdDump(int fd, const hidl_vec<hidl_string>& options);
    void cmdHelp(int fd);
    void cmdList(int fd, const hidl_vec<hidl_string>& options);
    void cmdDumpDevice(int fd, const hidl_vec<hidl_string>& options);
     

public:
    static bool isSystemBooted();
    static bool EvsDTCLogging();
    static sp<EvsV4lCamera> getEvsCameraById(const std::string& cameraId);
    /**
     * returns EvsDisplay instance associated to given cameraId if found,
     * <nullptr> otherwise.
     */
    static std::map<const std::string, ::android::wp<EvsDisplay>> getDisplaysForCamera(const std::string& cameraId);
    static void putDisplayForCamera(const std::string& displayId, const std::string& cameraId);
    static void removeDisplayForCamera(const std::string& displayId, const std::string& cameraId);
};

} // namespace implementation
} // namespace V1_0
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android

#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_0_EVSCAMERAENUMERATOR_H
