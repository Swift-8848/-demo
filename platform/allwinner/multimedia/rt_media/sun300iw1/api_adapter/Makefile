#We only want to know all CONFIG_xxx produced by menuconfig, so need include openwrt's .config.
#if it is compiled in other systems such as buildroot, we will think another method in that case.
#include $(TOPDIR)/rules.mk
-include $(TOPDIR)/.config

CUR_INSTALLDEV_DIR := InstallDev
CUR_INSTALL_DIR := install

CFLAGS := $(CFLAGS0) -c -fPIC -Wall
#INC_0 := $(LICHEE_BSP_DIR)/include/uapi
#INC_0 := $(LINUX_USER_HEADERS)/include
#INC_BSP := $(LINUX_USER_HEADERS)/include/bsp
#INC_1 += ../audio_effect/include
#INC_2 += ../audio_decoder/include
#OBJECTS_VIDEO = AW_VideoInput_API.o aw_message_queue.o aw_util.o aw_common_isp.o aw_tdm_raw_process.o

#ifneq ($(findstring y,$(CONFIG_rt_media_venc_param_debug)),)
#    OBJECTS_VIDEO += aw_config_param_parser.o
#endif

ifneq ($(findstring y,$(CONFIG_rt_media_venc_param_debug)),)
CFLAGS += -DRT_MEDIA_SUPPORT_VENC_PARAM_DEBUG=1
else
CFLAGS += -DRT_MEDIA_SUPPORT_VENC_PARAM_DEBUG=0
endif

CFLAGS += -DCONFIG_LOG_TOOL=1#LOG_TOOL_GLOG, defined in [awrt_log.h]

LIB = librt_media.so
LIB_STATIC = librt_media.a
CROSS_COMPILE =
CC ?= $(CROSS_COMPILE)gcc
AR ?= $(CROSS_COMPILE)ar

SRCS:=AW_VideoInput_API.c awrt_semaphore.c aw_message_queue.c aw_util.c aw_common_isp.c aw_tdm_raw_process.c
ifneq ($(findstring y,$(CONFIG_rt_media_venc_param_debug)),)
	SRCS += aw_config_param_parser.c
endif

INCLUDE_DIRS := $(LINUX_USER_HEADERS)/include $(LINUX_USER_HEADERS)/include/bsp

LOCAL_SHARED_LIBS := libawion
ifneq ($(findstring y,$(CONFIG_rt_media_venc_param_debug)),)
LOCAL_SHARED_LIBS += libexpat
endif
LOCAL_SHARED_LIBS += liblog

LOCAL_STATIC_LIBS :=

LIB_SEARCH_PATHS := $(STAGING_DIR)/usr/lib

OBJECTS=$(SRCS:.c=.o)
DEPS=$(OBJECTS:%=%.d)

EXPORT_HEADERS := awrt_log_level.h aw_common_isp.h aw_util.h AW_VideoInput_API.h

$(warning "the CC is : $(CC)")
$(warning "the AR is : $(AR)")

all: $(LIB) InstallDev install

-include $(DEPS)

$(LIB): $(OBJECTS)
	$(CC) -shared $(OBJECTS) \
		$(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) \
		-o $(LIB)
	$(AR) r $(LIB_STATIC) $(OBJECTS)

#libvideo.so: $(OBJECTS_VIDEO)
#	$(CC) -shared $(OBJECTS_VIDEO) -o libvideo.so
#	$(AR) r libvideo.a $(OBJECTS_VIDEO)

InstallDev:
	@echo "install dev of AWVideoInput"
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/lib/rt_media
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/rt_media
	if [ -f librt_media.a ]; then \
		cp -p librt_media.a $(CUR_INSTALLDEV_DIR)/usr/lib/rt_media; \
	fi
	if [ -f librt_media.so ]; then \
		cp -p librt_media.so $(CUR_INSTALLDEV_DIR)/usr/lib/rt_media; \
	fi
	cp -p $(EXPORT_HEADERS) $(CUR_INSTALLDEV_DIR)/usr/include/rt_media

install:
	@echo "install of AWVideoInput"
	mkdir -p $(CUR_INSTALL_DIR)/lib
	find . -name "*.so" -exec cp -p {} $(CUR_INSTALL_DIR)/lib \;

.c.o:
	$(CC) $(CFLAGS) $< $(foreach inc,$(INCLUDE_DIRS),$(addprefix -I, $(inc))) -MD -MF $(@:%=%.d) -MP

clean:
	-rm $(LIB) $(OBJECTS) $(DEPS) $(LIB_STATIC)
	-rm -rf $(CUR_INSTALLDEV_DIR) $(CUR_INSTALL_DIR)
