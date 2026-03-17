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
    if5_https.h

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/12     First implementation HTTPS of andlink V2.6 spec
*/

#ifndef __IF5HTTPS__
#define __IF5HTTPS__
#include <stdlib.h>
#include <device_control.h>
#include <curl/curl.h>
#include <andlink.h>
#include <utils.h>

typedef struct  {
    char *url;
    char *content_type;
    char *accept_charset;
    char *user_key;
}if5_https_andlink_header;

typedef enum {
    if5_typ_get_cgwurl =1,
    if5_typ_register =2,
    if5_typ_online = 3, 
}if5_https_andlink_type;

typedef struct {
    char *recv_buf;
    size_t size;

}if5_https_recv_buf;




/*andlink https headers struct*/
typedef struct {
    if5_https_andlink_type if5_https_type;
    CURLcode res;
    CURL *url_ctx;
    struct curl_slist *headers;
    char *https_send_buf;
    if5_https_recv_buf *https_recv_buf;
}if5_https_ctx;

/*struct of if5 get cgw url request*/
typedef struct {
    const char *deviceType_key;
    const char *productToken_key;
} if5_dev_getcgw_req_key;

/*struct of if5 get cgw url response*/
typedef struct {
    const char *resultCode_key;
    const char *gwAddress_key;
    const char *gwAddress2_key;
    const char *respCode_key;
    const char *respCont_key;
} if5_dev_getcgw_resp_key;

typedef struct {
    char* gwaddress_val;
    char* gwaddress2_val;
    char *respcont_val;
    int resultcode_val;
    int respcode_value;
} if5_dev_getcgw_resp_val;


/*struct of if5 online response*/
typedef struct {
    const char *timestamp_key;
    const char *mqtturl_key;
    const char *mqttclientid_key;
    const char *mqttuser_key;
    const char *mqttpassword_key;
    const char *mqttkeepalive_key;
    const char *respCode_key;
    const char *respCont_key;
} if5_device_online_response_key;

typedef struct {
    int timestamp_value;
    char* mqtturl_value;
    char* mqttclientid_value;
    char* mqttuser_value;
    char* mqttpassword_value;
    int mqttkeepalive;
    int respCode_value;
    char *respCont_value;
} if5_device_online_response_value;






/*andlink2.6 IF5 register strutct,note: same as andlink3.1 if3*/
typedef    device_register_request_key  if5_dev_reg_request_key;
typedef    device_register_response_key if5_dev_reg_response_key;
typedef    device_register_response_value if5_dev_reg_response_value;
/*andlink2.6 IF5 online strutct,note: same as andlink3.1 if3*/
typedef    device_online_request_key  if5_dev_online_request_key;
typedef    device_online_request_xdata_key if5_dev_onlinexdata_request_key;
/*special struct of andlinkv2.6 if5 online response*/
typedef    if5_device_online_response_key if5_dev_online_response_key;
typedef    if5_device_online_response_value if5_dev_online_response_value;

/*************************************************
*
*Function name : if5_dev_register()
*Description   : andlink spec2.6 if5 https device register 
*Parameter    :
*        @al_ctx   andlink context
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
int if5_dev_register(andlink_context * al_ctx);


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
int if5_dev_online(andlink_context * al_ctx);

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

int if5_get_cgw_url(andlink_context *al_ctx);


#endif

