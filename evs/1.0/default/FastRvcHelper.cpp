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
#include <cutils/properties.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h> // for isdigit
#include <dirent.h>

namespace android {
namespace hardware {
namespace automotive {
namespace evs {
namespace V1_0 {
namespace implementation {

#define STOP_FASTRVC_PROCESSING_FILE "/data/vendor/evs/stp.rvc"
#define DISPLAY_PDC "/calibration/evs/display_pdc"
#define CONFIG_RVC_TYPE_REAR_VIEW_LOW_RVC "/calibration/evs/rear_view_low_rvc"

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
    ALOGW("%s removed? = %d", filename, status);
    if (status == 0)
        return true;
    return false;
}

bool FastRvcHelper::writeInFile(const char * filename, int value) {
    FILE *file;
    if ((file = fopen(filename, "w")) != NULL) {
	fprintf(file, "%d",value);
        fclose(file);
        return true;
    }
    return false;
}

bool FastRvcHelper::checkDiagPropForRVC() {
    //char value[PROPERTY_VALUE_MAX];
    char value[PROPERTY_VALUE_MAX] = "";
    property_get("persist.vendor.conf.display_pdc", value, "");
    if (strcmp(value,"0") == 0) {
        writeInFile(DISPLAY_PDC,atoi(value));
    }else if (strcmp(value,"1") == 0) {
        writeInFile(DISPLAY_PDC,atoi(value));
    }

    property_get("persist.vendor.conf.func_config_rvc.rear_view_low_rvc",value,"");
    if (strcmp(value,"2") == 0) {
        removeFile(CONFIG_RVC_TYPE_REAR_VIEW_LOW_RVC);
    }else {
        createFile(CONFIG_RVC_TYPE_REAR_VIEW_LOW_RVC);
    }
    return true;
}

bool FastRvcHelper::requestShutdown() {
    //char value[PROPERTY_VALUE_MAX];
    char value[PROPERTY_VALUE_MAX] = "";
    property_get("vendor.sys.intent.BOOT_COMPLETED", value, "");
    if (strcmp(value,"1") == 0) return true;

    if (property_set("vendor.sys.intent.BOOT_COMPLETED", "1") < 0) {
        ALOGE("Failed to set property: ");
    }
    waitForFinish("initfastrvc");

    return true;
#if 0
    int max_try_count = 0;
    do {
        ret = createFile(STOP_FASTRVC_PROCESSING_FILE);
        if (max_try_count++ > 100)
            break;
    } while (ret != true);
    sleep(1);
    removeFile(STOP_FASTRVC_PROCESSING_FILE);
    return ret;
#endif
}

void FastRvcHelper::waitForFinish(const char *processName) {
    ALOGW("%s waiting", processName);
    bool running = false;
    do {
        usleep(100 *1000);
        running = isProcessRunning(processName);
    } while (running);
    ALOGW("%s exited", processName);
}

bool FastRvcHelper::isProcessRunning(const char *processName) {
    DIR *dir;
    FILE *fd;
    struct dirent *next;
    int len;
    int pid;
    bool running = false;
    char name[1024];
    char path[1024];

    dir = opendir("/proc/");
    if (!dir) {
        printf("opendir fail");
        return false;
    }

    while (1) {
        next = readdir(dir);
        if (!next)
            break;
        if (isdigit(next->d_name[0])) {
            pid = atoi(next->d_name);

            sprintf(path, "/proc/%d/comm", pid);
            fd = fopen(path, "r");
            if (!fd)
                continue;
            len = fread(name, 1, sizeof(name), fd);
            fclose(fd);
            name[len] = '\0';

            if (strstr(name, processName)) {
                printf("%s is ready", processName);
                running = true;
                break;
            }
        }
    }

    closedir(dir);
    return running;
}

} /* namespace implementation */
} /* namespace V1_0 */
} /* namespace evs */
} /* namespace automotive */
} /* namespace hardware */
} /* namespace android */
