#########################################################################
# File Name: decompress.sh
# Author: baifan
# Created Time: 2021年4月6日 星期一 14时38分18秒
#########################################################################
#!/bin/bash
path="./"
files=$(find ${path} -name "*.tar" -o -name "*.gz" -o -name "*.bz2" -o -name "*.zip" -o -name "*.tgz" -o -name "*.lzma" -o -name "*.xz" -o -name "*.rar" 2</dev/null)
while [ "${files}x" != "x" ]; do
	#echo ${files}
	for file in ${files}; do
		echo "file=${file}"
		filepath=$(echo ${file} | awk -F'/' '{for (i=1;i!=NF;++i)printf $i"/"}')
		#echo "path=${filepath}"
		case ${file} in
			*.tar.gz | *.tgz)
				tar zxf ${file} -C ${filepath} > /dev/null 2>&1
				rm -rf ${file}
				;;
			*.tar.bz2)
				tar jxf ${file} -C ${filepath} > /dev/null 2>&1
				rm -rf ${file}
				;;
			*.xz)
				xz -d ${file} > /dev/null 2>&1
				rm -rf ${file} > /dev/null 2>&1
				;;
			*.tar)
				tar xf ${file} -C ${filepath} > /dev/null 2>&1
				rm -rf ${file}
				;;
			*.gz)
				gunzip -f ${file} > /dev/null 2>&1
				rm -rf ${file}
				;;
			*.bz2)
				bunzip2 -f ${file} > /dev/null 2>&1
				rm -rf ${file}
				;;
			*.zip)
				unzip -f ${file} > /dev/null 2>&1
				rm -rf ${file}
				;;
			*.lzma)
			unlzma -f ${file} > /dev/null 2>&1
			rm -rf ${file}
			;;
			*.rar)
			unrar -x ${file} > /dev/null 2>&1
			rm -rf ${file}
			;;
		esac
	done
	files=$(find ${path} -name "*.tar" -o -name "*.gz" -o -name "*.bz2" -o -name "*.zip" -o -name "*.tgz" -o -name "*.xz"  -o -name "*.lzma" -o -name "*.rar" 2</dev/null)
done

rm -rf MTK7621_AX1800_BASE/package/feed/packages/devel/gcc/patches/870-ppc_no_crtsavres.patch
rm -rf MTK7621_AX1800_BASE/package/utils/alexa/src/avs-device-sdk-master/ApplicationUtilities/Resources/Audio/include/Audio/AlertsAudioFactory.h
rm -rf MTK7621_AX1800_BASE/package/utils/alexa/src/avs-device-sdk-master/ApplicationUtilities/Resources/Audio/src/AlertsAudioFactory.cpp
rm -rf MTK7621_AX1800_BASE/package/utils/alexa/src/avs-device-sdk-master/AVSCommon/SDKInterfaces/test/AVSCommon/SDKInterfaces/Audio/MockAlertsAudioFactory.h
rm -rf MTK7621_AX1800_BASE/package/utils/alexa/src/avs-device-sdk-master/AVSCommon/SDKInterfaces/include/AVSCommon/SDKInterfaces/Audio/AlertsAudioFactoryInterface.h
rm -rf MTK7621_AX1800_BASE/target/linux/generic/patches-3.18/321-powerpc_crtsavres_prereq.patch
rm -rf MTK7621_AX1800_BASE/toolchain/gcc/patches/6.3.0/870-ppc_no_crtsavres.patch
rm -rf MTK7621_AX1800_BASE/toolchain/gcc/patches/5.4.0/870-ppc_no_crtsavres.patch
rm -rf MTK7621_AX1800_BASE/toolchain/gcc/patches/arc-2016.03/870-ppc_no_crtsavres.patch
rm -rf MTK7621_AX1800_BASE/target/linux/mxs/patches-4.4/110-crypto-mxsdcp-provide-importexport.patch
rm -rf MTK7621_AX1800_BASE/package/feed/packages/net/lighttpd/files/lighttpd_mydlink.conf
rm -rf MTK7621_AX1800_BASE/package/tw-prog.priv/mDNSResponder/src/files/mDNSResponder_mydlink.init
rm -rf MTK7621_AX1800_BASE/dl/dnsmasq-2.79.tar.gz
rm -rf MTK7621_AX1800_BASE/package/luci/contrib/package/meshwizard/files/usr/bin/meshwizard/helpers/setup_dnsmasq.sh
rm -rf MTK7621_AX1800_BASE/package/network/services/dnsmasq
rm -rf MTK7621_AX1800_BASE/package/network/services/dnsmasq/files/dnsmasq.conf
rm -rf MTK7621_AX1800_BASE/package/network/services/dnsmasq/files/dnsmasq.hotplug
rm -rf MTK7621_AX1800_BASE/package/network/services/dnsmasq/files/dnsmasq.init
rm -rf MTK7621_AX1800_BASE/package/feed/packages/net/unbound/files/dnsmasq.sh


#rm -rf MTK7621_AX1800_BASE/dl/cmake-3.7.1/Templates/Windows/Windows_TemporaryKey.pfx
#rm -rf MTK7621_AX1800_BASE/dl/cmake-3.7.1/Tests/VSWinStorePhone/Direct3DApp1/Direct3DApp1_TemporaryKey.pfx
#rm -rf MTK7621_AX1800_BASE/dl/cmake-3.7.1/Tests/VSXaml/VSXaml_TemporaryKey.pfx
#rm -rf MTK7621_AX1800_BASE/dl/mt_wifi/windows/MediatekInc.pfx
rm -rf MTK7621_AX1800_BASE/dl/strongswan-5.6.2/testing/tests/swanctl/dhcp-dynamic/hosts/venus/etc/dnsmasq.conf
rm -rf MTK7621_AX1800_BASE/dl/strongswan-5.6.2/testing/tests/ikev2/dhcp-dynamic/hosts/venus/etc/dnsmasq.conf
rm -rf MTK7621_AX1800_BASE/dl/strongswan-5.6.2/testing/tests/ikev2/dhcp-static-mac/hosts/venus/etc/dnsmasq.conf
rm -rf MTK7621_AX1800_BASE/dl/strongswan-5.6.2/testing/tests/ikev2/dhcp-static-client-id/hosts/venus/etc/dnsmasq.conf

rm -rf  MTK7621_AX1800_BASE/dl/glibc-2.24-8c716c2/localedata/locales/tr_CY
rm -rf  MTK7621_AX1800_BASE/dl/glibc-2.24-8c716c2/localedata/locales/tr_TR
rm -rf  MTK7621_AX1800_BASE/dl/glibc-2.24-8c716c2/localedata/tr_TR.in
rm -rf  MTK7621_AX1800_BASE/dl/libtool-2.4/tests/demo/dlmain.c
rm -rf  MTK7621_AX1800_BASE/dl/u-boot-2014.10/common/dlmalloc.src
rm -rf  MTK7621_AX1800_BASE/dl/u-boot-2014.10/common/dlmalloc.c
rm -rf  MTK7621_AX1800_BASE/dl/bluedroid/bt_others/bluetooth_tool/core/libcutils/dlmalloc_stubs.c
rm -rf  MTK7621_AX1800_BASE/dl/gcc-linaro-4.8-2014.04/libffi/src/dlmalloc.c
rm -rf  MTK7621_AX1800_BASE/dl/Python-2.7.13/Modules/_ctypes/libffi/src/dlmalloc.c
rm -rf  MTK7621_AX1800_BASE/dl/linux-4.4.198/fs/ocfs2/dlm/dlmast.c
rm -rf  MTK7621_AX1800_BASE/dl/linux-4.4.198/fs/ocfs2/dlm/dlmapi.h
rm -rf  MTK7621_AX1800_BASE/dl/libffi-3.2.1/src/dlmalloc.c
rm -rf  MTK7621_AX1800_BASE/dl/gcc-5.4.0/libffi/src/dlmalloc.c
rm -rf  MTK7621_AX1800_BASE/dl/wireshark-2.4.3/plugins/m2m
rm -rf  MTK7621_AX1800_BASE/dl/strongswan-5.6.2/src/libcharon/sa


	
