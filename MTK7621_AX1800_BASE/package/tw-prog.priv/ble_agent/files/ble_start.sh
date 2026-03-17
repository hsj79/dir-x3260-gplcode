#!/bin/sh
#sleep 30
uart_launcher -c 921600 -p /dev/ttyS1 -s &
sleep 30
btservice & 
sleep 5
ble_agent &
