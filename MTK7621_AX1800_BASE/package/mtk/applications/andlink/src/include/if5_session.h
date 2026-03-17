/*
 ***************************************************************************
 * Ralink Tech Inc.
 * 4F, No. 2 Technology 5th Rd.
 * Science-based Industrial Park
 * Hsin-chu, Taiwan, R.O.C.
 *
 * (c) Copyright 2002-2019, Ralink Technology, Inc.
 *
 * All rights reserved. Ralink's source code is an unpublished work and the
 * use of a copyright notice does not imply otherwise. This source code
 * contains confidential trade secret material of Ralink Tech. Any attemp
 * or participation in deciphering, decoding, reverse engineering or in any
 * way altering the source code is stricitly prohibited, unless the prior
 * written consent of Ralink Technology, Inc. is obtained.
 ***************************************************************************

    Module Name:
    if5_session.h

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/18     First implementation of andlink V2.6 spec
*/
#ifndef __IF5_SESSION_H__
#define __IF5_SESSION_H__
#include <andlink.h>
#include "MQTTAsync.h"

/******************MSG<-->HANDLER PAIRE STRUCT*********************/
typedef void(*if5_response_handler_t)(char *func_name, char *payload);
typedef void(*if5_request_handler_t)(char *func_name, char *payload);

typedef struct if5_request_handler_node_t {
    char *function;
    if5_request_handler_t handler;
    struct if5_request_handler_node_t *next;
}if5_request_handler_node_t;


typedef struct {
    char *function_name;
    if5_request_handler_t handler_func;
}if5_handler;


int  if5_session_init(andlink_context *al_ctx);

int if5_message_classify(MQTTAsync_message* message);

int if5_downward_keyvalue_parse(char *data, char *keyword, char *value);


#endif

