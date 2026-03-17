#!/bin/sh
# Copyright (c) 2013 The Linux Foundation. All rights reserved.

. /lib/functions.sh

ifname="$1"
interface="$6"
llip="$4"

echo "$llip" | grep ":" 2>/dev/null 1>&2
is_ipv4=$?
[ -f /etc/config/dhcp6c ] && [ "$is_ipv4" -eq 0 ] && {
	uci_revert_state dhcp6c state
	#rm -rf /var/etc/dhcp6c.conf	
	start-stop-daemon -K -n dhcp6c -s SIGKILL 2>/dev/null
}
