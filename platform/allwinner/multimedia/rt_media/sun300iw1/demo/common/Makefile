-include $(TOPDIR)/.config

CUR_INSTALLDEV_DIR := InstallDev
CUR_INSTALL_DIR := install

CFLAGS := $(CFLAGS0) -c -fPIC -Wall

#ifneq ($(findstring y,$(CONFIG_rt_media_demo_log_use_printf)),)
#CFLAGS += -DCONFIG_LOG_TOOL=0#LOG_TOOL_PRINTF, defined in [rt_aiservice_common_log.h]
#endif
#ifneq ($(findstring y,$(CONFIG_rt_media_demo_log_use_glog)),)
CFLAGS += -DCONFIG_LOG_TOOL=1#LOG_TOOL_GLOG, defined in [rt_aiservice_common_log.h]
#endif

INCLUDE_DIRS := \
	$(LINUX_USER_HEADERS)/include \
	$(LINUX_USER_HEADERS)/include/bsp \
	../../api_adapter \
	$(STAGING_DIR)/usr/include \
	$(STAGING_DIR)/usr/include/pdet

INC_PATHS := $(foreach inc,$(filter-out -I%,$(INCLUDE_DIRS)),$(addprefix -I, $(inc))) \
			 $(filter -I%, $(INCLUDE_DIRS))

LIB = librt_aiservice_pdet.so
LIB_STATIC = librt_aiservice_pdet.a
CROSS_COMPILE =
CC ?= $(CROSS_COMPILE)gcc
AR ?= $(CROSS_COMPILE)ar

SRCS := \
	rt_aiservice_common_log.c \
	rt_aiservice_pdet.c \
	rt_de_hw_scale.c \
	rt_motion_detect_common.c \
	rt_motion_pdet.c

OBJECTS=$(SRCS:.c=.o)
DEPS=$(OBJECTS:%=%.d)

EXPORT_HEADERS := rt_aiservice_common_log_level.h rt_aiservice_pdet.h rt_de_hw_scale.h rt_motion_detect_common.h \
	rt_motion_pdet.h

$(warning "the CC is : $(CC)")
$(warning "the AR is : $(AR)")

all: $(LIB) InstallDev install

-include $(DEPS)

$(LIB): $(OBJECTS)
	$(CC) -shared $(OBJECTS) -lawion -llog -o $(LIB)
	$(AR) r $(LIB_STATIC) $(OBJECTS)

InstallDev:
	@echo "install dev of librt_aiservice_pdet"
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/lib/rt_media
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/rt_media
	if [ -f librt_aiservice_pdet.a ]; then \
		cp -p librt_aiservice_pdet.a $(CUR_INSTALLDEV_DIR)/usr/lib/rt_media; \
	fi
	if [ -f librt_aiservice_pdet.so ]; then \
		cp -p librt_aiservice_pdet.so $(CUR_INSTALLDEV_DIR)/usr/lib/rt_media; \
	fi
	cp -p $(EXPORT_HEADERS) $(CUR_INSTALLDEV_DIR)/usr/include/rt_media

install:
	@echo "install of librt_aiservice_pdet"
	mkdir -p $(CUR_INSTALL_DIR)/lib
	find . -name "*.so" -exec cp -p {} $(CUR_INSTALL_DIR)/lib \;

.c.o:
	$(CC) $(CFLAGS) $< $(INC_PATHS) -MD -MF $(@:%=%.d) -MP

clean:
	-rm $(LIB) $(OBJECTS) $(DEPS) $(LIB_STATIC)
	-rm -rf $(CUR_INSTALLDEV_DIR) $(CUR_INSTALL_DIR)
