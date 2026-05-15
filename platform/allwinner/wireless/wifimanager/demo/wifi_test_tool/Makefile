-include $(TOPDIR)/rules.mk
-include $(INCLUDE_DIR)/package.mk
-include $(BUILD_DIR)/package.mk

INCLUDES += -I $(CONFIG_PREFIX)/usr/include \
			-I $(STAGING_DIR)/usr/include \
			-I ../../core/include \
			-I ../../core/include/linux \

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/bin

DEAMON_LIBS += -lwifimg-v2.0
DEAMON_LIBS += -lwirelesscom

DEAMON_SRCS += wifi_daemon.c

CONFIG_LIST:= \
	CONFIG_WMG_PLATFORM_LINUX \
	CONFIG_WMG_PLATFORM_XRLINK \
	CONFIG_WMG_CONFIG_PATH \
	CONFIG_WMG_SUPPORT_EXPAND \
	CONFIG_WMG_SUPPORT_STA_MODE \
	CONFIG_WMG_SUPPORT_AP_MODE \
	CONFIG_WMG_SUPPORT_MONITOR_MODE \
	CONFIG_WMG_SUPPORT_P2P_MODE \
	CONFIG_WMG_PROTOCOL_BLE \
	CONFIG_WMG_PROTOCOL_JL6328 \
	CONFIG_WMG_PROTOCOL_SOFTAP \
	CONFIG_WMG_PROTOCOL_XCONFIG \
	CONFIG_WMG_PROTOCOL_SOUNDWAVE \
	CONFIG_WMG_PROTOCOL_QRCODE \
	CONFIG_PACKAGE_kmod-net-xr819 \
	CONFIG_PACKAGE_kmod-net-xr819s \
	CONFIG_PACKAGE_kmod-net-xr829 \
	CONFIG_PACKAGE_kmod-net-aic8800 \
	CONFIG_LINUX_4_9 \
	CONFIG_LINUX_5_4 \
	CONFIG_LINUX_5_10 \
	CONFIG_LINUX_5_15 \
	CONFIG_LINUX_6_6 \
	CONFIG_WMG_DEMO_TEST_TOOL \
	CONFIG_WMG_CMD_SOCKET_ACK \
	CONFIG_WMG_DEMO_STA \
	CONFIG_WMG_DEMO_AP \
	CONFIG_WMG_DEMO_MONITOR \
	CONFIG_WMG_DEMO_P2P \
	CONFIG_WMG_DEMO_STA_AP_COEXIST \
	CONFIG_WMG_DEMO_NET_CONFIG \
	CONFIG_WMG_DEMO_FRAME

empty:=
space:= $(empty) $(empty)
CONFVAR_=$(foreach v,$(CONFIG_LIST),$(if $(findstring y,$($(v))),y,_))
CONFVAR=.confvar-$(subst $(space),,$(CONFVAR_))

wifi_daemon: $(DEAMON_SRCS)
	$(CC) -o $@ $^ $(CFLAGS) $(INCLUDES)  $(LDFLAGS) -L$(CONFIG_PREFIX)/usr/lib -L$(CONFIG_PREFIX)/lib $(DEAMON_LIBS)
	@rm -f $(CONFIG_PREFIX)/usr/bin/wifi_daemon
	@cp -f wifi_daemon $(CONFIG_PREFIX)/usr/bin

wifi: wifi.c
	$(CC) -o $@ $^ $(CFLAGS) $(INCLUDES)  $(LDFLAGS) -L$(CONFIG_PREFIX)/usr/lib -lwifimg-v2.0 -lwirelesscom
	@rm -f $(CONFIG_PREFIX)/usr/bin/wifi
	@cp -f wifi $(CONFIG_PREFIX)/usr/bin
	touch $(CONFVAR)

$(CONFVAR):
	rm -f wifi_daemon wifi .confvar*

all: install $(CONFVAR) wifi_daemon wifi

clean:
	rm -rf wifi_daemon wifi .confvar*
