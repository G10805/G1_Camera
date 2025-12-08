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

#include <android/hardware/automotive/evs/1.1/IEvsEnumerator.h>
#include <android/hardware/automotive/evs/1.0/IEvsCamera.h>

#include <list>
#include <map>
#include <string.h>

#include "qcarcam.h"

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {

class EvsAISCamera;    // from EvsAISCamera.h
class EvsDisplay;      // from EvsDisplay.h
using IEvsCamera_1_1 = ::android::hardware::automotive::evs::V1_1::IEvsCamera;
using IEvsDisplay_1_1  = ::android::hardware::automotive::evs::V1_1::IEvsDisplay;
using ::android::hardware::camera::device::V3_2::Stream;
class EvsEnumerator : public IEvsEnumerator {
public:
    typedef ::android::hardware::automotive::evs::V1_0::DisplayState EvsDisplayState;

    // Methods from ::android::hardware::automotive::evs::V1_0::IEvsEnumerator follow.
    Return<void> getCameraList(getCameraList_cb _hidl_cb)  override;
    Return<sp<V1_0::IEvsCamera>> openCamera(const hidl_string& cameraId) override;
    Return<void> closeCamera(const ::android::sp<V1_0::IEvsCamera>& carCamera)  override;
    Return<sp<V1_0::IEvsDisplay>> openDisplay() override;
    Return<sp<V1_1::IEvsDisplay>> openDisplay_v_1_1(const hidl_string& displayId) override;
    Return<void> closeDisplay(const ::android::sp<V1_0::IEvsDisplay>& display)  override;
    Return<EvsDisplayState> getDisplayState()  override;
    Return<EvsDisplayState> getDisplayState_1_1(const hidl_string& displayId)  override;

    //Adding extra from Android 11

    Return<void> getCameraList_1_1(getCameraList_1_1_cb _hidl_cb)  override {return Return<void>();} 
    Return<bool> isHardware() override { return true; }
    Return<void>                getDisplayIdList(getDisplayIdList_cb _list_cb) override {return Return<void>();};
    Return<void> getUltrasonicsArrayList(getUltrasonicsArrayList_cb _hidl_cb) override {return Return<void>();};
    Return<sp<IEvsUltrasonicsArray>> openUltrasonicsArray(
            const hidl_string& ultrasonicsArrayId) override {return sp<IEvsUltrasonicsArray>();};
    Return<void> closeUltrasonicsArray(
            const ::android::sp<IEvsUltrasonicsArray>& evsUltrasonicsArray) override {return Return<void>();};
    Return<sp<IEvsCamera_1_1>>  openCamera_1_1(const hidl_string& cameraId,const Stream& streamCfg) override {return nullptr;};
    Return<sp<IEvsDisplay_1_1>> openDisplay_1_1(uint8_t port) override {return nullptr;};

    // Implementation details
    EvsEnumerator();
    virtual ~EvsEnumerator() override;

private:
    struct CameraRecord {
        V1_0::CameraDesc          desc;
        wp<EvsAISCamera>    activeInstance;
        CameraRecord(const char *cameraId) : desc() { desc.cameraId = cameraId; }
    };
    struct DisplayRecord {
        V1_0::DisplayDesc       desc;
        wp<EvsDisplay>    activeInstance;

        DisplayRecord(const char *displayId) : desc() { desc.displayId = displayId; }
    };

    uint32_t getQcarcamToHalFormat(qcarcam_color_fmt_t qcarcamFormat);
    int evsQcarcamInit(void);
    void evsQcarcamDeInit(void);
    int evsQcarcamQueryInputs(void);
    bool mQcarcamInitialized;
    uint32_t mNumAisInputs;
    qcarcam_input_t *m_pAisInputList;
    std::mutex mInitStatusLock;
    std::mutex mClientCntLock;
    uint32_t mClientCnt;

    static std::multimap<const std::string, const std::string> dInfoMap;
    static CameraRecord* findCameraById(const std::string& cameraId);
    static DisplayRecord* findDisplayById(const std::string& displayId);
    void closeCamera_impl(const sp<V1_0::IEvsCamera>& pCamera);

    // NOTE:  All members values are static so that all clients operate on the same state
    //        That is to say, this is effectively a singleton despite the fact that HIDL
    //        constructs a new instance for each client.
    //        Because our server has a single thread in the thread pool, these values are
    //        never accessed concurrently despite potentially having multiple instance objects
    //        using them.
    static std::list<CameraRecord> sCameraList;
    static std::list<DisplayRecord> sDisplayList;
public:
    static int getQcarcamCamera(const char* cameraId);
    static sp<EvsAISCamera> getEvsAISCameraById(const std::string& cameraId);
    /**
     * returns EvsDisplay instance associated to given cameraId if found,
     * <nullptr> otherwise.
     */
    static std::map<const std::string, ::android::wp<EvsDisplay>> getDisplaysForCamera(const std::string& cameraId);
    static void putDisplayForCamera(const std::string& displayId, const std::string& cameraId);
    static void removeDisplayForCamera(const std::string& displayId, const std::string& cameraId);
};

} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android

#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_1_EVSCAMERAENUMERATOR_H
