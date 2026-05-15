-include $(TOPDIR)/rules.mk
-include $(INCLUDE_DIR)/package.mk
-include $(BUILD_DIR)/package.mk

target = libwifimg-v2.0.so

INCLUDES        += -I ./include
INCLUDES        += -I ./include/os
ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)
INCLUDES        += -I ./include/os/linux
INCLUDES        += -I src/os/linux/linkd
endif
ifeq ($(CONFIG_WMG_PLATFORM_XRLINK), y)
INCLUDES        += -I ./include/os/xrlink
endif
INCLUDES        += -I $(CONFIG_PREFIX)/usr/include

SRCS += src/wifimg.c
SRCS += src/wmg_common.c
SRCS += src/log/wifi_log.c
SRCS += src/config/wmg_get_config.c
ifeq ($(CONFIG_WMG_SUPPORT_EXPAND), y)
SRCS += src/expand_cmd.c
endif
ifeq ($(CONFIG_WMG_PLATFORM_XRLINK), y)
SRCS += src/os/xrlink/msg_netlink.c
SRCS += src/os/xrlink/xrlink_common.c
ifeq ($(CONFIG_WMG_SUPPORT_EXPAND), y)
SRCS += src/os/xrlink/expand/xrlink_expand_cmd.c
endif
else
ifeq ($(CONFIG_WMG_SUPPORT_EXPAND), y)
SRCS += src/os/linux/expand/linux_expand_cmd.c
endif
endif

ifeq ($(CONFIG_WMG_SUPPORT_STA_MODE), y)
SRCS += src/wmg_sta.c
ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)
SRCS += src/os/linux/linux_get_config.c
SRCS += src/os/linux/udhcpc.c
SRCS += src/os/linux/event.c
SRCS += src/os/linux/linux_sta.c
SRCS += src/os/linux/linux_common.c
SRCS += src/os/linux/scan.c
SRCS += src/os/linux/utils.c
SRCS += src/os/linux/linux_support_list.c
endif
ifeq ($(CONFIG_WMG_PLATFORM_XRLINK), y)
SRCS += src/os/xrlink/xrlink_get_config.c
SRCS += src/os/xrlink/xrlink_sta.c
endif
endif

ifneq ($(CONFIG_WMG_PROTOCOL_BLE)$(CONFIG_WMG_PROTOCOL_JL6328)$(CONFIG_WMG_PROTOCOL_SOFTAP)$(CONFIG_WMG_PROTOCOL_XCONFIG)$(CONFIG_WMG_PROTOCOL_SOUNDWAVE)$(CONFIG_WMG_PROTOCOL_QRCODE), )
SRCS += src/linkd.c
endif

ifeq ($(CONFIG_WMG_SUPPORT_AP_MODE), y)
SRCS += src/wmg_ap.c
ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)
SRCS += src/os/linux/linux_ap.c
endif
ifeq ($(CONFIG_WMG_PLATFORM_XRLINK), y)
SRCS += src/os/xrlink/xrlink_ap.c
endif
endif

ifeq ($(CONFIG_WMG_SUPPORT_MONITOR_MODE), y)
SRCS += src/wmg_monitor.c
ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)
SRCS += src/os/linux/linux_monitor.c
endif
ifeq ($(CONFIG_WMG_PLATFORM_XRLINK), y)
SRCS += src/os/xrlink/xrlink_monitor.c
endif
endif

ifeq ($(CONFIG_WMG_SUPPORT_P2P_MODE), y)
SRCS += src/wmg_p2p.c
ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)
SRCS += src/os/linux/linux_p2p.c
endif
endif

############### Linux platform protocol ###############
ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)

ifeq ($(CONFIG_WMG_PROTOCOL_SOFTAP), y)
SRCS += src/os/linux/linkd/linkd_softap/linkd_softap.c
endif

ifeq ($(CONFIG_WMG_PROTOCOL_BLE), y)
SRCS += src/os/linux/linkd/linkd_ble/linkd_ble.c
LIBS += -lbtmg
LIBS += -lbluetooth
LIBS += -lbluetooth-internal
LIBS += -ljson-c -ldl -lm -lresolv
LIBS += -lshared-mainloop
endif

ifeq ($(CONFIG_WMG_PROTOCOL_JL6328), y)
SRCS += src/os/linux/linkd/linkd_jl6328/linkd_jl6328.c
LIBS += -ljson-c
endif

ifeq ($(CONFIG_WMG_PROTOCOL_XCONFIG), y)
INCLUDES += -I src/os/linux/linkd/lib/lib_xconfig
SRCS += src/os/linux/linkd/linkd_xconfig/linkd_xconfig.c
LIBS += -lcrypto
ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
    SRCS += ./src/os/linux/linkd/lib/lib_xconfig/libdecode_64.a
else
    ifeq ($(findstring riscv, $(CONFIG_ARCH)), riscv)
        SRCS += ./src/os/linux/linkd/lib/lib_xconfig/libdecode_riscv.a
    else
        SRCS += ./src/os/linux/linkd/lib/lib_xconfig/libdecode.a
    endif
endif
endif

ifeq ($(CONFIG_WMG_PROTOCOL_SOUNDWAVE), y)
INCLUDES += -I src/os/linux/linkd/lib/lib_soundwave
LIBS += -lasound -luci
SRCS += src/os/linux/linkd/linkd_soundwave/linkd_soundwave.c
ifeq ($(findstring glibc, $(CONFIG_LIBC)), glibc)
    LIBS += -lm
ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
    ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/glibc/aarch64/libADT.a
else
    ifeq ($(findstring riscv32, $(CONFIG_ARCH)), riscv32)
        ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/glibc/riscv32/libADT.a
    else
        ifeq ($(findstring riscv64, $(CONFIG_ARCH)), riscv64)
            ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/glibc/riscv64/libADT.a
        else
            ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/glibc/arm/libADT.a
        endif
    endif
endif
else
ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
    ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/musl/aarch64/libADT.a
else
    ifeq ($(findstring riscv32, $(CONFIG_ARCH)), riscv32)
        ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/musl/riscv32/libADT.a
    else
        ifeq ($(findstring riscv64, $(CONFIG_ARCH)), riscv64)
            ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/musl/riscv64/libADT.a
        else
            ADTLIB=./src/os/linux/linkd/lib/lib_soundwave/musl/arm/libADT.a
        endif
    endif
endif
endif
endif

ifeq ($(CONFIG_WMG_PROTOCOL_QRCODE), y)
INCLUDES += -I src/os/linux/linkd/lib/lib_qrcode
SRCS += src/os/linux/linkd/linkd_qrcode/linkd_qrcode.c
LIBS += -lzbar
endif

endif
############### Linux platform protocol ###############


############### Xrlink platform protocol ###############
ifeq ($(CONFIG_WMG_PLATFORM_XRLINK), y)

ifeq ($(CONFIG_WMG_PROTOCOL_SOFTAP), y)
SRCS += src/os/xrlink/linkd/linkd_softap/linkd_softap.c
endif

ifeq ($(CONFIG_WMG_PROTOCOL_BLE), y)
SRCS += src/os/xrlink/linkd/linkd_ble/linkd_ble.c
LIBS += -lbtmg
LIBS += -lbluetooth
LIBS += -lbluetooth-internal
LIBS += -ljson-c -ldl -lm -lresolv
LIBS += -lshared-mainloop
endif

ifeq ($(CONFIG_WMG_PROTOCOL_JL6328), y)
SRCS += src/os/xrlink/linkd/linkd_jl6328/linkd_jl6328.c
LIBS += -ljson-c
endif

ifeq ($(CONFIG_WMG_PROTOCOL_XCONFIG), y)
INCLUDES += -I src/os/xrlink/linkd/lib/lib_xconfig
SRCS += src/os/xrlink/linkd/linkd_xconfig/linkd_xconfig.c
LIBS += -lcrypto
ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
    SRCS += ./src/os/xrlink/linkd/lib/lib_xconfig/libdecode_64.a
else
    ifeq ($(findstring riscv, $(CONFIG_ARCH)), riscv)
        SRCS += ./src/os/xrlink/linkd/lib/lib_xconfig/libdecode_riscv.a
    else
        SRCS += ./src/os/xrlink/linkd/lib/lib_xconfig/libdecode.a
    endif
endif
endif

ifeq ($(CONFIG_WMG_PROTOCOL_SOUNDWAVE), y)
INCLUDES += -I src/os/xrlink/linkd/lib/lib_soundwave
LIBS += -lasound -luci
SRCS += src/os/xrlink/linkd/linkd_soundwave/linkd_soundwave.c
ifeq ($(findstring glibc, $(CONFIG_LIBC)), glibc)
    LIBS += -lm
ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
    ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/glibc/aarch64/libADT.a
else
    ifeq ($(findstring riscv32, $(CONFIG_ARCH)), riscv32)
        ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/glibc/riscv32/libADT.a
    else
        ifeq ($(findstring riscv64, $(CONFIG_ARCH)), riscv64)
            ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/glibc/riscv64/libADT.a
        else
            ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/glibc/arm/libADT.a
        endif
    endif
endif
else
ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
    ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/musl/aarch64/libADT.a
else
    ifeq ($(findstring riscv32, $(CONFIG_ARCH)), riscv32)
        ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/musl/riscv32/libADT.a
    else
        ifeq ($(findstring riscv64, $(CONFIG_ARCH)), riscv64)
            ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/musl/riscv64/libADT.a
        else
            ADTLIB=./src/os/xrlink/linkd/lib/lib_soundwave/musl/arm/libADT.a
        endif
    endif
endif
endif
endif

ifeq ($(CONFIG_WMG_PROTOCOL_QRCODE), y)
INCLUDES += -I src/os/xrlink/linkd/lib/lib_qrcode
SRCS += src/os/xrlink/linkd/linkd_qrcode/linkd_qrcode.c
LIBS += -lzbar
endif

endif
############### Xrlink platform protocol ###############


LOCAL_CFLAGS = -D_GNU_SOURCE=1

ifeq ($(CONFIG_WMG_PLATFORM_LINUX), y)
ifeq ($(CONFIG_LINUX_4_9), y)
LOCAL_CFLAGS += -DLINUX_VERSION_4_9
endif
ifeq ($(CONFIG_LINUX_5_4), y)
LOCAL_CFLAGS += -DLINUX_VERSION_5_4
endif
ifeq ($(CONFIG_LINUX_5_10), y)
LOCAL_CFLAGS += -DLINUX_VERSION_5_10
endif
ifeq ($(CONFIG_LINUX_5_15), y)
LOCAL_CFLAGS += -DLINUX_VERSION_5_15
endif
ifeq ($(CONFIG_LINUX_6_6), y)
LOCAL_CFLAGS += -DLINUX_VERSION_6_6
endif
endif

ifeq ($(CONFIG_PACKAGE_kmod-net-xr819), y)
LOCAL_CFLAGS += -DWIRELESS_MODULE_XR819
endif
ifeq ($(CONFIG_PACKAGE_kmod-net-xr819s), y)
LOCAL_CFLAGS += -DWIRELESS_MODULE_XR819S
endif
ifeq ($(CONFIG_PACKAGE_kmod-net-xr829), y)
LOCAL_CFLAGS += -DWIRELESS_MODULE_XR829
endif
ifeq ($(CONFIG_PACKAGE_kmod-net-aic8800), y)
LOCAL_CFLAGS += -DWIRELESS_MODULE_AIC8800
endif
ifeq ($(CONFIG_PACKAGE_kmod-net-aic-usb-sdio), y)
LOCAL_CFLAGS += -DWIRELESS_MODULE_AIC8800
endif

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/lib
	-@mkdir -p $(CONFIG_PREFIX)/usr/include
	@cp ./include/*.h $(CONFIG_PREFIX)/usr/include

#use glibc libc
ifeq ($(LICHEE_CHIP), sun252iw1p1)
    ifeq ($(findstring glibc, $(CONFIG_LIBC)), glibc)
        ifeq ($(LICHEE_ARCH), riscv32)
            SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_riscv32_sun252iw1p1.a
        else ifeq ($(LICHEE_ARCH), riscv64ilp32)
            SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_riscv32_sun252iw1p1.a
        else ifeq ($(LICHEE_ARCH), riscv64)
            SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_riscv64_sun252iw1p1.a
        else
            $(error fatal error! $(LICHEE_ARCH) is not support by $(LICHEE_CHIP)!)
        endif
    else
        ifeq ($(LICHEE_ARCH), riscv32)
            SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_riscv32_sun252iw1p1.a
        else ifeq ($(LICHEE_ARCH), riscv64ilp32)
            SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_riscv32_sun252iw1p1.a
        else ifeq ($(LICHEE_ARCH), riscv64)
            SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_riscv64_sun252iw1p1.a
        else
            $(error fatal error! $(LICHEE_ARCH) is not support by $(LICHEE_CHIP)!)
        endif
    endif
else
    ifeq ($(findstring glibc, $(CONFIG_LIBC)), glibc)
        ifeq ($(findstring arm, $(CONFIG_ARCH)), arm)
            ifeq ($(CONFIG_SOFT_FLOAT), y)
                SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_arm_softft.a
            else
                SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_arm.a
            endif
        endif
        ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
            SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_aarch64.a
        endif
        ifeq ($(findstring riscv32, $(CONFIG_ARCH)), riscv32)
            SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_riscv32.a
        endif
        ifeq ($(findstring riscv64, $(CONFIG_ARCH)), riscv64)
            SRCS += ./src/os/linux/lib/glibc/libwpa_client_glibc_riscv64.a
        endif
    else #use musl libc
        ifeq ($(findstring arm, $(CONFIG_ARCH)), arm)
            ifeq ($(CONFIG_SOFT_FLOAT), y)
                #no added yet, need the corresponding tool chain to compile
                SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_arm_softft.a
            else
                SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_arm.a
            endif
        endif
        ifeq ($(findstring aarch64, $(CONFIG_ARCH)), aarch64)
            #no added yet, need the corresponding tool chain to compile
            SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_aarch64.a
        endif
        ifeq ($(findstring riscv32, $(CONFIG_ARCH)), riscv32)
            SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_riscv32.a
        endif
        ifeq ($(findstring riscv64, $(CONFIG_ARCH)), riscv64)
            SRCS += ./src/os/linux/lib/musl/libwpa_client_musl_riscv64.a
        endif
    endif
endif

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


$(target): $(SRCS) $(ADTLIB)
	$(CC) -fPIC -shared $(INCLUDES) $(LOCAL_CFLAGS) $(LDFLAGS) $(CFLAGS) $^ -o $@ $(LIBS)
	@cp $@ $(CONFIG_PREFIX)/usr/lib
	touch $(CONFVAR)

$(CONFVAR):
	rm -f $(target) .confvar*

all: install $(CONFVAR) $(target)

clean:
	rm -rf $(target) .confvar*
