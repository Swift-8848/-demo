LOCAL_PATH:= $(call my-dir)
include $(CLEAR_VARS)
 
TEMP_SRC_CELT = \
   $(notdir $(wildcard $(LOCAL_PATH)/celt/*.c))

LOCAL_SRC_FILES = \
   $(addprefix celt/, $(TEMP_SRC_CELT))
   
TEMP_SRC_OPUS = \
   $(notdir $(wildcard $(LOCAL_PATH)/opus/*.c))

LOCAL_SRC_FILES += \
   $(addprefix opus/, $(TEMP_SRC_OPUS))
   
TEMP_SRC_SILK = \
   $(notdir $(wildcard $(LOCAL_PATH)/silk/*.c))

LOCAL_SRC_FILES += \
   $(addprefix silk/, $(TEMP_SRC_SILK))

$(warning "TEMP_SRC_CELT : $(TEMP_SRC_CELT)")
$(warning "TEMP_SRC_OPUS : $(TEMP_SRC_OPUS)")
$(warning "TEMP_SRC_SILK : $(TEMP_SRC_SILK)")

LOCAL_C_INCLUDES:= \
    $(LOCAL_PATH)/ \
    $(LOCAL_PATH)/celt_header/ \
    $(LOCAL_PATH)/opus_header/ \
    $(LOCAL_PATH)/silk_header/ \
    $(LOCAL_PATH)/silk_header/fixed
    
$(warning "LOCAL_SRC_FILES : $(LOCAL_SRC_FILES)")
CFLAGS += -DUSE_ALLOCA -DHAVE_CONFIG_H -DOPUS_BUILD -DFIXED_POINT

LOCAL_CFLAGS += $(CFLAGS)

LOCAL_MODULE_TAGS := optional
LOCAL_PRELINK_MODULE := false

LOCAL_MODULE:= stdopus

include $(BUILD_STATIC_LIBRARY)

