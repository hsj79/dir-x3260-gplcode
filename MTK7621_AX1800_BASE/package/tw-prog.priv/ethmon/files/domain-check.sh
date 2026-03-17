#!/bin/sh
echo "$$" > /var/run/domain-check-daemon.pid
. /lib/network/config.sh
. /lib/functions/network.sh

domain="mydlink.com dlink.com dlink.com.cn dlink.com.tw google.com"
	#domain="mydlink.com dlink.com dlink.com.cn dlink.com.tw google.com www.luntan6.com www.luntan.com"
	for test in ${domain}; do
		dns_ret=$(nslookup ${test} 2>/dev/null)
		nslookup_ret=$?
		ret=$(echo $dns_str | grep Address | grep -v 127.0.0.1 | wc -l)
		if [ ${nslookup_ret} == 0 -a ${ret} == 0 ] ; then
			echo "nslookup ${test} success !" > /dev/console
			echo "dns_ret is $dns_ret !" > /dev/console
			echo "3" > /var/wan_status
			break
		fi
	done
	rm -rf /var/run/domain-check-daemon.pid
