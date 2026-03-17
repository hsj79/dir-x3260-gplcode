#!/bin/sh

touch /var/scan_uplink

apcli_status=$(uci -q get wireless.apcli0.apcli_status)
apcli_enable_2=$(uci -q get wireless.apcli0.apcli_enable)
apcli_enable_5=$(uci -q get wireless.apclii0.apcli_enable)

if [ "$apcli_status" == "0" ];then
	if [ "$apcli_enable_2" == "1" ];then
		iwpriv apcli0 set ApCliAutoConnect=0
		iautoconnect=2
	fi
	if [ "$apcli_enable_5" == "1" ];then
		iwpriv apclii0 set ApCliAutoConnect=0
		iautoconnect=5
	fi
fi
	
iwpriv ra0 set SiteSurvey=1
iwpriv rai0 set SiteSurvey=1
sleep 6
iwpriv ra0 get_site_survey > /tmp/apcli_site_info_2g_ble
iwpriv rai0 get_site_survey > /tmp/apcli_site_info_5g_ble

rm /var/scan_uplink
if [ "$iautoconnect" == "2" ];then
		iwpriv apcli0 set ApCliAutoConnect=3
		iautoconnect=2
fi
if [ "$iautoconnect" == "5" ];then
	iwpriv apclii0 set ApCliAutoConnect=3
	iautoconnect=5
fi


