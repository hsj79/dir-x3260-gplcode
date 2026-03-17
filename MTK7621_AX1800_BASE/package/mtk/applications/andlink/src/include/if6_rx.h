#ifndef __IF6_RX__
#define __IF6_RX__

#include <andlink.h>
#include <utils.h>

/****************************************Variable***********************************************/
typedef enum {
    if6_rsp_timeout = 4,
    if6_rsp_invalid = 3,
    if6_rsp_devrnd_succ = 1,
    if6_rsp_auth_succ = 2,
    if6_rsp_success = 0,
    if6_rsp_fail = -1,
    if6_rsp_auth_fail = -2,
    if6_rsp_re_register = -3,
    if6_rsp_re_connect = -5,
    if6_rsp_re_online = -6,
    if6_rsp_reset_hb_interval = -7,
    if6_input_error = -8
} if6_rsp_status;

typedef enum {
    UDP = 1,//use udp to send message
    TCP = 2//use tcp to send message
}tcp_udp_status_t;


/******************************Response cjson key*****************************************/
/****************************if6 online response cjson key****************************************/
/*online*/
typedef struct {
    const char *respcont_key;
    const char *timestamp_key;
    const char *encrypt_key;
    const char *challengecode_key;
    const char *respcode_key;
    const char *serverip_key;
} if6_dev_online_rsp_key;

typedef struct {
    char *respcont_value;
    int timestamp_value;
    int encrypt_value;
    char *challengecode_value;
    int respCode_value;
    char *serverip_value;
} if6_dev_online_rsp_value;


/*auth*/
typedef struct {
    const char *respcont_key;
    const char *respcode_key;
    const char *heartbeattime_key;
    const char *messageserver_key;
    const char *serverip_key;
}if6_dev_auth_rsp_key;

typedef struct {
    char *respcont_value;
    int respcode_value;
    int heartbeattime_value;
    char *messageserver_value;
    char *serverip_value;
}if6_dev_auth_rsp_value;

//heartbeat
typedef struct {
    const char *respcont_key;
    const char *respcode_key;
    const char *heartbeattime_key;
    const char *serverip_key;
}if6_dev_heartbeat_rsp_key;

typedef struct {
    char *respcont_value;
    int respcode_value;
    unsigned int heartbeattime_value;
    char *serverip_value;
}if6_dev_heartbeat_rsp_value;
/*normal rsp*/
/*plug-in response*/
typedef struct {
    const char *respcode_key;
}if6_dev_plugin_resp_rx_key;

typedef struct {
    int respcode_value;
}if6_dev_plugin_resp_rx_value;


/*plug-in request*/
typedef struct {
    const char *rpcmethod;
    const char *key_key;
    const char *serverip_key;
    const char *serverport_key;
}if6_dev_plugin_req_key;

typedef struct {
    char *rpcmethod_value;
    char *key_value;
    char *serverip_value;
    char *serverport_value;
}if6_dev_plugin_req_value;

/*andlink:7.2.6 disconnect*/
typedef struct {
    const char *rpcmethod;
    const char *id_key;
}if6_dev_serv_disconn_req_key;

typedef struct {
    char *rpcmethod_value;
    char *id_value;
}if6_dev_serv_disconn_req_value;

/*andlink:7.3.1 inform rsp*/
/*rsp*/
typedef struct {
    char *respcode_value;
    char *restcont_calue;
}if6_dev_inform_rsp_value;


/****************************Response CJSON API****************************************/
int if6_online_rsp_check(char *data, if6_dev_online_rsp_value *presp, if6_rsp_status *pstatus);
int if6_auth_rsp_check(char *data, if6_dev_auth_rsp_value *presp, if6_rsp_status *pstatus, tcp_udp_status_t tcp_udp_type);
int if6_heartbeat_rsp_check(char *data, if6_dev_heartbeat_rsp_value *presp, if6_rsp_status *pstatus, tcp_udp_status_t tcp_udp_type);
int if6_server_plug_in_rsp_check(char * data, if6_dev_plugin_resp_rx_value *presp, if6_rsp_status *pstatus);
int if6_server_inform_rsp_check(char * data, if6_dev_plugin_resp_rx_value *presp, if6_rsp_status *pstatus);

/*rx request check*/
int if6_req_check(IN char *data, OUT char *rpcmethod);
int if6_server_discontcp_req_check(char *data, if6_dev_serv_disconn_req_value *preq, if6_rsp_status *pstatus);
int if6_server_plugin_req_check(char * data, if6_dev_plugin_req_value *preq, if6_rsp_status *pstatus);

#endif

