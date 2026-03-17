#!/bin/sh
# 6rd.sh - IPv6-in-IPv4 tunnel backend
# Copyright (c) 2010-2012 OpenWrt.org

[ -n "$INCLUDE_ONLY" ] || {
	. /lib/functions.sh
	. /lib/functions/network.sh
	. ../netifd-proto.sh
	init_proto "$@"
}

gen_eui_addr() {
        local prefix="$1"
        local mac="$2"
        local oIFS="$IFS"; IFS=":"; set -- $mac; IFS="$oIFS"

        printf "$prefix%02x%s:%sff:fe%s:%s%s" $((0x$1 ^ 2)) $2 $3 $4 $5 $6
}

proto_6rd_setup() {
	local cfg="$1"
	local iface="$2"
	local link="6rd-$cfg"

	local mtu df ttl tos ipaddr peeraddr ip6prefix ip6prefixlen ip4prefixlen tunlink zone HubSpokeMode
	json_get_vars mtu df ttl tos ipaddr peeraddr ip6prefix ip6prefixlen ip4prefixlen tunlink zone HubSpokeMode

	[ -z "$ip6prefix" -o -z "$peeraddr" ] && {
		proto_notify_error "$cfg" "MISSING_ADDRESS"
		proto_block_restart "$cfg"
		return
	}

	( proto_add_host_dependency "$cfg" "$peeraddr" "$tunlink" )

	[ -z "$ipaddr" ] && {
		local wanif="$tunlink"
		if [ -z $wanif ] && ! network_find_wan wanif; then
			proto_notify_error "$cfg" "NO_WAN_LINK"
			return
		fi

		if ! network_get_ipaddr ipaddr "$wanif"; then
			proto_notify_error "$cfg" "NO_WAN_LINK"
			return
		fi
	}

	# Determine the relay prefix.
	local ip4prefixlen="${ip4prefixlen:-0}"
	local ip4prefix=$(ipcalc.sh "$ipaddr/$ip4prefixlen" | grep NETWORK)
	ip4prefix="${ip4prefix#NETWORK=}"

	# Determine our IPv6 address.
	local ip6subnet=$(6rdcalc "$ip6prefix/$ip6prefixlen" "$ipaddr/$ip4prefixlen"|grep net|cut -d" " -f2)
	local ip6addr="${ip6subnet%%::*}::1"

	# Determine the IPv6 prefix
	local ip6lanprefix="$ip6subnet/$(($ip6prefixlen + 32 - $ip4prefixlen))"

	proto_init_update "$link" 1
	proto_add_ipv6_address "$ip6addr" "$ip6prefixlen"
	proto_add_ipv6_prefix "$ip6lanprefix"

	proto_add_ipv6_route "::" 0 "::$peeraddr" 4096 "" "$ip6addr/$ip6prefixlen"
	proto_add_ipv6_route "::" 0 "::$peeraddr" 4096 "" "$ip6lanprefix"
	proto_add_ipv6_route "::" 96 "" "256"
	proto_add_ipv6_route "::" 0 "::$peeraddr" "1"

	proto_add_tunnel
	json_add_string mode sit
	json_add_int mtu "${mtu:-1280}"
	json_add_boolean df "${df:-1}"
	json_add_int ttl "${ttl:-64}"
	[ -n "$tos" ] && json_add_string tos "$tos"
	json_add_string local "$ipaddr"

	# 1. 6rd in "hub and spoke" requires all IPv6 traffic to go to the 6rd Border Relay.
	# 2. Set peer IPv4 address of tunnel to BR IPv4 address if "hub and spoke" mode is enabled.
	# 2018-05-07 --liushenghui
	if [ "$HubSpokeMode" = "Enable" ] ; then
		json_add_string remote "$peeraddr"
	else
		json_add_string remote "0.0.0.0"
	fi

	json_add_string 6rd-prefix "$ip6prefix/$ip6prefixlen"
	json_add_string 6rd-relay-prefix "$ip4prefix/$ip4prefixlen"
	[ -n "$tunlink" ] && json_add_string link "$tunlink"
	proto_close_tunnel

	proto_add_data
	[ -n "$zone" ] && json_add_string zone "$zone"
	proto_close_data

	proto_send_update "$cfg"

	# 1. 6rd in "hub and spoke" requires all IPv6 traffic to go to the 6rd Border Relay.
	# 2. This requirement removes the "direct connect to 6rd" route.
	# 2018-05-07 --liushenghui
	if [ "$HubSpokeMode" = "Enable" ] ; then
		ip -6 r del $ip6prefix/$ip6prefixlen
	fi

	[ -f /etc/config/radvd -a -f /etc/config/dhcp6s ] && {
		local lan_net=$(6rdcalc "$ip6prefix/$ip6prefixlen" "$ipaddr/$ip4prefixlen"|grep lan|cut -d" " -f2)
		local mac=$(ifconfig br-lan|grep HWaddr|awk '{print $5}')
		local lan_ipaddr=$(gen_eui_addr "${lan_net%%:/*}" "$mac")

		ip -6 addr flush scope global dev "br-lan" 2>/dev/null 1>&2
		ip -6 addr add $lan_ipaddr/64 dev "br-lan" 2>/dev/null 1>&2
		
		uci_revert_state radvd
		uci_revert_state dhcp6s

		[ "$HubSpokeMode" = "Enable" ] && uci_set_state radvd @interface[0] AdvLinkMTU "1480"

		uci_set_state radvd @prefix[0] prefix "$lan_net"                                                                               
		uci_set_state radvd @route[0] prefix "$lan_net"
		uci_set_state dhcp6s basic prefix "$lan_net"
		
		/etc/init.d/radvd restart
		/etc/init.d/dhcp6s restart
	}
}

proto_6rd_teardown() {
	local cfg="$1"
	
	[ -f /etc/config/radvd -a -f /etc/config/dhcp6s ] && {
		uci_revert_state radvd
		uci_revert_state dhcp6s
	}
}

proto_6rd_init_config() {
	no_device=1
	available=1

	proto_config_add_int "mtu"
	proto_config_add_boolean "df"
	proto_config_add_int "ttl"
	proto_config_add_string "tos"
	proto_config_add_string "ipaddr"
	proto_config_add_string "peeraddr"
	proto_config_add_string "ip6prefix"
	proto_config_add_string "ip6prefixlen"
	proto_config_add_string "ip4prefixlen"
	proto_config_add_string "tunlink"
	proto_config_add_string "zone"
	proto_config_add_string "HubSpokeMode"
}

[ -n "$INCLUDE_ONLY" ] || {
	add_protocol 6rd
}
