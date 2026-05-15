#!/bin/sh
MODULES_DIR="/lib/modules/$(uname -r)"
BOOT_MEDIA="0"
mode=$(cat /sys/kernel/aglink_mode)
APP_DIR="/bin"
MOUNT_TIME=0
wlan_dev_path="/sys/devices/platform/xradio_device.0"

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

load_wlan() {
	local WLAN_MODULE_IS_READY=0
    echo "Loading WLAN module..."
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

	if [ -e "$wlan_dev_path" ]; then
		WLAN_MODULE_IS_READY=1
	else
		WLAN_MODULE_IS_READY=0
	fi

	if [ "$WLAN_MODULE_IS_READY" -eq 1 ]; then
		echo "wlan module is ready"
	else
		local timeout="3000"
		local cnt="0"
		while [ ! -e "$MODULES_DIR/v821_fmac.ko" ] && [ ! -e "$MODULES_DIR/v821_smac.ko" ]; do
			if [ $cnt -ge $timeout ]; then
				echo "check wireless module timeout"
				return
			fi
			let cnt=cnt+1
			usleep 10000
		done
		local elapsed_time=$(expr $cnt \* 10)
		echo "check wireless module $elapsed_time ms."

		if [ -f "$MODULES_DIR/v821_fmac.ko" ]; then
			echo "Found v821_fmac.ko, checking if it's loaded..."
			lsmod | grep -q 'v821_fmac' || { echo "Loading v821_fmac.ko..."; insmod "$MODULES_DIR/v821_fmac.ko"; }
		fi

		if [ ! -f "$MODULES_DIR/v821_fmac.ko" ] && [ -f "$MODULES_DIR/v821_smac.ko" ]; then
			echo "Found v821_smac.ko, checking if it's loaded..."
			lsmod | grep -q 'v821_smac' || {
			if [ "$mode" -eq 15 ]; then  # 15 is etf mode
				echo "Loading v821_smac.ko with etf_enable=1...";
				insmod "$MODULES_DIR/v821_smac.ko" etf_enable=1;
			else
				echo "Loading v821_smac.ko...";
				insmod "$MODULES_DIR/v821_smac.ko";
			fi
		}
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
