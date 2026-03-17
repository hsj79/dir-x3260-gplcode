#!/bin/sh

. /lib/network/config.sh
. /lib/functions/network.sh

wan_status_file="/var/wan_connections"
status_connected="3"

status_old=$(uci -q get network.wan.status 2>/dev/null)
[ "x$status_old" -eq "x" ] && status_old=0

status_new=$(cat $wan_status_file 2>/dev/null)
[ "x$status_new" -eq "x" ] && status_new=0

echo "status_old:"$status_old"status_new:"$status_new > /dev/null

if [ $status_new -eq $status_connected ] && [ $status_old != $status_connected ];then
	domain="www.baidu.com www.google.com 205.251.193.126"
	for test in ${domain}; do
		ping_ret=$(ping $test -c 1 -w 2 -s 0 2>/dev/null | grep ttl)
		ret=$?
		if [ ${ret} == 0 -a "${ping_ret}#" != "#" ] ; then
			#echo "ping ${test} success !" > /dev/console
			fotaCheck.sh getOnlineFwVersion
			uci set network.wan.status=$status_new
			uci commit network
			break
		fi
	done
elif [ $status_new != $status_connected ] && [ $status_old -eq $status_connected ];then
	uci set fota.fota.fota_manual_fw_version_major=
	uci set fota.fota.fota_manual_fw_version_minor=
	uci set fota.fota.fota_manual_fw_version_revision=
	uci set fota.fota.fota_manual_fw_date=
	uci set fota.fota.fota_manual_fw_url=
	uci set fota.fota.fota_enforced_version_exist=0
	uci set fota.fota.fota_hnf=false
	uci commit fota
	/etc/init.d/mDNSRespondersrv restart

	uci set network.wan.status=$status_new
	uci commit network
fi
