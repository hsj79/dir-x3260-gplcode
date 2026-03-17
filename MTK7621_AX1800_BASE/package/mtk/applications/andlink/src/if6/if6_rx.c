#include <if6_rx.h>
#include <cJSON.h>
#include <time.h>
#include <utils.h>
#include <if6_session.h>
#include <string.h>

//解决陕西贝尔平台兼容问题(20200520)
unsigned char SZServer[16]={0};
unsigned int SZUDPPort=0;
unsigned int SZTCPPort=0;

/**************************************************CJSON KEY-VALUE**************************************************/
/*online*/
const if6_dev_online_rsp_key if6_deviceOnline_Response_Key =
{"respCont","timestamp","encrypt","ChallengeCode","respCode","ServerIP"};
/*auth*/
const if6_dev_auth_rsp_key if6_deviceAuth_Response_Key =
{"respCont","respCode","heartBeatTime","MessageServer","ServerIP"};

/*heartbeat*/
const if6_dev_heartbeat_rsp_key if6_deviceheart_Response_Key =
{"respCont","respCode", "heartBeatTime", "ServerIP"};

/*request plug in*/
const if6_dev_plugin_resp_rx_key if6_sever_plugin_Response_Key =
{ "respCode" };

/*request plug in*/
const if6_dev_plugin_req_key if6_sever_plugin_Requeset_Key =
{ "RPCMethod", "Key", "ServerAddr", "ServerPort"};

/*disconn req*/
const if6_dev_serv_disconn_req_key if6_sever_disconn_Requeset_Key =
{ "RPCMethod", "ID"};


/**************************************************Receive Response Check API**************************************************/

int if6_online_rsp_check(char *data, if6_dev_online_rsp_value *presp, if6_rsp_status *pstatus) {
    //json data
    cJSON *timestamp_value_item = NULL;
    cJSON *encrypt_value_item = NULL;
    cJSON *challengecode_value_item= NULL;
    cJSON *respcode_value_item = NULL;
    cJSON *respcont_value_item = NULL;
    cJSON *serverip_value_item = NULL;
    int suss_item_cnt = 0;
    int fail_item_cnt = 0;
    int responseRes = if6_rsp_invalid;
    int len = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (data == NULL || pstatus == NULL || presp == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }

    memset(presp, 0, sizeof(if6_dev_online_rsp_value));

    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        responseRes = if6_rsp_invalid;
        return responseRes;
    }
    
     //handle success response content
     //timestamp
    timestamp_value_item = cJSON_GetObjectItem(root, if6_deviceOnline_Response_Key.timestamp_key);
    if (!timestamp_value_item) {
#if 0		
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_INFO, "get timestamp fail\n");
        goto fail;
#else
        responseRes = if6_rsp_success;
        suss_item_cnt++;
        presp->timestamp_value = 0;
        DBGPRINT(DEBUG_WARN, "timestamp=%d\n", 0);
#endif
    } else {
        responseRes = if6_rsp_success;
        suss_item_cnt++;
        presp->timestamp_value = timestamp_value_item->valueint;
        DBGPRINT(DEBUG_INFO, "timestamp_value_item value=%d\n", timestamp_value_item->valueint);
    }
    //encrypt
    encrypt_value_item = cJSON_GetObjectItem(root, if6_deviceOnline_Response_Key.encrypt_key);
    if (!encrypt_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_INFO, "get encrypt_value_item fail\n");
        goto fail;
    } else {
        presp->encrypt_value = encrypt_value_item->valueint;
        DBGPRINT(DEBUG_INFO, "encrypt_value_item value=%d\n", presp->encrypt_value);
        suss_item_cnt++;
        responseRes = if6_rsp_success;
    }
    //chanllengecode
    challengecode_value_item = cJSON_GetObjectItem(root, if6_deviceOnline_Response_Key.challengecode_key);
    if (!challengecode_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_WARN, "get challengecode_value_item fail\n");
        goto fail;
    } else if (challengecode_value_item->valuestring != NULL){
        len = strlen(challengecode_value_item->valuestring);
        //malloc
        if (presp->challengecode_value != NULL){
            free(presp->challengecode_value);
            presp->challengecode_value = NULL;
        }
        presp->challengecode_value = malloc(len + 1);
        if (presp->challengecode_value == NULL) {
            perror("malloc fail");
            goto error;
        }
        memset(presp->challengecode_value, 0, len + 1);

        memcpy(presp->challengecode_value, challengecode_value_item->valuestring, len);
        DBGPRINT(DEBUG_INFO, "challengecode_value_item=%s\n", presp->challengecode_value);
        suss_item_cnt++;
        responseRes = if6_rsp_success;
    }else {
        responseRes = if6_rsp_invalid;
        DBGPRINT(DEBUG_WARN, "challengecode_value_item valuestring is null...\n");
        goto fail;
     }

fail:   
    //handle failure response content
    //responsecode
    if (responseRes == if6_rsp_fail) {
        DBGPRINT(DEBUG_WARN, "fail response!\n");
        respcode_value_item = cJSON_GetObjectItem(root, if6_deviceOnline_Response_Key.respcode_key);
        if (!respcode_value_item) {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "get respCode_value_item fail\n");
            goto error;
        } else {
            responseRes = if6_rsp_fail;
            fail_item_cnt++;
            presp->respCode_value = respcode_value_item->valueint;
            DBGPRINT(DEBUG_TRACE, "respCode_value_item value=%d\n", respcode_value_item->valueint);
     }
     //respcont
        respcont_value_item = cJSON_GetObjectItem(root, if6_deviceOnline_Response_Key.respcont_key);
        if (!respcont_value_item) {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "get respcont_value_item fail\n");
            goto error;
        }else if (!respcont_value_item->valuestring) {
            len = strlen(respcont_value_item->valuestring);
            if (presp->respcont_value!= NULL) {
                free(presp->respcont_value);
                presp->respcont_value = NULL;
            }
            presp->respcont_value = malloc(len + 1);
            if (presp->respcont_value == NULL) {
                perror("malloc fail");
                goto error;
            }
            memset(presp->respcont_value, 0, len + 1);

            responseRes = if6_rsp_fail;
            memcpy(presp->respcont_value, respcont_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "respcont_value string value is: %s\n", presp->respcont_value);
        }
    //serverip
        /*reconnect*/
        if (-5 == presp->respCode_value) {
            serverip_value_item = cJSON_GetObjectItem(root, if6_deviceOnline_Response_Key.serverip_key);
            if (!serverip_value_item) {
                responseRes = if6_rsp_invalid;
                DBGPRINT(DEBUG_WARN, "get serverip_value_item fail\n");
                goto error;
            } else if (NULL != serverip_value_item->valuestring) {
                len = strlen(serverip_value_item->valuestring);
                //malloc
                if (presp->serverip_value != NULL) {
                    free(presp->serverip_value);
                    presp->serverip_value = NULL;
                }
                presp->serverip_value = malloc(len + 1);
                if (presp->serverip_value == NULL) {
                    perror("malloc fail");
                    goto error;
                }
                memset(presp->serverip_value, 0, len + 1);

                responseRes = if6_rsp_fail;
                memcpy(presp->serverip_value, serverip_value_item->valuestring, len);
                DBGPRINT(DEBUG_TRACE, "serverip_value string value is: %s\n", presp->serverip_value);
                fail_item_cnt++;
            } else {
                responseRes = if6_rsp_invalid;
                DBGPRINT(DEBUG_WARN, "respCont_value_item valuestring value is null...\n");
                goto error;
            }
        }

    }

    *pstatus = responseRes;
    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    
    if ((suss_item_cnt == 3 && fail_item_cnt == 0)||
        (-5 == presp->respCode_value && (suss_item_cnt == 0 && fail_item_cnt == 2)) ||
        (-2 == presp->respCode_value && encrypt_value_item && timestamp_value_item)) {
        return 0;
    } else {
        return -1;
    }
error:
    *pstatus = if6_rsp_invalid;
    if (root) {
        cJSON_Delete(root);
    }
    return -1;

}

int if6_auth_rsp_check(char * data, if6_dev_auth_rsp_value *presp, if6_rsp_status *pstatus, tcp_udp_status_t tcp_udp_type) {
    //json data
    cJSON *respcode_value_item;
    cJSON *heartbeattime_value_item;
    cJSON *messageserver_value_item;
    cJSON *serverip_value_item;
    int suss_item_cnt = 0;
    int fail_item_cnt = 0;
    int len = 0;
    int responseRes = if6_rsp_invalid;

    if (NULL == data || NULL == pstatus || NULL == presp ) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    /*clear memory*/
    memset(presp, 0, sizeof(if6_dev_auth_rsp_value));
    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        responseRes = if6_rsp_invalid;
        return responseRes;
    }
    
    //handle success response content
    //respcode
    respcode_value_item = cJSON_GetObjectItem(root, if6_deviceAuth_Response_Key.respcode_key);
    if (!respcode_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_INFO, "get respcode_value_item fail\n");
        goto fail;
    } else {
        presp->respcode_value = respcode_value_item->valueint;
        if (presp->respcode_value == 2) {
            responseRes = if6_rsp_success;
            DBGPRINT(DEBUG_TRACE, "respcode_value ==2, auth success (%d)\n", respcode_value_item->valueint);
            suss_item_cnt++;
            SetZeroConfigStatus(REG_AND_SERVICE_SUCC);
        } else {
            responseRes = if6_rsp_fail;
            DBGPRINT(DEBUG_WARN, "respcode_value_item value=%d\n", respcode_value_item->valueint);
            goto fail;
        }
    }
    //heartbeattime
    heartbeattime_value_item = cJSON_GetObjectItem(root, if6_deviceAuth_Response_Key.heartbeattime_key);
    if (!heartbeattime_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_WARN, "get heartbeattime_value_item fail\n");
        goto fail;
    } else {
        responseRes = if6_rsp_success;
        suss_item_cnt++;
        presp->heartbeattime_value = heartbeattime_value_item->valueint;
        DBGPRINT(DEBUG_TRACE, "heartbeattime_value value=%d\n", presp->heartbeattime_value);
    }
    //messageserver
    messageserver_value_item= cJSON_GetObjectItem(root, if6_deviceAuth_Response_Key.messageserver_key);
    if (!messageserver_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_WARN, "get messageserver_value_item fail\n");
        goto fail;
    } else {
        /*get string*/
        if (NULL != messageserver_value_item->valuestring) {
            responseRes = if6_rsp_success;
            suss_item_cnt++;
            //malloc
            len = strlen(messageserver_value_item->valuestring);
            if (presp->messageserver_value != NULL){
                free(presp->messageserver_value);
                presp->messageserver_value = NULL;
            }
            presp->messageserver_value = malloc(len + 1);
            if (presp->messageserver_value == NULL) {
                perror("malloc fail");
                goto error;
            }
            memset(presp->messageserver_value, 0, len + 1);
            
            memcpy(presp->messageserver_value, messageserver_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "messageserver_value_item: %s\n", presp->messageserver_value);
            responseRes = if6_rsp_success;
        } else {
            responseRes = if6_rsp_fail;
            DBGPRINT(DEBUG_WARN, "WARNING: messageserver_value_item string value is null...\n");
            goto fail;
        }
    }
fail:
	//解决陕西贝尔平台兼容问题(20200520),UDP & TCP Register Response	{"heartBeatTime":60000,"respCode":2}
	if(responseRes == if6_rsp_fail)
	{
		DBGPRINT(DEBUG_TRACE, "### respcode_value:%d heartbeattime_value:%d strlen(SZServer),%d messageserver_value,%s ###\n", presp->respcode_value, presp->heartbeattime_value, strlen(SZServer), presp->messageserver_value);
		if(presp->respcode_value == 2 && presp->heartbeattime_value != 0 && presp->messageserver_value == NULL)
		{
			fail_item_cnt = 0;
			suss_item_cnt = 3;
			responseRes = if6_rsp_success;
			
			char server[24]={0};
			if(tcp_udp_type == TCP)
				snprintf(server, sizeof(server), "%s:%d", SZServer, SZTCPPort);
			else
				snprintf(server, sizeof(server), "%s:%d", SZServer, SZUDPPort);
		
			len = strlen(server);
			presp->messageserver_value = malloc(len + 1);
			memset(presp->messageserver_value, 0, len + 1);
			memcpy(presp->messageserver_value, server, len);
			DBGPRINT(DEBUG_TRACE, "### default messageserver_value_item:%s ###\n", presp->messageserver_value);
		}
	}
	
	//handle failure response content
    //respcode
    if (responseRes == if6_rsp_fail) {
        DBGPRINT(DEBUG_WARN, "fail response!\n");
        respcode_value_item = cJSON_GetObjectItem(root, if6_deviceAuth_Response_Key.respcode_key);
        if (!respcode_value_item) {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_INFO, "rsp fail check:get respcode_value_item fail\n");
            goto error;
        } else {
            presp->respcode_value = respcode_value_item->valueint;
            if (presp->respcode_value != 2) {
                responseRes = if6_rsp_fail;
                fail_item_cnt++; 
                DBGPRINT(DEBUG_TRACE, "respcode_value !=2, auth success (%d)\n", respcode_value_item->valueint);
            } else {
                responseRes = if6_rsp_invalid;
                DBGPRINT(DEBUG_WARN, "respcode_value_item value=%d\n", presp->respcode_value);
                goto error;
            }
        }
        
        //serverip
        serverip_value_item = cJSON_GetObjectItem(root, if6_deviceAuth_Response_Key.serverip_key);
        if (!serverip_value_item) {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "get serverip_value_item fail\n");
            goto error;
        } else if (NULL != serverip_value_item->valuestring) {
            DBGPRINT(DEBUG_WARN, "get serverip_value_item success\n");
            responseRes = if6_rsp_fail;
            len = strlen(serverip_value_item->valuestring);
            DBGPRINT(DEBUG_WARN, "get serverip_value_item len = %d , serverIP: %s\n",len, serverip_value_item->valuestring);
            //malloc
            if (presp->serverip_value != NULL){
                free(presp->serverip_value);
                presp->serverip_value = NULL;
            }
            presp->serverip_value = malloc(len + 1);
            if (presp->serverip_value == NULL) {
                perror("malloc fail");
                goto error;
            }
            DBGPRINT(DEBUG_WARN, "serverip_value malloc success\n");
            memset(presp->serverip_value, 0, len + 1);
            DBGPRINT(DEBUG_TRACE, "serverip_value_item: %s\n", serverip_value_item->valuestring);
            memcpy(presp->serverip_value, serverip_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "presp->serverip_value: %s\n", presp->serverip_value);
            fail_item_cnt++; 
        } else {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "respCont_value_item string value is null...\n");
            goto error;
        }
    }

    *pstatus = responseRes;

    //free memeory
    if (root) {
        cJSON_Delete(root);
        root = NULL;
    }
    if ((suss_item_cnt == 3 && fail_item_cnt == 0)|| ((suss_item_cnt == 0 && fail_item_cnt == 2))) {
        return 0;
    } else {
        return -1;
    }
error:
    //free memeory
    *pstatus = if6_rsp_invalid;
    if (root) {
        cJSON_Delete(root);
        root = NULL;
    }
    return -1;
}


int if6_heartbeat_rsp_check(char * data, if6_dev_heartbeat_rsp_value *presp, if6_rsp_status *pstatus, tcp_udp_status_t tcp_udp_type) {
    //json data
    cJSON *respcode_value_item;
    cJSON *heartbeattime_value_item;
    cJSON *serverip_value_item;
    int responseRes = if6_rsp_invalid;
    int suss_item_cnt = 0;
    int fail_item_cnt = 0;
    unsigned int len = 0;

    if (data == NULL || pstatus == NULL || presp == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    /*clear memory*/
    memset(presp, 0, sizeof(if6_dev_heartbeat_rsp_value));
    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        responseRes = if6_rsp_invalid;
        return responseRes;
    }
    
     //handle success response content
     //respcode
    respcode_value_item = cJSON_GetObjectItem(root, if6_deviceheart_Response_Key.respcode_key);
    if (!respcode_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_INFO, "get respcode_value_item fail\n");
        goto fail;
    } else {
        presp->respcode_value = respcode_value_item->valueint;
        if (presp->respcode_value == 0) {
            responseRes = if6_rsp_success;
            suss_item_cnt ++;
            DBGPRINT(DEBUG_INFO, "respcode_value ==0, heartbeat success (%d)\n", respcode_value_item->valueint);

            if(tcp_udp_type == TCP) {
                //heartbeat resp from server for TCP connection with only {"respCode":0}
                suss_item_cnt = 2;
                fail_item_cnt = 0;
                goto fail;
            }
        } else {
            responseRes = if6_rsp_fail;
            DBGPRINT(DEBUG_INFO, "respcode_value value=%d\n", respcode_value_item->valueint);
            goto fail;
        }
    }
    //heartbeattime
    heartbeattime_value_item = cJSON_GetObjectItem(root, if6_deviceheart_Response_Key.heartbeattime_key);
    if (!heartbeattime_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_WARN, "get heartbeattime_value_item fail\n");
        goto fail;
    } else {
        responseRes = if6_rsp_success;
        suss_item_cnt ++;
        presp->heartbeattime_value = heartbeattime_value_item->valueint;
        DBGPRINT(DEBUG_TRACE, "heartbeattime_value value=%d\n", presp->heartbeattime_value);
    }
    
    //handle failure response content
fail:
    if (responseRes == if6_rsp_fail) {
        DBGPRINT(DEBUG_WARN, "fail response!\n");
        respcode_value_item = cJSON_GetObjectItem(root, if6_deviceheart_Response_Key.respcode_key);
        if (!respcode_value_item) {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "get respcode_value_item fail\n");
            goto error;
        } else {
            responseRes = if6_rsp_fail;
            fail_item_cnt++;
            presp->respcode_value = respcode_value_item->valueint;
            DBGPRINT(DEBUG_INFO, "respcode_value = %d\n", respcode_value_item->valueint);
        }
        //serverip
        serverip_value_item = cJSON_GetObjectItem(root, if6_deviceheart_Response_Key.serverip_key);
        if (!serverip_value_item) {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "get serverip_value_item fail\n");
            goto error;
        } else if (NULL != serverip_value_item->valuestring) {
            responseRes = if6_rsp_fail;
            len = strlen(serverip_value_item->valuestring);
            //malloc
            if (presp->serverip_value != NULL){
                free(presp->serverip_value);
                presp->serverip_value = NULL;
            }
            presp->serverip_value = malloc(len + 1);
            if (presp->serverip_value == NULL) {
                perror("malloc fail");
                goto error;
            }
            memset(presp->serverip_value, 0, len + 1);
            memcpy(presp->serverip_value, serverip_value_item->valuestring, len);
            fail_item_cnt++;
            DBGPRINT(DEBUG_TRACE, "serverip_value_item: %s\n", presp->serverip_value);
        } else {
            responseRes = if6_rsp_invalid;
            DBGPRINT(DEBUG_WARN, "respCont_value_item string value is null...\n");
            goto error;
        }

    }

    *pstatus = responseRes;

    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    
    if ((suss_item_cnt == 2 && fail_item_cnt == 0)|| ((suss_item_cnt == 0 && fail_item_cnt == 2))) {
        return 0;
    } else {
        return -1;
    }
error:
    *pstatus = if6_rsp_invalid;
    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return -1;
}

/**************************************************Receve Request Check API**************************************************/  
int if6_server_plug_in_rsp_check(char * data, if6_dev_plugin_resp_rx_value *presp, if6_rsp_status *pstatus) {
    //json data
    cJSON *respcode_value_item;
    int responseRes = if6_rsp_invalid;
    int suss_item_cnt = 0;
    int fail_item_cnt = 0;

    if (data == NULL || pstatus == NULL || presp == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    /*clear memory*/
    memset(presp, 0, sizeof(if6_dev_plugin_resp_rx_value));
    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        responseRes = if6_rsp_invalid;
        return responseRes;
    }
    
     //handle success response content
     //respcode
    respcode_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Response_Key.respcode_key);
    if (!respcode_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_WARN, "get respcode_value_item fail\n");
    } else {
        presp->respcode_value = respcode_value_item->valueint;
        if (presp->respcode_value == 1) {
            responseRes = if6_rsp_success;
            suss_item_cnt++;
            DBGPRINT(DEBUG_TRACE, "respcode_value: %d\n", presp->respcode_value);
        } else if (presp->respcode_value == -1){
            responseRes = if6_rsp_fail;
            fail_item_cnt++;
            DBGPRINT(DEBUG_TRACE, "respcode_value: %d\n", presp->respcode_value);
        } else {
            DBGPRINT(DEBUG_ERROR, "respcode_value_item error: %d\n", presp->respcode_value);
            goto error;
        }
    }
    //handle failure response content
    *pstatus = responseRes;

    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    
    if ((suss_item_cnt == 1 && fail_item_cnt == 0)|| ((suss_item_cnt == 0 && fail_item_cnt == 1))) {
        return 0;
    } else {
        return -1;
    }
error:
    *pstatus = if6_rsp_invalid;
    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return -1;
}

int if6_server_inform_rsp_check(char * data, if6_dev_plugin_resp_rx_value *presp, if6_rsp_status *pstatus) {
    //json data
    cJSON *respcode_value_item;
    int responseRes = if6_rsp_invalid;
    int suss_item_cnt = 0;
    int fail_item_cnt = 0;

    if (data == NULL || pstatus == NULL || presp == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    /*clear memory*/
    memset(presp, 0, sizeof(if6_dev_plugin_resp_rx_value));
    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        responseRes = if6_rsp_invalid;
        return responseRes;
    }
    
     //handle success response content
     //respcode
    respcode_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Response_Key.respcode_key);
    if (!respcode_value_item) {
        responseRes = if6_rsp_fail;
        DBGPRINT(DEBUG_WARN, "get respcode_value_item fail\n");
    } else {
        presp->respcode_value = respcode_value_item->valueint;
        if (presp->respcode_value == 0) {
            responseRes = if6_rsp_success;
            suss_item_cnt++;
            DBGPRINT(DEBUG_TRACE, "respcode_value: %d\n", presp->respcode_value);
        } else if (presp->respcode_value == -1){
            responseRes = if6_rsp_fail;
            fail_item_cnt++;
            DBGPRINT(DEBUG_TRACE, "respcode_value: %d\n", presp->respcode_value);
        } else {
            DBGPRINT(DEBUG_ERROR, "respcode_value_item error: %d\n", presp->respcode_value);
            goto error;
        }
    }
    //handle failure response content
    *pstatus = responseRes;

    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    
    if ((suss_item_cnt == 1 && fail_item_cnt == 0)|| ((suss_item_cnt == 0 && fail_item_cnt == 1))) {
        return 0;
    } else {
        return -1;
    }
error:
    *pstatus = if6_rsp_invalid;
    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return -1;
}

/**************************************************Receve Request Check API**************************************************/

int if6_req_check(IN char *data, OUT char *rpcmethod) {
    //json data
    cJSON *rpcmethod_value_item;
 
    if (data == NULL || rpcmethod == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    
    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_INFO, "get root fail\n");
        goto error;
    }
    
    //rpcmethod
    rpcmethod_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Requeset_Key.rpcmethod);
    if (!rpcmethod_value_item) {
        DBGPRINT(DEBUG_INFO, "get rpcmethod_value_item fail\n");
        goto error;
    } else if (NULL == rpcmethod_value_item->valuestring ) {
        DBGPRINT(DEBUG_ERROR, " null data\n");
        goto error;
    }else {
        //rpcmethod = rpcmethod_value_item->valuestring;
        memcpy(rpcmethod, rpcmethod_value_item->valuestring, strlen(rpcmethod_value_item->valuestring));
        DBGPRINT(DEBUG_TRACE, "rpcmethod: %s\n", rpcmethod);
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


int if6_server_discontcp_req_check(char * data, if6_dev_serv_disconn_req_value *preq, if6_rsp_status *pstatus) {
    //json data
    cJSON *rpcmethod_value_item;
    cJSON *id_value_item;
    unsigned int len = 0;

    if (data == NULL || NULL == preq) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    
    memset(preq, 0, sizeof(if6_dev_serv_disconn_req_value));//clear memory

    cJSON *root = cJSON_Parse(data);
    if (!root) {
        DBGPRINT(DEBUG_ERROR, "get root fail\n");
        goto error;
    }
    
    //check whether it's  "Disconnect" 
    //rpcmethod
    rpcmethod_value_item = cJSON_GetObjectItem(root, if6_sever_disconn_Requeset_Key.rpcmethod);
    if (!rpcmethod_value_item) {
        DBGPRINT(DEBUG_WARN, "get rpcmethod_value_item fail\n");
        return -1;
    } else if (NULL != rpcmethod_value_item->valuestring) {
        if ( 0 == strcmp(rpcmethod_value_item->valuestring,"Disconnect")) {
            len = strlen(rpcmethod_value_item->valuestring);
            //malloc
            if (preq->rpcmethod_value!= NULL){
                free(preq->rpcmethod_value);
                preq->rpcmethod_value = NULL;
            }
            preq->rpcmethod_value = malloc(len + 1);
            if (preq->rpcmethod_value == NULL) {
                perror("malloc fail\n");
                goto error;
            }
            memset(preq->rpcmethod_value, 0, len + 1);
            memcpy(preq->rpcmethod_value, rpcmethod_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "rpcmethod_value_item: %s\n", rpcmethod_value_item->valuestring);
        } else {
            DBGPRINT(DEBUG_ERROR, "ERROR: rpcmethod_value_item: %s\n", rpcmethod_value_item->valuestring);
            goto error;
        }
    } else {
        DBGPRINT(DEBUG_ERROR, "rpcmethod_value_item->valuestring is null data\n");
        goto error;
    }

    /*RequestPlug-in  IS successs*/
    //id string
    id_value_item= cJSON_GetObjectItem(root, if6_sever_disconn_Requeset_Key.id_key);
    if (!id_value_item) {
        DBGPRINT(DEBUG_ERROR, "get id_value_item fail\n");
        goto error;
    } else {
        if (NULL != id_value_item->valuestring) {
            len = strlen(id_value_item->valuestring);
            //malloc
            if (preq->id_value!= NULL){
                free(preq->id_value);
                preq->id_value = NULL;
            }
            preq->id_value = malloc(len + 1);
            if (preq->id_value == NULL) {
                perror("malloc fail\n");
                goto error;
            }
            memset(preq->id_value, 0, len + 1);
            memcpy(preq->id_value, id_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "key_value_item value=%s\n", preq->id_value);
        }else {
            DBGPRINT(DEBUG_ERROR, " null data\n");
            goto error;
        }
    }

    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return 0;
error:
    if (root) {
        cJSON_Delete(root);
    }
    return -1;
}

int if6_server_plugin_req_check(char * data, if6_dev_plugin_req_value *preq, if6_rsp_status *pstatus) {
    cJSON *rpcmethod_value_item;
    cJSON *key_value_item;
    cJSON *serverip_value_item;
    cJSON *serverport_value_item;
    cJSON *root = NULL;
    unsigned int len = 0;

    DBGPRINT(DEBUG_TRACE, "==>data: %s\n", data);

    if (data == NULL || NULL == preq) {
        DBGPRINT(DEBUG_ERROR,"input is invalide parameter!\n");
        return -1;
    }
    
    memset(preq, 0, sizeof(if6_dev_plugin_req_value));//clear memory

    root = cJSON_Parse(data);
    if (root == NULL) {
        DBGPRINT(DEBUG_ERROR, "ERROR: get root fail\n");
        goto error;
    }
    
     //check whether it's  "RequestPlug-in" 
    //rpcmethod
    rpcmethod_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Requeset_Key.rpcmethod);
    if (!rpcmethod_value_item) {
        DBGPRINT(DEBUG_WARN, "get rpcmethod_value_item fail\n");
        return -1;
    } else if (NULL != rpcmethod_value_item->valuestring) {
        if ( 0 == strcmp(rpcmethod_value_item->valuestring, "RequestPlug-in")) {
            len = strlen(rpcmethod_value_item->valuestring);
            //malloc
            if (preq->rpcmethod_value!= NULL){
                free(preq->rpcmethod_value);
                preq->rpcmethod_value = NULL;
            }
            preq->rpcmethod_value = malloc(len + 1);
            if (preq->rpcmethod_value == NULL) {
                perror("malloc fail\n");
                goto error;
            }
            memset(preq->rpcmethod_value, 0, len + 1);
            memcpy(preq->rpcmethod_value, rpcmethod_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "rpcmethod_value_item: %s\n", rpcmethod_value_item->valuestring);
        } else {
            DBGPRINT(DEBUG_ERROR, "ERROR: rpcmethod_value_item: %s\n", rpcmethod_value_item->valuestring);
            goto error;
        }
    } else {
        DBGPRINT(DEBUG_ERROR, "rpcmethod_value_item->valuestring is null data\n");
        goto error;
    }

    /*RequestPlug-in  IS successs*/
    //key
    key_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Requeset_Key.key_key);
    if (!key_value_item) {
        DBGPRINT(DEBUG_ERROR, "get key_value_item fail\n");
        goto error;
    } else {
        if (NULL != key_value_item->valuestring) {
            len = strlen(key_value_item->valuestring);
            //malloc
            if (preq->key_value!= NULL){
                free(preq->key_value);
                preq->key_value = NULL;
            }
            preq->key_value = malloc(len + 1);
            if (preq->key_value == NULL) {
                perror("malloc fail\n");
                goto error;
            }
            memset(preq->key_value, 0, len + 1);
            memcpy(preq->key_value, key_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "key_value_item value=%s\n", preq->key_value);
        }else {
            DBGPRINT(DEBUG_ERROR, " null data\n");
            goto error;
        }
    }

    //serverip
    serverip_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Requeset_Key.serverip_key);
    if (!serverip_value_item) {
        DBGPRINT(DEBUG_ERROR, "get serverip_value_item fail\n");
        goto error;
    } else {
        if (NULL != serverip_value_item->valuestring) {
            len = strlen(serverip_value_item->valuestring);
            //malloc
            if (preq->serverip_value != NULL){
                free(preq->serverip_value);
                preq->serverip_value = NULL;
            }
            preq->serverip_value = malloc(len + 1);
            if (preq->serverip_value == NULL) {
                perror("malloc fail\n");
                goto error;
            }
            memset(preq->serverip_value, 0, len + 1);
            memcpy(preq->serverip_value, serverip_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "serverip_value_item value=%s\n", preq->serverip_value);
        }else {
            DBGPRINT(DEBUG_ERROR, " null data\n");
            goto error;
        }
    }

    //serverport
     serverport_value_item = cJSON_GetObjectItem(root, if6_sever_plugin_Requeset_Key.serverport_key);
    if (!serverport_value_item) {
        DBGPRINT(DEBUG_ERROR, "get serverport_value_item fail\n");
        goto error;
    } else {
        if (NULL != serverport_value_item->valuestring) {
            len = strlen(serverip_value_item->valuestring);
            //malloc
            if (preq->serverport_value != NULL){
                free(preq->serverport_value);
                preq->serverport_value = NULL;
            }
            preq->serverport_value = malloc(len + 1);
            if (preq->serverport_value == NULL) {
                perror("malloc fail\n");
                goto error;
            }
            memset(preq->serverport_value, 0, len + 1);
            memcpy(preq->serverport_value, serverport_value_item->valuestring, len);
            DBGPRINT(DEBUG_TRACE, "serverport_value_item value=%s\n", preq->serverport_value);
        }else {
            DBGPRINT(DEBUG_ERROR, " null data\n");
            goto error;
        }
    }

    
    //free memeory
    if (root) {
        cJSON_Delete(root);
    }
    return 0;
error:
    if (root) {
        cJSON_Delete(root);
    }
    return -1;
}


