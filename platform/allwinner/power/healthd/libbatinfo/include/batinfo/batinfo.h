/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#ifndef BATINFO_H
#define BATINFO_H

#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

#ifdef BROADCAST_INFO
#include <dbus/dbus.h>
#endif

#if 0
#define TLOGD(fmt, arg...)		printf("DEBUG:[%s:%u] " fmt"", __FUNCTION__, __LINE__, ##arg)
#define TLOGI(fmt, arg...)		printf("INFO:[%s:%u] " fmt"", __FUNCTION__, __LINE__, ##arg)
#define TLOGV(fmt, arg...)		printf("VERBOSE:[%s:%u] " fmt"", __FUNCTION__, __LINE__, ##arg)
#else
#define TLOGD(fmt, arg...)
#define TLOGI(fmt, arg...)
#define TLOGV(fmt, arg...)
#endif

#define TLOGE(fmt, arg...)		printf("ERR:[%s:%u] " fmt"", __FUNCTION__, __LINE__, ##arg)

enum {
	BATTERY_STATUS_UNKNOWN = 1,
	BATTERY_STATUS_CHARGING = 2,
	BATTERY_STATUS_DISCHARGING = 3,
	BATTERY_STATUS_NOT_CHARGING = 4,
	BATTERY_STATUS_FULL = 5,
};

enum {
	BATTERY_HEALTH_UNKNOWN = 1,
	BATTERY_HEALTH_GOOD = 2,
	BATTERY_HEALTH_OVERHEAT = 3,
	BATTERY_HEALTH_DEAD = 4,
	BATTERY_HEALTH_OVER_VOLTAGE = 5,
	BATTERY_HEALTH_UNSPECIFIED_FAILURE = 6,
	BATTERY_HEALTH_COLD = 7,
};

typedef enum {
	BATINFO_AC_PRESENT = 0x01,
	BATINFO_USB_PRESENT = 0x02,
	BATINFO_BAT_PRESENT = 0x04,
	BATINFO_BAT_STATUS = 0x08,
	BATINFO_BAT_HEALTH = 0x10,
	BATINFO_BAT_CAPACITY = 0x20,
	BATINFO_BAT_VOLTAGE = 0x40,
	BATINFO_BAT_CURRENT = 0x80,
	BATINFO_BAT_TEMP = 0x100,
	BATINFO_BAT_LOW_CAPACITY_WARNING = 0x200,
	BATINFO_IC_OVER_TEMP_WARNING = 0x400,
	__BATINFO_MAX,
} BATINFO_ITEM;

struct BatteryProperties {
	bool chargerAcOnline;
	bool chargerUsbOnline;
	bool batteryPresent;
	int batteryStatus;
	int batteryHealth;
	int batteryLevel;
	int batteryVoltage;
	int batteryCurrentNow;
	int batteryTemperature;
	bool batteryLowCapWarn;
	bool batteryOverTempWarn;
};

struct sysfsStringEnumMap {
	const char *s;
	int val;
};

int mapSysfsString(const char *str, struct sysfsStringEnumMap map[]);

bool batinfo_get_usb_present(char *node);
bool batinfo_get_ac_present(char *node);
bool batinfo_get_bat_present(char *node);
int batinfo_get_bat_status(char *node);
int batinfo_get_bat_health(char *node);
int batinfo_get_bat_capacity(char *node);
int batinfo_get_bat_capacity_alert_level1(char *node);
int batinfo_get_bat_capacity_alert_level2(char *node);
int batinfo_get_bat_voltage(char *node);
int batinfo_get_bat_current(char *node);
int batinfo_get_bat_temp(char *node);
int batinfo_get_ic_temp(char *node);
int batinfo_get_all(struct BatteryProperties *props, char *usbNode,
		char *acNode, char *batteryNode);

#ifdef BROADCAST_INFO
DBusConnection *batinfo_dbus_bus_get(void);
int batinfo_get_change(DBusConnection *conn,
			DBusMessage *msg,
			struct BatteryProperties *props,
			unsigned int *change);
#endif

#ifdef __cplusplus
}
#endif
#endif 	/* BATINFO_H */
