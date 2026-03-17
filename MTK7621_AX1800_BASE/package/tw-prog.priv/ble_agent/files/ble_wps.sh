#!/bin/sh

. /lib/version.conf

lock(){
	[ -f "/var/lock/file_wps.lock" ] && {
		echo "### WPS is working ###" > /dev/console
		pid=$(cat /var/lock/file_wps.lock)
		echo "### kill -9 $pid 2>/dev/null ###" > /dev/console
		kill -9 $pid 2>/dev/null
	}
	echo $$ > /var/lock/file_wps.lock
}

unlock(){
	rm /var/lock/file_wps.lock
}

stop_wps(){
	### stop wps ###
	iwpriv $Ifname1 set WscStop=1
	iwpriv $Ifname1 set WscConfMode=0
	iwpriv $Ifname2 set WscStop=1
	iwpriv $Ifname2 set WscConfMode=0
	iwpriv $ApcIfname1 set WscStop=1
	iwpriv $ApcIfname1 set WscConfMode=0
	iwpriv $ApcIfname2 set WscStop=1
	iwpriv $ApcIfname2 set WscConfMode=0
}

lock
# 0 stop 1 uplink 2 downlink 3 all
wpstype=$1
Timeout=120
Ifname1=$INTERFACE_2G_HOST
Ifname2=$INTERFACE_5G_HOST
ApcIfname1=$APCLI_IF_2G
ApcIfname2=$APCLI_IF_5G
Enable2=1
Enable5=1
Mode=$(uci -q get network.globals.network_mode)
isdefault=$(uci -q get system.@system[0].isdefault)
uuid_str=$(uci -q get wireless.$CHIP_ID_2G.wsc_uuid_str)
uuid_e=$(uci -q get wireless.$CHIP_ID_2G.wsc_uuid_e)

if [ "$Mode" == "router" ];then
	if [ "$isdefault" = "true" ];then
		rm /tmp/WpsRigster
		touch /tmp/WpsEnrollee
	else
		rm /tmp/WpsEnrollee
		touch /tmp/WpsRigster
	fi
elif [ "$Mode" == "bridge" ];then
	rm /tmp/WpsEnrollee
	touch /tmp/WpsRigster
else
	if [ ! -f /tmp/WpsRigster ];then
		touch /tmp/WpsEnrollee
	fi
fi

if [ "${wpstype}#" == "0#" ];then
	stop_wps
	unlock
	exit 1
elif [ "${wpstype}#" == "1#" ];then
	uplink=1
	downlink=0
elif [ "${wpstype}#" == "2#" ];then
	uplink=0
	downlink=1
else
	uplink=1
	downlink=1
fi

echo "### WPS ###" > /dev/console
Disabled_2G=$(uci -q get wireless.$INTERFACE_2G_HOST.disabled)
WpsEnable1=$(uci -q get wireless.$CHIP_ID_2G.wpsenable || echo 1)
Encryption1=$(uci -q get wireless.$INTERFACE_2G_HOST.encryption || echo none)
if [ "$Disabled_2G" == "1" -o "$WpsEnable1" == "0" -o "$Encryption1" == "none" \
	-o "$Encryption1" == "psk3" -o "$Encryption1" == "psk2+psk3" \
	-o "$Encryption1" == "wep-open" -o "$Encryption1" == "wep-shared" ];then
	Enable1=0
fi

Disabled_5G=$(uci -q get wireless.$INTERFACE_5G_HOST.disabled)
WpsEnable2=$(uci -q get wireless.$CHIP_ID_5G.wpsenable || echo 1)
Encryption2=$(uci -q get wireless.$INTERFACE_5G_HOST.encryption || echo none)
if [ "$Disabled_5G" == "1" -o "$WpsEnable2" == "0" -o "$Encryption2" == "none" \
	-o "$Encryption2" == "psk3" -o "$Encryption2" == "psk2+psk3" \
	-o "$Encryption2" == "wep-open" -o "$Encryption2" == "wep-shared" ];then
	Enable2=0
fi

[ $Enable1 -ne 1 -a $Enable2 -ne 1 ] && {
	unlock
	echo "### WPS donot support wep or disabled ###" > /dev/console
	exit 1
}
[ $Enable1 -eq 1 -a $Enable2 -eq 1 ] && {
	Timeout=135
}
### stop wps ###
stop_wps
sleep 1

### wps status ###
killall -9 wps_status 2>/dev/null
/bin/wps_status $Timeout &

### start wps ###
[ $Enable2 -eq 1 ] && {
	echo "### 5.8G WPS ###" > /dev/console

	if [ -f /tmp/WpsEnrollee -a $uplink -eq 1 ];then
		echo "### 5.8G Repeater ###" > /dev/console
		ifconfig $ApcIfname2 up
		iwpriv $ApcIfname2 set ApCliEnable=1
		iwpriv $ApcIfname2 set WscConfMode=1
		iwpriv $ApcIfname2 set WscMode=2
		iwpriv $ApcIfname2 set WscConfStatus=2
		iwpriv $ApcIfname2 set WscGetConf=1
	fi
	if [ -f /tmp/WpsRigster -a $downlink -eq 1 ];then
		iwpriv $Ifname2 set WscUUID_E=$uuid_e
		iwpriv $Ifname2 set WscUUID_Str=$uuid_str
		iwpriv $Ifname2 set WscConfMode=4
		iwpriv $Ifname2 set WscMode=2
		iwpriv $Ifname2 set WscConfStatus=2
		iwpriv $Ifname2 set WscGetConf=1
	fi
	
#	[ $Enable1 -eq 1 ] && sleep 15
}

[ $Enable1 -eq 1 ] && {
	echo "### 2.4G WPS ###" > /dev/console
	if [ -f /tmp/WpsEnrollee -a $uplink -eq 1 ];then
		if [ $Enable2 -eq 1 ];then		
			sleep 40
			apcli_status_5=$(cat /var/wpsstatus/apcli_status_5)
			[ $apcli_status_5 != 3 ] && {
				echo "### 2.4G Repeater ###" > /dev/console
				ifconfig $ApcIfname1 up
				iwpriv $ApcIfname1 set ApCliEnable=1
				iwpriv $ApcIfname1 set WscConfMode=1
				iwpriv $ApcIfname1 set WscMode=2
				iwpriv $ApcIfname1 set WscConfStatus=2
				iwpriv $ApcIfname1 set WscGetConf=1
			}
		else
			echo "### 2.4G Repeater ###" > /dev/console
			ifconfig $ApcIfname1 up
			iwpriv $ApcIfname1 set ApCliEnable=1
			iwpriv $ApcIfname1 set WscConfMode=1
			iwpriv $ApcIfname1 set WscMode=2
			iwpriv $ApcIfname1 set WscConfStatus=2
			iwpriv $ApcIfname1 set WscGetConf=1
		fi
	fi
	if [ -f /tmp/WpsRigster -a $downlink -eq 1 ];then
		iwpriv $Ifname1 set WscUUID_E=$uuid_e
		iwpriv $Ifname1 set WscUUID_Str=$uuid_str
		iwpriv $Ifname1 set WscConfMode=4
		iwpriv $Ifname1 set WscMode=2
		iwpriv $Ifname1 set WscConfStatus=2
		iwpriv $Ifname1 set WscGetConf=1
	fi
}

unlock

exit 0
