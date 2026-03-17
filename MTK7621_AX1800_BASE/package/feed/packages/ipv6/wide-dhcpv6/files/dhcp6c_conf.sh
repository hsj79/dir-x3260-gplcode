#!/bin/sh

. /lib/network/config.sh
. /lib/functions/network.sh
. /lib/functions.sh

DHCP6C_REQUEST_OPTIONS='domain_name_servers domain_name ntp_servers sip_server_address sip_domain_name nis_server_address nis_domain_name nisp_server_address nisp_domain_name bcmcs_server_address bcmcs_domain_name aftr_server_address aftr_server_domain_name'

dhcp6c_write_duid() {
	local mac="${1:-$(ifconfig "$client_device" | sed -ne 's/[[:space:]]*$//; s/.*HWaddr //p')}"
	[ "x$mac" = "x" ] && mac="${1:-$(ifconfig eth0 | sed -ne 's/[[:space:]]*$//; s/.*HWaddr //p')}"
	local pat="[0-9A-F][0-9A-F]"

	case "$mac" in
		# exactly 6 octets -> assume type 3 (DUID-LL - RFC3315, 9.4)
		$pat:$pat:$pat:$pat:$pat:$pat)
			local oIFS="$IFS"; IFS=":"; set -- $mac; IFS="$oIFS"

			# low endian
			if [ "$(printf \\1 | hexdump -n1 -ve '8/2 "" "%04x" ""')" = "0001" ]; then
				printf \\x0a\\x00

			# big endian
			else
				printf \\x00\\x0a
			fi

			printf \\x00\\x03\\x00\\x06\\x$1\\x$2\\x$3\\x$4\\x$5\\x$6
			logger -t dhcp6c "Using MAC address DUID 00:03:00:06:$1:$2:$3:$4:$5:$6"
		;;
		# at least 7 octets -> could be type 1 or type 2
		$pat:$pat:$pat:$pat:$pat:$pat:*)
			local len_id=":$(echo "$mac" | sed -e 's/[^:]//g')"
			local len_hi=$(printf "%02x" $((${#len_id} / 0xFF)) )
			local len_lo=$(printf "%02x" $((${#len_id} % 0xFF)) )

			# low endian
			if [ "$(printf \\1 | hexdump -n1 -ve '8/2 "" "%04x" ""')" = "0001" ]; then
				printf \\x$len_lo\\x$len_hi

			# big endian
			else
				printf \\x$len_hi\\x$len_lo
			fi

			printf $(echo "$mac" | sed -e 's/^/\\x/; s/:/\\x/g')
			logger -t dhcp6c "Using user provided DUID $mac"
		;;
		*)
			logger -t dhcp6c "Unable to derive DUID from interface '$client_device' and no valid user DUID given"
		;;
	esac
}

dhcp6c_write_interface() {
	local cfg=$1
	local sla_id
	local sla_len
	local enabled
	local device

	config_get_bool enabled "$cfg" enabled 0

	if [ $enabled -ne 0 ]; then
		config_get sla_id "$cfg" sla_id
		config_get sla_len "$cfg" sla_len

		network_get_device device "$cfg" && {
			printf '\tprefix-interface %s {\n' "$device"
			printf '\t\tsla-id %s;\n' "$sla_id"
			printf '\t\tsla-len %s;\n' "$sla_len"
			printf '\t};\n'
		}
	fi
}

dhcp6c_write_request() {
	printf '\trequest %s;\n' $1 | sed -e s/_/-/g
}

dhcp6c_write_config() {
	local pd
	#local na
	config_get_bool pd basic pd 0
	#config_get_bool na basic na 0

	printf 'interface %s {\n' "$client_ifname"

	if [ $pd -ne 0 ]; then
		printf '\tsend ia-pd 0;\n'
	else
		if [ $na -eq 0 ]; then
			printf '\tinformation-only;\n'
		fi
	fi

	if [ $na -ne 0 ]; then
		printf '\tsend ia-na 0;\n'
	fi

	local rapid_commit
	config_get_bool rapid_commit basic rapid_commit 0
	[ $rapid_commit -ne 0 ] && printf '\tsend rapid-commit;\n'

	local script
	config_get script basic script
	[ "$script" != "" ] && printf '\tscript "%s";\n' "$script"

	local request
	local value
	for request in $DHCP6C_REQUEST_OPTIONS; do
		config_get_bool value basic "$request" 0
		[ $value -ne 0 ] && dhcp6c_write_request "$request"
	done

	printf '};\n\n'

	if [ $pd -ne 0 ]; then
		ip -6 addr flush scope global dev br-lan 2>/dev/null 1>&2
		printf 'id-assoc pd 0 {\n'
		config_foreach dhcp6c_write_interface interface
		printf '};\n\n'
	fi

	if [ $na -ne 0 ]; then
		printf 'id-assoc na 0 {\n'
		printf '};\n\n'
	fi

	return 0
}

config_kernel_para() {
	local ifname="$1"
	local proto=$(uci get network.wan6.proto)
	local network_mode=$(uci get network.globals.network_mode 2>/dev/null)

	if [ "$network_mode" == "bridge" -o "$network_mode" == "repeater" ] ; then
		proto=$(uci get network.bridge6.proto);
		
		if [ "$proto" = "dhcpv6" ] ; then
			echo '1' > /proc/sys/net/ipv6/conf/$ifname/accept_ra
			echo '0' > /proc/sys/net/ipv6/conf/$ifname/forwarding
		fi
		
		return 0
	fi
	
	case "$proto" in
		"6in4"|"6rd"|"6to4")
			echo '0' > /proc/sys/net/ipv6/conf/$ifname/accept_ra
			echo '1' > /proc/sys/net/ipv6/conf/$ifname/forwarding
			;;
		*):
			echo '2' > /proc/sys/net/ipv6/conf/$ifname/accept_ra
			echo '1' > /proc/sys/net/ipv6/conf/$ifname/forwarding
			;;
	esac
}

config_dhcpv6() {
	[ ! -e /etc/dhcp6cctlkey ] && `dd if=/dev/urandom count=1 2> /dev/null | md5sum | cut -d" " -f1 > /etc/dhcp6cctlkey`


	config_load "dhcp6c"
	
	local enabled
	config_get_bool enabled basic enabled 0
	[ $enabled -eq 0 ] && exit 1

	local user_duid
	config_get user_duid basic duid

	local client_interface client_ifname client_device
	config_get client_interface basic interface
	network_get_device  client_ifname "$client_interface" || network_get_physdev client_ifname "$client_interface"
	network_get_physdev client_device "$client_interface" || client_device="$client_ifname"

	config_kernel_para "$client_ifname"
	
	local na='0'
	ret=$(rdisc6 -1 $client_ifname)
	res=$?
	[ "$res" -ne 0 ] && exit 2
	
	local addrconf=$(echo "$ret"|grep "Stateful address conf"|awk '{print $5}')
	local otherconf=$(echo "$ret"|grep "Stateful other conf"|awk '{print $5}')
	local autonomous=$(echo "$ret"|grep "Autonomous address conf"|awk '{print $4}')

	if [ "$addrconf" == "Yes" ]; then
		na='1'
	else 
		if [ "$autonomous" == "Yes" ]; then
			local script
			config_get script basic script
			[ "$script" != "" ] && {
				state=REQUEST $script 2>/dev/null 1>&2 &	
			}
		fi
	fi

	local config_file="/var/etc/dhcp6c.conf"
	local duid_file="/var/dhcp6c_duid"
	mkdir -m 755 -p /var/etc
	dhcp6c_write_config > $config_file
	dhcp6c_write_duid "$user_duid" > $duid_file
	
}

#
# exit code:
# 0 : nomal
# 1 : not enabled
# 2 : ra detect failed
#
config_dhcpv6
exit 0
