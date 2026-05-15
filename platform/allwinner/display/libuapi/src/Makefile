TARGET := libuapi.so
STATIC_TARGET := libuapi.a
LIBS :=

ifeq ($(CONFIG_SUNXI_DRMCOMPOSITOR),y)
commonSources := libuapi_log.c \
	libuapi_message_queue.c \
	libuapi_semaphore.c \
	videoOutPortDrmCompositor.c
local_CFLAGS := -DCONFIG_LOG_TOOL=1#LOG_TOOL_GLOG, defined in [libuapi_log.h]
else
commonSources:= \
	yuv_rotate.c \
	sunxi_disp1.c \
	sunxi_disp2.c \
	sunxi_drm.c \
	videoOutPort.c \
	gpu_yuv2rgb.c
endif

local_CFLAGS += -I./include

LDFLAGS += -lawion
ifeq ($(CONFIG_SUNXI_DRMCOMPOSITOR),y)
LDFLAGS += -llog
endif

OBJS = $(patsubst %.c, %.c.o, $(commonSources))

$(TARGET):$(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(LIBS) $(local_CFLAGS) -o $@ $^ -fPIC -shared
	$(AR) -rcso $(STATIC_TARGET) $^

$(OBJS):%.c.o:%.c
	$(CC) $(CFLAGS) $(LDFLAGS) $(local_CFLAGS) -c $< -o $@ -fPIC -shared

all: $(TARGET) install

clean:
	-rm $(OBJS) $(TARGET)
install: $(TARGET)
	mkdir -p $(INSTALL_PREFIX)/usr/lib
	cp $(TARGET) $(STATIC_TARGET) $(INSTALL_PREFIX)/usr/lib
	mkdir -p $(INSTALL_PREFIX)/usr/include
	cp -r include/*  $(INSTALL_PREFIX)/usr/include
