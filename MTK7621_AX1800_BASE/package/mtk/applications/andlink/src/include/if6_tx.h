#ifndef __if6_tx__
#define __if6_tx__
#include <andlink.h>
#include <if6_session.h>


/******************************MARCO*****************************************/
#define WAIT_ONLINE_RESP_TIMEOUT 10000

/******************************Request cjson key*****************************************/
/****************************if6 online cjson key****************************************/
/*if6 online struct*/
typedef struct {
    const char *deviceVendor_key;
    const char *deviceModel_key;
    const char *deviceMac_key;
    const char *deviceSn_key;
	const char *FlashSize;
	const char *RamSize;
    const char *apUplinkType_key;
    const char *radio5_key;
    const char *SyncCode_key;
} if6_dev_online_req_xdata_key;

typedef struct {
    const char *rpcmethod_key;
    const char *devrnd_key;
    const char *deviceId_key;
    const char *deviceMac_key;//spec2.5: if3 must, spec v3.1: not must
    const char *deviceType_key;
    const char *firmwareVersion_key;
    const char *softwareVersion_key;
	const char *PPPOEuser;
	const char *WorkingMode;
    const char *ipAddress_key;
    const char *timestamp_key;
    const char *XData_key;
} if6_dev_online_request_key;

/*if6 register struct*/
typedef struct {
    const char *rpcmethod_key;
    const char *deviceMac_key;
    const char *checkSN_key;
} if6_dev_register_request_key;

/*if6 beartbeat struct*/
typedef struct {
    const char *rpcmethod_key;
    const char *mac_key;
    const char *ipaddr_key;
} if6_dev_heartbeat_request_key;

/*if6 plug-in  send response struct*/
typedef struct {
    const char *respcode_key;
    const char *devrnd_key;
}if6_dev_plugin_response_key;

/*if6 common  response struct*/
typedef struct {
    const char *id_key;
    const char *respcode_key;
    const char *restcont_key;
}if6_dev_common_response_key;

typedef struct {
    char *id_value;
    int respcode_value;
    char *restcont_value;
}if6_dev_common_response_value;
/*if6 inform data*/
typedef struct {
    const char *respcode_key;
    const char *restcont_key;
} if6_dev_tx_inform_data_key;

typedef struct {
    const char *rpcmethod_key;
    const char *mac_key;//spec2.5: if3 must, spec v3.1: not must
    const char *deviceid_key;
    const char *eventtype_key;
    const char *timestamp_key;
    const char *data_key;
} if6_dev_tx_inform_key;


typedef if6_dev_send_inform_data_value if6_dev_send_inform ;

/*********************************Get Request**************************************/
/*if6 plug-in Request*/
typedef struct {
    const char *rpcmethod_key;
    const char *key_key;
    const char *serveraddr_key;
    const char *serverport_key;
}if6_dev_plugin_request_key;

typedef struct {
    char *rpcmethod_value;
    char *key_value;
    char *serverip_value;
    char *serverport_value;
}if6_dev_plugin_request_value;

/****************************Request CJSON API****************************************/
if6_rsp_status if6_dev_online(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type);
if6_rsp_status if6_dev_auth(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type);
if6_rsp_status if6_dev_heartbeat (andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type);
if6_rsp_status if6_dev_requestplug_in (andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type);
if6_rsp_status if6_dev_inform(andlink_context *al_ctx, if6_dev_send_inform *if6_inform_data, tcp_udp_status_t tcp_udp_type);
if6_rsp_status if6_send_common_response(if6_dev_common_response_value *comm_resp, tcp_udp_status_t tcp_udp_type);
if6_rsp_status if6_dev_disconect_tcp(IN andlink_context *al_ctx, IN tcp_udp_status_t tcp_udp_type);
int if6_data_info(andlink_context *al_ctx, info_event_t info_type);
int if6_online_send_data_to_if5(andlink_context *al_ctx, tcp_udp_status_t tcp_udp_type);

#endif
