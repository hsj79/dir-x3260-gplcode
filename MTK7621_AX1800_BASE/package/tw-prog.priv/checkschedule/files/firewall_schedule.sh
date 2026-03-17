#!/bin/sh
# Copyright (C) 2006-2011 OpenWrt.org

. /lib/functions.sh

firewall_foreach()
{	
	local cfg="$1"
	local name="$2"
	local sche="$3"
	local action="$4"
	echo "para:"$@ > /dev/console
	config_get schedulename "$cfg" schedulename
	echo "get schedulename:"$schedulename > /dev/console
	if [ "$schedulename" != "$sche" ];then
       return 0
	fi
	echo "match current schedulename:"$schedulename > /dev/console

	if [ "$action" == "start" ];then
		echo $cfg "start time,enable filter rule"
		uci set "firewall.$cfg.enabled=1"
		uci_commit firewall
	fi
	if [ "$action" == "stop" ];then
		echo $cfg "stop time,disable filter rule"
		uci set "firewall.$cfg.enabled=0"
		uci_commit firewall
	fi
}

firewall_start ()
{
	local fun_name="$1"
	local rule_name="$2"
	local action="start"
	echo $1 $2 "start" > /dev/console
	config_load firewall
	if [ "$fun_name" == "port_forwarding" ] || [ "$fun_name" == "virtual_server" ];then
		config_foreach firewall_foreach redirect $fun_name $rule_name $action
	elif [ "$fun_name" == "filter_ipv4" ] || [ "$fun_name" == "filter_ipv6" ];then
		config_foreach firewall_foreach rule $fun_name $rule_name $action
	fi
	
	/etc/init.d/firewall reload
}
firewall_stop ()
{
	local fun_name="$1"
	local rule_name="$2"
	local action="stop"
	echo $1 $2 "stop" > /dev/console
	config_load firewall
	if [ "$fun_name" == "port_forwarding" ] || [ "$fun_name" == "virtual_server" ];then
		config_foreach firewall_foreach redirect $fun_name $rule_name $action
	elif [ "$fun_name" == "filter_ipv4" ] || [ "$fun_name" == "filter_ipv6" ];then
		config_foreach firewall_foreach rule $fun_name $rule_name $action
	fi
	
	/etc/init.d/firewall reload
}
# firewall_start/firewall_stop port_forwarding/virtual_server/filter_ipv4/filter_ipv6
if [ $1 = "firewall_start" ]; then
        firewall_start $2 $3
elif [ $1 = "firewall_stop" ]; then
        firewall_stop $2 $3
fi


