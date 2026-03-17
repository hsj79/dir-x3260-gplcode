#!/bin/sh

echo "Usage: $0 fileMode fileUrl"
echo "       -fileMode: down(default) up"
echo "       -fileUrl: image url"

DOWNLOAD_DIR="/tmp/andlink_download"

fileMode="$1"    #down(default) up
fileUrl="$2"

echo "fileMode $fileMode"
echo "fileUrl $fileUrl"

COUNT=3
SUCCESS=0

fw_download()
{
	if [ "$fileMode" = "DOWN" -o  "$fileMode" = "" ]; then
		rm -rf $DOWNLOAD_DIR 2> /dev/null
		mkdir -p $DOWNLOAD_DIR
		#wget -T 300 -P $DOWNLOAD_DIR "$fileUrl"
		curl -L -C - -k -w %{http_code} -m 300 -o ${DOWNLOAD_DIR}/firmware.bin "$fileUrl"
		fault_code="$?"
		#设备断网,会把80端口数据重定向到本地页面
		size=$(du -sk /tmp/andlink_download | awk '{print $1}')
		[ $size -lt 1024 ] && fault_code=1
		echo fault_code=$fault_code
		if [ "$fault_code" == "0" ];then
			SUCCESS=1
		else
			rm -rf $DOWNLOAD_DIR 2> /dev/null
		fi
	else
		echo "upload the file"
	fi
}

while [ $COUNT -gt 0 ]
do	
	fw_download
	
	[ $SUCCESS -eq 1 ] && break
	
	COUNT=$(($COUNT-1))
	
	[ $COUNT -gt 0 ] && sleep 30
done

