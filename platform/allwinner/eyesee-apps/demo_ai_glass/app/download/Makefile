-include $(TOPDIR)/rules.mk
-include $(INCLUDE_DIR)/package.mk
-include $(BUILD_DIR)/package.mk

TARGET_APP := ai_glass_download

INCLUDES += -I $(CONFIG_PREFIX)/usr/include \
			-I $(STAGING_DIR)/usr/include \
			-I $(LINUX_USER_HEADERS)/include/bsp \
			-I ./

CFLAGS += -D_FILE_OFFSET_BITS=64

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/bin

LIBS += -L$(STAGING_DIR)/usr/lib \
		-L$(STAGING_DIR)/lib \
        -L$(CONFIG_PREFIX)/usr/lib \
        -L$(CONFIG_PREFIX)/lib

DEAMON_LIBS += -laglink -lwirelesscom -lwifimg-v2.0 -lcjson

DEAMON_SRCS += \
   main.c \
   file_ser.c \
   download.c

$(TARGET_APP): $(DEAMON_SRCS)
	$(CC) -o $@ $^ $(CFLAGS) $(INCLUDES) $(LDFLAGS) $(LIBS) $(DEAMON_LIBS)

all: install $(TARGET_APP)

clean:
	rm -rf $(TARGET_APP) *.o
