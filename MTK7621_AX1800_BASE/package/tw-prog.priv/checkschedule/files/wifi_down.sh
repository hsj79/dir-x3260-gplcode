#!/bin/sh
# Copyright (C) 2006-2011 OpenWrt.org

. /lib/functions.sh



# ifconfig ra0/rai0/ra1/rai1
if [ $1"x" != "x" ]; then
	ifconfig $1 down
fi


