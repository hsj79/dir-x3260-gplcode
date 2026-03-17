#!/bin/sh
# llOnly.sh - localLinkOnly tw defined proto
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

proto_localLinkOnly_setup() {
	local cfg="$1"
	local iface="$2"

	[ -f /etc/config/radvd ] && /etc/init.d/radvd enabled && {
		config_load ipv6_ex
		config_get_bool ula_enabled ula ula_enabled '0'
		config_get_bool ula_use_default ula ula_use_default '1'

		uci_revert_state radvd
		if [ "$ula_enabled" -eq 0 ]; then
			uci_set_state radvd @prefix[0] ignore '1'
			uci_set_state radvd @rdnss[0] ignore '1'
		else
			if [ "$ula_use_default" -eq 0 ]; then
				config_get ula_prefix ula ula_prefix
				config_get ula_prefix_len ula ula_prefix_len
			else
				config_get ula_prefix ula default_prefix
				config_get ula_prefix_len ula default_prefix_len
			fi 

			config_load network
			config_get lan_ip6addr lan ip6addr
			[ -z "$lan_ip6addr" ] && {
				local mac=$(uci get network.lan.macaddr 2>/dev/null)
				lan_ip6addr=$(gen_eui_addr "${ula_prefix%?}" "$mac")"/$ula_prefix_len"
				
				uci_set network lan ip6addr "$lan_ip6addr"
				uci_commit network
				
				ip -6 addr add "$lan_ip6addr" dev br-lan 2>/dev/null 1>&2
			}
			
			lan_ip6addr=$(echo $lan_ip6addr|cut -d"/" -f1)
			config_load radvd
			uci_set_state radvd @interface[0] ignore '0'
			uci_set_state radvd @interface[0] AdvManagedFlag '0'
			uci_set_state radvd @interface[0] AdvOtherConfigFlag '0'

			#for dlink's request, no delegation
			uci_set_state radvd @prefix[0] ignore '1'
			#uci_set_state radvd @prefix[0] prefix "$ula_prefix/$ula_prefix_len"
			
			uci_set radvd @route[0] ignore '1'
			#uci_set_state radvd @route[0] prefix ""

			uci_set_state radvd @rdnss[0] ignore '1'
			#uci_set_state radvd @rdnss[0] addr "$lan_ip6addr"
		fi

		/etc/init.d/radvd restart
	}
	
	[ -f /etc/config/dhcp6s ] && /etc/init.d/dhcp6s enabled && {
		uci_set_state dhcp6s basic enabled '0'
		uci_commit dhcp6s
		/etc/init.d/dhcp6s stop
	}

	proto_init_update "$iface" 1                                                      
        proto_send_update "$cfg"
}

proto_localLinkOnly_teardown() {
	local cfg="$1"
	
	uci_revert_state radvd
	uci_revert_state dhcp6s

	/etc/init.d/radvd enabled && /etc/init.d/radvd restart
}

proto_localLinkOnly_init_config() {
	available=1

	proto_config_add_string "proto"
	proto_config_add_string "ifname"
}

[ -n "$INCLUDE_ONLY" ] || {
	add_protocol localLinkOnly
}
