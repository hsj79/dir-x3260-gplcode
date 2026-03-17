#!/bin/sh

. /lib/functions.sh

PROG="/usr/sbin/inadyn"
CONFIGFILE="/var/inadyn.conf"
local count=0;

each_ipv6_start() {
    local cfg="$1"
    count=`expr $count + 1`
    config_get_bool enabled "$cfg" enabled '0'
    config_get hostname "$cfg" hostname
    config_get ipv6address "$cfg" ipv6address

    [ "$enabled" -eq 0 ] && return 0
    [ "$hostname" == "" ] && return 0
    [ "$ipv6address" == "" ] && return 0
    
    $PROG -f $CONFIGFILE -P /var/run/inadyn$count.pid --cache-dir=/var/cache-inadyn$count -a $ipv6address -l debug -n 2>/dev/null 1>&2 &
}

start_ipv6_ddns() {
    config_load inadyn
    
    config_get svr myddns service_name
    config_get user myddns username
    config_get pass myddns password
    config_get timeout myddns timeout

    time_sec=$(($timeout * 3600))

    config_foreach each_ipv6_start hosts

}

start_ipv6_ddns
