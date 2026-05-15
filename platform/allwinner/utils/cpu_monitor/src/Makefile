TARGET := cpu_monitor
SRCS := cpu_test.c cpu_lib.c cpu_dis.c
OBJS := $(SRCS:%.c=%.o)
DEPEND := cpu_monitor.d

# build static lib please add "LDFLAGS := -static -L./"

# please add your local arm gcc compiler
# e.g.
# CC := /home/xuefan/cpu_monitor/gcc-arm-10.3-2021.07-x86_64-arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-gcc

.PHONY: all clean

all:$(TARGET)

-include $(DEPEND)

$(DEPEND):$(SRCS)
	$(CC) -MM $(SRCS) > $@.$$$$ ;\
	sed 's/$(OBJS)/$(OBJS) $@/g' < $@.$$$$ >$@ ;\
	$(RM) $@.$$$$

%.o:%.c
	$(CC) -c $(CFLAGS) $<

$(TARGET):$(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@
clean:
	$(RM) $(TARGET) $(OBJS) $(DEPEND)
