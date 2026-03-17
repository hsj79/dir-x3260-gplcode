#ifndef __DEVICE_CONTROL__
#define __DEVICE_CONTROL__

#include <coap/net.h>
#include <andlink.h>

typedef enum {
    CLIENT_STATUS_ERROR = -1,   /**< An error occurred during the function call. */
    CLIENT_STATUS_FAILURE = 0,  /**< Client get failure response content. */
    CLIENT_STATUS_SUCCESS = 1,   /**< Client get success response content*/
    AUHT_FAIL=1000,
    INVALID_ARGUMENT = 1001,/*exist not support input parameter*/
    LACK_ARGUMENT = 1002,/*lack of input parameter*/
    INVALID_VALUE = 1003,
    INVALID_COMMAND = 1004,
    FILE_TRANS_COMPLETE = 2000,
    FILE_UPGRADE_SUCC = 2001,
    FILE_TRANSFERRING = 2002,
    FILE_INTERRUPT = 2003,
    UNKNOW_ERROR = 9999
} client_status_t;

typedef enum {
    STRING = 0,
    NUMBER = 1
} resp_item_type_t;

/*for register: value: $deviceType
other action: value:1(encrypted); value:0(not encrypted)*/
#define SECRET_KEY 128
#define USER_KEY 0 //for register from cloud gw
#define REGISTER_PATH ("device/inform/bootstrap")
#define ONLINE_PATH ("device/inform/boot")
#define HEART_BEAT_PATH ("device/inform/heartbeat")
#define INFORM_PATH ("device/inform/data")
#define REQUEST_ROAMING_PATH ("apdevice/control/RoamingRequest")

/************************************************************************************************************/
/* device register parameter begin*/

typedef struct {
    const char *deviceMac_key;
    const char *deviceType_key;
    const char *productToken_key;
    const char *timestamp_key;
} device_register_request_key;

typedef struct {
    const char *gwToken_key;
    const char *deviceId_key;
    const char *deviceToken_key;
    const char *andlinkToken_key;
    const char *respCode_key;
    const char *respCont_key;
} device_register_response_key;

typedef struct {
    char *gwToken_value;
    char *deviceId_value;
    char *deviceToken_value;
    char *andlinkToken_value;
    int respCode_value;
    char *respCont_value;
} device_register_response_value;

/* device register parameter end*/
/************************************************************************************************************/

/************************************************************************************************************/
/* device online parameter begin*/

typedef struct {
/**************if6******************/
    const char *rpcmethod_key;
    const char *devrnd_key;
/********************************/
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
} device_online_request_key;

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
} device_online_request_xdata_key;

typedef struct {
    const char *timestamp_key;
    const char *heartBeatTime_key;
    const char *encrypt_key;
    const char *respCode_key;
    const char *respCont_key;
} device_online_response_key;

typedef struct {
    int timestamp_value;
    int heartBeatTime_value;
    int encrypt_value;
    int respCode_value;
    char *respCont_value;
} device_online_response_value;

typedef struct {
    char *deviceVendor;
    char *deviceMac;
    char *deviceModel;
    char *deviceSn;
	int FlashSize;
	int RamSize;
    char *apUplinkType;
    int  radio5;
    char *syncCode;
} device_online_request_xdata_value;

/* device online parameter end*/
/************************************************************************************************************/

/************************************************************************************************************/
/* device heartbeat parameter begin*/

typedef struct {
    const char *deviceId_key;
} device_hearbeat_request_key;

typedef struct {
    const char *respCode;
} device_hearbeat_response_key;

/* device heartbeat parameter end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* device inform parameter begin*/

typedef struct {
    const char *deviceId_key;
    const char *eventType_key;
    const char *timestamp_key;
    const char *data_key;
} device_inform_request_key;

typedef struct {
    const char *respCode_key;
    const char *respCont_key;
} device_inform_request_data_key;

typedef struct {
    const char *respCode_key;
    const char *respCont_key;
} device_inform_response_key;

typedef struct {
    int respCode_value;
    char *respCont_value;
} device_inform_response_value;

//maybe defined by statemachine
typedef struct {
    int respCode;
    char *respCont;
} device_inform_reuest_data_value;

/* device inform parameter end*/
/************************************************************************************************************/

/************************************************************************************************************/
/* device broadcast inform data definition begin*/

//first level parameter
typedef struct {
    const char *deviceId_key;
    const char *eventType_key;
    const char *timeStamp_key;
    const char *data_key;
} device_roaming_inform_request_key;

//second level parameter
typedef struct {
    const char *sta_key;
    const char *macAddress_key;
    const char *radio_key;
    const char *RSSI_key;
    const char *channel_key;
    const char *frequencyWidth_key;
    const char *QOS_key;
} device_roaming_inform_request_data_key;

//third level parameter
typedef struct {
    const char *packetLoss_key;
    const char *retryRatio_key;
    const char *xIndex_key;
} device_roaming_inform_request_QOS_key;

typedef struct {
    char *eventType;
    unsigned int timestamp;
    char *macAddress;
    char *radio;
    char *RSSI;
    int channel;
    char *frequencyWidth;
    //lowQOS part
    int packetLoss;
    int retryRatio;
    int xIndex;
} gw_rep_cmd_roaming_inform;

/* device broadcast inform data definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* device broadcast regist result from gw cloud begin*/

typedef struct {
    const char *respCode_key;
    const char *respCont_key;
    const char *deviceId_key;
    const char *deviceType_key;
} device_broadcast_regist_key;

/* device broadcast regist result from gw cloud end */
/************************************************************************************************************/


/************************************************************************************************************/
/* device broadcast qlink success begin*/

typedef struct {
    const char *deviceMac_key;
    const char *deviceType_key;
} device_broadcast_qlink_success_key;

/* device broadcast qlink success end */
/************************************************************************************************************/


/************************************************************************************************************/
/* device broadcast qlink cgw begin*/

typedef struct {
    const char *cgwAddress_key;
    const char *respCode_key;
    const char *respCont_key;
} qlink_cgw_response_key;

typedef struct {
    char *cgwAddress_value;
    int respCode_value;
    char *respCont_value;
} qlink_cgw_response_value;

typedef struct {
    const char *deviceType_key;
    const char *productToken_key;
} device_broadcast_qlink_cgw_key;

/* device broadcast qlink cgw end */
/************************************************************************************************************/


int device_register(
    andlink_context *al_ctx,
    gateway_type_t gw_type,
    const char *device_mac,
    const char *device_type,
    const char *product_token,
    const int   timestamp,
    device_register_response_value *out);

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
                  device_online_response_value *out);

int device_heart_beat(andlink_context *al_ctx,
                      gateway_type_t gw_type,
                      const char *device_Id,
                      int *out);

int device_inform(andlink_context *ad_ctx,
                  gateway_type_t gw_type,
                  const char *device_Id,
                  const char *device_type,
                  const int   timestamp,
                  const device_inform_reuest_data_value xdata,
                  device_inform_response_value *out);

int device_broadcast_regist_result(andlink_context *al_ctx,
                    int respCode,
                    char *respCont,
                    char *deviceId,
                    char *deviceType);

int device_broadcast_success_result(andlink_context *al_ctx,
    char *deviceMac,
    char *deviceType);

client_status_t message_process_looper(coap_context_t *ctx);

int device_control_init(coap_context_t *ctx);

int device_roaming_inform(gw_rep_cmd_roaming_inform *infoData);
int device_request_roaming(gw_rep_cmd_roaming_inform *infoData, int **out);
int device_roaming_result_inform(gw_rep_cmd_roaming_inform *infoData);

typedef struct  {
    char *gwToken;
    char *deviceID;
    char *deviceToken;
    char *andlinkToken;
}register_response;

//net work config
int search_gw(coap_context_t *ctx, int timeout);
int coap_ping(coap_context_t *ctx, char *ipaddr);
int get_network_config_info(coap_context_t *ctx, str gw_ip, char *deviceMac, char *deviceType);

coap_session_t* create_session(andlink_context *al_ctx, gateway_type_t gw_type);


#endif // !__DEVICE_CONTROL__

