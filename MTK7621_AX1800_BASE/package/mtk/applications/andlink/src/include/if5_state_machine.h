/*
* ***************************************************************************
* *  Mediatek Inc.
* * 4F, No. 2 Technology 5th Rd.
* * Science-based Industrial Park
* * Hsin-chu, Taiwan, R.O.C.
* *
* * (c) Copyright 2002-2019, Mediatek, Inc.
* *
* * All rights reserved. Mediatek's source code is an unpublished work and the
* * use of a copyright notice does not imply otherwise. This source code
* * contains confidential trade secret material of Ralink Tech. Any attemp
* * or participation in deciphering, decoding, reverse engineering or in any
* * way altering the source code is stricitly prohibited, unless the prior
* * written consent of Mediatek, Inc. is obtained.
* ***************************************************************************
*
*  Module Name:
*  if5_state_machine.h
*
*  Abstract:
*  andlink if5 andlink2.5 man state machine
*
*  Revision History:
*  Who                      When               What
*  --------               ----------    -----------------------------------------
*  Guangbin.Zhong     2019/1/12     First implementation of andlink V2.6 spec IF5
*
*/
#ifndef __IF5_STATE_MACHINE_H__
#define __IF5_STATE_MACHINE_H__
#include <andlink.h>

int if5_state_machine_init(andlink_context *al_ctx);

typedef enum {
    EVENT_IF5_INIT = 0,
    EVENT_IF5_GETOPEN_URL,
    EVENT_IF5_REGISTER,
    EVENT_IF5_ONLINE,
    EVENT_IF5_MQTT_CONNECT,
    EVENT_IF5_MQTT_DISCONNECT,
    EVENT_IF5_UNBIND
}IF5_EVENT;

#endif