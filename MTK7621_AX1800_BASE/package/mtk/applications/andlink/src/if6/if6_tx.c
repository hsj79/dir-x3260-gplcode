#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <if6_tx.h>
#include <cJSON.h>
#include "device_control.h"
#include <if6_session.h>
#include <utils.h>
#include <time.h>
#include <string.h>
#include "../md5/md5.h"
#include <sys/file.h>

/**************************************************CJSON KEY-VALUE**************************************************/
const if6_dev_online_request_key if6_deviceOnlineReqKey =
{ "RPCMethod","DevRND","deviceId","deviceMac","deviceType","firmwareVersion","softwareVersion","PPPOEuser","WorkingMode","ipAddress","timestamp","XData" };

const if6_dev_online_req_xdata_key if6_deviceOnlineXdataKey =
{ "deviceVendor","deviceModel","deviceMac","deviceSn","FlashSize","RamSize","apUplinkType","radio5","SyncCode" };

const if6_dev_register_request_key if6_deviceAuthKey =
{"RPCMethod","MAC","CheckSN"};

const if6_dev_heartbeat_request_key if6_heartbeatKey =
{"RPCMethod","MAC","IPAddr"};

const if6_dev_plugin_response_key if6_plugin_Resp_Key =
{"respCode","DevRND"};

const if6_dev_common_response_key if6_common_Resp_Key =
{"ID","respCode","restCont"};

const if6_dev_tx_inform_key if6_send_inform_key =
{"RPCMethod","MAC","deviceId", "eventType","timestamp","data"};

const if6_dev_tx_inform_data_key if6_send_inform_data_key =
{"respCode","restCont"};

int g_is_sending_online_data = 0;//标识是否是正在发送UDP boot，规避偶现同一时间发送两次而平台不回复时出现Aborted进程退出

/**************************************************Common Funcation API********************************************/
int if6_waiting_rsp(
    IN unsigned long msec,
    IN if6_rsp_type rsp_type, 
    IN tcp_udp_status_t tcp_udp_type,
    OUT response_data_node_t *first_prsp_node) {
    time_t now, start = get_timestamp();
    DBGPRINT(DEBUG_TRACE,"==>\n");
    do {
        now = get_timestamp();
        if(if6_get_rsp(rsp_type, tcp_udp_type, first_prsp_node) == 0) {
            return 0;
        }
        usleep(50*1000);//sleep 50ms
    }while(now - start < (msec / 1000));

    return -1;
}
/**************************************************Funcation API**************************************************/
/**********************************************Send Online Request API********************************************/
static int if6_recv_online_rsp(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    int len = 0;
    if6_rsp_status ret = if6_rsp_timeout;
    char *ptemp = NULL;
    char obj_char = ':';

    DBGPRINT(DEBUG_TRACE,"==>\n");

    pfirst_rsp_node = malloc(sizeof(response_data_node_t));
    if (pfirst_rsp_node == NULL) {
        DBGPRINT(DEBUG_ERROR, "malloc buffer fail!\n");
        return -1;
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));

    if (if6_waiting_rsp(WAIT_ONLINE_RESP_TIMEOUT, if6_online_rsp, tcp_udp_type, pfirst_rsp_node) == 0) {
        /*case1: success respnse */
        if (pfirst_rsp_node->rsp_status == if6_rsp_success) {
            if (NULL != pfirst_rsp_node->payload) {
                DBGPRINT(DEBUG_TRACE, "response: %s\n", pfirst_rsp_node->payload);
                free(pfirst_rsp_node->payload);
                pfirst_rsp_node->payload = NULL;
            }
            /*add by T&W, step 2.1: send online data to if5 when if6 online success*/
            if (UDP == tcp_udp_type) {
                if6_online_send_data_to_if5(al_ctx, UDP);
            }
            if (UDP == tcp_udp_type)
                if6_get_rsp(if6_clear_all, tcp_udp_type, pfirst_rsp_node);//clear rsp queue
            /*3.1: parse the response*/

            DBGPRINT(DEBUG_INFO, "online encrypt: %d\n", pfirst_rsp_node->node.online_rsp.encrypt_value);
            
            if (TCP == tcp_udp_type &&  al_ctx->if6_tcp_crypto != pfirst_rsp_node->node.online_rsp.encrypt_value) {
                al_ctx->if6_tcp_crypto = pfirst_rsp_node->node.online_rsp.encrypt_value;
                if (al_ctx->if6_tcp_crypto == 1 ) {
                    if(al_ctx->if6_crypto_key){
                       DBGPRINT(DEBUG_TRACE, " if6 crypto key : %s!\n", al_ctx->if6_crypto_key);
                    } else {
                       DBGPRINT(DEBUG_WARN, " if6 crypto key is NULL\n");
                    }
                }else {
                    DBGPRINT(DEBUG_TRACE, "plaintext, no need crypt key!\n");
                    if (al_ctx->if6_crypto_key){
                        free(al_ctx->if6_crypto_key);
                        al_ctx->if6_crypto_key = NULL;
                    }
                }
            }else if (UDP == tcp_udp_type && al_ctx->if6_udp_crypto != pfirst_rsp_node->node.online_rsp.encrypt_value ) {
                al_ctx->if6_udp_crypto = pfirst_rsp_node->node.online_rsp.encrypt_value;
#ifdef UDP_DAT_ENC				
                if (al_ctx->if6_udp_crypto == 1 ) {
                    if(al_ctx->if6_crypto_key){
                       DBGPRINT(DEBUG_TRACE, " if6 crypto key : %s!\n", al_ctx->if6_crypto_key);
                    } else {
                       DBGPRINT(DEBUG_WARN, " if6 crypto key is NULL\n");
                    }
                }else {
                    DBGPRINT(DEBUG_TRACE, "plaintext, no need crypt key!\n");
                    if (al_ctx->if6_crypto_key){
                        free(al_ctx->if6_crypto_key);
                        al_ctx->if6_crypto_key = NULL;
                    }
                }	
#endif	
				
            }else {
                DBGPRINT(DEBUG_WARN, "tcp_udp_type: %d\n", tcp_udp_type);
            }
            
            if (pfirst_rsp_node->node.online_rsp.challengecode_value && strlen(pfirst_rsp_node->node.online_rsp.challengecode_value) == 16) {
                DBGPRINT(DEBUG_INFO, "challengecode(len:%d): %s\n", 
                strlen(pfirst_rsp_node->node.online_rsp.challengecode_value) ,
                pfirst_rsp_node->node.online_rsp.challengecode_value);
                strncpy(al_ctx->challengecode, pfirst_rsp_node->node.online_rsp.challengecode_value, 16);

                if (pfirst_rsp_node->node.online_rsp.challengecode_value) {
                    free(pfirst_rsp_node->node.online_rsp.challengecode_value);
                    pfirst_rsp_node->node.online_rsp.challengecode_value = NULL;
                }
            } else {
                DBGPRINT(DEBUG_TRACE, "challengecode ERROR, len: %d, str: %s\n", 
                    strlen(pfirst_rsp_node->node.online_rsp.challengecode_value),
                    pfirst_rsp_node->node.online_rsp.challengecode_value);
            }
            ret = if6_rsp_success;
        } 
        /*case2:  fail respnse rescode = -5*/
        else if(pfirst_rsp_node->rsp_status == if6_rsp_fail
            && pfirst_rsp_node->node.online_rsp.respCode_value == if6_rsp_re_connect
            && pfirst_rsp_node->node.online_rsp.serverip_value) {

            DBGPRINT(DEBUG_WARN, "get fail response\n");

            len = strlen(pfirst_rsp_node->node.online_rsp.serverip_value);

            ptemp = strchr(pfirst_rsp_node->node.online_rsp.serverip_value, obj_char);
            DBGPRINT(DEBUG_OFF, "server port(str): %s\n", ptemp);

            if (0 != ptemp) {

                if (UDP == tcp_udp_type) {
                    al_ctx->if6_udp_serverport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_TRACE, "UDP server port(num): %d\n", al_ctx->if6_udp_serverport);
                } else if (TCP == tcp_udp_type) {
                    al_ctx->if6_tcp_serverport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_TRACE, "TCP server port(num): %d\n", al_ctx->if6_tcp_serverport);
                }

                if (al_ctx->if6_serverip != NULL) {
                    free(al_ctx->if6_serverip);
                    al_ctx->if6_serverip = NULL;
                }
                al_ctx->if6_serverip = malloc(len + 1);
                if (al_ctx->if6_serverip == NULL) {
                    perror("malloc fail");
                    return -1;
                }
                memset(al_ctx->if6_serverip, 0, len + 1);

                *ptemp = '\0';
                len = strlen(pfirst_rsp_node->node.online_rsp.serverip_value);

                memcpy(al_ctx->if6_serverip, pfirst_rsp_node->node.online_rsp.serverip_value, len + 1);
                DBGPRINT(DEBUG_TRACE, "server IP: %s\n", al_ctx->if6_serverip);
                if (pfirst_rsp_node->node.online_rsp.serverip_value) {
                    free(pfirst_rsp_node->node.online_rsp.serverip_value);
                    pfirst_rsp_node->node.online_rsp.serverip_value= NULL;
                }

                ret = pfirst_rsp_node->node.online_rsp.respCode_value;
            } else {
                ret = if6_rsp_invalid;
            }

            if (pfirst_rsp_node->node.online_rsp.respcont_value) {
                DBGPRINT(DEBUG_TRACE, "respcnt : %s\n", pfirst_rsp_node->node.online_rsp.respcont_value);
                free(pfirst_rsp_node->node.online_rsp.respcont_value);
                pfirst_rsp_node->node.online_rsp.respcont_value = NULL;
            }
        }
        /*case3: invalide response*/
        else {
            DBGPRINT(DEBUG_WARN, "get response invalide\n");
            ret = if6_rsp_timeout;
        }
    }

    else {
        DBGPRINT(DEBUG_WARN, "can not get online response\n");

        ret = if6_rsp_timeout;
    }

    if (pfirst_rsp_node != NULL) {
        if(pfirst_rsp_node->payload != NULL) {
            free(pfirst_rsp_node->payload);
            pfirst_rsp_node->payload = NULL;
        }

        if (pfirst_rsp_node->node.online_rsp.respcont_value != NULL) {
            free(pfirst_rsp_node->node.online_rsp.respcont_value);
            pfirst_rsp_node->node.online_rsp.respcont_value = NULL;

        }

        if (pfirst_rsp_node->node.online_rsp.challengecode_value!= NULL) {
            free(pfirst_rsp_node->node.online_rsp.challengecode_value);
            pfirst_rsp_node->node.online_rsp.challengecode_value = NULL;
        }

        if (pfirst_rsp_node->node.online_rsp.serverip_value!= NULL) {
            free(pfirst_rsp_node->node.online_rsp.serverip_value);
            pfirst_rsp_node->node.online_rsp.serverip_value = NULL;
        }

        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    return ret;
}

static char *gen_devrnd( char buf[33] )
{
    char *p = buf;
    int n;
    for( n = 0; n < 16; ++n ) {
        int b = rand()%255;
        sprintf( p, "%02x",b );
        p += 2;
    }
    printf("\n");
    *p = 0;
    
    DBGPRINT(DEBUG_TRACE, "RANDOM(HEX): %s\n", buf);
    
    return buf;
}


static int if6_send_online_data(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
    int ret;
    cJSON *online_root;
    cJSON *xData_root;

    char *rpc_method = "boot";
    int time_stamp = get_timestamp();

    device_online_request_xdata_value xdata = {0};
    unsigned char *payload_data;

	char szWanProto[16] = {0};
	char szPPPOEuser[32] = {0};
	char szNetworkMode[32] = {0};

    DBGPRINT(DEBUG_TRACE,"==>\n");
    
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }

	ucix_get("network.wan.username", szPPPOEuser, sizeof(szPPPOEuser));
	ucix_get("network.wan.proto", szWanProto, sizeof(szWanProto));
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	al_ctx->PPPOEuser = (char *)malloc(sizeof(szPPPOEuser));
	memset(al_ctx->PPPOEuser, 0, sizeof(szPPPOEuser));

	if(strcmp(szWanProto, "pppoe") == 0 && strcmp(szNetworkMode, "router") == 0)
	{
		free(al_ctx->PPPOEuser);
		al_ctx->PPPOEuser = (char *)malloc(sizeof(szPPPOEuser));
		snprintf(al_ctx->PPPOEuser, sizeof(szPPPOEuser), "%s", szPPPOEuser);
	}
	else
	{
		snprintf(al_ctx->PPPOEuser, sizeof("\0"), "%s", "\0");
	}
	//repeater模式没有要求，暂定和桥模式一样设为0
	if(strcmp(szNetworkMode, "router") == 0)
	{
		al_ctx->workingmode = 1;
	}
	else
	{
		al_ctx->workingmode = 0;
	}
    
    xdata.deviceVendor = al_ctx->deviceVendor;
    xdata.deviceModel = al_ctx->deviceModel;
    xdata.deviceSn = al_ctx->deviceSn;
	xdata.FlashSize = ANDLINK_FLASHSIZE;
	xdata.RamSize = ANDLINK_RAMSIZE;
    xdata.apUplinkType = al_ctx->apUplinkType;
    xdata.radio5 = al_ctx->radio5;
    xdata.syncCode = al_ctx->syncCode;
    xdata.deviceMac = al_ctx->deviceMac;
    
    online_root = cJSON_CreateObject();
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.rpcmethod_key, rpc_method);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.devrnd_key, al_ctx->if6_devrnd);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.deviceId_key, al_ctx->deviceID);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.deviceMac_key, al_ctx->deviceMac);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.deviceType_key, al_ctx->deviceType);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.firmwareVersion_key, al_ctx->firmVersion);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.softwareVersion_key, al_ctx->swVersion);
	cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.PPPOEuser, al_ctx->PPPOEuser);
	cJSON_AddNumberToObject(online_root, if6_deviceOnlineReqKey.WorkingMode, al_ctx->workingmode);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.ipAddress_key, al_ctx->localIPAddr);
    cJSON_AddNumberToObject(online_root, if6_deviceOnlineReqKey.timestamp_key, time_stamp);

    xData_root = cJSON_CreateObject();
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.deviceVendor_key, xdata.deviceVendor);
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.deviceModel_key, xdata.deviceModel);
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.deviceSn_key, xdata.deviceSn);
	cJSON_AddNumberToObject(xData_root, if6_deviceOnlineXdataKey.FlashSize, xdata.FlashSize);
	cJSON_AddNumberToObject(xData_root, if6_deviceOnlineXdataKey.RamSize, xdata.RamSize);
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.apUplinkType_key, xdata.apUplinkType);
    cJSON_AddNumberToObject(xData_root, if6_deviceOnlineXdataKey.radio5_key, xdata.radio5);
    //cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.SyncCode_key, xdata.syncCode);//if6 udp boot no need to send syncCode

    cJSON_AddItemToObject(online_root, if6_deviceOnlineReqKey.XData_key, xData_root);

    payload_data = (unsigned char *)cJSON_Print(online_root);

    DBGPRINT(DEBUG_INFO,"payload data is:%s\n", payload_data);
    
    if (tcp_udp_type == TCP || tcp_udp_type ==UDP) {
        /*step3.3 send data*/
        ret = if6_send_request((unsigned char *)payload_data, strlen((char *)payload_data), tcp_udp_type);
    } else {
        DBGPRINT(DEBUG_ERROR, "tcp_udp_type IS ERROE!\n");

        ret = -1;
    }

    if (NULL != online_root) {
        cJSON_Delete(online_root);
    }
    free(al_ctx->PPPOEuser);
    return ret;
}

//解释if5的online地址，先写一个固定的地址（从UCI中读取），从服务器中获取online地址暂未实现
static int parse_if5_online_gwAddress(char *ip, int *port)
{
    char szgwAddrUCI[64] = "https://cgw.komect.com:443";
    char tmp_ip[32] = {0};
    char tmpBuff[128] = {0};
    char *pchar;
    int cnt=3, index=1, i=0, j=0;
    struct hostent *hp;
    char *pSavePtr = NULL;//,&pSavePtr
    
    ucix_get("andlink.andlink.if5_online_gwAddress", szgwAddrUCI, sizeof(szgwAddrUCI));
    if(szgwAddrUCI[0])
    {
        strcpy(tmp_ip, szgwAddrUCI);
        pchar = strtok_r(tmp_ip, "//", &pSavePtr);
        while(pchar){
            if(index == 1){
                pchar = strtok_r(NULL, "//", &pSavePtr);
                index++;
            }else{
                strcpy(tmpBuff, pchar);
                pchar = strstr(tmpBuff, ":");
                if(pchar){
                    *pchar = '\0';
                }

                for(j=0; j<cnt; ++j){
                    hp = NULL;
                    i=0;
                    hp = gethostbyname(tmpBuff);
                    if(hp != NULL){
                        while(hp->h_addr_list[i] != NULL){
                            strcpy(tmp_ip, inet_ntoa(*(struct in_addr*)hp->h_addr_list[i]));
                            i++;
                        }
                        strncpy(ip, tmp_ip, strlen(tmp_ip));
                        *port = atoi(pchar + 1);
                        break;
                    }else{
                        DBGPRINT(DEBUG_ERROR, "ERROR ANDLINK resolve hostname \"%s\" fail\n", tmpBuff);
                        return -1;
                    }
                }
                pchar = strtok_r(NULL, ":", &pSavePtr); //end while
            }
        }
    }
    
    return 0;
}

//按照集团0329规范要求，if6上线之后，调用UDP Boot方法向一级家庭开放平台发起上线通知
int if6_online_send_data_to_if5(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
    int ret;
    cJSON *online_root;
    cJSON *xData_root;

    char *rpc_method = "boot";
    int time_stamp = get_timestamp();

    device_online_request_xdata_value xdata = {0};
    unsigned char *payload_data;
    int count0a = 0, count09 = 0, len;
    int if6_send_udp_boot_if5_skd = -1;
    struct sockaddr_in dst;
    int sent_len = 0;
    int temp = 0;
    unsigned char *temp_paylod = NULL;
    char szIF5OnlineAddr[32] = {0};
    int IF5OnlinePort = 0;

    char szWanProto[16] = {0};
    char szPPPOEuser[32] = {0};
    char szNetworkMode[32] = {0};

    DBGPRINT(DEBUG_TRACE,"==>\n");
    
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }
    
    if(parse_if5_online_gwAddress(szIF5OnlineAddr, &IF5OnlinePort) != 0) {
        DBGPRINT(DEBUG_ERROR ,"parse if5 online gwAddress failed !!!\n");
        return if6_input_error;
    }
    DBGPRINT(DEBUG_TRACE, "parse if5 online gwAddress [%s, %d]\n", szIF5OnlineAddr, IF5OnlinePort);

    ucix_get("network.wan.username", szPPPOEuser, sizeof(szPPPOEuser));
    ucix_get("network.wan.proto", szWanProto, sizeof(szWanProto));
    ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
    al_ctx->PPPOEuser = (char *)malloc(sizeof(szPPPOEuser));
    memset(al_ctx->PPPOEuser, 0, sizeof(szPPPOEuser));

    if(strcmp(szWanProto, "pppoe") == 0 && strcmp(szNetworkMode, "router") == 0)
    {
        free(al_ctx->PPPOEuser);
        al_ctx->PPPOEuser = (char *)malloc(sizeof(szPPPOEuser));
        snprintf(al_ctx->PPPOEuser, sizeof(szPPPOEuser), "%s", szPPPOEuser);
    }
    else
    {
        snprintf(al_ctx->PPPOEuser, sizeof("\0"), "%s", "\0");
    }
    //repeater模式没有要求，暂定和桥模式一样设为0
    if(strcmp(szNetworkMode, "router") == 0)
    {
        al_ctx->workingmode = 1;
    }
    else
    {
        al_ctx->workingmode = 0;
    }
    
    xdata.deviceVendor = al_ctx->deviceVendor;
    xdata.deviceModel = al_ctx->deviceModel;
    xdata.deviceSn = al_ctx->deviceSn;
    xdata.FlashSize = ANDLINK_FLASHSIZE;
    xdata.RamSize = ANDLINK_RAMSIZE;
    xdata.apUplinkType = al_ctx->apUplinkType;
    xdata.radio5 = al_ctx->radio5;
    xdata.syncCode = al_ctx->syncCode;
    xdata.deviceMac = al_ctx->deviceMac;
    
    online_root = cJSON_CreateObject();
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.rpcmethod_key, rpc_method);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.devrnd_key, al_ctx->if6_devrnd);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.deviceId_key, al_ctx->deviceID);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.deviceMac_key, al_ctx->deviceMac);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.deviceType_key, al_ctx->deviceType);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.firmwareVersion_key, al_ctx->firmVersion);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.softwareVersion_key, al_ctx->swVersion);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.PPPOEuser, al_ctx->PPPOEuser);
    cJSON_AddNumberToObject(online_root, if6_deviceOnlineReqKey.WorkingMode, al_ctx->workingmode);
    cJSON_AddStringToObject(online_root, if6_deviceOnlineReqKey.ipAddress_key, al_ctx->localIPAddr);
    cJSON_AddNumberToObject(online_root, if6_deviceOnlineReqKey.timestamp_key, time_stamp);

    xData_root = cJSON_CreateObject();
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.deviceVendor_key, xdata.deviceVendor);
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.deviceModel_key, xdata.deviceModel);
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.deviceSn_key, xdata.deviceSn);
    cJSON_AddNumberToObject(xData_root, if6_deviceOnlineXdataKey.FlashSize, xdata.FlashSize);
    cJSON_AddNumberToObject(xData_root, if6_deviceOnlineXdataKey.RamSize, xdata.RamSize);
    cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.apUplinkType_key, xdata.apUplinkType);
    cJSON_AddNumberToObject(xData_root, if6_deviceOnlineXdataKey.radio5_key, xdata.radio5);
    //cJSON_AddStringToObject(xData_root, if6_deviceOnlineXdataKey.SyncCode_key, xdata.syncCode);//if6 udp boot no need to send syncCode

    cJSON_AddItemToObject(online_root, if6_deviceOnlineReqKey.XData_key, xData_root);

    payload_data = (unsigned char *)cJSON_Print(online_root);
    
    if (tcp_udp_type == TCP || tcp_udp_type ==UDP) {
        //ret = if6_send_request((unsigned char *)payload_data, strlen((char *)payload_data), tcp_udp_type);
        len = strlen((char *)payload_data);
        if (payload_data == NULL || len <= 0) {
            DBGPRINT(DEBUG_ERROR, "input invlide data!\n");
            if (NULL != online_root) {
                cJSON_Delete(online_root);
            }
            return -1;
        }
        count0a = removechar((char *)payload_data, len, (char)0x0a);
        count09 = removechar((char *)payload_data, len, (char)0x09);
        len = len - count0a - count09;
        
        if6_send_udp_boot_if5_skd = socket(AF_INET, SOCK_DGRAM, 0);
        dst.sin_family = AF_INET;
        dst.sin_port = htons(IF5OnlinePort);
        dst.sin_addr.s_addr = inet_addr(szIF5OnlineAddr);

        DBGPRINT(DEBUG_TRACE, "==>len = %d\n", len);

        if(if6_send_udp_boot_if5_skd < 0) {
            DBGPRINT(DEBUG_WARN, "sockfd not initiated, return\n");
            return -1;
        }

        if(payload_data == NULL || len <=0) {
            DBGPRINT(DEBUG_WARN, "pdu null or len <= 0, return\n");
            return -1;
        }

        if (NULL == temp_paylod) {
            temp_paylod = malloc(len + 1);
            if (NULL == temp_paylod) {
                DBGPRINT(DEBUG_ERROR, "malloc fail!");
                return -1;
            }
            memset(temp_paylod, 0, len + 1);
            memcpy(temp_paylod, payload_data, len);
        }

        DBGPRINT(DEBUG_TRACE, "payload:\n%s\n", temp_paylod);
        
        while(sent_len < len) {
            if ((temp = sendto(if6_send_udp_boot_if5_skd, temp_paylod + sent_len, len - sent_len, 0, (struct sockaddr *) &dst, sizeof(struct sockaddr))) <= 0) {
                DBGPRINT(DEBUG_ERROR, "socket sent error, errno = %d, strerror(errno) = %s\n", errno, strerror(errno));
                if (NULL != temp_paylod) {
                    free(temp_paylod);
                    temp_paylod = NULL;
                }
                return -1;
            }
            sent_len += temp;
        }
        if (NULL != temp_paylod) {
            free(temp_paylod);
            temp_paylod = NULL;
        }
        close(if6_send_udp_boot_if5_skd);
    } else {
        DBGPRINT(DEBUG_ERROR, "tcp_udp_type IS ERROE!\n");

        ret = -1;
    }

    if (NULL != online_root) {
        cJSON_Delete(online_root);
    }
    free(al_ctx->PPPOEuser);
    return ret;
}

if6_rsp_status if6_dev_online(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
     /*step 1: init data*/
    int rsp_status = 0;
    unsigned int online_retry_cnt = 3;
    int online_retry_flg = 0;
    int silent_times = 0;
    unsigned silent_flg = 0;
    char dev_rnd_str[33]={0};
    unsigned int len = 0;

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    gen_devrnd(dev_rnd_str);
    len = strlen(dev_rnd_str);
    if (NULL == al_ctx->if6_devrnd) {
        al_ctx->if6_devrnd =  (char *)malloc(len + 1);
        if (al_ctx->if6_devrnd == NULL) {
            DBGPRINT(DEBUG_ERROR,"DEVRND malloc fail!");
            return -1;  
        }
    }
    memset(al_ctx->if6_devrnd, 0, len + 1);
    memcpy(al_ctx->if6_devrnd, dev_rnd_str, len);   

    while(!online_retry_flg) {
        do {
            DBGPRINT(DEBUG_INFO, "online_retry_cnt: %d\n", online_retry_cnt);
            online_retry_cnt--;
            
            /*step 2: send online data*/
            if(0 == g_is_sending_online_data) {
               g_is_sending_online_data = 1;
               if(if6_send_online_data(al_ctx, tcp_udp_type) != 0) {
                    DBGPRINT(DEBUG_ERROR, "if6_send_online_data data fail!\n");
                    g_is_sending_online_data = 0;
                    return -1;
                }
                g_is_sending_online_data = 0;
            }
            
            /*step3: wait for the response and error handling*/
            rsp_status = if6_recv_online_rsp(al_ctx, tcp_udp_type);
            DBGPRINT(DEBUG_TRACE, "if6_recv_online_rsp , rsp_status = %d\n", rsp_status);
            if ( if6_rsp_fail == rsp_status || if6_rsp_timeout == rsp_status || if6_rsp_invalid== rsp_status) {
                sleep(60);//default sleep 60s
                silent_flg = 1;//enable
            } else {
                silent_flg = 0;//disable
                break;
            }
        } while (online_retry_cnt);
        /*silent 3-6 period*/
        if (0 == online_retry_cnt && 1 == silent_flg) {
            silent_times = 3 + (int) (3.0 * rand()/(RAND_MAX+1.0));/*rand:3~6*/
            DBGPRINT(DEBUG_TRACE, "%d*60 (s) silent time!\n", silent_times);
            sleep(60 * silent_times);//defalut 60* rand: (3-6)
            online_retry_cnt = 3;
        } else {
            online_retry_flg = 1;
            DBGPRINT(DEBUG_TRACE, "not in silent time!\n");
        }
    }
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return rsp_status; 
}


/**********************************************2 Send Auth Request API********************************************/
static int gen_checksn(andlink_context *al_ctx,  tcp_udp_status_t tcp_udp_type) {
    unsigned char *content = NULL;
    char content_tmp[64] = {0};
#if IF6_SIMULATOR_DEBUG
    char *test_check_sn = "e10adc3949ba59abbe56e057f20f883e";//test check_sn data
#else
    unsigned char tmp_str[33]={0};
#endif
    unsigned int len = 0;
    
    if (NULL == al_ctx->deviceSn) {
        DBGPRINT(DEBUG_ERROR,"ERROR:deviceSn is null");
        return -1;
    }

    /*1:strcat challenagecode and devicesn*/
    len = 16 + strlen(al_ctx->deviceSn);

    if (NULL != content) {
        free(content);
        content = NULL;
    }
    content = (unsigned char *)malloc(len+1);
    if (NULL == content) {
        perror("fail malloc: ");
        return -1;
    }
    memset(content, 0, len + 1);
    DBGPRINT(DEBUG_INFO,"challengecode: %s\n", al_ctx->challengecode);
    DBGPRINT(DEBUG_INFO,"     deviceSn: %s\n", al_ctx->deviceSn);
    strncpy(content_tmp, al_ctx->challengecode, 16);
    strncat(content_tmp, al_ctx->deviceSn, strlen(al_ctx->deviceSn));
    DBGPRINT(DEBUG_INFO,"content string: %s\n", content_tmp);
    memcpy(content, content_tmp, len + 1);
    DBGPRINT(DEBUG_TRACE,"content: %s\n", (char *)content);

    if (0 == strlen(al_ctx->challengecode) && 0 == strlen(al_ctx->deviceSn)){
        DBGPRINT(DEBUG_ERROR,"len is 0\n");
        
    }
    /*2 calulate the md5 value*/
    if (UDP == tcp_udp_type) {
        if (NULL != al_ctx->if6_udp_checksn){
            free(al_ctx->if6_udp_checksn);
            al_ctx->if6_udp_checksn = NULL;
        }
        al_ctx->if6_udp_checksn = (unsigned char *)malloc(33);
        if (NULL == al_ctx->if6_udp_checksn){
            perror("malloc fail:");
            goto error;
        }
        memset(al_ctx->if6_udp_checksn, 0, 33);
#if IF6_SIMULATOR_DEBUG
        memcpy(al_ctx->if6_udp_checksn, test_check_sn, 33);
        DBGPRINT(DEBUG_TRACE,"SIMULATOR_DEBUG if6_tcp_checksn: %s\n", al_ctx->if6_udp_checksn);
#else
        mi_md5_hex32(content, len, tmp_str);
        memcpy(al_ctx->if6_udp_checksn, tmp_str, 33);
        DBGPRINT(DEBUG_TRACE,"if6_udp_checksn: %s\n", al_ctx->if6_udp_checksn);
#endif
    }else if (TCP == tcp_udp_type){
        if (NULL != al_ctx->if6_tcp_checksn){
            free(al_ctx->if6_tcp_checksn);
            al_ctx->if6_tcp_checksn = NULL;
        }
        al_ctx->if6_tcp_checksn = (unsigned char *)malloc(33);
        if (NULL == al_ctx->if6_tcp_checksn){
            perror("malloc fail:");
            goto error;
        }
        memset(al_ctx->if6_tcp_checksn, 0, 33);
#if IF6_SIMULATOR_DEBUG
        memcpy(al_ctx->if6_tcp_checksn, test_check_sn, strlen(test_check_sn));
        DBGPRINT(DEBUG_TRACE,"SIMULATOR_DEBUG if6_tcp_checksn: %s\n", al_ctx->if6_tcp_checksn);
#else
        mi_md5_hex32(content, len, tmp_str);
        memcpy(al_ctx->if6_tcp_checksn, tmp_str, 33);
        DBGPRINT(DEBUG_TRACE,"if6_tcp_checksn: %s\n", al_ctx->if6_tcp_checksn);
#endif
    }else {
        DBGPRINT(DEBUG_TRACE,"not UDP TCP type: %d\n", tcp_udp_type);
        goto error;
    }

    if (NULL != content) {
        free(content);
        content = NULL;
    }
    return 0;

error:
    if (NULL != content) {
        free(content);
        content = NULL;
    }
    return -1;
}



static int gen_plugin_key(andlink_context *al_ctx,  tcp_udp_status_t tcp_udp_type) {
    unsigned char *content = NULL;
    char content_tmp[64] = {0};
#if IF6_SIMULATOR_DEBUG
    char *test_check_sn = "e10adc3949ba59abbe56e057f20f883e";//test check_sn data
#else
    unsigned char tmp_str[33]={0};
#endif
    unsigned int len = 0;
    
    if (NULL == al_ctx->deviceSn) {
        DBGPRINT(DEBUG_ERROR,"ERROR:deviceSn is null");
        return -1;
    }

    /*1:strcat challenagecode and devicesn*/
    len = strlen(al_ctx->if6_devrnd) + strlen(al_ctx->deviceSn);

    if (NULL != content) {
        free(content);
        content = NULL;
    }
    content = (unsigned char *)malloc(len+1);
    if (NULL == content) {
        perror("fail malloc: ");
        return -1;
    }
    memset(content, 0, len + 1);
    DBGPRINT(DEBUG_INFO,"if6_devrnd: %s\n", al_ctx->if6_devrnd);
    DBGPRINT(DEBUG_INFO,"     deviceSn: %s\n", al_ctx->deviceSn);
    strncpy(content_tmp, al_ctx->if6_devrnd, strlen(al_ctx->if6_devrnd));
    strncat(content_tmp, al_ctx->deviceSn, strlen(al_ctx->deviceSn));
    DBGPRINT(DEBUG_INFO,"content string: %s\n", content_tmp);
    memcpy(content, content_tmp, len + 1);
    DBGPRINT(DEBUG_TRACE,"content: %s\n", (char *)content);

    if (0 == strlen(al_ctx->if6_devrnd) && 0 == strlen(al_ctx->deviceSn)){
        DBGPRINT(DEBUG_ERROR,"len is 0\n");
        
    }
    /*2 calulate the plugin md5 value*/
        if (NULL != al_ctx->if6_plugin_key){
            free(al_ctx->if6_plugin_key);
            al_ctx->if6_plugin_key = NULL;
        }
        al_ctx->if6_plugin_key = (unsigned char *)malloc(33);
        if (NULL == al_ctx->if6_plugin_key){
            perror("malloc fail:");
            goto error;
        }
        memset(al_ctx->if6_plugin_key, 0, 33);
#if IF6_SIMULATOR_DEBUG
        memcpy(al_ctx->if6_plugin_key, test_check_sn, 33);
        DBGPRINT(DEBUG_TRACE,"SIMULATOR_DEBUG if6_tcp_checksn: %s\n", al_ctx->if6_plugin_key);
#else
        mi_md5_hex32(content, len, tmp_str);
        memcpy(al_ctx->if6_plugin_key, tmp_str, 33);
        DBGPRINT(DEBUG_TRACE,"if6_udp_checksn: %s\n", al_ctx->if6_plugin_key);
#endif

    if (NULL != content) {
        free(content);
        content = NULL;
    }
    return 0;

error:
    if (NULL != content) {
        free(content);
        content = NULL;
    }
    return -1;
}


/********************************************2.1 Wait for Auth Rsp API*******************************************/
static int if6_recv_auth_rsp(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    int len = 0;
    if6_rsp_status ret = if6_rsp_timeout;
    char *ptemp = NULL;
    char obj_char = ':';
	int UciRet = 0;
	char szHeartBeatTimeUci[32] = {0};

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
	char SetStr[256] = {0}; 
    pfirst_rsp_node = malloc(sizeof(response_data_node_t));
    if (pfirst_rsp_node == NULL || NULL == al_ctx) {
        DBGPRINT(DEBUG_ERROR, "malloc buffer fail!\n");
        return -1;
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));

    if (if6_waiting_rsp(WAIT_ONLINE_RESP_TIMEOUT, if6_auth_rsp, tcp_udp_type, pfirst_rsp_node) == 0) {
        /*case1: success respnse */
        if (pfirst_rsp_node->rsp_status == if6_rsp_success) {
            if (NULL != pfirst_rsp_node->payload){
                DBGPRINT(DEBUG_INFO, "success response : %s\n", pfirst_rsp_node->payload);
                free(pfirst_rsp_node->payload);
                pfirst_rsp_node->payload = NULL;
            }
            if (UDP == tcp_udp_type)
                if6_get_rsp(if6_clear_all, tcp_udp_type, pfirst_rsp_node);//clear rsp queue
            /*3.1: parse the response*/
            /*1 respcode*/
            if (pfirst_rsp_node->node.auth_rsp.respcode_value == if6_rsp_auth_succ) {
                DBGPRINT(DEBUG_TRACE, "auth respcode (success: 2): %d\n", pfirst_rsp_node->node.auth_rsp.respcode_value);
                /*2 heartbeattime*/
                if (0 != pfirst_rsp_node->node.auth_rsp.heartbeattime_value) {
                    DBGPRINT(DEBUG_TRACE, "heartbeattime: %d\n", pfirst_rsp_node->node.auth_rsp.heartbeattime_value);
                    if (UDP == tcp_udp_type)
                        al_ctx->heart_beat_interval = pfirst_rsp_node->node.auth_rsp.heartbeattime_value;
						
					ucix_get("andlink.andlink.heartBeatTime", szHeartBeatTimeUci, sizeof(szHeartBeatTimeUci));
					if(szHeartBeatTimeUci[0] && atoi(szHeartBeatTimeUci) != pfirst_rsp_node->node.auth_rsp.heartbeattime_value) {
						DBGPRINT(DEBUG_TRACE, "uci get heartBeatTime=%s, server heartBeatTime=%d\n", szHeartBeatTimeUci, pfirst_rsp_node->node.auth_rsp.heartbeattime_value);
						
						snprintf(SetStr, sizeof(SetStr), "andlink.andlink.heartBeatTime=%d", pfirst_rsp_node->node.auth_rsp.heartbeattime_value);
						UciRet = ucix_set(SetStr);
						if (UCI_OK != UciRet)
						{
							DBGPRINT(DEBUG_ERROR, "===andlink set heartBeatTime error\n");

							ucix_revert("andlink");		
							goto finish;
						}
						UciRet = ucix_commit("andlink", false);	
						if (UCI_OK != UciRet)
						{
							DBGPRINT(DEBUG_ERROR, "===andlink set heartBeatTime error\n");

							ucix_revert("andlink");		
							goto finish;
						}	
					}
                } else {
                    DBGPRINT(DEBUG_WARN, "ERROR! heartbeattime :%d\n", al_ctx->heart_beat_interval);
                }
finish:				
                /*3 messageserver*/
                len = strlen(pfirst_rsp_node->node.auth_rsp.messageserver_value);
                /*strtok*/
                ptemp = strchr(pfirst_rsp_node->node.auth_rsp.messageserver_value, obj_char);
                DBGPRINT(DEBUG_OFF, "Message server port(str): %s\n", ptemp);
                /*server port*/
                if (0 != ptemp) {
                    al_ctx->if6_messageport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_OFF, "mesage server port(num): %d\n", al_ctx->if6_messageport);

                    if(al_ctx->if6_messageserver != NULL) {
                        free(al_ctx->if6_messageserver);
                        al_ctx->if6_messageserver = NULL;
                    }

                    al_ctx->if6_messageserver = malloc(len + 1);
                    if (al_ctx->if6_messageserver== NULL) {
                        exit(-1);
                    }
                    
                    memset(al_ctx->if6_messageserver, 0, len + 1);
                    /*message server ip*/
                    *ptemp = '\0';
                    len = strlen(pfirst_rsp_node->node.auth_rsp.messageserver_value);
                    
                    memcpy(al_ctx->if6_messageserver, pfirst_rsp_node->node.auth_rsp.messageserver_value, len + 1);
                    DBGPRINT(DEBUG_TRACE, "messageserver IP: %s\n", al_ctx->if6_messageserver);
                    if (pfirst_rsp_node->node.auth_rsp.messageserver_value) {
                        free(pfirst_rsp_node->node.auth_rsp.messageserver_value);
                        pfirst_rsp_node->node.auth_rsp.messageserver_value= NULL;
                    }

                    ret = pfirst_rsp_node->node.auth_rsp.respcode_value;
                }else {
                ret = if6_rsp_invalid;
                }
                
            }else {
                DBGPRINT(DEBUG_TRACE, "auth respcode (fail:!2): %d\n", pfirst_rsp_node->node.auth_rsp.respcode_value);
            }
            
            ret = if6_rsp_auth_succ;
        } 
        /*case2:  fail respnse*/
        else if(pfirst_rsp_node->rsp_status == if6_rsp_fail) {
            DBGPRINT(DEBUG_WARN, "get fail response\n");
            
            len = strlen(pfirst_rsp_node->node.auth_rsp.serverip_value);

            ptemp = strchr(pfirst_rsp_node->node.auth_rsp.serverip_value, obj_char);
            DBGPRINT(DEBUG_OFF, "server port(str): %s\n", ptemp);

            if (0 != ptemp) {
                if (UDP == tcp_udp_type) {
                    al_ctx->if6_udp_serverport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_TRACE, "UDP server port(num): %d\n", al_ctx->if6_udp_serverport);
                } else if (TCP == tcp_udp_type) {
                    al_ctx->if6_tcp_serverport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_TRACE, "TCP server port(num): %d\n", al_ctx->if6_tcp_serverport);
                }else {
                    DBGPRINT(DEBUG_ERROR, "ERROR, NOT tcp or udp type: %d\n", tcp_udp_type);
                }

                if (al_ctx->if6_serverip != NULL) {
                    free(al_ctx->if6_serverip);
                    al_ctx->if6_serverip = NULL;
                }
                al_ctx->if6_serverip = malloc(len + 1);
                if (al_ctx->if6_serverip == NULL) {
                    perror("malloc fail");
                    return -1;
                }
                memset(al_ctx->if6_serverip, 0, len + 1);

                *ptemp = '\0';
                len = strlen(pfirst_rsp_node->node.auth_rsp.serverip_value);
                memcpy(al_ctx->if6_serverip, pfirst_rsp_node->node.auth_rsp.serverip_value, len + 1);
                DBGPRINT(DEBUG_OFF, "server IP: %s\n", al_ctx->if6_serverip);
                if (pfirst_rsp_node->node.auth_rsp.serverip_value) {
                    free(pfirst_rsp_node->node.auth_rsp.serverip_value);
                    pfirst_rsp_node->node.auth_rsp.serverip_value= NULL;
                }
                ret = pfirst_rsp_node->node.auth_rsp.respcode_value;
            } else {
                ret = if6_rsp_invalid;
            }
        }
        /*case3: invalide response*/
        else {
            DBGPRINT(DEBUG_WARN, "get auth response invalide\n");
            ret = if6_rsp_timeout;
        }
    }
    /*can't get message */
    else {
        DBGPRINT(DEBUG_WARN, "can not get auth response\n");
        ret = if6_rsp_timeout;
    }

    if (pfirst_rsp_node != NULL) {
        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    return ret;
}

/********************************************2.2 Send Auth Request API*******************************************/
static int if6_send_auth_data(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
    unsigned char *payload_data;
    int ret = 0;

    cJSON *auth_root;
    
    /*step 1: init data*/
    char *rpc_method = "Register";
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (NULL == al_ctx) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parmeter!\n");
        return -1;
    }

    SetZeroConfigStatus(REGISTERING_INTELLIGENT_PLATFORM);
    
    /*step2: json string composition */
    auth_root = cJSON_CreateObject();
    cJSON_AddStringToObject(auth_root, if6_deviceAuthKey.rpcmethod_key, rpc_method);
    cJSON_AddStringToObject(auth_root, if6_deviceAuthKey.deviceMac_key, al_ctx->deviceMac);
    if (TCP == tcp_udp_type && NULL != al_ctx->if6_tcp_checksn) {
        cJSON_AddStringToObject(auth_root, if6_deviceAuthKey.checkSN_key, (char *)al_ctx->if6_tcp_checksn);
    } else if(UDP == tcp_udp_type && NULL != al_ctx->if6_udp_checksn){
        cJSON_AddStringToObject(auth_root, if6_deviceAuthKey.checkSN_key, (char *)al_ctx->if6_udp_checksn);
    }
    payload_data = (unsigned char *)cJSON_Print(auth_root);


    DBGPRINT(DEBUG_INFO,"payload data is:\n%s\n", payload_data);

    /*step3.2 encrypt send data*/
    if (tcp_udp_type == TCP || tcp_udp_type ==UDP) {
      /*step3.3 send data*/
      ret = if6_send_request(payload_data, strlen((char *)payload_data), tcp_udp_type);
    } else {
        DBGPRINT(DEBUG_ERROR, "tcp_udp_type IS ERROE!\n");

        if (NULL != auth_root) {
            cJSON_Delete(auth_root);
            auth_root = NULL;
        }
      return -1;
    }

    if (NULL != auth_root) {
        cJSON_Delete(auth_root);
        auth_root = NULL;
    }
    return ret;
}

/********************************************2.2 Send Auth Request API*******************************************/

/******************************************** ********************************************/
if6_rsp_status if6_dev_auth(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }
    /*step 1: init data*/
    int rsp_status = 0;
    unsigned int auth_retry_cnt = 3;
    int auth_retry_flg = 0;
    unsigned no_rsp_flg = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (0 != gen_checksn(al_ctx, tcp_udp_type)) {
        DBGPRINT(DEBUG_ERROR,"fail gen_checksn!\n");
        return -1;
    }
    
    while(!auth_retry_flg) {
        do {
            DBGPRINT(DEBUG_TRACE, "auth_retry_cnt: %d\n", auth_retry_cnt);
            auth_retry_cnt--;
            /*step 2: send online data*/
            if(if6_send_auth_data(al_ctx, tcp_udp_type) != 0) {
                DBGPRINT(DEBUG_ERROR, "if6_send_online_data data fail!\n");
                return -1;
            }
            /*step3: wait for the response and error handleing*/
            rsp_status = if6_recv_auth_rsp(al_ctx,tcp_udp_type);
            DBGPRINT(DEBUG_TRACE, "if6_recv_online_rsp , rsp_status = %d\n", rsp_status);
            if (if6_rsp_timeout == rsp_status || if6_rsp_invalid == rsp_status) {
                sleep(60);//default sleep 60s
                no_rsp_flg = 1;//enable
            } else {
                no_rsp_flg = 0;//disable
                break;
            }
        } while (auth_retry_cnt);

        if (0 == auth_retry_cnt && 1 == no_rsp_flg) {
            rsp_status = if6_rsp_re_online;
        }
        auth_retry_flg = 1;
    }
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return rsp_status; 
}

/**********************************************3 Send HeartBeat Request API********************************************/

/********************************************3.1 Wait for HeartBeat Rsp API*******************************************/
static int if6_recv_heartbeats_rsp(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    int len = 0;
    unsigned int wait_time = 0;
    if6_rsp_status ret = if6_rsp_timeout;
    char *ptemp = NULL;
    char obj_char = ':';
    pfirst_rsp_node = malloc(sizeof(response_data_node_t));

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if (pfirst_rsp_node == NULL) {
        DBGPRINT(DEBUG_ERROR, "malloc buffer fail!\n");
        return -1;
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));

    if (UDP == tcp_udp_type){
        wait_time = al_ctx->heart_beat_interval/2/2;/*half of half-beart_interval*/
    }else if (TCP == tcp_udp_type) {
        wait_time = WAIT_ONLINE_RESP_TIMEOUT*5;
    }

    if (if6_waiting_rsp(wait_time, if6_heartbeat_rsp, tcp_udp_type, pfirst_rsp_node) == 0) {
        /*case1: success respnse */
        if (pfirst_rsp_node->rsp_status == if6_rsp_success) {
            if (NULL != pfirst_rsp_node->payload) {
                DBGPRINT(DEBUG_TRACE, "response: %s\n", pfirst_rsp_node->payload);
                free(pfirst_rsp_node->payload);
                pfirst_rsp_node->payload= NULL;
            }
           
            /*3.1: parse the response*/
            /*1 respcode*/
            if (pfirst_rsp_node->node.heartbeat_rsp.respcode_value == if6_rsp_success) {
                DBGPRINT(DEBUG_TRACE, "heartbeat respcode (success: 0): %d\n", pfirst_rsp_node->node.heartbeat_rsp.respcode_value);
                ret = pfirst_rsp_node->node.heartbeat_rsp.respcode_value;
                /*2 heartbeattime*/
                if (0 != pfirst_rsp_node->node.heartbeat_rsp.heartbeattime_value) {
                    DBGPRINT(DEBUG_TRACE, "heartbeattime: %d\n", pfirst_rsp_node->node.heartbeat_rsp.heartbeattime_value);
                    if (al_ctx->heart_beat_interval != pfirst_rsp_node->node.heartbeat_rsp.heartbeattime_value) {
                        DBGPRINT(DEBUG_TRACE, "old:%d , new:%d ,need change the heartbeat interval!\n",
                            al_ctx->heart_beat_interval,
                            pfirst_rsp_node->node.heartbeat_rsp.heartbeattime_value);
                        /*only udp update the heartbeat timer interval*/
                        if (UDP == tcp_udp_type)
                            al_ctx->heart_beat_interval = pfirst_rsp_node->node.heartbeat_rsp.heartbeattime_value;
                        ret = if6_rsp_reset_hb_interval;
                    }
                    
                } else {
                    DBGPRINT(DEBUG_WARN, "ERROR! heartbeattime :%d\n", al_ctx->heart_beat_interval);
                }
                
            }else {
                ret = if6_rsp_invalid;
            }
        }
        /*case2:  fail respnse*/
        else if(pfirst_rsp_node->rsp_status == if6_rsp_fail) {

            DBGPRINT(DEBUG_WARN, "get fail response\n");
            len = strlen(pfirst_rsp_node->node.heartbeat_rsp.serverip_value);
            ptemp = strchr(pfirst_rsp_node->node.heartbeat_rsp.serverip_value, obj_char);
            DBGPRINT(DEBUG_OFF, "server port(str): %s\n", ptemp);

            if (0 != ptemp) {
                if (UDP == tcp_udp_type) {
                    al_ctx->if6_udp_serverport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_TRACE, "UDP server port(num): %d\n", al_ctx->if6_udp_serverport);
                } else if (TCP == tcp_udp_type) {
                    al_ctx->if6_tcp_serverport = (unsigned short)strtod(ptemp+1, NULL);
                    DBGPRINT(DEBUG_TRACE, "TCP server port(num): %d\n", al_ctx->if6_tcp_serverport);
                }else {
                    DBGPRINT(DEBUG_ERROR, "ERROR, NOT tcp or udp type: %d\n", tcp_udp_type);
                }

                if (al_ctx->if6_serverip != NULL) {
                    free(al_ctx->if6_serverip);
                    al_ctx->if6_serverip = NULL;
                }

                al_ctx->if6_serverip = malloc(len + 1);
                if (al_ctx->if6_serverip == NULL) {
                    perror("malloc fail");
                    return -1;
                }
                memset(al_ctx->if6_serverip, 0, len + 1);

                *ptemp = '\0';
                len = strlen(pfirst_rsp_node->node.heartbeat_rsp.serverip_value);
                memcpy(al_ctx->if6_serverip, pfirst_rsp_node->node.heartbeat_rsp.serverip_value, len + 1);
                DBGPRINT(DEBUG_OFF, "server IP: %s\n", al_ctx->if6_serverip);
                if (pfirst_rsp_node->node.heartbeat_rsp.serverip_value) {
                    free(pfirst_rsp_node->node.heartbeat_rsp.serverip_value);
                    pfirst_rsp_node->node.heartbeat_rsp.serverip_value= NULL;
                }
                ret = pfirst_rsp_node->node.heartbeat_rsp.respcode_value;
            } else {
                ret = if6_rsp_invalid;
            }
        }
        /*case3: invalide response*/
        else {
            DBGPRINT(DEBUG_WARN, "get heartbeat response invalide\n");
            ret = if6_rsp_timeout;
        }
    }
    /*can't get message */
    else {
        DBGPRINT(DEBUG_WARN, "can not get heartbeat response\n");

        ret = if6_rsp_timeout;
    }

    if (pfirst_rsp_node != NULL) {
        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    return ret;
}


/********************************************2.2 Send heartbeat Request API*******************************************/
static int if6_send_heartbeat_data(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
    int ret = -1;
    cJSON *heartbeat_root;

    /*step 1: init data*/
    char *rpc_method = "heartbeat";
    unsigned char *payload_data;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    /*step2: json string composition */
    heartbeat_root = cJSON_CreateObject();
    cJSON_AddStringToObject(heartbeat_root, if6_heartbeatKey.rpcmethod_key, rpc_method);
    cJSON_AddStringToObject(heartbeat_root, if6_heartbeatKey.mac_key, al_ctx->deviceMac);
    cJSON_AddStringToObject(heartbeat_root, if6_heartbeatKey.ipaddr_key, al_ctx->localIPAddr);

    payload_data = (unsigned char *)cJSON_Print(heartbeat_root);
    
    DBGPRINT(DEBUG_INFO, "payload data is:%s\n", payload_data);

    if (tcp_udp_type == TCP || tcp_udp_type ==UDP) {
        /*step3.3 send data*/
        ret = if6_send_request(payload_data, strlen((char *)payload_data), tcp_udp_type);
    } else {
      DBGPRINT(DEBUG_ERROR, "tcp_udp_type is ERROE!\n");
        ret = -1;
    }
    
    if (NULL != heartbeat_root) {
        cJSON_Delete(heartbeat_root);
    }
    return ret;
}

/********************************************2.3 Send heartbeat Request API*******************************************/
if6_rsp_status if6_dev_heartbeat (andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type) {
    if6_rsp_status rsp_status = if6_rsp_timeout;
    unsigned int heartbeart_retry_cnt = 3;
    unsigned no_rsp_flg = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter\n");
        return if6_input_error;
    }

    do {
        DBGPRINT(DEBUG_TRACE, "heartbeart_retry_cnt: %d\n", heartbeart_retry_cnt);
        heartbeart_retry_cnt--;
        /*step 2: send online data*/
        if(if6_send_heartbeat_data(al_ctx, tcp_udp_type) != 0) {
            DBGPRINT(DEBUG_ERROR, "if6_send_online_data data fail\n");
            return -1;
        }
        /*step3: wait for the response and error handleing*/
        rsp_status = if6_recv_heartbeats_rsp(al_ctx,tcp_udp_type);
        DBGPRINT(DEBUG_TRACE, "if6_recv_online_rsp , rsp_status = %d\n", rsp_status);
        if (if6_rsp_timeout == rsp_status || if6_rsp_invalid== rsp_status) {
            if (UDP == tcp_udp_type) {
                sleep(al_ctx->heart_beat_interval/1000/2);/*half heartbeat interval*/
            }else if (TCP == tcp_udp_type){
                sleep(50);/*half heartbeat interval*/
            }
            no_rsp_flg = 1;//enable
        } else {
            no_rsp_flg = 0;//disable
            break;
        }
    } while (heartbeart_retry_cnt);

    /*no resp over 3 times, online again*/
    if (0 == heartbeart_retry_cnt && 1 == no_rsp_flg) {
        rsp_status = if6_rsp_re_online;
    }

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return rsp_status;
}




/**********************************************4 Get RequestPlug_in API********************************************/
/********************************************3.1 Wait for HeartBeat Rsp API****************************************/
static int if6_recv_serv_plugin_rsp_data(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    if6_rsp_status ret = if6_rsp_timeout;
    unsigned int wait_time = 0;
    pfirst_rsp_node = malloc(sizeof(response_data_node_t));
    if (pfirst_rsp_node == NULL) {
        DBGPRINT(DEBUG_ERROR, "malloc buffer fail!\n");
        return -1;
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));
#if IF6_SIMULATOR_DEBUG
    wait_time = 6*WAIT_ONLINE_RESP_TIMEOUT;
#else
    wait_time = WAIT_ONLINE_RESP_TIMEOUT/2;/*5s wait time*/
#endif
    if (if6_waiting_rsp(wait_time, if6_plugin_serv_rsp, tcp_udp_type, pfirst_rsp_node) == 0)
    {
        if (pfirst_rsp_node->node.plug_in_serv_rsp.respcode_value == if6_rsp_devrnd_succ) {
            if6_get_rsp(if6_clear_all, tcp_udp_type, pfirst_rsp_node);//clear rsp queue
            ret = if6_rsp_devrnd_succ;
        }else if (pfirst_rsp_node->node.plug_in_serv_rsp.respcode_value == if6_rsp_fail) {
            ret = if6_rsp_fail;
        }else {
            ret = if6_rsp_timeout;
        }
    }

    if (pfirst_rsp_node != NULL) {
        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    return ret;
}


    

/********************************************4.1 Send plugin Response API*******************************************/
static int if6_send_plugin_rsp_data(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type, int rsp_code) {  
    unsigned char *payload_data= NULL;
    int ret = -1;
    cJSON *plug_in_rsp_root = NULL;
    
    /*step 1: init data*/
    char dev_rnd[33] = {0} ;

     DBGPRINT(DEBUG_TRACE, "==>\n");

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return -1;
    }
    if (NULL == al_ctx->if6_devrnd) {
        DBGPRINT(DEBUG_ERROR ,"if6_devrnd is NULL!\n");
        return -1;
    }
    memcpy(dev_rnd, al_ctx->if6_devrnd, 32);

    /*step2: json string composition */
    plug_in_rsp_root = cJSON_CreateObject();
    if (0 == rsp_code) {
        cJSON_AddNumberToObject(plug_in_rsp_root, if6_plugin_Resp_Key.respcode_key, rsp_code);
        cJSON_AddStringToObject(plug_in_rsp_root, if6_plugin_Resp_Key.devrnd_key, dev_rnd);
    } else if (-1 == rsp_code) {
        cJSON_AddNumberToObject(plug_in_rsp_root, if6_plugin_Resp_Key.respcode_key, rsp_code);
    } else {
        DBGPRINT(DEBUG_ERROR ,"invalide rescode : %d", rsp_code);
        return -1;
    } 
    payload_data = (unsigned char *)cJSON_Print(plug_in_rsp_root);
    
    DBGPRINT(DEBUG_TRACE,"payload data is:%s\n", payload_data);

    if (tcp_udp_type == TCP || tcp_udp_type == UDP) {
      /*step3.3 send data*/
        ret = if6_send_request(payload_data, strlen((char *)payload_data), tcp_udp_type);
    } else {
        DBGPRINT(DEBUG_ERROR, "tcp_udp_type IS ERROE!\n");
        ret = -1;
    }

    if (NULL != plug_in_rsp_root) {
        cJSON_Delete(plug_in_rsp_root);
    }
    
    return ret;
}

#ifdef UDP_DAT_ENC

static int if6_send_plugin_resp_data(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type, int rsp_code) {  
    unsigned char *payload_data= NULL;
    int ret = -1;
    cJSON *plug_in_rsp_root = NULL;
    
    /*step 1: init data*/
    char dev_rnd[33] = {0} ;

//     DBGPRINT(DEBUG_TRACE, "==>\n");

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return -1;
    }
    if (NULL == al_ctx->if6_devrnd) {
        DBGPRINT(DEBUG_ERROR ,"if6_devrnd is NULL!\n");
        return -1;
    }
    memcpy(dev_rnd, al_ctx->if6_devrnd, 32);

    /*step2: json string composition */
    plug_in_rsp_root = cJSON_CreateObject();
    if (0 == rsp_code) {
        cJSON_AddNumberToObject(plug_in_rsp_root, if6_plugin_Resp_Key.respcode_key, rsp_code);
        cJSON_AddStringToObject(plug_in_rsp_root, if6_plugin_Resp_Key.devrnd_key, dev_rnd);
    } else if (-1 == rsp_code) {
        cJSON_AddNumberToObject(plug_in_rsp_root, if6_plugin_Resp_Key.respcode_key, rsp_code);
    } else {
        DBGPRINT(DEBUG_ERROR ,"invalide rescode : %d", rsp_code);
        return -1;
    } 
    payload_data = (unsigned char *)cJSON_Print(plug_in_rsp_root);
    
    DBGPRINT(DEBUG_TRACE," data is:%s\n", payload_data);

    if (tcp_udp_type == TCP || tcp_udp_type == UDP) {
      /*step3.3 send data*/
        ret = if6_send_response(payload_data, strlen((char *)payload_data), tcp_udp_type);
    } else {
        DBGPRINT(DEBUG_ERROR, "tcp_udp_type IS ERROE!\n");
        ret = -1;
    }

    if (NULL != plug_in_rsp_root) {
        cJSON_Delete(plug_in_rsp_root);
    }
    
    return ret;
}


#endif

static if6_rsp_status if6_dev_do_plugin_serv_rsp (andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type, int rsp_code) {
    /*step 1: init data*/
    if6_rsp_status rsp_status = if6_rsp_timeout;
    unsigned int plugin_rsp_retry_cnt = 3;
    unsigned no_rsp_flg = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }

    if (0 == rsp_code) {
        do {
            DBGPRINT(DEBUG_TRACE, "plugin_rsp_retry_cnt: %d!\n", plugin_rsp_retry_cnt);
            plugin_rsp_retry_cnt--;
            /*step 2: send plug data*/
#ifdef UDP_DAT_ENC			
            if(if6_send_plugin_resp_data(al_ctx, tcp_udp_type, rsp_code) != 0) {
#else			
            if(if6_send_plugin_rsp_data(al_ctx, tcp_udp_type, rsp_code) != 0) {
#endif				
                DBGPRINT(DEBUG_ERROR, "if6_send_plugin_rsp_data fail!\n");
                return -1;
            }
            /*step3: wait for the response and error handleing*/
            rsp_status = if6_recv_serv_plugin_rsp_data(al_ctx, tcp_udp_type);
            DBGPRINT(DEBUG_TRACE, "if6_recv_serv_plugin_rsp_data , rsp_status = %d!\n", rsp_status);
            if (if6_rsp_timeout == rsp_status || if6_rsp_invalid== rsp_status) {
                no_rsp_flg = 1;//enable
            } else {
                no_rsp_flg = 0;//disable
                break;
            }
        } while (plugin_rsp_retry_cnt);
         /*no resp over 3 times, online again*/
        if (0 == plugin_rsp_retry_cnt && 1 == no_rsp_flg) {
            rsp_status = if6_rsp_re_online;
        }
    } else {
#ifdef UDP_DAT_ENC
        if(if6_send_plugin_resp_data(al_ctx, tcp_udp_type, -1) != 0) {
#else   
	if(if6_send_plugin_rsp_data(al_ctx, tcp_udp_type, -1) != 0) {
#endif			
                DBGPRINT(DEBUG_ERROR, "if6_send_plugin_rsp_data fail!\n");
                return -1;
        }
        rsp_status = if6_rsp_re_online;
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return rsp_status; 
}


/********************************************4.2 Wait for RequestPlug_in Reqst API*********************************/
if6_rsp_status if6_dev_requestplug_in(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    if6_rsp_status ret = if6_rsp_timeout;
    unsigned int len = 0;
    char dev_rnd_str[33]={0};

    pfirst_rsp_node = malloc(sizeof(response_data_node_t));
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (pfirst_rsp_node == NULL) {
        DBGPRINT(DEBUG_ERROR, "malloc buffer fail!\n");
        return -1;
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));

    if (if6_waiting_rsp(3, if6_plugin_req, tcp_udp_type, pfirst_rsp_node) == 0) {
        /*1: rpcmethod*/
        if (NULL != pfirst_rsp_node->node.plug_in_req.rpcmethod_value) {
            if (0 == strcmp(pfirst_rsp_node->node.plug_in_req.rpcmethod_value, "RequestPlug-in")) {
                /*2:Key*/

#if IF6_SIMULATOR_DEBUG
                char *local_key = "f11adc3949ba59abbe56e057f20f883e";//just for test
                if (0 == strcmp(local_key, pfirst_rsp_node->node.plug_in_req.key_value) && NULL != pfirst_rsp_node->node.plug_in_req.key_value)
#else 
                if ( NULL != pfirst_rsp_node->node.plug_in_req.key_value && NULL != al_ctx->if6_plugin_key && 
                        0 == memcmp(al_ctx->if6_plugin_key, pfirst_rsp_node->node.plug_in_req.key_value,strlen(pfirst_rsp_node->node.plug_in_req.key_value)))
#endif
                {
                    ret = if6_dev_do_plugin_serv_rsp(al_ctx, tcp_udp_type, 0);
                } else {

                    if (NULL == pfirst_rsp_node->node.plug_in_req.key_value){
                        DBGPRINT(DEBUG_ERROR, "rpcmethod is: %s\n", pfirst_rsp_node->node.plug_in_req.key_value);
                        ret =  if6_rsp_invalid; 
                    } else {
                        len = strlen(pfirst_rsp_node->node.plug_in_req.key_value);
                    
                        if (0 != gen_plugin_key(al_ctx, tcp_udp_type)) {
                            DBGPRINT(DEBUG_ERROR,"fail gen_checksn!\n");
                            return -1;
                        }
                        //case1: if new compute md5 is equal plug_in key, response : rspcode 0, and next DevRND
                        if ( 0 == memcmp(al_ctx->if6_plugin_key, pfirst_rsp_node->node.plug_in_req.key_value, len)) {
                            DBGPRINT(DEBUG_TRACE,"DevRND SN MD5 is Equal plug_in key al_ctx->if6_plugin_key: %s\n", al_ctx->if6_plugin_key);
                            DBGPRINT(DEBUG_TRACE,"             pfirst_rsp_node->plug_in_req.key_value: %s\n", pfirst_rsp_node->node.plug_in_req.key_value);
                            /*Create rnd devnum */
                            gen_devrnd(dev_rnd_str);
                            len = strlen(dev_rnd_str);
                            if (NULL != al_ctx->if6_devrnd) {
                                free(al_ctx->if6_devrnd);
                                al_ctx->if6_devrnd = NULL;
                            }
                            al_ctx->if6_devrnd =  malloc(len + 1);
                            if (al_ctx->if6_devrnd == NULL) {
                                DBGPRINT(DEBUG_ERROR,"DEVRND malloc fail!");
                                return -1;  
                            }
                            memset(al_ctx->if6_devrnd, 0, len + 1);
                            memcpy(al_ctx->if6_devrnd, dev_rnd_str, len + 1);
                            
                            ret = if6_dev_do_plugin_serv_rsp(al_ctx, tcp_udp_type, 0);
                            /*update save data*/
                            if (if6_rsp_success == ret) {
                                if (NULL != al_ctx->if6_plugin_key){
                                    free(al_ctx->if6_plugin_key);
                                    al_ctx->if6_plugin_key = NULL;
                                }
                                len = strlen(pfirst_rsp_node->node.plug_in_req.key_value);
                                al_ctx->if6_plugin_key = malloc(len + 1);
                                memset(al_ctx->if6_plugin_key, 0, len + 1);
                                memcpy(al_ctx->if6_plugin_key, pfirst_rsp_node->node.plug_in_req.key_value, len + 1);
                                DBGPRINT(DEBUG_TRACE,"Update Plug_in Key: %s", al_ctx->if6_plugin_key);
                            }
                        } else {
                            //case 2: new compute md5 not equal, goto boot:
                            DBGPRINT(DEBUG_WARN,"DevRND SN MD5 is Not Equal plug_in key al_ctx->if6_plugin_key: %s\n", al_ctx->if6_plugin_key);
                            DBGPRINT(DEBUG_WARN,"                                  plug_in_req.key_value: %s\n", pfirst_rsp_node->node.plug_in_req.key_value);
                            ret = if6_dev_do_plugin_serv_rsp(al_ctx, tcp_udp_type, -1);
                            ret = if6_rsp_fail;
                        }
                    }
                }
               
            } else {
                DBGPRINT(DEBUG_ERROR, "rpcmethod is: %s\n", pfirst_rsp_node->node.plug_in_req.rpcmethod_value);
                ret =  if6_rsp_invalid; 
            }
        } else {
            DBGPRINT(DEBUG_ERROR, "rpcmethod is NULL\n");
            ret =  if6_rsp_invalid;
        }

    }

    if (pfirst_rsp_node != NULL) {
        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return ret;
}



/********************************************4 Dev inform API*********************************/

static int if6_send_inform_data(andlink_context *al_ctx, if6_dev_send_inform *if6_inform_data, tcp_udp_status_t tcp_udp_type) {
    unsigned char *payload_data;
    int ret;
    cJSON *inform_root;
    cJSON *data_root;
    char *rpc_method = "data";
    int time_stamp = get_timestamp();
    int respCode = if6_inform_data->respcode;
    char *restCont = if6_inform_data->restcont;

     if (al_ctx == NULL|| NULL == if6_inform_data) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }
     
    DBGPRINT(DEBUG_TRACE,"==>\n");
    
    /*step1: json string composition */
    inform_root = cJSON_CreateObject();
    cJSON_AddStringToObject(inform_root, if6_send_inform_key.rpcmethod_key, rpc_method);
    cJSON_AddStringToObject(inform_root, if6_send_inform_key.mac_key, al_ctx->deviceMac);
    cJSON_AddStringToObject(inform_root, if6_send_inform_key.eventtype_key, if6_inform_data->eventtype);
    cJSON_AddNumberToObject(inform_root, if6_send_inform_key.timestamp_key, time_stamp);

    data_root = cJSON_CreateObject();
    cJSON_AddNumberToObject(data_root, if6_send_inform_data_key.respcode_key, respCode);
    cJSON_AddStringToObject(data_root, if6_send_inform_data_key.restcont_key, restCont);

    cJSON_AddItemToObject(inform_root, if6_send_inform_key.data_key, data_root);

    payload_data = (unsigned char *)cJSON_Print(inform_root);
    
    DBGPRINT(DEBUG_INFO, "payload data is:%s\n", payload_data);

    /*step3: send online playload*/
    /*step3.1: if is tcp should add length of the payload at head of data*/  
    if (tcp_udp_type == TCP || tcp_udp_type ==UDP) {
      /*step3.3 send data*/
      ret = if6_send_request(payload_data, strlen((char *)payload_data), tcp_udp_type);
    } else {
      DBGPRINT(DEBUG_ERROR, "tcp_udp_type IS ERROE!\n");
      
      ret = -1;
    }
    
    if (NULL != inform_root) {
        cJSON_Delete(inform_root);
    }
    
    return ret;
}

static int if6_recv_serv_inform_rsp_data(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    if6_rsp_status ret = if6_rsp_timeout;
    unsigned int wait_time = 0;
    pfirst_rsp_node = malloc(sizeof(response_data_node_t));

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if (pfirst_rsp_node == NULL) {
        DBGPRINT(DEBUG_ERROR, "malloc buffer fail!\n");
        return -1;
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));
#if IF6_SIMULATOR_DEBUG
    wait_time = 6*WAIT_ONLINE_RESP_TIMEOUT;
#else
    wait_time = WAIT_ONLINE_RESP_TIMEOUT/2;/*5s wait time*/
#endif
    if (if6_waiting_rsp(wait_time, if6_inform_serv_rsp, tcp_udp_type, pfirst_rsp_node) == 0)
    {
        if (pfirst_rsp_node->node.plug_in_serv_rsp.respcode_value == 0) {
            ret = if6_rsp_success;
        }else if (pfirst_rsp_node->node.plug_in_serv_rsp.respcode_value == if6_rsp_fail) {
            ret = if6_rsp_fail;
        }else {
            ret = if6_rsp_timeout;
        }
    }

    if (pfirst_rsp_node != NULL) {
        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    return ret;
}


if6_rsp_status if6_dev_inform(andlink_context *al_ctx, if6_dev_send_inform *if6_inform_data, tcp_udp_status_t tcp_udp_type) {
    
    /*step 1: init data*/
    int rsp_status = 0;
    unsigned int inform_retry_cnt = 3;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (al_ctx == NULL || NULL == if6_inform_data) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }
 
    do {
        DBGPRINT(DEBUG_TRACE, "inform_retry_cnt: %d\n", inform_retry_cnt);
        inform_retry_cnt--;
        
        /*step 2: send online data*/
        if(if6_send_inform_data(al_ctx, if6_inform_data, tcp_udp_type) != 0) {
            DBGPRINT(DEBUG_ERROR, "if6_send_inform_data data fail!\n");
            return -1;
        }
        /*step3: wait for the response and error handling*/
        rsp_status = if6_recv_serv_inform_rsp_data(al_ctx, tcp_udp_type);//need change
        DBGPRINT(DEBUG_TRACE, "if6_send_inform_data , rsp_status = %d!\n", rsp_status);
        if ( if6_rsp_fail == rsp_status || if6_rsp_timeout == rsp_status || if6_rsp_invalid== rsp_status) {
            sleep(10);//default sleep 10s
            rsp_status = if6_rsp_timeout;
        } else {
            break;
        }
    } while (inform_retry_cnt);
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return rsp_status; 
}

/********************************************5 Dissconnect Reqst API*********************************/
if6_rsp_status if6_send_common_response(if6_dev_common_response_value *comm_resp, tcp_udp_status_t tcp_udp_type) {
    int ret = -1;
    cJSON *comm_resp_root;

    /*step 1: init data*/
    unsigned char *payload_data;
    
    DBGPRINT(DEBUG_TRACE, "%s==>\n", __FUNCTION__);
    if (comm_resp == NULL || NULL == comm_resp->id_value) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return -1;
    }
    
    /*step2: json string composition */
    comm_resp_root = cJSON_CreateObject();
    if (comm_resp->id_value) {
        cJSON_AddNumberToObject(comm_resp_root, if6_common_Resp_Key.respcode_key, comm_resp->respcode_value);
        cJSON_AddStringToObject(comm_resp_root, if6_common_Resp_Key.id_key, comm_resp->id_value);
        /*not necessary*/
        if (NULL != if6_common_Resp_Key.restcont_key) {
            cJSON_AddStringToObject(comm_resp_root, if6_common_Resp_Key.restcont_key, comm_resp->restcont_value);
        }
    } else {
        DBGPRINT(DEBUG_ERROR ,"id string value parameter!\n");
        return -1;
    }

    payload_data = (unsigned char *)cJSON_Print(comm_resp_root);
    
    DBGPRINT(DEBUG_INFO,"payload data is:%s\n", payload_data);
    
    if (tcp_udp_type == TCP || tcp_udp_type ==UDP) {
      /*step3.3 send data*/
#ifdef UDP_DAT_ENC
      ret = if6_send_response(payload_data, strlen((char *)payload_data), tcp_udp_type);
#else	  
      ret = if6_send_request(payload_data, strlen((char *)payload_data), tcp_udp_type);
#endif
    } else {
      DBGPRINT(DEBUG_ERROR, "tcp_udp_type is ERROE!\n");
      ret = -1;
    }

    if (NULL != comm_resp_root) {
        cJSON_Delete(comm_resp_root);
    }
    return ret;
}

/********************************************5 Do disconect_tcp API*********************************/
if6_rsp_status if6_dev_disconect_tcp(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type) {
    response_data_node_t *pfirst_rsp_node = NULL;
    if6_rsp_status ret = if6_rsp_timeout;
    if6_dev_common_response_value *comm_rsp = NULL;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
     if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR ,"input invalide parameter!\n");
        return if6_input_error;
    }

    if (pfirst_rsp_node == NULL) {
        pfirst_rsp_node = malloc(sizeof(response_data_node_t));
        if (pfirst_rsp_node == NULL) {
            DBGPRINT(DEBUG_ERROR, "pfirst_rsp_node malloc buffer fail!\n");
            return -1;
        }
    }
    memset(pfirst_rsp_node, 0, sizeof(response_data_node_t));

    if (comm_rsp == NULL) {
        comm_rsp = malloc(sizeof(if6_dev_common_response_value));
        if (comm_rsp == NULL) {
            DBGPRINT(DEBUG_ERROR, "comm_rsp malloc buffer fail!\n");
            return -1;
        }
    }
    memset(comm_rsp, 0, sizeof(if6_dev_common_response_value));

    if (if6_waiting_rsp(10, if6_disconn_tcp_req, tcp_udp_type, pfirst_rsp_node) == 0) {
        DBGPRINT(DEBUG_TRACE, "if6_waiting_rsp ok\n");
#if 1
        /*1: rpcmethod*/
        if (NULL != pfirst_rsp_node->node.discon_tcp.rpcmethod_value) {
            if (0 == strcmp(pfirst_rsp_node->node.discon_tcp.rpcmethod_value, "Disconnect")) {
                /*2:close tcp and send response*/

                if (NULL != pfirst_rsp_node->node.discon_tcp.id_value) {
                    DBGPRINT(DEBUG_TRACE, "discon_tcp.id_value: %s!\n", pfirst_rsp_node->node.discon_tcp.id_value);
                    
                    comm_rsp->id_value = pfirst_rsp_node->node.discon_tcp.id_value;
                    comm_rsp->respcode_value = 0;
                    //2.1 send response
                    ret = if6_send_common_response(comm_rsp, tcp_udp_type);

                    if (NULL != pfirst_rsp_node->node.discon_tcp.id_value) {
                        free(pfirst_rsp_node->node.discon_tcp.id_value);
                        pfirst_rsp_node->node.discon_tcp.id_value = NULL;
                    }
                    //2.2 do close tcp session, todo: need check
                    if6tcp_destroy_session();
                } else {
                    DBGPRINT(DEBUG_ERROR, "id_value is NULL\n");
                }
            } else {
                DBGPRINT(DEBUG_ERROR, "rpcmethod is: %s\n", pfirst_rsp_node->node.plug_in_req.rpcmethod_value);
                ret =  if6_rsp_invalid; 
            }
            if (NULL != pfirst_rsp_node->node.discon_tcp.rpcmethod_value) {
                free(pfirst_rsp_node->node.discon_tcp.rpcmethod_value);
                pfirst_rsp_node->node.discon_tcp.rpcmethod_value = NULL;
            }

            if6_get_rsp(if6_clear_all, tcp_udp_type, pfirst_rsp_node);
                
        } else {
            DBGPRINT(DEBUG_ERROR, "rpcmethod is NULL\n");
            ret =  if6_rsp_invalid;
        }
#endif
    }

    if(comm_rsp != NULL) {
        free(comm_rsp);
        comm_rsp = NULL;
    }

    if (pfirst_rsp_node != NULL) {
        free(pfirst_rsp_node);
        pfirst_rsp_node = NULL;
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return ret;
}


static int if6_send_data_info(andlink_context *al_ctx, info_event_t info_type) {

    cJSON *root = NULL, *sub_root = NULL;
    char *respCont = NULL;
    char *payload_data = NULL;

     DBGPRINT(DEBUG_TRACE, "==>infotype = %d\n", info_type);

    if(info_type == FILE_EVENT_2000) {
        respCont = "File TRansfer Complete";
    } else if(info_type == FILE_EVENT_2001) {
        respCont = "File Upgrade Success";
    } else {
        respCont = "Unknow Error";
    }

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "RPCMethod", "data");
    cJSON_AddStringToObject(root, "MAC", al_ctx->deviceMac);
    cJSON_AddStringToObject(root, "eventType", "FILE");
    cJSON_AddNumberToObject(root, "timestamp", get_timestamp());

    sub_root = cJSON_CreateObject();
    cJSON_AddNumberToObject(sub_root, "respCode", info_type);
    cJSON_AddStringToObject(sub_root, "respCont", respCont);

    cJSON_AddItemToObject(root, "data", sub_root);
    
    payload_data = cJSON_Print(root);

    if6_send_request((unsigned char *)payload_data, strlen(payload_data), TCP);
    
    return 0;
}

static int if6_recv_data_info_resp() {
    return 0;
}

int if6_data_info(andlink_context *al_ctx, info_event_t info_type) {
    
    DBGPRINT(DEBUG_TRACE, "==>infotype = %d\n", info_type);
    
    if6_send_data_info(al_ctx, info_type);

    if6_recv_data_info_resp();
    
    return 0;
}


