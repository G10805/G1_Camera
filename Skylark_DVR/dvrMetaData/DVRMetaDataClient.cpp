#pragma once
#include "DVRMetaDataClient.hpp"

using ::aidl::vendor::visteon::skylark::hardware::automotive::configuration::ConfigProperty;
using namespace aidl::vendor::visteon::skylark::hardware::automotive::vehicle;
using namespace android::hardware::automotive::vehicle;
using ::ndk::ScopedAStatus;
using namespace aidl::android::hardware::gnss;

int DVRMetaDataClient::gear = 0;
int DVRMetaDataClient::vin = 0;
float DVRMetaDataClient::speed = 0.0;
std::condition_variable cv;
std::mutex mtx;
std::atomic<bool> got_fix{false};
double lat = 0.0, lon = 0.0;

void VHALCallback::onPropertyEvent(const std::vector<std::unique_ptr<IHalPropValue>>& values) {

        for (const auto& value : values) {
#ifdef DEBUG_ON
        ALOG(ANDROID_LOG_INFO, TAG, "  Property ID: 0x", value->getPropId());
#endif
        }

        for (const auto& value : values) {
        if (value->getPropId() == toInt(aidl::vendor::visteon::skylark::hardware::automotive::vehicle::VehicleProperty::GEAR_SELECTION)) {
        const auto& intVals = value->getInt32Values();

        if (!intVals.empty()) {
#ifdef DEBUG_ON
        ALOG(ANDROID_LOG_INFO, TAG,"[VHAL] Gear Selection:%d",intVals[0]);
#endif
        DVRMetaDataClient::gear = intVals[0];
        }
        }
        if (value->getPropId() == toInt(aidl::vendor::visteon::skylark::hardware::automotive::vehicle::VehicleProperty::IPC1__VEHSPDIC_RX_V)) 
        {
        const auto& intVals = value->getFloatValues();                                                                                                              if (!intVals.empty()) {                                                                                                                                     DVRMetaDataClient::speed = (float)intVals[0];
        float convertSpeedMsToKmHr =(float) ((intVals[0] * 18) / 5.0);
        DVRMetaDataClient::speed =convertSpeedMsToKmHr;
#ifdef DEBUG_ON
        ALOG(ANDROID_LOG_INFO, TAG,"[VHAL] Speed Info:%f",(float)intVals[0]);
#endif
        }                                                                                                                                                   }


        }

}

void ConfigVHALCallback::processConfigData(VehiclePropValue propValue)
{
#ifdef DEBUG_ON
    ALOG(ANDROID_LOG_INFO, TAG,"AIDLInterface::IConfigCallback::processConfigData");
#endif
    auto propertyId = propValue.prop;

    switch (propertyId)
    {
        case static_cast<int32_t>(ConfigProperty::CCF_IVI_SOCIVI_VEHMETADATA_VIN):{
		  if(!propValue.value.int32Values.empty())
		  {
		  	DVRMetaDataClient::vin=propValue.value.int32Values[0];
#ifdef DEBUG_ON
    			ALOG(ANDROID_LOG_INFO, TAG,"[Config] VIN updated :%d",DVRMetaDataClient::vin);
#endif
		  }
        }
        break;
    }
}


bool DVRMetaDataClient::getConfigPropertyValue(GetValueRequests& requests)
{
  auto status = mConfigService->getValues(mDiagCallback, requests);
  if(!status.isOk()){
    ALOG(ANDROID_LOG_ERROR, TAG,"Error getting config property");
    return false;
  }
  return true;
}

DVRMetaDataClient::DVRMetaDataClient() {

	mVhalClient = IVhalClient::create();
	 mVhalCallback = std::make_shared<VHALCallback>(this);

	 mConfigService = IConfiguration::fromBinder(ndk::SpAIBinder(AServiceManager_getService("vendor.visteon.hardware.automotive.configuration.IConfiguration/default")));
	 if (!mConfigService) {
        	ALOG(ANDROID_LOG_ERROR, TAG, "[Error] IConfiguration service not found");
    	} 
	mConfigVHALCallback = std::make_shared<ConfigVHALCallback>();
	if(mConfigVHALCallback != nullptr)
	{

#ifdef DEBUG_ON
		ALOG(ANDROID_LOG_INFO, TAG,"[Info] before mDiagCallback");
#endif
		mDiagCallback = ndk::SharedRefBase::make<DiagConfigCallback>(mConfigVHALCallback);
#ifdef DEBUG_ON
		ALOG(ANDROID_LOG_INFO, TAG,"[Info] after mDiagCallback");
#endif
	}
	subscribeToVHAL();
	if (DVRMetaDataClient::vin == 0)
	{
		subscribeVINConfigProperties();
	}

	const std::string desc = std::string(IGnss::descriptor) + "/default";
    auto binder = ndk::SpAIBinder(AServiceManager_getService(desc.c_str()));

    std::shared_ptr<IGnss> gnss = IGnss::fromBinder(binder);
    if (!gnss) {
        ALOG(ANDROID_LOG_INFO, TAG,"Failed to get IGnss interface.");
        return;
    }

    // Create and register callback
    auto cb = ndk::SharedRefBase::make<GnssCallbackClient>(cv, mtx, got_fix, lat, lon);
    auto st = gnss->setCallback(cb);
    if (!st.isOk()) {
        ALOG(ANDROID_LOG_INFO, TAG,"setCallback failed: %s", st.getDescription().c_str());
        return;
    }
    gnss->start();
#ifdef DEBUG_ON
    ALOG(ANDROID_LOG_INFO, TAG,"GNSS callback registered, waiting for callback..");
#endif
    {
        std::unique_lock<std::mutex> lk(mtx);
        if (!cv.wait_for(lk, std::chrono::seconds(10), [&] { return got_fix.load(); })) { // seconds put
            ALOG(ANDROID_LOG_ERROR, TAG,"Timeout waiting for GNSS fix.");
            return;
        }
    }
}

void DVRMetaDataClient::subscribeToVHAL() {
	
	mCallbackClient = mVhalClient->getSubscriptionClient(mVhalCallback);
	if (!mCallbackClient) {
		ALOG(ANDROID_LOG_ERROR, TAG,"[Error] Failed to get subscription client\n");
		return;
	}

	mSubOptions = {
		        { .propId = toInt(aidl::vendor::visteon::skylark::hardware::automotive::vehicle::VehicleProperty::GEAR_SELECTION), .sampleRate = 100.0f },  //GEAR
			{ .propId = toInt(aidl::vendor::visteon::skylark::hardware::automotive::vehicle::VehicleProperty::IPC1__VEHSPDIC_RX_V), .sampleRate = 100.0f },
	};

	auto status = mCallbackClient->subscribe(mSubOptions);

	if (!status.ok()) {
		ALOG(ANDROID_LOG_ERROR, TAG,"[Error] Subscribe failed:");
	} else {
#ifdef DEBUG_ON
		ALOG(ANDROID_LOG_INFO, TAG,"[Info] Subscribed to Vehicle property");
#endif
	}
}

void DVRMetaDataClient::subscribeVINConfigProperties() {
  	
    	using ::aidl::android::hardware::automotive::vehicle::SubscribeOptions;
    	using ::aidl::vendor::visteon::skylark::hardware::automotive::configuration::ConfigProperty;
	std::vector<SubscribeOptions> optionList;

        SubscribeOptions optionsData = {
            .propId = static_cast<int32_t>(ConfigProperty::CCF_IVI_SOCIVI_VEHMETADATA_VIN),
        };
	optionList.push_back(optionsData);

	if(mConfigService)
        	ALOG(ANDROID_LOG_INFO,TAG,"mConfigService object created...");
	else
	{
#ifdef DEBUG_ON
        	ALOG(ANDROID_LOG_INFO,TAG,"mConfigService object is NULL");
#endif
	}
	
	if(mConfigService != nullptr){
    	auto status = mConfigService->subscribe(mDiagCallback,optionList,1);
	if(!status.isOk()){
            ALOG(ANDROID_LOG_ERROR, TAG,"Error getting subscribed");
        }

	for (const auto& option : optionList) {

        VehiclePropValue propValue;
        propValue.prop = option.propId;
        propValue.areaId = 0;

        std::cout<<propValue.prop<<std::endl;

        std::vector<GetValueRequest> requests = {
            {
                .requestId = 0,
                .prop = propValue,
            }
        };

        GetValueRequests reqProps;

        status = vectorToStableLargeParcelable(std::move(requests), &reqProps);
	if(!status.isOk()){
            ALOG(ANDROID_LOG_ERROR, TAG,"Error getting vectorToStableLargeParcelable");
        }
        else
        {
#ifdef DEBUG_ON
            ALOG(ANDROID_LOG_ERROR, TAG,"vectorToStableLargeParcelable ok..");
#endif
        }
        auto status1 = getConfigPropertyValue(reqProps);

        if(!status1){
            ALOG(ANDROID_LOG_ERROR, TAG,"Error getting propertyId = %d", propValue.prop);
        }
	else
	{
#ifdef DEBUG_ON	
            ALOG(ANDROID_LOG_ERROR, TAG,"propValue = %d", propValue.prop);
#endif
	    DVRMetaDataClient::vin = propValue.prop;

	}
	}
	}
}

std::string DVRMetaDataClient::getMetaData()
{

	std::string gear = "U";
	switch (DVRMetaDataClient::gear) {
        case 1:
            gear = "N";
            break;
        case 16:
            gear = "1";
            break;
        case 32:
            gear = "2";
            break;
	case 64:
            gear = "3";                                                                                                                                          break;
	case 128:
            gear = "4";                                                                                                                                          break;

        default:
            gear = "U";
            break;
    	}

	std::string metaData = gear +"  " +std::to_string(DVRMetaDataClient::speed) +"  "+"VIN<" + std::to_string(DVRMetaDataClient::vin)
+">  E"+std::to_string(latitude)+",N"+std::to_string(longitude);
	return metaData;


}



