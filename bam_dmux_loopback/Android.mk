ifneq (,$(filter $(QCOM_BOARD_PLATFORMS),$(TARGET_BOARD_PLATFORM)))
ifneq (,$(filter arm aarch64 arm64, $(TARGET_ARCH)))
ifneq ($(wildcard kernel/drivers/soc/qcom/bam_dmux_private.h),)

LOCAL_PATH := $(call my-dir)

# the dlkm
ifeq ($(TARGET_SUPPORTS_WEARABLES),true)
DLKM_DIR   := $(BOARD_DLKM_DIR)
else
DLKM_DIR   := device/qcom/common/dlkm
endif

include $(CLEAR_VARS)
LOCAL_MODULE      := bam_dmux_loopback.ko
LOCAL_MODULE_TAGS := debug
include $(DLKM_DIR)/AndroidKernelModule.mk

# the test script
include $(CLEAR_VARS)
LOCAL_MODULE := bam_dmux_loopback_ktest.sh
LOCAL_MODULE_CLASS := EXECUTABLES
LOCAL_SRC_FILES := bam_dmux_loopback_ktest.sh
LOCAL_MODULE_TAGS := optional debug
LOCAL_MODULE_PATH := $(TARGET_OUT_DATA)/kernel-tests
include $(BUILD_PREBUILT)

endif
endif
endif
