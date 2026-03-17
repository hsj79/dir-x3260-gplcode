#!/bin/sh

. /lib/functions/leds.sh
. /lib/network/config.sh
. /lib/functions/network.sh

wan_led_off(){
	led_off wan:red
	led_off wan:green
}

wan_led_net_off(){
	led_on wan:red
	led_off wan:green
}

wan_led_net_on(){
	led_off wan:red
	led_on wan:green
}

wannet_check(){
	echo "$$" > /var/run/wannet-check-daemon.pid
	
	network=1
	domain="www.baidu.com www.google.com"
	for test in ${domain}; do
		ping_ret=$(ping $test -c 1 -w 2 -s 0 2>/dev/null | grep ttl)
		ret=$?
		if [ ${ret} == 0 -a "${ping_ret}#" != "#" ] ; then
			#echo "ping ${test} success !" > /dev/console
			network=3
			break
		fi
	done

	echo $network > /var/wan_status
	
	rm -rf /var/run/wannet-check-daemon.pid
}

domain_check(){
	network=0
	domain="mydlink.com dlink.com dlink.com.cn dlink.com.tw google.com"
	#domain="mydlink.com dlink.com dlink.com.cn dlink.com.tw google.com www.luntan6.com www.luntan.com"
	for test in ${domain}; do
		dns_ret=$(nslookup ${test} 2>/dev/null)
		nslookup_ret=$?
		ret=$(echo $dns_str | grep Address | grep -v 127.0.0.1 | wc -l)
		if [ ${nslookup_ret} == 0 -a ${ret} == 0 ] ; then
			echo "nslookup ${test} success !" > /dev/console
			network=1
			break
		fi
	done
	echo $network
}

