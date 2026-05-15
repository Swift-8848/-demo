target		= tinycedar
INCLUDES	+= -I. -I./include -I./include/utils

ifeq ($(ENABLE_COMPILE_STATIC),y)
LOCAL_LDFLAGS += -L./library/$(STATIC_LIBRARY_PATH) -Wl,-Bstatic  -Wl,--start-group  -lcdx_common -lrt -lfbm -lsbm -lcdc_base -lVE -lMemAdapter -lvdecoder  -lcdx_parser  -lcdx_playback -lcdx_stream -lvideoengine -lawh264 -Wl,--end-group -static-libgcc
else
LOCAL_LDFLAGS += -lpthread -ldl\
				 -lcdc_base -lVE -lMemAdapter -lvdecoder  -lcdx_parser  -lcdx_playback -lcdx_stream -lcdx_base\
				 -Os
endif

SRCDIRS = $(shell find . -maxdepth 5 -type d)
INCLUDES += $(foreach dir,$(SRCDIRS),-I$(dir))


SRCS = $(foreach dir,$(SRCDIRS),$(wildcard $(dir)/*.c))
OBJS = $(SRCS:.c=.o)

# install:
# 	-@mkdir -p $(CONFIG_PREFIX)/usr/bin

#libpeq.so
%.o: %.c
	$(CC) $(INCLUDES) $(LOCAL_CFLAGS) $(CFLAGS) $(LDFLAGS) $(LIBS) -c -g -o $@ $<

$(target): $(OBJS)
	$(CC) -o $@ $(OBJS) $(CFLAGS) $(LOCAL_CFLAGS) $(LDFLAGS) $(LOCAL_LDFLAGS) -g



# mkdir -p $(CONFIG_PREFIX)/usr/bin
# @cp $@ $(CONFIG_PREFIX)/usr/bin

####################################################################
all: $(target)
clean:
	rm -rf $(target)
