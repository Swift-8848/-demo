#!/bin/sh
MODULES_DIR="/lib/modules/$(uname -r)"
BOOT_MEDIA="0"
mode=$(cat /sys/kernel/aglink_mode)
APP_DIR="/bin"
MOUNT_TIME=0
WLAN_MODULE_NAME_0="aic8800_bsp"
WLAN_MODULE_NAME_1="aic8800_fdrv"

echo "Current mode: $mode"
echo "Modules directory: $MODULES_DIR"
ulimit -c unlimited
echo /mnt/UDISK/coredump-%e-%p-%s-%t > /proc/sys/kernel/core_pattern

user_data_access() {
    echo "Loading user_data_access..."
    case "$(sed 's/ /\n/g' /proc/cmdline | awk -F= '/^root=/{print $2}')" in
    /dev/mtdblock*)
        echo "Boot media is nor"
        BOOT_MEDIA="0"
        APP_DIR="/mnt/UDISK/data/usr/sbin"
        ;;
    /dev/mmcblk*)
        echo "Boot media is sdnand"
        BOOT_MEDIA="1"
        APP_DIR="/bin"
        ;;
    *)
        echo "Boot media is unknow"
        ;;
    esac
    local timeout="3000"
    local cnt="0"
    while [ ! -e "$APP_DIR" ] ; do
        if [ $cnt -ge $timeout ]; then
            echo "check "$APP_DIR" timeout"
            return
        fi
        let cnt=cnt+1
        usleep 10000
    done
    MOUNT_TIME=$(expr $cnt \* 10)
    echo "check "$APP_DIR" $MOUNT_TIME ms."

}

is_module_loaded() {
    local mod_name="$1"
    lsmod | grep -qE "^${mod_name}\s+"
}

load_wlan() {
	echo "Loading WLAN module(AIC8800)..."
    case "$(sed 's/ /\n/g' /proc/cmdline | awk -F= '/^root=/{print $2}')" in
    /dev/mtdblock*)
        echo "Boot media is nor"
        BOOT_MEDIA="0"
        MODULES_DIR="/mnt/UDISK/data/lib/modules/$(uname -r)"
        APP_DIR="/mnt/UDISK/data/usr/sbin"
        ;;
    /dev/mmcblk*)
        echo "Boot media is sdnand"
        BOOT_MEDIA="1"
        MODULES_DIR="/lib/modules/$(uname -r)"
        APP_DIR="/bin"
        ;;
    *)
        echo "Boot media is unknow"
        ;;
    esac
    local timeout="3000"
    local cnt="0"
	echo "$WLAN_MODULE_NAME_0.ko"
	while [ ! -e "$MODULES_DIR/v861_fmac.ko" ] && ([ ! -e "$MODULES_DIR/$WLAN_MODULE_NAME_0.ko" ] || [ ! -e "$MODULES_DIR/$WLAN_MODULE_NAME_1.ko" ]); do
        if [ $cnt -ge $timeout ]; then
            echo "check wireless module timeout"
            return
        fi
        let cnt=cnt+1
        usleep 10000
    done
    local elapsed_time=$(expr $cnt \* 10)
    echo "check wireless module $elapsed_time ms."

    if [ -f "$MODULES_DIR/v861_fmac.ko" ]; then
        echo "Found v861_fmac.ko, checking if it's loaded..."
        lsmod | grep -q 'v861_fmac' || { echo "Loading v861_fmac.ko..."; insmod "$MODULES_DIR/v861_fmac.ko"; }
    fi

    if [ -f "$MODULES_DIR/$WLAN_MODULE_NAME_0.ko" ] && [ -f "$MODULES_DIR/$WLAN_MODULE_NAME_1.ko" ]; then
        echo "Found $WLAN_MODULE_NAME_0.ko and $WLAN_MODULE_NAME_1.ko, checking if it's loaded..."

		if [ "$mode" -eq 15 ]; then  # 15 is etf mode
			echo "todo. Loading wlan module ko with enable etf.";
		else
			if is_module_loaded "$WLAN_MODULE_NAME_0" && is_module_loaded "$WLAN_MODULE_NAME_1"; then
				:
			fi

			if is_module_loaded "$WLAN_MODULE_NAME_0" && ! is_module_loaded "$WLAN_MODULE_NAME_1"; then
				echo "Loading $WLAN_MODULE_NAME_1.ko ..."
				insmod "$MODULES_DIR/$WLAN_MODULE_NAME_1.ko" || {
					echo "Loading $WLAN_MODULE_NAME_1.ko failed!"
					exit 1
				}
				echo "Loading $WLAN_MODULE_NAME_1.ko successfully!"
			fi

			if ! is_module_loaded "$WLAN_MODULE_NAME_0" && ! is_module_loaded "$WLAN_MODULE_NAME_1"; then
				echo "Loading $WLAN_MODULE_NAME_0.ko and $WLAN_MODULE_NAME_1.ko ..."
				insmod "$MODULES_DIR/$WLAN_MODULE_NAME_0.ko" || {
					echo "Loading $WLAN_MODULE_NAME_0.ko failed!"
					exit 1
				}
				echo "Loading $WLAN_MODULE_NAME_0.ko successfully!"

				insmod "$MODULES_DIR/$WLAN_MODULE_NAME_1.ko" || {
					echo "Loading $WLAN_MODULE_NAME_1.ko failed!"
					exit 1
				}
				echo "Loading $WLAN_MODULE_NAME_1.ko successfully!"
			fi

			if ! is_module_loaded "$WLAN_MODULE_NAME_0" && is_module_loaded "$WLAN_MODULE_NAME_1"; then
				:
			fi
		fi
    fi
}

execute_if_exists() {
    if [ -f "$1" ]; then
        if [ $# -ge 2 ]; then
            echo "Executing $1 $2..."
            "$1" "$2" &
        else
            echo "Executing $1..."
            "$1" &
        fi
    else
        echo "File $1 does not exist, skipping execution."
    fi
}

case "$mode" in
    0)
        user_data_access
        execute_if_exists "$APP_DIR/ai_glass_photo"
        ;;
    1|10)
        user_data_access
        execute_if_exists "$APP_DIR/ai_glass_video"
        ;;
    2)
        load_wlan  # Loading WLAN module for mode 2
        execute_if_exists "$APP_DIR/ai_glass_download"
        ;;
    3)
        load_wlan  # Loading WLAN module for mode 3
        execute_if_exists "$APP_DIR/ai_glass_ota" $BOOT_MEDIA
        ;;
    4)
        echo "AI mode no need app."
        ;;
    5|7)
        user_data_access
        execute_if_exists "$APP_DIR/ai_glass_normal"
        ;;
    6)
        user_data_access
        execute_if_exists "$APP_DIR/ai_glass_audio"
        ;;
    8)
        load_wlan  # Loading WLAN module for mode 8
        execute_if_exists "$APP_DIR/ai_glass_livestream"
        ;;
    9)
        user_data_access
        execute_if_exists "$APP_DIR/ai_glass_aov"
        ;;
    11)
        user_data_access
        execute_if_exists "$APP_DIR/ai_glass_video_preview"
        ;;
    15)
        load_wlan  # Loading WLAN module for mode 15
        echo "Only load_wlan for ETF Test!"
        ;;
    *)
        echo "Unknown mode: $mode. No action taken."
        ;;
esac
