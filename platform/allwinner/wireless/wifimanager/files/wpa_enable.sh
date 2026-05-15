#!/bin/sh

tab=$(printf '\t')

if [ $1 == "enable" ];then
	sed -i '/disabled=1/d' $2
	echo "auto reconnect set to enable"
fi

if [ $1 == "disable" ];then
	sed -i '/disabled=1/d' $2
	sed -i "/network={/a\\${tab}disabled=1" $2
	echo "auto reconnect set to disable"
fi
