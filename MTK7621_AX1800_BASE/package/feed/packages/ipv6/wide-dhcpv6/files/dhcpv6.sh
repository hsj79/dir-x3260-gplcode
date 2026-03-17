#!/bin/sh

. /lib/functions.sh
. ../netifd-proto.sh
#echo 11111111111111111 > /dev/console
init_proto "$@"

proto_dhcpv6_init_config() {
	proto_config_add_string "ifname"
	proto_config_add_string "proto"
	proto_config_add_string "dns"
}

proto_dhcpv6_setup() {
#	echo "**********dhcpv6 start" > /dev/console
	local config="$1"
	local iface="$2"
	proto_export "INTERFACE=$config"
	proto_export "IFNAME=$iface"
	#. /lib/netifd/dhcp6c_conf.sh
	proto_run_command "$config" /usr/sbin/dhcp6c -f -c /var/etc/dhcp6c.conf $iface 
}

proto_dhcpv6_teardown() {
	echo "------ LHQ: [dhcpv6.sh] dhcpv6 stop, call netifd to rebuild $1 ! -----" > /dev/console
	local interface="$1"
	uci_revert_state dhcp6c state
	proto_kill_command "$interface"
}

add_protocol dhcpv6
