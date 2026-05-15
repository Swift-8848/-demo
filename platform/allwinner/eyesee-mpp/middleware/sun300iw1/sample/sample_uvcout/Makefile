CC := riscv32-linux-gcc
#CC := riscv32-linux-musl-gcc

SRCS := \
	./sample_uvcout.c \
	./uvc/libuvc/video_buffers.c \
	./uvc/libuvc/uvc.c \
	./uvc/libuvc/stream.c \
	./uvc/libuvc/v4l2.c \
	./uvc/video-source/colorbar/colorbar.c \
	./uvc/video-source/base/video_source.c \
	./utils/configfs_parser/configfs_parser.c \
	./utils/option/option.c \
	./utils/libevent/demo_events.c

OBJS := $(SRCS:%.c=%.o)

INCLUDE_DIR := \
	-I/home/haoguo/workspace/exdroid/AW1882/tina-v821-glibc/out/v821/kernel/build/user_headers/include/bsp \
	-I/home/haoguo/workspace/exdroid/AW1882/tina-v821-glibc/out/v821/kernel/build/user_headers/include/bsp/linux \
	-I/home/haoguo/workspace/exdroid/AW1882/tina-v821-glibc/out/v821/perf2/openwrt/staging_dir/target/usr/include

TARGET_BIN := sample_uvcout

.PHONY: all clean

all:$(TARGET_BIN)

%.o:%.c
	$(CC) $(LOCAL_CFLAGS) $(INCLUDE_DIR) -c -o $@ $^

$(TARGET_BIN):$(OBJS)
	$(CC) $(LOCAL_CFLAGS) -o $@ $+

clean:
	-rm -rf $(TARGET_BIN) $(OBJS)
