#!/bin/sh

if [ -f "/tmp/ban_button" ];then
        touch /tmp/ban_button_wps
        return
fi

wps_enable=`uci get wireless.globals.wps_pbc`
if [ "$wps_enable" = "0" ]; then
	echo "WPS is disabled........" > /dev/console
	return
fi

if [ "$ACTION" = "released" -a "$SEEN" -ge 0 -a "$BUTTON" = "wps" ]; then
	echo "WPS Button Pressed........." > /dev/console

	/bin/wps.sh &
fi

return 0
