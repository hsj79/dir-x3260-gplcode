#!/bin/sh

. /lib/network/config.sh
. /lib/functions/network.sh

#const value
check_interval=3

while true; do
	network_mode=$(uci -q get network.globals.network_mode)
	
	[ "$network_mode" == "router" ] && /usr/sbin/ethmon-work.sh
	
	[ "$network_mode" == "bridge" ] && /usr/sbin/ethmon-bridge.sh
	
	[ "$network_mode" == "repeater" ] && /usr/sbin/ethmon-repeater.sh
	
	/usr/sbin/fota_monitor.sh

    sleep $check_interval
done
