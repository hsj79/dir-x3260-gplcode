#!/bin/sh
LOCALDIR=$(cd "$(dirname "$0")";pwd)
PRODUCT_SVN=`git rev-parse HEAD | sed 's/.*\(......\)$/\1/'`
BUILD_TIME=`date "+%Y-%m-%d %T"`
BUILD_TIME_EN=`LANG=en_US && date "+%d,%b,%Y"`
BUILD_DAY=`date "+%Y-%m-%d"`
BUILD_HOUR=`date |cut -d ' ' -f  5`
LAST_CHANGED_AUTHOR=`git log | head -n 3 | grep "Author:" | cut -d ' ' -f  2`
PWD_AUTHOR=`pwd | cut -d '/' -f 3`
BUILD_AUTHOR=`whoami`
GIT_VERSION=`git rev-parse HEAD`
GIT_TIME=`git log | head -n 3 | grep Date | awk '{printf "%s-%s-%s %s", $6, $3, $4, $5}'`
GIT_TIME=`echo $GIT_TIME | sed -e 's/Jan/01/g' -e 's/Feb/02/g' -e 's/Mar/03/g' -e 's/Apr/04/g' -e 's/May/05/g' -e 's/Jun/06/g'`
GIT_TIME=`echo $GIT_TIME | sed -e 's/Jul/07/g' -e 's/Aug/08/g' -e 's/Sep/09/g' -e 's/Oct/10/g' -e 's/Nov/11/g' -e 's/Dec/12/g'`
HNAP_VERSION=` cat $LOCALDIR/../package/tw-prog.priv/www_dlink/web/config/features.js | grep featuresvn | awk -F'\"' '{ print $2}'`
CHECK_SUM=` echo $GIT_VERSION | head -c 8`

CONFIG=$LOCALDIR/../.config

#Load Custom config
PRODUCT=`cat $CONFIG | grep CONFIG_CUSTOM_PRODUCT | cut -d '=' -f 2|awk -F "\"" {'print $2'}`
. $LOCALDIR/../vendors/${PRODUCT}/version.conf
DIR_CONF=$LOCALDIR/../package/base-files/files/etc/config
[ ! -d $DIR_CONF ] && mkdir $DIR_CONF
VERSION_CONFIG=$LOCALDIR/../package/base-files/files/etc/config/version

[ "${PRODUCT}" = "AN1801L" ] && CUSTOM_SW_IN_VERSION=$(echo $GIT_VERSION | head -c 8)_$(echo $GIT_TIME | awk '{print $1}' | sed 's/-//g')

######################################start##################################################
############################cp wireless calibration file to wlan patch##########################################
#if [ -n "${PATH_WLAN_2G}" ]; then
#	cp -rv $LOCALDIR/../vendors/${PRODUCT}/wlan/${PATH_WLAN_2G}.eeprom.bin $TOPDIR/package/mtk/drivers/wifi-profile/files/${PATH_WLAN_2G}/
#	cp -rv $LOCALDIR/../vendors/${PRODUCT}/wlan/SKU_tables_${PATH_WLAN_2G}/* $TOPDIR/package/mtk/drivers/wifi-profile/files/${PATH_WLAN_2G}/
#fi
#if [ -n "${PATH_WLAN_5G}" ]; then
#	cp -rv $LOCALDIR/../vendors/${PRODUCT}/wlan/${PATH_WLAN_5G}.eeprom.bin $TOPDIR/package/mtk/drivers/wifi-profile/files/${PATH_WLAN_5G}/
#	cp -rv $LOCALDIR/../vendors/${PRODUCT}/wlan/SKU_tables_${PATH_WLAN_5G}/* $TOPDIR/package/mtk/drivers/wifi-profile/files/${PATH_WLAN_5G}/
#fi
#######################################end####################################################

######################################start##################################################
############################write config of version##########################################
if [ -f $VERSION_CONFIG ]; then rm $VERSION_CONFIG; fi

#package/base-files/files/etc/config/version
echo 'config version custom' > $VERSION_CONFIG
echo '       option modelname				'\'$CUSTOM_PRODUCT\' >> $VERSION_CONFIG
echo '       option kernel_version			'\'linux-4.4.198\' >> $VERSION_CONFIG
echo '       option software_version		'\'$CUSTOM_SW_EX_VERSION\' >> $VERSION_CONFIG
echo '       option hardware_version		'\'$CUSTOM_HW_VERSION\' >> $VERSION_CONFIG
if [ "${PRODUCT}" = "AN1801L" ];then
echo '       option internal_version		'\'${CUSTOM_SW_IN_VERSION}\' >> $VERSION_CONFIG
else
echo '       option internal_version		'\'${CUSTOM_SW_EX_VERSION}${CUSTOM_SW_IN_VERSION}\' >> $VERSION_CONFIG
echo '       option build					'\'$CUSTOM_SW_IN_VERSION\' >> $VERSION_CONFIG
fi
echo '       option buildtime				'\'$BUILD_TIME\' >> $VERSION_CONFIG
echo '       option buildtime_en			'\'$BUILD_TIME_EN\' >> $VERSION_CONFIG
echo '       option buildauthor				'\'$BUILD_AUTHOR\' >> $VERSION_CONFIG
echo '       option gitversion				'\'$GIT_VERSION\' >> $VERSION_CONFIG
echo '       option gittime					'\'$GIT_TIME\' >> $VERSION_CONFIG
echo '       option hnap_version			'\'$HNAP_VERSION\' >> $VERSION_CONFIG
echo '       option check_sum			'\'$CHECK_SUM\' >> $VERSION_CONFIG
#######################################end####################################################

######################################start###################################################
#############################write twprudoct.h start##########################################
PRODUCT_INFO_FILE=$LOCALDIR/../package/tw-prog.priv/libcommon/include/twproduct.h
if [ -f $PRODUCT_INFO_FILE ]; then rm $PRODUCT_INFO_FILE; fi
#echo 'svn last changed rev: '$PRJ_SVN_REVISION > $PRODUCT_INFO_FILE

echo '#ifndef __TWPRODUCT_H__' > $PRODUCT_INFO_FILE
echo '#define __TWPRODUCT_H__'  >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

if [ "${PRODUCT}" = "AN1801L" ];then
echo '#define CUSTOM_VENDOR_AN1801L 1' >> $PRODUCT_INFO_FILE
elif [ "${PRODUCT}" = "COVR-X1860" ];then
echo '#define CUSTOM_VENDOR_COVRX1860 1' >> $PRODUCT_INFO_FILE
elif [ "${PRODUCT}" = "DIR-X3260" ];then
echo '#define CUSTOM_VENDOR_DIRX3260 1' >> $PRODUCT_INFO_FILE
fi

echo '#define CUSTOM_VENDOR_NAME' \"${CUSTOM_VENDOR_NAME}\" >> $PRODUCT_INFO_FILE
echo '#define CONFIG_CUSTOM_PRODUCT' \"${PRODUCT}\" >> $PRODUCT_INFO_FILE
echo '#define TW_SW_VERSION' \"${TW_SW_VERSION_PRE}${PRODUCT_SVN}\" >> $PRODUCT_INFO_FILE
echo '#define CUSTOM_SW_EX_VERSION' \"$CUSTOM_SW_EX_VERSION\" >> $PRODUCT_INFO_FILE
echo '#define CUSTOM_SW_IN_VERSION' \"$CUSTOM_SW_IN_VERSION\" >> $PRODUCT_INFO_FILE
echo '#define CUSTOM_HW_VERSION' \"$CUSTOM_HW_VERSION\" >> $PRODUCT_INFO_FILE
echo '#define BUILD_TIME' \"$BUILD_TIME\" >> $PRODUCT_INFO_FILE
echo '#define BUILD_TIME_EN' \"$BUILD_TIME_EN\" >> $PRODUCT_INFO_FILE
echo '#define PRODUCT_SVN' \"$PRODUCT_SVN\" >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

echo '#define CHIP_ID_CPU' \"$CHIP_ID_CPU\" >> $PRODUCT_INFO_FILE
echo '#define CHIP_ID_2G' \"$CHIP_ID_2G\" >> $PRODUCT_INFO_FILE
echo '#define CHIP_ID_5G' \"$CHIP_ID_5G\" >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

echo '#define GPIO_LED_POWER_OK' \"$GPIO_LED_POWER_OK\" >> $PRODUCT_INFO_FILE
echo '#define GPIO_LED_POWER_NG' \"$GPIO_LED_POWER_NG\" >> $PRODUCT_INFO_FILE
echo '#define GPIO_LED_INTERNET_OK' \"$GPIO_LED_INTERNET_OK\" >> $PRODUCT_INFO_FILE
echo '#define GPIO_LED_INTERNET_NG' \"$GPIO_LED_INTERNET_NG\" >> $PRODUCT_INFO_FILE
echo '#define GPIO_BUTTON_WIFI_ONOFF' \"$GPIO_BUTTON_WIFI_ONOFF\" >> $PRODUCT_INFO_FILE
echo '#define GPIO_BUTTON_RESET' \"$GPIO_BUTTON_RESET\" >> $PRODUCT_INFO_FILE
echo '#define GPIO_BUTTON_WPS' \"$GPIO_BUTTON_WPS\" >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

echo '#define INTERFACE_2G_HOST' \"$INTERFACE_2G_HOST\" >> $PRODUCT_INFO_FILE
echo '#define INTERFACE_2G_GUEST1' \"$INTERFACE_2G_GUEST1\" >> $PRODUCT_INFO_FILE
echo '#define INTERFACE_2G_BACKHAUL' \"$INTERFACE_2G_BACKHAUL\" >> $PRODUCT_INFO_FILE
echo '#define APCLI_IF_2G' \"$APCLI_IF_2G\" >> $PRODUCT_INFO_FILE
echo '#define INTERFACE_5G_HOST' \"$INTERFACE_5G_HOST\" >> $PRODUCT_INFO_FILE
echo '#define INTERFACE_5G_GUEST1' \"$INTERFACE_5G_GUEST1\" >> $PRODUCT_INFO_FILE
echo '#define INTERFACE_5G_BACKHAUL' \"$INTERFACE_5G_BACKHAUL\" >> $PRODUCT_INFO_FILE
echo '#define APCLI_IF_5G' \"$APCLI_IF_5G\" >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

echo '#define HOSTNAME_PRE' \"$HOSTNAME_PRE\" >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

echo '#define CONFIG_USE_NAND_FLASH 1'  >> $PRODUCT_INFO_FILE

echo '#define CONFIG_DEFAULT_WAN_IFNAME' \"$CONFIG_DEFAULT_WAN_IFNAME\" >> $PRODUCT_INFO_FILE

echo '#define CONFIG_WAN_PORT' $CONFIG_WAN_PORT >> $PRODUCT_INFO_FILE
echo '#define CONFIG_LAN_PORT_NUM' $CONFIG_LAN_PORT_NUM >> $PRODUCT_INFO_FILE
echo '#define CONFIG_LAN1_PORT_INTERFACE' \"$CONFIG_LAN1_PORT_INTERFACE\" >> $PRODUCT_INFO_FILE

echo '#define MAX_STAD' $MAX_STAD >> $PRODUCT_INFO_FILE
echo '#define CHECK_SUM' \"$CHECK_SUM\" >> $PRODUCT_INFO_FILE

echo '' >> $PRODUCT_INFO_FILE

echo '#endif' >> $PRODUCT_INFO_FILE

######################################start###################################################
############################# copy tw_versions config to rootfs /lib/ ############################
TW_VERSION_INFO=$LOCALDIR/../vendors/${PRODUCT}/version.conf
FW_ROOTFS_LIB=$LOCALDIR/../package/base-files/files/lib/
cp -rv $TW_VERSION_INFO $FW_ROOTFS_LIB
#######################################end###################################################
