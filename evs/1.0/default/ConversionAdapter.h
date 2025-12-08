/*
 * ConversionAdapter.h
 *
 *  Created on: 29-Jan-2020
 *      Author: neeraj
 */

#ifndef CONVERSION_ADAPTER_H_
#define CONVERSION_ADAPTER_H_

#include <linux/videodev2.h>

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

class ConversionAdapter {
public:
    ConversionAdapter(int videoNodeIndex);
    ~ConversionAdapter();
    int open();
    void close();
    bool isOpen() { return mMdpDeviceFd > 0; }
    int startStream();
    int stopStream();
    int setFormat(__u32 inWidth, __u32 inHeight, __u32 inPixFormat,
            __u32 outWidth, __u32 outHeight, __u32 outPixFormat);
    int convertFrame(int inputindex, const void *mdpInputPtr, int outputindex, void *mdpOutputPtr);

private:
    int mMdpDeviceFd = -1;
    const char* mDeviceName;
    __u32 mInWidth, mInHeight, mOutWidth, mOutHeight;
    int findVideoNodeByName(char *name, int index, char *videoNode);

};

} /* namespace implementation */
} /* namespace V1_0 */
} /* namespace evs */
} /* namespace automotive */
} /* namespace hardware */
} /* namespace android */

#endif /* CONVERSION_ADAPTER_H_ */
