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
namespace V1_0 {
namespace implementation {

class FastRvcHelper {
public:
    bool requestShutdown();
    bool checkDiagPropForRVC();

private:
    bool createFile(const char * filename);
    bool removeFile(const char * filename);
    bool isProcessRunning(const char *processName);
    bool writeInFile(const char * filename, int value);
    void waitForFinish(const char *processName);
};

} /* namespace implementation */
} /* namespace V1_0 */
} /* namespace evs */
} /* namespace automotive */
} /* namespace hardware */
} /* namespace android */

#endif /* FASTRVCHELPER_H_ */
