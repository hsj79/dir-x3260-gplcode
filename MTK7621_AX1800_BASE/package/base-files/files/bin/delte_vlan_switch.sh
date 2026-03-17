#!/bin/sh

mode=$1

if [ "$mode" = "add_lan_vlan" ] ; then
	uci set network.lan.ifname='eth0 eth0.1 eth0.2 eth0.3 eth0.4'
	uci set system.@system[0].delLanVlan=0
	[ ! -f "/private/factory_mode" ] && {
		uci set network.@switch_vlan[0].ports='1 2 3 4 6'
		uci set network.@switch_vlan[1].ports='0 5'
		uci set network.wan.ifname='eth1'
	}
	uci commit 
	/etc/init.d/network restart
fi


if [ "$mode" = "del_lan_vlan" ] ; then
	uci set network.lan.ifname='eth0'
	uci set system.@system[0].delLanVlan=1
	[ ! -f "/private/factory_mode" ] && {
		uci set network.@switch_vlan[0].ports='0 1 2 3 4 6'
		uci set network.@switch_vlan[1].ports='5'
		uci set network.lan.ifname='eth0 eth1'
		uci set network.wan.ifname=''
	}
	uci commit 
	/etc/init.d/network restart
fi
                  
echo "delte_vlan_switch.sh <mode>"
exit 1
