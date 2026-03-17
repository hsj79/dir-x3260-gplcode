#!/bin/sh
###
# @Description: The start/stop script in init.d for TW agent
# @Author: Lin Hongqing
# @Date: 2020-04-09 09:17:08
# @Email: linhongqing@twsz.com
# @LastEditTime: 2020-04-30 17:57:24
# @LastEditors: Lin Hongqing
###

case "$1" in
start)
    echo "Starting TW agent..."
    # start agent 25s later not now because it is too early to create /tmp file and read MDM
    sleep 25 && agent &
    exit 0
    ;;

stop)
    echo "Stopping TW agent..."
    killall -9 agent
    exit 0
    ;;

restart)
    echo "Restarting TW agent..."
    killall -9 agent
    agent &
    exit 0
    ;;

*)
    echo "$0: unrecognized option $1"
    exit 1
    ;;

esac
