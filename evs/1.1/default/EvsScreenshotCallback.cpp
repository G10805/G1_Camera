#include "EvsScreenshotCallback.h"

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {

// Methods from ::android::hardware::automotive::evs::V1_1::IEvsScreenshotCallback follow.
Return<void> EvsScreenshotCallback::onCaptureCompleted(const hidl_string& storagePath, ::android::hardware::automotive::evs::V1_0::EvsResult result) {
    // TODO implement
    return Void();
}


// Methods from ::android::hidl::base::V1_0::IBase follow.

//IEvsScreenshotCallback* HIDL_FETCH_IEvsScreenshotCallback(const char* /* name */) {
    //return new EvsScreenshotCallback();
//}
//
}  // namespace implementation
}  // namespace V1_1
}  // namespace evs
}  // namespace automotive
}  // namespace hardware
}  // namespace android
