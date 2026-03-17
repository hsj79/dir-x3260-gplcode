#!/bin/sh

. /lib/network/config.sh
. /lib/functions.sh
. /lib/functions/network.sh

change_to_re() {

	uci set system.@system[0].isdefault=false
	uci commit system
	
	#rm auto lan/wan detect file and config,or ethmon will treat the port as wan port
	rm /tmp/link_ports.tmp
	uci delete network.autodetect
	uci commit network
	
	#set the athnewind to 0
	uci set wsplcd.config.ManageVAPInd=0
	uci set repacd.WiFiLink.ManageVAPInd=0
	uci set repacd.FrontHaulMgr.ManageFrontAndBackHaulsIndependently=0
	uci set wireless.@wifi-iface[0].athnewind=0
	uci set wireless.@wifi-iface[3].athnewind=0
	uci set wireless.@wifi-iface[4].athnewind=0
	uci set wireless.@wifi-iface[7].athnewind=0
	uci commit wsplcd
	uci commit repacd
	uci commit wireless
	
	#remove ebtable,so clients conneted to RE can get IP from CAP
	ebtables -F FORWARD
	ebtables -F INPUT
	rmmod ebtable_nat
	rmmod ebtable_filter
	rmmod ebtable_broute
	rmmod ebtables
	opkg remove kmod-ebtables-watchers
	opkg remove kmod-ebtables-ipv6
	opkg remove kmod-ebtables-ipv4
	opkg remove ebtables-utils
	opkg remove ebtables
	opkg remove kmod-ebtables
	
}

while [ $# -gt 0 ]
do
	case $1 in
		change_to_re)
			change_to_re
			;;
		*)
			;;
	esac
	shift
done

