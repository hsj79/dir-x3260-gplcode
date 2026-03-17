#!/bin/sh

. /lib/version.conf

ACTION=$1
BHIfname="$INTERFACE_5G_BACKHAUL"
ApcliIfname="$APCLI_IF_2G $APCLI_IF_5G"
MainIfname="$INTERFACE_2G_HOST $INTERFACE_2G_GUEST1 $INTERFACE_5G_HOST $INTERFACE_5G_GUEST1 $INTERFACE_5G_BACKHAUL"
BssPriority="$INTERFACE_2G_HOST;$INTERFACE_2G_GUEST1;$APCLI_IF_2G;$INTERFACE_5G_HOST;$INTERFACE_5G_BACKHAUL;$INTERFACE_5G_GUEST1;$APCLI_IF_5G"
MapVer=2
MapMode=1
enhanced_logging=1
EasymeshRole=$(uci -q get system.@system[0].easymeshrole || echo 1)
EasymeshDebug=$(uci -q get system.@system[0].easymeshdebug)
EasymeshEnable=$(uci -q get system.@system[0].easymeshenable || echo 0)
VlanDisabled=$(uci -q get system.@system[0].delLanVlan || echo 0)
network_mode=$(uci -q get network.globals.network_mode)
meshagent_mode=$(uci -q get meshagent.meshagent.mode)

LOG="/dev/null"
[ "${EasymeshDebug}#" == "1#" ] && LOG="/dev/console"

prepare_wts_config()
{
	echo "### prepare_wts_config ###" >> $LOG
	
	rm -f /etc/map/wts_bss_info_config
	easymesh_cfg syn_uci_to_wts_bss_info /etc/map/wts_bss_info_config
}

prepare_ethernet_config()
{
	echo "### prepare_ethernet_config ###" >> $LOG
	if [ "$VlanDisabled" == "1" ];then
		echo "lan_vid=1;
wan_vid=2;
#cpu_port=6;" > /etc/ethernet_cfg.txt
	else
		echo "lan_vid=1;2;3;4;
wan_vid=5;
#cpu_port=6;" > /etc/ethernet_cfg.txt
	fi
}

prepare_mapd_strng_config()
{
	echo "### prepare_mapd_strng_config ###" >> $LOG
	
echo "LowRSSIAPSteerEdge_RE=40
CUOverloadTh_2G=70
CUOverloadTh_5G_L=80
CUOverloadTh_5G_H=80
MetricPolicyChUtilThres_24G=50
MetricPolicyChUtilThres_5GL=50
ChPlanningChUtilThresh_24G=70
ChPlanningChUtilThresh_5GL=80
ChPlanningEDCCAThresh_24G=200
ChPlanningEDCCAThresh_5GL=200
ChPlanningOBSSThresh_24G=200
ChPlanningOBSSThresh_5GL=200
ChPlanningR2MonitorTimeoutSecs=300
ChPlanningR2MonitorProhibitSecs=900
ChPlanningR2MetricReportingInterval=10
ChPlanningR2MinScoreMargin=10
MetricRepIntv=10
MetricPolicyRcpi_24G=100
MetricPolicyRcpi_5GL=100
MetricPolicyRcpi_5GH=100
" > /etc/mapd_strng.conf
}


prepare_1905_config()
{
	echo "### prepare_1905_config ###" >> $LOG

	if [ "$EasymeshRole" == "1" ];then
		Root=1
		Agent=0
	else
		Root=0
		Agent=1
	fi

	Alid=$(cat /sys/class/net/br-lan/address)

	echo "map_controller_alid=$Alid
map_agent=$Agent
map_root=$Root
map_agent_alid=$Alid
bh_type=eth
radio_band=24G;5G;5G
br_inf=br-lan
map_ver=$MapVer
bss_config_priority=$BssPriority" > /etc/map/1905d.cfg

	if [ "$VlanDisabled" == "1" ];then
		echo "lan=eth0" >> /etc/map/1905d.cfg
	else
		echo "lan=eth0.1
lan=eth0.2
lan=eth0.3
lan=eth0.4" >> /etc/map/1905d.cfg
	fi
	
	[ "$EasymeshRole" == "2" ] && echo "lan=eth1" >> /etc/map/1905d.cfg
	
	#MAP version check
	if [ "$MapVer" = "R1" -o "$EasymeshEnable" = "0" ]; then
		echo "### MAP version 1.0 ###" >> $LOG
		for ifname in $BHIfname
		do
			iwpriv ${ifname} set mapR2Enable=0
			echo "iwpriv $ifname set mapR2Enable=0" >> $LOG
			iwpriv ${ifname} set mapTSEnable=0
			echo "iwpriv $ifname set mapTSEnable=0" >> $LOG
			ifconfig $ifname down
		done
	else
		echo "### MAP version 2.0 ###" >> $LOG
		for ifname in $BHIfname
		do
			iwpriv ${ifname} set mapR2Enable=1
			echo "iwpriv $ifname set mapR2Enable=1" >> $LOG
			iwpriv ${ifname} set mapTSEnable=1
			echo "iwpriv $ifname set mapTSEnable=1" >> $LOG
			ifconfig $ifname up
		done
	fi
}

prepare_logging_config()
{
	if [ $enhanced_logging = "1" ];then
		mkdir -p /etc/logrotate.d/
		echo "
/tmp/log/log.mapd {
	size 64K
	copytruncate
	rotate 2
}	
" > /etc/logrotate.d/mapd.log.conf
	fi
}


prepare_mapd_config()
{	
	[ -f "/etc/map/mapd_cfg" ] && {
		wificonf -f /etc/map/mapd_cfg set DeviceRole "$EasymeshRole"
		wificonf -f /etc/map/mapd_cfg set bss_config_priority "$BssPriority"

		BhProfile0Ssid=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0Ssid)
		[ -n "$BhProfile0Ssid" ] && {
			BhProfile0Ssid=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0Ssid)
			wificonf -f /etc/map/mapd_cfg set BhProfile0Ssid "$BhProfile0Ssid"
			
			BhProfile0AuthMode=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0AuthMode)
			wificonf -f /etc/map/mapd_cfg set BhProfile0AuthMode "$BhProfile0AuthMode"
			
			BhProfile0EncrypType=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0EncrypType)
			wificonf -f /etc/map/mapd_cfg set BhProfile0EncrypType "$BhProfile0EncrypType"
			
			BhProfile0WpaPsk=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0WpaPsk)
			wificonf -f /etc/map/mapd_cfg set BhProfile0WpaPsk "$BhProfile0WpaPsk"
			
			BhProfile0Valid=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0Valid)
			wificonf -f /etc/map/mapd_cfg set BhProfile0Valid "$BhProfile0Valid"
			
			BhProfile0RaID=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile0RaID)
			wificonf -f /etc/map/mapd_cfg set BhProfile0RaID "$BhProfile0RaID"
			
			BhProfile1Ssid=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile1Ssid)
			wificonf -f /etc/map/mapd_cfg set BhProfile1Ssid "$BhProfile1Ssid"
			
			BhProfile1AuthMode=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile1AuthMode)
			wificonf -f /etc/map/mapd_cfg set BhProfile1AuthMode "$BhProfile1AuthMode"
			
			BhProfile1EncrypType=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile1EncrypType)
			wificonf -f /etc/map/mapd_cfg set BhProfile1EncrypType "$BhProfile1EncrypType"
			
			BhProfile1WpaPsk=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile1WpaPsk)
			wificonf -f /etc/map/mapd_cfg set BhProfile1WpaPsk "$BhProfile1WpaPsk"
			
			BhProfile1Valid=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile1Valid)
			wificonf -f /etc/map/mapd_cfg set BhProfile1Valid "$BhProfile1Valid"
			
			BhProfile1RaID=$(wificonf -f /etc/map/mapd_user.cfg get BhProfile1RaID)
			wificonf -f /etc/map/mapd_cfg set BhProfile1RaID "$BhProfile1RaID"
		}
		return
	}
	
	echo "lan_interface=eth0
wan_interface=eth1
DeviceRole=$EasymeshRole
APSteerRssiTh=-54
BhPriority2G=0
BhPriority5GL=1
BhPriority5GH=1
ChPlanningIdleByteCount=
ChPlanningIdleTime=
ChPlanningUserPreferredChannel5G=
ChPlanningUserPreferredChannel5GH=
ChPlanningUserPreferredChannel2G=
ChPlanningInitTimeout=120
NtwrkOptBootupWaitTime=45
NtwrkOptConnectWaitTime=45
NtwrkOptDisconnectWaitTime=45
NtwrkOptPeriodicity=3600
NetworkOptimizationScoreMargin=100
BandSwitchTime=
ScanThreshold2g=-75
ScanThreshold5g=-75
LowRSSIAPSteerEdge_RE=40
CUOverloadTh_2G=70
CUOverloadTh_5G_L=80
CUOverloadTh_5G_H=80
BhProfile0Valid=
BhProfile0Ssid=
BhProfile0AuthMode=
BhProfile0EncrypType=
BhProfile0WpaPsk=
BhProfile0RaID=
BhProfile1Ssid=
BhProfile1AuthMode=
BhProfile1EncrypType=
BhProfile1WpaPsk=
BhProfile1Valid=
BhProfile1RaID=
BhProfile2Ssid=
BhProfile2AuthMode=
BhProfile2EncrypType=
BhProfile2WpaPsk=
BhProfile2Valid=
BhProfile2RaID=
ChPlanningEnable=0
ChPlanningEnableR2=
SteerEnable=1
NetworkOptimizationEnabled=1
AutoBHSwitching=1
DhcpCtl=0
ThirdPartyConnection=0
MAP_QuickChChange=1
bss_config_priority=$BssPriority
DualBH=
MetricRepIntv=60
MaxAllowedScan=
BHSteerTimeout=120
NtwrkOptPostCACTriggerTime=25
role_detection_external=0
NetworkOptPrefer5Gover2G=0
NetworkOptPrefer5Gover2GRetryCnt=0
NonMAPAPEnable=1
CentralizedSteering=1
ChPlanningEnableR2withBW=
DivergentChPlanning=0
" > /etc/map/mapd_cfg
}

prepare_config(){
	prepare_wts_config
	prepare_ethernet_config
	prepare_mapd_strng_config
	prepare_1905_config
	prepare_mapd_config
	prepare_logging_config
}

ApCliIntfUp()
{
	echo "### ApCliIntfUp ###" >> $LOG
	
	for ifname in $ApcliIfname
	do
		disabled=$(uci -q get wireless.${ifname}.disabled)
		[ "${disabled}#" == "1#" ] && continue
		echo "iwpriv ${ifname} set ApCliEnable=0" >> $LOG
		ifconfig ${ifname} up
		brctl addif br-lan ${ifname}
		iwpriv ${ifname} set ApCliEnable=0
	done
	
	sleep 2
}

ApCliIntfHandle()
{
	echo "### ApCliIntfHandle ###" >> $LOG
	
	for ifname in $ApcliIfname
	do
		disabled=$(uci -q get wireless.${ifname}.disabled)
		if [ "${disabled}#" == "1#" ]; then
		   ifconfig ${ifname} down
		else
			[ "$EasymeshEnable" = "0" ] && {
				[ "$network_mode" = "repeater" -o "$meshagent_mode" = "SuperRE" ] && {
					iwpriv ${ifname} set ApCliEnable=1
					iwpriv ${ifname} set ApCliAutoConnect=3
				}
			}
		fi  
	done
}

Traffic_Separation_Init()
{
	echo "### Traffic_Separation_Init ###" >> $LOG
	
	for ifname in $MainIfname $ApcliIfname
	do
		disabled=$(uci -q get wireless.${ifname}.disabled)
		up_status=`ifconfig ${ifname}  | grep RUNNING`
		[ "${disabled}#" == "1#" -o -z "$up_status" ] && {
			if [ "$EasymeshRole" == "1" ];then
				[ "$ifname" = "$INTERFACE_2G_GUEST1" -o "$ifname" = "$INTERFACE_5G_GUEST1" ] && ifconfig $ifname down
			fi
			continue
		}
		
		echo "iwpriv $ifname set VLANTag=1" >> $LOG
		iwpriv ${ifname} set VLANTag=1
		iwpriv ${ifname} set VLANPolicy=0:4
		iwpriv ${ifname} set VLANPolicy=1:2
	done
}

EthMacSetting()
{
	[ "$VlanDisabled" == "0" ] && {
		mac=$(cat /sys/class/net/br-lan/address)
		first_three_macaddr=${mac:0:8}
		last_two_macaddr=${mac:12:5}
		four_macaddr=${mac:9:2}
		ifconfig eth0.1 down
		if [ "$four_macaddr" = "11" ];then
			ifconfig eth0.1 hw ether ${first_three_macaddr}:12:${last_two_macaddr} up
		else
			ifconfig eth0.1 hw ether ${first_three_macaddr}:11:${last_two_macaddr} up
		fi
		ifconfig eth0.2 down
		if [ "$four_macaddr" = "22" ];then
			ifconfig eth0.2 hw ether ${first_three_macaddr}:23:${last_two_macaddr} up
		else
			ifconfig eth0.2 hw ether ${first_three_macaddr}:22:${last_two_macaddr} up
		fi
		ifconfig eth0.3 down
		if [ "$four_macaddr" = "33" ];then
			ifconfig eth0.3 hw ether ${first_three_macaddr}:34:${last_two_macaddr} up
		else
			ifconfig eth0.3 hw ether ${first_three_macaddr}:33:${last_two_macaddr} up
		fi
		ifconfig eth0.4 down
		if [ "$four_macaddr" = "44" ];then
			ifconfig eth0.4 hw ether ${first_three_macaddr}:45:${last_two_macaddr} up
		else
			ifconfig eth0.4 hw ether ${first_three_macaddr}:44:${last_two_macaddr} up
		fi
	  }
}

SwitchSetting()
{
	platform="mt7621"
	if [ "$platform" == "mt7621" -o "$platform" == "mt7622" ]; then
	  echo "easymesh board name is 7621"
	#Rule 1:  P5 1905 multicast forwarding to WAN port(P4) to P0
	  #step 1: enable port 5 ACL function
	   switch  reg w 2504 ff0403

	  #step 2:ACL pattern
	  # pattern 16bit
	  switch reg w 94 ffff0180
	  #check MAC header OFST_TP=000   offset=0  check p5 frame
	  switch reg w 98 82000
	  #function:0101 ACL rule  rule0
	  switch reg w 90 80005004

	  switch reg w 94 ffffc200
	  #check MAC header OFST_TP=000   offset=2  check p5 frame
	  switch reg w 98 82002
	  #function:0101 ACL rule1
	  switch reg w 90 80005005

	  switch reg w 94 ffff0013
	  #check MAC header offset=4  check p5 frame 
	  switch reg w 98 82004
	  #function:0101 ACL rule2
	  switch reg w 90 80005006

	  switch reg w 94 ffff893A
	  switch reg w 98 8200c
	  switch reg w 90 80005007

	  #step3: ACL mask entry
	   switch reg w 94 0xf0
	  switch reg w 98 0
	  #FUNC= 0x0101
	  switch reg w 90 80009001
	 
	  #step4: ACL rule control :force forward to P4 or P1
	  #PORT_EN = 1 forward to P4; if forward to P1, 18000284
	  #switch reg w 94 18001084
	  switch reg w 94 18000184
	  switch reg w 98 0
	  #func=1011   ACL rule control
	  switch reg w 90 8000B001
	  
	#Rule 2:  P0/P4 1905 multicast forwarding to P5 port
	  #step 1:  enable port 4 function, if you want to enable port 0. Switch reg w 2004 ff403
	  #switch  reg w 2404 ff0403
	  switch  reg w 2004 ff0403

	  #step 2:ACL pattern
	  #pattern 16bit
	  switch reg w 94 ffff0180
	  #check MAC header OFST_TP=000   offset=0  check p4 frame, if P0, 80100
	  #switch reg w 98 81000
	  switch reg w 98 80100
	  #function:0101 ACL rule  rule0
	  switch reg w 90 80005000

	  switch reg w 94 ffffc200
	  #check MAC header OFST_TP=000   offset=2  check p4 frame, if P0, 80102
	  #switch reg w 98 81002
	  switch reg w 98 80102
	  #function:0101 ACL rule1
	  switch reg w 90 80005001

	  switch reg w 94 ffff0013
	  #check MAC header offset=4  check p4 frame, if P0, 80104 
	  #switch reg w 98 81004
	  switch reg w 98 80104
	  #function:0101 ACL rule2
	  switch reg w 90 80005002

	  #step 3: ACL mask entry
	  switch reg w 94 7
	  switch reg w 98 0
	  #FUNC= 0x0101 
	  switch reg w 90 80009000
	 
	  #step 4: ACL rule control :force forward to P5
	  #PORT_EN = 1 dp=5
	  switch reg w 94 18002084
	  switch reg w 98 0
	  #func=1011   ACL rule control
	  switch reg w 90 8000B000

	fi
}

ModifySwitchReg()
{
	platform="mt7621"
	if [ "$platform" == "mt7621" -o "$platform" == "mt7622" ]; then
	  echo "ModifySwitchReg easymesh board name is 7621"
	  #switch reg w 10 ffffffe0
	  #switch reg w 34 8160816
	fi
}

StartMapTurnkey()
{
	#SwitchSetting
	EthMacSetting
	
#	lan_iface="eth0"
#	if [ "$VlanDisabled" == "1" ];then
#		echo $lan_iface > /sys/kernel/debug/hnat/hnat_ppd_if
#	else
#		if [ "${perportpervlan}" = "1" ]; then
#			echo "StartMapTurnkey perportpervlan enabled"
#			echo $lan_iface.1 > /sys/kernel/debug/hnat/hnat_ppd_if
#		fi
#	fi
	
	ulimit -c unlimited

	Traffic_Separation_Init
	
	echo "WAPP starting..."
	wapp_openwrt.sh > /dev/null
	
	echo "1905 starting..."
	sleep 3
	if [ $EasymeshRole = "1" ]
	then
		p1905_managerd -r0 -f "/etc/map/1905d.cfg" -F "/etc/map/wts_bss_info_config" > /dev/console&
	else
		p1905_managerd -r1 -f "/etc/map/1905d.cfg" -F "/etc/map/wts_bss_info_config" > /dev/console&
	fi
	
	sleep 1
	echo "MAP Daemon starting..."
	if [ $enhanced_logging = "1" ]
	then
		mapd -I "/etc/map/mapd_cfg" -O "/etc/mapd_strng.conf" > /dev/null&
	else
		mapd -I "/etc/map/mapd_cfg" -O "/etc/mapd_strng.conf" > /dev/console&
	fi
	
	ModifySwitchReg
	sleep 3
	echo -e "----- ${RED}MAP DEVICE STARTED${NC} -----"
}

disconnect_all_sta()
{
	for ifname in $MainIfname
	do
		iwpriv ${ifname} set DisConnectAllSta=
		echo "iwpriv $ifname set DisConnectAllSta=" >> $LOG
	done
}

StartStandAloneBS()
{
	sleep 3
	echo "WAPP starting..."
	wapp_openwrt.sh > /dev/null
	sleep 3
	echo "BS2.0 Daemon starting..."
	bs20 &
	sleep 3
	disconnect_all_sta
	echo "Stand Alone BS2.0 is ready"
}

stop()
{
	rm -rf /tmp/wapp_ctrl
	killall -15 mapd >/dev/null 2>&1
	killall -15 wapp >/dev/null 2>&1
	killall -15 p1905_managerd >/dev/null 2>&1
	killall -15 bs20 >/dev/null 2>&1
	killall -15 fwdd >/dev/null 2>&1
	sleep 5
	rmmod mtfwd >/dev/null 2>&1
	rmmod mapfilter >/dev/null 2>&1
	echo -e "----- ${RED}killed all apps ${NC} -----"
	
	[ "$network_mode" = "repeater" -o "$meshagent_mode" = "SuperRE" ] || {                              
		for ifname in $ApcliIfname
		do
			echo "iwpriv ${ifname} set ApCliEnable=0" >> $LOG
			iwpriv ${ifname} set ApCliEnable=0
		done
	}
}

start()
{
	ulimit -c unlimited

	if [ "$EasymeshEnable" = "0" ];then
		Smartconnect=$(uci -q get wireless.globals.Smartconnect)
		if [ "$Smartconnect" = "1" ];then
			MapMode=2
		else
			MapMode=0
		fi
	fi
	
	if [ "${MapMode}" = "0" ];then
		echo "Non MAP mode" >> $LOG
		for ifname in $MainIfname
		do
			iwpriv ${ifname} set mapEnable=0
			echo "iwpriv $ifname set mapEnable=0" >> $LOG
		done
		wapp_openwrt.sh
		modprobe mtfwd
		sleep 1
		fwdd -p ra0 apcli0 -p rai0 apclii0 -p rax0 apclix0 -p wlan0 wlan-apcli0 -e eth0 5G&
	elif [ ${MapMode} = "2" ];then
		rmmod mapfilter
		echo "BS2.0 mode" >> $LOG
		for ifname in $MainIfname
		do
			iwpriv ${ifname} set mapEnable=2
			echo "iwpriv $ifname set mapEnable=2" >> $LOG
		done
		sleep 1
		StartStandAloneBS
		modprobe mtfwd
		sleep 1
		fwdd -p ra0 apcli0 -p rai0 apclii0 -p rax0 apclix0 -p wlan0 wlan-apcli0 -e eth0 5G&
	elif [ ${MapMode} = "4" ];then
		echo "Certification"
		Cert_switch_config
		cert_switch_changes
		mkdir /libmapd
		cp /usr/lib/libmapd_interface_client.so /libmapd/
		modprobe mapfilter
		ApCliIntfUp
		map_config_agent.lua start
		echo 458752 > /proc/sys/net/core/rmem_max
	elif [ "${MapMode}" = "1" ]; then
		echo "TurnKeyMode"
		mkdir /libmapd
		cp /usr/lib/libmapd_interface_client.so /libmapd/
		modprobe mapfilter
		ApCliIntfUp
		for ifname in $BHIfname
		do
			iwpriv ${ifname} set mapEnable=1
			echo "iwpriv $ifname set mapEnable=1" >> $LOG
		done
		sleep 1
		StartMapTurnkey
	fi
	ApCliIntfHandle
	[ -f "/var/wpsstatus/apcli_statusing" -o "$CUSTOM_PRODUCT" = "DIR-X3260" -o "$CUSTOM_PRODUCT" = "DIR-X1860" ] && {
		[ -f "/var/wpsstatus/apcli_statusing" ] && rm /var/wpsstatus/apcli_statusing
		ubus -t 1 call ledmon_interface ledmon_msg '{"ledmon_type": "led", "ledmon_flage": 41 , "ledmon_value": ""}'
	}
}

case $ACTION in
	"start")
		stop
		prepare_config
		start
		;;
	"stop")
		stop
		;;
	"default")
		prepare_config
		;;
esac

