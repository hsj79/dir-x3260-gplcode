#include "coap_client.h"
#include "device_control.h"
#include "device_info.h"
#include "message_handle.h"

#include <coap/net.h>
#include <coap/pdu.h>
#include <coap/block.h>
#include <coap/mem.h>
#include <coap/address.h>
#include <coap_list.h>

#include <cJSON.h>
#include <data.h>
#include <sys/socket.h>
#include <netdb.h>
#include <utils.h>
#include <constants.h>

#include <unistd.h>
#include <wifi.h>

#define ANDLINK_DEBUG 0
#define ENCRYPT_DEBUG 0

#define TOKEN_LEN 8

//江苏移动落地测试中，要求如果长时间收不到if3心跳包回复就要走if6上线
#define IF3_HEARTBEAT_WAIT_RSP
unsigned int g_if3_heartbeat_rsp_fail_count = 0;

str payload = { 0, NULL };
//int responseRes = -3;
unsigned char msgtype = COAP_MESSAGE_CON; /* usually, requests are sent confirmable */

extern andlink_context *andlink_ctx_mh;

extern int gateway_version;

//static char IV[16] = {0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30};

typedef struct{
    const char *key;
    const char *value;
}gw_search_payload;

#ifdef TW_SET_UCICFG
//兼容不同版本的网关和模拟网关，不检查网关版本
gw_search_payload gw_search_rsp[] = { {"searchAck", "ANDLINK-GW"} };
#else
gw_search_payload gw_search_rsp[] = { {"searchAck", "ANDLINK-GW"}, {"andlinkVersion", "V3"} };
#endif
gw_search_payload gw_search_req[] = { {"searchKey", "ANDLINK-DEVICE"}, {"andlinkVersion", "V3"} };

//for device register const definition
const device_register_request_key deviceRegReqKey =
{ "deviceMac","deviceType","productToken","timestamp" };

const device_register_response_key deviceRegRespKey =
{ "gwToken","deviceId","deviceToken","andlinkToken","respCode","respCont" };

//for device online const definition
const device_online_request_key deviceOnlineReqKey =
{ "", "", "deviceId","deviceMac","deviceType","firmwareVersion","softwareVersion","PPPOEuser","WorkingMode","ipAddress","timestamp","XData" };
const device_online_request_xdata_key deviceOnlineXdataKey =
{ "deviceVendor","deviceModel","deviceMac","deviceSn","FlashSize","RamSize","apUplinkType","radio5","SyncCode" };
const device_online_response_key deviceOnlineRespKey =
{ "timestamp","heartBeatTime","encrypt","respCode","respCont" };

//for device heartbeat const definition
device_hearbeat_request_key deviceHeartBeatReqKey = { "deviceId" };
device_hearbeat_response_key deviceHeartBeatRespKey = { "respCode" };

//for device inform const definition
device_inform_request_key deviceInformReqKey = { "deviceId","eventType","timestamp","data" };
device_inform_request_data_key deviceInformReqDataKey = {"respCode","respCont"};
device_inform_response_key deviceInformRespKey = { "respCode","respCont" };

//for device broadcast roaming inform const definition
device_roaming_inform_request_key deviceRoamInformReqKey = { "deviceId","eventType","timestamp","data" };
device_roaming_inform_request_data_key deviceRoamInformReqDataKey =
{ "STA","MacAddress","Radio","RSSI","Channel","FrequencyWidth","LowQOS" };
device_roaming_inform_request_QOS_key deviceRoamInformReqQosKey =
{ "PacketLoss","RetryRatio","XIndex" };

//device broadcast regist result from cloud
device_broadcast_regist_key deviceBroadcastRegKey = { "respCode","respCont", "deviceId","deviceType"};

//device broadcast qlink success result
device_broadcast_qlink_success_key deviceBroadcastQlkSsKey = { "deviceMac","deviceType" };

//qlink cgw 
device_broadcast_qlink_cgw_key deviceBroadcastQlkCgwKey = { "deviceType","productToken" };
qlink_cgw_response_key QlkCgwRespKey = { "cgwAddress","respCode","respCont" };

//typedef unsigned char method_t;

/* reading is done when this flag is set */
//extern int ready;
extern int coap_response_data_get(size_t token_length, uint8_t *token, char **ret);
extern int checkTokenExisted(size_t token_length, uint8_t *token);

extern char gwip[256];

unsigned int wait_seconds = 90;        /* default timeout in seconds */
unsigned int wait_ms = 0;
int wait_ms_reset = 0;
//extern char *rsp_buffer;
extern int pingResult;

static int
resolve_address(const str *server, struct sockaddr *dst)
{
    struct addrinfo *res, *ainfo;
    struct addrinfo hints;
    static char addrstr[256];
    int error, len = -1;

    memset(addrstr, 0, sizeof(addrstr));
    if (server->length) {
        memcpy(addrstr, server->s, server->length);
    } else {
        memcpy(addrstr, "localhost", 9);
    }

    memset((char *)&hints, 0, sizeof(hints));
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_family = AF_UNSPEC;

    error = getaddrinfo(addrstr, NULL, &hints, &res);

    if (error != 0) {
        DBGPRINT(DEBUG_ERROR, "getaddrinfo: %s\n", gai_strerror(error));
        return error;
    }

    for (ainfo = res; ainfo != NULL; ainfo = ainfo->ai_next) {
        switch (ainfo->ai_family) {
            case AF_INET6:
            case AF_INET:
                len = ainfo->ai_addrlen;
                memcpy(dst, ainfo->ai_addr, len);
                goto finish;
            default:
                ;
        }
    }

finish:
    freeaddrinfo(res);
    return len;
}

static coap_session_t *
get_session(
    coap_context_t *ctx,
    const char *local_addr,
    const char *local_port,
    coap_proto_t proto,
    coap_address_t *dst,
    const char *identity,
    const uint8_t *key,
    unsigned key_len
)
{
    coap_session_t *session = NULL;

    if (local_addr) {
        struct addrinfo hints;
        struct addrinfo *result = NULL, *rp;

        DBGPRINT(DEBUG_TRACE, "local ip: %s, local port: %s\n", local_addr, local_port);

        memset(&hints, 0, sizeof(struct addrinfo));
        hints.ai_family = AF_UNSPEC;    /* Allow IPv4 or IPv6 */
        hints.ai_socktype = COAP_PROTO_RELIABLE(proto) ? SOCK_STREAM : SOCK_DGRAM; /* Coap uses UDP */
        hints.ai_flags = AI_PASSIVE | AI_NUMERICHOST | AI_NUMERICSERV | AI_ALL;

        getaddrinfo(local_addr, local_port, &hints, &result);
        
        /* iterate through results until success */
        for (rp = result; rp != NULL; rp = rp->ai_next) {
            coap_address_t bind_addr;
            if (rp->ai_addrlen <= sizeof(bind_addr.addr)) {
                coap_address_init(&bind_addr);
                bind_addr.size = rp->ai_addrlen;
                memcpy(&bind_addr.addr, rp->ai_addr, rp->ai_addrlen);
                if (identity && key && (proto == COAP_PROTO_DTLS || proto == COAP_PROTO_TLS)) {
                    session = coap_new_client_session_psk(ctx, &bind_addr, dst, proto, identity, key, key_len);
                } else {
                    session = coap_new_client_session(ctx, &bind_addr, dst, proto);
                }
                if (session) {
                    break;
                }
            }
        }
        freeaddrinfo(result);
    } else {
        if (identity && key && (proto == COAP_PROTO_DTLS || proto == COAP_PROTO_TLS)) {
            session = coap_new_client_session_psk(ctx, NULL, dst, proto, identity, key, key_len);
        } else {
            session = coap_new_client_session(ctx, NULL, dst, proto);
        }
    }
    return session;
}

void free_session(coap_session_t *session) {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    coap_session_free(session);
}

coap_session_t* create_session(andlink_context *al_ctx, gateway_type_t gw_type){
    coap_address_t dest;
    int res;
    str server;
    coap_session_t *session;
    int port = PORT;
    char port_str[10] = {0};

    DBGPRINT(DEBUG_TRACE, "==>gw_type = %d\n", gw_type);

    if(gw_type == HGW) {
        if(al_ctx->gwip.s != NULL)
            server.s = al_ctx->gwip.s;
        else 
            return NULL;
        port = PORT;
    }
    else if(gw_type == CGW)
    {
        if(al_ctx->cgw_ipaddr != NULL)
            server.s = (unsigned char *)al_ctx->cgw_ipaddr;
        else
            return NULL;
        if(al_ctx->cgw_port != NULL)
            port = atoi(al_ctx->cgw_port);
        else
            port = PORT;
        } else {
        DBGPRINT(DEBUG_WARN, "input gateway types: %d, error!\n", gw_type);
        return NULL;
    }

    server.length = strlen((char*)server.s);

    res = resolve_address(&server, &dest.addr.sa);
    dest.size = res;
    dest.addr.sin.sin_port = htons(PORT);
    dest.enable_broadcast = 0;

    sprintf(port_str, "%d", port);

    session = get_session(al_ctx->ctx, al_ctx->localIPAddr, port_str, 1, &dest, 0, 0, 0);
    if(session == NULL)
        DBGPRINT(DEBUG_WARN, "get session fail\n");

    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return session;
}



static int
order_opts(void *a, void *b)
{
    coap_option *o1, *o2;

    if (!a || !b) {
        return a < b ? -1 : 1;
    }

    o1 = (coap_option *)(((coap_list_t *)a)->data);
    o2 = (coap_option *)(((coap_list_t *)b)->data);

    return (COAP_OPTION_KEY(*o1) < COAP_OPTION_KEY(*o2))
           ? -1
           : (COAP_OPTION_KEY(*o1) != COAP_OPTION_KEY(*o2));
}


static coap_list_t *
new_option_node(uint16_t key, size_t length, unsigned char *data)
{
    coap_list_t *node;

    node = coap_malloc(sizeof(coap_list_t) + sizeof(coap_option) + length);
    memset(node, 0, sizeof(coap_list_t) + sizeof(coap_option) + length);

    if (node) {
        coap_option *option;
        option = (coap_option *)(node->data);
        COAP_OPTION_KEY(*option) = key;
        COAP_OPTION_LENGTH(*option) = length;
        memcpy(COAP_OPTION_DATA(*option), data, length);
    } else {
        //coap_log(LOG_DEBUG, "new_option_node: malloc\n");
    }
    return node;
}

//static unsigned char _token_data[TOKEN_LEN+1];
int flags = 0;
#define FLAGS_BLOCK 0x01
coap_block_t block = { .num = 0, .m = 0, .szx = 6 };

static coap_pdu_t *
coap_new_request(coap_context_t *ctx,
                 coap_session_t *session,
                 method_t m,
                 coap_list_t **options,
                 unsigned char *data,
                 size_t length)
{
    coap_pdu_t *pdu;
    coap_list_t *opt;
    (void)ctx;

    //str the_token = { 0, _token_data };
    unsigned char token_data[TOKEN_LEN + 1] = {0};

	DBGPRINT(DEBUG_TRACE, "==>\n");
	//DBGPRINT(DEBUG_TRACE, "*options=%d\n", *options);
    if (!(pdu = coap_new_pdu(session))) {
        return NULL;
    }
    pdu->type = msgtype;
    pdu->tid = coap_new_message_id(session);
    pdu->code = m;

    //get random token string
    if (0 == genRandomString((char *)token_data, TOKEN_LEN)) {
        pdu->token_length = TOKEN_LEN;
        if (!coap_add_token(pdu, TOKEN_LEN, token_data)) {
            DBGPRINT(DEBUG_WARN,"cannot add token to request\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add token to request=%s\n",token_data);
        }
    }

  if (options) {
    /* sort options for delta encoding */
	//DBGPRINT(DEBUG_TRACE, "options is not null\n");
	//DBGPRINT(DEBUG_TRACE, "*options=%d\n", *options);
    LL_SORT((*options), order_opts);
	
    LL_FOREACH((*options), opt) {
      coap_option *o = (coap_option *)(opt->data);
	  //COAP_OPTION_LENGTH(*o)
	  DBGPRINT(DEBUG_TRACE, "o.key=%d, o.lenght = %d\n", COAP_OPTION_KEY(*o), COAP_OPTION_LENGTH(*o));
	  if(0xffff==COAP_OPTION_KEY(*o))
	  	continue;
      coap_add_option(pdu,
                      COAP_OPTION_KEY(*o),
                      COAP_OPTION_LENGTH(*o),
                      COAP_OPTION_DATA(*o));
    }
  }

    if (length) {
        if ((flags & FLAGS_BLOCK) == 0) {
            coap_add_data(pdu, length, data);
        } else {
            coap_add_block(pdu, length, data, block.num, block.szx);
        }
    }
	DBGPRINT(DEBUG_TRACE, "<==\n");
    return pdu;
}



cJSON *get_json_payload(const device_item *table, int length)
{
    int i;
    cJSON *root = cJSON_CreateObject();

    for (i = 0; i < length; i++) {

        cJSON_AddStringToObject(root, table[i].key, table[i].value);
    }

    return root;
}

void free_resp_buffer(void *data)
{
    //free memory
    if (NULL != data) {
        DBGPRINT(DEBUG_INFO, "free rsp_buffer...\n");
        free(data);
        data = NULL;
    }
}

int getSize(char *data)
{
    int a, b, size;
    a = strlen(data);
    b = sizeof(data);
    size = a > b ? a : b;
    return size;
}

void setRespStringValue(char **target, char *source)
{
    //respItem = (char *)malloc(getSize(data));
    *target = (char *)malloc(strlen(source)+1);
    memset(*target, 0, strlen(source)+1);
    memcpy(*target, source, strlen(source));
}

int get_register_result(char *data, device_register_response_value **ret)
{
    //json data item
    cJSON *root = NULL;
    cJSON *gwToken_value_item;
    cJSON *deviceId_value_item;
    cJSON *deviceToken_value_item;
    cJSON *andlinkToken_value_item;
    cJSON *respCode_value_item;
    cJSON *respCont_value_item;
    int responseRes = -1;

    if (NULL == data) {
        DBGPRINT(DEBUG_WARN, "data is null return\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    DBGPRINT(DEBUG_TRACE, "data content=%s\n", data);

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    responseRes = CLIENT_STATUS_SUCCESS;
    *ret = (device_register_response_value *)malloc(sizeof(device_register_response_value));
    //handle success response content
    gwToken_value_item = cJSON_GetObjectItem(root, deviceRegRespKey.gwToken_key);
    if (!gwToken_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get gwToken_value_item fail\n");
    } else if (NULL != gwToken_value_item->valuestring){
        DBGPRINT(DEBUG_TRACE, "gwtoken: %s\n", gwToken_value_item->valuestring);
        (*ret)->gwToken_value = (char *)malloc(strlen(gwToken_value_item->valuestring) + 1);
        memset((*ret)->gwToken_value, 0, strlen(gwToken_value_item->valuestring) + 1);
        memcpy((*ret)->gwToken_value, gwToken_value_item->valuestring, strlen(gwToken_value_item->valuestring));
    } else {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "gwToken_value_item string value is null\n");
    }
    deviceId_value_item = cJSON_GetObjectItem(root, deviceRegRespKey.deviceId_key);
    if (!deviceId_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get deviceId_value_item fail\n");
    } else if (NULL != deviceId_value_item->valuestring) {
        setRespStringValue(&((*ret)->deviceId_value), deviceId_value_item->valuestring);
    } else {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "deviceId_value_item string value is null\n");
    }
    deviceToken_value_item = cJSON_GetObjectItem(root, deviceRegRespKey.deviceToken_key);
    if (!deviceToken_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get deviceToken_value_item fail\n");
    } else if (NULL != deviceToken_value_item->valuestring) {
        setRespStringValue(&((*ret)->deviceToken_value), deviceToken_value_item->valuestring);
    } else {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "deviceToken_value_item string value is null\n");
    }
    andlinkToken_value_item = cJSON_GetObjectItem(root, deviceRegRespKey.andlinkToken_key);
    if (!andlinkToken_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get andlinkToken_value_item fail\n");
    } else if (NULL != andlinkToken_value_item->valuestring) {
        setRespStringValue(&((*ret)->andlinkToken_value), andlinkToken_value_item->valuestring);
    } else {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "andlinkToken_value_item string value is null\n");
    }

    //handle failure response content
    if (responseRes == CLIENT_STATUS_FAILURE) {
        respCode_value_item = cJSON_GetObjectItem(root, deviceRegRespKey.respCode_key);
        if (!respCode_value_item) {
            responseRes = CLIENT_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
        } else {
            (*ret)->respCode_value = respCode_value_item->valueint;
            DBGPRINT(DEBUG_TRACE, "respCode_value_item value=%d\n", respCode_value_item->valueint);
        }

        respCont_value_item = cJSON_GetObjectItem(root, deviceRegRespKey.respCont_key);
        if (!respCont_value_item) {
            responseRes = CLIENT_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get respCont_value_item fail\n");
        } else if (NULL != respCont_value_item->valuestring) {
            setRespStringValue(&((*ret)->respCont_value), respCont_value_item->valuestring);
        } else {
            responseRes = CLIENT_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "respCont_value_item string value is null\n");
        }
    }

    //free memory
    if (root) {
        cJSON_Delete(root);
    }
    return responseRes;
}

int get_online_result(char *data, device_online_response_value **resp)
{
    //device_online_response_value *onlineRspValue;
    //json data
    cJSON *timestamp_value_item;
    cJSON *heartBeatTime_value_item;
    cJSON *encrypt_value_item;
    cJSON *online_respCode_value_item;
    cJSON *respCont_value_item;
    int responseRes = -1;

    if (NULL == data) {
        DBGPRINT(DEBUG_WARN, "data is null return\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    DBGPRINT(DEBUG_TRACE, "data content=%s\n", data);

    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    responseRes = CLIENT_STATUS_SUCCESS;
    *resp = (device_online_response_value *)malloc(sizeof(device_online_response_value));
    memset(*resp, 0, sizeof(device_online_response_value));
    
    //handle success response content
    timestamp_value_item = cJSON_GetObjectItem(root, deviceOnlineRespKey.timestamp_key);
    if (!timestamp_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get timestamp_value_item fail\n");
    } else {
        (*resp)->timestamp_value = timestamp_value_item->valueint;
        DBGPRINT(DEBUG_INFO, "timestamp_value_item value= %d\n", timestamp_value_item->valueint);
    }
    heartBeatTime_value_item = cJSON_GetObjectItem(root, deviceOnlineRespKey.heartBeatTime_key);
    if (!heartBeatTime_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get heartBeatTime_value_item fail\n");
    } else {
        (*resp)->heartBeatTime_value = heartBeatTime_value_item->valueint;
        DBGPRINT(DEBUG_INFO, "heartBeatTime_value_item value= %d\n", heartBeatTime_value_item->valueint);
    }
    encrypt_value_item = cJSON_GetObjectItem(root, deviceOnlineRespKey.encrypt_key);
    if (!encrypt_value_item) {
        responseRes = CLIENT_STATUS_FAILURE;
        DBGPRINT(DEBUG_WARN, "get encrypt_value_item fail\n");
    } else {
        (*resp)->encrypt_value = encrypt_value_item->valueint;
        DBGPRINT(DEBUG_INFO, "encrypt_value_ite value=%d\n", encrypt_value_item->valueint);
    }

    //handle failure response content
    if (responseRes == CLIENT_STATUS_FAILURE) {
        online_respCode_value_item = cJSON_GetObjectItem(root, deviceOnlineRespKey.respCode_key);
        if (!online_respCode_value_item) {
            responseRes = CLIENT_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
        } else {
            (*resp)->respCode_value = online_respCode_value_item->valueint;
            DBGPRINT(DEBUG_TRACE, "respCode_value_item value=%d\n", online_respCode_value_item->valueint);
        }

        respCont_value_item = cJSON_GetObjectItem(root, deviceOnlineRespKey.respCont_key);
        if (!respCont_value_item) {
            responseRes = CLIENT_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get respCont_value_item fail\n");
        } else if (NULL != respCont_value_item->valuestring){
            setRespStringValue(&((*resp)->respCont_value), respCont_value_item->valuestring);
        } else {
            responseRes = CLIENT_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "respCont_value_item string value is null...\n");
        }

    }

    //free memory
    if (root) {
        cJSON_Delete(root);
    }
    return responseRes;
}

int get_heart_beat_result(char *data,int **resp)
{
    //int *heartBeatRsp;
    cJSON *root = NULL;
    cJSON *respCode_value_item;
    int responseRes = -1;

    if (NULL == data) {
        DBGPRINT(DEBUG_TRACE, "data is null return\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    DBGPRINT(DEBUG_TRACE, "data content=%s\n", data);

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    responseRes = CLIENT_STATUS_SUCCESS;
    *resp = (int *)malloc(sizeof(int));
    memset(*resp, 0, sizeof(int));
    //handle  response content
    respCode_value_item = cJSON_GetObjectItem(root, deviceHeartBeatRespKey.respCode);
    if (!respCode_value_item) {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
    } else {
        **resp = respCode_value_item->valueint;
        if (**resp == 1) {
            responseRes = CLIENT_STATUS_SUCCESS;
        } else {
            responseRes = CLIENT_STATUS_FAILURE;
        }
    }

    //free memory
    if (root) {
        cJSON_Delete(root);
    }
    return responseRes;
}

int get_inform_result(char *data, device_inform_response_value **resp)
{
    //device_inform_response_value *informRspValue;
    cJSON *root = NULL;
    cJSON *respCode_value_item;
    cJSON *respCont_value_item;
    int responseRes = -1;

    if (NULL == data) {
        DBGPRINT(DEBUG_WARN, "data is null return\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    DBGPRINT(DEBUG_TRACE, "data content=%s\n", data);

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    responseRes = CLIENT_STATUS_SUCCESS;
    *resp = (device_inform_response_value *)malloc(sizeof(device_inform_response_value));
    //handle  response content
    respCode_value_item = cJSON_GetObjectItem(root, deviceInformRespKey.respCode_key);
    if (!respCode_value_item) {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
    } else {
        //informRspValue->respCode_value = (int *)malloc(sizeof(int));
        (*resp)->respCode_value = respCode_value_item->valueint;
        if (((*resp)->respCode_value) == 1) {
            responseRes = CLIENT_STATUS_SUCCESS;
        } else {
            respCont_value_item = cJSON_GetObjectItem(root, deviceInformRespKey.respCont_key);
            if (!respCont_value_item) {
                responseRes = CLIENT_STATUS_ERROR;
                DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
            } else if (NULL != respCont_value_item->valuestring) {
                setRespStringValue(&((*resp)->respCont_value), respCont_value_item->valuestring);
                responseRes = CLIENT_STATUS_FAILURE;
            } else {
                responseRes = CLIENT_STATUS_ERROR;
            }
        }
    }

    //free memory
    if (root) {
        cJSON_Delete(root);
    }
    return responseRes;
}

int get_qlink_cgw_result(char *data,qlink_cgw_response_value **out)
{
    //json data item
    cJSON *root = NULL;

    cJSON *cgwAddress_value_item;
    cJSON *respCode_value_item;
    cJSON *respCont_value_item;
    int responseRes = -1;

    if (NULL == data) {
        DBGPRINT(DEBUG_WARN, "data is null return\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    DBGPRINT(DEBUG_TRACE, "data content=%s\n", data);

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    responseRes = CLIENT_STATUS_SUCCESS;
    *out = (qlink_cgw_response_value *)malloc(sizeof(qlink_cgw_response_value));
    //handle success response content
    cgwAddress_value_item = cJSON_GetObjectItem(root, QlkCgwRespKey.cgwAddress_key);
    if (!cgwAddress_value_item) {
        DBGPRINT(DEBUG_WARN, "get cgwAddress_value_item fail\n");
        responseRes = CLIENT_STATUS_FAILURE;
    } else if (NULL != cgwAddress_value_item->valuestring){
        DBGPRINT(DEBUG_TRACE, "cgwAddress: %s\n", cgwAddress_value_item->valuestring);
        setRespStringValue(&((*out)->cgwAddress_value), cgwAddress_value_item->valuestring);
    } else {
        return CLIENT_STATUS_FAILURE;
    }

    //handle failure response content
    if (responseRes == CLIENT_STATUS_FAILURE) {
        respCode_value_item = cJSON_GetObjectItem(root, QlkCgwRespKey.respCode_key);
        if (!respCode_value_item) {
            DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
            responseRes =  CLIENT_STATUS_ERROR;
        } else {
            (*out)->respCode_value = respCode_value_item->valueint;
            DBGPRINT(DEBUG_TRACE, "respCode_value_item value=%d\n", respCode_value_item->valueint);
        }

        respCont_value_item = cJSON_GetObjectItem(root, QlkCgwRespKey.respCont_key);
        if (!respCont_value_item) {
            DBGPRINT(DEBUG_WARN, "get respCont_value_item fail\n");
            responseRes = CLIENT_STATUS_ERROR;
        } else if (NULL != respCont_value_item->valuestring) {
            setRespStringValue(&((*out)->respCont_value), respCont_value_item->valuestring);
        } else {
            responseRes = CLIENT_STATUS_ERROR;
        }
    }

    //free memory
    if (root) {
        cJSON_Delete(root);
    }
    return responseRes;
}

int get_roaming_req_result(char *data,int **resp)
{
    cJSON *root = NULL;
    cJSON *respCode_value_item;
    int responseRes = -1;

    if (NULL == data) {
        DBGPRINT(DEBUG_TRACE, "data is null return\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }
    DBGPRINT(DEBUG_TRACE, "data content=%s\n", data);

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        responseRes = CLIENT_STATUS_ERROR;
        return responseRes;
    }

    responseRes = CLIENT_STATUS_SUCCESS;
    *resp = (int *)malloc(sizeof(int));
    memset(*resp, 0, sizeof(int));
    //handle  response content
    respCode_value_item = cJSON_GetObjectItem(root, deviceInformRespKey.respCode_key);
    if (!respCode_value_item) {
        responseRes = CLIENT_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
    } else {
        **resp = respCode_value_item->valueint;
        if (**resp == 0) {
            responseRes = CLIENT_STATUS_SUCCESS;
        } else {
            responseRes = CLIENT_STATUS_FAILURE;
        }
    }

    //free memory
    if (root) {
        cJSON_Delete(root);
    }
    return responseRes;
}

void wait_message(unsigned long msec, size_t token_length, uint8_t *token)
{
    //clock_t now, start;
    time_t now, start = get_timestamp();
    do {
        now = get_timestamp();
        //if (ready) {
        if(checkTokenExisted(token_length, token)) {
            break;
        }
        sleep(1);
    } while (now - start < (msec / 1000));
}

void wait_ping_result(unsigned long msec)
{
    //clock_t now, start;
    time_t now, start = get_timestamp();
    do {
        now = get_timestamp();
        if(pingResult == 0)
            break;
    } while (now - start < (msec / 1000));
}


int device_register(
    andlink_context *al_ctx,
    gateway_type_t gw_type,
    const char *device_mac,
    const char *device_type,
    const char *product_token,
    const int   timestamp,
    device_register_response_value *out)
{
    coap_pdu_t  *pdu;
    coap_address_t dst;
    int res;
    str server;
    coap_uri_t local_uri;
    coap_session_t *session = NULL;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *reg_root = NULL;
    coap_list_t *local_op_list = NULL;
    str local_payload = { 0, NULL };
    device_register_response_value *result = NULL;
    int respRes = -1;

    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;
    //for encrypt/decrypt
    const char *encryptKey = product_token;
    //unsigned char secretBuffer[20];
    unsigned char *encryptOut;
    unsigned char *decryptOut;
    int encryptOutLen = 0;
    int isEncrypted = 0;
    int decryptOutLen = 0;
    char *userKey;
    int token_length_bak = 0;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    DBGPRINT(DEBUG_TRACE, "==>gw_type: %d\n", gw_type);
#if 1
    memset(&local_uri, 0, sizeof(coap_uri_t));
    if(gw_type == HGW) {
        if(al_ctx->gwip.s != NULL)
            local_uri.host.s = al_ctx->gwip.s;
        else 
            return -1;

        local_uri.port = PORT;
    } else if(gw_type == CGW) {
        if(al_ctx->cgw_ipaddr != NULL)
            local_uri.host.s = (unsigned char *)al_ctx->cgw_ipaddr;
        else
            return -1;
        if(al_ctx->cgw_port != NULL)
            local_uri.port = atoi(al_ctx->cgw_port);
        else
            local_uri.port = PORT;
    } else {
        DBGPRINT(DEBUG_WARN, "input gateway types: %d, error!\n", gw_type);
        return -1;
    }
    
    if(local_uri.host.s == NULL) {
        local_uri.host.s = (unsigned char *)HOST;
    }

    DBGPRINT(DEBUG_TRACE, "device register, ip = %s\n", local_uri.host.s);
    local_uri.host.length = strlen((char *)local_uri.host.s);

    if(local_uri.port == 0)
        local_uri.port = PORT;
    
    local_uri.path.s = (unsigned char *)REGISTER_PATH;
    local_uri.path.length = strlen(REGISTER_PATH);
    local_uri.query.s = 0;
    local_uri.query.length = 0;
    local_uri.scheme = COAP_URI_SCHEME_COAP;

    server = local_uri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(PORT);
    dst.enable_broadcast = 0;

    session = al_ctx->session;
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    
    if (ANDLINK_DEBUG) {
        local_payload.s = (unsigned char *)cJSON_Print(get_json_payload(register_table, sizeof(register_table) / sizeof(device_item)));
    } else {
        reg_root = cJSON_CreateObject();
        cJSON_AddStringToObject(reg_root, deviceRegReqKey.deviceMac_key, device_mac);
        cJSON_AddStringToObject(reg_root, deviceRegReqKey.deviceType_key, device_type);
        cJSON_AddStringToObject(reg_root, deviceRegReqKey.productToken_key, product_token);
        cJSON_AddNumberToObject(reg_root, deviceRegReqKey.timestamp_key, timestamp);
        local_payload.s = (unsigned char *)cJSON_Print(reg_root);
    }

    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload.s);
    local_payload.length = strlen((char *)local_payload.s);

    local_op_list = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_op_list, 0, sizeof(coap_list_t));
	local_op_list->data[0]=0xff;
	local_op_list->data[1]=0xff;

    if (local_uri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(local_uri.path.s, local_uri.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_op_list,
                        new_option_node(COAP_OPTION_URI_PATH,
                                        coap_opt_length(buf),
                                        coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_op_list, new_option_node(COAP_OPTION_CONTENT_FORMAT,0, 0));
    msgtype = COAP_MESSAGE_CON;
    if (ENCRYPT_DEBUG && device_type && (encryptOutLen = get_encrypt_payload(local_payload.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_INFO, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_op_list, new_option_node(SECRET_KEY, strlen(device_type), (unsigned char *)device_type));
        if ((gw_type == CGW) && (0 == get_userKey(&userKey))) {
            coap_insert(&local_op_list, new_option_node(USER_KEY, strlen(userKey), (unsigned char *)userKey));
        }
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_op_list, encryptOut, encryptOutLen);
        isEncrypted = 1;
    } else {
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_op_list, local_payload.s, local_payload.length);
    }
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    token_length_bak = pdu->token_length;

    coap_send(session, pdu);

    free(local_op_list);
    local_op_list = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);
    if ((ready = coap_response_data_get(token_length_bak, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
#endif
    if (ENCRYPT_DEBUG && isEncrypted && (decryptOutLen = get_decrypt_payload((unsigned char *)rspData, encryptKey, &decryptOut))) {
        if ((respRes = get_register_result((char *)decryptOut, &result)) < 0) {
            DBGPRINT(DEBUG_WARN, "get device register response fail\n");
            return -1;
        }
    } else if ((respRes = get_register_result(rspData, &result)) < 0) {
            DBGPRINT(DEBUG_WARN, "get device register response fail\n");
            return -1;
    }

    free_resp_buffer(rspData);

    if (result != NULL) {
        if (out != NULL) {
            memcpy(out, result, sizeof(device_register_response_value));
        }
        free(result);
        return 0;
    }

    if (ready) {
        DBGPRINT(DEBUG_TRACE, "get response success,respRes=%d\n", respRes);
    } else {
        DBGPRINT(DEBUG_WARN, "get response failure\n");
    }
    return 0;
}

int device_online(andlink_context *al_ctx,
                  gateway_type_t gw_type,
                  const char *device_Id,
                  const char *device_type,
                  const char *firmwareVersion,
                  const char *softwareVersion,
                  const char *PPPOEuser,
                  const int WorkingMode,
                  const char *ipAddress,
                  const int   timestamp,
                  const device_online_request_xdata_value xdata,
                  device_online_response_value *out)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    int res;
    method_t method = COAP_REQUEST_POST;
    coap_uri_t local_uri_do;
    int temp_token_len = 0;

    //json data
    cJSON *online_root;
    cJSON *xData_root;

    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;
    int respRes = -1;

    str local_payload_do = {0, NULL};
    coap_list_t *local_oplist_do = NULL;
    device_online_response_value *resp = NULL;
    char localip[256] = {0};

    //for encrypt/decrypt
    const char *encryptKey = NULL;
    const char *decryptKey = NULL;
    unsigned char secretBuffer[20];
    unsigned char *encryptOut;
    int secretKey = 1;
    unsigned char *decryptOut;
    int encryptOutLen = 0;
    int isEncrypted = 0;
    int decryptOutLen = 0;
	char szNetworkMode[32] = {0};
	char szPPPOEuser[32] = {0};
	//network.wan.proto
	char szWanProto[16] = {0};
	char szEasyMeshEnable[16] = {0};
 	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	ucix_get("network.wan.username", szPPPOEuser, sizeof(szPPPOEuser));
	ucix_get("network.wan.proto", szWanProto, sizeof(szWanProto));
	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));
	
#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen;

    if ((NULL != al_ctx) && (NULL != al_ctx->gwToken) && (NULL != al_ctx->deviceToken)) {
        encryptKey = al_ctx->gwToken;
        decryptKey = al_ctx->deviceToken;
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    if(ipAddress == NULL) {
        DBGPRINT(DEBUG_WARN, "local ipaddress null, return\n");
        return -1;
    }
    
    DBGPRINT(DEBUG_TRACE, "==>,ipaddress: %s, len = %d, gw_type: %d\n", ipAddress, strlen(ipAddress), gw_type);
    memcpy(localip, ipAddress, strlen(ipAddress));
    localip[strlen(ipAddress)] = 0;

    memset(&local_uri_do, 0, sizeof(coap_uri_t));
    
    local_uri_do.path.s = (unsigned char *)ONLINE_PATH;
    local_uri_do.path.length = strlen((char *)ONLINE_PATH);
    local_uri_do.query.s = 0;
    local_uri_do.query.length = 0;
    local_uri_do.scheme = COAP_URI_SCHEME_COAP;

    session = al_ctx->session;

    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_Id2 = "CMCC-30103-F44C70D5E3FE";
        char *device_type2 = "30103";
        char *firmwareVersion2 = "H31.01";
        char *softwareVersion2 = "V3.0.01";
        char *ipAddress2 = "192.168.1.5";
		char *pppoeuser2 = "Test_User";
        int timestamp2 = 42;
		int workingmode2 = 0;
        online_root = cJSON_CreateObject();
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.deviceId_key, device_Id2);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.deviceType_key, device_type2);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.firmwareVersion_key, firmwareVersion2);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.softwareVersion_key, softwareVersion2);
		cJSON_AddStringToObject(online_root, deviceOnlineReqKey.PPPOEuser, pppoeuser2);
		cJSON_AddNumberToObject(online_root, deviceOnlineReqKey.WorkingMode, workingmode2);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.ipAddress_key, ipAddress2);
        cJSON_AddNumberToObject(online_root, deviceOnlineReqKey.timestamp_key, timestamp2);
        //add xData part
        xData_root = cJSON_CreateObject();
        device_online_request_xdata_value *xdata2 = (device_online_request_xdata_value *)malloc(sizeof(device_online_request_xdata_value));;
        xdata2->deviceVendor = "CMHI";
        xdata2->deviceModel = "AN1301";
        xdata2->deviceMac = "F44C70D5E3FE";
        xdata2->deviceSn = "61310CF44C70D5E";
		xdata2->FlashSize = ANDLINK_FLASHSIZE;
		xdata2->RamSize = ANDLINK_RAMSIZE;
        xdata2->apUplinkType = "Ethernet";
        xdata2->radio5 = 0;
        xdata2->syncCode = "0";
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceVendor_key, xdata2->deviceVendor);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceModel_key, xdata2->deviceModel);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceMac_key, xdata2->deviceMac);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceSn_key, xdata2->deviceSn);
		cJSON_AddNumberToObject(xData_root, deviceOnlineXdataKey.FlashSize, xdata2->FlashSize);
		cJSON_AddNumberToObject(xData_root, deviceOnlineXdataKey.RamSize, xdata2->RamSize);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.apUplinkType_key, xdata2->apUplinkType);
        cJSON_AddNumberToObject(xData_root, deviceOnlineXdataKey.radio5_key, xdata2->radio5);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.SyncCode_key, xdata2->syncCode);
        cJSON_AddItemToObject(online_root, deviceOnlineReqKey.XData_key, xData_root);
    } else {
        online_root = cJSON_CreateObject();
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.deviceMac_key, xdata.deviceMac);//重庆移动落地测试：参考以辰竞品，兼容旧网关，boot报文中xData里外都带上deviceMac
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.deviceType_key, device_type);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.firmwareVersion_key, firmwareVersion);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.softwareVersion_key, softwareVersion);
		//if(strcmp(szWanProto, "pppoe") != 0)
		//	cJSON_AddStringToObject(online_root, deviceOnlineReqKey.PPPOEuser, "\0");
		//else
		cJSON_AddStringToObject(online_root, deviceOnlineReqKey.PPPOEuser, PPPOEuser);
		cJSON_AddNumberToObject(online_root, deviceOnlineReqKey.WorkingMode, WorkingMode);
        cJSON_AddStringToObject(online_root, deviceOnlineReqKey.ipAddress_key, localip);
        cJSON_AddNumberToObject(online_root, deviceOnlineReqKey.timestamp_key, timestamp);
        //add xData part
        xData_root = cJSON_CreateObject();
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceVendor_key, xdata.deviceVendor);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceMac_key, xdata.deviceMac);//
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceModel_key, xdata.deviceModel);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.deviceSn_key, xdata.deviceSn);
		cJSON_AddNumberToObject(xData_root, deviceOnlineXdataKey.FlashSize, xdata.FlashSize);
		cJSON_AddNumberToObject(xData_root, deviceOnlineXdataKey.RamSize, xdata.RamSize);
			
		if(0 == strcmp(szEasyMeshEnable, "1"))
		{
			if(0 == get_apcli_connect_status(APCLI_IF_2G) && 0 == get_apcli_connect_status(APCLI_IF_5G))
			{
				cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.apUplinkType_key, "Ethernet");
			}
			else
			{
				cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.apUplinkType_key, "Wireless");
			}
		}
		else
		{
			if(0 == strcmp(szNetworkMode, "repeater"))
			{
				cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.apUplinkType_key, "Wireless");
			}
			else
			{
				cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.apUplinkType_key, "Ethernet");
			}
		}
        cJSON_AddNumberToObject(xData_root, deviceOnlineXdataKey.radio5_key, xdata.radio5);
        cJSON_AddStringToObject(xData_root, deviceOnlineXdataKey.SyncCode_key, xdata.syncCode);
        
        cJSON_AddItemToObject(online_root, deviceOnlineReqKey.XData_key, xData_root);
    }

    local_payload_do.s = (unsigned char *)cJSON_Print(online_root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_do.s);
    local_payload_do.length = strlen((char *)local_payload_do.s);

    local_oplist_do = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_do, 0, sizeof(coap_list_t));
	local_oplist_do->data[0]=0xff;
	local_oplist_do->data[1]=0xff;

    if (local_uri_do.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(local_uri_do.path.s, local_uri_do.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_do,
                        new_option_node(COAP_OPTION_URI_PATH,
                                        coap_opt_length(buf),
                                        coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_do, new_option_node(COAP_OPTION_CONTENT_FORMAT,0, 0));
    msgtype = COAP_MESSAGE_CON;
    if (ENCRYPT_DEBUG &&  secretKey && (encryptOutLen = get_encrypt_payload(local_payload_do.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_TRACE, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist_do, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_do, encryptOut, encryptOutLen);
        isEncrypted = 1;
    } else {
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_do, local_payload_do.s, local_payload_do.length);

    }
    temp_token_len = pdu->token_length;
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    coap_send(session, pdu);

    free(local_oplist_do);
    local_oplist_do = NULL;

    wait_message(WAIT_RESP_TIMEOUT, temp_token_len, reqToken);

    if ((ready = coap_response_data_get(temp_token_len, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_INFO, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    if (ENCRYPT_DEBUG && isEncrypted && (decryptOutLen = get_decrypt_payload((unsigned char *)rspData, decryptKey, &decryptOut))) {
        respRes = get_online_result((char *)decryptOut,&resp);
    } else {
        respRes = get_online_result(rspData, &resp);
    }
    free_resp_buffer(rspData);

    if (ready && (NULL != resp)) {
        if (respRes == CLIENT_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "return success out value is:%d,%d,%d\n", resp->timestamp_value, resp->heartBeatTime_value,
                   resp->encrypt_value);
            al_ctx->heart_beat_interval = resp->heartBeatTime_value;
            al_ctx->crypto = resp->encrypt_value;
			if3_isonline = 1;
        } else  if(respRes == CLIENT_STATUS_FAILURE){
            DBGPRINT(DEBUG_WARN, "return failure out value is:%d, %s\n", resp->respCode_value, resp->respCont_value);
            out = (device_online_response_value *)malloc(sizeof(device_online_response_value));
            memset(out, 0, sizeof(device_online_response_value));
            out->respCode_value = resp->respCode_value;
        }else {
            DBGPRINT(DEBUG_WARN, "ERROR \n");
        }
    }
    if (ready) {
        DBGPRINT(DEBUG_TRACE, "get response success,respRes=%d\n", respRes);
    } else {
        DBGPRINT(DEBUG_WARN, "get response failure\n");
    }

    if(resp != NULL) {
        if(resp->respCont_value != NULL)
            free(resp->respCont_value);
        free(resp);
    }
    
    if (respRes < 0) {
        return -1;
    } else {
        return 0;
    }
}

int check_gw_search_result(char *data) {
    cJSON *root = NULL;
    cJSON *item = NULL;
    int i = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (data == NULL || strlen(data) == 0) {
        DBGPRINT(DEBUG_TRACE, "data null, return\n");
        return -1;
    }

    root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        return -1;
    }

    for (i = 0; i < sizeof(gw_search_rsp) / sizeof(gw_search_payload); i++){
        gw_search_payload token = gw_search_rsp[i];
        item = cJSON_GetObjectItem(root, token.key);
        DBGPRINT(DEBUG_TRACE, "token.key = %s, token.value = %s\n", token.key, token.value);

        if (item != NULL && strcmp(item->valuestring, token.value) != 0){
            DBGPRINT(DEBUG_WARN, "error***\n");
            return -1;
        }
    }

    if (root) {
        cJSON_Delete(root);
    }

    return 0;
}

int device_heart_beat(andlink_context *al_ctx, gateway_type_t gw_type, const char *device_Id, int *out)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    int res;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *heartbeat_root;

    coap_uri_t local_uri_hb;

    int ready = 0;
    char *rspData;
    int *respcode;

    char *temp_pdu_buff;
    int temp_pdu_length;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_hb;
    str local_payload_hb = {0, NULL};

    DBGPRINT(DEBUG_TRACE, "==>gw_type: %d\n", gw_type);

    memset(&local_uri_hb, 0, sizeof(coap_uri_t));

    local_uri_hb.path.s = (unsigned char *)HEART_BEAT_PATH;
    local_uri_hb.path.length = strlen((char *)HEART_BEAT_PATH);
    local_uri_hb.query.s = 0;
    local_uri_hb.query.length = 0;
    local_uri_hb.scheme = COAP_URI_SCHEME_COAP;

    session = al_ctx->session;
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    
    heartbeat_root = cJSON_CreateObject();
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_Id2 = "CMCC-30103-F44C70D5E3FE";
        cJSON_AddStringToObject(heartbeat_root, deviceHeartBeatReqKey.deviceId_key, device_Id2);
    }
    else {
        cJSON_AddStringToObject(heartbeat_root, deviceHeartBeatReqKey.deviceId_key, device_Id);
    }

    local_payload_hb.s = (unsigned char *)cJSON_Print(heartbeat_root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_hb.s);
    local_payload_hb.length = strlen((char *)local_payload_hb.s);

    local_oplist_hb = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_hb, 0, sizeof(coap_list_t));
	local_oplist_hb->data[0]=0xff;
	local_oplist_hb->data[1]=0xff;

    if (local_uri_hb.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(local_uri_hb.path.s, local_uri_hb.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_hb,
                        new_option_node(COAP_OPTION_URI_PATH,
                                        coap_opt_length(buf),
                                        coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_hb, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    
#ifdef IF3_HEARTBEAT_WAIT_RSP
    msgtype = COAP_MESSAGE_CON;
#else
    msgtype = COAP_MESSAGE_NON;
#endif

    pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_hb, local_payload_hb.s, local_payload_hb.length);

    temp_pdu_length = pdu->token_length;
    temp_pdu_buff = (char *)malloc(temp_pdu_length);
    memset(temp_pdu_buff, 0, temp_pdu_length);
    memcpy(temp_pdu_buff, pdu->token, temp_pdu_length);

    coap_send(session, pdu);

    free(local_oplist_hb);
    local_oplist_hb = NULL;

    //for NON message, no need to wait response
    if(msgtype == COAP_MESSAGE_CON) {

        wait_message(WAIT_RESP_TIMEOUT, temp_pdu_length, (uint8_t *)temp_pdu_buff);

        if ((ready = coap_response_data_get(temp_pdu_length, (uint8_t *)temp_pdu_buff, &rspData))>0) {
            DBGPRINT(DEBUG_TRACE, "from list get response success, rspData=%s\n", rspData);
            g_if3_heartbeat_rsp_fail_count = 0;
        } else {
            DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
            free(temp_pdu_buff);
            temp_pdu_buff = NULL;
        #ifdef IF3_HEARTBEAT_WAIT_RSP
            g_if3_heartbeat_rsp_fail_count++;
            DBGPRINT(DEBUG_WARN, "if3 heartbeat rsp fail count = %d\n", g_if3_heartbeat_rsp_fail_count);
            if(g_if3_heartbeat_rsp_fail_count >= 5*60/30) { //heartbeat:30s, wait 5min
                g_if3_heartbeat_rsp_fail_count = 0;
                DBGPRINT(DEBUG_TRACE, "if3 can not get heartbeat response, need to restart andlink !!!\n");
                system("/etc/init.d/andlink restart");
            }
        #endif
            return -1;
        }

        free(temp_pdu_buff);
        temp_pdu_buff = NULL;

        *out = get_heart_beat_result(rspData, &respcode);
        free_resp_buffer(rspData);
        if (NULL != out) {
            if (*out == CLIENT_STATUS_SUCCESS) {
                DBGPRINT(DEBUG_TRACE, "return success out value is:%d, respcode: %d\n", *out, *respcode);
            } else {
                DBGPRINT(DEBUG_WARN, "return failure out value is:%d\n", *out);
            }

        }
        if(respcode != NULL) {
            free(respcode);
            respcode = NULL;
        }
        
        if (ready) {
            DBGPRINT(DEBUG_TRACE, "get response success,responseRes=%d\n", *out);
            return *out;
        } else {
            DBGPRINT(DEBUG_WARN, "get response failure\n");
            return CLIENT_STATUS_ERROR;
        }
    }   

    return 0;
}

int device_inform(andlink_context *ad_ctx,
                  gateway_type_t gw_type,
                  const char *device_Id,
                  const char *event_type,
                  const int   timestamp,
                  const device_inform_reuest_data_value data,
                  device_inform_response_value *out)
{

    //json data
    cJSON *data_root;
    cJSON *inform_root;

    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    coap_uri_t local_uri_di;
    coap_list_t *local_oplist = NULL;
    int res = 0;
    str server = {0, NULL};
    method_t method = COAP_REQUEST_POST;

    str local_plain_payload = {0, NULL};
    char *rspData;
    int ready = 0;
    int respRes = -1;

    uint8_t *reqToken = NULL;
    //const char *encryptKey = "uPe72cRqYixBxMZh";
    const char *encryptKey = NULL;
    const char *decryptKey = NULL;
    unsigned char secretBuffer[20];
    unsigned char *encryptOut;
    unsigned char *decryptOut;
    int secretKey = 1;
    int encryptOutLen = 0;
    int isEncrypted = 0;
    int decryptOutLen = 0;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen;

    if ((NULL != ad_ctx) && (NULL != ad_ctx->gwToken) && (NULL != ad_ctx->deviceToken)) {
        encryptKey = ad_ctx->gwToken;
        decryptKey = ad_ctx->deviceToken;
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    DBGPRINT(DEBUG_TRACE, "==>gw_type: %d\n", gw_type);

    memset(&local_uri_di, 0, sizeof(coap_uri_t));
    if(gw_type == HGW) {
        if(ad_ctx->gwip.s != NULL)
            local_uri_di.host.s = ad_ctx->gwip.s;
        else
            return -1;
        
        local_uri_di.port = PORT;
    } else if(gw_type == CGW) {
        if(ad_ctx->cgw_ipaddr != NULL)
            local_uri_di.host.s = (unsigned char *)ad_ctx->cgw_ipaddr;
        else
            return -1;
        if(ad_ctx->cgw_port != NULL)
            local_uri_di.port = atoi(ad_ctx->cgw_port);
        else
            local_uri_di.port = PORT;
    } else {
        DBGPRINT(DEBUG_WARN, "input gateway types: %d, error!\n", gw_type);
        return -1;
    }

    if(local_uri_di.port == 0)
        local_uri_di.port = PORT;
    
    local_uri_di.host.length = strlen((char *)local_uri_di.host.s);

    local_uri_di.path.s = (unsigned char *)INFORM_PATH;
    local_uri_di.path.length = strlen(INFORM_PATH);
    local_uri_di.query.s = 0;
    local_uri_di.query.length = 0;
    local_uri_di.scheme = COAP_URI_SCHEME_COAP;

    server = local_uri_di.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 0;

    session = get_session(ad_ctx->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_Id2 = "CMCC-30103-F44C70D5E3FE";
        char *event_type2 = "File";
        int timestamp2 = 42;
        inform_root = cJSON_CreateObject();
        cJSON_AddStringToObject(inform_root, deviceInformReqKey.deviceId_key, device_Id2);
        cJSON_AddStringToObject(inform_root, deviceInformReqKey.eventType_key, event_type2);
        cJSON_AddNumberToObject(inform_root, deviceInformReqKey.timestamp_key, timestamp2);
        //add xData part
        data_root = cJSON_CreateObject();
        device_inform_reuest_data_value *data2 = (device_inform_reuest_data_value *)malloc(sizeof(device_inform_reuest_data_value));;
        data2->respCode = 2002;
        data2->respCont = "80";

        cJSON_AddNumberToObject(data_root, deviceInformReqDataKey.respCode_key, data2->respCode);
        cJSON_AddStringToObject(data_root, deviceInformReqDataKey.respCont_key, data2->respCont);
        cJSON_AddItemToObject(inform_root, deviceInformReqKey.data_key, data_root);
    } else {
        inform_root = cJSON_CreateObject();
        cJSON_AddStringToObject(inform_root, deviceInformReqKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(inform_root, deviceInformReqKey.eventType_key, event_type);
        cJSON_AddNumberToObject(inform_root, deviceInformReqKey.timestamp_key, timestamp);
        //add xData part
        data_root = cJSON_CreateObject();

        cJSON_AddNumberToObject(data_root, deviceInformReqDataKey.respCode_key, data.respCode);
        cJSON_AddStringToObject(data_root, deviceInformReqDataKey.respCont_key, data.respCont);
        cJSON_AddItemToObject(inform_root, deviceInformReqKey.data_key, data_root);
    }

    local_plain_payload.s = (unsigned char *)cJSON_Print(inform_root);
    DBGPRINT(DEBUG_TRACE, "plain payload.s is:%s\n", local_plain_payload.s);
    local_plain_payload.length = strlen((char *)local_plain_payload.s);

    local_oplist = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist, 0, sizeof(coap_list_t));
	local_oplist->data[0]=0xff;
	local_oplist->data[1]=0xff;

    if (local_uri_di.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(local_uri_di.path.s, local_uri_di.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist,
                        new_option_node(COAP_OPTION_URI_PATH,
                                        coap_opt_length(buf),
                                        coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_CON;
    if (ENCRYPT_DEBUG &&  secretKey && (encryptOutLen = get_encrypt_payload(local_plain_payload.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_TRACE, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(ad_ctx->ctx, session, method, &local_oplist, encryptOut, encryptOutLen);
        isEncrypted = 1;
    } else {
        pdu = coap_new_request(ad_ctx->ctx, session, method, &local_oplist, local_plain_payload.s, local_plain_payload.length);
    }
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);
    coap_send(session, pdu);

    free(local_oplist);
    local_oplist = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);

    if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    if (ENCRYPT_DEBUG && isEncrypted && (decryptOutLen = get_decrypt_payload((unsigned char *)rspData, decryptKey, &decryptOut))) {
        respRes = get_inform_result((char *)decryptOut,&out);
    } else {
        respRes = get_inform_result(rspData,&out);
    }
    free_resp_buffer(rspData);

    if (NULL != out) {
        if (respRes == CLIENT_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "return success out value is:%d\n", out->respCode_value);
        } else if (respRes == CLIENT_STATUS_FAILURE) {
            DBGPRINT(DEBUG_WARN, "return failure out value is:%d, %s\n", out->respCode_value, out->respCont_value);
        }
    }

    if (ready) {
        DBGPRINT(DEBUG_TRACE, "get response success,respRes=%d\n", respRes);
    } else {
        DBGPRINT(DEBUG_WARN, "get response failure\n");
    }
    if (respRes < 0) {
        return -1;
    } else {
        return 0;
    }
}

#define QLINK_SEARCHGW ("qlink/searchgw")
#define MULTCAST_IP ("192.168.1.255")
int search_gw(coap_context_t *ctx, int timeout) {
    coap_pdu_t  *pdu;
    coap_address_t dst;
    int res;
    static str server;
    coap_session_t *session = NULL;
    method_t method = COAP_REQUEST_POST;
    coap_uri_t sg_uri;
    str sg_payload = { 0, NULL };
    coap_list_t *sg_oplist = NULL;
    cJSON *root = NULL;
    int i = 0;
    int ret = 0;
	char buf_gwip[32]={0};
	char setstr[512] = {0};
	FILE * fp;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;
    int so_broadcast = 1;

    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;
	char szNetworkMode[32] = {0};

    DBGPRINT(DEBUG_TRACE, "==>\n");
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	if(strcmp(szNetworkMode,"bridge")==0 || strcmp(szNetworkMode,"repeater")==0)
		sprintf(setstr, "ifconfig br-lan|grep 'Bcast' |awk '{print $3}'|tr -d 'Bcast:'|tr '\\n' '\\0'");
	else
		sprintf(setstr, "ifconfig eth1|grep 'Bcast' |awk '{print $3}'|tr -d 'Bcast:'|tr '\\n' '\\0'");
	//获取LAN IP
	fp=popen(setstr,"r");		
	if (fgets(buf_gwip,sizeof(buf_gwip),fp) == NULL) {
		DBGPRINT(DEBUG_ERROR, "Get broadcast IP fail !\n");
	}
	pclose(fp);
	DBGPRINT(DEBUG_TRACE, "Get broadcast IP =%s!\n", buf_gwip);
	if(strlen(buf_gwip) == 0)
	{
		sprintf(buf_gwip, "%s", MULTCAST_IP);
	}
	DBGPRINT(DEBUG_TRACE, "Get broadcast IP =%s!\n", buf_gwip);

    if(coap_ping(ctx, DEFAULT_GW_IP) == 0) {
        if(andlink_ctx_mh->gwip.s != NULL) {
            free(andlink_ctx_mh->gwip.s);
            andlink_ctx_mh->gwip.s = NULL;
        }
        andlink_ctx_mh->gwip.s = (unsigned char *)malloc(strlen(DEFAULT_GW_IP) + 1);
        memset(andlink_ctx_mh->gwip.s, 0, strlen(DEFAULT_GW_IP) + 1);
        memcpy(andlink_ctx_mh->gwip.s, DEFAULT_GW_IP, strlen(DEFAULT_GW_IP));
        andlink_ctx_mh->gwip.length = strlen(DEFAULT_GW_IP);
        
        return 0;
    }
	DBGPRINT(DEBUG_TRACE, "coap_ping return -1......\n");
    memset(&sg_uri, 0, sizeof(coap_uri_t));
    sg_uri.host.s = (unsigned char *)buf_gwip;
    sg_uri.host.length = strlen((char *)sg_uri.host.s);
    sg_uri.port = COAP_DEFAULT_PORT;
    sg_uri.path.s = (unsigned char *)QLINK_SEARCHGW;
    sg_uri.path.length = strlen((char *)QLINK_SEARCHGW);
    sg_uri.query.s = 0;
    sg_uri.query.length = 0;
    sg_uri.scheme = COAP_URI_SCHEME_COAP;

    server = sg_uri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 1;

    session = get_session(ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }

    setsockopt(session->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));

    //payload init
    DBGPRINT(DEBUG_TRACE, "payload init...\n");
    root = cJSON_CreateObject();
    for (i = 0; i < sizeof(gw_search_req) / sizeof(gw_search_payload); i++) {
        cJSON_AddStringToObject(root, gw_search_req[i].key, gw_search_req[i].value);
    }
    sg_payload.s = (unsigned char *)cJSON_Print(root);
    sg_payload.length = strlen((char *)sg_payload.s);

	DBGPRINT(DEBUG_TRACE, "payload: %s, lenght: %d\n", sg_payload.s, sg_payload.length);

    sg_oplist = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(sg_oplist, 0, sizeof(coap_list_t));
	sg_oplist->data[0]=0xff;
	sg_oplist->data[1]=0xff;

    if (sg_uri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(sg_uri.path.s, sg_uri.path.length, buf, &buflen);
		DBGPRINT(DEBUG_TRACE, "sg_uri.path.s=%s, res=%d\n", sg_uri.path.s, res);
        while (res--) {
            coap_insert(&sg_oplist,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));
			//DBGPRINT(DEBUG_TRACE, "res=%d, coap_opt_length(buf)=%d, coap_opt_value(buf)=%x\n", res, coap_opt_length(buf), coap_opt_value(buf));
            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&sg_oplist, new_option_node(COAP_OPTION_CONTENT_FORMAT,0, 0));

    msgtype = COAP_MESSAGE_NON;
	//sg_payload.s
	//DBGPRINT(DEBUG_TRACE, "sg_oplist=%d\n", sg_oplist);
    pdu = coap_new_request(ctx, session, method, &sg_oplist, sg_payload.s, sg_payload.length);
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    DBGPRINT(DEBUG_TRACE, "payload: %s\n", sg_payload.s);

    coap_send(session, pdu);

    free(sg_oplist);
    sg_oplist = NULL;

    if(msgtype == COAP_MESSAGE_CON) {
        wait_message(timeout, pdu->token_length, reqToken);

        if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
            DBGPRINT(DEBUG_TRACE, "from list get response success, rspData=%s\n", rspData);
        } else {
            DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
            free_resp_buffer(reqToken);
            return -1;
        }
        free_resp_buffer(reqToken);
        if (check_gw_search_result(rspData) == 0) {
            if(andlink_ctx_mh->gwip.s != NULL && andlink_ctx_mh->gwip.length >= 0) {
                free(andlink_ctx_mh->gwip.s);
                andlink_ctx_mh->gwip.s = NULL;
                andlink_ctx_mh->gwip.length = 0;
            }
            andlink_ctx_mh->gwip.s = (unsigned char *)malloc(strlen(gwip) + 1);
            memset(andlink_ctx_mh->gwip.s, 0, strlen(gwip) + 1);
            strncpy((char *)(andlink_ctx_mh->gwip.s), (char *)gwip, strlen(gwip));
            
            andlink_ctx_mh->gwip.length = strlen(gwip) + 1;
            
            DBGPRINT(DEBUG_TRACE, "get gw ipaddr success: %s\n", andlink_ctx_mh->gwip.s);
            ret = 0;
        } else {
            DBGPRINT(DEBUG_WARN, "search gw fail\n");
            ret = -1;
        }
        free_resp_buffer(rspData);

    }
    return ret;
}

int coap_ping(coap_context_t *ctx, char *ipaddr) {
    coap_pdu_t  *pdu = NULL;
    coap_address_t dst = { 0 };
    str server = { 0, NULL };
    coap_session_t *session = NULL;
    uint8_t *reqToken = NULL;

    if(ipaddr == NULL || strlen(ipaddr) <= 0) {
        DBGPRINT(DEBUG_ERROR, "ipaddr == NULL, return");
        return -1;
    } 

    DBGPRINT(DEBUG_TRACE, "==>, ipaddr = %s\n", ipaddr);

    server.s = (unsigned char *)ipaddr;
    server.length = strlen((char *)server.s);

    dst.size = resolve_address(&server, &dst.addr.sa);
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 0;

    session = get_session(ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return\n");
        return -1;
    }

    pdu = coap_new_request(ctx, session, 0, NULL, NULL, 0);
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    pingResult = -1;
    coap_send(session, pdu);

    wait_ping_result(5000);

    free_resp_buffer(reqToken);
    if (pingResult == 0) {
        DBGPRINT(DEBUG_TRACE, "get response success,pingResult=%d\n", pingResult);
        return 0;
    } else {
        DBGPRINT(DEBUG_WARN, "get response failure\n");
        return -1;
    }
    return 0;
}

#define QLINK_REQUEST ("qlink/request")
int get_network_config_info(coap_context_t *ctx, str gw_ip, char *deviceMac, char *deviceType) {
    coap_pdu_t  *pdu;
    coap_address_t dst;
    int res;
    static str server;
    str mypayload;
    coap_uri_t myuri;
    method_t method = COAP_REQUEST_POST;
    coap_session_t *session = NULL;
    coap_list_t *myoptlist = NULL;
    cJSON *root = NULL;
    cJSON *item = NULL;
    int resp_code = -1;

    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;

    DBGPRINT(DEBUG_TRACE, "gwip: %s, deviceMac: %s, deviceType: %s==>\n", gw_ip.s, deviceMac, deviceType);

    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen;

    if(gw_ip.s == NULL){
        DBGPRINT(DEBUG_WARN, "gateway ip null\n");
        return -1;
    }
    memset(&myuri, 0, sizeof(coap_uri_t));
    myuri.host.s = gw_ip.s;
    myuri.host.length = strlen((char *)myuri.host.s);
    myuri.path.s = (unsigned char *)QLINK_REQUEST;
    myuri.path.length = strlen((char *)myuri.path.s);
    myuri.port = COAP_DEFAULT_PORT;
    myuri.query.s = NULL;
    myuri.query.length = 0;
    myuri.scheme = COAP_URI_SCHEME_COAP;

    server = myuri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 0;

    session = get_session(ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }

    //build payload ==>
    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "deviceMac", deviceMac);
    cJSON_AddStringToObject(root, "deviceType", deviceType);

    mypayload.s = (unsigned char *)cJSON_Print(root);
    //mypayload.s = "{\"deviceMac\":\"AABBCCDDEEFF\",\"deviceType\":\"30103\"}";
    mypayload.length = strlen((char *)mypayload.s);
    //build payload <==

    DBGPRINT(DEBUG_TRACE, "payload: %s\n", mypayload.s);

    myoptlist = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(myoptlist, 0, sizeof(coap_list_t));
	myoptlist->data[0]=0xff;
	myoptlist->data[1]=0xff;

    if (myuri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(myuri.path.s, myuri.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&myoptlist,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&myoptlist, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_CON;
    pdu = coap_new_request(ctx, session, method, &myoptlist, mypayload.s, mypayload.length);
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);
    coap_send(session, pdu);

    free(myoptlist);
    myoptlist = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);

    if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    if (rspData != NULL && strlen(rspData) > 0) {
        root = cJSON_Parse(rspData);
        if (root != NULL) {
            item = cJSON_GetObjectItem(root, "result");
            if (item != NULL) {
                resp_code = item->valueint;
            }
        }
    }
    free_resp_buffer(rspData);
    if (root) {
        cJSON_Delete(root);
    }
    DBGPRINT(DEBUG_TRACE, "<==, retvalue = %d\n", resp_code);
    return resp_code;
}

#define QLINK_REGIST ("qlink/regist")
/*
device broadcast result that registered from gateway cloud.
return result.
*/
int device_broadcast_regist_result(andlink_context *al_ctx, 
                                    int respCode,
                                    char *respCont,
                                    char *deviceId,
                                    char *deviceType)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    int so_broadcast = 1;
    int res;
    char if5_multcast_ip[32] = {0};
    unsigned char boradcast_ip[8] = ".255";
    char *p = NULL;
    static str server;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *root;
    cJSON *item;
    coap_uri_t uri_dri;
    int result = -1;

    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_dri;
    str local_payload_dri = { 0, NULL };

    const char *encryptKey = NULL;
    const char *decryptKey = NULL;
    unsigned char secretBuffer[20];
    unsigned char *encryptOut;
    unsigned char *decryptOut;
    int secretKey = 1;
    int encryptOutLen = 0;
    int isEncrypted = 0;
    int decryptOutLen = 0;

    if ((NULL != al_ctx) && (NULL != al_ctx->gwToken) && (NULL != al_ctx->deviceToken)) {
        encryptKey = al_ctx->gwToken;
        decryptKey = al_ctx->deviceToken;
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(&uri_dri, 0, sizeof(coap_uri_t));
    /*get multcast ip*/
    memcpy(if5_multcast_ip, al_ctx->localIPAddr, strlen(al_ctx->localIPAddr));
    if (NULL != (p=strrchr(if5_multcast_ip,'.'))){
        memcpy(p, boradcast_ip, strlen((char *)boradcast_ip));
    }
    DBGPRINT(DEBUG_TRACE, "if5_multcast_ip: %s\n", if5_multcast_ip);
    uri_dri.host.s = (unsigned char *)if5_multcast_ip;
    uri_dri.host.length = strlen((char *)uri_dri.host.s);
    uri_dri.port = COAP_DEFAULT_PORT;
    uri_dri.path.s = (unsigned char *)QLINK_REGIST;
    uri_dri.path.length = strlen((char *)QLINK_REGIST);
    uri_dri.query.s = 0;
    uri_dri.query.length = 0;
    uri_dri.scheme = COAP_URI_SCHEME_COAP;

    server = uri_dri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 1;

    session = get_session(al_ctx->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    setsockopt(session->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));
    //just for test
    if (ANDLINK_DEBUG) {
        int resp_code = 1;
        char *resp_cont = "success";
        char *device_Id = "CMCC-30103-F44C70D5E3FE";
        char *device_type = "30103";

        root = cJSON_CreateObject();
        cJSON_AddNumberToObject(root, deviceBroadcastRegKey.respCode_key, resp_code);
        cJSON_AddStringToObject(root, deviceBroadcastRegKey.respCont_key, resp_cont);
        cJSON_AddStringToObject(root, deviceBroadcastRegKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(root, deviceBroadcastRegKey.deviceType_key, device_type);
    } else {
        root = cJSON_CreateObject();
        cJSON_AddNumberToObject(root, deviceBroadcastRegKey.respCode_key, respCode);
        cJSON_AddStringToObject(root, deviceBroadcastRegKey.respCont_key, respCont);
        cJSON_AddStringToObject(root, deviceBroadcastRegKey.deviceId_key, deviceId);
        cJSON_AddStringToObject(root, deviceBroadcastRegKey.deviceType_key, deviceType);
    }

    local_payload_dri.s = (unsigned char *)cJSON_Print(root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_dri.s);
    local_payload_dri.length = strlen((char *)local_payload_dri.s);

    local_oplist_dri = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_dri, 0, sizeof(coap_list_t));
	local_oplist_dri->data[0]=0xff;
	local_oplist_dri->data[1]=0xff;

    if (uri_dri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(uri_dri.path.s, uri_dri.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_dri,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_dri, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_CON;
    if (ENCRYPT_DEBUG &&  secretKey && (encryptOutLen = get_encrypt_payload(local_payload_dri.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_TRACE, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist_dri, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_dri, encryptOut, encryptOutLen);
        isEncrypted = 1;
    } else {
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_dri, local_payload_dri.s, local_payload_dri.length);
    }
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    coap_send(session, pdu);
    free(local_oplist_dri);
    local_oplist_dri = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);

    if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    if (ENCRYPT_DEBUG && isEncrypted && (decryptOutLen = get_decrypt_payload((unsigned char *)rspData, decryptKey, &decryptOut))) {
        root = cJSON_Parse((char *)decryptOut);
    } else {
        root = cJSON_Parse(rspData);
    }

    if (root != NULL) {
        item = cJSON_GetObjectItem(root, "result");
        if (item != NULL) {
            result = item->valueint;
        }
    }
    free_resp_buffer(rspData);
    /*if (rsp_buffer != NULL && strlen(rsp_buffer) > 0) {
        root = cJSON_Parse(rsp_buffer);
        if (root != NULL) {
            item = cJSON_GetObjectItem(root, "result");
            if (item != NULL) {
                result = item->valueint;
            }
        }
    }*/
    DBGPRINT(DEBUG_TRACE, "<==, result = %d\n", result);
    if (root) {
        cJSON_Delete(root);
    }
    return result;
}

#define QLINK_SUCCESS ("qlink/success")
/*
device broadcast qlink success result.
return result.
*/
int device_broadcast_success_result(andlink_context *al_ctx,
    char *deviceMac,
    char *deviceType)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    int so_broadcast = 1;
    int res;
    static str server;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *root = NULL;
    cJSON *item;
    coap_uri_t uri_dri;
    int result = -1;
    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_dri;
    str local_payload_dri = { 0, NULL };

    const char *encryptKey = NULL;
    const char *decryptKey = NULL;
    unsigned char secretBuffer[20];
    unsigned char *encryptOut;
    unsigned char *decryptOut;
    int secretKey = 1;
    int encryptOutLen = 0;
    int isEncrypted = 0;
    int decryptOutLen = 0;

    if ((NULL != al_ctx) && (NULL != al_ctx->gwToken) && (NULL != al_ctx->deviceToken)) {
        encryptKey = al_ctx->gwToken;
        decryptKey = al_ctx->deviceToken;
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey=%s;decryptKey=%s", encryptKey, decryptKey);
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(&uri_dri, 0, sizeof(coap_uri_t));

    uri_dri.host.s = (unsigned char *)MULTCAST_IP;
    uri_dri.host.length = strlen((char *)uri_dri.host.s);
    uri_dri.port = COAP_DEFAULT_PORT;
    uri_dri.path.s = (unsigned char *)QLINK_SUCCESS;
    uri_dri.path.length = strlen((char *)QLINK_SUCCESS);
    uri_dri.query.s = 0;
    uri_dri.query.length = 0;
    uri_dri.scheme = COAP_URI_SCHEME_COAP;

    server = uri_dri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 1;

    session = get_session(al_ctx->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    setsockopt(session->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_mac = "AABBCCDDEEFF";
        char *device_type = "30103";
        root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, deviceBroadcastQlkSsKey.deviceMac_key, device_mac);
        cJSON_AddStringToObject(root, deviceBroadcastQlkSsKey.deviceType_key, device_type);
    } else {
        root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, deviceBroadcastQlkSsKey.deviceMac_key, deviceMac);
        cJSON_AddStringToObject(root, deviceBroadcastQlkSsKey.deviceType_key, deviceType);
    }

    local_payload_dri.s = (unsigned char *)cJSON_Print(root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_dri.s);
    local_payload_dri.length = strlen((char *)local_payload_dri.s);

    local_oplist_dri = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_dri, 0, sizeof(coap_list_t));
	local_oplist_dri->data[0]=0xff;
	local_oplist_dri->data[1]=0xff;

    if (uri_dri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(uri_dri.path.s, uri_dri.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_dri,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_dri, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_CON;

    if (ENCRYPT_DEBUG &&  secretKey && (encryptOutLen = get_encrypt_payload(local_payload_dri.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_TRACE, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist_dri, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_dri, encryptOut, encryptOutLen);
        isEncrypted = 1;
    } else {
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_dri, local_payload_dri.s, local_payload_dri.length);
    }
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    coap_send(session, pdu);
    free(local_oplist_dri);
    local_oplist_dri = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);
    if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    if (ENCRYPT_DEBUG && isEncrypted && (decryptOutLen = get_decrypt_payload((unsigned char *)rspData, decryptKey, &decryptOut))) {
        root = cJSON_Parse((char *)decryptOut);
    } else {
        root = cJSON_Parse(rspData);
    }

    if (root != NULL) {
        item = cJSON_GetObjectItem(root, "result");
        if (item != NULL) {
            result = item->valueint;
        }
    }
    free_resp_buffer(rspData);
    DBGPRINT(DEBUG_TRACE, "<==, result = %d\n", result);
    if (root) {
        cJSON_Delete(root);
    }
    return result;
}

#define QLINK_CGW ("espapi/m2m/qlink/cgw")
#define WEB_URI ("open.home.komect.com")
/*
get cloud gw information.
return result:
success:"cgwAddress";
fail:{"respCode":1000,"respCont":"Authorization failed"}
*/
int device_get_qlink_cgw(andlink_context *al_ctx,
    char *deviceType,
    char *productToken,
    qlink_cgw_response_value *out)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    int so_broadcast = 1;
    int res;
    static str server;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *root;
    coap_uri_t uri_dqc;
    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_dqc;
    str local_payload_dqc = { 0, NULL };

    const char *encryptKey = al_ctx->gwToken;
    const char *decryptKey = al_ctx->deviceToken;
    unsigned char secretBuffer[20];
    unsigned char *encryptOut;
    unsigned char *decryptOut;
    int secretKey = 1;
    int encryptOutLen = 0;
    int isEncrypted = 0;
    int decryptOutLen = 0;
    int gRes = -2;

    if ((NULL != al_ctx) && (NULL != al_ctx->gwToken) && (NULL != al_ctx->deviceToken)) {
        encryptKey = al_ctx->gwToken;
        decryptKey = al_ctx->deviceToken;
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey=%s;decryptKey=%s", encryptKey, decryptKey);
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(&uri_dqc, 0, sizeof(coap_uri_t));

    uri_dqc.host.s = (unsigned char *)WEB_URI;
    uri_dqc.host.length = strlen((char *)uri_dqc.host.s);
    uri_dqc.port = COAP_DEFAULT_PORT;
    uri_dqc.path.s = (unsigned char *)QLINK_CGW;
    uri_dqc.path.length = strlen((char *)QLINK_CGW);
    uri_dqc.query.s = 0;
    uri_dqc.query.length = 0;
    uri_dqc.scheme = COAP_URI_SCHEME_COAP;

    server = uri_dqc.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 1;

    session = get_session(al_ctx->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    setsockopt(session->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));
    //just for test
    if (ANDLINK_DEBUG) {
        char *product_token = "1ImttzrB9t3aShra";
        char *device_type = "30103";
        root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, deviceBroadcastQlkCgwKey.deviceType_key, device_type);
        cJSON_AddStringToObject(root, deviceBroadcastQlkCgwKey.productToken_key, product_token);
    } else {
        root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, deviceBroadcastQlkCgwKey.deviceType_key, deviceType);
        cJSON_AddStringToObject(root, deviceBroadcastQlkCgwKey.productToken_key, productToken);
    }

    local_payload_dqc.s = (unsigned char *)cJSON_Print(root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_dqc.s);
    local_payload_dqc.length = strlen((char *)local_payload_dqc.s);

    local_oplist_dqc = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_dqc, 0, sizeof(coap_list_t));
	local_oplist_dqc->data[0]=0xff;
	local_oplist_dqc->data[1]=0xff;

    if (uri_dqc.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(uri_dqc.path.s, uri_dqc.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_dqc,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_dqc, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_CON;

    if (ENCRYPT_DEBUG &&  secretKey && (encryptOutLen = get_encrypt_payload(local_payload_dqc.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_TRACE, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist_dqc, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_dqc, encryptOut, encryptOutLen);
        isEncrypted = 1;
    } else {
        pdu = coap_new_request(al_ctx->ctx, session, method, &local_oplist_dqc, local_payload_dqc.s, local_payload_dqc.length);
    }
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    coap_send(session, pdu);
    free(local_oplist_dqc);
    local_oplist_dqc = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);
    if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    //response is encrypted,need decrypt firstly.
    if (ENCRYPT_DEBUG && isEncrypted && (decryptOutLen = get_decrypt_payload((unsigned char *)rspData, decryptKey, &decryptOut))) {
        gRes = get_qlink_cgw_result((char *)decryptOut, &out);
    } else {
        gRes = get_qlink_cgw_result(rspData, &out);
    }
    free_resp_buffer(rspData);

    if (gRes == CLIENT_STATUS_SUCCESS) {
        DBGPRINT(DEBUG_TRACE, "get qlink cgw response success,cgwAddress = %s\n", out->cgwAddress_value);
        return 0;
    } else {
        return -1;
    }
}



/* roaming part begin*/
int device_roaming_inform(gw_rep_cmd_roaming_inform *infoData)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    int so_broadcast = 1;
    int res;
    static str server;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *roaming_inform_root;
    cJSON *roaming_inform_data_root;
    cJSON *roaming_inform_sta_root;
    cJSON *roaming_inform_Qos_root;

    coap_uri_t uri_dri;

    //just test
    //const char *tempKey = "uPe72cRqYixBxMZh";
    const char *encryptKey = NULL;
    int secretKey = 1;
    unsigned char secretBuffer[2];
    unsigned char *encryptOut;
    int encryptOutLen = 0;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_dri;
    str local_payload_dri = { 0, NULL };

    if (NULL == andlink_ctx_mh) {
        DBGPRINT(DEBUG_TRACE, "==>andlink_ctx is null\n");
        return 0;
    }

    if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
        encryptKey = andlink_ctx_mh->gwToken;
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey=%s", encryptKey);
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(&uri_dri, 0, sizeof(coap_uri_t));

    uri_dri.host.s = (unsigned char *)MULTCAST_IP;
    uri_dri.host.length = strlen((char *)uri_dri.host.s);
    uri_dri.port = COAP_DEFAULT_PORT;
    uri_dri.path.s = (unsigned char *)INFORM_PATH;
    uri_dri.path.length = strlen((char *)INFORM_PATH);
    uri_dri.query.s = 0;
    uri_dri.query.length = 0;
    uri_dri.scheme = COAP_URI_SCHEME_COAP;

    server = uri_dri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 1;

    session = get_session(andlink_ctx_mh->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    setsockopt(session->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_Id = "CMCC-30103-F44C70D5E3FE";
        char *eventType = "STA_LOWQUALITY";
        int timestamp = 734354788;
        char *macAddress = "01:22:33:44:55:66";
        char *radio = "2.4G";
        char *rssi = "-60";
        int channel = 1;
        char *frequencyWidth = "20M";
        int packetLoss = 10;
        int retryRatio = -1;
        int xIndex = -1;
        //add first level data
        roaming_inform_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_inform_root, deviceRoamInformReqKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(roaming_inform_root, deviceRoamInformReqKey.eventType_key, eventType);
        cJSON_AddNumberToObject(roaming_inform_root, deviceRoamInformReqKey.timeStamp_key, timestamp);
        //add second level data
        roaming_inform_sta_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.macAddress_key, macAddress);
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.radio_key, radio);
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.RSSI_key, rssi);
        cJSON_AddNumberToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.channel_key, channel);
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.frequencyWidth_key, frequencyWidth);
        //QOS object
        roaming_inform_Qos_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(roaming_inform_Qos_root, deviceRoamInformReqQosKey.packetLoss_key, packetLoss);
        cJSON_AddNumberToObject(roaming_inform_Qos_root, deviceRoamInformReqQosKey.retryRatio_key, retryRatio);
        cJSON_AddNumberToObject(roaming_inform_Qos_root, deviceRoamInformReqQosKey.xIndex_key, xIndex);
        cJSON_AddItemToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.QOS_key, roaming_inform_Qos_root);

        //add STA info to data part
        roaming_inform_data_root = cJSON_CreateObject();
        cJSON_AddItemToObject(roaming_inform_data_root, deviceRoamInformReqDataKey.sta_key, roaming_inform_sta_root);

        //add data part
        cJSON_AddItemToObject(roaming_inform_root, deviceRoamInformReqKey.data_key, roaming_inform_data_root);
    }
    else {
        // get parameter from wifi
        DBGPRINT(DEBUG_TRACE, "send wf data...\n");
        char *device_Id = "CMCC-30103-F44C70D5E3FE";//to get
        //add first level data
        roaming_inform_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_inform_root, deviceRoamInformReqKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(roaming_inform_root, deviceRoamInformReqKey.eventType_key, infoData->eventType);
        cJSON_AddNumberToObject(roaming_inform_root, deviceRoamInformReqKey.timeStamp_key, infoData->timestamp);
        //add second level data
        roaming_inform_sta_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.macAddress_key, infoData->macAddress);
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.radio_key, infoData->radio);
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.RSSI_key, infoData->RSSI);
        cJSON_AddNumberToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.channel_key, infoData->channel);
        cJSON_AddStringToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.frequencyWidth_key, infoData->frequencyWidth);
        //QOS object
        roaming_inform_Qos_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(roaming_inform_Qos_root, deviceRoamInformReqQosKey.packetLoss_key, infoData->packetLoss);
        cJSON_AddNumberToObject(roaming_inform_Qos_root, deviceRoamInformReqQosKey.retryRatio_key, infoData->retryRatio);
        cJSON_AddNumberToObject(roaming_inform_Qos_root, deviceRoamInformReqQosKey.xIndex_key, infoData->xIndex);
        cJSON_AddItemToObject(roaming_inform_sta_root, deviceRoamInformReqDataKey.QOS_key, roaming_inform_Qos_root);

        //add STA info to data part
        roaming_inform_data_root = cJSON_CreateObject();
        cJSON_AddItemToObject(roaming_inform_data_root, deviceRoamInformReqDataKey.sta_key, roaming_inform_sta_root);

        //add data part
        cJSON_AddItemToObject(roaming_inform_root, deviceRoamInformReqKey.data_key, roaming_inform_data_root);
    }

    local_payload_dri.s = (unsigned char *)cJSON_Print(roaming_inform_root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_dri.s);
    local_payload_dri.length = strlen((char *)local_payload_dri.s);

    local_oplist_dri = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_dri, 0, sizeof(coap_list_t));
	local_oplist_dri->data[0]=0xff;
	local_oplist_dri->data[1]=0xff;

    if (uri_dri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(uri_dri.path.s, uri_dri.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_dri,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_dri, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_NON;
    if (ENCRYPT_DEBUG && (secretKey == 1) && (encryptOutLen = get_encrypt_payload(local_payload_dri.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_INFO, "after encrypt len = %d\n",encryptOutLen);
        coap_insert(&local_oplist_dri, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(andlink_ctx_mh->ctx, session, method, &local_oplist_dri, encryptOut, encryptOutLen);
    } else {
        pdu = coap_new_request(andlink_ctx_mh->ctx, session, method, &local_oplist_dri, local_payload_dri.s, local_payload_dri.length);
    }

    coap_send(session, pdu);

    free(local_oplist_dri);
    local_oplist_dri = NULL;

    return 0;
}

int device_request_roaming(gw_rep_cmd_roaming_inform *infoData, int **out)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    int res;
    static str server;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *request_roaming_root;
    cJSON *request_roaming_data_root;

    coap_uri_t local_uri_rr;

    const char *encryptKey = NULL;
    int secretKey = 1;
    unsigned char secretBuffer[2];
    unsigned char *encryptOut;
    int encryptOutLen = 0;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_rr;
    str local_payload_rr = { 0, NULL };
    char *rspData;
    int ready = 0;
    uint8_t *reqToken = NULL;
    int respRes = -1;

    if (NULL == andlink_ctx_mh) {
        DBGPRINT(DEBUG_TRACE, "==>andlink_ctx is null\n");
        return 0;
    }

    if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
        encryptKey = andlink_ctx_mh->gwToken;
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey=%s", encryptKey);
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(&local_uri_rr, 0, sizeof(coap_uri_t));
    char *remoteIp = "192.168.1.110";//to get
    local_uri_rr.host.s = (unsigned char *)remoteIp;

    local_uri_rr.host.length = strlen((char *)local_uri_rr.host.s);
    local_uri_rr.port = PORT;//to verify port
    local_uri_rr.path.s = (unsigned char *)REQUEST_ROAMING_PATH;
    local_uri_rr.path.length = strlen((char *)REQUEST_ROAMING_PATH);
    local_uri_rr.query.s = 0;
    local_uri_rr.query.length = 0;
    local_uri_rr.scheme = COAP_URI_SCHEME_COAP;

    server = local_uri_rr.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(PORT);//to verify port
    dst.enable_broadcast = 0;

    session = get_session(andlink_ctx_mh->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_Id = "CMCC-30103-F44C70D5E3FE";
        char *macAddress = "01:22:33:44:55:66";
        char *radio = "2.4G";
        char *rssi = "-60";
        int channel = 1;
        char *frequencyWidth = "20M";

        //add first level data
        request_roaming_root = cJSON_CreateObject();
        cJSON_AddStringToObject(request_roaming_root, deviceRoamInformReqKey.deviceId_key, device_Id);

        //add second level data
        request_roaming_data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.macAddress_key, macAddress);
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.radio_key, radio);
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.RSSI_key, rssi);
        cJSON_AddNumberToObject(request_roaming_data_root, deviceRoamInformReqDataKey.channel_key, channel);
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.frequencyWidth_key, frequencyWidth);

        //add data part
        cJSON_AddItemToObject(request_roaming_root, deviceRoamInformReqKey.data_key, request_roaming_data_root);
    } else {
        //get parameter from wifi
        char *device_Id = "CMCC-30103-F44C70D5E3FE";
        //add first level data
        request_roaming_root = cJSON_CreateObject();
        cJSON_AddStringToObject(request_roaming_root, deviceRoamInformReqKey.deviceId_key, device_Id);

        //add second level data
        request_roaming_data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.macAddress_key, infoData->macAddress);
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.radio_key, infoData->radio);
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.RSSI_key, infoData->RSSI);
        cJSON_AddNumberToObject(request_roaming_data_root, deviceRoamInformReqDataKey.channel_key, infoData->channel);
        cJSON_AddStringToObject(request_roaming_data_root, deviceRoamInformReqDataKey.frequencyWidth_key, infoData->frequencyWidth);

        //add data part
        cJSON_AddItemToObject(request_roaming_root, deviceRoamInformReqKey.data_key, request_roaming_data_root);
    }

    local_payload_rr.s = (unsigned char *)cJSON_Print(request_roaming_root);
    DBGPRINT(DEBUG_TRACE, "payload.s is:%s\n", local_payload_rr.s);
    local_payload_rr.length = strlen((char *)local_payload_rr.s);

    local_oplist_rr = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_rr, 0, sizeof(coap_list_t));
	local_oplist_rr->data[0]=0xff;
	local_oplist_rr->data[1]=0xff;

    if (local_uri_rr.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(local_uri_rr.path.s, local_uri_rr.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_rr,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_rr, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_CON;
    if (ENCRYPT_DEBUG && (secretKey == 1) && (encryptOutLen = get_encrypt_payload(local_payload_rr.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_INFO, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist_rr, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(andlink_ctx_mh->ctx, session, method, &local_oplist_rr, encryptOut, encryptOutLen);
    } else {
        pdu = coap_new_request(andlink_ctx_mh->ctx, session, method, &local_oplist_rr, local_payload_rr.s, local_payload_rr.length);
    }
    reqToken = (uint8_t *)malloc(pdu->token_length + 1);
    memset(reqToken, 0, pdu->token_length + 1);
    memcpy(reqToken, pdu->token, pdu->token_length);

    coap_send(session, pdu);
    free(local_oplist_rr);
    local_oplist_rr = NULL;

    wait_message(WAIT_RESP_TIMEOUT, pdu->token_length, reqToken);
    if ((ready = coap_response_data_get(pdu->token_length, reqToken, &rspData))>0) {
        DBGPRINT(DEBUG_TRACE, "from list get response success,rspData=%s\n", rspData);
    } else {
        DBGPRINT(DEBUG_WARN, "get rspData fail...\n");
        free_resp_buffer(reqToken);
        return -1;
    }
    free_resp_buffer(reqToken);
    respRes = get_roaming_req_result(rspData,out);
    if (NULL != out) {
        if (respRes == CLIENT_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "return success out value is:%d\n", **out);
        } else {
            DBGPRINT(DEBUG_WARN, "return failure out value is:%d\n", **out);
        }
    }
    free_resp_buffer(rspData);
    if (ready) {
        DBGPRINT(DEBUG_TRACE, "get response success,respRes=%d\n", respRes);
    } else {
        DBGPRINT(DEBUG_WARN, "get response failure\n");
    }
    if (respRes < 0) {
        return -1;
    } else {
        return 0;
    }
}


int device_roaming_result_inform(gw_rep_cmd_roaming_inform *infoData)
{
    coap_pdu_t  *pdu;
    coap_session_t *session = NULL;
    coap_address_t dst;
    int so_broadcast = 1;
    int res;
    static str server;
    method_t method = COAP_REQUEST_POST;
    //json data
    cJSON *roaming_result_inform_root;
    cJSON *roaming_result_inform_data_root;

    const char *encryptKey = NULL;
    int secretKey = 0;
    unsigned char secretBuffer[2];
    unsigned char *encryptOut;
    int encryptOutLen = 0;

    coap_uri_t uri_drri;

#define BUFSIZE 40
    unsigned char _buf[BUFSIZE];
    unsigned char *buf = _buf;
    size_t buflen = 0;

    coap_list_t *local_oplist_drri;
    str local_payload_drri = { 0, NULL };

    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (NULL == andlink_ctx_mh) {
        DBGPRINT(DEBUG_TRACE, "==>andlink_ctx is null\n");
        return 0;
    }

    if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
        encryptKey = andlink_ctx_mh->gwToken;
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey=%s", encryptKey);
    } else {
        DBGPRINT(DEBUG_TRACE, "==>get encryptKey/decryptKey fail...");
        secretKey = 0;
    }

    memset(&uri_drri, 0, sizeof(coap_uri_t));

    uri_drri.host.s = (unsigned char *)MULTCAST_IP;
    uri_drri.host.length = strlen((char *)uri_drri.host.s);
    uri_drri.port = COAP_DEFAULT_PORT;
    uri_drri.path.s = (unsigned char *)INFORM_PATH;
    uri_drri.path.length = strlen((char *)INFORM_PATH);
    uri_drri.query.s = 0;
    uri_drri.query.length = 0;
    uri_drri.scheme = COAP_URI_SCHEME_COAP;

    server = uri_drri.host;

    res = resolve_address(&server, &dst.addr.sa);
    dst.size = res;
    dst.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    dst.enable_broadcast = 1;

    session = get_session(andlink_ctx_mh->ctx, 0, 0, 1, &dst, 0, 0, 0);
    if (NULL == session) {
        DBGPRINT(DEBUG_WARN, "get session fail,return");
        return -1;
    }

    setsockopt(session->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));
    //just for test
    if (ANDLINK_DEBUG) {
        char *device_Id = "CMCC-30103-F44C70D5E3FE";
        char *eventType = "STA_ONLINE/STA_REFUSED";
        int timestamp = 734354788;
        char *macAddress = "01:22:33:44:55:66";

        //add first level data
        roaming_result_inform_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_result_inform_root, deviceRoamInformReqKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(roaming_result_inform_root, deviceRoamInformReqKey.eventType_key, eventType);
        cJSON_AddNumberToObject(roaming_result_inform_root, deviceRoamInformReqKey.timeStamp_key, timestamp);
        //add second level data
        roaming_result_inform_data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_result_inform_data_root, deviceRoamInformReqDataKey.macAddress_key, macAddress);

        //add data part
        cJSON_AddItemToObject(roaming_result_inform_root, deviceRoamInformReqKey.data_key, roaming_result_inform_data_root);
    } else {
        // get parameter from wifi
        char *device_Id = "CMCC-30103-F44C70D5E3FE";//to get

        //add first level data
        roaming_result_inform_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_result_inform_root, deviceRoamInformReqKey.deviceId_key, device_Id);
        cJSON_AddStringToObject(roaming_result_inform_root, deviceRoamInformReqKey.eventType_key, infoData->eventType);
        cJSON_AddNumberToObject(roaming_result_inform_root, deviceRoamInformReqKey.timeStamp_key, infoData->timestamp);
        //add second level data
        roaming_result_inform_data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(roaming_result_inform_data_root, deviceRoamInformReqDataKey.macAddress_key, infoData->macAddress);

        //add data part
        cJSON_AddItemToObject(roaming_result_inform_root, deviceRoamInformReqKey.data_key, roaming_result_inform_data_root);
    }

    local_payload_drri.s = (unsigned char *)cJSON_Print(roaming_result_inform_root);
    DBGPRINT(DEBUG_TRACE, "test payload.s is:%s\n", local_payload_drri.s);
    local_payload_drri.length = strlen((char *)local_payload_drri.s);

    local_oplist_drri = (coap_list_t *)malloc(sizeof(coap_list_t)+2);
    memset(local_oplist_drri, 0, sizeof(coap_list_t));
	local_oplist_drri->data[0]=0xff;
	local_oplist_drri->data[1]=0xff;

    if (uri_drri.path.length) {
        buflen = BUFSIZE;
        res = coap_split_path(uri_drri.path.s, uri_drri.path.length, buf, &buflen);

        while (res--) {
            coap_insert(&local_oplist_drri,
                new_option_node(COAP_OPTION_URI_PATH,
                    coap_opt_length(buf),
                    coap_opt_value(buf)));

            buf += coap_opt_size(buf);
        }
    }
    coap_insert(&local_oplist_drri, new_option_node(COAP_OPTION_CONTENT_FORMAT, 0, 0));
    msgtype = COAP_MESSAGE_NON;
    if (ENCRYPT_DEBUG && (secretKey == 1) && (encryptOutLen = get_encrypt_payload(local_payload_drri.s, encryptKey, &encryptOut))) {
        DBGPRINT(DEBUG_INFO, "after encrypt len = %d\n", encryptOutLen);
        coap_insert(&local_oplist_drri, new_option_node(SECRET_KEY, coap_encode_var_bytes(secretBuffer, secretKey), secretBuffer));
        pdu = coap_new_request(andlink_ctx_mh->ctx, session, method, &local_oplist_drri, encryptOut, encryptOutLen);
    } else {
        pdu = coap_new_request(andlink_ctx_mh->ctx, session, method, &local_oplist_drri, local_payload_drri.s, local_payload_drri.length);
    }

    coap_send(session, pdu);

    free(local_oplist_drri);
    local_oplist_drri = NULL;

    return 0;
}

int device_control_init(coap_context_t *ctx) {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    coap_client_init(ctx);

    return 0;
}
