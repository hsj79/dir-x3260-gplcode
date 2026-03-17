#include "message_handle.h"
#include "../wifi/wifi_sdk.h"
#include <coap_server.h>
#include <coap/pdu.h>
#include <cJSON.h>
#include <queue.h>
#include <data.h>
#include <utils.h>
#include <blockmgmt.h>
#include <constants.h>
#include "uci.h"
#include <sys/file.h>

#include <arpa/inet.h>

#include <stdio.h>
#include <stdlib.h>
#include "request_parameter_info.h"
#include "response_data_info.h"
#include "device_control.h"
#include <if3_state_machine.h>

andlink_context *andlink_ctx_mh = NULL;
extern LinkQueue if3_event_q;
extern LinkQueue event_q;
extern int gateway_version;
extern bool enable_roaming;
extern andlink_context *andlink_ctx;
extern bool b_waiting_connection;
//wifi sdk call back result
//control part
//extern int wifiSwitchActionRes;

#define RESP_CODE_1 "{\"respCode\": 1}"

extern device_roaming_inform_request_key deviceRoamInformReqKey;
extern device_roaming_inform_request_data_key deviceRoamInformReqDataKey;
extern device_roaming_inform_request_QOS_key deviceRoamInformReqQosKey;

const char *rsp_wifi_para_sync[] = { "deviceId", "andlinkToken", "deviceToken", "gwToken"};
const char *rsp_wifi_switch[] = {"deviceId", "Radio", "Enable"};

//for gateway request parameter sync
//const gateway_request_parameter_sync_key gwReqParaSyncKey = { "deviceId" ,"data" };
const gateway_request_parameter_sync_data_key gwReqParaSyncDataKey = { "SyncCode", "Configurations" };
const gateway_request_parameter_sync_configurations_key gwReqParaSyncConfigKey =
{ "Radio", "Index", "Enable", "SSID", "SecurityMode", "Pwd", "Channel", "MaxAssociateNum", "SSIDAdvertisementEnabled" };

//for gateway request wifi switch control
//const gateway_request_wifi_switch_key gwReqWfSwitchKey = { "deviceId" ,"data" };
const gateway_request_wifi_switch_data_key gwReqWfSwitchDataKey = { "Radio", "Enable" };

//for gateway request radio config
//const gateway_request_radio_config_key gwReqRadioConfigKey = { "deviceId" ,"data" };
const gateway_request_radio_config_data_key gwReqRadioConfigDataKey = {"Radio", "TransmitPower"};

//for gateway request wps control
//const gateway_request_wps_control_key gwReqWpsCtlKey = { "deviceId" ,"data" };
const gateway_request_wps_control_data_key gwReqWpsCtlDataKey = { "Radio"};

//for gateway request mac filter
//const gateway_request_mac_filter_key gwReqMacFilterKey = { "deviceId" ,"data" };
const gateway_request_mac_filter_data_key gwReqMacFilterDataKey = { "MacFilterEnable", "MacFilterPolicy", "MacFilterEntries"};

//for gateway request device reboot
//const gateway_request_device_reboot_key gwReqDeviceRebtKey = { "deviceId" ,"data" };
const gateway_request_device_reboot_data_key gwReqDeviceRebtDataKey = { "ControlType" };

//for gateway request led control
//const gateway_request_led_control_key gwReqLedCtlKey = { "deviceId" ,"data" };
const gateway_request_led_control_data_key gwReqLedCtlDataKey = { "LEDOnOff" };

//for gateway request device unbind
const gateway_request_unbind_key gwReqUnbindKey = { "deviceId", "childDeviceId" };

//for gateway request device upgrade
const gateway_request_upgrade_key gwReqUpgradeKey =
{ "deviceId", "childDeviceId", "fileMode", "fileType", "fileUrl", "downMode"};

//for gateway roaming config
//const gateway_request_roaming_config_key gwReqroamingCtlKey = { "deviceId" ,"data" };
const gateway_request_roaming_config_data_key gwReqroamingCtlDataKey =
{ "RoamingSwitch", "LowRSSI2.4G", "LowRSSI24G","LowRSSI5G", "LowQOS", "DetectPeriod", "RSSISwitchDelta", "DismissTime"};
const gateway_request_roaming_config_Qos_key gwReqroamingCtlQosKey = {"PacketLoss","RetryRatio","XIndex"};

//for wifi response configuration information
//const wifi_response_config_info_key wfRespConfigInfoKey = { "deviceId" ,"data" };
const wifi_response_config_info_data_key wfRespConfigInfoDataKey = {
    "hardwareVersion", "softwareVersion", "WorkingMode", "FlashSize", "RamSize", "CPUOccupancyRate", "RamOccupancyRate", "UpTime", "MacFilterEnable", "MacFilterPolicy", "MacFilterEntries" ,
    "LEDOnOff", "RoamingSwitch", "LowRSSI2.4G", "LowRSSI5G", "SyncCode", "Radios", "Configurations"
};
const wifi_response_config_info_radio_key wfRespConfigInfoRadioKey = {"Radio", "Enable", "TransmitPower", "Channel"};
const wifi_response_config_info_configurations_key wfRespConfigInfoCongusKey =
{ "Radio", "Index", "Enable", "SSID", "SecurityMode", "Pwd", "MaxAssociateNum", "SSIDAdvertisementEnabled" };

//for wifi response uplink status
//const wifi_response_uplink_status_key wfRespUplkStatusKey = { "deviceId" ,"data" };
const wifi_response_uplink_status_data_key wfRespUplkStatusDataKey =
{"UplinkType" , "MacAddress", "Radio", "SSID", "Channel", "Noise", "SNR", "RSSI", "RxRate", "TxRate", "RxRate_rt", 
"TxRate_rt","IPAddress"};

//for wifi response STAInfo data
//const wifi_response_staInfo_key wfRespStaInfoKey = { "deviceId" ,"data" };
const wifi_response_staInfo_data_key wfRespStaInfoDataKey = {"Devices"};
const wifi_response_staInfo_devices_key wfRespStaInfoDevicesKey =
{"MacAddress", "VMacAddress", "UpTime", "Radio", "SSID", "RSSI", "RxRate", "TxRate", "RxRate_rt", "TxRate_rt" };

//for wifi response wifi status data
//const wifi_response_wifi_status_key wfRespWfStaKey = { "deviceId" ,"data" };
//const wifi_response_wifi_status_data_key wfRespWfStaDataKey = { "Status" }; //if3
const wifi_response_wifi_status_data_key wfRespWfStaDataKey = { "Stats" };//if6
const wifi_response_wifi_status_subSta_key wfRespWfStaSubStaKey = {
    "Radio", "Index", "SSID", "TotalBytesSent", "TotalBytesReceived", "TotalPacketsSent", "TotalPacketsReceived",
    "ErrorsSent", "ErrorsReceived", "DiscardPacketsSent", "DiscardPacketsReceived"
};

//for response querygw action
const wifi_response_querygw_key wfRespQgwKey = { "gwList","gwType","gwAddress","gwToken" };

//for app search device
const search_device_key searchDevKey = { "searchKey","andlinkVersion" };

//for gw response asynchronous result for the searchgw action of device
const searchgw_ack_key searchGwAckKey = { "searchAck","andlinkVersion" };

//for netinfo
const notify_netinfo_key notifyNetInfoKey = { "SSID", "password", "encrypt", "channel","CGW" };
const notify_netinfo_CGW_key notifyNetInfoCgwKey = {"user_key", "gwAddress", "gwAddress2"};

//for app search device
const wifi_response_search_device_key wfRespSchDevKey = { "searchAck","andlinkVersion","deviceType" };

//common key
const wifi_response_common_key wfRespCommKey = { "respCode", "respCont" };
const gateway_request_parameter_sync_key gwReqParaCommonKey = { "deviceId" , "data", "function" };

/*value:1(encrypted); value:0(not encrypted)*/
#define SECRET_KEY 128

#define ANDLINK_DEBUG 0

static request_handler hnd[] = {
    {COAP_REQUEST_POST, "apdevice/control/WiFiParameterSync", hnd_post_wifi_parm_sync },
    {COAP_REQUEST_POST, "apdevice/control/WiFiSwitch", hnd_post_wifi_switch },
    {COAP_REQUEST_POST, "apdevice/control/RadioConfig", hnd_post_radio_config },
    {COAP_REQUEST_POST, "apdevice/control/WPS", hnd_post_wps_control },
    {COAP_REQUEST_POST, "apdevice/control/MacFilter", hnd_post_mac_filter },
    {COAP_REQUEST_POST, "apdevice/control/Reboot", hnd_post_reboot },
    {COAP_REQUEST_POST, "apdevice/control/LEDControl", hnd_post_led_control },
    {COAP_REQUEST_POST, "apdevice/control/RoamingConfig", hnd_post_roaming_config },

    {COAP_REQUEST_POST, "apdevice/command/unbind", hnd_post_unbind },
    {COAP_REQUEST_POST, "apdevice/command/file", hnd_post_upgrade_fw },
    {COAP_REQUEST_POST, "device/command/file", hnd_post_upgrade_fw },
	{COAP_REQUEST_POST, "apdevice/command/upgrade", hnd_post_upgrade_fw_new },

    //roaming extended part
    { COAP_REQUEST_POST, "device/inform/data", hnd_post_roaming_inform_data },
    { COAP_REQUEST_POST, "apdevice/control/RoamingRequest", hnd_post_roaming_request },
    { COAP_REQUEST_GET, "apdevice/query/RoamingConfig", hnd_get_roaming_config },

    {COAP_REQUEST_GET, "apdevice/query/ApConfigInfo", hnd_get_ap_config_info },
    {COAP_REQUEST_GET, "apdevice/query/UplinkStatus", hnd_get_uplink_status },
    {COAP_REQUEST_GET, "apdevice/query/STAInfo", hnd_get_sta_info },
    {COAP_REQUEST_GET, "apdevice/query/WiFiStats", hnd_get_wifi_stats },

    //network config
    { COAP_REQUEST_GET, "qlink/querygw", hnd_get_qlink_querygw },
#ifndef V25_DEV
    { COAP_REQUEST_POST, "qlink/netinfo", hnd_post_qlink_netinfo },
#endif
    { COAP_REQUEST_POST, "qlink/searchack", hnd_post_qlink_searchack },
    { COAP_REQUEST_POST, "qlink/addgw", hnd_post_qlink_addgw},
    { COAP_REQUEST_POST, "qlink/searchdevice", hnd_post_qlink_search_device },

    //roaming
    //{ COAP_REQUEST_POST, "device/inform/data", hnd_post_inform_data },
};

typedef struct coap_response_block_xmit_status {
    coap_block_xmit_status_t cbs;

    const char *uri;

    size_t token_length;
    uint64_t token;

    coap_address_t remote_addr;

    struct coap_response_block_xmit_status *next;
} coap_response_block_xmit_status_t;

coap_response_block_xmit_status_t *response_status_head;

static int isnumber(char *str)
{
	int ret = 0, i;
	int len = strlen(str);
	int j = 0;
    for(i=0; i<len; i++)
    {
		printf("temp=%c\n",*(str + i));
        if(*(str + i)<='9' && *(str + i)>='0')
        {j++;}
    }
    if (j==len){   
		ret = 1;
    }
	return ret;
}

static uint64_t token2int64(size_t token_length, const uint8_t *token)
{
    uint64_t tmp = 0;
    size_t i;

    for (i = 0; i < token_length; i++) {
        tmp |= ((uint64_t)token[i]) << (i << 3);
    }

    return tmp;
}

coap_block_xmit_status_t *coap_response_status_get(size_t token_length, uint8_t *token, const char *uri, const coap_address_t *remote_addr)
{
    coap_response_block_xmit_status_t *out;
    uint64_t tmp_token;

    if (!token_length && !uri) {
        return NULL;
    }

    if (token_length && token) {
        tmp_token = token2int64(token_length, token);

        LL_FOREACH2(response_status_head, out, next) {
            if (out->token_length) {
                if (out->token_length == token_length && out->token == tmp_token) {
                    return &out->cbs;
                }
            }
        }

        return NULL;
    }

    LL_FOREACH2(response_status_head, out, next) {
        if (out->uri) {
            if (!strcmp(out->uri, uri)) {
                if (!remote_addr) {
                    return &out->cbs;
                } else {
                    if (coap_address_equals(&out->remote_addr, remote_addr)) {
                        return &out->cbs;
                    }
                }
            }
        }
    }

    return NULL;
}

coap_block_xmit_status_t *coap_response_status_add(size_t token_length, uint8_t *token, const char *uri, const coap_address_t *remote_addr)
{
    coap_response_block_xmit_status_t *status;

    status = (coap_response_block_xmit_status_t *)malloc(sizeof(coap_response_block_xmit_status_t));
    if (!status) {
        fprintf(stderr, "%s: Error: insufficient memory\n", __FUNCTION__);
        return NULL;
    }

    LL_PREPEND(response_status_head, status);

    memset(status, 0, sizeof(coap_response_block_xmit_status_t));

    if (token_length && token) {
        status->token_length = token_length;
        status->token = token2int64(token_length, token);
    }

    if (uri) {
        status->uri = strdup(uri);
    }

    if (remote_addr) {
        coap_address_copy(&status->remote_addr, remote_addr);
    }

    return &status->cbs;
}

int coap_response_status_remove(coap_block_xmit_status_t *cbs)
{
    coap_response_block_xmit_status_t *result;

    LL_FOREACH2(response_status_head, result, next) {
        if (&result->cbs == cbs) {
            LL_DELETE(response_status_head, result);
            free((void *) result->uri);
            free(result);
            return 1;
        }
    }

    return 0;
}

void coap_response_map_delete_session_cbs(coap_block_xmit_status_t *cbs)
{
    coap_block_xmit_reset(cbs);
    if (!coap_response_status_remove(cbs)) {
        fprintf(stderr, "failed to remove session from list\n");
    }
}

static int coap_response_xmit_start(coap_block_xmit_status_t **pcbs, coap_context_t *ctx, coap_pdu_t *request, coap_pdu_t *response, coap_session_t *session, const char *uri)
{
    coap_block_xmit_status_t *cbs;

    cbs = coap_response_status_get(request->token_length, request->token, uri, &session->remote_addr);
    if (!cbs) {
        cbs = coap_response_status_add(request->token_length, request->token, uri, &session->remote_addr);
        if (!cbs) {
            fprintf(stderr, "%s: Error: cannot create new response status\n", __FUNCTION__);
            return 0;
        }

        coap_block_xmit_reset(cbs);
    }

    *pcbs = cbs;

    switch (coap_block_response_start(cbs, request, response)) {
        case RESP_RX_RECEIVING:
        case RESP_TX_TRANSMITTING:
        case RESP_FAIL: /* rx failed */
            return 0;
        case RESP_RX_DONE:
            return 1;
        case RESP_TX_DONE:
            coap_response_map_delete_session_cbs(cbs);
            return 0;
        default:
            return 0;
    }
}

static void coap_response_xmit_tail(coap_block_xmit_status_t *cbs, coap_pdu_t *response, int response_code)
{
    response->code = response_code;
    coap_block_response_rx_finish(cbs, response);
    coap_response_map_delete_session_cbs(cbs);
}

//for asynchronous response
void coap_response_xmit_tx_data_standalone(coap_session_t *session, const char *uri, size_t token_length, uint8_t *token, coap_pdu_t *response, const void *data, int data_len, int free_data, int content_format, int response_code)
{
    coap_block_xmit_status_t *cbs;

    cbs = coap_response_status_get(token_length, token, uri, &session->remote_addr);
    if (!cbs) {
        fprintf(stderr, "unable to find session from list\n");
        return;
    }

    cbs->tx_free_buf = free_data;

    if (coap_block_response_tx_start_standalone(session, cbs, response, data, data_len, content_format, response_code) == RESP_TX_DONE) {
        coap_response_map_delete_session_cbs(cbs);
    }
}

//for synchronous response
static void coap_response_xmit_tx_data(coap_session_t *session, size_t token_length, uint8_t *token, const char *uri, coap_pdu_t *response, const void *data, int data_len, int content_format, int response_code)
{
    coap_block_xmit_status_t *cbs;

    cbs = coap_response_status_get(token_length, token, uri, &session->remote_addr);
    if (!cbs)
    {
        fprintf(stderr, "unable to find session from list\n");
        return;
    }

    if (coap_block_response_tx_start_standalone(NULL, cbs, response, data, data_len, content_format, response_code) == RESP_TX_DONE)
        coap_response_map_delete_session_cbs(cbs);
}

#define COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, uri) \
    coap_block_xmit_status_t *cbs; \
    if (!coap_response_xmit_start(&(cbs), (ctx), (request), (response), (session), (uri))) \
        return;

//for no response
#define COAP_RESPONSE_XMIT_EPILOG(cbs, response, response_code) \
    coap_response_xmit_tail((cbs), (response), (response_code));

void freeStringPtrItem(char *item)
{
    if (NULL != item) {
        free(item);
        item = NULL;
    }
}

void freeIntPtrItem(int *item)
{
    if (NULL != item) {
        free(item);
        item = NULL;
    }
}

void send_205_result(int respCode, char *respCont, int result, coap_pdu_t *response)
{
    unsigned char buf[100];
    DBGPRINT(DEBUG_TRACE, "enter send_205_result...\n");
    response->code = COAP_RESPONSE_CODE(205);
    coap_add_option(response,
                    COAP_OPTION_CONTENT_TYPE,
                    coap_encode_var_bytes(buf, COAP_MEDIATYPE_TEXT_PLAIN), buf);

    coap_add_data(response, 0, NULL);
}

void send_synchronous_error_result(
    struct coap_resource_t *resource,
    coap_session_t *session,
    str *token,
    coap_pdu_t *response)
{
    char *rsp = NULL;
    int respCode = 1001;
    char *respCont = "Invalid argument";
    cJSON *result_root = cJSON_CreateObject();
    DBGPRINT(DEBUG_TRACE, "==>\n");
    cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
    cJSON_AddStringToObject(result_root, wfRespCommKey.resp_cont, respCont);
    rsp = cJSON_Print(result_root);
    coap_response_xmit_tx_data(session, token->length, (unsigned char *)token->s, (char *)(resource->uri.s), response, rsp, strlen(rsp), COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    freeStringPtrItem(rsp);
    if (result_root) {
        cJSON_Delete(result_root);
    }
}

void send_synchronous_error_respcode_result(
    struct coap_resource_t *resource,
    coap_session_t *session,
    str *token,
    coap_pdu_t *response,
    int respCode)
{
    char *rsp = NULL;
    char *respCont = malloc(sizeof(char)*32);
    switch(respCode)
	{
		case 1000:
			sprintf(respCont, "Authorization failed");
			break;
		case 1001:
			sprintf(respCont, "Invalid argument");
			break;
		case 1002:
			sprintf(respCont, "Lack of argument");
			break;
		case 1003:
			sprintf(respCont, "Invalid value");
			break;
		case 1004:
			sprintf(respCont, "Invalid command");
			break;
		default:
			respCode = 9999;
			sprintf(respCont, "Unknow Error");
			break;
	}
    cJSON *result_root = cJSON_CreateObject();
    DBGPRINT(DEBUG_TRACE, "==>\n");
	DBGPRINT(DEBUG_TRACE, "respCode=%d, respCont=%s\n",respCode,respCont);
    cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
    cJSON_AddStringToObject(result_root, wfRespCommKey.resp_cont, respCont);
    rsp = cJSON_Print(result_root);
    coap_response_xmit_tx_data(session, token->length, (unsigned char *)token->s, (char *)(resource->uri.s), response, rsp, strlen(rsp), COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    freeStringPtrItem(rsp);
	free(respCont);
    if (result_root) {
        cJSON_Delete(result_root);
    }
}

#if 1
void send_excute_result(int respCode, char *respCont, int result, coap_pdu_t *response, char isRespEncrypt)
{
    unsigned char buf[100];
    char *rsp;
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];
    cJSON *result_root = cJSON_CreateObject();
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (result == SERVER_STATUS_SUCCESS) {
        cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
    } else {
        cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
        cJSON_AddStringToObject(result_root, wfRespCommKey.resp_cont, respCont);
    }
    rsp = cJSON_Print(result_root);

    if (isRespEncrypt) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }
    DBGPRINT(DEBUG_TRACE, "==>rsp = %s\n", rsp);
    response->code = COAP_RESPONSE_CODE(205);

    coap_add_option(response,
                    COAP_OPTION_CONTENT_TYPE,
                    coap_encode_var_bytes(buf, COAP_MEDIATYPE_TEXT_PLAIN), buf);
    if (isRespEncrypt && secretKey && (NULL != encryptOut )) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            SECRET_KEY,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_add_data(response, strlen((char *)encryptOut), encryptOut);
    } else {
        coap_add_data(response, strlen(rsp), (unsigned char *)rsp);
    }

    cJSON_Delete(result_root);
    freeStringPtrItem((char *)encryptOut);
    freeStringPtrItem(rsp);
}
#endif

void send_data_result(int respCode, char *respCont, int result, cJSON *data, coap_pdu_t *response)
{
    unsigned char buf[100];
    char *rsp;
    cJSON *result_root = cJSON_CreateObject();
    if (result == SERVER_STATUS_SUCCESS) {
        rsp = cJSON_Print(data);
    } else {
        cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
        cJSON_AddStringToObject(result_root, wfRespCommKey.resp_cont, respCont);
        rsp = cJSON_Print(result_root);
    }

    response->code = COAP_RESPONSE_CODE(205);

    coap_add_option(response,
                    COAP_OPTION_CONTENT_TYPE,
                    coap_encode_var_bytes(buf, COAP_MEDIATYPE_TEXT_PLAIN), buf);

    DBGPRINT(DEBUG_TRACE, "==>rsp = %s\n", rsp);

    coap_add_data(response, strlen(rsp), (unsigned char *)rsp);
    cJSON_Delete(result_root);
}

server_status_t getStringValue(char **out, cJSON *root, const char *key)
{
    cJSON *value_item;
    value_item = cJSON_GetObjectItem(root, key);
    if (!value_item) {
        DBGPRINT(DEBUG_WARN, "get value_item fail\n");
        return SERVER_STATUS_ERROR;
    } else {
        if (value_item->type == cJSON_String) {
            *out = (char *)malloc(strlen(value_item->valuestring) + 1);
            memset(*out, 0, strlen(value_item->valuestring) + 1);
            strncpy(*out, value_item->valuestring, strlen(value_item->valuestring));
        } else {
            DBGPRINT(DEBUG_WARN, "value type is not string!!!\n");
            return SERVER_STATUS_ERROR;
        }
    }
    return SERVER_STATUS_SUCCESS;
}

server_status_t getIntValue(int *out, cJSON *root, const char *key)
{
    cJSON *value_item;
    value_item = cJSON_GetObjectItem(root, key);
    if (!value_item) {
        DBGPRINT(DEBUG_WARN, "get value_item fail\n");
        return SERVER_STATUS_ERROR;
    } else {
        if (value_item->type == cJSON_Number) {
            *out = value_item->valueint;
        } else {
            DBGPRINT(DEBUG_WARN, "value type is not int!!!\n");
            return SERVER_STATUS_ERROR;
        }
    }
    return SERVER_STATUS_SUCCESS;
}

server_status_t getLongValue(long *out, cJSON *root, const char *key)
{
    cJSON *value_item;
    value_item = cJSON_GetObjectItem(root, key);
    if (!value_item) {
        DBGPRINT(DEBUG_WARN, "get value_item fail\n");
        return SERVER_STATUS_ERROR;
    } else {
        if (value_item->type == cJSON_Number) {
            *out = (long)value_item->valueint;
        } else {
            DBGPRINT(DEBUG_WARN, "value type is not long!!!\n");
            return SERVER_STATUS_ERROR;
        }
    }
    return SERVER_STATUS_SUCCESS;
}

char isRespNeedEncrypt(coap_pdu_t *request)
{
    int secretKey = 1;
    coap_opt_iterator_t opt_iter;
    coap_opt_t *option = NULL;
    unsigned char *value;

    if ((option = coap_check_option(request, SECRET_KEY, &opt_iter)) != NULL) {
        value = coap_opt_value(option);
        if (*value == secretKey) {
            DBGPRINT(DEBUG_TRACE, "receive encrypted data,need decrypt firstly...\n");
            return 1;
        } 
    }
    return 0;
}

msg_decrypt_status_t getDescryptInfo(coap_pdu_t *request, unsigned char *rxBuffer,unsigned char **decryptOut)
{
    msg_decrypt_status_t status = -2;
    //check encrypt info
    int decryptOutLen = 0;
    coap_opt_iterator_t opt_iter;
    coap_opt_t *option = NULL;
    unsigned char *value = MSG_PLAINTEXT;
    const char *decryptKey = andlink_ctx_mh->deviceToken;//to get
    DBGPRINT(DEBUG_TRACE, "decrypt key = %s,gw_version = %d\n", decryptKey, gateway_version);
    
    
#if 0
    //check the secretKey option to get encrypted info
    if ((option = coap_check_option(request, SECRET_KEY, &opt_iter)) != NULL) {
        value = coap_opt_value(option);
        if (*value == MSG_ENCRYPT) {
            DBGPRINT(DEBUG_TRACE, "receive encrypted data,need decrypt firstly...\n");
            decryptOutLen = get_decrypt_payload(rxBuffer, decryptKey, decryptOut);
            if (decryptOutLen) {
                status = DECRYPT_SUCCESS;
            } else {
                DBGPRINT(DEBUG_WARN, "decrypt fail!\n");
                status = DECRYPT_FAIL;
            }
        } else {
            DBGPRINT(DEBUG_TRACE, "secretKey not the right key,may be plain text!\n");
            status = NO_NEED_DECRYPT;
        }
    } else {
        DBGPRINT(DEBUG_TRACE, "not get the option,may be plain text!\n");
        status = NO_NEED_DECRYPT;
    }
#endif

    if ((option = coap_check_option(request, SECRET_KEY, &opt_iter)) != NULL) {
       
        value = coap_opt_value(option);
    }

    if((andlink_ctx_mh->crypto == MSG_ENCRYPT)
        || (option != NULL && *value == MSG_ENCRYPT)) {
        //encrypt 
        DBGPRINT(DEBUG_TRACE, "receive encrypted data,need decrypt firstly...\n");
        decryptOutLen = get_decrypt_payload(rxBuffer, decryptKey, decryptOut);
        if (decryptOutLen) {
            status = DECRYPT_SUCCESS;
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail!\n");
            status = DECRYPT_FAIL;
        }              
    } else {
        //plaintext
        DBGPRINT(DEBUG_TRACE, "not get the option, may be plain text!\n");
        status = NO_NEED_DECRYPT;
    }
    
    return status;
}

#ifndef V25_DEV
void hnd_post_qlink_netinfo(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    cJSON *root = NULL;
    cJSON *cgw_root = NULL;
    char *cgw_ip = NULL;
    char *cgw_port = NULL;
    cJSON *item = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut = NULL;
    char isRespEncrypt = 1;
	int UciRet = 0;

    bool get_local_gw = false;
    bool get_cgw_gw = false;
	char SetStr[256] = {0};	
	char devname[16]={0}, apcli_name[8]={0}, radio_name[8]={0},apcli_auth_mode[64]={0};
	strcpy(devname,DEV_2G); 	
	strcpy(apcli_name,APCLI_IF_2G);
	strcpy(radio_name,RADIO_IF_2G);

    DBGPRINT(DEBUG_TRACE, "==>\n");

    COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
    DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
    //check the secretKey option to get encrypted info
    decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
    if (decryptRes == DECRYPT_SUCCESS) {
        root = cJSON_Parse((char *)decryptOut);
    } else if (decryptRes == NO_NEED_DECRYPT) {
        isRespEncrypt = 0;
        root = cJSON_Parse(cbs->rx_buf);
    } else {
        DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
        return;
    }

    if (!root) {
        DBGPRINT(DEBUG_ERROR, "error! root == null, return\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //SSID
    item = cJSON_GetObjectItem(root, notifyNetInfoKey.SSID_key);
    if (item != NULL && item->valuestring != NULL && strlen(item->valuestring) > 0) {
        andlink_ctx_mh->SSID = (char *)malloc(strlen(item->valuestring) + 1);
        memset(andlink_ctx_mh->SSID, 0, strlen(item->valuestring) + 1);
        memcpy(andlink_ctx_mh->SSID, item->valuestring, strlen(item->valuestring));

        //set_SSID(andlink_ctx_mh->SSID, false);
        item = NULL;
    } else {
        DBGPRINT(DEBUG_WARN, "parse ssid fail\n");

        goto cgw_parse;
/*
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
*/
    }

    //password
    item = cJSON_GetObjectItem(root, notifyNetInfoKey.password_key);
    if (item != NULL && item->valuestring != NULL && strlen(item->valuestring) > 0) {
        andlink_ctx_mh->password = (char *)malloc(strlen(item->valuestring) + 1);
        memset(andlink_ctx_mh->password, 0, strlen(item->valuestring) + 1);
        memcpy(andlink_ctx_mh->password, item->valuestring, strlen(item->valuestring));

        //set_password(andlink_ctx_mh->password, false);
        item = NULL;
    } else {
        DBGPRINT(DEBUG_WARN, "parse password fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //encrypt
    item = cJSON_GetObjectItem(root, notifyNetInfoKey.encrypt_key);
    if (item != NULL) {
        if (item->valuestring != NULL && strlen(item->valuestring) > 0) {
            if ( NULL != andlink_ctx_mh->encrpt){
                free(andlink_ctx_mh->encrpt);
                andlink_ctx_mh->encrpt=NULL;
            }
            andlink_ctx_mh->encrpt = (char *)malloc(strlen(item->valuestring) + 1);
            memset(andlink_ctx_mh->encrpt, 0, strlen(item->valuestring) + 1);
            memcpy(andlink_ctx_mh->encrpt, item->valuestring, strlen(item->valuestring));
        }else{
        /*if null value, set MIXED-WPAPSK2*/
            if ( NULL != andlink_ctx_mh->encrpt){
                free(andlink_ctx_mh->encrpt);
                andlink_ctx_mh->encrpt=NULL;
            }
            andlink_ctx_mh->encrpt = (char *)malloc(strlen("MIXED-WPAPSK2") + 1);
            memset(andlink_ctx_mh->encrpt, 0, strlen("MIXED-WPAPSK2") + 1);
            memcpy(andlink_ctx_mh->encrpt, "MIXED-WPAPSK2", strlen("MIXED-WPAPSK2"));
        }
        //set_encrypt(andlink_ctx_mh->encrpt, false);
        item = NULL;
    } else {
        DBGPRINT(DEBUG_WARN, "parse encrypt fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //channel
    item = cJSON_GetObjectItem(root, notifyNetInfoKey.channel_key);
    if (item != NULL) {
        andlink_ctx_mh->channel = item->valueint;
        //set_channel(andlink_ctx_mh->channel, false);
        item = NULL;

        get_local_gw = true;
    } else {
        DBGPRINT(DEBUG_WARN, "parse channel fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;;
    }

	//apcli info
	snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_ssid=%s", apcli_name, andlink_ctx_mh->SSID);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
        DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
		goto finish;
	}

	if (!strcmp(andlink_ctx_mh->encrpt, "Open") || !strcmp(andlink_ctx_mh->encrpt, "None")) {
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_authmode=OPEN", apcli_name);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}		
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_encryptype=NONE", apcli_name);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}

		//删除其他加密方式下的key，否则会出现先中继加密的上行再中继不加密的不成功问题
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_wpapsk=", apcli_name);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}
	}
	else if ((!strcmp(andlink_ctx_mh->encrpt, "WEP-64"))||(!strcmp(andlink_ctx_mh->encrpt, "WEP-128"))) 
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_authmode=%s", apcli_name, "WEP");
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}
		
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_encryptype=WEP", apcli_name);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}

		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_key1type=1", apcli_name);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}
		
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_key1str=%s", apcli_name, andlink_ctx_mh->password);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}
			
	}
	else if (!strcmp(andlink_ctx_mh->encrpt, "WPA-Personal") || !strcmp(andlink_ctx_mh->encrpt, "WPA2-Personal") || !strcmp(andlink_ctx_mh->encrpt, "MIXED-WPAPSK2")) 
	{
		if (!strcmp(andlink_ctx_mh->encrpt, "WPA-Personal"))
			strcpy(apcli_auth_mode, "WPAPSK");
		else	
			strcpy(apcli_auth_mode, "WPA2PSK");
		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_authmode=%s", apcli_name, apcli_auth_mode);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}

		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_encryptype=%s", apcli_name, "AES");
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}

		snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_wpapsk=%s", apcli_name, andlink_ctx_mh->password);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			goto finish;
		}
	}

	snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_enable=1", apcli_name); //apcli enable
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
		goto finish;
	}

	snprintf(SetStr, sizeof(SetStr), "wireless.%s.disabled=0", apcli_name); //apcli enable
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
		goto finish;
	}

	snprintf(SetStr, sizeof(SetStr), "wireless.%s.apcli_enable=0", APCLI_IF_5G); //apcli enable
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
		goto finish;
	}

	snprintf(SetStr, sizeof(SetStr), "wireless.%s.disabled=1", APCLI_IF_5G); //apcli enable
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
		goto finish;
	}
	
	UciRet = ucix_commit("wireless", false);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink commit wireless apcli error\n");
		goto finish;
	}

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.networkconfigured=1"); 
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink set andlink error\n");			
		goto finish;
	}
	UciRet = ucix_commit("andlink", false);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink commit error\n");
		goto finish;
	}

cgw_parse:
    cgw_root = cJSON_GetObjectItem(root, notifyNetInfoKey.CGW_key);
    if(!cgw_root) {
        DBGPRINT(DEBUG_WARN, "NO CGW info \n");
        goto finish;
    }

    item = cJSON_GetObjectItem(cgw_root, notifyNetInfoCgwKey.user_key);
    if (item != NULL && item->valuestring != NULL && strlen(item->valuestring) > 0) {
        if (NULL != andlink_ctx_mh->userKey) {
            free(andlink_ctx_mh->userKey);
            andlink_ctx_mh->userKey = NULL;
        }
        andlink_ctx_mh->userKey = (char *)malloc(strlen(item->valuestring) + 1);
        memset(andlink_ctx_mh->userKey, 0, strlen(item->valuestring) + 1);
        memcpy(andlink_ctx_mh->userKey, item->valuestring, strlen(item->valuestring));
        //set_userKey(andlink_ctx_mh->userKey, false);
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.userkey=%s", andlink_ctx_mh->userKey);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set userkey error\n");
			ucix_revert("andlink");
			goto finish;
		}
        item = NULL;
    } else {
        DBGPRINT(DEBUG_WARN, "parse CGW user key fail\n");
        goto finish;
    }

    item = cJSON_GetObjectItem(cgw_root, notifyNetInfoCgwKey.gwAddress_key);
    if (item != NULL && item->valuestring != NULL && strlen(item->valuestring) > 0) {
        DBGPRINT(DEBUG_TRACE, "CGW gwAddress: %s !\n", item->valuestring);
        parsing_ip_port(item->valuestring, &cgw_ip, &cgw_port);

        if(cgw_ip != NULL) {
            if(andlink_ctx_mh->cgw_ipaddr != NULL) {
                free(andlink_ctx_mh->cgw_ipaddr);
                andlink_ctx_mh->cgw_ipaddr = NULL;
            }
            andlink_ctx_mh->cgw_ipaddr = cgw_ip;
            //set_cgwip(andlink_ctx_mh->cgw_ipaddr, false);
            snprintf(SetStr, sizeof(SetStr), "andlink.andlink.cloud_gwip=%s", andlink_ctx_mh->cgw_ipaddr);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "andlink set cloud_gwip error\n");
				ucix_revert("andlink");
				goto finish;
			}
            DBGPRINT(DEBUG_TRACE, "CGW cgw_ip: %s !\n", andlink_ctx_mh->cgw_ipaddr);
        }

        if(cgw_port != NULL) {
            if(andlink_ctx_mh->cgw_port != NULL) {
                free(andlink_ctx_mh->cgw_port);
                andlink_ctx_mh->cgw_port = NULL;
            }
            andlink_ctx_mh->cgw_port = cgw_port;
            //set_cgwport(andlink_ctx_mh->cgw_port, false);
            snprintf(SetStr, sizeof(SetStr), "andlink.andlink.cloud_gwport=%s", andlink_ctx_mh->cgw_port);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "andlink set cloud_gwport error\n");
				ucix_revert("andlink");
				goto finish;
			}
            DBGPRINT(DEBUG_TRACE, "CGW cgw_port: %s !\n", andlink_ctx_mh->cgw_port);
        }
        
        item = NULL;
    } else {
        DBGPRINT(DEBUG_WARN, "parse CGW gwAddress fail\n");
    }

    item = cJSON_GetObjectItem(cgw_root, notifyNetInfoCgwKey.gwAddress2_key);
    if (item != NULL && item->valuestring != NULL && strlen(item->valuestring) > 0) {
        if (andlink_ctx_mh->cgw_gwaddress2 != NULL) {
            free(andlink_ctx_mh->cgw_gwaddress2);
            andlink_ctx_mh->cgw_gwaddress2 = NULL;
        }
        andlink_ctx_mh->cgw_gwaddress2 = (char *)malloc(strlen(item->valuestring) + 1);
        if (andlink_ctx_mh->cgw_gwaddress2 == NULL) {
            DBGPRINT(DEBUG_ERROR, "malloc cgw_gwaddress2 fail\n");
            goto finish;
        }

        memset(andlink_ctx_mh->cgw_gwaddress2, 0, strlen(item->valuestring) + 1);
        memcpy(andlink_ctx_mh->cgw_gwaddress2, item->valuestring, strlen(item->valuestring));

        //set_cgw_addr2(andlink_ctx_mh->cgw_gwaddress2, false);
        snprintf(SetStr, sizeof(SetStr), "andlink.andlink.cgwaddr2=%s", andlink_ctx_mh->cgw_gwaddress2);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set cgwaddr2 error\n");
			ucix_revert("andlink");
			goto finish;
		}
        DBGPRINT(DEBUG_TRACE, "CGW cgw_port: %s !\n", andlink_ctx_mh->cgw_port);
        DBGPRINT(DEBUG_TRACE, "CGW gwAddress2: %s !\n", andlink_ctx_mh->cgw_gwaddress2);
        item = NULL;

        get_cgw_gw = true;
    } else {
        DBGPRINT(DEBUG_WARN, "parse CGW gwAddress2 fail\n");
    }

finish:
	if(get_local_gw) {
		send_excute_result(1, NULL, 1, response, isRespEncrypt);
        enQueue(&event_q, EVENT_CONNECT_NETWORK);
    } else if(get_cgw_gw) {
        if (true == b_waiting_connection)
            b_waiting_connection = false;
        if (false == andlink_ctx_mh->is_app_in) {
            andlink_ctx_mh->is_app_in = true;
        }
		send_excute_result(1, NULL, 1, response, isRespEncrypt);
        enQueue(&event_q, EVENT_START_IF5);
    } else {
        DBGPRINT(DEBUG_ERROR, "ERROR ! \n");
    }
    commit_setting();
    if (root) {
        cJSON_Delete(root);
    }
#if 0
    /*choose connect to gw or connected goto*/
    if (strlen(andlink_ctx_mh->SSID) > 0 &&
        strlen(andlink_ctx_mh->password) > 0 &&
        strlen(andlink_ctx_mh->encrpt) > 0) {
        enQueue(&event_q, EVENT_CONNECT_NETWORK);    
    }else if (strlen(andlink_ctx_mh->userKey) > 0 &&
              strlen(andlink_ctx_mh->cgw_ipaddr) > 0 &&
              strlen(andlink_ctx_mh->cgw_port) > 0){
        enQueue(&event_q, EVENT_START_IF5);
    }else {
        DBGPRINT(DEBUG_ERROR, "ERROR ! invalid netinfo  to connect gw or cgw!\n");
    }
#endif
    return;
}
#endif

void hnd_post_wifi_parm_sync(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *syncCode = NULL;
    char *radio = NULL;
    int *index = NULL;
    int *enable = NULL;
    char *ssid = NULL;
    char *securityMode = NULL;
    char *pwd = NULL;
    int *channel = 0;
    int *maxAssociNum = NULL;
    int *ssidAdverEnabled = NULL;

    //set wifi action result
    int result = SERVER_STATUS_SUCCESS;
    //json data
    cJSON *root = NULL;
    cJSON *data_root;
    cJSON *configurations_array;
    int array_size;//configuration item array size;
    cJSON *configuration_item;

    gateway_request_parameter_sync_configurations_value configArray[8];
    //excute wifi parameter sync result
    int wfParaSyncRes = -1;
    int i = 0;
    char isRespEncrypt = 1;

    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;

    DBGPRINT(DEBUG_TRACE, "==>message id = %d\n", msg_id);
    //just for test
    if (ANDLINK_DEBUG) {
        const char *s = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"SyncCode\":\"105\", "
                        " \"Configurations\":[{\"Radio\":\"2.4G\", \"Index\":1,\"Enable\":1,\"SSID\":\"CMCC-2341\",\"SecurityMode\":\"MIXED-WPAPSK2\",\"Pwd\":\"123\",\"MaxAssociateNum\":10,\"SSIDAdvertisementEnabled\":1}, "
                        "   {\"Radio\":\"5G\", \"Index\":2,\"Enable\":1,\"SSID\":\"CMCC-2341\",\"SecurityMode\":\"MIXED-WPAPSK2\",\"Pwd\":\"123\",\"MaxAssociateNum\":10,\"SSIDAdvertisementEnabled\":1}]}}";
        root = cJSON_Parse(s);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);

        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //get data parameter
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set syncCode value
        result = getStringValue(&syncCode, data_root, gwReqParaSyncDataKey.syncCode_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get syncCode value fail\n");
			//when if3 get wifiparameter message by if6, message have no syncCode
            //send_synchronous_error_result(resource, session, token, response);
            //goto finish;
        }

        configurations_array = cJSON_GetObjectItem(data_root, gwReqParaSyncDataKey.configuration_key);
        if (configurations_array->type == cJSON_Array) {
            DBGPRINT(DEBUG_INFO, "get right array type!\n");
        } else {
            DBGPRINT(DEBUG_WARN, "not array type!,return\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
        array_size = cJSON_GetArraySize(configurations_array);

        DBGPRINT(DEBUG_INFO, "get configurations_array size=%d\n", array_size);
        for (i = 0; i < array_size; i++) {
            configuration_item = cJSON_GetArrayItem(configurations_array, i);

            if (configuration_item->type == cJSON_Object) {

                //set configuration radio value
                result = getStringValue(&radio, configuration_item, gwReqParaSyncConfigKey.radio_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get radio value fail\n");
                    send_synchronous_error_result(resource, session, token, response);
                    goto finish;
                }
                configArray[i].radio_value = radio;

                //set configuration index value
                index = (int *)malloc(sizeof(int));
                result = getIntValue(index, configuration_item, gwReqParaSyncConfigKey.index_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get index value fail\n");
                    send_synchronous_error_result(resource, session, token, response);
                    goto finish;
                }
                configArray[i].index_value = index;

                //set configuration enable value
                enable = (int *)malloc(sizeof(int));
                result = getIntValue(enable, configuration_item, gwReqParaSyncConfigKey.enable_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get enable value fail\n");
                    send_synchronous_error_result(resource, session, token, response);
                    goto finish;
                }
                configArray[i].enable_value = enable;

                //set configuration ssid value
                result = getStringValue(&ssid, configuration_item, gwReqParaSyncConfigKey.ssid_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get ssid value fail\n");
                    send_synchronous_error_result(resource, session, token, response);
                    goto finish;
                }
                configArray[i].ssid_value = ssid;

                //set configuration security mode
                result = getStringValue(&securityMode, configuration_item, gwReqParaSyncConfigKey.securityMode_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get securityMode value fail\n");
                    send_synchronous_error_result(resource, session, token, response);
                    goto finish;
                }
                configArray[i].securityMode_value = securityMode;

                //set configuration pwd
                result = getStringValue(&pwd, configuration_item, gwReqParaSyncConfigKey.pwd_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get pwd value fail\n");
                    send_synchronous_error_result(resource, session, token, response);
                    goto finish;
                }
                configArray[i].pwd_value = pwd;

                //set configuration channel
                channel = (int *)malloc(sizeof(int));
                result = getIntValue(channel, configuration_item, gwReqParaSyncConfigKey.channel_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get channel value fail\n");
                    //not necessary parameter,set default value
                    free(channel);
                    channel = NULL;
                    result = SERVER_STATUS_SUCCESS;
                }
                configArray[i].maxAssociateNum_value = maxAssociNum;

                //set configuration max associate num
                maxAssociNum = (int *)malloc(sizeof(int));
                result = getIntValue(maxAssociNum, configuration_item, gwReqParaSyncConfigKey.maxAssociateNum_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get maxAssociNum value fail\n");
                    //not necessary parameter,set default value, and reset result=success
                    result = SERVER_STATUS_SUCCESS;
                    *maxAssociNum = 0;
                }
                configArray[i].maxAssociateNum_value = maxAssociNum;

                //set configuration ssid advertisement enabled
                ssidAdverEnabled = (int *)malloc(sizeof(int));
                result = getIntValue(ssidAdverEnabled, configuration_item, gwReqParaSyncConfigKey.ssidAdvertisementEnabled_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get ssidAdverEnabled value fail\n");
                    //not necessary parameter,set default value, and reset result=success
                    result = SERVER_STATUS_SUCCESS;
                    *ssidAdverEnabled = 0;
                }
                configArray[i].ssidAdvertisementEnabled_value = ssidAdverEnabled;
            }
        }
    }
    if (result == SERVER_STATUS_SUCCESS) {
        //get parameter success, call wifi api to excute action
        for (i = 0; i < array_size; i++) {
            DBGPRINT(DEBUG_INFO, "get wifi parameter sync: radio=%s,index=%d,enable=%d,ssid=%s,securityMode=%s,pwd=%s,maxAssociNum=%d,ssidAdverEnable=%d\n", configArray[i].radio_value,
                     *(configArray[i].index_value), *(configArray[i].enable_value), configArray[i].ssid_value, configArray[i].securityMode_value, configArray[i].pwd_value, *(configArray[i].maxAssociateNum_value), *(configArray[i].ssidAdvertisementEnabled_value));
        }
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        for (i = 0; i < token->length; i++) {
            DBGPRINT(DEBUG_INFO, "token=%x\n", (token->s)[i]);
        }
        //DBGPRINT(DEBUG_INFO, "session=%x,session->tx_mid=%d\n", session, session->tx_mid);
        wfParaSyncRes = wifi_parameter_sync(andlink_ctx_mh, syncCode, configArray, array_size, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        DBGPRINT(DEBUG_INFO, "get wifi parameter sync: syncode=%s,radio=%s,index=%d,enable=%d,ssid=%s,securityMode=%s,pwd=%s,maxAssociNum=%d,ssidAdverEnable=%d\n", syncCode, radio, *index, *enable, ssid, securityMode, pwd, *maxAssociNum, *ssidAdverEnabled);
        if (wfParaSyncRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(syncCode);
    freeStringPtrItem(radio);
    freeIntPtrItem(index);
    freeIntPtrItem(enable);
    freeStringPtrItem(ssid);
    freeStringPtrItem(securityMode);
    freeStringPtrItem(pwd);
    freeIntPtrItem(maxAssociNum);
    freeIntPtrItem(ssidAdverEnabled);
}

void hnd_post_wifi_switch(coap_context_t  *ctx,
                          struct coap_resource_t *resource,
                          coap_session_t *session,
                          coap_pdu_t *request,
                          str *token,
                          str *query,
                          coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *radio = NULL;
    int *enable = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    //excute wifi switch result
    int wfSwitchRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;
    
    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"Radio\":\"all\",\"Enable\":1}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);

        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set radio value
        result = getStringValue(&radio, data_root, gwReqWfSwitchDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
        //set enable value
        enable = (int *)malloc(sizeof(int));
        result = getIntValue(enable, data_root, gwReqWfSwitchDataKey.enable_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get enable value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
		if(*enable != 0 && *enable != 1)
		{
			result = SERVER_STATUS_ERROR;
			DBGPRINT(DEBUG_WARN, "Invalid enable value fail, enable = %d\n", *enable);
			send_synchronous_error_respcode_result(resource, session, token, response, 1003);
			goto finish;
		}
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //get parameter success, call wifi api to excute action
        DBGPRINT(DEBUG_TRACE, "get wifi switch parameter: deviceId=%s,radio=%s,enable=%d\n", deviceId, radio, *enable);
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        wfSwitchRes = wifi_switch(andlink_ctx_mh, radio, enable, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (wfSwitchRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(radio);
    freeIntPtrItem(enable);

}

void hnd_post_radio_config(coap_context_t *ctx,
                           struct coap_resource_t *resource,
                           coap_session_t *session,
                           coap_pdu_t *request,
                           str *token,
                           str *query,
                           coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *radio = NULL;
    char *transmitPower = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    //excute wifi radio config control result
    int radioConfigRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"Radio\":\"all\",\"TransmitPower\":\"80\"}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set radio value
        result = getStringValue(&radio, data_root, gwReqRadioConfigDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

        //set transmitPower value
        result = getStringValue(&transmitPower, data_root, gwReqRadioConfigDataKey.transmitPower_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get transmitPower value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
		if(isnumber(transmitPower) != 1 || atoi(transmitPower) > 100 || atoi(transmitPower) < 0)
		{
			DBGPRINT(DEBUG_WARN, "Invalid transmitPower value\n");
			DBGPRINT(DEBUG_TRACE, "isnumber(transmitPower)=%d, radio=%s, transmitPower=%s, atoi(transmitPower)=%d\n",isnumber(transmitPower), radio, transmitPower, atoi(transmitPower));
			send_synchronous_error_respcode_result(resource, session, token, response, 1003);
			goto finish;
		}
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        DBGPRINT(DEBUG_TRACE, "get wifi switch parameter: deviceId=%s,radio=%s,transmitPower=%s\n", deviceId, radio, transmitPower);
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        radioConfigRes = radio_config(andlink_ctx_mh, radio, transmitPower, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (radioConfigRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(radio);
    freeStringPtrItem(transmitPower);
}

void hnd_post_wps_control(coap_context_t *ctx,
                          struct coap_resource_t *resource,
                          coap_session_t *session,
                          coap_pdu_t *request,
                          str *token,
                          str *query,
                          coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *radio = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    //excute wifi radio config control result
    int wpsCtlRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"Radio\":\"all\"}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set radio value
        result = getStringValue(&radio, data_root, gwReqWpsCtlDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        wpsCtlRes = wps_control(andlink_ctx_mh, radio, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (wpsCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_TRACE, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(radio);
}

void hnd_post_mac_filter(coap_context_t  *ctx,
                         struct coap_resource_t *resource,
                         coap_session_t *session,
                         coap_pdu_t *request,
                         str *token,
                         str *query,
                         coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    int *macFilterEnable = NULL;
    int *macFilterPolicy = NULL;
    char *macFilterEntries = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    //excute mac filter control result
    int macFilterRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"MacFilterEnable\":1,\"MacFilterPolicy\":0,\"MacFilterEntries\":\"00:11:11:33:44:55/pro,80:71:7a:33:cc:f3/android\"}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set macFilterEnable value
        macFilterEnable = (int *)malloc(sizeof(int));
        result = getIntValue(macFilterEnable, data_root, gwReqMacFilterDataKey.MacFilterEnable_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get MacFilterEnable value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
		if(*macFilterEnable != 0 && *macFilterEnable != 1)
		{
			result = SERVER_STATUS_ERROR;
			DBGPRINT(DEBUG_WARN, "Invalid macFilterEnable value fail, macFilterEnable = %d\n", *macFilterEnable);
			send_synchronous_error_respcode_result(resource, session, token, response, 1003);
			goto finish;
		}

        //set macFilterPolicy value
        macFilterPolicy = (int *)malloc(sizeof(int));
        result = getIntValue(macFilterPolicy, data_root, gwReqMacFilterDataKey.MacFilterPolicy_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get macFilterPolicy value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
		if(*macFilterPolicy != 0 && *macFilterPolicy != 1)
		{
			result = SERVER_STATUS_ERROR;
			DBGPRINT(DEBUG_WARN, "Invalid macFilterPolicy value fail, macFilterPolicy = %d\n", *macFilterPolicy);
			send_synchronous_error_respcode_result(resource, session, token, response, 1003);
			goto finish;
		}

        //set macFilterEntries value
        result = getStringValue(&macFilterEntries, data_root, gwReqMacFilterDataKey.MacFilterEntries_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get macFilterEntries value fail\n");
			macFilterEntries = (char *)malloc(sizeof(char));
            sprintf(macFilterEntries,"%s","");
			DBGPRINT(DEBUG_TRACE,"get macFilterEntries value fail, set macFilterEntries \"\", macFilterEntries=%s\n",macFilterEntries);
			result = SERVER_STATUS_SUCCESS;
            //send_synchronous_error_result(resource, session, token, response);
            //goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        macFilterRes = set_mac_filter(andlink_ctx_mh, macFilterEnable, macFilterPolicy, macFilterEntries, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (macFilterRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeIntPtrItem(macFilterEnable);
    freeIntPtrItem(macFilterPolicy);
    freeStringPtrItem(macFilterEntries);

}

void hnd_post_reboot(coap_context_t  *ctx,
                     struct coap_resource_t *resource,
                     coap_session_t *session,
                     coap_pdu_t *request,
                     str *token,
                     str *query,
                     coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *controlType = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    //excute device reboot result
    int rebootCtlRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"ControlType\":\"Reboot\"}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set controlType value
        result = getStringValue(&controlType, data_root, gwReqDeviceRebtDataKey.ControlType_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "getcontrolType value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        rebootCtlRes = reboot_device(andlink_ctx_mh, controlType, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (rebootCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    // cJSON_Delete(result_root);
    freeStringPtrItem(deviceId);
    freeStringPtrItem(controlType);
}

void hnd_post_led_control(coap_context_t  *ctx,
                          struct coap_resource_t *resource,
                          coap_session_t *session,
                          coap_pdu_t *request,
                          str *token,
                          str *query,
                          coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    int *ledOnOff = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    //excute led control result
    int ledCtlRes;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;
    
    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"LEDOnOff\":1}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        send_synchronous_error_result(resource, session, token, response);
    } else {
        //set macFilterEnable value
        ledOnOff = (int *)malloc(sizeof(int));
        result = getIntValue(ledOnOff, data_root, gwReqLedCtlDataKey.LEDOnOff_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get ledOnOff value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }
		if(*ledOnOff != 0 && *ledOnOff != 1)
		{
			result = SERVER_STATUS_ERROR;
			DBGPRINT(DEBUG_WARN, "Invalid ledOnOff value fail, ledOnOff = %d\n", *ledOnOff);
			send_synchronous_error_respcode_result(resource, session, token, response, 1003);
			goto finish;
		}
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        ledCtlRes = led_control(deviceId, ledOnOff, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (ledCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeIntPtrItem(ledOnOff);
}

void hnd_post_roaming_config(coap_context_t *ctx,
                             struct coap_resource_t *resource,
                             coap_session_t *session,
                             coap_pdu_t *request,
                             str *token,
                             str *query,
                             coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    int *roamingSwitch = NULL;
    int *lowRssi2Point4G = NULL;
    int *lowRssi5G = NULL;
    int *packetLoss = NULL;
    int *retryRatio = NULL;
    int *xIndex = NULL;
    int *detectPeriod = NULL;
    int *RSSISwitchDelta = NULL;
    int *dismissTime = NULL;
    struct gw_rep_cmd_roaming_set roam_conf_info;
    //json data
    cJSON *root = NULL;
    cJSON *data_root;
    //extended roaming part
    cJSON *low_Qos_value_root;

    //excute config result
    int roamingConfigRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    unsigned char buf[256] = {0};
    int respCode = 1;
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];
	char szstr[16] = {0};

    DBGPRINT(DEBUG_INFO, "==>message id = %d, bool enable_roaming  = %d\n", msg_id, enable_roaming );

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"RoamingSwitch\":1,\"LowRSSI2.4G\":-79,\"LowRSSI5G\":-79}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if(!enable_roaming) {
        respCode = INVALID_CMD;
        sprintf((char *)buf, "{\"respCode\":%d}", respCode);
        response->code = COAP_RESPONSE_CODE(205);
        //check encrypt option
        if (isRespEncrypt) {
            DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
            //get encrypt key first
            if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
                encryptKey = andlink_ctx_mh->gwToken;
                get_encrypt_payload(buf, encryptKey, &encryptOut);
                DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
            } else {
                DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
                secretKey = 0;
            }
        }
        coap_add_option(response, COAP_OPTION_CONTENT_TYPE, coap_encode_var_bytes(buf, COAP_MEDIATYPE_TEXT_PLAIN), buf);
        if (isRespEncrypt && secretKey && (NULL != encryptOut)) {
            DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
            if (!coap_add_option(response,
                SECRET_KEY,
                coap_encode_var_bytes(secretKeyBuf, secretKey),
                secretKeyBuf)) {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
            } else {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
            }
            coap_add_data(response, strlen((char *)encryptOut), encryptOut);
        } else {
            coap_add_data(response, strlen((char *)buf), buf);
        }

        if (root) {
            cJSON_Delete(root);
        }
        
        return;
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_value_item fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set roamingSwitch value
        roamingSwitch = (int *)malloc(sizeof(int));
        result = getIntValue(roamingSwitch, data_root, gwReqroamingCtlDataKey.RoamingSwitch_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get roamingSwitch value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

        //set lowRssi2Point4G value
        lowRssi2Point4G = (int *)malloc(sizeof(int));
        result = getIntValue(lowRssi2Point4G, data_root, gwReqroamingCtlDataKey.LowRSSI2Point4G_key);
        if (result == SERVER_STATUS_ERROR) {
			result = getIntValue(lowRssi2Point4G, data_root, gwReqroamingCtlDataKey.LowRSSI24G_key);
			if (result == SERVER_STATUS_ERROR) {
	            DBGPRINT(DEBUG_WARN, "get lowRssi2Point4G value fail,but not necessary parameter, set default value 0\n");
				ucix_get("andlink.andlink.lowrssi24g", szstr, sizeof(szstr));
				*lowRssi2Point4G = atoi(szstr);
			}
        }

        //set lowRssi5G value
        lowRssi5G = (int *)malloc(sizeof(int));
        result = getIntValue(lowRssi5G, data_root, gwReqroamingCtlDataKey.LowRSSI5G_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get lowRssi5G value fail,but not necessary parameter, set default value 0\n");
			ucix_get("andlink.andlink.lowrssi5g", szstr, sizeof(szstr));
			*lowRssi5G = atoi(szstr);
        }
        //extended part
        low_Qos_value_root = cJSON_GetObjectItem(data_root, gwReqroamingCtlDataKey.LowQOS_key);
        if (!low_Qos_value_root) {
            //not necessary parameter, set default value
            DBGPRINT(DEBUG_WARN, "get low_Qos_value_root fail\n");
        } else {
            //set packetLoss value
            packetLoss = (int *)malloc(sizeof(int));
            result = getIntValue(packetLoss, low_Qos_value_root, gwReqroamingCtlQosKey.PacketLoss_key);
            if (result == SERVER_STATUS_ERROR) {
                DBGPRINT(DEBUG_WARN, "get packetLoss value fail,but not necessary parameter, set default value 0\n");
                *packetLoss = 0;
				result = SERVER_STATUS_SUCCESS;
            }

            //set retryRatio value
            retryRatio = (int *)malloc(sizeof(int));
            result = getIntValue(retryRatio, low_Qos_value_root, gwReqroamingCtlQosKey.RetryRatio_key);
            if (result == SERVER_STATUS_ERROR) {
                DBGPRINT(DEBUG_WARN, "get retryRatio value fail,but not necessary parameter, set default value 0\n");
                *retryRatio = 0;
				result = SERVER_STATUS_SUCCESS;
            }

            //set xIndex value
            xIndex = (int *)malloc(sizeof(int));
            result = getIntValue(xIndex, low_Qos_value_root, gwReqroamingCtlQosKey.XIndex_key);
            if (result == SERVER_STATUS_ERROR) {
                DBGPRINT(DEBUG_WARN, "get xIndex value fail,but not necessary parameter, set default value 0\n");
                *xIndex = 0;
				result = SERVER_STATUS_SUCCESS;
            }
        }//end QOS part

        //set detectPeriod value
        detectPeriod = (int *)malloc(sizeof(int));
        result = getIntValue(detectPeriod, data_root, gwReqroamingCtlDataKey.DetectPeriod_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get detectPeriod value fail,but not necessary parameter, set default value 0\n");
            *detectPeriod = 0;
			result = SERVER_STATUS_SUCCESS;
        }

        //set RSSISwitchDelta value
        RSSISwitchDelta = (int *)malloc(sizeof(int));
        result = getIntValue(RSSISwitchDelta, data_root, gwReqroamingCtlDataKey.RSSISwitchDelta_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get RSSISwitchDelta value fail,but not necessary parameter, set default value 0\n");
            *RSSISwitchDelta = 0;
			result = SERVER_STATUS_SUCCESS;
        }

        //set dismissTime value
        dismissTime = (int *)malloc(sizeof(int));
        result = getIntValue(dismissTime, data_root, gwReqroamingCtlDataKey.DismissTime_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get dismissTime value fail,but not necessary parameter, set default value 0\n");
            *dismissTime = 0;
			result = SERVER_STATUS_SUCCESS;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        //int data[9] = {roamingSwitch,lowRssi2Point4G,lowRssi5G,packetLoss,retryRatio,xIndex,detectPeriod,RSSISwitchDelta,dismissTime };
        roam_conf_info.RoamingSwitch = (unsigned char) (*roamingSwitch);
        roam_conf_info.LowRSSI2G = (char) (*lowRssi2Point4G);
        roam_conf_info.LowRSSI5G = (char) (*lowRssi5G);

        if (packetLoss) {
            roam_conf_info.LowQOS.pkt_loss = (unsigned char)(*packetLoss);
        } else {
            roam_conf_info.LowQOS.pkt_loss = 0;
        }
        if (retryRatio) {
            roam_conf_info.LowQOS.retry_ratio = (unsigned char)(*retryRatio);
        } else {
            roam_conf_info.LowQOS.retry_ratio = 0;
        } 
        if (xIndex) {
            roam_conf_info.LowQOS.xindex = (unsigned char)(*xIndex);
        } else {
            roam_conf_info.LowQOS.xindex = 0;
        }

        roam_conf_info.DetectPeriod = (unsigned int) (*detectPeriod);
        roam_conf_info.RSSICheckDelta = (unsigned char) (*RSSISwitchDelta);
        roam_conf_info.DismissTime = (unsigned int) (*dismissTime);

        roamingConfigRes = roaming_config(andlink_ctx_mh, &roam_conf_info, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
        if (roamingConfigRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeIntPtrItem(roamingSwitch);
    freeIntPtrItem(lowRssi2Point4G);
    freeIntPtrItem(lowRssi5G);
    freeIntPtrItem(packetLoss);
    freeIntPtrItem(retryRatio);
    freeIntPtrItem(xIndex);
    freeIntPtrItem(detectPeriod);
    freeIntPtrItem(RSSISwitchDelta);
    freeIntPtrItem(dismissTime);
}

//POST-NON
//extended roaming part
//This function includes two source part: STA RSSI quality inform and STA request roaming action result,
//the action definition based on the eventType parameter
void hnd_post_roaming_inform_data(coap_context_t *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *eventType = NULL;
    int *timeStamp = NULL;
    char *macAddress = NULL;
    char *radio = NULL;
    char *RSSI = NULL;
    int *channel = NULL;
    char *frequencyWidth = NULL;
    int *packetLoss = NULL;
    int *retryRatio = NULL;
    int *xIndex = NULL;
    gw_rep_cmd_roaming_inform infoData;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;
    cJSON *STA_root;
    cJSON *QOS_root;

    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;

    DBGPRINT(DEBUG_TRACE, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"eventType\":\"STA_LOWQUALITY\",\"timestamp\":734354788,\"data\":{\"STA\":{\"MacAddress\":\"01:22:33:44:55:66\",\"Radio\":\"2.4G\",\"RSSI\":\"-60\",\"channel\":1,\"FrequencyWidth\":\"20M\"\
    \"QOS\":{\"PacketLoss\":10,\"RetryRatio\":-1,\"XIndex\":-1}}}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            COAP_RESPONSE_XMIT_EPILOG(cbs, response, COAP_RESPONSE_CODE(205));
            return;
        }
        COAP_RESPONSE_XMIT_EPILOG(cbs, response, COAP_RESPONSE_CODE(205));
    }


    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        goto finish;
    }

    //set eventType value
    result = getStringValue(&eventType, root, deviceRoamInformReqKey.eventType_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get eventType value fail\n");
        goto finish;
    }

    //set timeStamp value
    timeStamp = (int *)malloc(sizeof(int));
    result = getIntValue(timeStamp, root, deviceRoamInformReqKey.timeStamp_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get timeStamp value fail\n");
        goto finish;
    }
    //data
    data_root = cJSON_GetObjectItem(root, deviceRoamInformReqKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_value_item fail\n");
        goto finish;
    } else {
        if (strcmp(eventType, "RoamingDetect") == 0) {
            //for action: STA RSSI quality inform
            //get STA value
            DBGPRINT(DEBUG_TRACE, "==>enter RoamingDetect action \n");
            STA_root = cJSON_GetObjectItem(data_root, deviceRoamInformReqDataKey.sta_key);
            if (!STA_root) {
                result = SERVER_STATUS_ERROR;
                DBGPRINT(DEBUG_WARN, "get STA_root fail\n");
                goto finish;
            } else {
                //set macAddress value
                result = getStringValue(&macAddress, STA_root, deviceRoamInformReqDataKey.macAddress_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get macAddress value fail\n");
                    goto finish;
                }

                //set radio value
                result = getStringValue(&radio, STA_root, deviceRoamInformReqDataKey.radio_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get radio value fail\n");
                    goto finish;
                }

                //set RSSI value
                result = getStringValue(&RSSI, STA_root, deviceRoamInformReqDataKey.RSSI_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get RSSI value fail\n");
                    goto finish;
                }

                //set channel value
                channel = (int *)malloc(sizeof(int));
                result = getIntValue(channel, STA_root, deviceRoamInformReqDataKey.channel_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get channel value fail\n");
                    goto finish;
                }

                //set frequencyWidth value
                result = getStringValue(&frequencyWidth, STA_root, deviceRoamInformReqDataKey.frequencyWidth_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get frequencyWidth value fail\n");
                    goto finish;
                }

                //extended part
                QOS_root = cJSON_GetObjectItem(STA_root, deviceRoamInformReqDataKey.QOS_key);
                if (!QOS_root) {
                    //not necessary parameter, set default value
                    DBGPRINT(DEBUG_WARN, "get QOS_root fail\n");
                } else {
                    //set packetLoss value
                    packetLoss = (int *)malloc(sizeof(int));
                    result = getIntValue(packetLoss, QOS_root, deviceRoamInformReqQosKey.packetLoss_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get packetLoss value fail,but not necessary parameter, set default value 0\n");
                        *packetLoss = 0;
                    }

                    //set retryRatio value
                    retryRatio = (int *)malloc(sizeof(int));
                    result = getIntValue(retryRatio, QOS_root, deviceRoamInformReqQosKey.retryRatio_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get retryRatio value fail,but not necessary parameter, set default value 0\n");
                        *retryRatio = 0;
                    }

                    //set retryRatio value
                    xIndex = (int *)malloc(sizeof(int));
                    result = getIntValue(xIndex, QOS_root, deviceRoamInformReqQosKey.xIndex_key);
                    if (result == SERVER_STATUS_ERROR) {
                        DBGPRINT(DEBUG_WARN, "get xIndex value fail,but not necessary parameter, set default value 0\n");
                        *xIndex = 0;
                    }
                }
            }
        } else if ((strcmp(eventType, "STA_ONLINE") == 0) || (strcmp(eventType, "STA_REFUSED") == 0)) {
            //for action: roaming result inform
            //set macAddress value
            result = getStringValue(&macAddress, data_root, deviceRoamInformReqDataKey.macAddress_key);
            if (result == SERVER_STATUS_ERROR) {
                DBGPRINT(DEBUG_WARN, "get macAddress value fail\n");
                goto finish;
            }
        } else {
            DBGPRINT(DEBUG_WARN, "invalid event type!\n");
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);

        //  get parameter success, call wifi api to excute action
        if (strcmp(eventType, "RoamingDetect") == 0) {
            infoData.eventType = eventType;
            infoData.timestamp = *timeStamp;
            infoData.macAddress = macAddress;
            infoData.radio = radio;
            infoData.RSSI = RSSI;
            infoData.channel = *channel;
            infoData.frequencyWidth = frequencyWidth;
            if (packetLoss) {
                infoData.packetLoss = *packetLoss;
            } else {
                infoData.packetLoss = 0;
            }
            if (retryRatio) {
                infoData.retryRatio = *retryRatio;
            } else {
                infoData.retryRatio = 0;
            }
            if (xIndex) {
                infoData.xIndex = *xIndex;
            } else {
                infoData.xIndex = 0;
            }

            roaming_data_inform(andlink_ctx_mh, &infoData, session, msg_id, reqToken, token->length, (char *)(resource->uri.s));
        } else if ((strcmp(eventType, "STA_ONLINE") == 0) || (strcmp(eventType, "STA_REFUSED") == 0)) {
            infoData.eventType = eventType;
            infoData.timestamp = *timeStamp;
            infoData.macAddress = macAddress;

            roaming_result_inform(andlink_ctx_mh, &infoData, session, msg_id, reqToken, token->length, (char *)(resource->uri.s));
        }
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(eventType);
    freeStringPtrItem(macAddress);
    freeStringPtrItem(radio);
    freeStringPtrItem(RSSI);
    freeStringPtrItem(frequencyWidth);
    freeIntPtrItem(timeStamp);
    freeIntPtrItem(channel);
    freeIntPtrItem(packetLoss);
    freeIntPtrItem(retryRatio);
    freeIntPtrItem(xIndex);
}

//POST-CON
void hnd_post_roaming_request(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *macAddress = NULL;
    char *radio = NULL;
    char *RSSI = NULL;
    int *channel = NULL;
    char *frequencyWidth = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *data_root;

    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;
    gw_rep_cmd_roaming_inform infoData;

    DBGPRINT(DEBUG_TRACE, "==>message id = %d\n", msg_id);
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"MacAddress\":\"01:22:33:44:55:66\",\"Radio\":\"2.4G\",\"RSSI\":\"-60\",\"channel\":1,\"FrequencyWidth\":\"20M\"}}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //data
    data_root = cJSON_GetObjectItem(root, deviceRoamInformReqKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_value_item fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } else {
        //set macAddress value
        result = getStringValue(&macAddress, data_root, deviceRoamInformReqDataKey.macAddress_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get macAddress value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

        //set radio value
        result = getStringValue(&radio, data_root, deviceRoamInformReqDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

        //set RSSI value
        result = getStringValue(&RSSI, data_root, deviceRoamInformReqDataKey.RSSI_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get RSSI value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

        //set channel value
        channel = (int *)malloc(sizeof(int));
        result = getIntValue(channel, data_root, deviceRoamInformReqDataKey.channel_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get channel value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

        //set frequencyWidth value
        result = getStringValue(&frequencyWidth, data_root, deviceRoamInformReqDataKey.frequencyWidth_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get frequencyWidth value fail\n");
            send_synchronous_error_result(resource, session, token, response);
            goto finish;
        }

    }

    if (result == SERVER_STATUS_SUCCESS) {
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);

        infoData.macAddress = macAddress;
        infoData.radio = radio;
        infoData.RSSI = RSSI;
        infoData.channel = *channel;
        infoData.frequencyWidth = frequencyWidth;
        roaming_request(andlink_ctx_mh, &infoData, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespEncrypt);
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(macAddress);
    freeStringPtrItem(radio);
    freeStringPtrItem(RSSI);
    freeStringPtrItem(frequencyWidth);
    freeIntPtrItem(channel);
}

void hnd_get_roaming_config(coap_context_t *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    //json data
    cJSON *config_root = NULL;
    cJSON *data_root;
    cJSON *lowQOS_root;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;
    int getRmConfig = -1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data
        int roamingSwitch = 1;
        int lowRSSI2p4G = -79;
        int lowRSSI5G = -79;
        int packetLoss = 10;
        int retryRatio = 10;
        int xIndex = 300;
        int detectPeriod = 30000;
        int RSSISwitchDelta = 30;
        int DismissTime = 5000;

        config_root = cJSON_CreateObject();
        cJSON_AddStringToObject(config_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //add data part
        data_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.RoamingSwitch_key, roamingSwitch);
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.LowRSSI2Point4G_key, lowRSSI2p4G);
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.LowRSSI5G_key, lowRSSI5G);
        //lowQOS
        lowQOS_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(lowQOS_root, gwReqroamingCtlQosKey.PacketLoss_key, packetLoss);
        cJSON_AddNumberToObject(lowQOS_root, gwReqroamingCtlQosKey.RetryRatio_key, retryRatio);
        cJSON_AddNumberToObject(lowQOS_root, gwReqroamingCtlQosKey.XIndex_key,xIndex);
        cJSON_AddItemToObject(data_root, gwReqroamingCtlDataKey.LowQOS_key, lowQOS_root);

        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.DetectPeriod_key, detectPeriod);
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.RSSISwitchDelta_key, RSSISwitchDelta);
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.DismissTime_key, DismissTime);

        cJSON_AddItemToObject(config_root, gwReqParaCommonKey.data_key, data_root);
        send_data_result(0, NULL, 1, config_root, response);
        if (config_root) {
            cJSON_Delete(config_root);
        }
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        // get value from wifi sdk
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        getRmConfig = get_roaming_config(andlink_ctx_mh, session, msg_id, reqToken, token->length, (char *)(resource->uri.s),isRespNeedEncrypt(request));
        if (getRmConfig == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }
}


void hnd_get_ap_config_info(coap_context_t *ctx,
                            struct coap_resource_t *resource,
                            coap_session_t *session,
                            coap_pdu_t *request,
                            str *token,
                            str *query,
                            coap_pdu_t *response)
{
    //json data
    cJSON *config_root = NULL;
    cJSON *data_root;
    cJSON *radio_root;
    cJSON *radioOne_root;
    cJSON *radioTwo_root;
    cJSON *configuration_root;
    cJSON *configurationOne_root;
    cJSON *configurationTwo_root;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;
    int getInfoRes = -1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data
        char *hardwareVersion = "1.01-e";
        char *softWareVersion = "3.2";
        char *upTime = "650";
        int macFilterEnable = 1;
        int macFilterPolicy = 1;
        char *macFilterEntries = "00:11/android";
        int ledOnOff = 1;
        int roamingSwitch = 1;
		int WorkingMode = 0;
		int FlashSize = ANDLINK_FLASHSIZE;
		int RamSize = ANDLINK_RAMSIZE;
		int CPUOccupancyRate = 20;
		int RamOccupancyRate = 20;
        char *syncCode = "650";

        //radio
        char *radio1 = "2.4G";
        char *radio2 = "5G";
        int Enable = 1;
        char *transmitPower = "100";
        int Channel = 36;

        //configurations
        //radio info as above
        int index = 1;
        //enable as above
        char *ssid = "CMCC-2341";
        char *securityMode = "MIXED-WPAPSK2";
        char *pwd = "xxx";
        int maxAssociateNum = 10;
        int ssidAdvertisementEnabled = 1;

        config_root = cJSON_CreateObject();
        cJSON_AddStringToObject(config_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //add data part
        data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.hardwareVersion_key, hardwareVersion);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.softwareVersion_key, softWareVersion);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.workingMode_key, WorkingMode);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.FlashSize_key, FlashSize);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamSize_key, RamSize);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.CPUOccupancyRate_key, CPUOccupancyRate);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamOccupancyRate_key, RamOccupancyRate);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.upTime_key, upTime);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterEnable_key, macFilterEnable);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterPolicy_key, macFilterPolicy);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.macFilterEntries_key, macFilterEntries);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.LEDOnOff_key, ledOnOff);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingSwitch_key, roamingSwitch);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.syncCode_key, syncCode);

        //radio data part
        radio_root = cJSON_CreateArray();
        //radioOne data part
        radioOne_root = cJSON_CreateObject();
        cJSON_AddStringToObject(radioOne_root, wfRespConfigInfoRadioKey.radio_key, radio1);
        cJSON_AddNumberToObject(radioOne_root, wfRespConfigInfoRadioKey.enable_key, Enable);
        cJSON_AddStringToObject(radioOne_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);
        cJSON_AddNumberToObject(radioOne_root, wfRespConfigInfoRadioKey.channel_key, Channel);
        //radioTwo data part
        radioTwo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(radioTwo_root, wfRespConfigInfoRadioKey.radio_key, radio2);
        cJSON_AddNumberToObject(radioTwo_root, wfRespConfigInfoRadioKey.enable_key, Enable);
        cJSON_AddStringToObject(radioTwo_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);
        cJSON_AddNumberToObject(radioTwo_root, wfRespConfigInfoRadioKey.channel_key, Channel);

        //add radioOne and RadioTwo to radio array
        cJSON_AddItemToArray(radio_root, radioOne_root);
        cJSON_AddItemToArray(radio_root, radioTwo_root);
        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.radios_key, radio_root);

        //configuration data part
        configuration_root = cJSON_CreateArray();
        //configurationOne data part
        configurationOne_root = cJSON_CreateObject();
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.radio_key, radio1);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.index_key, index);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.enable_key, Enable);
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.ssid_key, ssid);
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.securityMode_key, securityMode);
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.pwd_key, pwd);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.maxAssociateNum_key, maxAssociateNum);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.ssidAdvertisementEnabled_key, ssidAdvertisementEnabled);
        //configurationOne data part
        configurationTwo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.radio_key, radio2);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.index_key, index);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.enable_key, Enable);
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.ssid_key, ssid);
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.securityMode_key, securityMode);
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.pwd_key, pwd);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.maxAssociateNum_key, maxAssociateNum);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.ssidAdvertisementEnabled_key, ssidAdvertisementEnabled);

        //add configurationOne and configurationTwo to configurations array
        cJSON_AddItemToArray(configuration_root, configurationOne_root);
        cJSON_AddItemToArray(configuration_root, configurationTwo_root);
        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.configurations_key, configuration_root);

        //add data part to config root
        cJSON_AddItemToObject(config_root, gwReqParaCommonKey.data_key, data_root);
        send_data_result(0, NULL, 1, config_root, response);
        if (config_root) {
            cJSON_Delete(config_root);
        }
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        // get value from wifi sdk
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        getInfoRes = get_ap_config(andlink_ctx_mh, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespNeedEncrypt(request));
        if (getInfoRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }

    }

}

void hnd_get_uplink_status(coap_context_t *ctx,
                           struct coap_resource_t *resource,
                           coap_session_t *session,
                           coap_pdu_t *request,
                           str *token,
                           str *query,
                           coap_pdu_t *response)
{
    //json data
    cJSON *uplink_root = NULL;
    cJSON *data_root;

    //get messge id from this transaction
    int msg_id = request->tid;
    uint8_t *reqToken = NULL;
    int getUplkRes = -1;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    /*if (coap_get_data(request, &len, &databuf)) {
        DBGPRINT(DEBUG_TRACE, "gw reruest data==>data=%s\n", databuf);
    }*/
    if (ANDLINK_DEBUG) {
        char *deviceId = "APID";
        //data
        char *uplinkType = "1.01-e";
        char *macAddress = "01:22:33:44:55:66";
        char *radio = "2.4G";
        char *ssid = "CMCC-2341";
        int channel = 36;
        char *noise = "-90";
        char *SNR = "35";
        char *rssi = "-55";
        char *rxRate = "130";
        char *txRate = "130";
        char *IPAddress = "192.168.1.3";

        uplink_root = cJSON_CreateObject();
        cJSON_AddStringToObject(uplink_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //add data part
        data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, uplinkType);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.macAddress_key, macAddress);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.radio_key, radio);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.ssid_key, ssid);
        cJSON_AddNumberToObject(data_root, wfRespUplkStatusDataKey.channel_key, channel);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.noise_key, noise);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.SNR_key, SNR);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.RSSI_key, rssi);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_key, rxRate);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_key, txRate);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.IPAdress_key, IPAddress);

        //add data part to uplink status root
        cJSON_AddItemToObject(uplink_root, gwReqParaCommonKey.data_key, data_root);
        send_data_result(0, NULL, 1, uplink_root, response);
        if (uplink_root) {
            cJSON_Delete(uplink_root);
        }
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t *)(token->s), token->length);
        getUplkRes = get_uplink_status(andlink_ctx_mh, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespNeedEncrypt(request));

        if (getUplkRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

}

void hnd_get_sta_info(coap_context_t *ctx,
                      struct coap_resource_t *resource,
                      coap_session_t *session,
                      coap_pdu_t *request,
                      str *token,
                      str *query,
                      coap_pdu_t *response)
{

    //json data
    cJSON *staInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    int size = 2;//just for debug mode
    int i = 0;
    int getStaInfoRes = -1;

    //get messge id from this transaction
    int msg_id = request->tid;
    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
    uint8_t *reqToken = NULL;

    if (ANDLINK_DEBUG) {
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data/devices
        char *macAddress = "01:22:33:44:55:66";
        char *vMacAddress = "01:22:33:44:55:66";
        char *upTime = "650";
        char *radio = "2.4G";
        char *ssid = "CMCC-2341";
        char *rssi = "-55";
        char *rxRate = "130";
        char *txRate = "130";

        staInfo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(staInfo_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        devices_root = cJSON_CreateArray();
        //deviceOne data part
        for (i = 0; i < size; i++) {
            device_root = cJSON_CreateObject();
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, macAddress);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, vMacAddress);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, upTime);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, radio);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, ssid);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, rssi);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, rxRate);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, txRate);
            //add device info item to array
            cJSON_AddItemToArray(devices_root, device_root);
        }

        //add array to data root
        cJSON_AddItemToObject(data_root, wfRespStaInfoDataKey.devices_key, devices_root);

        //add data to staInfo_root
        cJSON_AddItemToObject(staInfo_root, gwReqParaCommonKey.data_key, data_root);

        send_data_result(0, NULL, 1, staInfo_root, response);
        if (staInfo_root) {
            cJSON_Delete(staInfo_root);
        }
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        // get value from wifi sdk
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, (uint8_t*)(token->s), token->length);

        getStaInfoRes = get_sta_info(andlink_ctx_mh, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespNeedEncrypt(request));
        if (getStaInfoRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }

    }
}

void hnd_get_wifi_stats(coap_context_t *ctx,
                        struct coap_resource_t *resource,
                        coap_session_t *session,
                        coap_pdu_t *request,
                        str *token,
                        str *query,
                        coap_pdu_t *response)
{

    //json data
    cJSON *wifi_status_root = NULL;
    cJSON *data_root;
    cJSON *status_array_root;
    cJSON *sub_status_root;
    int size = 2;//just for debug mode
    int getStatsInfoRes = -1;

    int i = 0;
    int msg_id = 0;
    uint8_t *reqToken = NULL;

    //get messge id from this transaction
    msg_id = request->tid;
    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data/devices
        char *radio = "2.4G";
        int index = 1;
        char *ssid = "CMCC-2341";
        int totalBytesSent = 2323;
        int totalBytesReceived = 2324;
        int totalPacketsSent = 3468;
        int totalPacketsReceived = 3469;
        int errorSent = 21;
        int errorReceived = 0;
        int discardPacketReceived = 0;
        int discardPacketSent = 0;

        wifi_status_root = cJSON_CreateObject();
        cJSON_AddStringToObject(wifi_status_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        status_array_root = cJSON_CreateArray();
        //deviceOne data part
        for (i = 0; i < size; i++) {
            sub_status_root = cJSON_CreateObject();
            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.radio_key, radio);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.index_key, index);
            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.SSID_key, ssid);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesSent_key, totalBytesSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesReceived_key, totalBytesReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsSent_key, totalPacketsSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsReceived_key, totalPacketsReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errorsSent_key, errorSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errosReceived_key, errorReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsSent_key, discardPacketSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsReceived_key, discardPacketReceived);

            //add device info item to array
            cJSON_AddItemToArray(status_array_root, sub_status_root);
        }

        //add array to data root
        cJSON_AddItemToObject(data_root, wfRespWfStaDataKey.sta_key, status_array_root);

        //add data to staInfo_root
        cJSON_AddItemToObject(wifi_status_root, gwReqParaCommonKey.data_key, data_root);
        send_data_result(0, NULL, 1, wifi_status_root, response);
        if (wifi_status_root) {
            cJSON_Delete(wifi_status_root);
        }
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        // get value from wifi sdk
        reqToken = (uint8_t *)malloc(token->length + 1);
        memset(reqToken, 0, token->length + 1);
        memcpy((uint8_t *)reqToken, ((uint8_t *)token->s), token->length);
        getStatsInfoRes = get_wifi_stats(andlink_ctx_mh, session, msg_id, reqToken, token->length, (char *)(resource->uri.s), isRespNeedEncrypt(request));
        if (getStatsInfoRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            send_synchronous_error_result(resource, session, token, response);
        }
    }

}

void hnd_post_unbind(coap_context_t  *ctx,
                     struct coap_resource_t *resource,
                     coap_session_t *session,
                     coap_pdu_t *request,
                     str *token,
                     str *query,
                     coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *childDeviceId = NULL;

    //json data
    cJSON *root = NULL;

    //excute led control result
    int unbindRes = -1;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //just for test
    int respCode = 1;
    char *respCont = "";

    char *deviceStored = NULL;
    int get_devide_id = -1;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_INFO, "==>\n");

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"childDeviceId\":\"CMCC-30103-F44C70D5E3AA\"}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //  get parameter success, call wifi api to excute action
        unbindRes = 0;
        if (unbindRes == 0) {
            result = SERVER_STATUS_SUCCESS;
        } else {
            result = SERVER_STATUS_FAILURE;
        }
    }

    //clear data in flash
    get_devide_id = get_deviceId(&deviceStored);
    DBGPRINT(DEBUG_TRACE, "deviceStored: %s, deviceId: %s, get_devide_id = %d\n", deviceStored, deviceId, get_devide_id);
    if (get_devide_id == 0) {
        if (strcmp(deviceId, deviceStored) == 0) {
            enQueue(&if3_event_q, EVENT_IF3_UNBIND);
        }

        free(deviceStored);
    }
	uci_clear_andlink();

    //response request result data to gateway
    send_excute_result(respCode, respCont, result, response, isRespEncrypt);

    //enter AP mode, enable SoftAP
#if 0
#ifndef V25_DEV
    if (false == andlink_ctx_mh->is_dhcpserver_enable){
        andlink_ctx_mh->is_dhcpserver_enable=true;
        soft_ap_dhcp_enable(andlink_ctx_mh->wtbl->br_name);
    }
    if (false == andlink_ctx_mh->is_softap_enable) {
        andlink_ctx_mh->is_softap_enable=true;
        softap_steup(andlink_ctx_mh, true);
    }
#endif
#endif

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(childDeviceId);
}

void hnd_post_upgrade_fw_new(coap_context_t  *ctx,
                         struct coap_resource_t *resource,
                         coap_session_t *session,
                         coap_pdu_t *request,
                         str *token,
                         str *query,
                         coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *childDeviceId = NULL;

    //json data
    cJSON *root = NULL;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //just for test
#if 1 //河北移动要求上报0 Received Success
    int respCode = 0;
    char *respCont = "Received Success";
#else
    int respCode = 1;
    char *respCont = "Success";
#endif

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;
	char cmd[1024] = { 0 };
	device_inform_reuest_data_value data;
	device_inform_response_value *out = NULL;

    DBGPRINT(DEBUG_INFO, "==>\n");

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"childDeviceId\":\"CMCC-30103-F44C70D5E3AA\",\"fileMode\":\"DOWN\",\"fileType\":\"FIRM\",\"fileUrl\":\"http://test\",\"downMode\":1}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
#if 0
    //set childDeviceId value
    result = getStringValue(&childDeviceId, root, gwReqUpgradeKey.childDeviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get childDeviceId value fail,but not cecessary\n");
    }
#endif
    //set fileMode value
    result = getStringValue(&(andlink_ctx_mh->fileMode), root, gwReqUpgradeKey.fileMode_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileMode value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }


    //set fileType value
    result = getStringValue(&(andlink_ctx_mh->fileType), root, gwReqUpgradeKey.fileType_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileType value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set fileUrl value
    result = getStringValue(&(andlink_ctx_mh->fileUrl), root, gwReqUpgradeKey.fileUrl_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileUrl value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //downMode
    result = getIntValue(&(andlink_ctx_mh->downMode), root, gwReqUpgradeKey.downMode_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get downMode value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    DBGPRINT(DEBUG_TRACE, "result=%d==>\n",result);

    //接口规范要求，组网终端设备应对此字段进行校验。文件类型错误时，if3参考以辰回复1003。
    if(andlink_ctx_mh->fileType && 0 != strcmp(andlink_ctx_mh->fileType, "FIRM")) {
        result = SERVER_STATUS_FAILURE;
        respCode = 1003;
        respCont = "Invalid value";
        send_excute_result(respCode, respCont, result, response, isRespEncrypt);
    }

    if (result == SERVER_STATUS_SUCCESS) 
	{
		DBGPRINT(DEBUG_TRACE, "==>\n");

		enQueue(&if3_event_q, EVENT_IF3_UPGRADE_FW_NEW);
		send_excute_result(UPGRADE_SUCCESS_CODE, respCont, result, response, isRespEncrypt);
    }

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(childDeviceId);
}

void hnd_post_upgrade_fw(coap_context_t  *ctx,
                         struct coap_resource_t *resource,
                         coap_session_t *session,
                         coap_pdu_t *request,
                         str *token,
                         str *query,
                         coap_pdu_t *response)
{
    //get request parameter
    char *deviceId = NULL;
    char *childDeviceId = NULL;

    //json data
    cJSON *root = NULL;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //just for test
#if 1 //河北移动要求上报0 Received Success
    int respCode = 0;
    char *respCont = "Received Success";
#else
    int respCode = 1;
    char *respCont = "Success";
#endif

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char isRespEncrypt = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"childDeviceId\":\"CMCC-30103-F44C70D5E3AA\",\"fileMode\":\"DOWN\",\"fileType\":\"FIRM\",\"fileUrl\":\"http://test\",\"downMode\":1}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
    //set deviceId value
    result = getStringValue(&deviceId, root, gwReqParaCommonKey.deviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get deviceId value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }
#if 0
    //set childDeviceId value
    result = getStringValue(&childDeviceId, root, gwReqUpgradeKey.childDeviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get childDeviceId value fail,but not cecessary\n");
    }
#endif
    //set fileMode value
    result = getStringValue(&(andlink_ctx_mh->fileMode), root, gwReqUpgradeKey.fileMode_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileMode value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }


    //set fileType value
    result = getStringValue(&(andlink_ctx_mh->fileType), root, gwReqUpgradeKey.fileType_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileType value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set fileUrl value
    result = getStringValue(&(andlink_ctx_mh->fileUrl), root, gwReqUpgradeKey.fileUrl_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileUrl value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //downMode
    result = getIntValue(&(andlink_ctx_mh->downMode), root, gwReqUpgradeKey.downMode_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get downMode value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    } 

    //接口规范要求，组网终端设备应对此字段进行校验。文件类型错误时，if3参考以辰回复1003。
    if(andlink_ctx_mh->fileType && 0 != strcmp(andlink_ctx_mh->fileType, "FIRM")) {
        result = SERVER_STATUS_FAILURE;
        respCode = 1003;
        respCont = "Invalid value";
    }

    if(result == SERVER_STATUS_SUCCESS) {
        enQueue(&if3_event_q, EVENT_IF3_UPGRADE);
    }

    // :response upgrade fail result data to gateway
    result = SERVER_STATUS_FAILURE;
    send_excute_result(respCode, respCont, result, response, isRespEncrypt);

    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(deviceId);
    freeStringPtrItem(childDeviceId);
}

//No response:POST-NON
void hnd_post_qlink_searchack(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    //get request parameter
    char *searchAck = NULL;
    char *andlinkVersion = NULL;

    //json data
    cJSON *root = NULL;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;

    //get gateway ip address
    coap_address_t r_addr;
    int ipaddr_len = 0;
    char gwip[256] = { 0 };

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    char is_encrpty = 0;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"searchAck\":\"ANDLINK-GW\",\"andlinkVersion\":\"V3\"}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
            is_encrpty = 1;
        } else if (decryptRes == NO_NEED_DECRYPT) {
            root = cJSON_Parse(cbs->rx_buf);
            is_encrpty = 0;
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            COAP_RESPONSE_XMIT_EPILOG(cbs, response, COAP_RESPONSE_CODE(205));
            return;
        }
        COAP_RESPONSE_XMIT_EPILOG(cbs, response, COAP_RESPONSE_CODE(205));
    }

    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        goto finish;
    }

    //set searchKey value
    result = getStringValue(&searchAck, root, searchGwAckKey.searchAck_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get searchAck value fail\n");
        goto finish;
    }

    //set andlinkVersion value
    result = getStringValue(&andlinkVersion, root, searchGwAckKey.andlinkVersion_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get andlinkVersion value fail\n");
        goto finish;
    }

    if (result == SERVER_STATUS_SUCCESS) {
        DBGPRINT(DEBUG_TRACE, "get gw response searchgw action result success,searchAck=%s,andlinkVersion=%s\n", searchAck,andlinkVersion);
        // maybe save in nvram
    }

    r_addr = session->remote_addr;
    if (r_addr.addr.sa.sa_family == AF_INET6) {
        sprintf(gwip, "%d.%d.%d.%d", r_addr.addr.sin6.sin6_addr.s6_addr[12],
            r_addr.addr.sin6.sin6_addr.s6_addr[13],
            r_addr.addr.sin6.sin6_addr.s6_addr[14],
            r_addr.addr.sin6.sin6_addr.s6_addr[15]);
    }else {
        struct sockaddr_in sin = r_addr.addr.sin;
        ipaddr_len = strlen((char *)inet_ntoa(sin.sin_addr));
        memcpy((char *)gwip, (char *)inet_ntoa(sin.sin_addr), ipaddr_len);
    }
   

    if(andlink_ctx_mh->gwip.s != NULL && andlink_ctx_mh->gwip.length >= 0) {
        free(andlink_ctx_mh->gwip.s);
        andlink_ctx_mh->gwip.s = NULL;
        andlink_ctx_mh->gwip.length = 0;
    }
    andlink_ctx_mh->gwip.s = (unsigned char *)malloc(strlen(gwip) + 1);
    memset(andlink_ctx_mh->gwip.s, 0, strlen(gwip) + 1);
    strncpy((char *)(andlink_ctx_mh->gwip.s), (char *)gwip, strlen(gwip));
    
    andlink_ctx_mh->gwip.length = strlen(gwip) + 1;

    DBGPRINT(DEBUG_TRACE, "gwip: %s\n", andlink_ctx_mh->gwip.s);

    send_excute_result(1, NULL, 0, response, is_encrpty);
    //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(searchAck);
    freeStringPtrItem(andlinkVersion);
}

void hnd_post_qlink_addgw(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    DBGPRINT(DEBUG_TRACE, "==>\n");
    //get request parameter
    char *gwType = NULL;
    char *gwAddress = NULL;
    char *gwToken = NULL;

    //json data
    cJSON *root = NULL;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;

    //check encrypt info
    int decryptRes = -2;
    char isRespEncrypt = 1;
    unsigned char *decryptOut = NULL;
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];

    //response
    unsigned char buf[256] = {0};
	char SetStr[256] = {0}; 
    gateway_type_t gt = HGW;
    char *ip= NULL, *port = NULL;

    int respCode = 1;
    int  UciRet = 0;

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"gwType\":\"HGW\",\"gwAddress\":\"192.168.1.1:5683\",\"gwToken\":\"ddff\"}";
        root = cJSON_Parse(testStr);
    }
    else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);

        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
    }

    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set gwType value
    result = getStringValue(&gwType, root, wfRespQgwKey.gwType_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get gwType value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    if(strcmp(gwType, "HGW") == 0) {
        gt = HGW;
    } else if(strcmp(gwType, "CGW") == 0) {
        gt = CGW;
    } else {
        DBGPRINT(DEBUG_WARN, "gwtype = %s, error!\n", gwType);
        respCode = ILLEGAL_PARAM;
        goto finish;
    }
    DBGPRINT(DEBUG_INFO, "gwtype = %d\n", gt);

    //set gwAddress value
    result = getStringValue(&gwAddress, root, wfRespQgwKey.gwAddress_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get gwAddress value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set gwToken value
    result = getStringValue(&gwToken, root, wfRespQgwKey.gwToken_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get gwToken value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    if (result == SERVER_STATUS_SUCCESS) {
        //get parameter success
        DBGPRINT(DEBUG_TRACE, "get parameter: gwType=%s,gwAddress=%s,gwToken=%s\n", gwType, gwAddress, gwToken);
    }

    //store to flash
    parsing_ip_port(gwAddress, &ip, &port);
    if(gt == HGW) {
				
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.gwToken=%s", gwToken);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");
			ucix_revert("andlink");
			goto finish;
		}
		ucix_commit("andlink", false);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink set wireless apcli error\n");

			ucix_revert("andlink");			
			goto finish;
		}		

        if(ip != NULL && strlen(ip) > 0)
            set_gwip(ip, false);
        if(port != NULL && strlen(port) > 0)
            set_gwport(port, false);
    } else {
        set_cgw_gwToken(gwToken, false);
        if(ip != NULL && strlen(ip) > 0)
            set_cgwip(ip, false);
        if(port != NULL && strlen(port) > 0)
            set_cgwport(port, false);
    }
 //   commit_setting();

    if(ip != NULL) {
        free(ip);
        ip = NULL;
    }
    if(port != NULL) {
        free(port);
        port = NULL;
    }

    //free memory
finish:
    //send response to gw or APP
    sprintf((char *)buf, "{\"result\":%d}", respCode);
        response->code = COAP_RESPONSE_CODE(205);
        //check encrypt option
        if (isRespEncrypt) {
            DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
            //get encrypt key first
            if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
                encryptKey = andlink_ctx_mh->gwToken;
                get_encrypt_payload(buf, encryptKey, &encryptOut);
                DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
            } else {
                DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
                secretKey = 0;
            }
        }
        coap_add_option(response, COAP_OPTION_CONTENT_TYPE, coap_encode_var_bytes(buf, COAP_MEDIATYPE_TEXT_PLAIN), buf);
        if (isRespEncrypt && secretKey && (NULL != encryptOut)) {
            DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
            if (!coap_add_option(response,
                SECRET_KEY,
                coap_encode_var_bytes(secretKeyBuf, secretKey),
                secretKeyBuf)) {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
            } else {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
            }
            coap_add_data(response, strlen((char *)encryptOut), encryptOut);
        } else {
            coap_add_data(response, strlen((char *)buf), buf);
        }

    if (root) {
        cJSON_Delete(root);
    }
    freeStringPtrItem(gwType);
    freeStringPtrItem(gwAddress);
    freeStringPtrItem(gwToken);
}

void hnd_get_qlink_querygw(coap_context_t *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{

    //json data
    cJSON *gw_root = NULL;
    cJSON *gwListArray;
    cJSON *gwList_item_root;
    int size = 2;//just for debug mode
    int i = 0;
    int msg_id = 0;

    char *rsp = NULL;
    char *gwAddress = NULL;
    char *gwToken = NULL;
    char *gwPort = NULL;
    char full_gw_path[256] = {0};
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];
    char isRespEncrypt = isRespNeedEncrypt(request);

    //get messge id from this transaction
    msg_id = request->tid;
    DBGPRINT(DEBUG_TRACE, "==>message id = %d\n", msg_id);

    if (ANDLINK_DEBUG) {
        char *gwType_debug = "HGW";
        char *gwAddress_debug = "AABBCCDDEEFF:111";
        char *gwToken_debug = "token-gw";

        gw_root = cJSON_CreateObject();

        //create devices array
        gwListArray = cJSON_CreateArray();
        //deviceOne data part
        for (i = 0; i < size; i++) {
            gwList_item_root = cJSON_CreateObject();
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwType_key, gwType_debug);
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwAddress_key, gwAddress_debug);
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwToken_key, gwToken_debug);

            //add gwlist item to array
            cJSON_AddItemToArray(gwListArray, gwList_item_root);
        }

        //add array to root
        cJSON_AddItemToObject(gw_root, wfRespQgwKey.gwList_key, gwListArray);

        send_data_result(0, NULL, 1, gw_root, response);
        if (gw_root) {
            cJSON_Delete(gw_root);
        }
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        gw_root = cJSON_CreateObject();

        //create devices array
        gwListArray = cJSON_CreateArray();
        if(get_gwip(&gwAddress) == 0 && get_gwToken(&gwToken) == 0){
            gwList_item_root = cJSON_CreateObject();
            sprintf(full_gw_path, "%s:%d", gwAddress, PORT);
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwType_key, "HGW");
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwAddress_key, full_gw_path);
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwToken_key, gwToken);

            //add gwlist item to array
            cJSON_AddItemToArray(gwListArray, gwList_item_root);

            if(gwAddress != NULL) {
                free(gwAddress);
                gwAddress = NULL;
            }

            if(gwToken != NULL) {
                free(gwToken);
                gwToken = NULL;
            }
            
            memset(full_gw_path, 256, 0);
        }
        if(get_cgwip(&gwAddress) == 0 && get_cgw_gwToken(&gwToken)== 0) {
            gwList_item_root = cJSON_CreateObject();
            if(get_cgwport(&gwPort) == 0)
                sprintf(full_gw_path, "%s:%s", gwAddress, gwPort);
            else
                sprintf(full_gw_path, "%s:%d", gwAddress, PORT);
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwType_key, "CGW");
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwAddress_key, full_gw_path);
            cJSON_AddStringToObject(gwList_item_root, wfRespQgwKey.gwToken_key, gwToken);

            //add gwlist item to array
            cJSON_AddItemToArray(gwListArray, gwList_item_root);
            
            if(gwAddress != NULL) {
                free(gwAddress);
                gwAddress = NULL;
            }

            if(gwToken != NULL) {
                free(gwToken);
                gwToken = NULL;
            }
            
            if(gwPort != NULL) {
                free(gwPort);
                gwPort = NULL;
            }
            memset(full_gw_path, 256, 0);
        }
        
        //add array to root
        cJSON_AddItemToObject(gw_root, wfRespQgwKey.gwList_key, gwListArray);
        rsp = cJSON_Print(gw_root);
        //check encrypt option
        if (isRespEncrypt) {
            DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
            //get encrypt key first
            if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
                encryptKey = andlink_ctx_mh->gwToken;
                get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
                DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
            } else {
                DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
                secretKey = 0;
            }
        }
        if (isRespEncrypt && secretKey && (NULL != encryptOut)) {
            DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
            if (!coap_add_option(response,
                SECRET_KEY,
                coap_encode_var_bytes(secretKeyBuf, secretKey),
                secretKeyBuf)) {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
            } else {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
            }
            coap_response_xmit_tx_data(session, token->length, (unsigned char *)token->s, (char *)(resource->uri.s), response, encryptOut, strlen((char *)encryptOut), COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
        } else {
            DBGPRINT(DEBUG_TRACE, "send data =%s\n", rsp);
            coap_response_xmit_tx_data(session, token->length, (unsigned char *)token->s, (char *)(resource->uri.s), response, rsp, strlen(rsp), COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
        }
        //send_data_result(0, NULL, 1, gw_root, response);
        if (gw_root) {
            cJSON_Delete(gw_root);
        }
    }

}


void hnd_post_qlink_search_device(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response)
{
    //get request parameter
    char *searchKey = NULL;
    char *andlinkVersion = NULL;

    //json data
    cJSON *root = NULL;
    cJSON *result_root = NULL;

    //set parse action result
    int result = SERVER_STATUS_SUCCESS;

    //get messge id from this transaction
    int msg_id = request->tid;
    //uint8_t *reqToken = NULL;
    char *rsp = NULL;

    //check encrypt info
    int decryptRes = -2;
    unsigned char *decryptOut;
    const char *searchAckValue= "ANDLINK-DEVICE";
    const char *andlinkVersionValue = "V3";
    char isRespEncrypt = 1;
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];

    DBGPRINT(DEBUG_INFO, "==>message id = %d\n", msg_id);
	//return;
	DBGPRINT(DEBUG_INFO, "==>if3_isonline=%d\n",if3_isonline);
	if(if3_isonline)
	{
		DBGPRINT(DEBUG_INFO, "==>If3 is online, ignore ANDLINK-APP search\n");
		return;
	}
    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"searchKey\":\"ANDLINK-APP\",\"andlinkVersion\":\"V3\"}";
        root = cJSON_Parse(testStr);
    } else {
        COAP_RESPONSE_XMIT_PROLOG(cbs, ctx, request, response, session, (char *)(resource->uri.s));
        DBGPRINT(DEBUG_TRACE, "Total received size = %d,cbs->rx_buf=%s\n", cbs->rx_size, cbs->rx_buf);
        //check the secretKey option to get encrypted info
        decryptRes = getDescryptInfo(request, (unsigned char *)(cbs->rx_buf), &decryptOut);
        if (decryptRes == DECRYPT_SUCCESS) {
            root = cJSON_Parse((char *)decryptOut);
        } else if (decryptRes == NO_NEED_DECRYPT) {
            isRespEncrypt = 0;
            root = cJSON_Parse(cbs->rx_buf);
        } else {
            DBGPRINT(DEBUG_WARN, "decrypt fail,return...\n");
            send_synchronous_error_result(resource, session, token, response);
            return;
        }
}

    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set searchKey value
    result = getStringValue(&searchKey, root, searchDevKey.searchKey_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get searchKey value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //set andlinkVersion value
    result = getStringValue(&andlinkVersion, root, searchDevKey.andlinkVersion_key);
    if (result != SERVER_STATUS_SUCCESS) {
        DBGPRINT(DEBUG_WARN, "get andlinkVersion value fail\n");
        send_synchronous_error_result(resource, session, token, response);
        goto finish;
    }

    //get parameter success, call wifi api to excute action
    DBGPRINT(DEBUG_TRACE, "get parameter: searchKey=%s,andlinkVersion=%s\n", searchKey, andlinkVersion);

    if(device_registered() == false) {
        //send response and return
        result_root = cJSON_CreateObject();
        cJSON_AddStringToObject(result_root, wfRespSchDevKey.searchAck_key, searchAckValue);
        cJSON_AddStringToObject(result_root, wfRespSchDevKey.andlinkVersion_key, andlinkVersionValue);
        cJSON_AddStringToObject(result_root, wfRespSchDevKey.deviceType_key, andlink_ctx_mh->deviceType);
        rsp = cJSON_Print(result_root);

        //check if the response data need to be encrypted
        if (isRespEncrypt) {
            DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
            //get encrypt key first
            if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
                encryptKey = andlink_ctx_mh->gwToken;
                get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
                DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
            } else {
                DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
                secretKey = 0;
            }
        }

        if (isRespEncrypt && secretKey && (NULL != encryptOut )) {
            DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
            if (!coap_add_option(response,
                SECRET_KEY,
                coap_encode_var_bytes(secretKeyBuf, secretKey),
                secretKeyBuf)) {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
            } else {
                DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
            }
            DBGPRINT(DEBUG_TRACE, "Send Response: %s!\n", rsp);
            coap_response_xmit_tx_data(session, token->length, (unsigned char *)token->s, (char *)(resource->uri.s), response, encryptOut, strlen((char *)encryptOut), COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
        } else {
            DBGPRINT(DEBUG_TRACE, "Send Response: %s!\n", rsp);
            coap_response_xmit_tx_data(session, token->length, (unsigned char *)token->s, (char *)(resource->uri.s), response, rsp, strlen(rsp), COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
        }
    }

   //free memory
finish:
    if (root) {
        cJSON_Delete(root);
    }
    if (result_root) {
        cJSON_Delete(result_root);
    }
    freeStringPtrItem(searchKey);
    freeStringPtrItem(andlinkVersion);
    freeStringPtrItem(rsp);
}


#if 0
void hnd_post_inform_data(coap_context_t *ctx,
                             struct coap_resource_t *resource,
                             coap_session_t *session,
                             coap_pdu_t *request,
                             str *token,
                             str *query,
                             coap_pdu_t *response)
{
    coap_address_t r_addr;
    struct sockaddr_in sin;
    int ipaddr_len = 0;
    char ip[256] = { 0 };
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    r_addr = session->remote_addr;
    sin = r_addr.addr.sin;
    ipaddr_len =  strlen((char *)inet_ntoa(sin.sin_addr));
    memset(ip, 0, 256);
    memcpy((char *)ip, (char *)inet_ntoa(sin.sin_addr), ipaddr_len);
    printf("ip: %s\n", ip);
}
#endif


int handle_init(andlink_context *al_ctx)
{
    andlink_ctx_mh = al_ctx;
    coap_server_init(al_ctx->ctx, hnd, sizeof(hnd) / sizeof(request_handler));

    return 0;
}
