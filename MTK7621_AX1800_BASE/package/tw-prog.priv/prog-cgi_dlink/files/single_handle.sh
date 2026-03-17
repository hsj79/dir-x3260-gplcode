#/bin/sh

. /lib/network/config.sh
. /lib/functions.sh
. /lib/functions/network.sh

config_load upnpd

restart_network() {
	/etc/init.d/network restart

#upnp
	/etc/init.d/miniupnpd restart
}

trap restart_network 99

while true
do
	:
done


