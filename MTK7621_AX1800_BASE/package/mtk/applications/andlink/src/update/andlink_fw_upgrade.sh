#!/bin/sh

echo "Usage: $0 fileType downMode"
echo "       -fileType: FIRM(default) APP LOG CFG"
echo "       -downMode: 1(default) REBOOT"

DOWNLOAD_DIR="/tmp/andlink_download"

fileType="$1"    #FIRM(default) APP LOG CFG
downMode="$2"
[ "${downMode}#" != "0#" ] && downMode="1"

echo "fileType $fileType"

Upgrade_Firmware()
{
	echo "enter upgrade firmware"
	if [ "$fileType" = "FIRM" ]; then
		dwfile=`ls $DOWNLOAD_DIR`

		if [ "$dwfile" != "" ]; then
			dwfile="$DOWNLOAD_DIR/$dwfile"
			echo "use sysupgrade,dwfile $dwfile $downMode" >/dev/console
			if [ "$downMode" == "0" ];then
				sleep 6 && sysupgrade -N $dwfile >/dev/console &
			else
				sleep 6 && sysupgrade $dwfile >/dev/console &
			fi
			
			local fault_code="$?"
			if [ "$fault_code" != "0" ];then	
				rm -rf $DOWNLOAD_DIR 2> /dev/null
				echo "Upgrade fail!!"
			else
				echo "Upgrade Successfully!!"
			fi
		else
			echo "Image file does't exist!!"
			return
		fi
	fi
}

Upgrade_Firmware

