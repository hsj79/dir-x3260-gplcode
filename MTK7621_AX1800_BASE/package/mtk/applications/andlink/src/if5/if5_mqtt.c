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
    if5_mqtt.c

    Abstract:
    andlink if5 andlink2.6 spec


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/1/12     First implementation mqtt of andlink V2.6 spec
*/
#include <if5_session.h>
#include <if5_mqtt.h>
#include <andlink.h>
#include <string.h>
#include <utils.h>
#include <cJSON.h>
#include <if5_request_handler.h>
#include <if5_state_machine.h>
#include <queue.h>
#include <unistd.h>
#include "MQTTClient.h"
#include "MQTTAsync.h"
#include "MQTTClientPersistence.h"

char server_key_file[64] = "/etc/andlink/ssl/test-root-ca.crt";
char client_key_file[32] = "/etc/andlink/ssl/client.pem";
char *client_private_key_file = NULL;
char *client_key_pass = NULL;

char *mqtt_dn_topic = NULL;
char *mqtt_up_topic = NULL;

static MQTTAsync if5_mqtt_async_client;

volatile int published = 0;
volatile int subscribed = 0;
volatile int unsubscribed = 0;
volatile int disconnected = 0;
volatile int connected = 0;

volatile int toStop = 0;
volatile int finished = 0;
static int reconnect_retry = 0;


extern LinkQueue if5_event_q;
extern if5_special_comm_rsp_key if5_wfRespCommonKey;

static struct pubsub_opts opts =
{
    1, 0, 1, 0, "\n", 100,      /* debug/app options */
    NULL, NULL, 1, 0, 1, /* message options */
    MQTTVERSION_DEFAULT, NULL, "paho-cs-pub", 1, 1, NULL, NULL, "localhost", "1883", NULL, 10, /* MQTT options */
    NULL, NULL, 0, 0, /* will options */
    0, NULL, NULL, NULL, NULL, NULL, NULL, /* TLS options */
    0, {NULL, NULL}, /* MQTT V5 options */
};


MQTTAsync_responseOptions pub_opts = MQTTAsync_responseOptions_initializer;
MQTTProperty property;
MQTTProperties props = MQTTProperties_initializer;

int mqtt_connect(MQTTAsync * client);
int will_message_cjson(char **out_will_msg, andlink_context *al_ctx);


/*************************************************
*
*Function name : retry_connect_interval()
*Description   : when disconnected or connectlost
                 retry reconnting to the server interval
                 time control.
*Parameter    :
*        void
*Return        :
*        void
*other         :
*        NA
*************************************************/

void retry_connect_interval(){
    int interval = 0;//in seconds
    int ex = 0;
    DBGPRINT(DEBUG_TRACE, "reconnect_retry = %d\n", reconnect_retry);
    if(reconnect_retry > 0) {
        srand((unsigned int)time(NULL));
        ex = 30*pow(2, reconnect_retry - 1);
        if(ex > 8*60)
            ex = 8*60;
        interval = ex + rand()%50;
        DBGPRINT(DEBUG_TRACE, "ex: %d, before sleep %d seconds\n", ex,  interval);
        sleep(interval);
    } else {
        interval = 0;
    }
}

/*************************************************
*
*Function name : will_message_cjson()
*Description   : construct a string of will message, json
*Parameter    :
*        @client andlink context
*        @out_will_msg out_will_msg
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/

int will_message_cjson(char **out_will_msg, andlink_context *al_ctx) {
    cJSON *will_msg_root = NULL;
    char *str_will_msg = NULL;
    int timestamp=0;
    int len = 0;
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "input andlink context is NULL!\n");
        return -1;
    }
    /*cJSON*/
    will_msg_root = cJSON_CreateObject();
    cJSON_AddStringToObject(will_msg_root, if5_wfRespCommonKey.eventType, "Offline");
    cJSON_AddStringToObject(will_msg_root, if5_wfRespCommonKey.deviceId, al_ctx->if5_deviceId);
    timestamp = get_timestamp();
    cJSON_AddNumberToObject(will_msg_root, if5_wfRespCommonKey.timestamp, timestamp);

    str_will_msg = cJSON_Print(will_msg_root);
    len = strlen(str_will_msg);

    DBGPRINT(DEBUG_TRACE,"str_will_msg:%s, len: %d\n", str_will_msg, len);

    if ( NULL == (*out_will_msg = os_malloc(*out_will_msg, len))) {
        DBGPRINT(DEBUG_TRACE,"malloc out_will_msg is fail!\n");
        return -1;
    }

    strncpy(*out_will_msg, str_will_msg, len + 1);

    DBGPRINT(DEBUG_TRACE,"out_will_msg:%s, len: %d\n", *out_will_msg, len);

    /*free*/
    if (NULL != will_msg_root) {
        cJSON_Delete(will_msg_root);
    }
    return 0;
}


/*************************************************
*
*Function name : if5_mqtt_infos_init()
*Description   : if5 mqtt infos init function
*Parameter    :
*        @al_ctx andlink context
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
static int if5_mqtt_infos_init(andlink_context *al_ctx) {
    unsigned int len =0;

    if (NULL == al_ctx) {
        DBGPRINT(DEBUG_ERROR,"input andlink context is null");
        return -1;
    }

    /*mqtt url*/
    if ( NULL != al_ctx->if5_mqtturl && strlen(al_ctx->if5_mqtturl)) {
            opts.url = al_ctx->if5_mqtturl;
        }else {
            DBGPRINT(DEBUG_ERROR,"error! opts.url: %s \n", opts.url);
            return -1;
        }
    DBGPRINT(DEBUG_TRACE,"opts.url: %s \n", opts.url);
    
    /*mqtt username*/
    if ( NULL != al_ctx->if5_mqttuser && strlen(al_ctx->if5_mqttuser)) {
            opts.username = al_ctx->if5_mqttuser;
        }else {
            DBGPRINT(DEBUG_ERROR,"error! opts.username: %s \n", opts.username);
            return -1;
        }
    DBGPRINT(DEBUG_TRACE,"opts.username: %s \n", opts.username);

    /*mqtt password*/
    if ( NULL != al_ctx->if5_mqttpassword && strlen(al_ctx->if5_mqttpassword)) {
            opts.password = al_ctx->if5_mqttpassword;
        }else {
            DBGPRINT(DEBUG_ERROR,"error! opts.password: %s \n", opts.password);
            return -1;
        }
    DBGPRINT(DEBUG_TRACE,"opts.password: %s \n", opts.password);

    /*mqtt clientid*/
    if ( NULL != al_ctx->if5_mqttclientid&& strlen(al_ctx->if5_mqttclientid)) {
            opts.clientid= al_ctx->if5_mqttclientid;
        }else {
            DBGPRINT(DEBUG_ERROR,"error! opts.clientid: %s \n", opts.clientid);
            return -1;
        }
    DBGPRINT(DEBUG_TRACE,"opts.clientid: %s \n", opts.clientid);

    /*mqtt keepalive*/
    if ( 0 != al_ctx->if5_keepalive) {
            opts.keepalive = al_ctx->if5_keepalive;
        }else {
            DBGPRINT(DEBUG_ERROR,"error! opts.keepalive: %d (s) \n", opts.keepalive);
            return -1;
        }
    DBGPRINT(DEBUG_TRACE,"opts.keepalive: %d (s) \n", opts.keepalive);

    if (NULL != al_ctx->if5_deviceId && strlen(al_ctx->if5_deviceId) > 0) {
        /*mqtt_downward topic*/
        len = strlen("/device/")+ strlen(al_ctx->if5_deviceId) + strlen("/downward");
        if (NULL == (mqtt_dn_topic = os_malloc(mqtt_dn_topic, len))) {
            DBGPRINT(DEBUG_ERROR,"error! malloc fail, if5_mqtt_up_topic is null\n");
            return -1;
        }
        
        strncpy(mqtt_dn_topic, "/device/",strlen("/device/"));
        strncat(mqtt_dn_topic, al_ctx->if5_deviceId, strlen(al_ctx->if5_deviceId));
        strncat(mqtt_dn_topic, "/downward", strlen("/downward"));
        DBGPRINT(DEBUG_TRACE,"mqtt_dn_topic: %s \n", mqtt_dn_topic);

        /*mqtt_upward topic*/
        len = strlen("/device/")+ strlen(al_ctx->if5_deviceId) + strlen("/upward");
        if (NULL == (mqtt_up_topic = os_malloc(mqtt_up_topic, len))) {
            DBGPRINT(DEBUG_ERROR,"error! malloc fail, mqtt_up_topic is null\n");
            return -1;
        }
        strncpy(mqtt_up_topic, "/device/",strlen("/device/"));
        strncat(mqtt_up_topic, al_ctx->if5_deviceId, strlen(al_ctx->if5_deviceId));
        strncat(mqtt_up_topic, "/upward", strlen("/upward"));
        DBGPRINT(DEBUG_TRACE,"mqtt_up_topic: %s \n", mqtt_up_topic);
    }else {
        DBGPRINT(DEBUG_ERROR,"error! if5_deviceId: %s\n", al_ctx->if5_deviceId);
        return -1;
    }
    /*will infos init*/
    opts.will_topic = mqtt_up_topic;
    opts.will_qos = 1;
    opts.will_retain = 0;
    if (will_message_cjson(&opts.will_payload, al_ctx) == -1) {
        DBGPRINT(DEBUG_ERROR,"will_message_cjson is fail!\n");
        return -1;
    }

    return 0;
}

/*************************************************
*
*Function name : onPublish()
*Description   : onPublish function
*Parameter    :
*        @context void *
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/

void onPublish(void* context, MQTTAsync_successData* response)
{
    if (opts.verbose)
        DBGPRINT(DEBUG_TRACE,"Publish succeeded\n");

    if (opts.null_message || opts.message || opts.filename)
        toStop = 1;

    published = 1;
}

/*************************************************
*
*Function name : onPublish5()
*Description   : onPublish5 function
*Parameter    :
*        @context void *
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/

void onPublish5(void* context, MQTTAsync_successData5* response)
{
    if (opts.verbose)
        DBGPRINT(DEBUG_TRACE,"Publish succeeded, reason code %s\n",
                MQTTReasonCode_toString(response->reasonCode));

    if (opts.null_message || opts.message || opts.filename)
        toStop = 1;

    published = 1;
}


/*************************************************
*
*Function name : onPublishFailure()
*Description   : onPublishFailure function
*Parameter    :
*        @context void *
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/

void onPublishFailure(void* context, MQTTAsync_failureData* response)
{
    if (opts.verbose)
        fprintf(stderr, "Publish failed, rc %s\n", MQTTAsync_strerror(response->code));
    published = -1;
}

/*************************************************
*
*Function name : onPublishFailure5()
*Description   : onPublishFailure5 function
*Parameter    :
*        @context void *
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/
void onPublishFailure5(void* context, MQTTAsync_failureData5* response)
{
    if (opts.verbose)
        DBGPRINT(DEBUG_ERROR, "Publish failed, rc %s reason code %s\n",
                MQTTAsync_strerror(response->code),
                MQTTReasonCode_toString(response->reasonCode));
    published = -1;
}


/*************************************************
*
*Function name : mypublish()
*Description   : onConnect function
*Parameter    :
*        @context     andlink context
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/

int mypublish(MQTTAsync client, int datalen, char* data)
{
    int rc;
    int count0a = 0;
    int count09 = 0;
    MQTTAsync_message pubmsg = MQTTAsync_message_initializer;

    count0a = removechar((char *)data, datalen, (char)0x0a);
    count09 = removechar((char *)data, datalen, (char)0x09);
    datalen = datalen - count0a- count09;

    DBGPRINT(DEBUG_TRACE,"Publishing data of length %d\n playload data:%s\n", datalen, data);

    pubmsg.payload = data;
    pubmsg.payloadlen = datalen;
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    if (opts.MQTTVersion >= MQTTVERSION_5) {
        pub_opts.onSuccess5 = onPublish5;
        pub_opts.onFailure5 = onPublishFailure5;
    }else {
        pub_opts.onSuccess = onPublish;
		pub_opts.onFailure = onPublishFailure;
    }
    if ((rc = MQTTAsync_sendMessage(client, mqtt_up_topic, &pubmsg, &pub_opts)) != MQTTASYNC_SUCCESS)
    {
        DBGPRINT(DEBUG_ERROR,"Failed to start sendMessage, return code %d: %s\n",
        rc, MQTTAsync_strerror(rc));
    }else {
        DBGPRINT(DEBUG_TRACE,"publish ok, return code %s\n", MQTTAsync_strerror(rc));
    }
    return rc;
    #if 0
    if (opts.verbose)
        printf("Publishing data of length %d\n", datalen);

    rc = MQTTAsync_send(client, mqtt_up_topic, datalen, data, opts.qos, opts.retained, &pub_opts);
    if (opts.verbose && rc != MQTTASYNC_SUCCESS && !opts.quiet) {
        fprintf(stderr, "Error from MQTTAsync_send: %s\n", MQTTAsync_strerror(rc));
        return rc;
    }else {
        printf("publish ok, return code %s\n", MQTTAsync_strerror(rc));
    }
    #endif
    return rc;
}

/*************************************************
*
*Function name : readfile()
*Description   : read file use this function
*Parameter    :
*        @data_len len
*        @opts    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/

char* readfile(int* data_len, struct pubsub_opts* opts)
{
    char* buffer = NULL;
    long filesize = 0L;
    FILE* infile = fopen(opts->filename, "rb");

    if (infile == NULL)
    {
        fprintf(stderr, "Can't open file %s\n", opts->filename);
        return NULL;
    }
    fseek(infile, 0, SEEK_END);
    filesize = ftell(infile);
    rewind(infile);

    buffer = malloc(sizeof(char)*filesize);
    if (buffer == NULL)
    {
        fprintf(stderr, "Can't allocate buffer to read file %s\n", opts->filename);
        fclose(infile);
        return NULL;
    }
    *data_len = (int)fread(buffer, 1, filesize, infile);
    if (*data_len != filesize)
    {
        fprintf(stderr, "%d bytes read of %ld expected for file %s\n", *data_len, filesize, opts->filename);
        fclose(infile);
        free(buffer);
        return NULL;
    }

    fclose(infile);
    return buffer;
}

void onSubscribe(void* context, MQTTAsync_successData* response)
{
    DBGPRINT(DEBUG_TRACE,"Subscribe succeeded\n");
    subscribed = 1;
}

void onUnSubscribe(void* context, MQTTAsync_successData* response)
{
    DBGPRINT(DEBUG_TRACE,"un Subscribe succeeded\n");
    unsubscribed = 1;
}


void onSubscribeFailure(void* context, MQTTAsync_failureData* response)
{
    DBGPRINT(DEBUG_TRACE,"Subscribe failed, rc %d\n", response ? response->code : 0);
    finished = 1;
}


/*************************************************
*
*Function name : onConnect()
*Description   : onConnect function
*Parameter    :
*        @context     andlink context
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/

void onConnect(void* context, MQTTAsync_successData* response)
{
    MQTTAsync client = (MQTTAsync)context;
    //MQTTAsync_responseOptions ropts = MQTTAsync_responseOptions_initializer;
    int rc = 0;
    int qos = 1;

    if (opts.verbose)
        DBGPRINT(DEBUG_TRACE, "Connected success\n");
    
    pub_opts.onSuccess = onSubscribe;
	pub_opts.onFailure = onSubscribeFailure;
	pub_opts.context = client;
    /*subscribe*/
    if ((rc = MQTTAsync_subscribe(client, mqtt_dn_topic, qos, &pub_opts)) != MQTTASYNC_SUCCESS)
    {
        DBGPRINT(DEBUG_ERROR,"Failed to start subscribe, return code %d: %s\n",
        rc, MQTTAsync_strerror(rc));
        finished = 1;
        return ;
    }else {
        DBGPRINT(DEBUG_TRACE,"subscribe ok, return code %s\n", MQTTAsync_strerror(rc));
    }

    #if 0
    if (opts.null_message == 1)
        rc = mypublish(client, 0, "");
    else if (opts.message)
        rc = mypublish(client, (int)strlen(opts.message), opts.message);
    else if (opts.filename)
    {
        int data_len = 0;
        char* buffer = readfile(&data_len, &opts);

        if (buffer == NULL)
            toStop = 1;
        else
        {
            rc = mypublish(client, data_len, buffer);
            free(buffer);
        }
    }
    #endif
    connected = 1;
    DBGPRINT(DEBUG_TRACE,"rc: %d\n", rc);
}
/*************************************************
*
*Function name : onConnect5()
*Description   : onConnect5 , when connect call this API
*Parameter    :
*        @context     andlink context
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/
void onConnect5(void* context, MQTTAsync_successData5* response)
{
    MQTTAsync client = (MQTTAsync)context;
    int rc = 0;

    if (opts.verbose)
        DBGPRINT(DEBUG_TRACE,"Connected\n");

    if (opts.null_message == 1)
        rc = mypublish(client, 0, "");
    else if (opts.message)
        rc = mypublish(client, (int)strlen(opts.message), opts.message);
    else if (opts.filename)
    {
        int data_len = 0;
        char* buffer = readfile(&data_len, &opts);

        if (buffer == NULL)
            toStop = 1;
        else
        {
            rc = mypublish(client, data_len, buffer);
            free(buffer);
        }
    }

    connected = 1;
    DBGPRINT(DEBUG_TRACE,"rc: %d\n", rc);
}



/*************************************************
*
*Function name : onConnectFailure()
*Description   : onConnectFailure ,when mqtt connect fail call this API
*Parameter    :
*        @context     context
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/
void onConnectFailure(void* context, MQTTAsync_failureData* response)
{
    //MQTTAsync client = (MQTTAsync)context;
    DBGPRINT(DEBUG_ERROR, "Connect failed, rc(%d) %s\n",
    response->code, response ? MQTTAsync_strerror(response->code) : "none");
    connected = 0;
    reconnect_retry ++;
    mqtt_connect(&if5_mqtt_async_client);
}


/*************************************************
*
*Function name : onConnectFailure5()
*Description   : onConnectFailure5, when mqtt connect
                 fail call this API
*Parameter    :
*        @context     context
*        @response    reponse data
*Return        :
*        void
*other         :
*        NA
*************************************************/
void onConnectFailure5(void* context, MQTTAsync_failureData5* response)
{
    DBGPRINT(DEBUG_ERROR, "Connect failed, rc %s reason code %s\n",
        MQTTAsync_strerror(response->code),
        MQTTReasonCode_toString(response->reasonCode));
    connected = 0;

    //MQTTAsync client = (MQTTAsync)context;
}


void onDisconnect5(void* context, MQTTAsync_successData5* response)
{
    DBGPRINT(DEBUG_OFF,"mqtt disconnected!\n");
    disconnected = 1;
}

void onDisconnect(void* context, MQTTAsync_successData* response)
{
    DBGPRINT(DEBUG_OFF,"mqtt disconnected!\n");
    disconnected = 1;
}

/*************************************************
*
*Function name : connlost()
*Description   : mqtt_receive function
*Parameter    :
*        @context A pointer to the <i>context</i> value originally passed to
*               MQTTAsync_setCallbacks(), which contains any application-specific context.
*        @cause The reason for the disconnection.
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
void onConnlost(void *context, char *cause)
{
    DBGPRINT(DEBUG_OFF,"\n MQTT Connection lost, cause: %s\n", cause);
    if (disconnected == 0){
        reconnect_retry++;
        DBGPRINT(DEBUG_TRACE,"ReConnecting\n");
        mqtt_connect(&if5_mqtt_async_client);
    }else {
        reconnect_retry = 0;
    }
} 


/*************************************************
*
*Function name : mqtt_receive()
*Description   : mqtt_receive ansy mode
*Parameter    :
*        @al_ctx     andlink context
*        @topicName The topic associated with the received message.
*        @topicLen The length of the topic if there are one
*        @param message The MQTTAsync_message structure for the received message.
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int mqtt_receive(void* context, char* topicName, int topicLen, MQTTAsync_message* message)
{
    /* not expecting any messages */
    DBGPRINT(DEBUG_TRACE, "Have data in TOPIC: %s\n", topicName);
    DBGPRINT(DEBUG_TRACE, "Have data in TOPIC Len: %d\n", topicLen);
    DBGPRINT(DEBUG_TRACE, "Have data in PayLoay: %s\n", (char*)message->payload);
    /*downward topic*/
    if (0 == strncmp(topicName, mqtt_dn_topic, strlen(mqtt_dn_topic))){
        /*message classfy*/
        if5_message_classify(message);
    }else {
        DBGPRINT(DEBUG_TRACE, "Have data in TOPIC: %s\n", topicName);
        DBGPRINT(DEBUG_TRACE, "Have data in TOPIC Len: %d\n", topicLen);
        DBGPRINT(DEBUG_TRACE, "Have data in PayLoay: %s\n", (char*)message->payload);
    }
    /*memory free*/
    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;
}


/*************************************************
*
*Function name : aysnc_messageSend()
*Description   : aysnc_messageSend function
*Parameter    :
*        @al_ctx     andlink context
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int if5_mqtt_pub(char* payload, int datalen)
{
    int rc;
    if ( NULL == payload || datalen <= 0) {
        DBGPRINT(DEBUG_ERROR,"input parameter is invalide!\n");
        return -1;
    }
    if (1 == connected && disconnected != 1) {
        rc = mypublish(if5_mqtt_async_client, datalen, payload);
        if (rc != MQTTASYNC_SUCCESS) {
            DBGPRINT(DEBUG_TRACE,"PUBLIC FAIL return code %s\n", MQTTAsync_strerror(rc));
            return -1;
        }else {
            DBGPRINT(DEBUG_TRACE,"PUBLIC SUCC return code %s\n", MQTTAsync_strerror(rc));
        }
    }else {
        DBGPRINT(DEBUG_ERROR,"MQTT connection fail or disconnected!\n");
        return -1;
    }
    return 1;
}

/*************************************************
*
*Function name : mqtt_init()
*Description   : mqtt_init function
*Parameter    :
*        @al_ctx andlink context
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/

int mqtt_init(andlink_context* al_ctx, MQTTAsync* client, MQTTAsync_createOptions* createOpts) {

    int rc = 0;

    /*mqtt init*/
    published = 0;
    subscribed = 0;
    unsubscribed = 0;
    disconnected = 0;
    connected = 0;
    toStop = 0;
    finished = 0;
    reconnect_retry = 0;
    reconnect_retry = 0;

    /*get if5 mqtt infos*/
    if (0 !=if5_mqtt_infos_init(al_ctx)) {
        DBGPRINT(DEBUG_ERROR, "if5_mqtt_infos_init is: fail\n");
        return -1;
    }

    DBGPRINT(DEBUG_TRACE, "URL is: %s\n", opts.url);
    DBGPRINT(DEBUG_TRACE, "clientid is: %s\n", opts.clientid);
    /*create mqtt aysnc options*/
    rc = MQTTAsync_createWithOptions(client, opts.url, opts.clientid, MQTTCLIENT_PERSISTENCE_NONE, NULL, createOpts);
    if (rc != MQTTASYNC_SUCCESS){
        DBGPRINT(DEBUG_TRACE, "error code: rc = %s\n", MQTTAsync_strerror(rc));
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "MQTTAsync_setCallbacks succ!\n");
    /*set callback*/
    //rc = MQTTAsync_setCallbacks(*client, *client, NULL, mqtt_receive, NULL);
    rc = MQTTAsync_setCallbacks(*client, *client, onConnlost, mqtt_receive, NULL);
    if (rc != MQTTASYNC_SUCCESS)
    {
        if (!opts.quiet)
            DBGPRINT(DEBUG_ERROR, "Failed to set callbacks, return code: %s\n", MQTTAsync_strerror(rc));
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "MQTTAsync_setCallbacks succ!\n");
    
    if (opts.MQTTVersion >= MQTTVERSION_5)
    {
        pub_opts.onSuccess5 = onPublish5;
        pub_opts.onFailure5 = onPublishFailure5;

        if (opts.message_expiry > 0)
        {
            property.identifier = MQTTPROPERTY_CODE_MESSAGE_EXPIRY_INTERVAL;
            property.value.integer4 = opts.message_expiry;
            MQTTProperties_add(&props, &property);
        }
        if (opts.user_property.name)
        {
            property.identifier = MQTTPROPERTY_CODE_USER_PROPERTY;
            property.value.data.data = opts.user_property.name;
            property.value.data.len = (int)strlen(opts.user_property.name);
            property.value.value.data = opts.user_property.value;
            property.value.value.len = (int)strlen(opts.user_property.value);
            MQTTProperties_add(&props, &property);
        }
        pub_opts.properties = props;
    }
    else
    {
        //pub_opts.onSuccess = onPublish;
        //pub_opts.onFailure = onPublishFailure;
    }

    
    return 0;
}


/*************************************************
*
*Function name : mqtt_connect()
*Description   : mqtt_init function
*Parameter    :
*        @client andlink context
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int mqtt_connect(MQTTAsync* client) {
    MQTTAsync_connectOptions conn_opts = MQTTAsync_connectOptions_initializer;
    MQTTAsync_SSLOptions ssl_opts = MQTTAsync_SSLOptions_initializer;
    MQTTAsync_willOptions will_opts = MQTTAsync_willOptions_initializer;
    int rc = 0;

    /*retry interval time control*/
    retry_connect_interval();

    if (opts.verbose)
        DBGPRINT(DEBUG_TRACE,"Connecting\n");

    if (opts.MQTTVersion == MQTTVERSION_5)
    {
        MQTTAsync_connectOptions conn_opts5 = MQTTAsync_connectOptions_initializer5;
        conn_opts = conn_opts5;
        conn_opts.onSuccess5 = onConnect5;
        conn_opts.onFailure5 = onConnectFailure5;
        conn_opts.cleanstart = 1;
    }
    else
    {
        conn_opts.onSuccess = onConnect;
        conn_opts.onFailure = onConnectFailure;
        conn_opts.cleansession = 1;
    }
    conn_opts.keepAliveInterval = opts.keepalive;
    conn_opts.username = opts.username;
    conn_opts.password = opts.password;
    conn_opts.MQTTVersion = opts.MQTTVersion;
    conn_opts.context = *client;
    conn_opts.automaticReconnect = 1;
    conn_opts.connectTimeout = 1000;
    conn_opts.retryInterval = 1000;

    if (opts.will_topic)     /* will options */
    {
        will_opts.message = opts.will_payload;
        will_opts.topicName = opts.will_topic;
        will_opts.qos = opts.will_qos;
        will_opts.retained = opts.will_retain;
        conn_opts.will = &will_opts;
    }

    if (opts.url&& (strncmp(opts.url, "ssl://", 6) == 0 ||
            strncmp(opts.url, "wss://", 6) == 0))
    {
        ssl_opts.enableServerCertAuth = 0;
        ssl_opts.enabledCipherSuites = "SSLv3";
        ssl_opts.trustStore = server_key_file; /*file of certificates trusted by client*/
        conn_opts.ssl = &ssl_opts;
    }

    connected = 0;
    if ((rc = MQTTAsync_connect(*client, &conn_opts)) != MQTTASYNC_SUCCESS)
    {
        fprintf(stderr, "Failed to start connect, return code %s\n", MQTTAsync_strerror(rc));
        return -1;
    }

    return rc;
}


/*************************************************
*
*Function name : if5_dev_mqtt_control()
*Description   : mqtt async communication with broker,
                 using publish and subscribe to send 
                 and received message.
*Parameter    :
*        @al_ctx andlink context
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/

int if5_dev_mqtt_control(andlink_context *al_ctx) {
    MQTTAsync_createOptions create_opts = MQTTAsync_createOptions_initializer;
    time_t start;
    time_t now = 0L;
    int rc = 0;
    int timeout = 60;

    if (NULL == al_ctx) {
        DBGPRINT(DEBUG_ERROR, "input andlink context is null !\n");
        return -1;
    }

    
    if (0 != mqtt_init(al_ctx, &if5_mqtt_async_client, &create_opts)) {
        DBGPRINT(DEBUG_ERROR, "mqtt init fail !\n");
        return -1;
    }

    /*connection*/
    rc = mqtt_connect(&if5_mqtt_async_client);
    
    if ( rc!= MQTTASYNC_SUCCESS) {
        DBGPRINT(DEBUG_ERROR, "Failed to connect broker, return code: %s\n", MQTTAsync_strerror(rc));
        return -1;
    }
    
    /*subscribe check*/
    time(&(start));
    while(!subscribed && (difftime(now, start) < timeout)) {
        usleep(10000);
        time(&(now));
    }
    if (!subscribed)
		goto exit;
    DBGPRINT(DEBUG_TRACE,"Subscribe succeeded\n");
    /*connect check*/
    time(&(start));
    while(!connected && (difftime(now, start) < timeout)) {
        usleep(10000);
        time(&(now));
    }
    if (!connected)
		goto exit;
    DBGPRINT(DEBUG_TRACE,"Connect succeeded\n");
    
    DBGPRINT(DEBUG_TRACE, "mqtt connect success, return code: %s(%d)\n", 
    MQTTAsync_strerror(rc),rc);
    return 0;

exit:
     MQTTAsync_destroy(&if5_mqtt_async_client);
     DBGPRINT(DEBUG_ERROR, "waite timeout or mqtt connect fail!\n");
     return -1;

}

/*************************************************
*
*Function name : if5_mqtt_unsubscribe()
*Description   : unsubscribe down load topic
*Parameter    :
*        @mqtt_client: mqtt client
*        @topic : subscribe topic
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int if5_mqtt_unsubscribe(MQTTAsync *mqtt_client, char *topic) {
    time_t start;
    time_t now = 0L;
    MQTTAsync_responseOptions unsubopts = MQTTAsync_responseOptions_initializer;
    int rc = 0;
    int timeout = 60;/*waite timeout 60s*/
 
    if (mqtt_client == NULL || topic == NULL) {
        DBGPRINT(DEBUG_ERROR,"input is invalid!\n");
        return -1;
    }

    if (unsubscribed == 0){
        unsubopts.onSuccess = onUnSubscribe;
        DBGPRINT(DEBUG_TRACE,"=in=>");
        rc = MQTTAsync_unsubscribe(*mqtt_client, topic, &unsubopts);
        if (rc != MQTTASYNC_SUCCESS ){
             DBGPRINT(DEBUG_ERROR, "Failed to start disconnect, return code: %s (%d)\n", 
                MQTTAsync_strerror(rc), rc);
        }
        
        time(&(start));
        while(!unsubscribed && (difftime(now, start) < timeout)) {
            usleep(10000);
            time(&(now));
        }
    }

    if (1 == unsubscribed) {
        DBGPRINT(DEBUG_TRACE,"unsubscribe successs\n");
        return 0;
    }else {
        DBGPRINT(DEBUG_ERROR,"timeout, unsubscribe Fail!\n");
        return -1;
    }
}

/*************************************************
*
*Function name : if5_mqtt_disconnect()
*Description   : if5 mqtt disconnect
*Parameter    :
*        @void
*
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int if5_mqtt_disconnect() {
    MQTTAsync_disconnectOptions disc_opts = MQTTAsync_disconnectOptions_initializer;
    time_t start;
    time_t now = 0L;
    int rc = -1;
    int timeout = 60;/*60s*/
    DBGPRINT(DEBUG_TRACE,"=in=>");

    /*unsubscribe*/
    if (0 != if5_mqtt_unsubscribe(&if5_mqtt_async_client, mqtt_dn_topic)) {
        DBGPRINT(DEBUG_ERROR,"unsubscribe Fail!\n");
        return -1;
    }

    if (opts.MQTTVersion >= MQTTVERSION_5)
        disc_opts.onSuccess5 = onDisconnect5;
    else
        disc_opts.onSuccess = onDisconnect;
    //disc_opts.timeout = 3000;/*timeout 3s*/
    //disc_opts.context = &if5_mqtt_async_client;
    if ((rc = MQTTAsync_disconnect(if5_mqtt_async_client, &disc_opts)) != MQTTASYNC_SUCCESS)
    {
        DBGPRINT(DEBUG_ERROR, "Failed to start disconnect, return code: %s (%d)\n", 
            MQTTAsync_strerror(rc), rc);
    }

    /*disconnected check*/
    time(&(start));
    while(!disconnected && (difftime(now, start) < timeout)) {
        usleep(10000);
        time(&(now));
    }
    if (1 == disconnected){
        MQTTAsync_destroy(&if5_mqtt_async_client);
        DBGPRINT(DEBUG_TRACE,"Disconnect Success!\n");
        return 0;
    }else {
        DBGPRINT(DEBUG_ERROR,"Waite timeout , Disconnect Fail!\n");
        return -1;
    }
    
}


