ifneq ($(TARGET_DISABLE_KERNEL_TESTS),true)
include $(call all-subdir-makefiles)
endif #TARGET_DISABLE_KERNEL_TESTS
