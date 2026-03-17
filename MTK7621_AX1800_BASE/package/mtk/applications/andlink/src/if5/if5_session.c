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
    if5_session.c

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/18     First implementation of andlink V2.6 spec
*/
#include <stdio.h>
#include <stdlib.h>

#include <if5_session.h>
#include <if5_request_handler.h>
#include <queue.h>
#include <utils.h>
#include <cJSON.h>
#include <string.h>
#include <coap_list.h>
#include "MQTTAsync.h"


extern LinkQueue if5_event_q;

andlink_context *if5_sess_al_ctx;

/*************handlder_queue and response queue***************/
static if5_request_handler_node_t *if5_handler_queue;

static if5_handler if5_hnd[] = {
    /*control*/
    {"XControl_WiFiParameterSync", if5_hnd_set_wifi_parm_sync},
    {"XControl_WiFiSwitch", if5_hnd_set_wifi_switch},
    {"XControl_RadioConfig", if5_hnd_set_radio_config},
    {"XControl_WPS", if5_hnd_set_wps_control},
    {"XControl_MacFilter", if5_hnd_set_mac_filter},
    {"XControl_Reboot", if5_hnd_set_reboot},
    {"XControl_LEDControl", if5_hnd_set_led_control},
    {"XControl_RoamingConfig", if5_hnd_set_roaming_config},
    {"XControl_File", if5_hnd_set_upgrade_fw},
    {"XControl_DeviceLimit", if5_hnd_set_devicelimit},
    {"XControl_TimerTask",if5_hnd_set_timertask},
    {"Unbind", if5_hnd_set_unbind},
    /*query*/
    {"XQuery_ApConfigInfo", if5_hnd_get_ap_config_info},
    {"XQuery_UplinkStatus", if5_hnd_get_uplink_status},
    {"XQuery_STAInfo", if5_hnd_get_sta_info},
    {"XQuery_WiFiStats", if5_hnd_get_wifi_stats},
    {"XQuery_AllDeviceLimit", if5_hnd_get_all_devicelimit},
    {"XQuery_AllTimerTask", if5_hnd_get_all_timertask},
    /*downward error*/
    {"Response_",if5_hnd_dnward_err_rsp}
};

/*************************************************
*
*Function name : if5_downward_keyvalue_parse()
*Description   : if5 mqtt downward json keyword
                 value parse
*Parameter    :
*        @data   intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_downward_keyvalue_parse(char *data, char *keyword, char *value) {
    cJSON * root = NULL;
    cJSON *func_value_item;

    if (data == NULL || value == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        goto error;
    }

    //func_method
    func_value_item = cJSON_GetObjectItem(root, keyword);
    if (!func_value_item) {
        DBGPRINT(DEBUG_ERROR, "get keyword fail\n");
        goto error;
    } else if (NULL == func_value_item->valuestring ) {
        DBGPRINT(DEBUG_ERROR, " null data\n");
        goto error;
    }else {
        memmove(value, func_value_item->valuestring, strlen(func_value_item->valuestring));
        DBGPRINT(DEBUG_TRACE, "%s: %s\n", keyword, value);
    }

    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return 0;
error:
    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return -1;
}


/*************************************************
*
*Function name : if5_register_req_handler()
*Description   : if5 CGW request handler init function
*Parameter    :
*        void
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_register_req_handler(char *function_name, if5_request_handler_t handler) {
    if5_request_handler_node_t *h = (if5_request_handler_node_t *)malloc(sizeof(if5_request_handler_node_t));
    memset(h, 0, sizeof(if5_request_handler_node_t));

    h->function = function_name;
    h->handler = handler;
    h->next = NULL;

    DBGPRINT(DEBUG_INFO, "hnd queue function: %s, handlder: %p, next: %p\n", h->function, h->handler, h->next);
    LL_PREPEND(if5_handler_queue, h);
    return 0;
}

/*************************************************
*
*Function name : if5_handler_init()
*Description   : if5 CGW request handler init function
*Parameter    :
*        void
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_handler_init() {
    int index = 0;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");

    for(index = 0; index < (sizeof(if5_hnd)/sizeof(if5_handler)); index ++) {
        if5_register_req_handler(if5_hnd[index].function_name, if5_hnd[index].handler_func);
    }
    DBGPRINT(DEBUG_TRACE, "==OUT==>\n");
    return 0;
}
/*************************************************
*
*Function name : if5_session_init()
*Description   : if5 sesssion parameter init in this function
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int  if5_session_init(andlink_context *al_ctx) {
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "andlink_ctx is null!\n");
        return -1;
    }
    
    if5_sess_al_ctx = al_ctx;

    DBGPRINT(DEBUG_TRACE, "==>\nCouldServerIP: %s\nCouldServerPort: %s\n\n", 
        if5_sess_al_ctx->if5_cgw_ip,
        if5_sess_al_ctx->if5_cgw_port);

    if (if5_handler_queue != NULL)
        if5_handler_queue = NULL;

    if5_handler_init();

    return 0;
}


/*************************************************
*
*Function name : if5_message_classify()
*Description   : if5_message_classify function
*Parameter       :
*        @topicName The topic associated with the received message.
*        @param message The MQTTAsync_message structurefor the received message.
*Return        :
*        0: Success, Other fail
*other           :
*        NA
*************************************************/

int if5_message_classify(MQTTAsync_message* message) {
    char *func_key = "function";
    char *func_value = NULL;
    if5_request_handler_node_t *out, *tmp;
    /*null check*/
    if (NULL== message) {
        DBGPRINT(DEBUG_ERROR,"input parameter is null!\n")
        return -1;
    }
    /*message print*/
    if (NULL == message) {
        DBGPRINT(DEBUG_ERROR,"message is null!\n")
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "PayLoay: %s\n", (char*)message->payload);
    DBGPRINT(DEBUG_TRACE, "PayLoay Len: %d\n", message->payloadlen);
    DBGPRINT(DEBUG_TRACE, "PayLoay str Len: %d\n", strlen((char *)message->payload));
    /*json parase*/
    func_value = os_malloc(func_value,128);
    if (NULL == func_value) {
        DBGPRINT(DEBUG_ERROR,"malloc func_value fail !\n");
        return -1;
    }
    if (0 != if5_downward_keyvalue_parse((char*)message->payload, func_key, func_value)) {
        DBGPRINT(DEBUG_ERROR,"funcation keyword is invalid!\n");
        return -1;
    }
    /*mesage handler*/
    LL_FOREACH_SAFE(if5_handler_queue, out, tmp) {
        if (out != NULL) {
            if (strcmp(out->function, func_value) == 0) {
                DBGPRINT(DEBUG_TRACE, "cmp ok function:%s, handler: %p\n", out->function, out->handler);
                out->handler(out->function, (char*)message->payload);
                break;
            }else {
                DBGPRINT(DEBUG_INFO, "function:%s\n", out->function);
            }
        }
    }
    /*memory free*/
    if (NULL != func_value) {
        free(func_value);
        func_value = NULL;
    }
    return 0;
}



