#pragma once
#include <IVhalClient.h>
#include <iostream>
#include <algorithm>
#include <string>
#include <vector>
#include <svsInterfaceAidl/client/DiagConfigCallback.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <memory>
#include <sys/time.h>
#include <time.h>
#include <chrono>
#include <thread>

#include <aidl/android/hardware/automotive/vehicle/VehicleProperty.h>
#include <aidl/android/hardware/automotive/vehicle/SubscribeOptions.h>
#include <aidl/vendor/visteon/skylark/hardware/automotive/vehicle/VehicleProperty.h>
#include <aidl/vendor/visteon/infocore/hardware/automotive/vehicle/VehicleProperty.h>
#include <aidl/android/hardware/automotive/vehicle/BnVehicleCallback.h>
#include <aidl/vendor/visteon/skylark/hardware/automotive/configuration/ConfigProperty.h>
#include <aidl/vendor/visteon/infocore/hardware/automotive/configuration/IConfiguration.h>
#include <aidl/android/hardware/gnss/BnGnssCallback.h>
#include <android/hardware/gnss/BnGnssCallback.h>
#include "GnssCallbackEventQueue.h"
#include <utility>
#include <aidl/android/hardware/gnss/IGnss.h>
#include <aidl/android/hardware/gnss/IGnssMeasurementInterface.h>
#include <aidl/android/hardware/gnss/GnssLocation.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

#define TAG "DVR_METADATA"
#define ALOG(level, tag, ...) __android_log_print(level, tag, __VA_ARGS__)

//#define DEBUG_ON

using namespace aidl::android::hardware::automotive::vehicle;
using namespace aidl::vendor::visteon::skylark::hardware::automotive::vehicle;
using namespace aidl::vendor::visteon::infocore::hardware::automotive::vehicle;
using namespace android::frameworks::automotive::vhal;
using namespace android::hardware::automotive::vehicle;
using namespace aidl::android::hardware::gnss;
using ::aidl::vendor::visteon::infocore::hardware::automotive::configuration::IConfiguration;
using ::ndk::ScopedAStatus;
using ::aidl::android::hardware::gnss::IGnss;
using ::aidl::android::hardware::gnss::BnGnssCallback;
using ::aidl::android::hardware::gnss::GnssLocation;

static double latitude =0.0;
static double longitude =0.0;

class DVRMetaDataClient; // forward

class ConfigVHALCallback : public IDiagConfigCallbackClient{
    private:
    std::shared_ptr<DVRMetaDataClient> mConfigClientPtr;
    virtual void onGetValues(const ::aidl::android::hardware::automotive::vehicle::GetValueResults& results) override
    {
      (void)results; 
      std::vector<GetValueResult> list = results.payloads;
      for(std::vector<GetValueResult>::size_type i=0; i<list.size(); i++){
          if(list[i].prop.has_value() && ((list[i].prop.value().value.int32Values.size() != 0) || (list[i].prop.value().value.stringValue.size() != 0))){
            processConfigData(list[i].prop.value());
#ifdef DEBUG_ON
            ALOG(ANDROID_LOG_INFO, TAG,"onGetValues");
#endif
          }
      }
    }
    virtual void onSetValues(const aidl::android::hardware::automotive::vehicle::SetValueResults& results) override
    {
      (void)results; 
#ifdef DEBUG_ON
      ALOG(ANDROID_LOG_INFO, TAG,"svs_service onSetValues");
#endif
    }

    virtual void onPropertyEvent(const aidl::android::hardware::automotive::vehicle::VehiclePropValues& values) override
    {
      std::vector<VehiclePropValue> list = values.payloads;
      for(size_t i=0;i<list.size();i++){
          if(list[i].value.int32Values.size() != 0){
#ifdef DEBUG_ON
              ALOG(ANDROID_LOG_INFO, TAG,"onPropertyEvent");
#endif
              processConfigData(list[i]);
          }
      }
    }

    virtual void onPropertySetError(const aidl::android::hardware::automotive::vehicle::VehiclePropErrors& errors) override
    {
      (void)errors; 
#ifdef DEBUG_ON
      ALOG(ANDROID_LOG_INFO, TAG,"svs_service onPropertySetError");
#endif
    }

    public:
    ConfigVHALCallback()=default;
    ConfigVHALCallback(std::shared_ptr<DVRMetaDataClient> client) :
    mConfigClientPtr(client) {};

    ~ConfigVHALCallback() = default;
    void processConfigData(VehiclePropValue propValue);
    };
    
    class VHALCallback : public ISubscriptionCallback{
    private:
    DVRMetaDataClient* mClient;

    void onPropertySetError(const std::vector<HalPropError>& errors) override {
#ifdef DEBUG_ON
    	ALOG(ANDROID_LOG_INFO, TAG,"onErrorEvent called: Property ID: 0x",errors[0].propId);
#endif
    }
    void onPropertyEvent(const std::vector<std::unique_ptr<IHalPropValue>>& values) override; 

    public:
    VHALCallback(DVRMetaDataClient* client) : mClient(client){
    };

    virtual ~VHALCallback() = default;
};

class GnssCallbackClient : public BnGnssCallback {
public:
    GnssCallbackClient(std::condition_variable& cv, std::mutex& mtx,
                    std::atomic<bool>& got_fix, double& lat, double& lon)
        : cv_(cv), mtx_(mtx), got_fix_(got_fix), lat_(lat), lon_(lon) {}

    ScopedAStatus gnssLocationCb(const GnssLocation& location) override {
        lat_ = static_cast<double>(location.latitudeDegrees);
        lon_ = static_cast<double>(location.longitudeDegrees);
	latitude = lat_;
	longitude = lon_;
#ifdef DEBUG_ON
	ALOG(ANDROID_LOG_INFO, TAG,"lat=%.8f lon=%.8f ......",lat_, lon_);
#endif
        {
            std::lock_guard<std::mutex> lk(mtx_);
            got_fix_.store(true);
        }
        cv_.notify_all();
        return ScopedAStatus::ok();
    }
    ScopedAStatus gnssSetCapabilitiesCb(const int32_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssStatusCb(const GnssStatusValue) override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssSvStatusCb(const std::vector<GnssSvInfo>&) override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssNmeaCb(const int64_t, const std::string&) override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssAcquireWakelockCb() override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssReleaseWakelockCb() override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssSetSystemInfoCb(const GnssSystemInfo&) override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssRequestTimeCb() override { return ScopedAStatus::ok(); }
    ScopedAStatus gnssRequestLocationCb(const bool, const bool) override { return ScopedAStatus::ok(); }

private:
    std::condition_variable& cv_;
    std::mutex& mtx_;
    std::atomic<bool>& got_fix_;
    double& lat_;
    double& lon_;
};

class DVRMetaDataClient {
public:
    DVRMetaDataClient();
    void subscribeToVHAL();
    void subscribeVINConfigProperties();
    std::string getMetaData();
    bool getConfigPropertyValue(GetValueRequests& requests);
    static int gear;
    static int vin;
    static float speed;
    std::shared_ptr<IConfiguration> mConfigService;
    std::shared_ptr<ConfigVHALCallback> mConfigVHALCallback;
    std::shared_ptr<DiagConfigCallback>     mDiagCallback;
    std::shared_ptr<aidl::android::hardware::gnss::IGnss> mGnssService;
    std::vector<SubscribeOptions> mSubOptions;
    std::shared_ptr<IVhalClient> mVhalClient;
    std::shared_ptr<VHALCallback> mVhalCallback;
    std::unique_ptr<ISubscriptionClient> mCallbackClient;
};

