############################################################################################
# 			eyesee-mpp-system for tina(OpenWrt) Linux
#
#	eyesee-mpp is designed for CDR/SDV product, focus on video/audio capturing and encoding,
# it also can support video/audio decode.
#   eyesee-mpp-system is lower level for providing basic libraries such as libion, liblog,
# libDisplay, etc.
#
# Version: v1.0
# Date   : 2019-1-18
# Author : PDC-PD5
############################################################################################
CUR_PATH := $(shell pwd)
CUR_INSTALLDEV_DIR := $(CUR_PATH)/InstallDev
CUR_INSTALL_DIR := $(CUR_PATH)/install

CP:=cp -p

all: Compile InstallDev install
	@echo ==================================================
	@echo build eyesee-mpp-system done!
	@echo ==================================================

Compile:
	@echo ==================================================
	@echo compile eyesee-mpp-system
	@echo ==================================================
#	make -C liblog -f tina.mk              all
#	make -C logcat -f tina.mk              all
ifeq ($(MPPSYSTEMCFG_LIBION), Y)
	make -C libion -f tina.mk              all
endif
#	make -C libcutils -f tina.mk            all
ifeq ($(CONFIG_mpp_hw_display),y)
	make -C display -f tina.mk             all
endif
ifeq ($(MPPSYSTEMCFG_NEWFS_MSDOS), Y)
	make -C newfs_msdos -f tina.mk         all
endif
ifeq ($(MPPSYSTEMCFG_REBOOT_EFEX), Y)
	make -C reboot_efex -f tina.mk         all
endif
ifeq ($(MPPSYSTEMCFG_LUACONFIG), Y)
	make -C luaconfig -f tina.mk           all
endif
ifeq ($(MPPSYSTEMCFG_WIFI), Y)
	make -C wifi/wpa_supplicant -f tina.mk all
	make -C wifi -f tina.mk      all
endif
ifeq ($(MPPSYSTEMCFG_SMARTLINK), Y)
	make -C smartlink -f tina.mk           all
endif
ifeq ($(MPPSYSTEMCFG_RGB_CTRL), Y)
	make -C rgb_ctrl -f tina.mk            all
endif
ifeq ($(MPPSYSTEMCFG_NTPCLIENT), Y)
	make -C ntpclient -f tina.mk           all
endif
	@echo build eyesee-mpp-system done!

InstallDev:
	@echo "install dev of eyesee-mpp-system"
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/include
	$(CP) -r include/log $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/include
	$(CP) -r include/lua $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/include
	$(CP) -r include/utils $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/include
ifeq ($(CONFIG_mpp_hw_display),y)
	$(CP) -r include/vo $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/include
endif
	$(CP) -r include/wifi $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/include
ifeq ($(MPPSYSTEMCFG_LIBION),Y)
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/libion
	$(CP) -r libion/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/libion
	find libion \( -name "libion.a" -o -name "libion.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
endif
	find display \( -name "libhwdisplay.a" -o -name "libhwdisplay.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find luaconfig \( -name "libluaconfig.a" -o -name "libluaconfig.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find wifi/wpa_supplicant -name "libwpa_ctl.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find wifi \( -name "libwifi_sta.a" -o -name "libwifi_ap.a" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/smartlink
	$(CP) smartlink/*.h $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/smartlink
	find smartlink \( -name "libsmartlink.a" -o -name "libsmartlink.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/rgb_ctrl
	$(CP) rgb_ctrl/*.h $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/system/public/rgb_ctrl
	find rgb_ctrl \( -name "librgb_ctrl.a" -o -name "librgb_ctrl.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;

install:
	@echo "install of eyesee-mpp-system"
	mkdir -p $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp
	mkdir -p $(CUR_INSTALL_DIR)/usr/bin
	mkdir -p $(CUR_INSTALL_DIR)/usr/share/lua/5.1
#	if [ -f liblog/liblog.so ]; then \
#		$(CP) liblog/liblog.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
#	fi
#	$(CP) logcat/alogcat.sh $(CUR_INSTALL_DIR)/usr/bin/alogcat
#	$(CP) logcat/alogcat.sh $(CUR_INSTALL_DIR)/bin/alogcat
ifeq ($(MPPSYSTEMCFG_LIBION),Y)
	if [ -f libion/libion.so ]; then \
		$(CP) libion/libion.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
endif
#	$(CP) libcutils/libcutils.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp
ifeq ($(CONFIG_mpp_hw_display),y)
	find display -name "libhwdisplay.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
endif
ifeq ($(MPPSYSTEMCFG_NEWFS_MSDOS),Y)
	$(CP) newfs_msdos/newfs_msdos $(CUR_INSTALL_DIR)/usr/bin
endif
	if [ -f reboot_efex/reboot_efex ]; then \
		$(CP) reboot_efex/reboot_efex $(CUR_INSTALL_DIR)/usr/bin; \
	fi
ifeq ($(MPPSYSTEMCFG_LUACONFIG),Y)
	$(CP) luaconfig/libluaconfig.so $(CUR_INSTALL_DIR)/usr/lib/
	$(CP) luaconfig/persistence.lua $(CUR_INSTALL_DIR)/usr/share/lua/5.1
	$(CP) luaconfig/persistence.lua $(CUR_INSTALL_DIR)/usr/share/lua/
endif
ifeq ($(CONFIG_wifi_8189ftv),y)
	@echo "The wifi is 8189ftv"
	mkdir -p $(CUR_INSTALL_DIR)/etc/firmware
	$(CP) -r -v --remove-destination wifi/firmware/8189ftv $(CUR_INSTALL_DIR)/etc/firmware 1>&2
	$(CP) -v --remove-destination wifi/firmware/*.sh $(CUR_INSTALL_DIR)/etc/firmware 1>&2
else ifeq ($(CONFIG_wifi_ap6181),y)
	@echo "The wifi is ap6181"
	mkdir -p $(CUR_INSTALL_DIR)/etc/firmware
	$(CP) -r -v --remove-destination wifi/firmware/ap6181 $(CUR_INSTALL_DIR)/etc/firmware 1>&2
	$(CP) -v --remove-destination wifi/firmware/*.sh $(CUR_INSTALL_DIR)/etc/firmware 1>&2
else ifeq ($(CONFIG_wifi_ap6255),y)
	@echo "The wifi is ap6255"
	mkdir -p $(CUR_INSTALL_DIR)/etc/firmware
	$(CP) -r -v --remove-destination wifi/firmware/ap6255 $(CUR_INSTALL_DIR)/etc/firmware 1>&2
	$(CP) -v --remove-destination wifi/firmware/*.sh $(CUR_INSTALL_DIR)/etc/firmware 1>&2
else ifeq ($(CONFIG_wifi_ap6355),y)
	@echo "The wifi is ap6355"
	mkdir -p $(CUR_INSTALL_DIR)/etc/firmware
	$(CP) -r -v --remove-destination wifi/firmware/ap6355 $(CUR_INSTALL_DIR)/etc/firmware 1>&2
	$(CP) -v --remove-destination wifi/firmware/*.sh $(CUR_INSTALL_DIR)/etc/firmware 1>&2
else ifeq ($(CONFIG_wifi_xr819),y)
	@echo "The wifi is xr819"
	mkdir -p $(CUR_INSTALL_DIR)/etc/firmware/xr819
	$(CP) -v --remove-destination wifi/firmware/xr819/*.bin $(CUR_INSTALL_DIR)/etc/firmware 1>&2
	$(CP) -v --remove-destination wifi/firmware/*.sh $(CUR_INSTALL_DIR)/etc/firmware 1>&2
else
	@echo "no wifi"
endif
	find smartlink -name "libsmartlink.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
ifeq ($(MPPSYSTEMCFG_RGB_CTRL), Y)
	find rgb_ctrl -name "librgb_ctrl.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALL_DIR)/usr/share/osd/fonts/
	$(CP) rgb_ctrl/fonts/asc*.lz4 $(CUR_INSTALL_DIR)/usr/share/osd/fonts/
	find rgb_ctrl/fonts -name "asc*.lz4" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/share/osd/fonts \;
endif
	#$(INSTALL_BIN) $(SRC_COMPILE_DIR)/ntpclient/ntpclient $(1)/usr/bin

clean:
	@echo ==================================================
	@echo clean eyesee-mpp-system
	@echo ==================================================
#	make -C liblog -f tina.mk              clean
#	make -C logcat -f tina.mk              clean
	make -C libion -f tina.mk              clean
#	make -C libcutils -f tina.mk           clean
	make -C display -f tina.mk             clean

	make -C newfs_msdos -f tina.mk         clean
	make -C reboot_efex -f tina.mk         clean
	make -C luaconfig -f tina.mk           clean
	make -C wifi/wpa_supplicant -f tina.mk clean
	make -C wifi -f tina.mk -f tina.mk     clean
	make -C smartlink -f tina.mk           clean
	make -C rgb_ctrl -f tina.mk            clean
	make -C ntpclient -f tina.mk           clean

	rm -rf $(CUR_INSTALLDEV_DIR)
	rm -rf $(CUR_INSTALL_DIR)

	@echo clean eyesee-mpp-system done!
