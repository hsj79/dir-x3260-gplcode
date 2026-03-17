#!/bin/sh
# (C) 2008 openwrt.org

#led.sh <name> <color> <solid|off|blink>
# <name> Power Internet 24G 5G All
# <color> red white orange green 
# <solid|off|blink> solid[0] solid_moment[1] off[2] blink_s[3] blink_f[4]
# TIMER
set -x

. /lib/functions.sh
. /lib/functions/leds.sh

NAME=$1
COLOR=$2
ACTION=$3
TIMER=${4:+"$4"}

WHITE=sys
ORANGE=lan
RED=wifi

LEDS_ALL_OFF() {
	led_off $WHITE
	led_off $ORANGE
	led_off $RED
}

W24G_off() {
	led_off $WHITE
}

W5G_off() {
	led_off $WHITE
}

###########################################
#Power white
############################################
Power_white_solid() {
	LEDS_ALL_OFF
	led_on $WHITE
}

Power_white_blink_s() {
	LEDS_ALL_OFF
	status_led=$WHITE && status_led_blink_slow
}

Power_white_blink_f() {
	LEDS_ALL_OFF
	status_led=$WHITE && status_led_blink_fast
}

Power_white_off() {
	led_off $WHITE
}

Power_white_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Power_white_solid 
	else
		Power_white_solid ; sleep $TIMER ; led_off $WHITE
	fi
}

#Power orange
Power_orange_solid() {
	LEDS_ALL_OFF
	led_on $ORANGE
}

Power_orange_blink_s() {
	LEDS_ALL_OFF
	status_led=$ORANGE && status_led_blink_slow
}

Power_orange_blink_f() {
	LEDS_ALL_OFF
	status_led=$ORANGE && status_led_blink_fast
}

Power_orange_off() {
	led_off $ORANGE
}

Power_orange_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Power_orange_solid 
	else
		Power_orange_solid ; sleep $TIMER ; led_off $ORANGE
	fi
}

##### Power red ####################
Power_red_solid() {
	LEDS_ALL_OFF
	led_on $RED
}

Power_red_blink_s() {
	LEDS_ALL_OFF
	status_led=$RED && status_led_blink_slow
}

Power_red_blink_f() {
	LEDS_ALL_OFF
	status_led=$RED && status_led_blink_fast
}

Power_red_off() {
	LEDS_ALL_OFF
	led_off $RED
}

Power_red_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Power_red_solid 
	else
		Power_red_solid ; sleep $TIMER ; led_off $RED
	fi
}

###########################################
#Internet white
############################################
Internet_white_solid() {
	LEDS_ALL_OFF
	led_on $WHITE
}

Internet_white_blink_s() {
	LEDS_ALL_OFF
	status_led=$WHITE && status_led_blink_slow
}

Internet_white_blink_f() {
	LEDS_ALL_OFF
	status_led=$WHITE && status_led_blink_fast
}

Internet_white_off() {
	led_off $WHITE
}

Internet_white_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Internet_white_solid 
	else
		Internet_white_solid ; sleep $TIMER ; led_off $WHITE
	fi
}

#Internet orange
Internet_orange_solid() {
	LEDS_ALL_OFF
	led_on $ORANGE
}

Internet_orange_blink_s() {
	LEDS_ALL_OFF
	status_led=$ORANGE && status_led_blink_slow
}

Internet_orange_blink_f() {
	LEDS_ALL_OFF
	status_led=$ORANGE && status_led_blink_fast
}

Internet_orange_off() {
	LEDS_ALL_OFF
	led_off $ORANGE
}

Internet_orange_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Internet_orange_solid 
	else
		Internet_orange_solid ; sleep $TIMER ; led_off $ORANGE
	fi
}

###########################################
#W24G white
############################################
W24G_white_solid() {
	LEDS_ALL_OFF
	led_on $WHITE
}

W24G_white_blink_s() {
	LEDS_ALL_OFF
	status_led=$WHITE && status_led_blink_slow
}

W24G_white_off() {
	W24G_off
}

W24G_white_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		W24G_white_solid 
	else
		W24G_white_solid ; sleep $TIMER ; W24G_off 
	fi
	
}


###########################################
#W5G white
############################################
W5G_white_solid() {
	LEDS_ALL_OFF
	led_on $WHITE
}

W5G_white_blink_s() {
	LEDS_ALL_OFF
	status_led=$WHITE && status_led_blink_slow
}

W5G_white_off() {
	W5G_off
}

W5G_white_solid_moment() {
	LEDS_ALL_OFF
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		W5G_white_solid 
	else
		W5G_white_solid ; sleep $TIMER ; W5G_off 
	fi
}

###########################################
#ALL white
############################################
All_white_solid() {
	led_on $WHITE
}

All_white_off() {
	led_off $WHITE
}

#ALL orange
All_orange_solid() {
	led_on $ORANGE
}

All_orange_off() {
	led_off $ORANGE
}

#ALL orange
All_red_solid() {
	led_on $RED
}

All_red_off() {
	led_off $RED
}
###########################################
echo $$ > /var/run/led.pid

if [ "$NAME" = "24G" -o "$NAME" = "5G" ] ; then
	NAME=W$NAME
fi

func=${NAME}_${COLOR}_${ACTION}
$func                  
