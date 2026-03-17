#!/bin/sh
# Copyright (C) 2006-2011 OpenWrt.org

. /lib/functions.sh

TMP_FW_path="/tmp/fota_firmware.img"
CRON_FILE="/etc/crontabs/root"

start_timer ()
{
	sed -i /fotaCheck.sh/d $CRON_FILE
	
	enabled=`uci get fota.fota.enabled`
	if [ $enabled -eq 1 ]; then
		echo `date "+%M"` `date "+%H"` "*/7 * * /usr/sbin/fotaCheck.sh getOnlineFwVersion" >> $CRON_FILE
	fi
	
	auto_query_enable=`uci get fota.fota.fota_auto_query_enable`
	auto_update_enable=`uci get fota.fota.fota_auto_update_enable`
	if [ $enabled -eq 1 ] && [ $auto_query_enable -eq 1 ] && [ $auto_update_enable -eq 1 ]; then
		time_hour=`uci get fota.fota.fota_time_hour`
		if [ "x"$time_hour == "x" ]; then
			time_hour=`uci get fota.fota.rand_time_hour`
		fi
		
		time_minute=`uci get fota.fota.fota_time_minute`
		if [ "x"$time_minute == "x" ]; then
			time_minute=`uci get fota.fota.rand_time_minute`
		fi
		
		echo $time_minute $time_hour "* * * /usr/sbin/fotaCheck.sh checkAutoUpgrade" >> $CRON_FILE

		echo "*/5 * * * * /usr/sbin/fotaCheck.sh notifyUpgradeSuccess" >> $CRON_FILE
	fi
}
checkAutoUpgrade ()
{
	echo "start check new fw" > /dev/console
	echo `date` > /dev/console
	
	fota --action auto --fw-path $TMP_FW_path --fw-encrypt -v &
}
notifyUpgradeSuccess ()
{
	update_done_notify=`uci get fota.fota.fota_update_done_notify`
	if [ $update_done_notify = "1" ];then
		fota --action notify --fw-encrypt -v &
	fi
}
getOnlineFwVersion ()
{
	echo "start get online fw version" > /dev/console
	echo `date` > /dev/console
	fota --action query --fw-encrypt -v &
}

if [ $1 = "checkAutoUpgrade" ]; then
        checkAutoUpgrade
elif [ $1 = "getOnlineFwVersion" ]; then
        getOnlineFwVersion
elif [ $1 = "start_timer" ]; then
        start_timer
elif [ $1 = "notifyUpgradeSuccess" ]; then
        notifyUpgradeSuccess
fi