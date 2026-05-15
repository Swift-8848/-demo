T_SRC_DIRS	:= $(target_dir)
T_LIB		:=
T_LIB_FLAGS	:=
T_BIN		:= jpegdemo
ifeq ($(CONFIG_COMPILE_STATIC_LIB), y)
T_BIN_FLAGS	:= $(TARGET_OUT_DIR)/libcdc_base.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libVE.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libMemAdapter.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvdecoder.a
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvideoengine.a
ifeq ($(CONFIG_ENABLE_DECODER_MJPEGPLUS), y)
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libawmjpegplus.a
endif
else
T_BIN_FLAGS	:= $(TARGET_OUT_DIR)/libcdc_base.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libVE.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libMemAdapter.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvdecoder.so
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libvideoengine.so
ifeq ($(CONFIG_ENABLE_DECODER_MJPEGPLUS), y)
T_BIN_FLAGS	+= $(TARGET_OUT_DIR)/libawmjpegplus.so
endif
endif
T_BIN_FLAGS	+= -pthread -ldl

obj-y += jpegdecodedemo.o
obj-y += jpegdecode.o

c_flags += $(CEDARC_INCLUDE)
c_flags += -I ./base/include
#c_flags += -Wall -Wextra -Werror -Wfatal-errors
