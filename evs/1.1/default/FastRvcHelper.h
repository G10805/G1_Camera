/*
 * FastRvcHelper.h
 *
 *  Created on: 18-Feb-2019
 *      Author: neeraj
 */

#ifndef FASTRVCHELPER_H_
#define FASTRVCHELPER_H_

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {

class FastRvcHelper {
public:
    bool requestShutdown();

private:
    bool createFile(const char * filename);
    bool removeFile(const char * filename);
};

} /* namespace implementation */
} /* namespace V1_1 */
} /* namespace evs */
} /* namespace automotive */
} /* namespace hardware */
} /* namespace android */

#endif /* FASTRVCHELPER_H_ */
