#!/bin/sh
TOPDIR=$1
Image=$2

VERSION_CONFIG="${TOPDIR}/package/base-files/files/etc/config/version"
DEVICES=$(cat $VERSION_CONFIG | grep modelname | cut -d "'" -f  2)
FIRMWARE=$(md5sum $Image | cut -d ' ' -f 1)
BUILD_TIME=$(cat $VERSION_CONFIG | grep buildtime | cut -d "'" -f  2)
BUILD_AUTHOR=$(cat $VERSION_CONFIG | grep buildauthor | cut -d "'" -f  2)
GIT_TIME=$(cat $VERSION_CONFIG | grep gittime | cut -d "'" -f  2)
GIT_VERSION=$(cat $VERSION_CONFIG | grep gitversion | cut -d "'" -f  2)
SW_VERSION=$(cat $VERSION_CONFIG | grep software_version | cut -d "'" -f  2)
IN_VERSION=$(cat $VERSION_CONFIG | grep internal_version | cut -d "'" -f  2)
HW_VERSION=$(cat $VERSION_CONFIG | grep hardware_version | cut -d "'" -f  2)


echo '{"supported_devices":"'${DEVICES}'", "firmware":"'${FIRMWARE}'", "buildtime":"'${BUILD_TIME}'", "buildauthor":"'${BUILD_AUTHOR}'","gittime": "'${GIT_TIME}'", "gitversion":"'${GIT_VERSION}'", "soft_ex_version":"'${SW_VERSION}'", "soft_in_version":"'${IN_VERSION}'", "hw_verson":"'${HW_VERSION}'" }'| ${TOPDIR}/staging_dir/host/bin/fwtool -I - ${Image}

