/*
 * FastRvcHelper.cpp
 *
 *  Created on: 18-Feb-2019
 *      Author: neeraj
 */

#include "FastRvcHelper.h"

#include <stdio.h> // for File operations
#include <unistd.h> // for sleep
#include <cutils/log.h> // for ALOG

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_1 {
namespace implementation {

#define STOP_FASTRVC_PROCESSING_FILE "/data/vendor/evs/stp.rvc"

bool FastRvcHelper::createFile(const char * filename) {
    FILE *file;
    if ((file = fopen(filename, "w")) != NULL) {
        fclose(file);
        return true;
    }
    ALOGE("Failed to open [%s]\n", filename);
    return false;
}

bool FastRvcHelper::removeFile(const char * filename) {
    int status;
    status = remove(filename);
    if (status == 0)
        return true;
    return false;
}

bool FastRvcHelper::requestShutdown() {
    bool ret = false;
    int max_try_count = 0;
    do {
        ret = createFile(STOP_FASTRVC_PROCESSING_FILE);
        if (max_try_count++ > 100)
            break;
    } while (ret != true);
    sleep(1);
    removeFile(STOP_FASTRVC_PROCESSING_FILE);
    return ret;
}

} /* namespace implementation */
} /* namespace V1_1 */
} /* namespace evs */
} /* namespace automotive */
} /* namespace hardware */
} /* namespace android */
