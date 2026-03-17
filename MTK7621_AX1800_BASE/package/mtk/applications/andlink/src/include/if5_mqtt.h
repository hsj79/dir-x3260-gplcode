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
    if5_mqtt.h

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/12     First implementation mqtt of andlink V2.6 spec
*/

#ifndef __IF5MQTT__
#define __IF5MQTT__
#include <stdlib.h>
#include <andlink.h>


struct pubsub_opts
{
    /* debug app options */
    int publisher;  /* publisher app? */
    int quiet;
    int verbose;
    int tracelevel;
    char* delimiter;
    int maxdatalen;
    /* message options */
    char* message;
    char* filename;
    int stdin_lines;
    int stdlin_complete;
    int null_message;
    /* MQTT options */
    int MQTTVersion;
    char* topic;
    char* clientid;
    int qos;
    int retained;
    char* username;
    char* password;
    char* host;
    char* port;
    char* url;
    int keepalive;
    /* will options */
    char* will_topic;
    char* will_payload;
    int will_qos;
    int will_retain;
    /* TLS options */
    int insecure;
    char* capath;
    char* cert;
    char* cafile;
    char* key;
    char* keypass;
    char* ciphers;
    /* MQTT V5 options */
    int message_expiry;
    struct {
        char *name;
        char *value;
    } user_property;
};

int mqtt_pub_cs(andlink_context *al_ctx);
int if5_dev_mqtt_control(andlink_context * al_ctx);
int if5_mqtt_pub(char* payload, int datalen);
int if5_mqtt_disconnect();

#endif 




