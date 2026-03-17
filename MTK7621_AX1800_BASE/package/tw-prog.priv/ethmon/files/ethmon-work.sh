#!/bin/sh

. /lib/network/config.sh
. /lib/functions/network.sh
. /lib/version.conf

#const value
var_file="/tmp/ethmon-variable"

#storage value
sv_port_status="$(cat $var_file 2>/dev/null | grep sv_port_status | cut -d'=' -f 2)"
sv_gateway="$(cat $var_file 2>/dev/null | grep sv_gateway | cut -d'=' -f 2)"

#current value
net_up=
net6_up=
gateway=""
wan_status=0
wan_port=$CONFIG_WAN_PORT
cur_wan_status='0'
gw_ip=""
bridge_port_status="down"
#
# IN this board, the wan port is auto detect
#return value:
# 0, DISCONNECT
# 1, LIMITED_CONNECTION
# 2, CONNECTING
# 3, CONNECTED
#

##wan_proto  Static DHCP DHCPPPPoE StaticPPPoE DynamicL2TP StaticL2TP DynamicPPTP StaticPPTP pppoe-wan pptp-vpn l2tp-vpn

check_ifname() {
	local ifname=$1
	local ret=$(ifconfig | grep -w "$ifname")
	if [ -n "$ret" ]; then
		echo "1"
	else
		echo "0"
	fi
}

check_network_status() {
	local __idx=1
	net_up=0
	net6_up=0
	gateway=""

	json_init
	local _data="$(ubus -t 2 call "network.interface.wan" status 2>/dev/null)"
	[ -z "$_data" ] && return 1
	json_load "$_data"

	json_get_var net_up up
	if [ "$net_up" -eq 1 ] ; then
		json_select route
		while json_get_type __tmp "$__idx" && [ "$__tmp" = object ]; do
			json_select "$((__idx++))"
			json_get_var __tmp target

			case "4/${__tmp}" in
			4/0.0.0.0)
				json_get_var gateway nexthop
				break;
				;;
			esac

			json_select ".."
		done
	fi
	
	json_init
	local _data="$(ubus -t 2 call "network.interface.wan6" status 2>/dev/null)"
	[ -z "$_data" ] && return 1
	json_load "$_data"

	local __idx=1
	json_get_var net6_up up
	if [ "$net6_up" -eq 1 ] ; then
	json_select ipv6-address
	while json_get_type __tmp "$__idx" && [ "$__tmp" = object ]; do
		json_select "$((__idx++))"
		json_get_var __tmp address

		if [ "X$__tmp" != "X" ] ; then
			net6_up=1
			return 1
		fi
		
		json_select ".."
	done
	fi
	net6_up=0
}

check_re_network_status() {
	local __idx=1
	net_up=0
	gateway=""

	json_init
	local _data="$(ubus -t 2 call "network.interface.lan" status 2>/dev/null)"
	[ -z "$_data" ] && return 1
	json_load "$_data"

	json_get_var net_up up
	[ "$net_up" -eq 0 ] && return 0

	json_select route
	while json_get_type __tmp "$__idx" && [ "$__tmp" = object ]; do
		json_select "$((__idx++))"
		json_get_var __tmp target

		case "4/${__tmp}" in
		4/0.0.0.0)
			json_get_var gateway nexthop
			return $?
			;;
		esac

		json_select ".."
	done
}

check_internet() {
	if [ ! -f "/var/run/domain-check-daemon.pid" ];then
		/usr/sbin/domain-check.sh &
	fi
#	wan_status=$(cat /var/wan_status 2>/dev/null)
	wan_status=3
}

check_network_connections() {
	# 0 : no port link up
	# 1 : port 1 link up
	# 2 : port 2 link up
	# 3 : all two ports link up
	# as defined by customer,when no link up port or all ports link up,WEB should show disconnect error
	#[ "x${wan_port}" == "x" -o "${wan_port}" == "0" -o "${wan_port}" == "3" ] && echo "0" >/var/wan_connections && 		return
	
	if [ -f /tmp/reset_wan_link ]; then
		return 
	fi
	
	#port_status=$(ethstt | grep "port $wan_port" | awk '{print $3}')
	port_status=$(swconfig dev switch0 port $wan_port get link | awk '{print $2}' | awk -F: '{print $2}')
	wan_proto=$(uci get network.wan.proto 2>/dev/null)
	wan_auto=$(uci get network.wan.auto 2>/dev/null)
	wan6_proto=$(uci get network.wan6.proto 2>/dev/null)
	if [ "$sv_port_status" != "$port_status" ]; then
		if [ "x$sv_port_status" != "x" ]; then
			sv_port_status="$port_status"
			(
				echo "" > /var/wan_status
				export PORT=$wan_port
				export EVENT="link"
				export STATE=$port_status
				hotplug-call switch
			)
		else
			sv_port_status="$port_status"
		fi
	elif [ "$port_status" = "down" ]; then
		[ "$net_up" -eq 1 ] && {
			(
				export PORT=$wan_port
				export EVENT="link"
				export STATE=$port_status
				hotplug-call switch
			)
		}
	fi
		
	if [ $port_status == "down" ]; then
		wan_status=0
		echo $wan_status >/var/wan_connections
		return 0
	fi

	#check vpn status
	local tw_proto=$(uci get network.wan.tw_proto 2>/dev/null)
	local vpn_auto=$(uci get network.vpn.auto 2>/dev/null)
	local wan6_auto_detect=$(uci get network.wan6.spec 2>/dev/null)
	local is_vpn=1
	local vpn_status=0

	#check proto
	#Static DHCP DHCPPPPoE StaticPPPoE DynamicL2TP StaticL2TP DynamicPPTP StaticPPTP pppoe-wan pptp-vpn l2tp-vpn

	case $tw_proto in
	DynamicL2TP | StaticL2TP)
		vpn_status=$(check_ifname l2tp-vpn)
		;;
	DynamicPPTP | StaticPPTP)
		vpn_status=$(check_ifname pptp-vpn)
		;;
	*)
		is_vpn=0
		;;
	esac

	if [ "$is_vpn" == "1" ]; then
	
		#echo "[LCC] check_network_connections : else vpn demand[$demand]  vpn_status[$vpn_status] vpn_auto[$vpn_auto] " >/dev/console
		pppoe_demand_status=`cat /tmp/ppp.status  2>/dev/null`
		demand=$(uci get network.vpn.demand)
		if [ $demand != "" ]; then
			demand=1
		else
			demand=0
		fi

		if [ "$vpn_status" == "0" -a "$net6_up" == "0" ]; then
			if [ "$vpn_auto" == "1" -a "$demand" == "0" ]; then
				wan_status=1
			else
				wan_status=2
			fi
		else
			if [ $demand == "1" -a "$pppoe_demand_status" == "down" ]; then   
				wan_status=1     
			else
				#if network status was 3 last time check,do not check it any more
				[ ${wan_status} -eq 3 ] && return 0
				check_internet
			fi
		fi
	elif [ $wan6_proto == "pppoe" ] || [ $wan_proto == "pppoe" ]; then 
		wan6_pppoe_mode=$(network.wan6.pppoe_mode 2>/dev/null)
		pppoe_status=$(check_ifname pppoe-wan 2>/dev/null)
		pppoev6_status=$(check_ifname pppoe-wan6 2>/dev/null)
		pppoe_demand_status=`cat /tmp/ppp.status  2>/dev/null`
		
		if [ "$wan6_auto_detect" == "sharepppoe" ]; then
			net6_up=$net_up
		fi
		
		#echo "[LCC] wan6_auto_detect[$wan6_auto_detect] net_up[$net_up] net6_up[$net6_up]  " >/dev/console
		
		#echo "[LCC] check_network_connections : pppe wan6_pppoe_mode[$wan6_pppoe_mode]  pppoe_status[$pppoe_status] pppoev6_status[$pppoev6_status] wan6_proto[$wan6_proto]" >/dev/console
			
		if [ $wan6_proto == "pppoe" ]; then
			#pppoe ipv4 ipv6 single session	
			demand=$(uci get network.wan.demand)
			if [ $demand != "" ]; then
				demand=1
			else
				demand=0
			fi
			
			if [ $pppoe_status == "1" -o $pppoev6_status == "1" -o "$net_up" -eq 1 ]; then
				if [ $demand == "1" -a "$pppoe_demand_status" == "down" ]; then 
					wan_status=1         
				else
					#if network status was 3 last time check,do not check it any more
					[ ${wan_status} -eq 3 ] && return 0
					check_internet
				fi
			else
				if [ $wan_auto == "1" -a $demand == "0" ]; then
					wan_status=1
				else
					wan_status=2
				fi
			fi
		else
			demand=$(uci get network.wan.demand)
			if [ $demand != "" ]; then
				demand=1
			else
				demand=0
			fi
			
			#ipv4 ipv6 sharepppoe session
			if [ $pppoe_status == "1" -o "$net6_up" -eq 1 ]; then
				if [ $demand == "1" -a "$pppoe_demand_status" == "down" ]; then
					wan_status=1	
				else
					#if network status was 3 last time check,do not check it any more
					[ ${wan_status} -eq 3 ] && return 0
					check_internet
				fi
			else
				if [ $wan_auto == "1" -a $demand == "0" ]; then
					wan_status=1
				else
					wan_status=2
				fi
			fi
		
		fi
	else
		#echo "[LCC] check_network_connections : else net_up[$net_up] net6_up[$net6_up]  gateway[$gateway] wan_proto[$wan_proto] wan_status[$wan_status]" >/dev/console
		
		if [ "$net_up" -eq 1 -o "$net6_up" -eq 1 ]; then
			if [ -z "$gateway" -a "$net6_up" -eq 0 ]; then
				wan_status=1
			else
				#if network status was 3 last time check,do not check it any more
				[ ${wan_status} -eq 3 ] && return 0
				check_internet
			fi
		else
			wan_status=2
		fi

	fi
	
	echo $wan_status >/var/wan_connections
}

store_variable() {
	echo "sv_port_status=$sv_port_status" >$var_file
	echo "sv_gateway=$sv_gateway" >>$var_file
}

main() {
	wan_status=$(cat /var/wan_connections 2>/dev/null)
	[ "x${wan_status}" == "x" ] && wan_status=0
	check_network_status
	check_network_connections
	store_variable
}

# call main function
main
