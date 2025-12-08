/*
 * Copyright (c) 2019 Qualcomm Technologies, Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - Qualcomm Technologies, Inc.
 * Not a contribution.
 *
 * Copyright (C) 2016 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef EVSAISCAMERA_H
#define EVSAISCAMERA_H

#include <android/hardware/automotive/evs/1.0/types.h>
#include <android/hardware/automotive/evs/1.0/IEvsCamera.h>

//new
#include <android/hardware/automotive/evs/1.1/types.h>
#include <android/hardware/automotive/evs/1.1/IEvsCamera.h>
#include <android/hardware/automotive/evs/1.1/IEvsCameraStream.h>
#include <android/hardware/automotive/evs/1.1/IEvsDisplay.h>
#include <android/hardware/camera/device/3.2/ICameraDevice.h>



#include <ui/GraphicBuffer.h>

#include <android/hardware/automotive/vehicle/2.2/IVehicle.h>
#include <android/hardware/automotive/vehicle/2.2/types.h>

#include <android-base/properties.h>

#include <thread>
#include <functional>

#include <list>
#include <atomic>
#include <thread>

//#include "video_capture.h"
#include "qcarcam.h"
#include "qcarcam_types.h"

#define MAX_AIS_CAMERAS 12
#define MIN_AIS_BUF_CNT 3
#define NOT_IN_USE 0

typedef struct
{
    void* ptr;
    int size;
}test_util_buffer_t;

struct QEventDesc {
    qcarcam_event_t event_id;
    qcarcam_event_payload_t *p_payload;

    QEventDesc(qcarcam_event_t event, qcarcam_event_payload_t *payload) {event_id = event; p_payload = payload;}
};

typedef struct QcarcamCamera {
    std::string cameraId;
    qcarcam_hndl_t qcarcam_context;
    std::mutex gEventQLock;
    std::condition_variable gCV;
    std::list<QEventDesc> sQcarcamList;
}gQcarCamClientData;

static gQcarCamClientData sQcarcamCameraArray[MAX_AIS_CAMERAS];
static std::mutex mMultiCamQLock;

using ::android::hardware::automotive::evs::V1_0::IEvsCamera;
namespace V1_0 = ::android::hardware::automotive::evs::V1_0;
using EvsResult = V1_0::EvsResult;
using BufferDesc = V1_0::BufferDesc;
using CameraDesc = V1_0::CameraDesc;

using BufferDesc_1_1       = ::android::hardware::automotive::evs::V1_1::BufferDesc;
using IEvsDisplay_1_0      = ::android::hardware::automotive::evs::V1_0::IEvsDisplay;

using android::hardware::automotive::vehicle::V2_0::IVehicle;
using android::hardware::automotive::vehicle::V2_0::IVehicleCallback;
using android::hardware::automotive::vehicle::V2_2::VehicleProperty;
using android::hardware::automotive::vehicle::V2_0::VehiclePropertyStatus;
using android::hardware::automotive::vehicle::V2_0::VehiclePropValue;
using android::hardware::automotive::vehicle::V2_0::StatusCode;

using BufferDesc_1_0 = ::android::hardware::automotive::evs::V1_0::BufferDesc;
using CameraDesc_1_0 = ::android::hardware::automotive::evs::V1_1::CameraDesc;
namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {


// From EvsEnumerator.h
class EvsEnumerator;


class EvsAISCamera : public IEvsCamera, public IVehicleCallback {
public:
    // Methods from ::android::hardware::automotive::evs::V1_0::IEvsCamera follow.
    Return<void> getCameraInfo(getCameraInfo_cb _hidl_cb)  override;
    Return <EvsResult> setMaxFramesInFlight(uint32_t bufferCount) override;
    Return <EvsResult> startVideoStream(const ::android::sp<V1_0::IEvsCameraStream>& stream) override;
    Return<void> doneWithFrame(const BufferDesc_1_0& buffer) override;
    Return<void> doneWithFrame(const BufferDesc_1_0& buffer, uint32_t dispIndex);
    Return<void> stopVideoStream() override;
    Return <int32_t> getExtendedInfo(uint32_t opaqueIdentifier) override;
    Return <EvsResult> setExtendedInfo(uint32_t opaqueIdentifier, int32_t opaqueValue) override;

    Return<void> onPropertyEvent(const hidl_vec <VehiclePropValue> & values) override;
    Return<void> onPropertySet(const VehiclePropValue & value) override;
    Return<void> onPropertySetError(StatusCode      errorCode,
                                        int32_t         propId,
                                        int32_t         /* areaId */) override;



    //NEw
    //

    Return<void>      getCameraInfo_1_1(getCameraInfo_1_1_cb _hidl_cb)  override {return Return<void>();};
    Return<void>      getPhysicalCameraInfo(const hidl_string& deviceId,
                                            getPhysicalCameraInfo_cb _hidl_cb)  override {return Return<void>();};
    Return<EvsResult> pauseVideoStream() override{return EvsResult::OK;};
    Return<EvsResult> resumeVideoStream() override{return EvsResult::OK;};
    Return<EvsResult> doneWithFrame_1_1(const hidl_vec<BufferDesc_1_1>& buffer) override{return EvsResult::OK;};
    Return<EvsResult> setMaster() override{return EvsResult::OK;};
    Return<EvsResult> forceMaster(const sp<IEvsDisplay_1_0>&) override{return EvsResult::OK;};
    Return<EvsResult> unsetMaster() override{return EvsResult::OK;};
    Return<void>      getParameterList(getParameterList_cb _hidl_cb) override {return Return<void>();};
    Return<void>      getIntParameterRange(CameraParam id,
                                           getIntParameterRange_cb _hidl_cb) override {return Return<void>();};
    Return<void>      setIntParameter(CameraParam id, int32_t value,
                                      setIntParameter_cb _hidl_cb) override {return Return<void>();};
    Return<void>      getIntParameter(CameraParam id,
                                      getIntParameter_cb _hidl_cb) override {return Return<void>();};
    Return<EvsResult> setExtendedInfo_1_1(uint32_t opaqueIdentifier,
                                          const hidl_vec<uint8_t>& opaqueValue) override{return EvsResult::OK;};
    Return<void>      getExtendedInfo_1_1(uint32_t opaqueIdentifier,
                                          getExtendedInfo_1_1_cb _hidl_cb) override {return Return<void>();};
    Return<void>      importExternalBuffers(const hidl_vec<BufferDesc_1_1>& buffers,
                                            importExternalBuffers_cb _hidl_cb) override {return Return<void>();};


    // Implementation details
    EvsAISCamera(const char *deviceName, uint32_t frameWidth, uint32_t frameHeight, uint32_t frameFormat);
    virtual ~EvsAISCamera() override;
    void forceShutdown();

    const CameraDesc& getDesc() { return mDescription; };

    void*   getBuffer(int index){ return (void *)qcarcam_mmap_buffer[index].ptr; };
    size_t  getBufferSize(int index){ return qcarcam_mmap_buffer[index].size; };

    __u32   getWidth()          { return mAisFrameWidth; };
    __u32   getHeight()         { return mAisFrameHeight; };

private:
    android::sp<IVehicle> mVHalService;
    void release_qcarcam();
    void restart();
    // These three functions are expected to be called while mAccessLock is held
    bool setAvailableFrames_Locked(unsigned bufferCount);
    unsigned increaseAvailableFrames_Locked(unsigned numToAdd);
    unsigned decreaseAvailableFrames_Locked(unsigned numToRemove);

    sp <V1_0::IEvsCameraStream> mStream = nullptr;  // The callback used to deliver each frame

    CameraDesc_1_0 mDescription = {};   // The properties of this camera
    uint32_t mFormat = 0;           // Values from android_pixel_format_t
    uint32_t mUsage  = 0;           // Values from from Gralloc.h
    uint32_t mStride = 0;           // Pixels per row (may be greater than image width)

    struct BufferRecord {
        buffer_handle_t handle;
        bool inUse;

        explicit BufferRecord(buffer_handle_t h) : handle(h), inUse(false) {};
    };

    std::vector <BufferRecord> mBuffers;    // Graphics buffers to transfer images
    unsigned mFramesAllowed;                // How many buffers are we currently using
    unsigned mFramesInUse;                  // How many buffers are currently outstanding
    unsigned mSkipFrame;
    unsigned mDumpFrameCnt;
    
    bool qcarcamstartcheck=false;

    // Synchronization necessary to deconflict the capture thread from the main service thread
    // Note that the service interface remains single threaded (ie: not reentrant)
    std::mutex mAccessLock;
    qcarcam_hndl_t mQcarcamContext;

    std::thread mCaptureThread;             // The thread we'll use to dispatch frames
    std::thread mGpioPinThread;
    std::atomic<int> mRunMode;              // Used to signal the frame loop (see RunModes below)
    // Careful changing these -- we're using bit-wise ops to manipulate these
    enum RunModes {
        STOPPED     = 0,
        RUN         = 1,
        STOPPING    = 2,
    };
    uint32_t mAisFrameHeight;
    uint32_t mAisFrameWidth;
    uint32_t mAisFrameFormat;

    void collectFrames();
    void getGpioPinValue();
    void dumpqcarcamFrame(qcarcam_frame_info_t *frame_info);
    void sendFramesToApp(qcarcam_frame_info_t *frame_info);
    void fillTargetBuffer(uint8_t* tgt, void* imgData, unsigned imgStride);
    void fillTargetBufferFromRAW12ToMonoRGB888(uint8_t* tgt, void* imgData, uint32_t width, uint32_t height);
#ifdef ENABLE_RGBA_CONVERSION
    float clamp(float v, float min, float max);
    uint32_t yuvToRgbx(const unsigned char Y, const unsigned char Uin, const unsigned char Vin);
    void fillRGBAFromUYVY(const BufferDesc& tgtBuff, uint8_t* tgt, void* imgData);
#endif
    qcarcam_color_fmt_t getHalToQcarcamFormat(uint32_t halFormat);

    static gQcarCamClientData* findEventQByHndl(const qcarcam_hndl_t qcarcam_hndl);

    sp<GraphicBuffer> *gfx_bufs;
    qcarcam_buffers_t p_buffers_output;
    test_util_buffer_t *qcarcam_mmap_buffer;
    qcarcam_frame_info_t frame_info;

    static void evs_ais_event_cb(qcarcam_hndl_t hndl, qcarcam_event_t event_id, qcarcam_event_payload_t *p_payload);
    gQcarCamClientData *pCurrentRecord;
    int getStrideMultiplayer(uint32_t mFormat);

    bool subscribeToVHal();
    bool unsubscribeToVHal();

};

} // namespace implementation
} // namespace V1_1
} // namespace evs
} // namespace automotive
} // namespace hardware
} // namespace android

#endif  // EVSAISCAMERA_H
