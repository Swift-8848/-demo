-include $(TOPDIR)/rules.mk
-include $(INCLUDE_DIR)/package.mk
-include $(BUILD_DIR)/package.mk

target = libailm.so

INCLUDES        += -I ./include
INCLUDES        += -I $(CONFIG_PREFIX)/usr/include

SRCS += src/cloud_lm.c

LIBS += -lcrypto -lssl \
		-lcjson

LOCAL_CFLAGS = -DCONFIG_AILM_ENABLE

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/lib
	-@mkdir -p $(CONFIG_PREFIX)/usr/include
	@cp ./include/*.h $(CONFIG_PREFIX)/usr/include
	@cp ./include/*.h $(STAGING_DIR)/usr/include

$(target): $(SRCS)
	$(CC) -fPIC -shared $(INCLUDES) $(LOCAL_CFLAGS) $(LDFLAGS) $(CFLAGS) $^ -o $@ $(LIBS)
	@cp $@ $(CONFIG_PREFIX)/usr/lib
	@cp $@ $(STAGING_DIR)/usr/lib

all: install $(target)

clean:
	rm -rf $(target) *.o *.a
