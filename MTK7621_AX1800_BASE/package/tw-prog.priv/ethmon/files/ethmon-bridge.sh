#!/bin/sh

. /lib/network/config.sh
. /lib/functions/network.sh
. /usr/sbin/wannet-check.sh
. /lib/version.conf

wan_port=$CONFIG_WAN_PORT
wan_status=0
var_file="/tmp/ethmon-variable"
var_file_new="/tmp/ethmon-variable_new"
udhcpc_pid="/var/run/udhcpc-br-lan.pid"

renew_dhcp(){
	kill -USR1 $(cat $udhcpc_pid)
}

release_dhcp(){
	kill -USR2 $(cat $udhcpc_pid)
}

check_interface(){
	gw_ip=`route -n | grep ^0.0.0.0 | grep br-lan | awk '{print $2}'`
	if [ "x$gw_ip" == "x" ]; then
		wan_status=1
	else
		ping -c1 -W3 $gw_ip 2>/dev/null 1>&2
		ret=$?
		if [ $ret == 0 ]; then
			cur_wan_status='3'
		else
			cur_wan_status='1'
		fi
	fi
}

check_internet() {
	[ -f "/var/wan_status" ] && {
		wan_status=$(cat /var/wan_status 2>/dev/null)
		[ "${wan_status}#" == "3#" ] && return
	}

	if [ ! -f "/var/run/wannet-check-daemon.pid" ];then
		rm -f /var/wan_status
		wannet_check &
	fi
}

check_gateway(){
	[ -f "/var/wan_status" ] && {
		wan_status=$(cat /var/wan_status 2>/dev/null)
		[ "${wan_status}#" == "3#" ] && return
	}
	
	gw_ip=`route -n | grep ^0.0.0.0 | grep br-lan | awk '{print $2}'`
	if [ "x$gw_ip" == "x" ]; then
		renew_dhcp
	else
		ping -c1 -W3 $gw_ip 2>/dev/null 1>&2
		ret=$?
		if [ $ret != 0 ]; then
			renew_dhcp
		else
			echo 3 > /var/wan_status
		fi
	fi
}
check_gateway_static(){
	[ -f "/var/wan_status" ] && {
		wan_status=$(cat /var/wan_status 2>/dev/null)
		[ "${wan_status}#" == "3#" ] && return
	}

	gw_ip=`route -n | grep ^0.0.0.0 | grep br-lan | awk '{print $2}'`
	if [ "x$gw_ip" == "x" ]; then
		uci set dhcp.lan.ignore=0
		uci commit dhcp
		/etc/init.d/dnsmasq restart
	else
		ping -c1 -W3 $gw_ip 2>/dev/null 1>&2
		ret=$?
		if [ $ret != 0 ]; then
			uci set dhcp.lan.ignore=0
			uci commit dhcp
			/etc/init.d/dnsmasq restart
		else
			uci set dhcp.lan.ignore=1
			uci commit dhcp
			/etc/init.d/dnsmasq restart
			echo 3 > /var/wan_status
		fi
	fi
}

check_bridge_mode(){

	has_port_up=0
	has_change=0
	echo "" > $var_file_new
		
	for port_num in 0 1 2 3 4
	do
		port_status=$(swconfig | grep "port $port_num" | awk '{print $3}')
		sv_port_status="$(cat $var_file 2>/dev/null | grep sv_port_${port_num}_status | cut -d'=' -f 2)"
		
		
		[ "$port_status" == "up" ] && {
				has_port_up=1
		}
			
		[ "$port_status" != "$sv_port_status" ] && {
			rm -f /var/wan_status
			has_change=1
		}
		
		echo "sv_port_${port_num}_status=$port_status" >> $var_file_new
	done
	
	
	[ "${has_port_up}#" == "1#" -a "${has_change}#" == "1#" ] && {
		wan_led_net_off
		renew_dhcp
		wan_status=1
	}
	
	[ "${has_port_up}#" == "0#" -a "${has_change}#" == "1#" ] && {
		release_dhcp
		wan_status=0
		wan_led_off
	}
	
	[ "${has_port_up}#" == "1#" ] && {
		if [ "${wan_status}#" != "3#" ]; then
			check_internet
			lan_proto=$(uci -q get network.lan.proto)
			lan_ignore=$(uci -q get dhcp.lan.ignore)
			if [ "${lan_proto}#" == "static#" ]; then
				check_gateway_static
			else
				[ $lan_ignore == "1" ] && check_gateway
			fi
		fi
	}
}

store_variable() {
	echo $wan_status > /var/wan_connections
	cat $var_file_new > $var_file
	echo "sv_gateway=$sv_gateway" >> $var_file
}

network_mode=$(uci -q get network.globals.network_mode)
[ "$network_mode" == "bridge" ] && {
	wan_status=$(cat /var/wan_connections 2>/dev/null)
	[ "x${wan_status}" == "x" ] && wan_status=0
	check_bridge_mode
	store_variable
}
