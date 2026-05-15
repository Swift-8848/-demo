#!/bin/sh

MODULES_DIR="/lib/modules/`uname -r`"

[ -f $MODULES_DIR/v821_fmac.ko ] && insmod $MODULES_DIR/v821_fmac.ko

get_deviceid() {

    mac=$(ifconfig wlan0 | grep HWaddr | awk '{print $5}')
#     formatted_mac=${mac:10:4}
#     dev_id=$(printf "%d\n" "0x$formatted_mac")
    echo "$mac"
}

deviceid=$(get_deviceid)

demo_video_webrtc $deviceid -s0 1280x720 -sfps 15 -dfps 15 -f0 0 -vn 0 -pf 12 -sp 1 -b0 1500000 -cs 3 -vb 4 -ms_def 1 &
