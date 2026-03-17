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
    if5_state_machine.c

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/12     First implementation of andlink V2.6 spec
*/


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <math.h>

#include <if5_state_machine.h>
#include <if5_session.h>
#include <if5_https.h>
#include <if5_mqtt.h>
#include <device_control.h>
#include <queue.h>
#include <data.h>
#include "utils.h"
#include "../wifi/wifi_sdk.h"


#define IF5_CGW_IP "192.168.1.1"
#define IF5_CGW_PORT "9999" 

/*main thread event queue*/
extern LinkQueue event_q;
extern bool main_b_exit;

LinkQueue if5_event_q;
static andlink_context *if5_andlink_ctx = NULL;
static int register_retry = 0;
static int online_retry = 0;
static int openurl_retry = 0;

extern volatile int connected;
extern unsigned int FwUpgrade;

static bool if5_b_exit = true;/*close state*/

/*************************************************
*
*Function name : do_if5_init()
*Description   : if5 init function
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int do_if5_init(){
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (NULL == if5_andlink_ctx) {
        DBGPRINT(DEBUG_ERROR, "if5_andlink_ctx is null!\n");
        return -1;
    }
    register_retry = 0;
    online_retry = 0;
    openurl_retry = 0;
 
    if (if5_session_init(if5_andlink_ctx) == 0) {
        if (if5_andlink_ctx->is_bind == 1){
            DBGPRINT(DEBUG_TRACE, "device is binded goto register!\n");
            enQueue(&if5_event_q, EVENT_IF5_REGISTER);
        }else {
            DBGPRINT(DEBUG_TRACE, "device is unbinded goto get cgwaddr2!\n");
            enQueue(&if5_event_q, EVENT_IF5_GETOPEN_URL);
        }
    }
    else {
        DBGPRINT(DEBUG_ERROR, "if5_session_init fail\n");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

/*************************************************
*
*Function name : do_if_getopen_url()
*Description   : if5 v2.6 beta-2019-03-15
                 if not bind, then get use default
                 url to get cloud address.
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/

int do_if_getopen_url(){
    IF5_EVENT e;
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (NULL == if5_andlink_ctx) {
        DBGPRINT(DEBUG_ERROR, "if5_andlink_ctx is null!\n");
        return -1;
    }

    if(openurl_retry > 0) {
        DBGPRINT(DEBUG_TRACE, "retry:%d, sleep 5s\n",openurl_retry);
        sleep(5);
    }
 
    if (if5_get_cgw_url(if5_andlink_ctx) != 0) {
        openurl_retry++;
        if (openurl_retry <= 3) {
            DBGPRINT(DEBUG_WARN, "if5_get_cgw_url fail\n");
            enQueue(&if5_event_q, EVENT_IF5_GETOPEN_URL);
            return -1;
        }else{
            DBGPRINT(DEBUG_WARN,
                "get cgw addr overtime 3 times, close IF5 thread!\n");
            /*clear queue*/
            do {
                e = deQueue(&if5_event_q);
            }while (-1 != e);
            /*close if5 thread*/
            if5_b_exit = true;
            return -1;   
        }
    }else {
        DBGPRINT(DEBUG_TRACE, "if5_get_cgw_url success\n");
        openurl_retry = 0;
        enQueue(&if5_event_q, EVENT_IF5_REGISTER);
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}
/*************************************************
*
*Function name : do_if5_register()
*Description   : if5 do https register
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        Detail see andlink v2.6
*************************************************/
int do_if5_register(){
    int interval = 0;//in seconds
    int ex = 0;
    DBGPRINT(DEBUG_TRACE, "==>register_retry = %d\n", register_retry);
    if(register_retry > 0) {
        srand((unsigned int)time(NULL));
        ex = 30*pow(2, register_retry - 1);
        if(ex > 8*60)
            ex = 8*60;
        interval = ex + rand()%50;
        DBGPRINT(DEBUG_TRACE, "ex: %d, before sleep %d seconds\n", ex,  interval);
        sleep(interval);
    } else {
        interval = 0;
    }
    
    if (0 != if5_dev_register(if5_andlink_ctx)){
        DBGPRINT(DEBUG_ERROR,"if5 register fail!\n");
        register_retry ++;
        if (true == if5_andlink_ctx->is_app_in) {
            device_broadcast_regist_result(if5_andlink_ctx,9999,"Unknow Error",
            if5_andlink_ctx->if5_deviceId,if5_andlink_ctx->deviceType);

            //disable soft ap
            if5_andlink_ctx->is_softap_enable = false;
            softap_steup(if5_andlink_ctx, false);
        }
        if5_andlink_ctx->is_app_in = false;
        enQueue(&if5_event_q, EVENT_IF5_REGISTER);
        return -1;
    }else {
        DBGPRINT(DEBUG_ERROR,"if5 register success!\n");
        register_retry = 0;
        if (true == if5_andlink_ctx->is_app_in) {
            device_broadcast_regist_result(if5_andlink_ctx,1,"Success",
            if5_andlink_ctx->if5_deviceId,if5_andlink_ctx->deviceType);
        }

        //disable soft ap
        if5_andlink_ctx->is_softap_enable = false;
        softap_steup(if5_andlink_ctx, false);
            
        if5_andlink_ctx->is_app_in = false;
        enQueue(&if5_event_q, EVENT_IF5_ONLINE);
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

/*************************************************
*
*Function name : do_if5_online()
*Description   : if5 do https online
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        Detail see andlink v2.6
*************************************************/
int do_if5_online(){
    DBGPRINT(DEBUG_TRACE, "==>\n");
    int interval = 0;//in seconds
    int ex = 0;
    if(online_retry > 0) {
        srand((unsigned int)time(NULL));
        ex = 30*pow(2, online_retry - 1);
        if(ex > 8*60)
            ex = 8*60;
        interval = ex + rand()%50;
        DBGPRINT(DEBUG_TRACE, "ex: %d, before sleep %d seconds\n", ex,  interval);
        sleep(interval);
    } else {
        interval = 0;
    }

    if (0 != if5_dev_online(if5_andlink_ctx)){
        DBGPRINT(DEBUG_ERROR,"if5 online fail!\n");
        online_retry++;
        enQueue(&if5_event_q, EVENT_IF5_REGISTER);
        return -1;
    }else {
        DBGPRINT(DEBUG_ERROR,"if5 online success!\n");
        online_retry = 0;
        enQueue(&if5_event_q, EVENT_IF5_MQTT_CONNECT);
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

/*************************************************
*
*Function name : do_if5_online()
*Description   : if5 do mqtt connected
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        Detail see andlink v2.6
*************************************************/
int do_if5_mqtt_connect(){
    DBGPRINT(DEBUG_TRACE, "==>\n");
   
    if (if5_dev_mqtt_control(if5_andlink_ctx) != 0) {
        DBGPRINT(DEBUG_ERROR, "MQTT connect fail!\n");
    }else {
        DBGPRINT(DEBUG_TRACE, "MQTT connect success!\n");
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}
/*************************************************
*
*Function name : do_if5_mqtt_disconnect()
*Description   : if5 do mqtt disconnect
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        Detail see andlink v2.6
*************************************************/
int do_if5_mqtt_disconnect(){
    DBGPRINT(DEBUG_TRACE, "==>\n")
    /*Disconnect MQTT*/
    if5_mqtt_disconnect();
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

/*************************************************
*
*Function name : do_if5_unbind()
*Description   : if5 do mqtt connected
*Parameter    :
*        void
*
*Return        :
*        0: Success, Other fail
*other         :
*        Detail see andlink v2.6
*************************************************/
int do_if5_unbind(){
    IF5_EVENT e;
    DBGPRINT(DEBUG_TRACE, "==>\n");
    /*nvram clear*/
    if (nvram_clear_section() != 0) {
        DBGPRINT(DEBUG_ERROR, "Unbind Fail!\n");
        return -1;
    }else {
        /*Disconnect MQTT*/
        if5_mqtt_disconnect();
        /*clear queue*/
        do {
            e = deQueue(&if5_event_q);
        }while (-1 != e);
        /*close if5 thread*/
        if5_b_exit = true;
        /*Enable SoftAp goto main thread*/
        if (main_b_exit == true) {
            DBGPRINT(DEBUG_TRACE, "main statemachine thread restarat!\n");
            main_b_exit = false;
        }
        if5_andlink_ctx->is_bind = 0;/*unbind*/
        //enQueue(&event_q, EVENT_ENABLE_SOFTAP);
        /*enable softap*/
        if(if5_andlink_ctx->is_softap_enable == 1)
        {
			DBGPRINT(DEBUG_TRACE, "%s softap\n", "enable");
	   	 	if5_andlink_ctx->is_softap_enable = 1;
	   		softap_steup(if5_andlink_ctx, 1);
		}
    	/*restart if5*/
        enQueue(&event_q, EVENT_START_IF5);
        DBGPRINT(DEBUG_TRACE, "Unbind success!\n");
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}



/*************************************************
*
*Function name : if5_thread_func()
*Description   : if5 main stat machine pthread
*Parameter    :
*        void
*
*Return        :
*        void
*other         :
*        NA
*************************************************/
void *if5_thread_func() {
	IF5_EVENT e;
	FILE *fp=NULL;
	unsigned int count=7500;	//启动之后，5分钟检测一次
	
	FwUpgrade=0;
	
	pthread_detach(pthread_self());
    while(!if5_b_exit) {
        e = deQueue(&if5_event_q);

        if(e == -1) {			
			if(count >= 9000)		//每间隔30分钟检测一次
			{
				count=0;
				DBGPRINT(DEBUG_WARN, "### %s ### connected=%d FwUpgrade=%d \n\n", __func__, connected, FwUpgrade);
				
				if(connected == 1 && FwUpgrade == 0)
				{
					fp = fopen("/etc/andlink/fwupgrade.conf", "r");
					if(fp != NULL)
					{
						char data[1024];
						memset(data, 0, sizeof(data));
						fgets(data, sizeof(data), fp);
						if(strlen(data))
						{
							FwUpgrade=2;
							if5_hnd_set_upgrade_fw("XControl_File", &data);
						}
						DBGPRINT(DEBUG_WARN, "### %s ### /etc/andlink/fwupgrade.conf, %s \n", __func__, data);
						fclose(fp);
					}
				}
			}
			
			count++;
			
            usleep(200*1000);//sleep 200ms
            continue;
        }

        switch(e) {
            case EVENT_IF5_INIT:
                do_if5_init();
                break;
            case EVENT_IF5_GETOPEN_URL:
                do_if_getopen_url();
                break;
            case EVENT_IF5_REGISTER:
                do_if5_register();
                break;

            case EVENT_IF5_ONLINE:
                do_if5_online();
                break;

            case EVENT_IF5_MQTT_CONNECT:
                do_if5_mqtt_connect();
                break;
            case EVENT_IF5_MQTT_DISCONNECT:
                do_if5_mqtt_disconnect();
                break;
            
            case EVENT_IF5_UNBIND:
                do_if5_unbind();
                break;
            default:
                DBGPRINT(DEBUG_WARN, "event error, event: %d\n", e);
                break;
        }
        
    }
	pthread_exit(0) ;
    return NULL;
}




/*************************************************
*
*Function name : if5_state_machine_init()
*Description   : andlink spec2.6 if5 main stat machine init 
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
int if5_state_machine_init(IN andlink_context *al_ctx) {
    static pthread_t ntid_if5sm;
    int err;
    int len =0;

    initQueue(&if5_event_q);

    if (NULL == al_ctx) {
        DBGPRINT(DEBUG_ERROR, "input andlink context is NULL!");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (if5_b_exit == false) {
        if (al_ctx->is_app_in == 1) {
            enQueue(&if5_event_q, EVENT_IF5_MQTT_DISCONNECT);
        }else {
            DBGPRINT(DEBUG_WARN, "ERROR! andlink if5 is running, rerun if5 is not allowed!\n");
            return -1;
        }
    }else {
        /*enable*/
        if5_b_exit = false;
    }
    
    if (al_ctx->is_bind == 1 ){
        /*if is bind then check if5 cgw infos*/
        if (al_ctx->cgw_gwaddress2 == NULL || strlen(al_ctx->cgw_gwaddress2) <=0 ||
            al_ctx->userKey == NULL || strlen(al_ctx->userKey) <= 0) {
            DBGPRINT(DEBUG_ERROR, "ERROR! cgw_gwaddress2: %s, userKey: %s!",
                al_ctx->cgw_gwaddress2, al_ctx->userKey);
            return -1;
        }
        /*url*/
        len = strlen(al_ctx->cgw_gwaddress2);
        al_ctx->if5_cgw_address2 = (char *)os_malloc(al_ctx->if5_cgw_address2, len);
        if (NULL == al_ctx->if5_cgw_address2) {
            DBGPRINT(DEBUG_ERROR, "cgw_address2 malloc fail!\n");
            return -1;
        }
        memcpy(al_ctx->if5_cgw_address2, al_ctx->cgw_gwaddress2, len);
        DBGPRINT(DEBUG_TRACE, "if5_cgw_address2: %s!\n",al_ctx->if5_cgw_address2);
        /*user-key*/
        len = strlen(al_ctx->userKey);
        al_ctx->if5_userKey= (char *)os_malloc(al_ctx->if5_userKey, len);
        if (NULL == al_ctx->if5_userKey) {
            DBGPRINT(DEBUG_ERROR, "if5_userKey malloc fail!\n");
            return -1;
        }
        memcpy(al_ctx->if5_userKey, al_ctx->userKey, len);
        DBGPRINT(DEBUG_TRACE, "if5_userKey: %s!\n",al_ctx->if5_userKey);
    }

    if5_andlink_ctx = al_ctx;
    
    err = pthread_create(&ntid_if5sm, NULL, if5_thread_func, NULL);
    if(err != 0) {
        DBGPRINT(DEBUG_WARN, "create thread failed\n");
        return -1;
    }

    enQueue(&if5_event_q, EVENT_IF5_INIT);
    
    return 0;
}

