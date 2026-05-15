-include $(TOPDIR)/rules.mk
-include $(INCLUDE_DIR)/package.mk
-include $(BUILD_DIR)/package.mk

INCLUDES += -I $(CONFIG_PREFIX)/usr/include \
			-I $(STAGING_DIR)/usr/include \
			-I ./

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/bin

DEAMON_LIBS += -lailm

DEAMON_SRCS += ai_chat.c

ailm: $(DEAMON_SRCS)
	$(CC) -o $@ $^ $(CFLAGS) $(INCLUDES) $(LDFLAGS) -L$(STAGING_DIR)/usr/lib -L$(CONFIG_PREFIX)/usr/lib -L$(CONFIG_PREFIX)/lib $(DEAMON_LIBS)
	@rm -f $(CONFIG_PREFIX)/usr/bin/ailm
	@cp -f ailm $(CONFIG_PREFIX)/usr/bin
	@cp -f ailm $(STAGING_DIR)/usr/bin

all: install ailm

clean:
	rm -rf ailm *.o
