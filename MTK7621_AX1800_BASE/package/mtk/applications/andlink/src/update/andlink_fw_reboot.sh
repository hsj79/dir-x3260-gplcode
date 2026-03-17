#!/bin/sh

echo "Usage: $0 downMode"
echo "       -downMode: 1(default:reboot now) 0-reboot later"

DOWNLOAD_DIR="/tmp/andlink_download"
downMode="$1"    #0-reboot later 1-reboot now

echo "downMode $downMode"

fw_download()
{
	if [ "$downMode" != "1" -o "$downMode" != "" ];then
		sync
		reboot
	else
		return
	fi
}


fw_download

