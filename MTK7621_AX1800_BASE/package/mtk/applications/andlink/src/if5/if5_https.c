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
    if5_https.c

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/12     First implementation HTTPS of andlink V2.6 spec
*/

#include <if5_https.h>
#include <cJSON.h>
#include <string.h>
#include <utils.h>
#include <data.h>

/*for device auto register get cloud gateway url const definition*/
const if5_dev_getcgw_req_key if5deviceGetCGWReqKey =
{"deviceType","productToken"};
const if5_dev_getcgw_resp_key if5deviceGetCGWRespKey =
{"resultCode","gwAddress","gwAddress2","respCode","respCont "};

/*for device register const definition*/
const if5_dev_reg_request_key if5deviceRegReqKey =
{ "deviceMac","deviceType","productToken","timestamp" };
const if5_dev_reg_response_key if5deviceRegRespKey =
{ "gwToken","deviceId","deviceToken","andlinkToken","respCode","respCont" };

/*for device online const definition*/
const if5_dev_online_request_key if5device_Online_ReqKey =
{ "", "", "deviceId","deviceMac","deviceType","firmwareVersion","softwareVersion","PPPOEuser","WorkingMode","ipAddress","timestamp","XData" };
const if5_dev_onlinexdata_request_key if5device_OnlineXdata_Key =
{ "deviceVendor","deviceModel","deviceMac","deviceSn","FlashSize","RamSize","apUplinkType","radio5","SyncCode" };
const if5_dev_online_response_key if5device_Online_RespKey =
{ "timestamp","mqttUrl","mqttClientId","mqttUser","mqttPassword","mqttKeepalive","respCode","respCont" };


/****************************common tx rx data API***************************************/
int if5_https_send_data(if5_https_ctx *if5_https_sess) {
    DBGPRINT(DEBUG_OFF," ========>!\n");
    CURLcode res = CURLE_OK;
    if (NULL == if5_https_sess || NULL ==if5_https_sess->url_ctx || NULL == if5_https_sess->https_send_buf) {
       DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1; 
    }

    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_POSTFIELDS, if5_https_sess->https_send_buf);
    res = curl_easy_perform(if5_https_sess->url_ctx);
    if(res != CURLE_OK)
      DBGPRINT(DEBUG_ERROR, "curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
    DBGPRINT(DEBUG_OFF," <========!\n");
    return res;
}

static size_t if5_https_recv_data(void *contents, size_t size, size_t nmemb, void *userp)
{
    DBGPRINT(DEBUG_OFF,"==>\n");
    size_t realsize = size * nmemb;
    if5_https_recv_buf *mem = (if5_https_recv_buf *)userp;

    char *ptr = realloc(mem->recv_buf, mem->size + realsize + 1);
    if(!ptr) {
        /* out of memory! */ 
        printf("not enough memory (realloc returned NULL)\n");
        return 0;
    }

    mem->recv_buf = ptr;
    memcpy(&(mem->recv_buf[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->recv_buf[mem->size] = 0;
    DBGPRINT(DEBUG_OFF," Recv Buf:\n        %s\n", mem->recv_buf);
    DBGPRINT(DEBUG_OFF," <==\n");
    return realsize;
}


/****************************HTTPS OPS API***************************************/
static int if5_https_init(andlink_context *al_ctx, if5_https_ctx *if5_https_sess) {
    char *https_open_url = NULL;
    char *https_register_url = NULL;
    char *https_userkey_header = NULL;
    char *https_online_url = NULL;
    char *register_uri = "/device/inform/bootstrap";
    char *online_uri = "/device/inform/boot";
    char *user_key = "User-Key:";
    int len = 0;
    
    if (if5_https_sess == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }
    /* it will init both ssl  */ 
    if5_https_sess->res = curl_global_init(CURL_GLOBAL_ALL);
    if (CURLE_OK != if5_https_sess->res) {
        DBGPRINT(DEBUG_ERROR,"curl global init fail\n");
        return -1;
    }
    
    if5_https_sess->url_ctx = curl_easy_init();
    if (NULL == if5_https_sess->url_ctx) {
        DBGPRINT(DEBUG_ERROR," curl_easy_init fail, url_ctx is NULL!");
        return -1;
    }

    /*https heads init data*/
    if5_https_sess->headers = curl_slist_append(if5_https_sess->headers, "Content-Type:application/json;charset=UTF-8");
    if5_https_sess->headers = curl_slist_append(if5_https_sess->headers, "Accept: application/json");

    switch (if5_https_sess->if5_https_type) {
        case if5_typ_get_cgwurl:
        {
            /*https headers*/
            curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_HTTPHEADER, if5_https_sess->headers);
            /*open url*/
            if (NULL == al_ctx->if5_open_url) {
                DBGPRINT(DEBUG_ERROR,"if5_open_url is null\n");
                return -1;
            }
            /*url string*/
            len = strlen(al_ctx->if5_open_url);
            https_open_url = (char *) os_malloc(https_open_url, len);
            if (NULL == https_open_url) {
                DBGPRINT(DEBUG_ERROR, "https_open_url malloc memory fail!\n");
                return -1;
            }
            memset(https_open_url, 0, len);
            strncpy(https_open_url, al_ctx->if5_open_url, strlen(al_ctx->if5_open_url));
            DBGPRINT(DEBUG_TRACE, "https_open_url is: %s\n", https_open_url);
            curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_URL, https_open_url);
            
            break;
        }
        case if5_typ_register:
        {
            /*user-key header*/
            if (al_ctx->is_bind == 1){
                /*app user key*/
                if (NULL == al_ctx->if5_userKey) {
                DBGPRINT(DEBUG_ERROR,"if5_userKey is null\n");
                return -1;
                }
                len = strlen(al_ctx->if5_userKey) + strlen(user_key);
            }else {
                /*default user key*/
                if (NULL == al_ctx->if5_open_key) {
                DBGPRINT(DEBUG_ERROR,"if5_userKey is null\n");
                return -1;
                }
                len = strlen(al_ctx->if5_open_key) + strlen(user_key);
            }
            https_userkey_header = (char *) os_malloc(https_userkey_header, len);
            if (NULL == https_userkey_header) {
                DBGPRINT(DEBUG_ERROR,"https_userkey_header is null malloc fail\n");
                return -1;
            }
            memset(https_userkey_header, 0, len);
            strncpy(https_userkey_header, user_key, strlen(user_key));

            if (al_ctx->is_bind == 1) {
                /*bind userkey from phone app*/
                strncat(https_userkey_header, al_ctx->if5_userKey, strlen(al_ctx->if5_userKey));
            }else {
                /*unbind userkey from default key*/
                strncat(https_userkey_header, al_ctx->if5_open_key, strlen(al_ctx->if5_open_key));
            }
            
            if5_https_sess->headers = curl_slist_append(if5_https_sess->headers, https_userkey_header);
            curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_HTTPHEADER, if5_https_sess->headers);
            DBGPRINT(DEBUG_TRACE, "https_userkey_header is: %s\n", https_userkey_header);

            /*url string*/
            if (NULL == al_ctx->if5_cgw_address2) {
                DBGPRINT(DEBUG_ERROR,"if5_cgw_address2 is null\n");
                return -1;
            }
            len = strlen(al_ctx->if5_cgw_address2) + strlen(register_uri);
            https_register_url = os_malloc(https_register_url, len);
            if (NULL == https_register_url) {
                DBGPRINT(DEBUG_ERROR, "https_register_url malloc memory fail!\n");
                return -1;
            }
            memset(https_register_url, 0, len);
            strncpy(https_register_url, al_ctx->if5_cgw_address2, strlen(al_ctx->if5_cgw_address2));
            strncat(https_register_url, register_uri, strlen(register_uri)+1);

            curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_URL, https_register_url);
               DBGPRINT(DEBUG_TRACE, "https_register_url is: %s\n", https_register_url);
            break;
        }
        case if5_typ_online:
        {
            /*https header*/
            curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_HTTPHEADER, if5_https_sess->headers);
            /*url string*/
            len = strlen(al_ctx->if5_cgw_address2) + strlen(online_uri);
            https_online_url = (char *) os_malloc(https_online_url, len);
            if (NULL == https_online_url) {
                DBGPRINT(DEBUG_ERROR, "https_register_url malloc memory fail!\n");
                return -1;
            }
            memset(https_online_url, 0, len);
            strncpy(https_online_url, al_ctx->if5_cgw_address2, strlen(al_ctx->if5_cgw_address2));
            strncat(https_online_url, online_uri, strlen(online_uri)+1);

            curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_URL, https_online_url);
            break;
        }
        
        }
    /*set dns*/
    //curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_DNS_INTERFACE, "eth0");
    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_DNS_SERVERS, "114.114.114.114");

    /*set http timeout time 30s*/
    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_TIMEOUT, 30L);

    /*recv function init data*/
    if5_https_sess->https_recv_buf = os_malloc(if5_https_sess->https_recv_buf, sizeof(if5_https_recv_buf));
    if (NULL == if5_https_sess->https_recv_buf){
        DBGPRINT(DEBUG_ERROR,"ERROR:malloc fail\n");
        return -1;
    }

    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_POST, 1L);
    /*ssl certificate*/
    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_SSL_VERIFYPEER, false);
    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_SSL_VERIFYHOST, false);

    /*reponse call back func*/
    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_WRITEFUNCTION, if5_https_recv_data);
    curl_easy_setopt(if5_https_sess->url_ctx, CURLOPT_WRITEDATA, (void *)if5_https_sess->https_recv_buf);

    /*free memory*/
	os_free(https_open_url);
    os_free(https_register_url);
    os_free(https_online_url);
    os_free(https_userkey_header);

    return 0;
}

int if5_https_deinit(if5_https_ctx *if5_https_sess){
    if (NULL == if5_https_sess) {
        DBGPRINT(DEBUG_ERROR, "input is invalid parameter!\n");
        return -1;
    }

    /*headers*/
    if (if5_https_sess->headers)
        curl_slist_free_all(if5_https_sess->headers); /* free the header list*/

    /*url*/
    if (if5_https_sess->url_ctx)
        curl_easy_cleanup(if5_https_sess->url_ctx);
    curl_global_cleanup();
    return 0;
}

/****************************ANDLINK OPS API***************************************/

/*************************************************
*
*Function name : https_sess_mem_alloc()
*Description   : https session memory malloc
*Parameter    :
*        @if5_https_sess   htttps sessions
*
*Return        :
*        NULL  Fail,  other  Success
*other         :
*        NA
*************************************************/
static void * https_sess_mem_alloc(if5_https_ctx *if5_https_sess) {
    /*malloc https session recv*/
    if5_https_sess = (if5_https_ctx *)os_malloc(if5_https_sess, sizeof(if5_https_ctx));
    if (if5_https_sess == NULL) {
        DBGPRINT(DEBUG_ERROR," malloc fail!");
        return NULL;
    }

    /*malloc recv buffer*/
    if5_https_sess->https_recv_buf = os_malloc(if5_https_sess->https_recv_buf, sizeof(if5_https_recv_buf));
    if (NULL == if5_https_sess->https_recv_buf ) {
        DBGPRINT(DEBUG_ERROR," https_recv_buf malloc fail!");
        os_free(if5_https_sess);
        if5_https_sess = NULL;
        return NULL;
    }

    return if5_https_sess;
}
/*************************************************
*
*Function name : https_sess_mem_free()
*Description   : https session memory free
*Parameter    :
*        @if5_https_sess   htttps sessions
*
*Return        :
*        0:  Success , other fail
*other         :
*        NA
*************************************************/

static int https_sess_mem_free(if5_https_ctx *if5_https_sess) {
    if (NULL != if5_https_sess) {
        if (NULL != if5_https_sess->https_recv_buf) {
            if (NULL != if5_https_sess->https_recv_buf->recv_buf) {
                free(if5_https_sess->https_recv_buf->recv_buf);
                if5_https_sess->https_recv_buf->recv_buf = NULL;
            }
            if5_https_sess->https_recv_buf->size = 0;
            free(if5_https_sess->https_recv_buf);
            if5_https_sess->https_recv_buf = NULL;
        }
        free(if5_https_sess);
        if5_https_sess = NULL;
        DBGPRINT(DEBUG_TRACE,"if5_https_sess free success!\n");
        return 0;
    }else {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
        return -1;
    }
}


int if5_register_https_request(andlink_context *al_ctx, if5_https_ctx *if5_https_sess) {
    cJSON *register_root = NULL;
    int time_stamp = 0;
    int res = CURLE_OK;
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }
    time_stamp = get_timestamp();
    /*register info cjson*/
    register_root = cJSON_CreateObject();
    cJSON_AddStringToObject(register_root, if5deviceRegReqKey.deviceMac_key, al_ctx->deviceMac);
    cJSON_AddStringToObject(register_root, if5deviceRegReqKey.deviceType_key, al_ctx->deviceType);
    cJSON_AddStringToObject(register_root, if5deviceRegReqKey.productToken_key, al_ctx->productToken);
    cJSON_AddNumberToObject(register_root, if5deviceRegReqKey.timestamp_key, time_stamp);
    if5_https_sess->https_send_buf = cJSON_Print(register_root);
    DBGPRINT(DEBUG_TRACE,"Register HTTPS PAYLOAD:\n%s\n", if5_https_sess->https_send_buf);
    /*send data*/
    res = if5_https_send_data(if5_https_sess);
    /*free*/
    if (NULL != register_root) {
        cJSON_Delete(register_root);
    }
    return res;
}



int if5_register_https_response(andlink_context *al_ctx, if5_https_ctx *if5_https_sess)
{
    cJSON *root = NULL;
    cJSON *gwtoken_value_item = NULL;
    cJSON *deviceid_value_item = NULL;
    cJSON *devicetoken_value_item = NULL;
    cJSON *andlinktoken_value_item = NULL;
    cJSON *respcode_value_item = NULL;
    unsigned int len = 0;
	char SetStr[256] = {0};
	int UciRet = 0;
    if ( NULL == al_ctx || NULL == if5_https_sess) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }

    if ( NULL == if5_https_sess->https_recv_buf ||
         NULL == if5_https_sess->https_recv_buf->recv_buf) {
        DBGPRINT(DEBUG_ERROR," https recv buffer is null\n");
        return -1;
    }
    root = cJSON_Parse(if5_https_sess->https_recv_buf->recv_buf);
    if (NULL == root){
        DBGPRINT(DEBUG_ERROR," https field data is NULL\n");
        return -1;
    }
 
    /*respcode value*/
    respcode_value_item = cJSON_GetObjectItem(root, if5deviceRegRespKey.respCode_key);

    if (respcode_value_item != NULL && CLIENT_STATUS_SUCCESS != respcode_value_item->valueint) {
        DBGPRINT(DEBUG_WARN, "respCode: %d\n",respcode_value_item->valueint);
        return respcode_value_item->valueint;
    }else {
        /*gwToken*/
        gwtoken_value_item = cJSON_GetObjectItem(root, if5deviceRegRespKey.gwToken_key);
        if (NULL == gwtoken_value_item){
            DBGPRINT(DEBUG_ERROR," gwToken is invalid\n");
        }else if (NULL != gwtoken_value_item->valuestring && strlen(gwtoken_value_item->valuestring) > 0) {
            len = strlen(gwtoken_value_item->valuestring);
            al_ctx->if5_gwToken = os_malloc(al_ctx->if5_gwToken, len);
            if (NULL == al_ctx->if5_gwToken) {
                DBGPRINT(DEBUG_ERROR,"malloc fail\n");
                return -1;
            }
            memcpy(al_ctx->if5_gwToken, gwtoken_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"al_ctx->if5_gwToken: %s\n", al_ctx->if5_gwToken);
            //andlink_nvram_set(IF5_KEY_GW_TOKEN, al_ctx->if5_gwToken, false);
            snprintf(SetStr, sizeof(SetStr), "andlink.andlink.gwToken_if5=%s", al_ctx->if5_gwToken);
			UciRet = ucix_set(SetStr);
			if(UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "===andlink set gwToken_if5 error\n");
				ucix_revert("andlink");	
				return -1;
			}
        }else {
           DBGPRINT(DEBUG_ERROR,"Not have gwToken!\n"); 
        }
        /*deviceid*/
        deviceid_value_item = cJSON_GetObjectItem(root, if5deviceRegRespKey.deviceId_key);
        if (NULL == deviceid_value_item){
            DBGPRINT(DEBUG_ERROR," deviceid is invalid\n");
        }else if (NULL != deviceid_value_item->valuestring && strlen(deviceid_value_item->valuestring) > 0) {
            len = strlen(deviceid_value_item->valuestring);
            al_ctx->if5_deviceId= os_malloc(al_ctx->if5_deviceId, len);
            if (NULL == al_ctx->if5_deviceId) {
                DBGPRINT(DEBUG_ERROR,"malloc fail\n");
                return -1;
            }
            memcpy(al_ctx->if5_deviceId, deviceid_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"al_ctx->if5_deviceId: %s\n", al_ctx->if5_deviceId);
            //andlink_nvram_set(IF5_KEY_DEVICE_ID, al_ctx->if5_deviceId, false);
            snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceId_if5=%s", al_ctx->if5_deviceId);
			UciRet = ucix_set(SetStr);
			if(UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "===andlink set deviceId_if5 error\n");
				ucix_revert("andlink");	
				return -1;
			}
        }else {
            DBGPRINT(DEBUG_ERROR,"Not have device ID!\n"); 
        }

        /*deviceToken*/
        devicetoken_value_item = cJSON_GetObjectItem(root, if5deviceRegRespKey.deviceToken_key);
        if (NULL == devicetoken_value_item){
            DBGPRINT(DEBUG_ERROR," deviceid is invalid\n");
        }else if (NULL != devicetoken_value_item->valuestring && strlen(devicetoken_value_item->valuestring) > 0) {
            len = strlen(devicetoken_value_item->valuestring);
            al_ctx->if5_deviceToken= os_malloc(al_ctx->if5_deviceToken, len + 1);
            if (NULL == al_ctx->if5_deviceToken) {
                DBGPRINT(DEBUG_ERROR,"malloc fail\n");
                return -1;
           }
           memcpy(al_ctx->if5_deviceToken, devicetoken_value_item->valuestring, len);
           DBGPRINT(DEBUG_TRACE,"al_ctx->if5_deviceToken: %s\n", al_ctx->if5_deviceToken);
           //andlink_nvram_set(IF5_KEY_DEVICE_TOKE, al_ctx->if5_deviceToken, false);
            snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceToken_if5=%s", al_ctx->if5_deviceToken);
			UciRet = ucix_set(SetStr);
			if(UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "===andlink set deviceToken_if5 error\n");
				ucix_revert("andlink");	
				return -1;
			}
        }else {
           DBGPRINT(DEBUG_ERROR,"Not have device token!\n"); 
        }

        /*andlinkToken*/
         andlinktoken_value_item = cJSON_GetObjectItem(root, if5deviceRegRespKey.andlinkToken_key);
        if (NULL == andlinktoken_value_item){
            DBGPRINT(DEBUG_ERROR," deviceid is invalid\n");
        }else if (NULL != andlinktoken_value_item->valuestring && strlen(andlinktoken_value_item->valuestring) > 0) {
            len = strlen(andlinktoken_value_item->valuestring);
            al_ctx->if5_andlinkToken = (char *)os_malloc(al_ctx->if5_andlinkToken,len + 1);
            if (NULL == al_ctx->if5_andlinkToken) {
                DBGPRINT(DEBUG_ERROR,"malloc fail\n");
                return -1;
           }
           memcpy(al_ctx->if5_andlinkToken, andlinktoken_value_item->valuestring, len);
           DBGPRINT(DEBUG_TRACE,"al_ctx->if5_andlinkToken: %s\n", al_ctx->if5_andlinkToken);
           //andlink_nvram_set(IF5_KEY_ANDLINK_TOKEN, al_ctx->if5_andlinkToken, false);
            snprintf(SetStr, sizeof(SetStr), "andlink.andlink.andlinkToken_if5=%s", al_ctx->if5_andlinkToken);
			UciRet = ucix_set(SetStr);
			if(UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "===andlink set andlinkToken_if5 error\n");
				ucix_revert("andlink");	
				return -1;
			}
        }else {
           DBGPRINT(DEBUG_ERROR,"Not have andlink token!\n"); 
        }
    }

    //commit_setting();
    UciRet = ucix_commit("andlink", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_commit error\n");				
		return -1;
	}
    return 0;
}


/*************************************************
*
*Function name : if5_dev_register()
*Description   :andlink spec2.6 
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_dev_register(andlink_context *al_ctx){
   if5_https_ctx *if5_https_sess =  NULL;
   int ret = 0;
   DBGPRINT(DEBUG_TRACE, "==>\n");
   
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!\n");
        return -1;
    }

    /*https session alloc*/
    if5_https_sess = https_sess_mem_alloc(if5_https_sess);

    if (NULL == if5_https_sess) {
        DBGPRINT(DEBUG_ERROR," if5_https_sess malloc fail!\n");
        return -1;
    }

    /*init*/
    if5_https_sess->if5_https_type = if5_typ_register;
    ret = if5_https_init(al_ctx, if5_https_sess);
    if (ret < 0) {
       DBGPRINT(DEBUG_ERROR,"HTTPS INIT fail!\n");
       return -1;
    }
    /*send*/
    ret = if5_register_https_request(al_ctx, if5_https_sess);
    if (ret < 0) {
        DBGPRINT(DEBUG_ERROR,"HTTPS send fail!\n");
        goto error;
    }else if (ret != CURLE_OK) {
        DBGPRINT(DEBUG_ERROR,"HTTPS recev fail, error_code: %d !\n", ret);
        goto error;
    }else {
        /*recev handle func*/
        DBGPRINT(DEBUG_TRACE,"HTTPS recev OK!\n");
        DBGPRINT(DEBUG_TRACE,"HTTPS recev DATA:\n%s\n", if5_https_sess->https_recv_buf->recv_buf);
        if (0 != if5_register_https_response(al_ctx, if5_https_sess)) {
            DBGPRINT(DEBUG_ERROR,"if5_register_https_response fail!\n");
            goto error;
        }
    }

    /*deinit*/
    if5_https_deinit(if5_https_sess);

    /*free https session memory*/
    if (0 != https_sess_mem_free(if5_https_sess)) {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
    }
    return 0;

error:
    /*deinit*/
    if5_https_deinit(if5_https_sess);

    /*free https session memory*/
    if (0 != https_sess_mem_free(if5_https_sess)) {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
    }
    return -1;
}


/*************************************************
*
*Function name : if5_get_cgw_request()
*Description   :andlink spec2.6 v1.3.2 beta-2019-03-15 sepc
                add, unregister&bind status need sent data
                to a special open_url to get cloud gw URL
                send deviceType and productToken
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_get_cgw_request(andlink_context *al_ctx, if5_https_ctx *if5_https_sess) {
    cJSON *cgw_root = NULL;
    int res = CURLE_OK;
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }
    /*register info cjson*/
    cgw_root = cJSON_CreateObject();
    if (!cgw_root){
        DBGPRINT(DEBUG_ERROR,"creat cgw_root cJSON opject Fail!\n");
        exit(1);
    }
    cJSON_AddStringToObject(cgw_root, if5deviceGetCGWReqKey.deviceType_key, al_ctx->deviceType);
    cJSON_AddStringToObject(cgw_root, if5deviceGetCGWReqKey.productToken_key, al_ctx->productToken);
    if5_https_sess->https_send_buf = cJSON_Print(cgw_root);
    DBGPRINT(DEBUG_TRACE,"HTTPS PAYLOAD:\n%s\n\n", if5_https_sess->https_send_buf);
    /*send data*/
    res = if5_https_send_data(if5_https_sess);
    /*free*/
    if (NULL != cgw_root) {
        cJSON_Delete(cgw_root);
    }
    return res;
}


/*************************************************
*
*Function name : if5_get_cgw_response()
*Description   :andlink spec2.6 beta-2019-03-15 sepc
                add, unregister&bind status need sent data
                to a special open_url to get cloud gw URL
                get cloud address for https register
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_get_cgw_response(andlink_context *al_ctx, if5_https_ctx *if5_https_sess)
{
    cJSON *root = NULL;
    cJSON *result_val_item = NULL;
    cJSON *gwaddr_val_item = NULL;
    cJSON *gwaddr2_val_item = NULL;/*MQTT address*/
    cJSON *respcode_val_item = NULL;
    unsigned int len = 0;

    if ( NULL == al_ctx || NULL == if5_https_sess) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }

    if ( NULL == if5_https_sess->https_recv_buf ||
         NULL == if5_https_sess->https_recv_buf->recv_buf) {
        DBGPRINT(DEBUG_ERROR," https recv buffer is null\n");
        return -1;
    }
    root = cJSON_Parse(if5_https_sess->https_recv_buf->recv_buf);
    if (NULL == root){
        DBGPRINT(DEBUG_ERROR," https field data is NULL\n");
        return -1;
    }
 
    /*result value*/
    result_val_item = cJSON_GetObjectItem(root, if5deviceGetCGWRespKey.resultCode_key);

    if (result_val_item != NULL && 0 == result_val_item->valueint) {
        /*gwaddr*/
        gwaddr_val_item= cJSON_GetObjectItem(root, if5deviceGetCGWRespKey.gwAddress_key);
        if (NULL == gwaddr_val_item){
            DBGPRINT(DEBUG_ERROR," gwaddr is invalid\n");
        }else if (NULL != gwaddr_val_item->valuestring && strlen(gwaddr_val_item->valuestring) > 0) {
            DBGPRINT(DEBUG_TRACE,"gwaddr_val_item: %s\n", gwaddr_val_item->valuestring);
        }else {
           DBGPRINT(DEBUG_ERROR,"Not have gwaddress!\n"); 
        }
        /*gwaddress2*/
        gwaddr2_val_item = cJSON_GetObjectItem(root, if5deviceGetCGWRespKey.gwAddress2_key);
        if (NULL == gwaddr2_val_item){
            DBGPRINT(DEBUG_ERROR," deviceid is invalid\n");
        }else if (NULL != gwaddr2_val_item->valuestring && strlen(gwaddr2_val_item->valuestring) > 0) {
            len = strlen(gwaddr2_val_item->valuestring);
            al_ctx->if5_cgw_address2= os_malloc(al_ctx->if5_cgw_address2, len);
            if (NULL == al_ctx->if5_cgw_address2) {
                DBGPRINT(DEBUG_ERROR,"malloc fail\n");
                exit(1);
            }
            memcpy(al_ctx->if5_cgw_address2, gwaddr2_val_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"al_ctx->if5_cgw_address2: %s\n", al_ctx->if5_cgw_address2);
        }else {
            DBGPRINT(DEBUG_ERROR,"Not have gwaddress2!\n"); 
        }

    }else {
        DBGPRINT(DEBUG_WARN,"Recv fail Response: %s!\n", if5_https_sess->https_recv_buf->recv_buf);

        /*respcode*/
        respcode_val_item = cJSON_GetObjectItem(root, if5deviceGetCGWRespKey.respCode_key);
        if (NULL == respcode_val_item){
            DBGPRINT(DEBUG_ERROR," deviceid is invalid\n");
            return -1;
        }
        return respcode_val_item->valueint;
    }
    return 0;
}

/*************************************************
*
*Function name : if5_get_cgw_url()
*Description   :andlink spec2.6 beta-2019-03-15 sepc
                add, unregister&bind status need sent date
                to a special open_url to get cloud gw URL
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_get_cgw_url(andlink_context *al_ctx){
   if5_https_ctx *if5_https_sess =  NULL;
   int ret = 0;
   DBGPRINT(DEBUG_TRACE, "==>\n");
   
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!\n");
        return -1;
    }

    /*https session alloc*/
    if5_https_sess = https_sess_mem_alloc(if5_https_sess);

    if (NULL == if5_https_sess) {
        DBGPRINT(DEBUG_ERROR," if5_https_sess malloc fail!\n");
        return -1;
    }

    /*init*/
    if5_https_sess->if5_https_type = if5_typ_get_cgwurl;
    ret = if5_https_init(al_ctx, if5_https_sess);
    if (ret < 0) {
       DBGPRINT(DEBUG_ERROR,"HTTPS INIT fail!\n");
       return -1;
    }
    /*send*/
    ret = if5_get_cgw_request(al_ctx, if5_https_sess);
    if (ret < 0) {
        DBGPRINT(DEBUG_ERROR,"HTTPS send fail!\n");
        goto error;
    }else if (ret != CURLE_OK) {
        DBGPRINT(DEBUG_ERROR,"HTTPS recev fail, error_code: %d !\n", ret);
        goto error;
    }else {
        /*recev handle func*/
        DBGPRINT(DEBUG_TRACE,"HTTPS recev OK!\n");
        DBGPRINT(DEBUG_TRACE,"HTTPS recev DATA:\n%s\n", if5_https_sess->https_recv_buf->recv_buf);
        if (0 != if5_get_cgw_response(al_ctx, if5_https_sess)) {
            DBGPRINT(DEBUG_ERROR,"if5_get_cgw_response fail!\n");
            goto error;
        }
    }

    /*deinit*/
    if5_https_deinit(if5_https_sess);

    /*free https session memory*/
    if (0 != https_sess_mem_free(if5_https_sess)) {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
    }
    return 0;

error:
    /*deinit*/
    if5_https_deinit(if5_https_sess);

    /*free https session memory*/
    if (0 != https_sess_mem_free(if5_https_sess)) {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
    }
    return -1;
}

/****************************ANDLINK Online OPS API***************************************/

/*************************************************
*
*Function name : if5_online_https_request()
*Description   : andlink spec2.6 if5 https device register 
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA

*************************************************/

int if5_online_https_request(andlink_context *al_ctx, if5_https_ctx *if5_https_sess) {
    cJSON *online_root = NULL;
    cJSON *xData_root = NULL;
    const char *if5_deviceMac_key = "deviceMac";
    int time_stamp = 0;
    int res = CURLE_OK;
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }
    time_stamp = get_timestamp();
    /*online info cjson*/
    online_root = cJSON_CreateObject();
    cJSON_AddStringToObject(online_root, if5device_Online_ReqKey.deviceId_key, al_ctx->if5_deviceId);
    cJSON_AddStringToObject(online_root, if5_deviceMac_key, al_ctx->deviceMac);/*andlink IF5 specv1.3.1 add*/
    cJSON_AddStringToObject(online_root, if5device_Online_ReqKey.deviceType_key, al_ctx->deviceType);
    cJSON_AddStringToObject(online_root, if5device_Online_ReqKey.firmwareVersion_key, al_ctx->firmVersion);
    cJSON_AddStringToObject(online_root, if5device_Online_ReqKey.softwareVersion_key, al_ctx->swVersion);
    cJSON_AddStringToObject(online_root, if5device_Online_ReqKey.ipAddress_key, al_ctx->localIPAddr);
    cJSON_AddNumberToObject(online_root, if5device_Online_ReqKey.timestamp_key, time_stamp);

    xData_root = cJSON_CreateObject();
    cJSON_AddStringToObject(xData_root, if5device_OnlineXdata_Key.deviceVendor_key, al_ctx->deviceVendor);
    cJSON_AddStringToObject(xData_root, if5device_OnlineXdata_Key.deviceModel_key, al_ctx->deviceModel);
    cJSON_AddStringToObject(xData_root, if5device_OnlineXdata_Key.deviceSn_key, al_ctx->deviceSn);
    cJSON_AddStringToObject(xData_root, if5device_OnlineXdata_Key.apUplinkType_key, al_ctx->apUplinkType);
    cJSON_AddNumberToObject(xData_root, if5device_OnlineXdata_Key.radio5_key,al_ctx->radio5);

    cJSON_AddItemToObject(online_root, if5device_Online_ReqKey.XData_key, xData_root);
    
    if5_https_sess->https_send_buf = cJSON_Print(online_root);
    DBGPRINT(DEBUG_TRACE,"Online HTTPS PAYLOAD:\n%s\n", if5_https_sess->https_send_buf);
    /*send data*/
    res = if5_https_send_data(if5_https_sess);
    /*free*/
    if (NULL != online_root) {
        cJSON_Delete(online_root);
    }
    return res;
}

/*************************************************
*
*Function name : if5_online_https_response()
*Description   : andlink spec2.6 if5 https device register 
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA

*************************************************/
int if5_online_https_response(andlink_context *al_ctx, if5_https_ctx *if5_https_sess) {
    cJSON *root = NULL;
    //cJSON *timestamp_value_item = NULL;
    cJSON *mqtturl_value_item = NULL;
    cJSON *mqttclientid_value_item = NULL;
    cJSON *mqttuser_value_item = NULL;
    cJSON *mqttpassword_value_item= NULL;
    cJSON *mqttkeepalive_value_item = NULL;
    cJSON *respcode_value_item = NULL;
    unsigned int len = 0;

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input andlink contex is invalid parameter!");
        return -1;
    }
    /*pparse https response headers*/

    /*notice feild payload need to do*/
    root = cJSON_Parse(if5_https_sess->https_recv_buf->recv_buf);
    if (NULL == root){
        DBGPRINT(DEBUG_ERROR," https field data is NULL\n");
        return -1;
    }

    /*respcode value*/
    respcode_value_item = cJSON_GetObjectItem(root, if5device_Online_RespKey.respCode_key);
    if (respcode_value_item != NULL && CLIENT_STATUS_SUCCESS != respcode_value_item->valueint ) {
        DBGPRINT(DEBUG_WARN, "respCode: %d\n",respcode_value_item->valueint);
        return respcode_value_item->valueint;
    }else {
        /*mqtturl*/
        mqtturl_value_item = cJSON_GetObjectItem(root, if5device_Online_RespKey.mqtturl_key);
        if (NULL == mqtturl_value_item){
            DBGPRINT(DEBUG_ERROR," mqttlurl is invalid null\n");
            return -1;
        }else if (NULL != mqtturl_value_item->valuestring && strlen(mqtturl_value_item->valuestring) > 0) {
            len = strlen(mqtturl_value_item->valuestring);
            al_ctx->if5_mqtturl = os_malloc(al_ctx->if5_mqtturl,len);
            if (NULL == al_ctx->if5_mqtturl) {
                DBGPRINT(DEBUG_ERROR," mqttlurl malloc fail!\n");
                return -1;
            }
            memcpy(al_ctx->if5_mqtturl, mqtturl_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"if5_mqtturl: %s\n", al_ctx->if5_mqtturl);
        }else {
           DBGPRINT(DEBUG_ERROR,"Not have if5_mqtturl!\n"); 
        }
        /*mqttclient*/
        mqttclientid_value_item = cJSON_GetObjectItem(root, if5device_Online_RespKey.mqttclientid_key);
        if (NULL == mqttclientid_value_item){
            DBGPRINT(DEBUG_ERROR,"if5_mqttclientid is invalid value\n");
            return -1;
        }else if (NULL != mqttclientid_value_item->valuestring && strlen(mqttclientid_value_item->valuestring) > 0) {
            len = strlen(mqttclientid_value_item->valuestring);
            al_ctx->if5_mqttclientid = os_malloc(al_ctx->if5_mqttclientid ,len);
            if (NULL == al_ctx->if5_mqttclientid) {
                DBGPRINT(DEBUG_ERROR," if5_mqttclientid malloc fail!\n");
                return -1;
            }
            memcpy(al_ctx->if5_mqttclientid, mqttclientid_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"if5_mqttclientid: %s\n", al_ctx->if5_mqttclientid);
        }else {
            DBGPRINT(DEBUG_ERROR,"Not have if5 mqttclientid!\n"); 
        }
        /*mqttuser*/
        mqttuser_value_item = cJSON_GetObjectItem(root, if5device_Online_RespKey.mqttuser_key);
        if (NULL == mqttuser_value_item){
            DBGPRINT(DEBUG_ERROR," mqttuser is invalid null\n");
            return -1;
        }else if (NULL != mqttuser_value_item->valuestring && strlen(mqttuser_value_item->valuestring) > 0) {
            len = strlen(mqttuser_value_item->valuestring);
            al_ctx->if5_mqttuser= os_malloc(al_ctx->if5_mqttuser ,len);
            if (NULL == al_ctx->if5_mqttuser) {
                DBGPRINT(DEBUG_ERROR,"if5_mqttuser malloc fail!\n");
                return -1;
            }
            memcpy(al_ctx->if5_mqttuser, mqttuser_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"if5_mqttuser: %s\n", al_ctx->if5_mqttuser);
        }else {
            DBGPRINT(DEBUG_ERROR,"Not have if5_mqttuser!\n"); 
        }
        /*mqttpasswd*/
        mqttpassword_value_item = cJSON_GetObjectItem(root, if5device_Online_RespKey.mqttpassword_key);
        if (NULL == mqttpassword_value_item){
            DBGPRINT(DEBUG_ERROR," if_mqttpasswd is invalid null\n");
            return -1;
        }else if (NULL != mqttpassword_value_item->valuestring && strlen(mqttpassword_value_item->valuestring) > 0) {
            len = strlen(mqttpassword_value_item->valuestring);
            al_ctx->if5_mqttpassword= os_malloc(al_ctx->if5_mqttpassword ,len);
            if (NULL == al_ctx->if5_mqttpassword) {
                DBGPRINT(DEBUG_ERROR,"if5_mqttpassword malloc fail!\n");
                return -1;
            }
            memcpy(al_ctx->if5_mqttpassword, mqttpassword_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE,"if5_mqttpassword: %s\n", al_ctx->if5_mqttpassword);
        }else {
            DBGPRINT(DEBUG_ERROR,"Not have if5_mqttpassword!\n"); 
        }
        /*mqttkeepalive*/
        mqttkeepalive_value_item = cJSON_GetObjectItem(root, if5device_Online_RespKey.mqttkeepalive_key);
        if (NULL == mqttkeepalive_value_item) {
            DBGPRINT(DEBUG_ERROR, " if5_keepalive is invalid, use default set: 3min\n");
            al_ctx->if5_keepalive = 180;/*3 min*/
            return 0;
        } else {
            al_ctx->if5_keepalive = mqttkeepalive_value_item->valueint;
            DBGPRINT(DEBUG_TRACE, " if5_keepalive value=%d\n", al_ctx->if5_keepalive);
        }
        
    }

    return 0;
}


/*************************************************
*
*Function name : if5_dev_online()
*Description   : andlink spec2.6 if5 https device online 
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int if5_dev_online(andlink_context *al_ctx){
   if5_https_ctx *if5_https_sess =  NULL;
   int ret = 0;

    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR," input is invalid parameter!");
        return -1;
    }

    /*https session alloc*/
    if5_https_sess = https_sess_mem_alloc(if5_https_sess);
    if (NULL == if5_https_sess) {
        DBGPRINT(DEBUG_ERROR," if5_https_sess malloc fail!\n");
        return -1;
    }

    /*init*/
    if5_https_sess->if5_https_type = if5_typ_online;
    ret = if5_https_init(al_ctx, if5_https_sess);
    if (ret < 0) {
       DBGPRINT(DEBUG_ERROR,"HTTPS INIT fail!\n");
       goto error;
    }
    /*send*/
    ret = if5_online_https_request(al_ctx, if5_https_sess);
    if (ret < 0) {
       DBGPRINT(DEBUG_ERROR,"HTTPS send fail!\n");
       if5_https_deinit(if5_https_sess);
       goto error;
    }else if (ret!= CURLE_OK) {
       DBGPRINT(DEBUG_ERROR,"HTTPS recev fail!\n");
       goto error;
    }else {
    /*recev handle func*/
       DBGPRINT(DEBUG_TRACE,"HTTPS recev OK!\n");
       DBGPRINT(DEBUG_TRACE,"HTTPS recev DATA:\n%s\n", if5_https_sess->https_recv_buf->recv_buf);
       if (0 != if5_online_https_response(al_ctx, if5_https_sess)) {
            DBGPRINT(DEBUG_ERROR,"if5_online_https_response  fail!\n");
            goto error;
       }
    }

    /*deinit*/
    if5_https_deinit(if5_https_sess);

    /*free https session memory*/
    if (0 != https_sess_mem_free(if5_https_sess)) {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
    }
    return 0;

error:
    /*deinit*/
    if5_https_deinit(if5_https_sess);

    /*free https session memory*/
    if (0 != https_sess_mem_free(if5_https_sess)) {
        DBGPRINT(DEBUG_WARN,"if5_https_sess is already free, it's null!\n");
    }
    return -1;
}


