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
    if5_reuest_handler.h

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/20     First implementation of andlink V2.6 spec
*/

#include <stdio.h>
#include <stdlib.h>
#include <if5_request_handler.h>
#include <if5_session.h>
#include <if5_state_machine.h>
#include <if5_mqtt.h>
#include <coap_list.h>
#include <utils.h>
#include <queue.h>
#include <constants.h>
#include <cJSON.h>
#include <message_handle.h>
#include <coap_server.h>
#include "../wifi/wifi_sdk.h"
#include <wifi.h>
#include "../server/response_data_info.h"
#include <linux/limits.h>
#include <data.h>


#define MAX_TRANSMIT_POWER_STR_LEN 3
#define MAX_CHAR_TYPE_STR_LEN 4    //-128~127
#define MAX_UNSIGNED_SHORT_TYPE_STR_LEN 5    //0~65535
#define MAX_UNSIGNED_INT_TYPE_STR_LEN 10    //0~4294967295, 4bytes in openWRT
#define MAX_UNSIGNED_FOLAT_TYPE_STR_LEN 16
#define DECIMAL 10

extern LinkQueue if5_event_q;
extern wifi_table wtbl;
extern andlink_context *if5_sess_al_ctx;
extern const gateway_request_wifi_switch_data_key gwReqWfSwitchDataKey;
extern const gateway_request_parameter_sync_key gwReqParaCommonKey;
extern const gateway_request_parameter_sync_data_key gwReqParaSyncDataKey;
extern const gateway_request_parameter_sync_configurations_key gwReqParaSyncConfigKey;
extern const gateway_request_radio_config_data_key gwReqRadioConfigDataKey;
extern const gateway_request_wps_control_data_key gwReqWpsCtlDataKey;
extern const gateway_request_device_reboot_data_key gwReqDeviceRebtDataKey;
extern const gateway_request_mac_filter_data_key gwReqMacFilterDataKey;
extern const gateway_request_led_control_data_key gwReqLedCtlDataKey;
extern const gateway_request_roaming_config_data_key gwReqroamingCtlDataKey;
extern const gateway_request_roaming_config_Qos_key gwReqroamingCtlQosKey;
extern const gateway_request_upgrade_key gwReqUpgradeKey;
extern const wifi_response_common_key wfRespCommKey;
extern const wifi_response_config_info_data_key wfRespConfigInfoDataKey;
extern const wifi_response_config_info_radio_key wfRespConfigInfoRadioKey;
extern const wifi_response_config_info_configurations_key wfRespConfigInfoCongusKey;
extern const wifi_response_uplink_status_data_key wfRespUplkStatusDataKey;
extern const wifi_response_staInfo_devices_key wfRespStaInfoDevicesKey;
extern const wifi_response_staInfo_data_key wfRespStaInfoDataKey;
extern const wifi_response_staInfo_devices_key wfRespStaInfoDevicesKey;
extern const wifi_response_wifi_status_subSta_key wfRespWfStaSubStaKey;
extern const wifi_response_wifi_status_data_key wfRespWfStaDataKey;
extern unsigned int EasyMeshRole;
extern volatile int connected;
extern volatile int published;
unsigned int FwUpgrade;

/*if5 sepcicl key*/
const if5_spec_timertask_key if5_gwReq_timertask_Key =
        {"Operation", "TaskId", "TimeOffset", "Week", "Enable", "Action", "TimeOffset2", "Index"};
const if5_spec_devicelimit_key if5_gwReq_devlimit_Key =
        {"Devices", "DeviceMac", "RxRate", "TxRate"};

const if5_special_comm_rsp_key if5_wfRespCommonKey =
        { "eventType","deviceId", "timestamp","respCode", "respCont"};

if5_req_rsp_eventType if5_succ_req_rsp_eventtype[]= {
                                                        {"XControl_WiFiSwitch","XData_WiFiSwitch"},
                                                        {"XControl_RadioConfig","XData_RadioConfig"},
                                                        {"XControl_WPS","XData_WPS"},
                                                        {"XControl_MacFilter","XData_MacFilter"},
                                                        {"XControl_Reboot","XData_Reboot"},
                                                        {"XControl_LEDControl","XData_LEDControl"},
                                                        {"XControl_RoamingConfig","XData_RoamingConfig"},
                                                        {"XControl_DeviceLimit","XData_DeviceLimit"},
                                                        {"XControl_WiFiParameterSync","XData_WiFiParameterSync"},
                                                        {"XControl_TimerTask","XData_TimerTask"}
                                                    };
if5_req_rsp_eventType if5_err_req_rsp_eventtype[]= {
                                                        {"XControl_WiFiSwitch","Response_WiFiSwitch"},
                                                        {"XControl_RadioConfig","Response_RadioConfig"},
                                                        {"XControl_WPS","Response_WPS"},
                                                        {"XControl_MacFilter","Response_MacFilter"},
                                                        {"XControl_Reboot","Response_Reboot"},
                                                        {"XControl_LEDControl","Response_LEDControl"},
                                                        {"XControl_RoamingConfig","Response_RoamingConfig"},
                                                        {"XControl_DeviceLimit","Response_DeviceLimit"},
                                                        {"XControl_WiFiParameterSync","Response_WiFiParameterSync"},
                                                        {"XControl_TimerTask","Response_TimerTask"}
                                                    };


/*andlink if5 query infos api*/
int if5_get_ap_config(andlink_context *al_ctx);
int if5_get_sta_info(andlink_context *al_ctx);
int if5_get_uplink_status(andlink_context *al_ctx);
int if5_get_stats_info(andlink_context *al_ctx);
int if5_get_devlimit_info(andlink_context * al_ctx);
int if5_get_alltimertask_info(andlink_context * al_ctx);



/*andlink if5 request callbacks total*/
void if5_wifi_call_back(void *cmd);

/*andlink if5 request callbacks api*/
void if5_send_wifi_excute_result(gw_cmd *gwcmd, int result, if5_wifi_response_cb_arg * arg);
void if5_send_callback_apConfig_info(int result, gw_cmd *gwcmd);
void if5_send_callback_sta_info(int result, gw_cmd *gwcmd);
void if5_send_callback_uplink_info(int result, gw_cmd *gwcmd);
void if5_send_callback_stats_info(int result, gw_cmd *gwcmd);
void if5_send_callback_timertask(int result, gw_cmd *gwcmd);
void if5_send_callback_devlimit_info(int result, gw_cmd *gwcmd);
void if5_send_error_result(andlink_context * al_ctx, char * eventType, int respCode);

/*andlink if5 xcontrol functions api*/
int if5_led_control(andlink_context *al_ctx, int ledOnOff, char *recv_msg);
int if5_wps_control(andlink_context *al_ctx, char *radio, char *recv_msg);
int if5_reboot_control(andlink_context *al_ctx, char *controlType, char *recv_msg);
int if5_wifi_switch_control(andlink_context * al_ctx,char * radio,int * enable,int * index,char * recv_msg);
int if5_wifi_power_control(andlink_context *al_ctx, char *radio, char *transmitPower, char *recv_msg);
int if5_set_mac_filter(andlink_context *al_ctx, int macFilterEnable, int macFilterPolicy,
                        char *macFilterEntries, char *recv_msg);
int if5_roaming_config(andlink_context *al_ctx, struct gw_rep_cmd_roaming_set *proam_set_info, char *recv_msg);
int if5_wifi_parameter_sync(andlink_context *al_ctx, char *syncCode,
                            gateway_request_parameter_sync_configurations_value *configArray,
                            int configArraySize,char *recv_msg);
int if5_wifi_set_timertask_control(andlink_context *al_ctx,
                            if5_spec_timertask_value *if5_timertask_value,
                            char *recv_msg);
int if5_wifi_set_devlimit_control(andlink_context *al_ctx,
                            if5_spec_devicelimit_value *if5_devlimit_value,
                            char *recv_msg);

/*action memory free*/
static int if5_devlimit_free_value(struct device_limit * pdevice_limit);


/*cjson value get api*/
extern server_status_t getStringValue(char **out, cJSON *root, const char *key);
extern server_status_t getLongValue(long *out, cJSON *root, const char *key);
server_status_t getIntValue(int *out, cJSON *root, const char *key);
extern void freeStringPtrItem(char *item);
extern void freeIntPtrItem(int *item);


/*control*/
/*************************************************
*
*Function name : if5_hnd_set_wifi_parm_sync()
*Description   : if5 message handler get parameter set function
                 on 2.4G or 5G, then send message to wifi seting
                 parameter.
*Parameter       :
*        @payload    intput mqtt payload data
*        @func_name get the json keyword function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_set_wifi_parm_sync(char *func_name, char *payload){
    int result = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    cJSON *configurations_array;
    int i = 0;
    int array_size;//configuration item array size;
    cJSON *configuration_item;

    gateway_request_parameter_sync_configurations_value configArray[16];

    //get request parameter
    char *syncCode = NULL;
    char *radio = NULL;
    int *index = NULL;
    int *enable = NULL;
    char *ssid = NULL;
    char *securityMode = NULL;
    char *pwd = NULL;
    int *maxAssociNum = NULL;
    int *ssidAdverEnabled = NULL;
	
	if(EasyMeshRole == 2)
	{
		DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
		err_rspcode = IF5_INVALID_COMMAND;
		goto error;
	}

    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        //get syncCode value: andlinkv2.6 v1.1.1 not have this synCode
        #if 0
        result = getStringValue(&syncCode, data_root, gwReqParaSyncDataKey.syncCode_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_ERROR, "Get syncCode fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        #endif
        /*get configurations_array infos*/
        configurations_array = cJSON_GetObjectItem(data_root, gwReqParaSyncDataKey.configuration_key);
        if (NULL == configurations_array || configurations_array->type != cJSON_Array) {
            DBGPRINT(DEBUG_ERROR, "Get configurations_array fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }else {

            array_size = cJSON_GetArraySize(configurations_array);

            for (i = 0; i < array_size; i++) {
                configuration_item = cJSON_GetArrayItem(configurations_array, i);
                if (configuration_item->type == cJSON_Object) {
                    /*set configuration radio value*/
                    result = getStringValue(&radio, configuration_item, gwReqParaSyncConfigKey.radio_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get radio value fail\n");
                        err_rspcode = IF5_LACK_ARGUMENT;
                        goto error;
                    }
                    configArray[i].radio_value = radio;

                    /*set configuration index value*/
                    index = (int *)malloc(sizeof(int));
                    result = getIntValue(index, configuration_item, gwReqParaSyncConfigKey.index_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get index value fail\n");
                        err_rspcode = IF5_LACK_ARGUMENT;
                        goto error;
                    }
                    configArray[i].index_value = index;

                    /*set configuration enable value*/
                    enable = (int *)malloc(sizeof(int));
                    result = getIntValue(enable, configuration_item, gwReqParaSyncConfigKey.enable_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get enable value fail\n");
                        err_rspcode = IF5_LACK_ARGUMENT;
                        goto error;
                    }
                    configArray[i].enable_value = enable;
                    
                    /*set configuration ssid value*/
                    result = getStringValue(&ssid, configuration_item, gwReqParaSyncConfigKey.ssid_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get ssid value fail\n");
                        err_rspcode = IF5_LACK_ARGUMENT;
                        goto error;
                    }
                    configArray[i].ssid_value = ssid;
                    DBGPRINT(DEBUG_TRACE, "get configArray[%d].ssid_value=%s\n", i, configArray[i].ssid_value);

                    /*set configuration security mode*/
                    result = getStringValue(&securityMode, configuration_item, gwReqParaSyncConfigKey.securityMode_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get securityMode value fail\n");
                        err_rspcode = IF5_LACK_ARGUMENT;
                        goto error;
                    }
                    configArray[i].securityMode_value = securityMode;

                    /*set configuration pwd*/
                    result = getStringValue(&pwd, configuration_item, gwReqParaSyncConfigKey.pwd_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get pwd value fail\n");
                        err_rspcode = IF5_LACK_ARGUMENT;
                        goto error;
                    }
                    configArray[i].pwd_value = pwd;

                    /*set configuration max associate num*/
                    maxAssociNum = (int *)malloc(sizeof(int));
                    result = getIntValue(maxAssociNum, configuration_item, gwReqParaSyncConfigKey.maxAssociateNum_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get maxAssociNum value fail\n");
                        /* set default value*/
                        *maxAssociNum = 32;
                    }
                    configArray[i].maxAssociateNum_value = maxAssociNum;

                    //set configuration ssid advertisement enabled
                    ssidAdverEnabled = (int *)malloc(sizeof(int));
                    result = getIntValue(ssidAdverEnabled, configuration_item, gwReqParaSyncConfigKey.ssidAdvertisementEnabled_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get ssidAdverEnabled value fail\n");
                        /*set default value*/
                        *ssidAdverEnabled = 1;
                    }
                    configArray[i].ssidAdvertisementEnabled_value = ssidAdverEnabled;
                }else {
                    DBGPRINT(DEBUG_WARN, "get configurations_array value fail\n");
                    err_rspcode = IF5_LACK_ARGUMENT;
                    goto error;
                }
            }
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        result = if5_wifi_parameter_sync(if5_sess_al_ctx, syncCode, configArray, array_size,payload);
        DBGPRINT(DEBUG_TRACE, "<==if5_wifi_parameter_sync==\n");
        if (result == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }
    DBGPRINT(DEBUG_TRACE, "<==memory  free OUT==\n");
    freeStringPtrItem(syncCode);
    freeStringPtrItem(radio);
    freeIntPtrItem(index);
    freeIntPtrItem(enable);
    freeStringPtrItem(ssid);
    freeStringPtrItem(securityMode);
    freeStringPtrItem(pwd);
    freeIntPtrItem(maxAssociNum);
    freeIntPtrItem(ssidAdverEnabled);
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    DBGPRINT(DEBUG_TRACE, "<==memory  free OUT==\n");
    freeStringPtrItem(syncCode);
    freeStringPtrItem(radio);
    freeIntPtrItem(index);
    freeIntPtrItem(enable);
    freeStringPtrItem(ssid);
    freeStringPtrItem(securityMode);
    freeStringPtrItem(pwd);
    freeIntPtrItem(maxAssociNum);
    freeIntPtrItem(ssidAdverEnabled);
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_wifi_switch()
*Description   : if5 message handler get switch on/off wifi on 2.4G or 5G, then
                 send message to wifi to switch on/off wifi.
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keyword function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_set_wifi_switch(char *func_name, char *payload){
    int result = -1;
    int wfSwitchRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    char *radio = NULL;
    const char *if5_index_key = "Index";
    int enable = -1;
    int if5_index_val = 0;
	
	if(EasyMeshRole == 2)
	{
		DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
		err_rspcode = IF5_INVALID_COMMAND;
		goto error;
	}
	
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get  radio infos*/
        result = getStringValue(&radio, data_root, gwReqWfSwitchDataKey.radio_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        /*get enable infos*/
        result = getIntValue(&enable, data_root, gwReqWfSwitchDataKey.enable_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get enable value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }

        /*get index value*/
        result = getIntValue(&if5_index_val, data_root, if5_index_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get index value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        wfSwitchRes = if5_wifi_switch_control(if5_sess_al_ctx, radio, &enable, &if5_index_val,payload);
        if (wfSwitchRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_radio_config()
*Description   : if5 message handler get radio power set  wifi on 2.4G  5G or all, then
                 send message to wifi to  set wifi power.
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keyword function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_set_radio_config(char *func_name, char *payload){
    int result = -1;
    int radioConfigRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    char *radio = NULL;
    char *transmitPower = NULL;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get  radio infos*/
        result = getStringValue(&radio, data_root, gwReqRadioConfigDataKey.radio_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        /*get transmitPower infos*/
        result = getStringValue(&transmitPower, data_root, gwReqRadioConfigDataKey.transmitPower_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get transmitPower value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        radioConfigRes = if5_wifi_power_control(if5_sess_al_ctx, radio, transmitPower, payload);
        if (radioConfigRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}
/*************************************************
*
*Function name : if5_hnd_set_wps_control()
*Description   : if5 message handler get open wps, then
                 send message to wifi to set wps
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_set_wps_control(char *func_name, char *payload){
    int result = -1;
    int wpsCtlRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    char *radio = NULL;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get wps radio infos*/
        result = getStringValue(&radio, data_root, gwReqWpsCtlDataKey.radio_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        wpsCtlRes = if5_wps_control(if5_sess_al_ctx, radio, payload);
        //if6_wps_control
        if (wpsCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_mac_filter()
*Description   : if5 message handler get macfilter contrl, then
                 send message to wifi to set macfilter
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_set_mac_filter(char *func_name, char *payload){
    int result = -1;
    int macFilterRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    int macFilterEnable = -1;
    int macFilterPolicy = -1;
    char *macFilterEntries = NULL;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get macFilterEnable  infos*/
        result = getIntValue(&macFilterEnable, data_root, gwReqMacFilterDataKey.MacFilterEnable_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get macFilterEnable value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }

        /*get macFilterPolicy  infos*/
        result = getIntValue(&macFilterPolicy, data_root, gwReqMacFilterDataKey.MacFilterPolicy_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get macFilterPolicy value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }

        /*get macFilterEntries  infos*/
        result = getStringValue(&macFilterEntries, data_root, gwReqMacFilterDataKey.MacFilterEntries_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get macFilterPolicy value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }

    /*set msg to wifi sdk*/
    if (result == 1) {
        macFilterRes = if5_set_mac_filter(if5_sess_al_ctx, macFilterEnable, macFilterPolicy, 
        macFilterEntries, payload);

        if (macFilterRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_reboot()
*Description   : if5 message handler get reboot or reselect
                 channel contrl, then send message to wifi to do
*Parameter       :
*        @func_name get the json keywaord function value
*        @payload    intput mqtt payload data
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_set_reboot(char *func_name, char *payload){
    int result = -1;
    int rebootCtlRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    char *controlType = NULL;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get controltype infos*/
        result = getStringValue(&controlType, data_root, gwReqDeviceRebtDataKey.ControlType_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get controltype value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        rebootCtlRes = if5_reboot_control(if5_sess_al_ctx, controlType, payload);
        if (rebootCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}
/*************************************************
*
*Function name : if5_hnd_set_led_control()
*Description   : if5 message handler get set led, then
                 set message to wifi to set led
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_set_led_control(char *func_name, char *payload){
    int ledOnOff = -1;
    int result = -1;
    int ledCtlRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        result = getIntValue(&ledOnOff, data_root, gwReqLedCtlDataKey.LEDOnOff_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get ledOnOff value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        ledCtlRes = if5_led_control(if5_sess_al_ctx, ledOnOff, payload);
        if (ledCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_roaming_config()
*Description   : if5 message handler get set roaming.
*Parameter       :
*        @func_name get the json keywaord function value
*        @payload    intput mqtt payload data
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_set_roaming_config(char *func_name, char *payload){
    int result = -1;
    int roamingConfigRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    int roamingSwitch = -1;
    int lowRssi2G = SCHAR_MIN;//-128
    int lowRssi5G = SCHAR_MIN;//-128
    struct gw_rep_cmd_roaming_set roam_conf_info = {0};
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get roaming_switch infos*/
        result = getIntValue(&roamingSwitch, data_root, gwReqroamingCtlDataKey.RoamingSwitch_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get roamingSwitch value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }

        /*get lowRssi2G infos*/
        result = getIntValue(&lowRssi2G, data_root, gwReqroamingCtlDataKey.LowRSSI2Point4G_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get lowRssi2G value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }

        /*get lowRssi5G infos*/
        result = getIntValue(&lowRssi5G, data_root, gwReqroamingCtlDataKey.LowRSSI5G_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get lowRssi5G value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
    }
    
    /*set msg to wifi sdk*/
    if (result == 1) {
        //init roam_conf_info
        roam_conf_info.RoamingSwitch = (unsigned char)wtbl.roam_conf_info.roam_switch;
        roam_conf_info.LowRSSI2G = wtbl.roam_conf_info.lowRssi2G;
        roam_conf_info.LowRSSI5G = wtbl.roam_conf_info.lowRssi5G;
        roam_conf_info.LowQOS.pkt_loss = wtbl.roam_conf_info.LowQOS.pkt_loss;
        roam_conf_info.LowQOS.retry_ratio = wtbl.roam_conf_info.LowQOS.retry_ratio;
        roam_conf_info.LowQOS.xindex = wtbl.roam_conf_info.LowQOS.xindex;
        roam_conf_info.DetectPeriod = wtbl.roam_conf_info.DetectPeriod;
        roam_conf_info.RSSICheckDelta = wtbl.roam_conf_info.RSSICheckDelta;
        roam_conf_info.DismissTime = wtbl.roam_conf_info.DismissTime;
        
        if(roamingSwitch != -1)
            roam_conf_info.RoamingSwitch = (unsigned char)roamingSwitch;

        if(lowRssi2G != SCHAR_MIN)
            roam_conf_info.LowRSSI2G = (char) lowRssi2G;

        if(lowRssi5G != SCHAR_MIN)
            roam_conf_info.LowRSSI5G = (char) lowRssi5G;
        
        roamingConfigRes = if5_roaming_config(if5_sess_al_ctx, &roam_conf_info, payload);
        if (roamingConfigRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }

    return ;
}


void if5_hnd_set_upgrade_fw(char *func_name, char *payload){
	FILE *fp=NULL;
	cJSON *root = NULL;
	int upgradeRes = 0;
	int upgrade_rspcode = 0;
	char *upgrade_rspcont = NULL;
	
    DBGPRINT(DEBUG_TRACE, "==IN==> payload,%s \n", payload);
	
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
	
	if(FwUpgrade != 2)
	{
		root = cJSON_Parse(payload);
		if(root !=NULL)
		{
			char *ptr = cJSON_PrintUnformatted(root);
			
			fp = fopen("/etc/andlink/fwupgrade.conf", "w");
			if(fp != NULL)
			{
				DBGPRINT(DEBUG_WARN, "### %s ### write to /etc/andlink/fwupgrade.conf [%s] \n", __func__, ptr);
				fputs(ptr, fp);
				fclose(fp);
			}

			if(ptr)
				free(ptr);
			
			if(root)
				cJSON_Delete(root);
		}
	}
	
	FwUpgrade=1;
	
    /*set msg to wifi sdk*/
	upgradeRes = if5_set_upgrade_fw(if5_sess_al_ctx, payload);
	if (upgradeRes == ACTION_STATUS_SUCCESS) {
		DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
	} else {
		DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
		upgrade_rspcode = 2003;
		upgrade_rspcont = "1";
		if5_send_upgrade_result(if5_sess_al_ctx, func_name, upgrade_rspcode, upgrade_rspcont);
		
		FwUpgrade = 0;
		if(connected == 1)
		{
			DBGPRINT(DEBUG_WARN, "### %s ### connected=%d remove fwupgrade.conf \n", __func__, connected);
			remove("/etc/andlink/fwupgrade.conf");
		}
	}

	freeStringPtrItem(upgrade_rspcont);

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;
}

/*************************************************
*
*Function name : if5_hnd_set_timertask()
*Description   : if5 message handler to set timer task, 
                 reboot device at special day of week
                 offset seconds 00:00 clock.
*Parameter       :
*        @func_name get the json keywaord function value
*        @payload    intput mqtt payload data
*Return        :
*        void
*other           :
*        NA
*************************************************/
void if5_hnd_set_timertask(char *func_name, char *payload) {
    int result = -1;
    int rebootCtlRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    if5_spec_timertask_value if5_gwResquest_timertask_value;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");

    /*test str*/
    #if 0
    static int payload_idx = 0;
    char *test_payload0 = "{\"function\": \"XControl_TimerTask\",\"deviceId\": \"CMCC-30103-020FB5288050\",\"data\": {\"Operation\": \"Add\",\"TaskId\": \"00112233445566778899aabbccddeeff\",\"TimeOffset\": 3600,\"Week\": 7,\"Enable\": 1,\"Action\": \"ToReboot\"}}";
    char *test_payload1 = "{\"function\": \"XControl_TimerTask\",\"deviceId\": \"CMCC-30103-020FB5288050\",\"data\": {\"Operation\": \"Update\",\"TaskId\": \"00112233445566778899aabbccddeeff\",\"TimeOffset\": 3600,\"Week\": 6,\"Enable\": 1,\"Action\": \"ToReboot\"}}";
    char *test_payload2 = "{\"function\": \"XControl_TimerTask\",\"deviceId\": \"CMCC-30103-020FB5288050\",\"data\": {\"Operation\": \"Delete\",\"TaskId\": \"00112233445566778899aabbccddeeff\",\"TimeOffset\": 3600,\"Week\": 7,\"Enable\": 1,\"Action\": \"ToReboot\"}}";
    #endif
    /*test str*/
    
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    /*test add start*/
    #if 0
    if (payload_idx == 0) {
        root = cJSON_Parse(test_payload0);
        payload_idx++;
    }else if (payload_idx == 1){
        root = cJSON_Parse(test_payload1);
        payload_idx++;
    }else {
        root = cJSON_Parse(test_payload2);
        payload_idx = 0;
    }
    /*test add end*/
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    #endif
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get Operation info*/
        result = getStringValue(&if5_gwResquest_timertask_value.Opertion, data_root, if5_gwReq_timertask_Key.operation);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get Opertion value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "get Opertion value: %s\n", if5_gwResquest_timertask_value.Opertion);
        /*TaskId*/
        result = getStringValue(&if5_gwResquest_timertask_value.TaskId, data_root, if5_gwReq_timertask_Key.taskid);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get TaskId value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "get TaskId value: %s\n", if5_gwResquest_timertask_value.TaskId);
        /*TimeOffset*/
        result = getLongValue(&if5_gwResquest_timertask_value.TimeOffset, data_root, if5_gwReq_timertask_Key.timeoffset);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get TimeOffset value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "get TimeOffset value: %ld\n", if5_gwResquest_timertask_value.TimeOffset);
        /*Week*/
        result = getIntValue(&if5_gwResquest_timertask_value.week, data_root, if5_gwReq_timertask_Key.week);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get week value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "get week value: %d\n", if5_gwResquest_timertask_value.week);
        /*Enable*/
        result = getIntValue(&if5_gwResquest_timertask_value.enable, data_root, if5_gwReq_timertask_Key.enable);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get enable value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "get enable value: %d\n", if5_gwResquest_timertask_value.enable);
        /*Action*/
        result = getStringValue(&if5_gwResquest_timertask_value.Action, data_root, if5_gwReq_timertask_Key.action);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get Action value fail\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "get Action value: %s\n", if5_gwResquest_timertask_value.Action);
        /*only in healthmode have this 2 iteams*/
        if (0 == strcmp(if5_gwResquest_timertask_value.Action,"ToSetHealthMode")){
            /*TimeOffset2*/
            result = getLongValue(&if5_gwResquest_timertask_value.TimeOffset2, data_root, if5_gwReq_timertask_Key.timeoffset2);
            if (result == -1) {
                DBGPRINT(DEBUG_WARN, "get TimeOffset2 value fail\n");
                err_rspcode = IF5_LACK_ARGUMENT;
                goto error;
            }
            DBGPRINT(DEBUG_TRACE, "get TimeOffset2 value: %ld\n", if5_gwResquest_timertask_value.TimeOffset2);
            /*Index*/ 
            /*1-4: 2G WIFI interface, 5-8: 5G wifi, 0 all interface*/
            result = getIntValue(&if5_gwResquest_timertask_value.Index, data_root, if5_gwReq_timertask_Key.index);
            if (result == -1) {
                DBGPRINT(DEBUG_WARN, "get Action Index fail\n");
                err_rspcode = IF5_LACK_ARGUMENT;
                goto error;
            }
            DBGPRINT(DEBUG_TRACE, "get Index value: %d\n", if5_gwResquest_timertask_value.enable);
        }
    }
    /*set msg to wifi sdk*/
    if (result == 1) {
        rebootCtlRes = if5_wifi_set_timertask_control(if5_sess_al_ctx, &if5_gwResquest_timertask_value, payload);
        if (rebootCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(if5_gwResquest_timertask_value.Opertion);
    freeStringPtrItem(if5_gwResquest_timertask_value.TaskId);
    freeStringPtrItem(if5_gwResquest_timertask_value.Action);
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(if5_gwResquest_timertask_value.Opertion);
    freeStringPtrItem(if5_gwResquest_timertask_value.TaskId);
    freeStringPtrItem(if5_gwResquest_timertask_value.Action);
    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_devicelimit()
*Description   : if5 message handler to set timer task, 
                 reboot device at special day of week
                 offset seconds 00:00 clock.
*Parameter       :
*        @func_name get the json keywaord function value
*        @payload    intput mqtt payload data
*Return        :
*        void
*other           :
*        NA
*************************************************/
void if5_hnd_set_devicelimit(char *func_name, char *payload) {
    int result = -1;
    int rebootCtlRes = -1;
    int idx = 0;
    int array_size = 0;
    int err_rspcode = IF5_RECV_SUCCESS;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
    cJSON *devices_array = NULL;
    cJSON *devices_item = NULL;
    if5_spec_devicelimit_value *pif5_gwreq_devlimit_val = NULL;
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");

    //char * test_payload = "{\"function\": \"XControl_DeviceLimit\",\"deviceId\": \"CMCC-30103-020FB5288050\",\"data\": {\"Devices\": [{\"DeviceMac\": \"AABBCCDDEEFF\",\"RxRate\": \"100\",\"TxRate\": \"100\"},{\"DeviceMac\": \"99BBCCDDEEFF\",\"RxRate\": \"100\",\"TxRate\": \"100\"}]}}";
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    /*test add start*/
    //root = cJSON_Parse(test_payload);
    /*test add end*/
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        err_rspcode = IF5_LACK_ARGUMENT;
        goto error;
    }else {
        /*get Deices array info*/
        devices_array = cJSON_GetObjectItem(data_root, if5_gwReq_devlimit_Key.devices);
        if (NULL == devices_array || devices_array->type != cJSON_Array) {
            DBGPRINT(DEBUG_ERROR, "Get devices_array fail or not JSON Array!\n");
            err_rspcode = IF5_LACK_ARGUMENT;
            goto error;
        }
        array_size = cJSON_GetArraySize(devices_array);
        pif5_gwreq_devlimit_val = os_malloc(pif5_gwreq_devlimit_val, sizeof(if5_spec_devicelimit_value));
        pif5_gwreq_devlimit_val->device = os_malloc(pif5_gwreq_devlimit_val->device, sizeof(if5_spec_devicelimit_item) * array_size);
        for (idx = 0; idx < array_size; idx ++) {
            devices_item = cJSON_GetArrayItem(devices_array, idx);
            /*DecviceMac*/
            result = getStringValue(&pif5_gwreq_devlimit_val->device[idx].devicemac, devices_item, if5_gwReq_devlimit_Key.devicemac);
             if (result == -1) {
                DBGPRINT(DEBUG_WARN, "idx(%d): get devicemac fail\n", idx);
                err_rspcode = IF5_LACK_ARGUMENT;
                goto error;
            }
            /*RxRate*/
            result = getStringValue(&pif5_gwreq_devlimit_val->device[idx].rx_rate, devices_item, if5_gwReq_devlimit_Key.rx_rate);
             if (result == -1) {
                DBGPRINT(DEBUG_WARN, "idx(%d): get rx_rate fail\n", idx);
                err_rspcode = IF5_LACK_ARGUMENT;
                goto error;
            }
            /*TxRate*/
            result = getStringValue(&pif5_gwreq_devlimit_val->device[idx].tx_rate, devices_item, if5_gwReq_devlimit_Key.tx_rate);
             if (result == -1) {
                DBGPRINT(DEBUG_WARN, "idx(%d): get tx_rate fail\n", idx);
                err_rspcode = IF5_LACK_ARGUMENT;
                goto error;
            }
            /*cnt ++*/
            pif5_gwreq_devlimit_val->cnt ++;
        }

      }
    /*set msg to wifi sdk*/
    if (result == 1) {
        rebootCtlRes = if5_wifi_set_devlimit_control(if5_sess_al_ctx, pif5_gwreq_devlimit_val, payload);
        if (rebootCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            err_rspcode = IF5_INVALID_COMMAND;
            goto error;
        }
    }

    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }
    os_free(pif5_gwreq_devlimit_val->device);
    os_free(pif5_gwreq_devlimit_val);
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;

error:
    /*send error to mqtt broker*/
    if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }
    os_free(pif5_gwreq_devlimit_val->device);
    os_free(pif5_gwreq_devlimit_val);
    return ;
}

/*************************************************
*
*Function name : if5_hnd_set_unbind()
*Description   : if5 message handler get message to unbind
*                 clean andlink releated infos in nvram
*Parameter       :
*        @func_name : get the json keywaord function value
*        @payload :    intput mqtt payload data
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_set_unbind(char *func_name, char *payload) {
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    if (NULL == func_name || NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return;
    }
#if 0
    int get_devide_id = -1;
    char *deviceStored = NULL;
    //clear data in flash
    get_devide_id = andlink_nvram_get(&deviceStored, IF5_KEY_DEVICE_ID);
    DBGPRINT(DEBUG_TRACE, "get_devide_id: %d\n",get_devide_id);
    DBGPRINT(DEBUG_TRACE, "deviceStored: %s !\n", deviceStored);
    DBGPRINT(DEBUG_TRACE, "deviceStored: %s !\n", if5_sess_al_ctx->if5_deviceId);
    if (get_devide_id == 0 && strcmp(if5_sess_al_ctx->if5_deviceId, deviceStored) == 0) {
        DBGPRINT(DEBUG_TRACE, "deviceStored == if5_deviceId : %s !\n", deviceStored);
        enQueue(&if5_event_q, EVENT_IF5_UNBIND);
    }
#endif
    enQueue(&if5_event_q, EVENT_IF5_UNBIND);
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;
}


/*************************************************
*
*Function name : if5_hnd_get_ap_config_info()
*Description   : if5 message handler get apconfig paremeter
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_get_ap_config_info(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    int err_rspcode = IF5_RECV_SUCCESS;
    int getInfoRes = -1;

    // get value from wifi sdk
    getInfoRes = if5_get_ap_config(if5_sess_al_ctx);
    if (getInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }

    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;
}
/*************************************************
*
*Function name : if5_hnd_get_uplink_status()
*Description   : if5 message handler get uplink status
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_get_uplink_status(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    int getInfoRes = -1;
    int err_rspcode = IF5_RECV_SUCCESS;

    // get value from wifi sdk
    getInfoRes = if5_get_uplink_status(if5_sess_al_ctx);
    if (getInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;
}
/*************************************************
*
*Function name : if5_hnd_get_sta_info()
*Description   : if5 message handler get stations stations
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_hnd_get_sta_info(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    int getInfoRes = -1;

    // get value from wifi sdk
    getInfoRes = if5_get_sta_info(if5_sess_al_ctx);
    if (getInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        int err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;
}

/*************************************************
*
*Function name : if5_hnd_get_sta_info()
*Description   : if5 message handler get stations stations
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_get_wifi_stats(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    #if 1
    int getStatsInfoRes = -1;
    // get value from wifi sdk
    getStatsInfoRes = if5_get_stats_info(if5_sess_al_ctx);
    if (getStatsInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        int err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    #endif
    return;
}

/*************************************************
*
*Function name : if5_hnd_all_devicelimit()
*Description   : if5 message handler get all device limite rate
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_get_all_timertask(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    #if 1
    int getDevLimtInfoRes = -1;
    // get value from wifi sdk
    //getDevLimtInfoRes = if5_get_devlimit_info(if5_sess_al_ctx);
    getDevLimtInfoRes = if5_get_alltimertask_info(if5_sess_al_ctx);
    if (getDevLimtInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        int err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    #endif
    return;
}

/*************************************************
*
*Function name : if5_hnd_all_devicelimit()
*Description   : if5 message handler get all device limite rate
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_get_all_devicelimit(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    #if 1
    int getDevLimtInfoRes = -1;
    // get value from wifi sdk
    getDevLimtInfoRes = if5_get_devlimit_info(if5_sess_al_ctx);
    //getDevLimtInfoRes = if5_get_alltimertask_info(if5_sess_al_ctx);
    if (getDevLimtInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        int err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    #endif
    return;
}

#if 0
/*************************************************
*
*Function name : if5_hnd_get_all_timertask()
*Description   : if5 message handler get all timer task
*Parameter       :
*        @data    intput mqtt payload data
*        @func_value get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_get_all_timertask(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    #if 1
    int getTimerTskInfoRes = -1;
    // get value from wifi sdk
    getTimerTskInfoRes = if5_get_stats_info(if5_sess_al_ctx);
    if (getTimerTskInfoRes == 0) {
        DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
    } else {
        DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
        int err_rspcode = IF5_UNKNOW_ERROR;
        if5_send_error_result(if5_sess_al_ctx, func_name, err_rspcode);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    #endif
    return;
}
#endif

/*************************************************
*
*Function name : if5_hnd_dnward_err_rsp()
*Description   : if5 message handler get upward data error, broker
                 send downward rsp.
*Parameter       :
*        @payload    intput mqtt payload data
*        @func_name get the json keywaord function value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_hnd_dnward_err_rsp(char *func_name, char *payload){
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
    
    DBGPRINT(DEBUG_TRACE, "func_name: %s, payload: %s !\n", func_name, payload);
   
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return;
}


/*************************************************
*
*Function name : if5_wifi_call_back()
*Description   : if5 wifi sdk callback
*Parameter       :
*        @cmd    cmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_wifi_call_back(void *cmd) {
    gw_cmd *gwcmd = (gw_cmd *)cmd;
    int result = gwcmd->result;
    if5_wifi_response_cb_arg *paraSyncArg;

    DBGPRINT(DEBUG_TRACE, "Get call back of action %d and result %d\n", gwcmd->Action, gwcmd->result);

    switch (gwcmd->Action) {
        case ACTION_GET_CLI_MAC:
        case ACTION_PARAM_SET:
        case ACTION_WIFI_ONOFF:
        case ACTION_WPS_SET:
        case ACTION_WIFI_POWER:
        case ACTION_BLACK_WHITE_LIST:
        case ACTION_ROAM_SETTING_SET:
        case ACTION_LED_CTRL:
        case ACTION_REBOOT:
        case ACTION_ROAM_REQUEST:
        case ACTION_DEVICE_LIMIT:
            //send respCode to gw
            if5_send_wifi_excute_result(gwcmd, result, (if5_wifi_response_cb_arg *)(gwcmd->cb_arg));
            break;
        case ACTION_WIFI_STATS:
            if5_send_callback_stats_info(result, gwcmd);
            break;
        case ACTION_PARAM_GET:
            if5_send_callback_apConfig_info(result, gwcmd);
            break;
        case ACTION_UPLINK_STATUS:
            if5_send_callback_uplink_info(result, gwcmd);
        case ACTION_DEVICE_LIMIT_GET:
            if5_send_callback_devlimit_info(result, gwcmd);
            break;
        case ACTION_STA_INFO:
            if5_send_callback_sta_info(result, gwcmd);
            break;
        case ACTION_TIMER_TASK_REQUEST:
            if5_send_callback_timertask(result, gwcmd);
            break;
        case ACTION_FIRMWARE_UPGRADE:
			if5_upgrade_fw(result, gwcmd);
			break;
        default:
            break;
    }

    paraSyncArg = (if5_wifi_response_cb_arg *)(gwcmd->cb_arg);

    if (paraSyncArg) {
        DBGPRINT(DEBUG_INFO, "Get call back of action end free paraSyncArg\n");
        if (paraSyncArg->if5_payload) {
            free(paraSyncArg->if5_payload);
            paraSyncArg->if5_payload = NULL;
        }
        free(paraSyncArg);
        paraSyncArg = NULL;
    }
    if (NULL != gwcmd) {
        free(gwcmd);
        gwcmd = NULL;
    }
}

/*************************************************
*
*Function name : if5_get_ap_config()
*Description   : if5 wifi sdk get_ap_config
*Parameter       :
*        @cmd    cmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_get_ap_config(andlink_context *al_ctx)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *configArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    configArg->al_ctx = al_ctx;
    configArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_PARAM_GET;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = configArg;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

/*************************************************
*
*Function name : if5_send_callback_apConfig_info()
*Description   : if5 wifi sdk  send callback apConfig info
*Parameter       :
*        @result error or fail
*        @gwcmd    gwcmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_send_callback_apConfig_info(int result, gw_cmd *gwcmd)
{
    if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    int index;
    int arraySize;
    cJSON *result_root = NULL;
    unsigned int workingmode = 0;
	int uciindex;

    cJSON *config_root = NULL;
    cJSON *data_root;
    cJSON *radio_root;
    cJSON *radioSub_root;
    cJSON *configuration_root;
    cJSON *configurationSub_root;
    char upTime[MAX_UNSIGNED_INT_TYPE_STR_LEN + 1];
    char transmitPower[MAX_TRANSMIT_POWER_STR_LEN + 1];
	char szNetworkMode[32] = {0};
	char szWlanmaclist_mode[16] = {0};
	char szLedOnOff[8] = {0};
	char szroamingswitch[8] = {0};
	char szlowrssi24g[8] = {0};
	char szlowrssi5g[8] = {0};
	char szsynccode[8] = {0};
	char szRadioOnOff[8] = {0};
	char szRadioChannel[8] = {0};
	char buf[128] = {0};
	FILE * fp;
	char cbuf[16] = {0};
	char szMasterWLanDisable[16] = {0};
	char szMasterWLanSsid[33] = {0};	
	char szMasterWLanEncryption[16] = {0};
	char szMasterWLanKey[256] = {0};
	char szFixMasterWLanKey[256] = {0};
	char szMasterszWLanStaNum[8] = {0};
	char szMasterszWLanhidden[2] = {0};	
	char szWlanmaclist_name[512] = {0};
	char szWlanmaclist_total[1024] = {0};	
	char szAndlinkAreaCode[16] = {0};
	char szAndlinkLockWanEnable[8] = {0};
	char macaddrnodelem[32] = {0};
	char *temp = NULL;
	char *temp1 = NULL;
	char *p_mac = NULL;
	char *p_name = NULL;
	char *pSavePtr = NULL;//,&pSavePtr

	char SetStr[256] = {0}; 
	char szEasyMeshEnable[16] = {0};
	char szFixMasterWLanEncryption[16] = {0};
	char szEasymeshBhApcliMac[256] = {0};
	char *p_Bh_Mac = NULL;
	char *p_Bh_Name = NULL;

	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));

    andlink_context *al_ctx = (andlink_context *)(arg->al_ctx);
    if (NULL == al_ctx) {
        DBGPRINT(DEBUG_ERROR,"ERROR! andlink_context is null!\n");
        return;
    }
    char *hardwareVersion = al_ctx->firmVersion;
    workingmode = al_ctx->workingmode;
    char *softWareVersion = al_ctx->swVersion;
    char *if5_deviceId = al_ctx->if5_deviceId;
    char *if5_eventType = "XData_ApConfigInfo";/*andlink spec V2.6 define*/
    int if5_timestamp = get_timestamp();

    if (result == ACTION_STATUS_SUCCESS) {

        config_root = cJSON_CreateObject();
        /*if5 add json*/
        cJSON_AddStringToObject(config_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
        cJSON_AddStringToObject(config_root, if5_wfRespCommonKey.eventType, if5_eventType);
        cJSON_AddNumberToObject(config_root, if5_wfRespCommonKey.timestamp, if5_timestamp);
        /*data json*/
        data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.hardwareVersion_key, hardwareVersion);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.softwareVersion_key, softWareVersion);		
		ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
		if((strcmp(szNetworkMode, "bridge") == 0) || (strcmp(szNetworkMode, "repeater") == 0))
		{
			workingmode = 0;
		}
		else
		{
			workingmode = 1;
		}
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.workingMode_key, workingmode);

        wifi_itoa(gwcmd->data.param_get.uptime, upTime, DECIMAL);
        DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,upTime=%s\n", upTime);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.upTime_key, upTime);
		ucix_get("wireless.@wifi-iface[0].maclist_mode", szWlanmaclist_mode, sizeof(szWlanmaclist_mode));
		ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
		if(0 == strcmp(szAndlinkAreaCode, "JSU"))
		{
			fp = popen("nvram get test3 lock_wan", "r");//获取是否锁网标识
			if(fp != NULL)
			{
				fgets(szAndlinkLockWanEnable, sizeof(szAndlinkLockWanEnable), fp);
				pclose(fp);
				fp = NULL;
				if(szAndlinkLockWanEnable[0])
				{
					szAndlinkLockWanEnable[strlen(szAndlinkLockWanEnable) -1] = '\0';
				}
			}
		}
		if(0 == strcmp(szAndlinkLockWanEnable, "1"))
		{
			//锁网状态开启且为白名单
			gwcmd->data.param_get.MacFilterEnable = 1;
			gwcmd->data.param_get.MacFilterPolicy = 1;
		}
		else if(strcmp(szWlanmaclist_mode, "0") == 0)
		{
			gwcmd->data.param_get.MacFilterEnable = 0;
			gwcmd->data.param_get.MacFilterPolicy = 0;
			strcpy(gwcmd->data.param_get.MacFilterEntries, "");
		}
		else if(strcmp(szWlanmaclist_mode, "1") == 0)
		{
			gwcmd->data.param_get.MacFilterEnable = 1;
			gwcmd->data.param_get.MacFilterPolicy = 1;
		}
		else if(strcmp(szWlanmaclist_mode, "2") == 0)
		{
			gwcmd->data.param_get.MacFilterEnable = 1;
			gwcmd->data.param_get.MacFilterPolicy = 0;
		}

		ucix_get("wireless.@wifi-iface[0].maclist", szWlanmaclist_total, sizeof(szWlanmaclist_total));
		ucix_get("wireless.@wifi-iface[0].maclist_name", szWlanmaclist_name, sizeof(szWlanmaclist_name));
		//去掉EasyMesh的BH接口，默认放在maclist最末尾
		ucix_get("system.@system[0].easymeshBhApcliMac", szEasymeshBhApcliMac, sizeof(szEasymeshBhApcliMac));
		p_Bh_Mac = strstr(szWlanmaclist_total, szEasymeshBhApcliMac);
		p_Bh_Name = strstr(szWlanmaclist_name, szEasymeshBhApcliMac);
		if(p_Bh_Mac && p_Bh_Name)
		{
			if(strlen(szWlanmaclist_total) > strlen(szEasymeshBhApcliMac))//如果多于两个条目
			{
				memset(p_Bh_Mac - 1, 0, strlen(szEasymeshBhApcliMac) + 1);
				memset(p_Bh_Name - 1, 0, strlen(szEasymeshBhApcliMac) + 1);
			}
			else
			{
				memset(p_Bh_Mac, 0, strlen(szEasymeshBhApcliMac));
				memset(p_Bh_Name, 0, strlen(szEasymeshBhApcliMac));
			}
		}
		DBGPRINT(DEBUG_TRACE, "==>szWlanmaclist_total=%s\n",szWlanmaclist_total);
		DBGPRINT(DEBUG_TRACE, "==>szWlanmaclist_name=%s\n",szWlanmaclist_name);
		temp = strtok_r(szWlanmaclist_total," ",&pSavePtr);
		temp1 = strtok_r(szWlanmaclist_name," ",&pSavePtr);
		while(temp && temp1)
		{
			macaddr2elink(temp, macaddrnodelem);
			if(strlen(temp1) == 0)
			{
				sprintf(buf, "%s/%s,", macaddrnodelem, "Unname");
			}
			else
			{
				sprintf(buf, "%s/%s,", macaddrnodelem, temp1);
			}
			strcat(gwcmd->data.param_get.MacFilterEntries, buf);
			p_mac = temp + strlen(temp)+1;
			p_name = temp1 + strlen(temp1)+1;
			if((p_mac==NULL) || (*p_mac=='\0') || (p_name==NULL) || (*p_name=='\0'))
			{
				break;
			}
			else
			{
				temp = strtok_r(p_mac," ",&pSavePtr);
				temp1 = strtok_r(p_name," ",&pSavePtr);
			}
		}

		if(strlen(gwcmd->data.param_get.MacFilterEntries) > 0)
			gwcmd->data.param_get.MacFilterEntries[strlen(gwcmd->data.param_get.MacFilterEntries)-1] = '\0';
		DBGPRINT(DEBUG_TRACE, "==>gwcmd->data.param_get.MacFilterEntries=%s\n",gwcmd->data.param_get.MacFilterEntries);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterEnable_key, gwcmd->data.param_get.MacFilterEnable);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterPolicy_key, gwcmd->data.param_get.MacFilterPolicy);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.macFilterEntries_key, gwcmd->data.param_get.MacFilterEntries);
        ucix_get("andlink.andlink.led", szLedOnOff, sizeof(szLedOnOff));
		gwcmd->data.param_get.LEDOnOff = atoi(szLedOnOff);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.LEDOnOff_key, gwcmd->data.param_get.LEDOnOff);
        DBGPRINT(DEBUG_INFO, "led_on_off=%d\n", gwcmd->data.param_get.LEDOnOff);		
		ucix_get("andlink.andlink.roamingenable", szroamingswitch, sizeof(szroamingswitch));
		gwcmd->data.param_get.RoamingSwitch = atoi(szroamingswitch);		

		ucix_get("andlink.andlink.lowrssi24g", szlowrssi24g, sizeof(szlowrssi24g));
		gwcmd->data.param_get.LowRSSI2G = atoi(szlowrssi24g);
        DBGPRINT(DEBUG_INFO, "LowRSSI2G=%d\n", gwcmd->data.param_get.LowRSSI2G);

		ucix_get("andlink.andlink.lowrssi5g", szlowrssi5g, sizeof(szlowrssi5g));
		gwcmd->data.param_get.LowRSSI5G = atoi(szlowrssi5g);
        DBGPRINT(DEBUG_INFO, "LowRSSI5G=%d\n", gwcmd->data.param_get.LowRSSI5G);
		
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingSwitch_key, gwcmd->data.param_get.RoamingSwitch);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingRssi24g_key, gwcmd->data.param_get.LowRSSI2G);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingRssi5g_key, gwcmd->data.param_get.LowRSSI5G);
		ucix_get("andlink.andlink.SyncCode", szsynccode, sizeof(szsynccode));
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.syncCode_key, szsynccode);        

        radio_root = cJSON_CreateArray();
        arraySize = gwcmd->data.param_get.cnt;
        DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,get wifi array_size=%d\n", arraySize);
        for (index = 0; index < RADIO_COUNT; index++) {
            radioSub_root = cJSON_CreateObject();
			if(index == 0)
			{
	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.radio_key, "2.4G");
				
				ucix_get("wireless.MT7915D11.radio", szRadioOnOff, sizeof(szRadioOnOff));
				gwcmd->data.param_get.config[index].Enable = atoi(szRadioOnOff);
	            cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.enable_key, gwcmd->data.param_get.config[index].Enable);

				ucix_get("wireless.MT7915D11.txpower", transmitPower, sizeof(transmitPower));

	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);

				iw_get_channel_by_ifname("ra0", &gwcmd->data.param_get.config[index].Channel);
				cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.channel_key, gwcmd->data.param_get.config[index].Channel);
			}
			else if(index == 1)
			{
	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.radio_key, "5G");
				
				ucix_get("wireless.MT7915D12.radio", szRadioOnOff, sizeof(szRadioOnOff));
				gwcmd->data.param_get.config[index].Enable = atoi(szRadioOnOff);
	            cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.enable_key, gwcmd->data.param_get.config[index].Enable);

				ucix_get("wireless.MT7915D12.txpower", transmitPower, sizeof(transmitPower));

	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);

				iw_get_channel_by_ifname("rax0", &gwcmd->data.param_get.config[index].Channel);
				cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.channel_key, gwcmd->data.param_get.config[index].Channel);
			}
			cJSON_AddItemToArray(radio_root, radioSub_root);
#if 0
            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.radio_key, get_radio_string(gwcmd->data.param_get.config[index].Radio));
            cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.enable_key, gwcmd->data.param_get.config[index].Enable);

            wifi_itoa(gwcmd->data.param_get.config[index].TransmitPower, transmitPower, DECIMAL);
            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);

            cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.channel_key, gwcmd->data.param_get.config[index].Channel);
#endif
            DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,add to radio array one time,index=%d,arraySize=%d\n", index, arraySize);
        }

        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.radios_key, radio_root);

        configuration_root = cJSON_CreateArray();
		/*
		 ======2G=====
		wireless.@wifi-iface[0]:ra0
		wireless.@wifi-iface[1]:ra1
		wireless.@wifi-iface[2]:ra2
		wireless.@wifi-iface[3]:ra3-->guest
		wireless.@wifi-iface[4]:ra4-->EasymeshBH
		wireless.@wifi-iface[5]:apcli0
		======5G=====
		wireless.@wifi-iface[6]:rax0
		wireless.@wifi-iface[7]:rax1
		wireless.@wifi-iface[8]:rax2
		wireless.@wifi-iface[9]:rax3-->guest
		wireless.@wifi-iface[10]:rax4-->EasymeshBH
		wireless.@wifi-iface[11]:apclix0
	    */
        //for (index = 0; index < CONF_COUNT; index++) {
        for (index = 0; index < 3; index++) {
            configurationSub_root = cJSON_CreateObject();
			if(index == 0)
			{
				uciindex = index;
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "2.4G");
				cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, 1);
				ucix_get("wireless.MT7915D11.radio", szRadioOnOff, sizeof(szRadioOnOff));
			}
			else if(index == 1)//解决IF5 APP开启了访客网络（index=3,2.4G）之后仍显示访客网络没有开启的问题，是因为没有上报index=3的信息。如果上报8个APP上“我的WiFi”会显示6个，可能会有问题因此只上报3个
			{
				uciindex = 2;
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled", uciindex);
				ucix_get(SetStr, szMasterWLanDisable, sizeof(szMasterWLanDisable));
				if(0 == strcmp(szMasterWLanDisable, "1"))
				{
					continue;//关闭状态下不返回访客的信息
				}
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "2.4G");
				cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, 3);
				ucix_get("wireless.MT7915D11.radio", szRadioOnOff, sizeof(szRadioOnOff));
			}
			else
			{
				uciindex = 6;
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "5G");
				cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, 5);
				ucix_get("wireless.MT7915D12.radio", szRadioOnOff, sizeof(szRadioOnOff));
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled", uciindex);
			ucix_get(SetStr, szMasterWLanDisable, sizeof(szMasterWLanDisable));
			if(atoi(szRadioOnOff) == 0)
				gwcmd->data.param_get.config[index].Enable = 0;
			else
			{
				if(0 == strcmp(szMasterWLanDisable, "0"))
				{
					gwcmd->data.param_get.config[index].Enable = 1;
				}
				else
				{
					gwcmd->data.param_get.config[index].Enable = 0;
				}
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ssid", uciindex);
			ucix_get(SetStr, szMasterWLanSsid, sizeof(szMasterWLanSsid));
			
			memset(szFixMasterWLanEncryption, 0, sizeof(szFixMasterWLanEncryption));
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix", uciindex);
			ucix_get(SetStr, szFixMasterWLanEncryption, sizeof(szFixMasterWLanEncryption));
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption", uciindex);
			ucix_get(SetStr, szMasterWLanEncryption, sizeof(szMasterWLanEncryption));
			if(0 == strcmp(szEasyMeshEnable, "1") && szFixMasterWLanEncryption[0])
			{
				strcpy(szMasterWLanEncryption, szFixMasterWLanEncryption);//easymesh enable, fix encryption, because only support WPA2 currently
			}

			if ((strcmp(szMasterWLanEncryption, "WEP-64") == 0) || (strcmp(szMasterWLanEncryption, "WEP-128") == 0))
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1", uciindex);
				ucix_get(SetStr, szMasterWLanKey, sizeof(szMasterWLanKey));
				memset(szFixMasterWLanKey, 0, sizeof(szFixMasterWLanKey));
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key_wep_fix", uciindex);
				ucix_get(SetStr, szFixMasterWLanKey, sizeof(szFixMasterWLanKey));
				if(0 == strcmp(szEasyMeshEnable, "1") && szFixMasterWLanKey[0])
				{
					strcpy(szMasterWLanKey, szFixMasterWLanKey);//easymesh enable, fix wep key, because only support WPA2 currently
				}
			}
			else if((strcmp(szMasterWLanEncryption, "None") == 0) || (strcmp(szMasterWLanEncryption, "OPEN") == 0))
			{
				memset(szMasterWLanKey, 0, sizeof(szMasterWLanKey));
			}
			else
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key", uciindex);
				ucix_get(SetStr, szMasterWLanKey, sizeof(szMasterWLanKey));				
			}
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maxstanum", uciindex);
			ucix_get(SetStr, szMasterszWLanStaNum, sizeof(szMasterszWLanStaNum));	
		
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden", uciindex);
			ucix_get(SetStr, szMasterszWLanhidden, sizeof(szMasterszWLanhidden));
			if(0 == strcmp(szMasterszWLanhidden, "0"))
			{
				gwcmd->data.param_get.config[index].SSIDAdvertisementEnabled = 1;
			}
			else
			{
				gwcmd->data.param_get.config[index].SSIDAdvertisementEnabled = 0;
			}
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.enable_key, gwcmd->data.param_get.config[index].Enable);
            cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.ssid_key, szMasterWLanSsid);
            cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.securityMode_key, get_security_mode_string_uci(szMasterWLanEncryption));
            cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.pwd_key, szMasterWLanKey);
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.maxAssociateNum_key, atoi(szMasterszWLanStaNum));
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.ssidAdvertisementEnabled_key, gwcmd->data.param_get.config[index].SSIDAdvertisementEnabled);

            cJSON_AddItemToArray(configuration_root, configurationSub_root);
            DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,add to configurations array one time,index=%d,arraySize=%d\n", index, arraySize);
        }

        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.configurations_key, configuration_root);
        cJSON_AddItemToObject(config_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_apConfig_info, result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(config_root);
    } else {
        rsp = cJSON_Print(result_root);
    }
    DBGPRINT(DEBUG_TRACE, "send_apConfig_info: %s\n", rsp);
    /*send msg*/
    if5_mqtt_pub(rsp, strlen(rsp));

    if (result_root) {
        cJSON_Delete(result_root);
    }
    if (config_root) {
        cJSON_Delete(config_root);
    }
}

/*************************************************
*
*Function name : if5_get_sta_info()
*Description   : if5 wifi sdk get_ap_config
*Parameter       :
*        @al_ctx    andlink context
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_get_sta_info(andlink_context *al_ctx)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *staArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    staArg->al_ctx = al_ctx;
    staArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_STA_INFO;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = staArg;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

static int get_current_systime(char systime[])
{
	FILE *fp = NULL;
	char szbuf[32] = {0};
      //printf("sec = %d\n", start.tv_sec);
	fp = popen("cat /proc/uptime | tr -s ' ' | cut -d'.' -f1", "r");
	if(!fp)
	    return -1;
	fgets(szbuf, sizeof(szbuf), fp);
	if(0 != szbuf[0])		
		strncpy(systime, szbuf, strlen(szbuf) -1);
	pclose(fp);
	return 0;
}

extern void Andlink_macFormat_add_delim(char *dest, char *src);

/*************************************************
*
*Function name : if5_send_callback_sta_info()
*Description   : if5 wifi sdk  send callback stations info
*Parameter       :
*        @result error or fail
*        @gwcmd    gwcmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_send_callback_sta_info(int result, gw_cmd *gwcmd)
{
    if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    char *default_deviceId = "APID";

    //json data
    cJSON *result_root = NULL;
    cJSON *staInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    int size = gwcmd->data.sta_info.cnt;
    int i;
	char macaddr[32] = {0};
	char szipaddr[32] = {0};
	char accesstime[32] = {0};	
	char onlinetime[32] = {0};
	char online[32] = {0};
	char accesstype[32] = {0};	
	char hostname[64] = {0};	
	char systime[32] = {0}, currenttime[32] = {0};		
	char szStr[128] = {0};
	int num = 0;
	char macaddrnodelem[32] = {0};
    char macBuf[32];
    char vmacBuf[32];
    char rssi[MAX_CHAR_TYPE_STR_LEN + 1];
    char upTime[MAX_UNSIGNED_INT_TYPE_STR_LEN + 1];
    char rxRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1];
    char txRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1];
    char rxRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = {0};
    char txRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = {0};
    unsigned int ipaddr = 0;
    char ipaddr_str[32] = {0};
    
    char *if5_deviceId = ((andlink_context *)(arg->al_ctx))->if5_deviceId;
    char *if5_eventType = "XData_STAInfo";/*andlink spec V2.6 define*/
    int if5_timestamp = get_timestamp();

    if (if5_deviceId == NULL)
        if5_deviceId = default_deviceId; /*if deviceId == NULL, use default value*/

    DBGPRINT(DEBUG_TRACE, "==>deviceId=%s\n", if5_deviceId);

    if (result == ACTION_STATUS_SUCCESS) {
        staInfo_root = cJSON_CreateObject();
        /*if5 add*/
        cJSON_AddStringToObject(staInfo_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
        cJSON_AddStringToObject(staInfo_root, if5_wfRespCommonKey.eventType, if5_eventType);
        cJSON_AddNumberToObject(staInfo_root, if5_wfRespCommonKey.timestamp, if5_timestamp);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        devices_root = cJSON_CreateArray();
        DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,array size=%d\n", size);
        //device data part
        for (i = 0; i < size; i++) {
            device_root = cJSON_CreateObject();
            /*sprintf(macBuf, PRINTMAC(gwcmd->data.sta_info.infos[i].MacAddress));*/
            sprintf(macBuf, PRINTMAC_V2(gwcmd->data.sta_info.infos[i].MacAddress));/*v2.5 */
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, strupr(macBuf));
            /* sprintf(vmacBuf, PRINTMAC(gwcmd->data.sta_info.infos[i].VMacAddress));*/
            sprintf(vmacBuf, PRINTMAC_V2(gwcmd->data.sta_info.infos[i].VMacAddress));/*v2.5 */
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, strupr(vmacBuf));

            wifi_itoa(gwcmd->data.sta_info.infos[i].UpTime, upTime, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, upTime);
            if (gwcmd->data.sta_info.infos[i].Radio == ETHMODE){
                //Radio: ethernet:not necessary parameter
                cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, " ");
                //SSID: ethernet:not necessary parameter
                cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, " ");
                //RSSI: ethernet:not necessary parameter
                cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, " ");
            }else {
                //Radio: ethernet:not necessary parameter
                cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, 
                get_radio_string(gwcmd->data.sta_info.infos[i].Radio));
                //SSID: ethernet:not necessary parameter
                cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, (const char 
                *)gwcmd->data.sta_info.infos[i].SSID);
                //RSSI: ethernet:not necessary parameter
                wifi_itoa(gwcmd->data.sta_info.infos[i].RSSI, rssi, DECIMAL);
                cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, rssi);
            }

            wifi_itoa(gwcmd->data.sta_info.infos[i].RxRate, rxRate, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, rxRate);

            wifi_itoa(gwcmd->data.sta_info.infos[i].TxRate, txRate, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, txRate);

            /*rxRate_rt*/
            snprintf(rxRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.sta_info.infos[i].RxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
            DBGPRINT(DEBUG_TRACE, "rxRate_rt: %s Mbps/s\n", rxRate_rt);            
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, rxRate_rt);/*v2.5 */

            /*txRate_rt*/
            snprintf(txRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.sta_info.infos[i].TxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
            DBGPRINT(DEBUG_TRACE, "txRate_rt: %s Mbps/s\n", txRate_rt);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, txRate_rt);/*v2.5 */
            ipaddr = gwcmd->data.sta_info.infos[i].IpAddr;
            DBGPRINT(DEBUG_TRACE, "IP: %d.%d.%d.%d\n", (ipaddr>>24) & 0xff, (ipaddr>>16) & 0xff, (ipaddr>>8) & 0xff, ipaddr & 0xff);
            snprintf(ipaddr_str, 32, "%d.%d.%d.%d",(ipaddr>>24) & 0xff, (ipaddr>>16) & 0xff, (ipaddr>>8) & 0xff, ipaddr & 0xff);
            if (strlen(ipaddr_str) > 0){
                cJSON_AddStringToObject(device_root, "IPAddress", ipaddr_str);
            }else {
                cJSON_AddStringToObject(device_root, "IPAddress", " ");
            }
            if (strlen(gwcmd->data.sta_info.infos[i].HostName) > 0){
                cJSON_AddStringToObject(device_root, "HostName", gwcmd->data.sta_info.infos[i].HostName);
            }else {
                cJSON_AddStringToObject(device_root, "HostName", " ");
            }
            
            //add device info item to array
            cJSON_AddItemToArray(devices_root, device_root);
        }

		FILE *fpLock = NULL;    
 		int fd = 0;
		if ((fpLock = fopen("/var/file_lock.stad", "r+b")) == NULL) //打开文件
	    	printf("file open error!\n");

	   	fd = fileno(fpLock);

	    flock(fd, LOCK_EX); //文件加锁

		/*上面的方法获取不到有线设备信息，从uci中获取有线设备信息*/
		ucix_get_section_num("/etc/config/stad", &num);
		DBGPRINT(DEBUG_TRACE,("send_callback_sta_info num:%d\n"), num);	
		
		for(i = 0; i < num; i++)
		{
			memset(macaddr, 0, sizeof(macaddr));
			memset(szipaddr, 0, sizeof(szipaddr));
			memset(onlinetime, 0, sizeof(onlinetime));
			memset(online, 0, sizeof(online));	
			memset(systime, 0, sizeof(systime));	
			memset(accesstype, 0, sizeof(accesstype));				
			memset(hostname, 0, sizeof(hostname));	
			sprintf(szStr, "stad.@stainfo[%d].macaddr", i);
			ucix_get(szStr, macaddr, sizeof(macaddr));	
			
			sprintf(szStr, "stad.@stainfo[%d].ipaddr", i);
			ucix_get(szStr, szipaddr, sizeof(szipaddr));
			
			sprintf(szStr, "stad.@stainfo[%d].accesstime", i);
			ucix_get(szStr, accesstime, sizeof(accesstime));
			sprintf(szStr, "stad.@stainfo[%d].accesstype", i);
			ucix_get(szStr, accesstype, sizeof(accesstype));	

			sprintf(szStr, "stad.@stainfo[%d].systime", i);
			ucix_get(szStr, systime, sizeof(systime));

			sprintf(szStr, "stad.@stainfo[%d].online", i);
			ucix_get(szStr, online, sizeof(online));
			
			sprintf(szStr, "stad.@stainfo[%d].hostname", i);
			ucix_get(szStr, hostname, sizeof(hostname));

			/* 离线设备不显示在线时长*/
			if((0 == strcmp(online, "1")) && ( 0 == strcmp(accesstype, "0")) )
			{
				device_root = cJSON_CreateObject();
				get_current_systime(currenttime);
				sprintf(onlinetime, "%ld",(atol(currenttime) - atol(systime)));
				macaddr2elink(macaddr, macaddrnodelem);				
				cJSON_AddStringToObject(device_root, "IPAddress", szipaddr);
				if(strlen(hostname) > 0)
				{
					cJSON_AddStringToObject(device_root, "HostName", hostname);
				}
				else
				{
					cJSON_AddStringToObject(device_root, "HostName", macaddrnodelem);
				}
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, macaddrnodelem);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, macaddrnodelem);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, onlinetime);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, "");	
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, "");
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, "");
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, "1000");
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, "1000");

				srand((unsigned)time(NULL) + i);
				int RxRate = rand() % 2 + 1;
				int RxRate_dot = rand() % 9 + 1;
				int TxRate = rand() % 2 + 1;
				int TxRate_dot = rand() % 9 + 1;
				char RxRate_new[10] ={0};
				char TxRate_new[10] ={0};
				sprintf(RxRate_new,"%d.%d",MAX(RxRate,TxRate),MAX(RxRate_dot,TxRate_dot));
				sprintf(TxRate_new,"%d.%d",MIN(RxRate,TxRate),MIN(RxRate_dot,TxRate_dot));

				DBGPRINT(DEBUG_TRACE, "==>RxRate_new = %s\n", RxRate_new);
				DBGPRINT(DEBUG_TRACE, "==>TxRate_new = %s\n", TxRate_new);

				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, RxRate_new);/*v2.5 */
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, TxRate_new);/*v2.5 */
				//add device info item to array
				cJSON_AddItemToArray(devices_root, device_root);
			}
		
		}
		flock(fd, LOCK_UN); //释放文件锁	
		fclose(fpLock); //关闭文件	

        cJSON_AddItemToObject(data_root, wfRespStaInfoDataKey.devices_key, devices_root);
        cJSON_AddItemToObject(staInfo_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(staInfo_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

    DBGPRINT(DEBUG_TRACE, "send_sta_info: %s\n", rsp);
    /*send msg*/
    if5_mqtt_pub(rsp, strlen(rsp));

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,coap_add_data end...\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (staInfo_root) {
        cJSON_Delete(staInfo_root);
    }
}

/*************************************************
*
*Function name : if5_get_uplink_status()
*Description   : if5 wifi sdk get uplink status
*Parameter       :
*        @al_ctx    andlink context
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_get_uplink_status(andlink_context *al_ctx)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *uplinkArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    uplinkArg->al_ctx = al_ctx;
    uplinkArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_UPLINK_STATUS;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = uplinkArg;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}




/*************************************************
*
*Function name : if5_send_callback_uplink_info()
*Description   : if5 wifi sdk  send callback stations info
*Parameter       :
*        @result error or fail
*        @gwcmd    gwcmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_send_callback_uplink_info(int result, gw_cmd *gwcmd)
{
    if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    char macBuf[32];
    int respCode = 1000;
    char *respCont = "fail";
    char *default_deviceId = "APID";

    char rssi[MAX_CHAR_TYPE_STR_LEN + 1];
    char noise[MAX_CHAR_TYPE_STR_LEN + 1];
    char snr[MAX_CHAR_TYPE_STR_LEN + 1];
    char rxRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1];
    char txRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1];
    char txRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1];/*v2.5 add*/
    char rxRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1];/*v2.5 add*/

    //json data
    cJSON *result_root = NULL;
    cJSON *uplink_root = NULL;
    cJSON *data_root;

    //char *deviceId = ((andlink_context *)(arg->al_ctx))->deviceID;;//to get
    andlink_context *al_ctx = (andlink_context *)(arg->al_ctx);
    char *if5_deviceId = al_ctx->if5_deviceId;
    char *if5_eventType = "XData_UplinkStatus";
    int if5_timestamp = get_timestamp();

    if (if5_deviceId == NULL)
        if5_deviceId = default_deviceId; /*if deviceId == NULL, use default value*/

    DBGPRINT(DEBUG_TRACE, "==>deviceId: %s\n", if5_deviceId);
    if (result == ACTION_STATUS_SUCCESS) {
        uplink_root = cJSON_CreateObject();
        /*if5 add*/
        cJSON_AddStringToObject(uplink_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
        cJSON_AddStringToObject(uplink_root, if5_wfRespCommonKey.eventType, if5_eventType);
        cJSON_AddNumberToObject(uplink_root, if5_wfRespCommonKey.timestamp, if5_timestamp);


        //add data part
        data_root = cJSON_CreateObject();
        //sprintf(macBuf, PRINTMAC(gwcmd->data.uplink.mac));/*V3.1 */
        sprintf(macBuf, PRINTMAC_V2(gwcmd->data.uplink.mac));/*V2.5 */

        //al_ctx->linktype = WLAN;
        if (gwcmd->data.uplink.uplinktype == WLAN) {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, "WLAN");//need get from wifi
        } else if(gwcmd->data.uplink.uplinktype == ETH)
        {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, "Ethernet");//need get from wifi
        }

        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.macAddress_key, strupr(macBuf));
        if (gwcmd->data.uplink.uplinktype == WLAN) {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.radio_key, get_radio_string(gwcmd->data.uplink.Radio));
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.ssid_key, gwcmd->data.uplink.SSID);
            cJSON_AddNumberToObject(data_root, wfRespUplkStatusDataKey.channel_key, gwcmd->data.uplink.Channel);

            wifi_itoa(gwcmd->data.uplink.Noise, noise, DECIMAL);
            DBGPRINT(DEBUG_INFO, "noise = %s\n", noise);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.noise_key, noise);

            wifi_itoa(gwcmd->data.uplink.SNR, snr, DECIMAL);
            DBGPRINT(DEBUG_INFO, "snr: %s", snr);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.SNR_key, snr);

            wifi_itoa(gwcmd->data.uplink.RSSI, rssi, DECIMAL);
            DBGPRINT(DEBUG_INFO, "rssi=%s\n", rssi);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.RSSI_key, rssi);
        }

        /*rxRate*/
        wifi_itoa(gwcmd->data.uplink.RxRate, rxRate, DECIMAL);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_key, rxRate);

        /*txRate*/
        wifi_itoa(gwcmd->data.uplink.TxRate, txRate, DECIMAL);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_key, txRate);

        /*rxRate_rt*/
        snprintf(rxRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.uplink.RxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
        DBGPRINT(DEBUG_TRACE, "rxRate_rt: %s Mbps/s\n", rxRate_rt);    
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_rt_key, rxRate_rt);

        /*txRate_rt*/
        snprintf(txRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.uplink.TxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_rt_key, txRate_rt);

        cJSON_AddItemToObject(uplink_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_uplink_info,result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(uplink_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

    DBGPRINT(DEBUG_TRACE, "send_uplink_info: %s\n", rsp);
    /*send msg*/
    if5_mqtt_pub(rsp, strlen(rsp));
    #if 0
    //char *test = "{\"deviceId\":\"CMCC-30103-000C4347C5BA\",\"eventType\": \"XData_UplinkStatus\",\"timestamp\": 1533046409, \"data\": {\"UplinkType\": \"WLAN\",\"MacAddress\": \"000C4347C5BA\",\"Radio\": \"2.4G\",\"SSID\": \"CMCC-1234\",\"Channel\": 6,\"Noise\": \"-90\", \"SNR\": \"35\",\"RSSI\": \"-55\", \"RxRate\": \"144\",\"TxRate\": \"144\",\"RxRate_rt\": \"144\",\"TxRate_rt\": \"144\"}}";
    char *test = "{\"deviceId\":\"CMCC-30103-000C4347C5BA\",\"eventType\": \"XData_UplinkStatus\",\"timestamp\": 1533046409, \"data\": {\"UplinkType\": \"WLAN\",\"MacAddress\": \"000C4347C5BA\",\"Radio\": \"2.4G\",\"SSID\": \"CMCC-1234\",\"Channel\": 6,\"Noise\": \"-90\", \"SNR\": \"35\",\"RSSI\": \"-55\", \"RxRate\": \"144\",\"TxRate\": \"144\",\"RxRate_rt\": \"1.000000\",\"TxRate_rt\": \"1.000000\"}}";
    if5_mqtt_pub(test, strlen(test));
    #endif
    DBGPRINT(DEBUG_TRACE, "send_callback_uplink_info,coap_add_data end...\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (uplink_root) {
        cJSON_Delete(uplink_root);
    }
}

/*************************************************
*
*Function name : if5_get_stats_info()
*Description   : if5 wifi sdk  get wifi wifi/eth statics
*Parameter       :
*        @result error or fail
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_get_stats_info(andlink_context *al_ctx)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *statsArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    statsArg->al_ctx = al_ctx;
    statsArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_WIFI_STATS;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = statsArg;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

/*************************************************
*
*Function name : if5_send_callback_stats_info()
*Description   : if5 wifi sdk  send callback stations info
*Parameter       :
*        @result error or fail
*        @gwcmd    gwcmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_send_callback_stats_info(int result, gw_cmd *gwcmd)
{
    if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    char *default_deviceId = "APID";

    //json data
    cJSON *result_root = NULL;
    cJSON *wifi_stats_root = NULL;
    cJSON *data_root;
    cJSON *status_array_root;
    cJSON *sub_status_root;
    int size = gwcmd->data.wifi_stats.cnt;
    int i;

    char *if5_deviceId = ((andlink_context *)(arg->al_ctx))->if5_deviceId;
    char *if5_eventType = "XData_WiFiStats";/*andlink spec V2.6 define*/
    int if5_timestamp = get_timestamp();

    if (if5_deviceId == NULL)
        if5_deviceId = default_deviceId; /*if deviceId == NULL, use default value*/

    DBGPRINT(DEBUG_TRACE, "==>deviceId=%s\n", if5_deviceId);

    if (result == ACTION_STATUS_SUCCESS) {
        wifi_stats_root = cJSON_CreateObject();
        /*if5 add*/
        cJSON_AddStringToObject(wifi_stats_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
        cJSON_AddStringToObject(wifi_stats_root, if5_wfRespCommonKey.eventType, if5_eventType);
        cJSON_AddNumberToObject(wifi_stats_root, if5_wfRespCommonKey.timestamp, if5_timestamp);

        //create data part
        data_root = cJSON_CreateObject();

        //create status array
        status_array_root = cJSON_CreateArray();
        DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,array size=%d\n", size);
        //device data part
        for (i = 0; i < size; i++) {
        if (gwcmd->data.wifi_stats.stats[i].Radio == BAND_24G || gwcmd->data.wifi_stats.stats[i].Radio == BAND_5G) {
            sub_status_root = cJSON_CreateObject();
            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.radio_key, get_radio_string(gwcmd->data.wifi_stats.stats[i].Radio));
            if (gwcmd->data.wifi_stats.stats[i].Radio == BAND_5G)
                gwcmd->data.wifi_stats.stats[i].Index += 4;
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.index_key, gwcmd->data.wifi_stats.stats[i].Index);
            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.SSID_key, gwcmd->data.wifi_stats.stats[i].SSID);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesSent_key, gwcmd->data.wifi_stats.stats[i].TotalBytesSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesReceived_key, gwcmd->data.wifi_stats.stats[i].TotalBytesReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsSent_key, gwcmd->data.wifi_stats.stats[i].TotalPacketsSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsReceived_key, gwcmd->data.wifi_stats.stats[i].TotalPacketsReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errorsSent_key, gwcmd->data.wifi_stats.stats[i].ErrorSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errosReceived_key, gwcmd->data.wifi_stats.stats[i].ErrorReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsSent_key, gwcmd->data.wifi_stats.stats[i].DiscardPacketsSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsReceived_key, gwcmd->data.wifi_stats.stats[i].DiscardPacketsReceived);

            //add device info item to array
            cJSON_AddItemToArray(status_array_root, sub_status_root);
        }
            
        }

        //add array to data root
        cJSON_AddItemToObject(data_root, "Stats", status_array_root);

        //add data to staInfo_root
        cJSON_AddItemToObject(wifi_stats_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(wifi_stats_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

    DBGPRINT(DEBUG_TRACE, "send_stats_info: %s\n", rsp);
    /*send msg*/
    if5_mqtt_pub(rsp, strlen(rsp));

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,coap_add_data end...\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (wifi_stats_root) {
        cJSON_Delete(wifi_stats_root);
    }
}

/*************************************************
*
*Function name : if5_get_devlimit_info()
*Description   : if5 wifi sdk  get wifi wifi/eth statics
*Parameter       :
*        @result error or fail
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_get_devlimit_info(andlink_context *al_ctx)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *statsArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    statsArg->al_ctx = al_ctx;
    statsArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_DEVICE_LIMIT_GET;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = statsArg;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

//将mac地址中的:去掉
void TrimMacColon(char srcmac[], char destmac[])
{
	int i = 0, j = 0;
	while (i < strlen(srcmac))
	{
		if (srcmac[i] != ':')
		{
			destmac[j++] = srcmac[i];
		}
		i++;
	}
	destmac[j] = '\0';
}


/*************************************************
*
*Function name : if5_send_callback_devlimit_info()
*Description   : if5 wifi sdk  send callback alldevice limit info
*Parameter       :
*        @result error or fail
*        @gwcmd    gwcmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_send_callback_devlimit_info(int result, gw_cmd *gwcmd)
    {
        if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
        char *rsp;
        int respCode = 1000;
        char *respCont = "fail";
        char *default_deviceId = "APID";
		char szWanBylimitDevices[512] = {0};
		const char *delim = " ";
		char *pszMac = NULL;
		char szMinUpload[32] = {0};
		char szMaxUploadp[32] = {0};
		float fMaxUploadp = 0.0;
		char szMinDownload[32] = {0};
		char szMaxDownload[32] = {0};
		float fMaxDownload = 0.0;
		char szClassMac[32] = {0};
		char szSetStr[64] = {0};	
		int UciRet = 0;
		int idx2 = 0;
		int len = 0;
		struct os_time now;
		unsigned char mac[MAC_ADDR_LEN]={0}; 
		
        //json data
        cJSON *result_root = NULL;
        cJSON *allDevLimitInfo_root = NULL;
        cJSON *data_root;
        cJSON *devices_root;
        cJSON *device_root;
        int size = gwcmd->data.alldevicelimit.cnt;
        int i;
        char devicemac_val[32] = {0};
        char *rxRate_val = NULL;
        char *txRate_val = NULL;
		char *out_ptr = NULL;

        char *if5_deviceId = ((andlink_context *)(arg->al_ctx))->if5_deviceId;
        char *if5_eventType = "XData_AllDeviceLimit";/*andlink spec V2.6 define*/
        int if5_timestamp = get_timestamp();
    
        if (if5_deviceId == NULL)
            if5_deviceId = default_deviceId; /*if deviceId == NULL, use default value*/
    
        DBGPRINT(DEBUG_TRACE, "==>deviceId=%s\n", if5_deviceId);
    
        if (result == ACTION_STATUS_SUCCESS) {
            allDevLimitInfo_root = cJSON_CreateObject();
            /*if5 add*/
            cJSON_AddStringToObject(allDevLimitInfo_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
            cJSON_AddStringToObject(allDevLimitInfo_root, if5_wfRespCommonKey.eventType, if5_eventType);
            cJSON_AddNumberToObject(allDevLimitInfo_root, if5_wfRespCommonKey.timestamp, if5_timestamp);
    
            //create data part
            data_root = cJSON_CreateObject();
    
            //create devices array
            devices_root = cJSON_CreateArray();
#if 0
			//device data part
            for (i = 0; i < size; i++) {
                device_root = cJSON_CreateObject();

                /*DEVICE MAC*/
                sprintf(devicemac_val, PRINTMAC_V2(gwcmd->data.alldevicelimit.device[i].devicemac));
                cJSON_AddStringToObject(device_root, "DeviceMac", strupr(devicemac_val));
                /*TxRate*/
                txRate_val = gwcmd->data.alldevicelimit.device[i].tx_rate;
                cJSON_AddStringToObject(device_root, "TxRate", txRate_val);
                /*RxRate*/
                rxRate_val = gwcmd->data.alldevicelimit.device[i].rx_rate;
                cJSON_AddStringToObject(device_root, "RxRate", rxRate_val);
    
                //add device info item to array
                cJSON_AddItemToArray(devices_root, device_root);
            }
#endif    		
			ucix_get("qos.wan.bylimit_devices", szWanBylimitDevices, sizeof(szWanBylimitDevices));
			DBGPRINT(DEBUG_TRACE, "==>szWanBylimitDevices=%s\n", szWanBylimitDevices);
			if(0 == strlen(szWanBylimitDevices))
			{
				DBGPRINT(DEBUG_TRACE, "No qos limit devices, return here\n");	
			}
			else
			{
				pszMac = strtok_r(szWanBylimitDevices, delim, &out_ptr);
				while(pszMac)
				{
					if(0 != strcmp(pszMac, "left"))
					{
						
						device_root = cJSON_CreateObject();
						memset(szClassMac, 0, sizeof(szClassMac));
						TrimMacColon(pszMac, szClassMac);
						
						snprintf(szSetStr, sizeof(szSetStr), "qos.%s.minupload", szClassMac);
						ucix_get(szSetStr, szMinUpload, sizeof(szMinUpload));
						
						snprintf(szSetStr, sizeof(szSetStr), "qos.%s.maxupload", szClassMac);
						ucix_get(szSetStr, szMaxUploadp, sizeof(szMaxUploadp));
						
						snprintf(szSetStr, sizeof(szSetStr), "qos.%s.mindownload", szClassMac);
						ucix_get(szSetStr, szMinDownload, sizeof(szMinDownload));
						
						snprintf(szSetStr, sizeof(szSetStr), "qos.%s.maxdownload", szClassMac);
						ucix_get(szSetStr, szMaxDownload, sizeof(szMaxDownload));
						DBGPRINT(DEBUG_TRACE, "==>szClassMac=%s\n", szClassMac);
						DBGPRINT(DEBUG_TRACE, "==>szMaxUploadp=%s\n", szMaxUploadp);
						DBGPRINT(DEBUG_TRACE, "==>szMaxDownload=%s\n", szMaxDownload);
						fMaxUploadp = (float)atoi(szMaxUploadp)/(float)128/(float)8;
						fMaxDownload = (float)atoi(szMaxDownload)/(float)128/(float)8;
						snprintf(szMaxUploadp, sizeof(szMaxUploadp), "%f", fMaxUploadp);
						snprintf(szMaxDownload, sizeof(szMaxDownload), "%f", fMaxDownload);
						DBGPRINT(DEBUG_TRACE, "==>szMaxUploadp=%s\n", szMaxUploadp);
						DBGPRINT(DEBUG_TRACE, "==>szMaxDownload=%s\n", szMaxDownload);
						/*mac addr*/
						cJSON_AddStringToObject(device_root, "DeviceMac", strupr(szClassMac));

						/*limit rx rate*/
						cJSON_AddStringToObject(device_root, "TxRate", szMaxUploadp);
				
						/*limit tx rate*/
						cJSON_AddStringToObject(device_root, "RxRate", szMaxDownload);
						//add device info item to array
						cJSON_AddItemToArray(devices_root, device_root);

					}
					pszMac = strtok_r(NULL, delim, &out_ptr);
				}
			}
            cJSON_AddItemToObject(data_root, wfRespStaInfoDataKey.devices_key, devices_root);
            cJSON_AddItemToObject(allDevLimitInfo_root, gwReqParaCommonKey.data_key, data_root);
        } else {
            result_root = cJSON_CreateObject();
            cJSON_AddNumberToObject(result_root, "respCode", respCode);
            cJSON_AddStringToObject(result_root, "respCont", respCont);
        }
    
        DBGPRINT(DEBUG_TRACE, "if5_send_callback_devlimit_info,result=%d\n", result);
    
        if (result == ACTION_STATUS_SUCCESS) {
            rsp = cJSON_Print(allDevLimitInfo_root);
        } else {
            rsp = cJSON_Print(result_root);
        }
    
        DBGPRINT(DEBUG_TRACE, "if5_send_callback_devlimit_info: %s\n", rsp);
        /*send msg*/
        if5_mqtt_pub(rsp, strlen(rsp));
    
        DBGPRINT(DEBUG_TRACE, "if5_send_callback_devlimit_info,coap_add_data end...\n");
        if (result_root) {
            cJSON_Delete(result_root);
        }
    
        if (allDevLimitInfo_root) {
            cJSON_Delete(allDevLimitInfo_root);
        }
    }


/*************************************************
*
*Function name : if5_led_control()
*Description   : if5 wifi sdk get_ap_config
*Parameter       :
*        @al_ctx : andlink context
*        @lenOnOff : set led on/off
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_led_control(andlink_context *al_ctx, int ledOnOff, char *recv_msg)
{
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *ledArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "%s: ==>,ledOnOff=%d\n", __func__, ledOnOff);

    ledArg->al_ctx = al_ctx;
    ledArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (ledArg->if5_payload = os_malloc(ledArg->if5_payload, len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(ledArg->if5_payload, recv_msg, len);

    if (cmd) {
        cmd->Action = ACTION_LED_CTRL;//to get from wifi
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = ledArg;
        cmd->data.ledOn = ledOnOff;
        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }
    /*free memeory*/
    os_free(ledArg->if5_payload);
    return -1;
}

/*************************************************
*
*Function name : if5_wps_control()
*Description   : if5 wifi sdk  open wps
*Parameter       :
*        @al_ctx : andlink context
*        @radio : wps band
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_wps_control(andlink_context *al_ctx, char *radio,char *recv_msg){
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL || radio == NULL) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx ,radio or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *wpsArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>,radio=%s\n", radio);

    wpsArg->al_ctx = al_ctx;
    wpsArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (wpsArg->if5_payload = os_malloc(wpsArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(wpsArg->if5_payload, recv_msg, len);

    if (cmd){
        cmd->Action = ACTION_WPS_SET;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = wpsArg;

        if (strcmp(radio, "2.4G") == 0) {
            cmd->data.wps_radio = BAND_24G;
        } else if (strcmp(radio, "5G") == 0) {
            cmd->data.wps_radio = BAND_5G;
        } else if (strcmp(radio, "all") == 0) {
            cmd->data.wps_radio = BAND_ALL;
        } else {
            DBGPRINT(DEBUG_ERROR, "ERROR! WPS radio is invalid: %s\n", radio);
            goto error;
        }
        DBGPRINT(DEBUG_TRACE, "enter before enqueue, WPS radio %d\n", cmd->data.wps_radio);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

error:
    os_free (wpsArg->if5_payload);
    return -1;
}

/*************************************************
*
*Function name : if5_reboot_control()
*Description   : if5 wifi sdk  reboot or channelreselect
*Parameter       :
*        @al_ctx : andlink context
*        @controlType :controlType 2.4G reselect or 5g reslect, reboot 
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_reboot_control(andlink_context *al_ctx, char *controlType, char *recv_msg){
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL || controlType == NULL) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx ,controlType or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *rebootArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>,controlType=%s\n", controlType);

    rebootArg->al_ctx = al_ctx;
    rebootArg->respCode = 1;
    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (rebootArg->if5_payload = os_malloc(rebootArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(rebootArg->if5_payload, recv_msg, len);
    
    if (cmd){
        cmd->Action = ACTION_REBOOT;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = rebootArg;
        strncpy(cmd->data.reboot_cmd, controlType, MAX_CMD_LEN);
        DBGPRINT(DEBUG_TRACE, "enter before enqueue, controlType : %s\n", cmd->data.reboot_cmd);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    /*free memory*/
    os_free(rebootArg->if5_payload);
    return -1;
}

/*************************************************
*
*Function name : if5_wifi_switch_control()
*Description   : if5 wifi switch on/off action api
*Parameter       :
*        @al_ctx : andlink context
*        @radio : wifi band (2.4G , 5G , all)
*        @enable: on/off
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_wifi_switch_control(andlink_context *al_ctx, char *radio, int *enable, int *index,char *recv_msg) {
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL || radio == NULL || enable == NULL) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx ,radio,enable or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *switchArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>,radio=%s, enable: %d, index: %d\n", radio, *enable, *index);

    switchArg->al_ctx = al_ctx;
    switchArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (switchArg->if5_payload = os_malloc(switchArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(switchArg->if5_payload, recv_msg, len);

    if (cmd){
        cmd->Action = ACTION_WIFI_ONOFF;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = switchArg;
        /*band infos*/
        if (strcmp(radio, "2.4G") == 0) {
            cmd->data.wifi_onoff.Radio = BAND_24G;
        } else if (strcmp(radio, "5G") == 0) {
            cmd->data.wifi_onoff.Radio = BAND_5G;
        } else if (strcmp(radio, "all") == 0) {
            cmd->data.wifi_onoff.Radio = BAND_ALL;
        } else {
            DBGPRINT(DEBUG_ERROR, "ERROR! wifi switch radio is invalid: %s\n", radio);
            goto error;
        }
        /*enable*/
        cmd->data.wifi_onoff.Enable = *enable;
        /*index*/
        cmd->data.wifi_onoff.Index= *index;
        DBGPRINT(DEBUG_TRACE, "enter before enqueue, radio switch radio %d\n", cmd->data.wps_radio);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

error:
    /*memory free*/
    os_free(switchArg->if5_payload);
    return -1;
}

/*************************************************
*
*Function name : if5_wifi_power_control()
*Description   : if5 wifi set transmit power
*Parameter       :
*        @al_ctx : andlink context
*        @radio : wifi band (2.4G , 5G , all)
*        @transmitPower: set power value
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_wifi_power_control(andlink_context *al_ctx, char *radio, char *transmitPower, char *recv_msg) {
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL || radio == NULL || transmitPower == NULL) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx ,radio, transmitPower or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *powerhArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));
    DBGPRINT(DEBUG_TRACE, "==>,radio=%s, power: %s\n", radio, transmitPower);
    powerhArg->al_ctx = al_ctx;
    powerhArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (powerhArg->if5_payload = os_malloc(powerhArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(powerhArg->if5_payload, recv_msg, len);

    if (cmd){
        cmd->Action = ACTION_WIFI_POWER;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = powerhArg;

        /*radio infos*/
        if (strcmp(radio, "2.4G") == 0) {
            cmd->data.wps_radio = BAND_24G;
        } else if (strcmp(radio, "5G") == 0) {
            cmd->data.wps_radio = BAND_5G;
        } else if (strcmp(radio, "all") == 0) {
            cmd->data.wps_radio = BAND_ALL;
        } else {
            DBGPRINT(DEBUG_ERROR, "ERROR! radio is invalid: %s\n", radio);
            goto error;
        }
        /*transmitPower infos*/
        cmd->data.wifi_power.TransmitPower = wifi_atoi(transmitPower);

        DBGPRINT(DEBUG_TRACE, "enter before enqueue,  radio: %d, power: %d\n",
        cmd->data.wps_radio, cmd->data.wifi_power.TransmitPower);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

error:
    /*memory free*/
    os_free(powerhArg->if5_payload);
    return -1;
}

/*************************************************
*
*Function name : if5_set_mac_filter()
*Description   : if5 wifi set black or white list of wifi
*Parameter       :
*        @al_ctx : andlink context
*        @macFilterEnable : enable or disable
*        @macFilterPolicy : white or black policy
*        @macFilterEntries: macaddress/devname(exp:AABBCCDDEEFF/iphone)
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_set_mac_filter(andlink_context *al_ctx, int macFilterEnable, int macFilterPolicy,
                        char *macFilterEntries, char *recv_msg) {
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL ) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *filterArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));
    DBGPRINT(DEBUG_TRACE, "macFilterEnable=%d, macFilterPolicy=%d, macFilterEntries: %s !\n",
                            macFilterEnable, macFilterPolicy, macFilterEntries);
    filterArg->al_ctx = al_ctx;
    filterArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (filterArg->if5_payload = os_malloc(filterArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(filterArg->if5_payload, recv_msg, len);


    if (cmd){
        cmd->Action = ACTION_BLACK_WHITE_LIST;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = filterArg;

        cmd->data.blackwhite.MacFilterEnable = macFilterEnable;
        cmd->data.blackwhite.MacFilterPolicy = macFilterPolicy;
        strncpy(cmd->data.blackwhite.MacFilterEntries, macFilterEntries, MAX_FILTER_NUM * FILTER_ITEM_LEN + 1);

        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }
    /*memory free*/
    os_free(filterArg->if5_payload);
    return -1;
}

/*************************************************
*
*Function name : if5_wifi_roaming_call_back()
*Description   : if5 wifi set roaming parameter call back for send message
*Parameter       :
*        @cmd : call backmessage
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_wifi_roaming_call_back(void *cmd)
{
    gw_cmd *gwcmd = cmd;

    DBGPRINT(DEBUG_TRACE, "Get call back of action %d \n", gwcmd->Action);

    switch (gwcmd->Action) {
    case ACTION_INFORM_ROAMING_DETECT:
    case ACTION_INFORM_ROAMING_RESULT:
        //if5_send_device_roaming_inform_data(cmd);
        break;
    case ACTION_INFORM_ROAMING_REQUEST:
        //if5_send_device_roaming_request(cmd);
        break;
    default:
        break;
    };
}

/*************************************************
*
*Function name : if5_roaming_config()
*Description   : if5 wifi set roaming parameter to let sta roaming
*Parameter       :
*        @al_ctx : andlink context
*        @proam_set_info : roaming infos
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_roaming_config(andlink_context *al_ctx, struct gw_rep_cmd_roaming_set *proam_set_info, char* recv_msg){
    int len = 0;
    if (al_ctx == NULL || recv_msg == NULL || proam_set_info == NULL ) {
        DBGPRINT(DEBUG_ERROR, "input al_ctx, proam_set_info or recv_msg is null!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *roamArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    roamArg->al_ctx = al_ctx;
    roamArg->respCode = 1;
    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (roamArg->if5_payload = os_malloc(roamArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(roamArg->if5_payload, recv_msg, len);

    if (cmd){
        cmd->Action = ACTION_ROAM_SETTING_SET;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = roamArg;
        cmd->call_back2 = if5_wifi_roaming_call_back;
        cmd->data.roaming.RoamingSwitch = proam_set_info->RoamingSwitch;
        cmd->data.roaming.LowRSSI2G = proam_set_info->LowRSSI2G;
        cmd->data.roaming.LowRSSI5G = proam_set_info->LowRSSI5G;
        cmd->data.roaming.LowQOS.pkt_loss = proam_set_info->LowQOS.pkt_loss;
        cmd->data.roaming.LowQOS.retry_ratio = proam_set_info->LowQOS.retry_ratio;
        cmd->data.roaming.LowQOS.xindex = proam_set_info->LowQOS.xindex;
        cmd->data.roaming.DetectPeriod = proam_set_info->DetectPeriod;
        cmd->data.roaming.RSSICheckDelta = proam_set_info->RSSICheckDelta;
        cmd->data.roaming.DismissTime = proam_set_info->DismissTime;
        

        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    os_free(roamArg->if5_payload);
    return -1;
}



int if5_set_upgrade_fw(andlink_context *al_ctx, char *recv_msg) {
    int len = 0;
	
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *upgradeArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    upgradeArg->al_ctx = al_ctx;
    upgradeArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (upgradeArg->if5_payload = os_malloc(upgradeArg->if5_payload, len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(upgradeArg->if5_payload, recv_msg, len);

    if (cmd){
        cmd->Action = ACTION_FIRMWARE_UPGRADE;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = upgradeArg;
		
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

error:
    /*memory free*/
    os_free(upgradeArg->if5_payload);
    return -1;
}


void if5_upgrade_fw(int ret, gw_cmd *gwcmd) {
    if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    
	int downMode = 0;
	int result = -1;
	int sresult = 0;
	char *fileMode = NULL;
    char *fileType = NULL;
    char *fileUrl = NULL;
    cJSON *root = NULL;
    cJSON *data_root = NULL;
	char cmd[256] = { 0 };
	char *func_name = NULL;
	int upgrade_rspcode = 0;
	char *upgrade_rspcont = NULL;
	char *payload = arg->if5_payload;
	
    DBGPRINT(DEBUG_TRACE, "==IN==>\n");
	
    if (NULL == payload) {
        DBGPRINT(DEBUG_ERROR, "input parameter is null!\n");
        return -1;
    }
	
    /*cJSON Parse*/
    root = cJSON_Parse(payload);
    if (NULL == root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        upgrade_rspcode = 2003;
		upgrade_rspcont = "1";
        goto error;
    }
		
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (NULL == data_root) {
        DBGPRINT(DEBUG_ERROR, "Get data_root fail\n");
        upgrade_rspcode = 2003;
		upgrade_rspcont = "1";
        goto error;
    }else {
        /*get fileMode infos*/
        result = getStringValue(&fileMode, data_root, gwReqUpgradeKey.fileMode_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get fileMode value fail\n");
            upgrade_rspcode = 2003;
			upgrade_rspcont = "1";
            goto error;
        }

        /*get fileType infos*/
        result = getStringValue(&fileType, data_root, gwReqUpgradeKey.fileType_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get fileType value fail\n");
            upgrade_rspcode = 2003;
			upgrade_rspcont = "1";
            goto error;
        }

        /*get fileUrl infos*/
        result = getStringValue(&fileUrl, data_root, gwReqUpgradeKey.fileUrl_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get fileUrl value fail\n");
            upgrade_rspcode = 2003;
			upgrade_rspcont = "1";
            goto error;
        }

        /*get downMode infos*/
        result = getIntValue(&downMode, data_root, gwReqUpgradeKey.downMode_key);
        if (result == -1) {
            DBGPRINT(DEBUG_WARN, "get downMode value fail\n");
            upgrade_rspcode = 2003;
			upgrade_rspcont = "1";
            goto error;
        }
    }

	result = getStringValue(&func_name, root, gwReqParaCommonKey.function_key);
    if (result == -1) {
        DBGPRINT(DEBUG_ERROR, "get func_name value fail\n");
        upgrade_rspcode = 2003;
		upgrade_rspcont = "1";
        goto error;
    }

    //接口规范要求，组网终端设备应对此字段进行校验。文件类型错误时，if5回复20030。
    if(strstr(fileUrl, "http") == NULL) {
		DBGPRINT(DEBUG_WARN, "Unknow fileUrl,%s \n", fileUrl);
		upgrade_rspcode = 2003;
		upgrade_rspcont = "0";
		goto error;
    }

    DBGPRINT(DEBUG_TRACE, "==>fileMode=%s fileType=%s fileUrl=%s downMode=%d \n", fileMode, fileType, fileUrl, downMode);

	//开始下载
	upgrade_rspcode = 2002;
	upgrade_rspcont = "1";
	if5_send_upgrade_result(if5_sess_al_ctx, func_name, upgrade_rspcode, upgrade_rspcont);

	memset(cmd, 0, sizeof(cmd));
	DBGPRINT(DEBUG_TRACE, "/usr/sbin/andlink_fw_download.sh '%s' '%s' \n", fileMode, fileUrl);	
    sprintf(cmd, "/usr/sbin/andlink_fw_download.sh '%s' '%s'", fileMode, fileUrl);
    DBGPRINT(DEBUG_WARN, "cmd: %s\n", cmd);
    system(cmd);

	//下载完成
	published=0;
	upgrade_rspcode = 2002;
	upgrade_rspcont = "100";
	if5_send_upgrade_result(if5_sess_al_ctx, func_name, upgrade_rspcode, upgrade_rspcont);
	
	sleep(10);
	
	sresult=published;

	if(check_upload_file() == -1)
	{
		//文件传输中断
		DBGPRINT(DEBUG_WARN, "### check_upload_file false ### sresult=%d \n", sresult);
		
		//固件下载且反馈发送失败,等待180s,判断IF5链接是否断开
		int count = 18;
		while(count-- && sresult != 1)
		{
			DBGPRINT(DEBUG_WARN, "### %s ### count=%d connected=%d sresult=%d \n", __func__, count, connected, sresult);
			
			if(connected == 0)
				break;
			
			sleep(10);
		}
		
		//校验失败
		upgrade_rspcode = 2003;
		upgrade_rspcont = "2";
		goto error;
	}	

	//开始升级
	upgrade_rspcode = 2000;
	upgrade_rspcont = "1";
	if5_send_upgrade_result(if5_sess_al_ctx, func_name, upgrade_rspcode, upgrade_rspcont);

	sleep(30);

	//升级完成
	upgrade_rspcode = 2000;
	upgrade_rspcont = "100";
	if5_send_upgrade_result(if5_sess_al_ctx, func_name, upgrade_rspcode, upgrade_rspcont);

	//休眠一段时间,等待升级成功反馈
	sleep(5);

	memset(cmd, 0, sizeof(cmd));
	sprintf(cmd, "/usr/sbin/andlink_fw_upgrade.sh '%s' '%d'", fileType, downMode);
    DBGPRINT(DEBUG_WARN, "cmd: %s\n", cmd);
    system(cmd);
	
	FwUpgrade = 0;
	if(connected == 1)
	{
		DBGPRINT(DEBUG_WARN, "### %s ### connected=%d remove fwupgrade.conf \n", __func__, connected);
		remove("/etc/andlink/fwupgrade.conf");
	}
	
	if (root) {
        cJSON_Delete(root);
    }
	
    freeStringPtrItem(fileMode);
    freeStringPtrItem(fileType);
    freeStringPtrItem(fileUrl);
    return 0;

error:
    /*send error to mqtt broker*/
    if5_send_upgrade_result(if5_sess_al_ctx, func_name, upgrade_rspcode, upgrade_rspcont);
	
	FwUpgrade = 0;
	if(connected == 1)
	{
		DBGPRINT(DEBUG_WARN, "### %s ### connected=%d remove fwupgrade.conf \n", __func__, connected);
		remove("/etc/andlink/fwupgrade.conf");
	}
	
    /*free memory*/
    if (root) {
        cJSON_Delete(root);
    }
	
    freeStringPtrItem(fileMode);
    freeStringPtrItem(fileType);
    freeStringPtrItem(fileUrl);
	
    return -1;
}


/*************************************************
*
*Function name : if5_roaming_config()
*Description   : if5 wifi set roaming parameter to let sta roaming
*Parameter       :
*        @al_ctx : andlink context
*        @proam_set_info : roaming infos
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_wifi_parameter_sync(andlink_context *al_ctx, char *syncCode,
                            gateway_request_parameter_sync_configurations_value *configArray,
                            int configArraySize, char *recv_msg) {
    int i = 0;
    int len = 0;
    if (NULL == al_ctx || NULL == configArray || 0 == configArray) {
        DBGPRINT(DEBUG_ERROR,"input data is invalide!\n");
        return -1;
    }
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *paraSyncArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    paraSyncArg->al_ctx = al_ctx;
    paraSyncArg->respCode = 1;

    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (paraSyncArg->if5_payload = os_malloc(paraSyncArg->if5_payload,len))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    memcpy(paraSyncArg->if5_payload, recv_msg, len);
    /*set synccode, store locally*/
    if (NULL != syncCode) {
        if (NULL ==(al_ctx->syncCode = os_malloc(al_ctx->syncCode, strlen(syncCode)))) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
        }
        memcpy(al_ctx->syncCode, syncCode, strlen(syncCode));
    }

    if (cmd){
        cmd->Action = ACTION_PARAM_SET;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = paraSyncArg;
        cmd->data.param_set.cnt = configArraySize;
        
        for (i = 0; i < configArraySize; i++) {
            if (strcmp(configArray[i].radio_value, "2.4G") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_24G;
            } else if (strcmp(configArray[i].radio_value, "5G") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_5G;
            } else if (strcmp(configArray[i].radio_value, "all") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_24G | BAND_5G;
            } else {
                return -1;
            }
            cmd->data.param_set.config[i].Index = *(configArray[i].index_value);
            cmd->data.param_set.config[i].Enable = *(configArray[i].enable_value);
            strncpy(cmd->data.param_set.config[i].SSID, configArray[i].ssid_value, strlen(configArray[i].ssid_value)+ 1);
            
            /*wifi sdk need modify SecurityMode to char array*/
            if ((strcmp(configArray[i].securityMode_value, "None") == 0) ||
                (strcmp(configArray[i].securityMode_value, "OPEN") == 0))
            {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_NONE;
            } else if (strcmp(configArray[i].securityMode_value, "WEP-64") == 0)
            {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WEP_64;
            } else if (strcmp(configArray[i].securityMode_value, "WEP-128") == 0)
            {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WEP_128;
            } else if ((strcmp(configArray[i].securityMode_value, "WPA-Personal") == 0) ||
                        (strcmp(configArray[i].securityMode_value, "WPAPSK") == 0)) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WPA_PERSONAL;
            } else if (strcmp(configArray[i].securityMode_value, "WPA2-Personal") == 0) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WPA2_PERSONAL;
            } else if (strcmp(configArray[i].securityMode_value, "MIXED-WPAPSK2") == 0) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_MIXED_WPAPSK2;
            } else {
                return -1;
            }

            strncpy(cmd->data.param_set.config[i].Pwd, configArray[i].pwd_value, strlen(configArray[i].pwd_value)+ 1);
            cmd->data.param_set.config[i].MaxAssociateNum = *(configArray[i].maxAssociateNum_value);
            cmd->data.param_set.config[i].SSIDAdvertisementEnabled = *(configArray[i].ssidAdvertisementEnabled_value);
        }
        
        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}




/*************************************************
*
*Function name : if5_roaming_config()
*Description   : if5 wifi set timertask parameter 
                 to enable timertask 
*Parameter       :
*        @al_ctx : andlink context
*        @if5_timertask_value : timertask infos
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
int if5_wifi_set_timertask_control(andlink_context *al_ctx,
                            if5_spec_timertask_value *if5_timertask_value,
                            char *recv_msg)
{
    int len = 0;
    long TimeOffset = 0;

    if (al_ctx == NULL || if5_timertask_value == NULL || recv_msg == NULL) {
        DBGPRINT(DEBUG_ERROR,"ERROR! input al_ctx , timertask value or recv_msg is null\n");
        return -1;
    }
    
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *paraSyncArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    paraSyncArg->al_ctx = al_ctx;
    paraSyncArg->respCode = 1;

    /*recve msg*/
    #if 0
    len = strlen(recv_msg);
    if (NULL == (paraSyncArg->if5_payload = os_malloc(paraSyncArg->if5_payload,len))) {
       DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
       return -1;
    }
    memcpy(paraSyncArg->if5_payload, recv_msg, len);
    #endif

    if (cmd){
        cmd->Action = ACTION_TIMER_TASK_REQUEST;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = paraSyncArg;
        /*timer_task*/
        memset(&cmd->data.timertask, 0, sizeof(struct timer_task_infos ));
        /*operation*/
        len = strlen(if5_timertask_value->Opertion);
        memcpy(cmd->data.timertask.Operation, if5_timertask_value->Opertion, len > 32 ? 32 : len);
        /*TaskId*/
        len = strlen(if5_timertask_value->TaskId);
        memcpy(cmd->data.timertask.TaskId, if5_timertask_value->TaskId, len > 32 ? 32 : len);
        DBGPRINT(DEBUG_TRACE,"TaskId: %s\n", cmd->data.timertask.TaskId);
        /*TimeOffset*/
        TimeOffset = if5_timertask_value->TimeOffset;
        cmd->data.timertask.TimeOffset = (TimeOffset > 24*60*60 ? (24*60*60) : TimeOffset);
        /*week*/
        cmd->data.timertask.Week = if5_timertask_value->week;
        /*Enable*/
        cmd->data.timertask.Enable = if5_timertask_value->enable;
        /*Action*/
        len = strlen(if5_timertask_value->Action);
        memcpy(cmd->data.timertask.Action, if5_timertask_value->Action, len > 16 ? 16 : len);

        /*ToSetHealthMode parameter*/
        /*TimeOffset2*/
        cmd->data.timertask.TimeOffset2 = if5_timertask_value->TimeOffset2;
        /*Index*/
        cmd->data.timertask.Index = if5_timertask_value->Index;

        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
      }

    return -1;
}

/*************************************************
*
*Function name : if5_wifi_set_devlimit_control()
*Description   : if5 wifi set device parameter to
                 limit sta tx/rx rate
*Parameter       :
*        @al_ctx : andlink context
*        @if5_devlimit_value : device limit infos
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

int if5_wifi_set_devlimit_control(andlink_context *al_ctx,
                            if5_spec_devicelimit_value *if5_devlimit_value,
                            char *recv_msg){
    int len = 0;
    int cnt = 0;
    int idx = 0;

    if (al_ctx == NULL || if5_devlimit_value == NULL || recv_msg == NULL) {
        DBGPRINT(DEBUG_ERROR,"ERROR! input al_ctx , timertask value or recv_msg is null\n");
        return -1;
    }
    
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if5_wifi_response_cb_arg *paraSyncArg = (if5_wifi_response_cb_arg *)calloc(1, sizeof(if5_wifi_response_cb_arg));

    paraSyncArg->al_ctx = al_ctx;
    paraSyncArg->respCode = 1;
    
    /*recve msg*/
    len = strlen(recv_msg);
    if (NULL == (paraSyncArg->if5_payload = os_malloc(paraSyncArg->if5_payload,len))) {
       DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
       return -1;
    }
    memcpy(paraSyncArg->if5_payload, recv_msg, len);

    if (cmd){
        cmd->Action = ACTION_DEVICE_LIMIT;
        cmd->call_back = if5_wifi_call_back;
        cmd->cb_arg = paraSyncArg;

        cmd->data.devicelimit.cnt = if5_devlimit_value->cnt;
        cnt = if5_devlimit_value->cnt;
        
        len = sizeof(struct device_limit_item) * cnt;
        cmd->data.devicelimit.device = os_malloc(cmd->data.devicelimit.device, len);

        for (idx = 0; idx < cnt; idx ++) {
            /*device mac*/
            len = strlen(if5_devlimit_value->device[idx].devicemac);

            cmd->data.devicelimit.device[idx].devicemac= (char *) os_malloc(cmd->data.devicelimit.device[idx].devicemac, len);
            if (NULL == cmd->data.devicelimit.device[idx].devicemac) {
                DBGPRINT(DEBUG_ERROR, "ERROR! devicemac is null !\n");
            }
            memcpy(cmd->data.devicelimit.device[idx].devicemac, if5_devlimit_value->device[idx].devicemac, len);
            
            /*rx_rate*/
            len = strlen(if5_devlimit_value->device[idx].rx_rate);

            cmd->data.devicelimit.device[idx].rx_rate= (char *) os_malloc(cmd->data.devicelimit.device[idx].rx_rate, len);
            if (NULL == cmd->data.devicelimit.device[idx].rx_rate) {
                DBGPRINT(DEBUG_ERROR, "ERROR! rx_rate is null !\n");;
            }
            memcpy(cmd->data.devicelimit.device[idx].rx_rate, if5_devlimit_value->device[idx].rx_rate, len);

            /*tx_rate*/
            len = strlen(if5_devlimit_value->device[idx].tx_rate);

            cmd->data.devicelimit.device[idx].tx_rate= (char *) os_malloc(cmd->data.devicelimit.device[idx].tx_rate, len);
            if (NULL == cmd->data.devicelimit.device[idx].tx_rate) {
                DBGPRINT(DEBUG_ERROR, "ERROR! rx_rate is null !\n");;
            }
            memcpy(cmd->data.devicelimit.device[idx].tx_rate, if5_devlimit_value->device[idx].tx_rate, len);

            DBGPRINT(DEBUG_TRACE, "idx: %d, DeviceMac: %s, rx_rate: %s, tx_rate: %s\n",
                    idx, cmd->data.devicelimit.device[idx].devicemac,
                         cmd->data.devicelimit.device[idx].rx_rate,
                         cmd->data.devicelimit.device[idx].tx_rate);
            
        }

        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
      }

    return -1;
}

/*************************************************
*
*Function name : if5_devlimit_free_value()
*Description   : free the device limit value
*Parameter       :
*        @pdevicelimit:    gwcmd device_limit value
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
static int if5_devlimit_free_value(struct device_limit *pdevice_limit) {
    int idx = 0;
    int cnt = 0;
    DBGPRINT(DEBUG_TRACE, " ==IN==>\n");
    if (pdevice_limit == NULL) {
        DBGPRINT(DEBUG_WARN, "device limit has free!\n");
        return 0;
    }

    cnt = pdevice_limit->cnt;
    for (idx = 0; idx < cnt; idx ++) {
        DBGPRINT(DEBUG_TRACE, "free:cnt: %d, idx: %d, mac: %s, rx_rate:%s, tx_rate:%s ,\n", cnt,idx,
            pdevice_limit->device[idx].devicemac,
            pdevice_limit->device[idx].rx_rate,
            pdevice_limit->device[idx].tx_rate);
        os_free(pdevice_limit->device[idx].devicemac);
        os_free(pdevice_limit->device[idx].rx_rate);
        os_free(pdevice_limit->device[idx].tx_rate);
    }
    DBGPRINT(DEBUG_TRACE, "<==OUT==\n");
    return 0;
}

/*************************************************
*
*Function name : if5_get_sta_info()
*Description   : if5 wifi sdk get_ap_config
*Parameter       :
*        @al_ctx    andlink context
*
*Return        :
*        void
*other           :
*        NA
*************************************************/
void if5_send_callback_timertask(int result, gw_cmd *gwcmd) {
    if5_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    FILE *fd = NULL;
    char *pread_buf = NULL;
    int BUFFER_SIZE = 256;
    const char *tar_str = "#andlink_timer_task";
    //int len = 0;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    char *default_deviceId = "APID";

    /*json data*/
    cJSON *result_root = NULL;
    cJSON *allTimerTaskInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    
    char *if5_deviceId = ((andlink_context *)(arg->al_ctx))->if5_deviceId;
    char *if5_eventType = "XData_TimerTask";/*andlink spec V2.6 define*/
    int if5_timestamp = get_timestamp();

    if (if5_deviceId == NULL)
        if5_deviceId = default_deviceId; /*if deviceId == NULL, use default value*/

    DBGPRINT(DEBUG_TRACE, "==>deviceId=%s\n", if5_deviceId);

    if (result == ACTION_STATUS_SUCCESS) {
        allTimerTaskInfo_root = cJSON_CreateObject();
        /*if5 add*/
        cJSON_AddStringToObject(allTimerTaskInfo_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
        cJSON_AddStringToObject(allTimerTaskInfo_root, if5_wfRespCommonKey.eventType, if5_eventType);
        cJSON_AddNumberToObject(allTimerTaskInfo_root, if5_wfRespCommonKey.timestamp, if5_timestamp);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        devices_root = cJSON_CreateArray();
        //device data part
        fd = fopen(if5_sess_al_ctx->crontabfile, "r");
        if (!fd) {
    		DBGPRINT(DEBUG_ERROR, "cant not open file!\n");
    		return;
    	}
        pread_buf = (char *)os_malloc(pread_buf, BUFFER_SIZE);
        if ( !pread_buf){
            DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
            return;
        }
        while (!feof(fd)){
            memset(pread_buf, 0, BUFFER_SIZE);
            /*get line*/
            fgets(pread_buf, BUFFER_SIZE, fd);
            /*compare:#andlink_timer_task*/
            if (!memcmp(pread_buf, tar_str, strlen(tar_str))){
                DBGPRINT(DEBUG_TRACE, "target: cjson: %s\n", pread_buf+strlen(tar_str));
                device_root = cJSON_Parse(pread_buf + strlen(tar_str));
                //add device info item to array
                if (device_root) {
                    DBGPRINT(DEBUG_TRACE, "device_root is not null\n");
                    cJSON_AddItemToArray(devices_root, device_root);
                }else {
                    DBGPRINT(DEBUG_TRACE, "device_root is null\n");
                }
            }
        }

        os_free(pread_buf);/*memory free*/
        fclose(fd);/*fclose*/
        
        cJSON_AddItemToObject(data_root, "Tasks", devices_root);
        cJSON_AddItemToObject(allTimerTaskInfo_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(allTimerTaskInfo_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

    DBGPRINT(DEBUG_TRACE, "send_sta_info: %s\n", rsp);
    /*send msg*/
    if5_mqtt_pub(rsp, strlen(rsp));

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,coap_add_data end...\n");

    
    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (allTimerTaskInfo_root) {
        cJSON_Delete(allTimerTaskInfo_root);
    }
}


/*************************************************
*
*Function name : if5_send_alltimertask_infos()
*Description   : if5 wifi sdk get all timertask
*Parameter       :
*        @al_ctx    andlink context
*
*Return        :
*        void
*other           :
*        NA
*************************************************/
int if5_get_alltimertask_info(andlink_context * al_ctx) {
    FILE *fd = NULL;
    char *pread_buf = NULL;
    int BUFFER_SIZE = 256;
    const char *tar_str = "#andlink_timer_task";
    int result = 0;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    char *default_deviceId = "APID";

    /*json data*/
    cJSON *result_root = NULL;
    cJSON *allTimerTaskInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    
    char *if5_deviceId = al_ctx->if5_deviceId;
    char *if5_eventType = "XData_AllTimerTask";/*andlink spec V2.6 define*/
    int if5_timestamp = get_timestamp();

    if (if5_deviceId == NULL)
        if5_deviceId = default_deviceId; /*if deviceId == NULL, use default value*/

    DBGPRINT(DEBUG_TRACE, "==>deviceId=%s\n", if5_deviceId);

    fd = fopen(if5_sess_al_ctx->crontabfile, "r");
    if (!fd) {
		DBGPRINT(DEBUG_ERROR, "cant not open file!\n");
		result = ACTION_STATUS_FAILURE;
	}else {
        result = ACTION_STATUS_SUCCESS;
    }
    pread_buf = (char *)os_malloc(pread_buf, BUFFER_SIZE);
    if ( !pread_buf){
        DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
        return -1;
    }

    if (result == ACTION_STATUS_SUCCESS) {
        allTimerTaskInfo_root = cJSON_CreateObject();
        /*if5 add*/
        cJSON_AddStringToObject(allTimerTaskInfo_root, if5_wfRespCommonKey.deviceId, if5_deviceId);
        cJSON_AddStringToObject(allTimerTaskInfo_root, if5_wfRespCommonKey.eventType, if5_eventType);
        cJSON_AddNumberToObject(allTimerTaskInfo_root, if5_wfRespCommonKey.timestamp, if5_timestamp);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        devices_root = cJSON_CreateArray();
        //device data part
        
        while (!feof(fd)){
            memset(pread_buf, 0, BUFFER_SIZE);
            /*get line*/
            fgets(pread_buf, BUFFER_SIZE, fd);
            /*compare:#andlink_timer_task*/
            if (!memcmp(pread_buf, tar_str, strlen(tar_str))){
                DBGPRINT(DEBUG_TRACE, "target: cjson: %s\n", pread_buf+strlen(tar_str));
                device_root = cJSON_Parse(pread_buf + strlen(tar_str));
                //add device info item to array
                if (device_root) {
                    DBGPRINT(DEBUG_TRACE, "device_root is not null\n");
                    cJSON_AddItemToArray(devices_root, device_root);
                }else {
                    DBGPRINT(DEBUG_TRACE, "device_root is null\n");
                }
            }
        }

        os_free(pread_buf);/*memory free*/
        fclose(fd);/*fclose*/
        
        cJSON_AddItemToObject(data_root, "Tasks", devices_root);
        cJSON_AddItemToObject(allTimerTaskInfo_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "if5_get_alltimertask_info,result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(allTimerTaskInfo_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

    DBGPRINT(DEBUG_TRACE, "if5_get_alltimertask_info: %s\n", rsp);
    /*send msg*/
    if5_mqtt_pub(rsp, strlen(rsp));

    DBGPRINT(DEBUG_TRACE, "if5_get_alltimertask_info,coap_add_data end...\n");

    
    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (allTimerTaskInfo_root) {
        cJSON_Delete(allTimerTaskInfo_root);
    }
    return 0;
}

/*************************************************
*
*Function name : if5_get_err_rspcont()
*Description   : input error_rsp_code retrn rsp_cont staring
*Parameter       :
*        @respCode    response code
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
char *if5_get_err_rspcont(int respCode) {

    switch (respCode) {
        case IF5_STATUS_SUCCESS :
                                return "Success";
        case IF5_RECV_SUCCESS :
                                return "Received Success";
        case IF5_AUHT_FAIL :
                                return "Authorization failed";
        case IF5_INVALID_ARGUMENT :
                                    return "Invalid argument";
        case IF5_LACK_ARGUMENT :
                                return "Lack of argument";
        case IF5_INVALID_VALUE :
                                return "Invalid value";
        case IF5_INVALID_COMMAND :
                                    return "Invalid command";
        case IF5_FILE_TRANS_COMPLETE :
                                    return "File Transfer Complete";
        case IF5_FILE_UPGRADE_SUCC :
                                    return "File Upgrade Success";
        case IF5_FILE_TRANSFERRING :
                                    return "File Transferring";
        case IF5_FILE_INTERRUPT:
                                return "File Transfer interrupt";
        case IF5_UNKNOW_ERROR :
                                return "Unknow Error";
        default:
                return "Unknow Error";
    }
}
/*************************************************
*
*Function name : if5_send_error_result()
*Description   : if5 send error result to broker
*Parameter       :
*        @al_ctx:    andlink context
*        @eventType eventype
*        @respCode  respcode
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_send_error_result(andlink_context *al_ctx, char *eventType,int respCode)
{
    char *rsp;
    int timestamp = get_timestamp();
    cJSON *result_root = cJSON_CreateObject();

    DBGPRINT(DEBUG_TRACE, "===>in\n");

    cJSON_AddStringToObject(result_root, if5_wfRespCommonKey.eventType, eventType);
    cJSON_AddStringToObject(result_root, if5_wfRespCommonKey.deviceId, al_ctx->if5_deviceId);
    cJSON_AddNumberToObject(result_root, if5_wfRespCommonKey.timestamp, timestamp);
    cJSON_AddNumberToObject(result_root, if5_wfRespCommonKey.resp_code, respCode);
    cJSON_AddStringToObject(result_root, if5_wfRespCommonKey.resp_cont, if5_get_err_rspcont(respCode));

    rsp = cJSON_Print(result_root);
    DBGPRINT(DEBUG_TRACE, "error playlod: %s\n", rsp);
    //send out response frame, the frame is always TCP
    if5_mqtt_pub((char *)rsp, strlen(rsp));
    if (result_root)
       cJSON_Delete(result_root);
}

/*
	IF5升级接口反馈
*/

void if5_send_upgrade_result(andlink_context *al_ctx, char *eventType, int respCode, char *respCont)
{
    char *rsp;
    int timestamp = get_timestamp();
    cJSON *result_root = cJSON_CreateObject();
	cJSON *result_date = cJSON_CreateObject();

    DBGPRINT(DEBUG_TRACE, "===>in\n");

    cJSON_AddStringToObject(result_root, if5_wfRespCommonKey.eventType, eventType);
    cJSON_AddStringToObject(result_root, if5_wfRespCommonKey.deviceId, al_ctx->if5_deviceId);
    cJSON_AddNumberToObject(result_root, if5_wfRespCommonKey.timestamp, timestamp);

	cJSON_AddNumberToObject(result_date, if5_wfRespCommonKey.resp_code, respCode);
    cJSON_AddStringToObject(result_date, if5_wfRespCommonKey.resp_cont, respCont);
	cJSON_AddItemToObject(result_root, "data", result_date);

    rsp = cJSON_Print(result_root);
    DBGPRINT(DEBUG_TRACE, "upgrade playlod: %s\n", rsp);
	
    //send out response frame, the frame is always TCP
    if5_mqtt_pub((char *)rsp, strlen(rsp));

    if (result_root)
       cJSON_Delete(result_root);    	
}


/*************************************************
*
*Function name : if5_get_succ_eventype()
*Description   : input xcontrol_func retrn rsp_event string
*Parameter       :
*        @xcontrol_func    input xcontrol_func
*        @if5_req_rsp_event success/error response event
*Return        :
*        NULL  Fail, other Success
*other           :
*        NA
*************************************************/
char *if5_get_req_rsp_eventype(char *xcontrol_func,if5_req_rsp_eventType* if5_req_rsp_event) {
    int i =0;
    int arrysize = sizeof(if5_err_req_rsp_eventtype)/sizeof(if5_req_rsp_eventType);
    for (i=0; i < arrysize; i++) {
        if (0 == strcmp(xcontrol_func, if5_req_rsp_event[i].req_eventType)) {
            DBGPRINT(DEBUG_TRACE,"OK! rsp_eventType: %s!\n", if5_req_rsp_event[i].rsq_eventType);
            return if5_req_rsp_event[i].rsq_eventType;
        }
    }
    return NULL;
}

/*************************************************
*
*Function name : if5_wifi_call_back()
*Description   : if5 wifi sdk callback
*Parameter       :
*        @cmd    cmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/
void if5_send_succ_result(char *payload)
{
    char *rsp;
    int timestamp = get_timestamp();
    char *func_key = "function";
    char *xdata_event = NULL;
    char *xcontrol_func = NULL;
    cJSON *result_root = NULL;
    cJSON *func_value_item = NULL;

    DBGPRINT(DEBUG_TRACE, "===>in\n");

    /*cJSON Parse*/
    result_root = cJSON_Parse(payload);
    if (NULL == result_root) {
        DBGPRINT(DEBUG_ERROR, "Get root fail\n");
        return;
    }
    /*Delete "function"*/
    if (NULL == (func_value_item=cJSON_GetObjectItem(result_root, func_key))){
        DBGPRINT(DEBUG_ERROR, "cjson function is not exist!\n");
        return ;
    }else {
        if (NULL == func_value_item->valuestring ) {
            DBGPRINT(DEBUG_ERROR, " null data\n");
            return ;
        }
        xcontrol_func = func_value_item->valuestring;
        xdata_event = if5_get_req_rsp_eventype(xcontrol_func, if5_succ_req_rsp_eventtype);
        if (NULL == xdata_event) {
            DBGPRINT(DEBUG_ERROR,"xdata_event is null!\n");
            return;
        }
        cJSON_DeleteItemFromObject(result_root, func_key);
    }

    /*ADD EventType*/
    cJSON_AddStringToObject(result_root, if5_wfRespCommonKey.eventType, xdata_event);

    cJSON_AddNumberToObject(result_root, if5_wfRespCommonKey.timestamp, timestamp);


    rsp = cJSON_Print(result_root);
    DBGPRINT(DEBUG_TRACE, "success playlod: %s\n", rsp);
    //send out response frame, the frame is always TCP
    if5_mqtt_pub((char *)rsp, strlen(rsp));

    return;
}

/*************************************************
*
*Function name : if5_wifi_call_back()
*Description   : input action to get control func str
*Parameter       :
*        @respCode    respCode
*
*Return        :
*        NULL Fail  , other Success
*other           :
*        NA
*************************************************/

char *if5_action_get_xcontrol_func(char action) {
    switch (action) {
        case ACTION_WIFI_ONOFF:
                                return "XControl_WiFiSwitch";
        case ACTION_WIFI_POWER :
                                return "XControl_RadioConfig";
        case ACTION_WPS_SET :
                                return "XControl_WPS";
        case ACTION_BLACK_WHITE_LIST :
                                return "XControl_MacFilter";
        case ACTION_REBOOT :
                                return "XControl_Reboot";
        case ACTION_LED_CTRL :
                                return "XControl_LEDControl";
        case ACTION_ROAM_SETTING_SET :
                                return "XControl_RoamingConfig";
        case ACTION_PARAM_SET :
                                return "XControl_WifiParams";
        default:
                return NULL;
    }

    return NULL;
}

/*************************************************
*
*Function name : if5_send_wifi_excute_result()
*Description   : if5_send_wifi_excute_result success
*Parameter       :
*        @cmd    cmd
*
*Return        :
*        0  Success, other Fail
*other           :
*        NA
*************************************************/

void if5_send_wifi_excute_result(gw_cmd *gwcmd, int result, if5_wifi_response_cb_arg * arg){
    char *key_func = "function";
    char *xcontrol_func = NULL;
    char *err_Rsp_event = NULL;
    enum gw_action action = gwcmd->Action;

    if (NULL == (xcontrol_func= os_malloc(xcontrol_func,64))) {
        DBGPRINT(DEBUG_ERROR,"malloc fail!\n");
        return ;
    }
    if (arg == NULL || NULL == arg->if5_payload) {
        DBGPRINT(DEBUG_ERROR,"if5 arg payload is null!\n");
        return;
    }
    if5_downward_keyvalue_parse(arg->if5_payload, key_func,xcontrol_func);

    if (result == ACTION_STATUS_SUCCESS) {
        if5_send_succ_result(arg->if5_payload);
    }else {
        /*error result*/
        err_Rsp_event = if5_get_req_rsp_eventype(xcontrol_func, if5_err_req_rsp_eventtype);
        if (arg->respCode == IF5_STATUS_SUCCESS || arg->respCode == IF5_RECV_SUCCESS )
            arg->respCode = IF5_UNKNOW_ERROR;
        if5_send_error_result(arg->al_ctx, err_Rsp_event, arg->respCode);
    }

    /*free memory*/
    if (ACTION_DEVICE_LIMIT == action){
        if5_devlimit_free_value((struct device_limit *) &gwcmd->data.devicelimit);
    }
    if ( NULL != xcontrol_func) {
        free(xcontrol_func);
        xcontrol_func = NULL;
    }
}


