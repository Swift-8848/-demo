INCLUDES += -I./include -I$(CONFIG_PREFIX)/usr/include -I$(STAGING_DIR)/usr/include
LIB_PATH := $(CONFIG_PREFIX)/usr/lib
LIBS += -L$(LIB_PATH) -lbluetooth -ljson-c -lbtmg -ldl -lm -lresolv -lwirelesscom \
        -lbluetooth-internal

target	= bt_test

C_SRCS := bt_test.c

ifeq ($(CONFIG_ENABLE_CLASSIC_BLUETOOTH), y)
C_SRCS += bt_classic_demo.c
LIBS += -lglib-2.0 -lgio-2.0 -lgobject-2.0 -lasound -ldbus-1
endif

ifeq ($(CONFIG_ENABLE_LE_BLUETOOTH), y)
	LIBS += -lshared-mainloop
	ifeq ($(CONFIG_ENABLE_GATT_CLIENT), y)
		C_SRCS += bt_gatt_client_demo.c
	endif
	ifeq ($(CONFIG_ENABLE_GATT_SERVER), y)
		C_SRCS += bt_gatt_server_demo.c
	endif
endif

ifeq ($(CONFIG_ENABLE_DEMO_TERMINAL), y)
LIBS += -lreadline -lncurses
endif

C_OBJS := $(C_SRCS:.c=.o)
LIB_OBJS = $(C_OBJS)

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/bin

$(C_OBJS): %.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -g -c -o $@ $^

$(target): $(LIB_OBJS)
	$(CC) -o $@ $^ $(INCLUDES) -g $(LIBS)  $(LDFLAGS)
	@cp $(target)  $(CONFIG_PREFIX)/usr/bin/

all: install $(target)
clean:
	rm -rf $(target) $(LIB_OBJS)
