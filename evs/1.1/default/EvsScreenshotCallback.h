#ifndef ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_1_EVSSCREENSHOTCALLBACK_H
#define ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_1_EVSSCREENSHOTCALLBACK_H

#include <android/hardware/automotive/evs/1.1/IEvsScreenshotCallback.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {

using ::android::hardware::hidl_array;
using ::android::hardware::hidl_memory;
using ::android::hardware::hidl_string;
using ::android::hardware::hidl_vec;
using ::android::hardware::Return;
using ::android::hardware::Void;
using ::android::sp;

struct EvsScreenshotCallback : public IEvsScreenshotCallback {
    // Methods from ::android::hardware::automotive::evs::V1_1::IEvsScreenshotCallback follow.
    Return<void> onCaptureCompleted(const hidl_string& storagePath, ::android::hardware::automotive::evs::V1_0::EvsResult result) override;

    // Methods from ::android::hidl::base::V1_0::IBase follow.

};

// FIXME: most likely delete, this is only for passthrough implementations
// extern "C" IEvsScreenshotCallback* HIDL_FETCH_IEvsScreenshotCallback(const char* name);

}  // namespace implementation
}  // namespace V1_1
}  // namespace evs
}  // namespace automotive
}  // namespace hardware
}  // namespace android

#endif  // ANDROID_HARDWARE_AUTOMOTIVE_EVS_V1_1_EVSSCREENSHOTCALLBACK_H
