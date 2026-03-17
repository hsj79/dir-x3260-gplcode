#!/bin/sh
# Copyright (c) 2013 The Linux Foundation. All rights reserved.

. /lib/functions.sh

ifname="$1"
interface="$6"
llip="$4"

echo "$llip" | grep ":" 2>/dev/null 1>&2
is_ipv4=$?
[ -f /etc/config/dhcp6c ] && [ "$is_ipv4" -eq 0 ] && {
	config_load "network"
	config_get_bool ipv6 $interface ipv6 '0'
	config_get ipv6address $interface ipv6address '0'
	[ "$ipv6" -eq 0 ] && return 0
	
	config_load "dhcp6c"
	config_get_bool enable basic enabled '0'
	[ "$enable" -gt 0 ] && {
		start-stop-daemon -K -n dhcp6c -s SIGKILL 2>/dev/null
		#. /lib/netifd/dhcp6c_conf.sh
		ip -6 addr flush scope global dev $ifname 2>/dev/null 1>&2
		/usr/sbin/dhcp6c -c /var/etc/dhcp6c.conf $ifname 2>/dev/null 1>&2
	}
}
