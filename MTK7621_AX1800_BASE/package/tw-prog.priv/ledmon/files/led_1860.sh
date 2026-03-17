#!/bin/sh
# (C) 2008 openwrt.org

#led.sh <name> <color> <solid|off|blink>
# <name> Power Internet 24G 5G All
# <color> red white orange green 
# <solid|off|blink> solid[0] solid_moment[1] off[2] blink_s[3] blink_f[4]
# TIMER

. /lib/functions.sh
. /lib/functions/leds.sh

NAME=$1
COLOR=$2
ACTION=$3
TIMER=${4:+"$4"}

WHITE=white
ORANGE=orange
RED=red

POWER=sys
INTERNET=wan
W24G=wifi2g
W5G=`uci get wireless.rai0.ifname 2>/dev/null`

LEDS_ALL_OFF() {
	led_off "$POWER:$WHITE"
	led_off "$POWER:$ORANGE"
	led_off "$INTERNET:$WHITE"
	led_off "$INTERNET:$ORANGE"
}

###########################################
#Power white
############################################
Power_white_off() {
	led_off "$POWER:$WHITE"
	led_off "$POWER:$ORANGE"
}

Power_white_solid() {
	Power_white_off
	led_on "$POWER:$WHITE"
}


Power_white_blink_s() {
	Power_white_off
	status_led="$POWER:$WHITE" && status_led_blink_slow
}

Power_white_blink_f() {
	Power_white_off
	status_led="$POWER:$WHITE" && status_led_blink_fast
}


Power_white_solid_moment() {
	Power_white_off
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Power_white_solid 
	else
		Power_white_solid ; sleep $TIMER ; Power_white_off
	fi
}

#Power orange
Power_orange_off() {
	led_off "$POWER:$WHITE"
	led_off "$POWER:$ORANGE"
}

Power_orange_solid() {
	Power_orange_off
	led_on "$POWER:$ORANGE"
}

Power_orange_blink_s() {
	Power_orange_off
	status_led="$POWER:$ORANGE" && status_led_blink_slow
}

Power_orange_blink_f() {
	Power_orange_off
	status_led="$POWER:$ORANGE" && status_led_blink_fast
}


Power_orange_solid_moment() {
	Power_orange_off
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Power_orange_solid 
	else
		Power_orange_solid ; sleep $TIMER ; Power_orange_off
	fi
}

##### Power red ####################
Power_red_off() {
	led_off "$POWER:$RED"
}

Power_red_solid() {
	Power_red_off
	led_on "$POWER:$RED"
}

Power_red_blink_s() {
	Power_red_off
	status_led="$POWER:$RED" && status_led_blink_slow
}

Power_red_blink_f() {
	Power_red_off
	status_led="$POWER:$RED" && status_led_blink_fast
}


Power_red_solid_moment() {
	Power_red_off
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Power_red_solid 
	else
		Power_red_solid ; sleep $TIMER ; Power_red_off
	fi
}

###########################################
#Internet white
############################################
Internet_white_off() {
	led_off "$INTERNET:$WHITE"
	led_off "$INTERNET:$ORANGE"
}

Internet_white_solid() {
	Internet_white_off
	led_on "$INTERNET:$WHITE"
}

Internet_white_blink_s() {
	Internet_white_off
	status_led="$INTERNET:$WHITE" && status_led_blink_slow
}

Internet_white_blink_f() {
	Internet_white_off
	status_led="$INTERNET:$WHITE" && status_led_blink_fast
}


Internet_white_solid_moment() {
	Internet_white_off
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Internet_white_solid 
	else
		Internet_white_solid ; sleep $TIMER ; Internet_white_off
	fi
}

#Internet orange
Internet_orange_off() {
	led_off "$INTERNET:$WHITE"
	led_off "$INTERNET:$ORANGE"
}

Internet_orange_solid() {
	Internet_orange_off
	led_on "$INTERNET:$ORANGE"
}

Internet_orange_blink_s() {
	Internet_orange_off
	status_led="$INTERNET:$ORANGE" && status_led_blink_slow
}

Internet_orange_blink_f() {
	Internet_orange_off
	status_led="$INTERNET:$ORANGE" && status_led_blink_fast
}

Internet_orange_solid_moment() {
	Internet_orange_off
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		Internet_orange_solid 
	else
		Internet_orange_solid ; sleep $TIMER ; Internet_orange_off
	fi
}

###########################################
#W24G white
###########################################

W24G_white_off() {
	iwpriv ra0 set led_setting=00-00-00-00-02-00-00-01
}

W24G_white_solid() {
	iwpriv ra0 set led_setting=00-00-00-00-02-00-00-00
}

W24G_white_blink_s() {
	iwpriv ra0 set led_setting=00-00-00-00-00-99-99-31
}

W24G_white_blink_f() {
	iwpriv ra0 set led_setting=00-00-00-00-02-00-00-03
}

W24G_white_solid_moment() {
	W24G_white_off
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		W24G_white_solid 
	else
		W24G_white_solid ; sleep $TIMER ; W24G_white_off 
	fi
	
}
###########################################
#W5G white
############################################
W5G_white_off() {
	iwpriv rax0 set led_setting=01-00-00-00-02-00-00-01
}

W5G_white_solid() {
	iwpriv rax0 set led_setting=01-00-00-00-02-00-00-00
}

W5G_white_blink_s() {
	iwpriv rax0 set led_setting=01-00-00-00-00-99-99-31
}

W5G_white_blink_f() {
	iwpriv rax0 set led_setting=01-00-00-00-02-00-00-03
}

W5G_white_solid_moment() {
	if [ "$TIMER" = "0" -o "X$TIMER" = "X" ] ; then
		W5G_white_solid 
	else
		W5G_white_solid ; sleep $TIMER ; W5G_white_off 
	fi
}

###########################################
#ALL white
############################################
All_white_solid() {
	Power_white_solid
	Internet_white_solid
	W24G_white_solid
	W5G_white_solid
}

All_white_off() {
	Power_white_off
	Internet_white_off
	W24G_white_off
	W5G_white_off
}

#ALL orange
All_orange_solid() {
	Power_orange_solid
	Internet_orange_solid
}

All_orange_off() {
	Power_orange_off
	Internet_orange_off
}

#ALL orange
All_red_solid() {
	Power_red_solid
	Internet_red_solid
}

All_red_off() {
	Power_red_off
	Internet_red_off
}
###########################################
echo $$ > /var/run/led.pid

if [ "$NAME" = "24G" -o "$NAME" = "5G" ] ; then
	NAME=W$NAME
fi

func=${NAME}_${COLOR}_${ACTION}
$func                  
