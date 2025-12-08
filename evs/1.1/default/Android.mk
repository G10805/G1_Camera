LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

AIS_API_DIR := $(TOP)/vendor/qcom/proprietary/

LOCAL_MODULE := android.hardware.automotive.evs@1.1-vendor
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_PROPRIETARY_MODULE := true
LOCAL_PRELINK_MODULE:= false
LOCAL_VENDOR_MODULE := true

LOCAL_INIT_RC := android.hardware.automotive.evs@1.1-vendor.rc

LOCAL_CFLAGS := -Werror \
        -D_ANDROID_ \
        -Wno-unused-parameter \
        -Wno-missing-field-initializers \
        -Wno-macro-redefined \
        -Wno-sign-compare \
        -O0 \
        -g

LOCAL_C_INCLUDES += \
        $(AIS_API_DIR)/ais/API/inc \
        $(AIS_API_DIR)/ais/Common/inc \
        $(AIS_API_DIR)/ais/CameraOSServices/CameraOSServices/inc \
        $(AIS_API_DIR)/ais/test/test_util/inc \
        $(TARGET_OUT_HEADERS)/mm-osal/include \
        $(TARGET_OUT_HEADERS)/common/inc

LOCAL_C_INCLUDES += \
        system/media/audio/include \
        external/tinyalsa/include

LOCAL_CFLAGS += -DLOG_TAG=\"EvsHal\"
LOCAL_CFLAGS += -DPRIMARY_DISPLAY_ID=\"Built-inScreen\"
LOCAL_CFLAGS += -DGL_GLEXT_PROTOTYPES -DEGL_EGLEXT_PROTOTYPES
LOCAL_CFLAGS += -DSUPPORT_CAPTURE_MPLANE=0 \
        -DnSTOP_FAST_RVC \
        -DnUSE_HW_SCALING \
        -DDEBUG_FPS \
        -DWRITE_TO_FILE \
        -DnSUPPORT_CAM_INSTANCES_WITH_MULTIPLE_CLIENT \
        -DDEBUG_EVS_CAM_MAPPING \
        -DDEBUG_EVS_CAM_CRASH \

LOCAL_STATIC_LIBRARIES := \
    libyuv \
    LibRVCGuidance \
    #libglTest \

#LOCAL_C_INCLUDES  += $(TOP)/device/generic/goldfish/gralloc
LOCAL_C_INCLUDES  += $(TOP)/vendor/qcom/opensource/commonsys-intf/display/gralloc/

ifeq ($(call is-platform-sdk-version-at-least,28),true)
LOCAL_HEADER_LIBRARIES := libmmosal_proprietary_headers
endif

LOCAL_SHARED_LIBRARIES := \
    android.hardware.automotive.evs@1.0 \
    android.hardware.automotive.evs@1.1 \
    android.hardware.graphics.bufferqueue@1.0 \
    libais_client \
    libbase \
    libbinder \
    libexif \
    liblog \
    libutils \
    libcutils \
    libui \
    libdl \
    libjpeg \
    libcamera_metadata \
    libhardware \
    libEGL \
    libGLESv2 \
    libgui \
    libhidlbase \
    libhidltransport \
    liblog \
    libEGL \
    libGLESv2 \
    libtinyalsa \
    libnativewindow \
    libhwbinder \
    android.hardware.automotive.vehicle@2.0 \
    android.hardware.automotive.vehicle@2.2

LOCAL_C_INCLUDES += \
    external/jpeg \
    external/libyuv/files/include \
    frameworks/native/include/media/hardware \
    vendor/visteon/hardware/interfaces/automotive/evs/RVCGUIDANCE_X4_S220/RenderClient/inc \
    vendor/visteon/hardware/interfaces/automotive/evs/RVCGUIDANCE_X4_S220/RenderClient/private/inc \
    vendor/visteon/hardware/interfaces/automotive/evs/RVCGUIDANCE_X4_S220/System/inc \
    vendor/visteon/hardware/interfaces/automotive/evs/RVCGUIDANCE_X4_S220/System/private/inc \
    vendor/visteon/hardware/interfaces/automotive/evs/RVCGUIDANCE_X4_S220/Window/inc

LOCAL_C_INCLUDES += \
    external/skia/include/core/ \
    frameworks/base/core/jni/android/graphics \
    frameworks/native/include

LOCAL_C_INCLUDES += $(TARGET_OUT_HEADERS)/qcarcam
LOCAL_C_INCLUDES += $(TARGET_OUT_HEADERS)/qcom/display

LOCAL_SRC_FILES += \
    bufferCopy.cpp \
    EvsDisplay.cpp \
    EvsEnumerator.cpp \
    EvsAISCamera.cpp \
    EvsScreenshotCallback.cpp \
    GlWrapper.cpp \
    service.cpp

include $(BUILD_EXECUTABLE)
