#!/bin/sh

. /lib/network/config.sh
. /lib/functions/network.sh
. /usr/sbin/wannet-check.sh
. /lib/version.conf

udhcpc_pid="/var/run/udhcpc-br-lan.pid"
apcli_wps_file="/var/wpsstatus/apcli_statusing"
wire_port_file="/tmp/wire_port_status"
apcli_interface_2g=$APCLI_IF_2G
apcli_interface_5g=$APCLI_IF_5G
var_file="/tmp/ethmon-variable"
var_file_new="/tmp/ethmon-variable_new"
wan_status=0

if [ $CHIP_ID_2G = "MT7622" ]; then
status_file_2="/proc/apcli_assoc_7622/iwconfig_assoc_flag_2g_7622"
disconnect_file_2="/proc/apcli_disconnect_7622/wlstatus_disconnect_flag_2g_7622"
else
status_file_2="/proc/apcli_assoc/iwconfig_assoc_flag_2g"
disconnect_file_2="/proc/apcli_assoc/wlstatus_disconnect_flag_2g"
fi

status_file_5="/proc/apcli_assoc/iwconfig_assoc_flag_5g"
disconnect_file_5="/proc/apcli_disconnect/wlstatus_disconnect_flag_5g"
renew_dhcp(){
	kill -USR1 $(cat $udhcpc_pid)
}

release_dhcp(){
	kill -USR2 $(cat $udhcpc_pid)
}

check_apcli_status(){ 
	if [ -f "/var/scan_uplink" ]; then
		return
	fi
	local renew_falg=0
	local release_flag=0
	local apcli_new_status="0"     
	apcli_enable_2=$(uci -q get wireless.$apcli_interface_2g.apcli_enable)
	apcli_enable_5=$(uci -q get wireless.$apcli_interface_5g.apcli_enable)
	apcli_ssid_2=$(uci -q get wireless.$apcli_interface_2g.apcli_ssid)
	apcli_ssid_5=$(uci -q get wireless.$apcli_interface_5g.apcli_ssid)
	apcli_old_status=$(uci get wireless.apcli0.apcli_status 2>/dev/null)
	#echo "apcli_old_status:"$apcli_old_status > /dev/console   
	if [ $apcli_enable_5 -eq "1" ] && [ "x"$apcli_ssid_5 != "x" ];then
			iwpriv $apcli_interface_5g show assoc
			apcli_new_status="$(cat $status_file_5 2>/dev/null | cut -d'=' -f 2)"
			echo "5g apcli_new_status:"$apcli_new_status
	fi                                                       
	if [ $apcli_enable_2 -eq "1" ] && [ "x"$apcli_ssid_2 != "x" ];then
			iwpriv $apcli_interface_2g show assoc                          
			apcli_new_status="$(cat $status_file_2 2>/dev/null | cut -d'=' -f 2)"
			echo "2g apcli_new_status:"$apcli_new_status
	fi                                                                   
																		 
	# echo "apcli_new_status:"$apcli_new_status > /dev/console          
	if [ $apcli_new_status != "1" ] ; then
			if [ "x"$apcli_old_status == "x1" ]; then
					echo "lose connect, release_dhcp" > /dev/console            
					#release_dhcp
					release_flag=1
			fi                                                        
	fi                                                                         
																			   
	if [ $apcli_new_status == "1" ] ; then
			if [ "x"$apcli_old_status != "x1" ]; then
					echo "get connect, renew_dhcp" > /dev/console
					#renew_dhcp 
					renew_falg=1
			elif [ $apcli_enable_5 -eq "1" ] && [ "x"$apcli_ssid_5 != "x" ] && [ "x""$(cat $disconnect_file_5 2>/dev/null | cut -d'=' -f 2)" == "x1" ]; then
					echo "5g disconnect and reconnect, renew_dhcp" > /dev/console
					#renew_dhcp
					renew_falg=1
			elif [ $apcli_enable_2 -eq "1" ] && [ "x"$apcli_ssid_2 != "x" ] && [ "x""$(cat $disconnect_file_2 2>/dev/null | cut -d'=' -f 2)" == "x1" ]; then
					echo "2g disconnect and reconnect, renew_dhcp" > /dev/console
					#renew_dhcp
					renew_falg=1
			fi		
	
			echo 0 > $disconnect_file_2
			echo 0 > $disconnect_file_5
	fi                                                             
	uci set wireless.apcli0.apcli_status=$apcli_new_status        
	uci commit wireless
	[ "$release_flag" = "1" ] && {
		rm -f /var/wan_status
		wan_status=0
		release_dhcp
		renew_dhcp
	}
	[ "$renew_falg" = "1" ] && {
		rm -f /var/wan_status
		wan_status=1
		renew_dhcp
	}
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
	gw_ip=`route -n | grep ^0.0.0.0 | grep br-lan | awk '{print $2}'`
	if [ "x$gw_ip" == "x" ]; then
		renew_dhcp
	else
		ping -c1 -W3 $gw_ip 2>/dev/null 1>&2
		ret=$?
		if [ $ret != 0 ]; then
			renew_dhcp
		#else
		#	echo 3 > /var/wan_status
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
		#	echo 3 > /var/wan_status
		fi
	fi
}

check_wire_port_status(){
	has_port_up=0
	has_change=0
	echo "" > $var_file_new
		
	for port_num in 0 1 2 3 4
	do
		flag=0
		port_status=$(swconfig | grep "port $port_num" | awk '{print $3}')
		sv_port_status="$(cat $var_file 2>/dev/null | grep sv_port_${port_num}_status | cut -d'=' -f 2)"
		
		
		[ "$port_status" == "up" ] && {
			flag=1
			has_port_up=1
		}
			
		[ "$port_status" != "$sv_port_status" ] && {
			rm -f /var/wan_status
			has_change=1
		}
		
		echo "sv_port_${port_num}_status=$port_status" >> $var_file_new

		#if [ "$CONFIG_WAN_PORT" = "0" ]; then
		#	if [ "$port_num" = "0" ]; then
		#		echo $flag > /sys/class/net/eth1/carrier
		#	else
		#		echo $flag > /sys/class/net/eth0.${port_num}/carrier
		#	fi
		#else
		#	if [ "$port_num" = "4" ]; then
		#		echo $flag > /sys/class/net/eth1/carrier
		#	else
		#		num=`expr $port_num + 1`
		#		echo $flag > /sys/class/net/eth0.${num}/carrier
		#	fi
		#fi
	done
	cat $var_file_new > $var_file

	apcli_status=$(uci get wireless.apcli0.apcli_status)
	[ $apcli_status == "1" ] && {
		[ "${wan_status}#" != "3#" ] && check_internet
		return
	}
	[ -f /tmp/reset_phy ] && return
	
	[ "${has_port_up}#" == "1#" -a "${has_change}#" == "1#" ] && {
		renew_dhcp
		wan_status=1
	}
	
	[ "${has_port_up}#" == "0#" -a "${has_change}#" == "1#" ] && {
		release_dhcp
		renew_dhcp
		wan_status=0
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
}

network_mode=$(uci -q get network.globals.network_mode)
[ "$network_mode" == "repeater" ] && {
	wan_status=$(cat /var/wan_connections 2>/dev/null)
	[ "x${wan_status}" == "x" ] && wan_status=0
	[ ! -f $apcli_wps_file ] && check_apcli_status
	check_wire_port_status
	store_variable
}
