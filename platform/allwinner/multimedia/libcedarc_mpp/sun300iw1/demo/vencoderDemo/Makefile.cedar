T_SRC_DIRS	:= $(target_dir)
T_LIB		:=
T_LIB_FLAGS	:=
T_BIN		:= demoVencoder
ifeq ($(CONFIG_COMPILE_STATIC_LIB), y)
T_BIN_FLAGS	:= $(TARGET_OUT_DIR)/libcdc_base.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libVE.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libMemAdapter.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_base.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_common.a
ifeq ($(CONF_ENABLE_VENC_H264), y)
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_h264.a
endif
ifeq ($(CONF_ENABLE_VENC_JPEG), y)
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_jpeg.a
endif
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvencoder.a
else
T_BIN_FLAGS	:= $(TARGET_OUT_DIR)/libcdc_base.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libVE.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libMemAdapter.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_base.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_common.so
ifeq ($(CONF_ENABLE_VENC_H264), y)
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_h264.so
endif
ifeq ($(CONF_ENABLE_VENC_JPEG), y)
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvenc_jpeg.so
endif
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvencoder.so
endif
T_BIN_FLAGS	+= -pthread -ldl -lm

obj-y += EncoderTest.o
obj-y += avtimer.o

c_flags += $(CEDARC_INCLUDE)
c_flags += -I ./base/include
c_flags += -I ./ve/include
c_flags += -I ./vencoder/base/include
c_flags += -I ./vencoder/libcodec/include
#c_flags += -Wall -Wextra -Werror -Wfatal-errors
