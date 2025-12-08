#======================================================================
#makefile for libais_aidl_server
#======================================================================
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE:= vendor.qti.automotive.qcarcam@V1-service
LOCAL_INIT_RC := vendor.qti.automotive.qcarcam-service.rc
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_CFLAGS += -DLOG_TAG=\"AIS_AIDL_SERVER\"
LOCAL_EXPORT_C_INCLUDE_DIRS := $(LOCAL_PATH)/include \

ifeq ($(ENABLE_HYP), true)
ifeq ($(PLATFORM_VERSION),$(filter T Tiramisu 13 U UpsideDownCake 14, $(PLATFORM_VERSION)))
LOCAL_CFLAGS += -DQCC_SOC_OVERRIDE
endif
endif

LOCAL_SRC_FILES:= src/service.cpp \
    src/ais_aidl_stream.cpp \
    src/ais_aidl_camera.cpp

LOCAL_C_INCLUDES := $(TARGET_OUT_HEADERS)/qcarcam \
                    $(TOP)/vendor/qcom/proprietary/ais/API/inc \
                    $(TOP)/vendor/qcom/proprietary/ais/Common/inc \
                    $(TOP)/hardware/interfaces/common/support/include/aidlcommonsupport

LOCAL_STATIC_LIBRARIES := libaidlcommonsupport

LOCAL_SHARED_LIBRARIES := libais_client \
    liblog \
    libais_log_proprietary \
    libcutils \
    libutils \
    libhardware \
    libbase \
    libbinder \
    libbinder_ndk \
    vendor.qti.automotive.qcarcam-V2-ndk

LOCAL_VINTF_FRAGMENTS := manifest_vendor.qti.automotive.qcarcam.xml

include $(BUILD_EXECUTABLE)
