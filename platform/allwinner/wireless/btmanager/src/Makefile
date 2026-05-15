target = libbtmg.so

install:
	-@mkdir -p $(CONFIG_PREFIX)/usr/lib
	-@mkdir -p $(CONFIG_PREFIX)/usr/include
	@cp ./include/bt_manager.h $(CONFIG_PREFIX)/usr/include/bt_manager.h
	@cp ./include/bt_log.h $(CONFIG_PREFIX)/usr/include
	@cp ./include/bt_dev_list.h $(CONFIG_PREFIX)/usr/include

INCLUDES += -I . \
	-I ./include \
	-I $(STAGING_DIR)/usr/include \
	-I $(STAGING_DIR)/usr/include/glib-2.0 \
	-I $(STAGING_DIR)/usr/lib/glib-2.0/include/ \
	-I $(STAGING_DIR)/usr/include/gio-unix-2.0 \
	-I $(STAGING_DIR)/usr/include/dbus-1.0 \
	-I $(STAGING_DIR)/usr/lib/dbus-1.0/include

LIBS += -lbluetooth
ifeq ($(CONFIG_ENABLE_CLASSIC_BLUETOOTH), y)
LIBS += -lglib-2.0 -lgio-2.0 -lgobject-2.0 -lasound -ldbus-1
endif

ifeq ($(CONFIG_ENABLE_LE_BLUETOOTH), y)
LIBS += -lshared-mainloop
endif

SRC_ROOT=$(PKG_BUILD_DIR)/src

SRC += $(wildcard $(SRC_ROOT)/*.c)
SRC += $(wildcard $(SRC_ROOT)/log/*.c)
SRC += $(wildcard $(SRC_ROOT)/platform/*.c)
SRC += $(wildcard $(SRC_ROOT)/device/bt_adapter.c)

ifeq ($(CONFIG_ENABLE_CLASSIC_BLUETOOTH), y)
SRC += $(wildcard $(SRC_ROOT)/common/*.c)
SRC += $(wildcard $(SRC_ROOT)/device/*.c)
SRC += $(wildcard $(SRC_ROOT)/shared/*.c)
SRC += $(wildcard $(SRC_ROOT)/a2dp/*.c)
SRC += $(wildcard $(SRC_ROOT)/avrcp/*.c)
SRC += $(wildcard $(SRC_ROOT)/spp/*.c)
SRC += $(wildcard $(SRC_ROOT)/hfp/*.c)
endif

# ifeq ($(CONFIG_ENABLE_LE_BLUETOOTH), y)
# SRC += $(wildcard $(SRC_ROOT)/gatt/*.c)
# endif
ifeq ($(CONFIG_ENABLE_LE_BLUETOOTH), y)
    SRC += $(wildcard $(SRC_ROOT)/gatt/bt_le5_hci.c)
    SRC += $(wildcard $(SRC_ROOT)/gatt/bt_le_hci.c)
    SRC += $(wildcard $(SRC_ROOT)/gatt/bt_mainloop.c)
    SRC += $(wildcard $(SRC_ROOT)/gatt/bt_gatt_db.c)
    ifeq ($(CONFIG_ENABLE_GATT_CLIENT), y)
        SRC += $(SRC_ROOT)/gatt/bt_gattc_conn.c
        SRC += $(SRC_ROOT)/gatt/bt_gatt_client.c
    endif
    ifeq ($(CONFIG_ENABLE_GATT_SERVER), y)
        SRC += $(SRC_ROOT)/gatt/bt_gatts_conn.c
        SRC += $(SRC_ROOT)/gatt/bt_gatt_server.c
    endif
endif

OBJ=$(patsubst %.c,%.o,$(SRC))

####################################################################
all: install $(target)
$(target):$(SRC)
	 $(CC) $(BT_EXT_CFLAG) -fPIC -g -shared -DOS_NET_LINUX_OS $(CFLAGS) $(INCLUDES) $(CPPFLAGS) $(LDFLAGS) $(LIBS) $^ -o $@
	 cp $@ $(CONFIG_PREFIX)/usr/lib

.PHONY:clean
clean:
	rm -rf $(target)
