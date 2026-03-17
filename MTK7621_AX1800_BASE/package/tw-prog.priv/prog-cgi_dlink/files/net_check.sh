#!/bin/sh

. /lib/network/config.sh
. /lib/functions.sh
. /lib/functions/network.sh

#
# IN this board, the wan port is in port 1
#return value:
# 0, DISCONNECT
# 1, LIMITED_CONNECTION
# 2, CONNECTING
# 3, CONNECTED
#
wan_status()
{
	local status=$(cat /var/wan_connections 2>/dev/null)
	[ "x$status" = "x" ] && status=0;
	echo "$status"
}

#just a wrapper for setup_switch
setup_wan_speed()
{
	setup_switch() { return 0; }
	include /lib/network

	setup_switch
}


wan_detect()
{
	local ret
	
	rm -f /var/DhcpDetect /var/PPPoEDetect 2>/dev/null
	
	wanif=$(uci get network.wan.ifname 2>/dev/null)

	touch /var/detect_wan_port
	
	ret=$(udhcpc -n -q -s /bin/true -t 3 -i $wanif 2>&1)
	echo $ret|grep obtained 2>/dev/null 1>&2
	[ "$?" -eq 0 ] && touch /var/DhcpDetect
	
	ret=$(pppoe-discovery -I $wanif 2>&1)
	echo $ret | grep "Detect pppoe server" 2>/dev/null 1>&2
	if [ "$?" -eq  0 ]; then
		touch /var/PPPoEDetect
	fi
	rm -f /var/detect_wan_port
	
	return 0
}

renew_lan() {
	renew_vlan() { return 0; }
	include /lib/network

	renew_vlan 1
}

remove_ebtables(){
	#remove ebtable for CAP mode to improve performance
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

change_wan_port() {
	#change the vlan port according to the detect result
	#to ensure eth0.1 is lan and eth0.2 is wan
	wan_port=$(uci get network.autodetect.wanport 2>/dev/null)
	lan_port=$(uci get network.autodetect.lanport 2>/dev/null)
	if [ "x${wan_port}" == "x" -o "x${lan_port}" == "x" ]; then
		uci set network.autodetect.wanport=1
		uci set network.autodetect.lanport=2
		wan_port=1
		lan_port=2
	fi
	
	wanif=$(uci get network.wan.ifname 2>/dev/null)
	if [ "${wanif}" == "eth0.1" ]; then
		uci set network.@switch_vlan[0].ports="0t ${wan_port}"
		uci set network.@switch_vlan[1].ports="0t ${lan_port}"
	else
		uci set network.@switch_vlan[1].ports="0t ${wan_port}"
		uci set network.@switch_vlan[0].ports="0t ${lan_port}"
	fi
	uci set network.lan.ifname="eth0.1"
	uci commit network
}

while [ $# -gt 0 ]
do
	case $1 in
		wan_status)
			wan_status
			;;
		setup_wan_speed)
			setup_wan_speed
			;;
		wan_detect)
			wan_detect
			;;
		renew_lan)	
			renew_lan
			;;
		change_wan_port)	
			change_wan_port
			;;
		remove_ebtables)	
			remove_ebtables
			;;
		*)
			;;
	esac
	shift
done

