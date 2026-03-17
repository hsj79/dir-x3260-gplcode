#ifndef __if5requesthnd__ 
#define __if5requesthnd__
#include <if5_session.h>
#include "../server/request_parameter_info.h"

/*request handler struct*/
//typedef request_handler_node_t if6_resuest_handler;
typedef enum {
    IF5_STATUS_SUCCESS = 0,  /**< Client get failure response content. */
    IF5_RECV_SUCCESS = 1,   /**< Client get success response content*/
    IF5_AUHT_FAIL=1000,
    IF5_INVALID_ARGUMENT = 1001,/*exist not support input parameter*/
    IF5_LACK_ARGUMENT = 1002,/*lack of input parameter*/
    IF5_INVALID_VALUE = 1003,
    IF5_INVALID_COMMAND = 1004,
    IF5_FILE_TRANS_COMPLETE = 2000,
    IF5_FILE_UPGRADE_SUCC = 2001,
    IF5_FILE_TRANSFERRING = 2002,
    IF5_FILE_INTERRUPT = 2003,
    IF5_UNKNOW_ERROR = 9999
} if5_respcode_status_t;


typedef struct {
    andlink_context *al_ctx;
    int respCode;
    char *if5_payload;
} if5_wifi_response_cb_arg;



typedef struct {
    const char *eventType;
    const char *deviceId;
    const char *timestamp;
    const char *resp_code;
    const char *resp_cont;
} if5_special_comm_rsp_key;

typedef struct {
    char *eventType;
    char *deviceId;
    char *timestamp;
    char *resp_cont;
    int resp_code;
} if5_special_comm_rsp_value;

/*timer task key-value struct*/
typedef struct {
    const char *operation;
    const char *taskid;
    const char *timeoffset;
    const char *week;
    const char *enable;
    const char *action;
    const char *timeoffset2;
    const char *index;
} if5_spec_timertask_key;

typedef struct {
    char *Opertion;
    char *TaskId;
    char* Action;
    int  week;
    int enable;
    int Index;
    long TimeOffset;
    long TimeOffset2;
} if5_spec_timertask_value;

/*devicelimit key-value struct*/
typedef struct {
    const char *devices;
    const char *devicemac;
    const char *rx_rate;
    const char *tx_rate;
} if5_spec_devicelimit_key;

/*device limit struct*/

typedef struct device_limit_item if5_spec_devicelimit_item;
typedef struct device_limit if5_spec_devicelimit_value;


typedef struct if5_req_rsp_eventType_node_t {
    char *req_eventType;
    char *rsq_eventType;
}if5_req_rsp_eventType;


/********************************************Handler API********************************************/
/*
void if6_send_wifi_excute_result(char ation, int result, if6_wifi_response_cb_arg *arg);
void if6_wifi_call_back(void *cmd);
void if6_send_synchronous_error_result(char *ID);
int if6_wifi_parameter_sync(andlink_context *al_ctx, char *syncCode,
                        gateway_request_parameter_sync_configurations_value *configArray,
                        int configArraySize, char *ID);

*/
/*********************************************Set API**********************************************/
/*xcontrol*/
void if5_hnd_set_wifi_parm_sync(char *func_name, char *payload);
void if5_hnd_set_wifi_switch(char *func_name, char *payload);
void if5_hnd_set_radio_config(char *func_name, char *payload);
void if5_hnd_set_wps_control(char *func_name, char *payload);
void if5_hnd_set_mac_filter(char *func_name, char *payload);
void if5_hnd_set_reboot(char *func_name, char *payload);
void if5_hnd_set_led_control(char *func_name, char *payload);
void if5_hnd_set_roaming_config(char *func_name, char *payload);
void if5_hnd_set_timertask(char * func_name, char * payload);
void if5_hnd_set_devicelimit(char * func_name, char * payload);
void if5_hnd_set_upgrade_fw(char *func_name, char *payload);
void if5_hnd_set_unbind(char *func_name, char *payload);
/*query*/
void if5_hnd_get_ap_config_info(char *func_name, char *payload);
void if5_hnd_get_uplink_status(char *func_name, char *payload);
void if5_hnd_get_sta_info(char *func_name, char *payload);
void if5_hnd_get_wifi_stats(char *func_name, char *payload);
void if5_hnd_get_all_devicelimit(char *func_name, char *payload);
void if5_hnd_get_all_timertask(char *func_name, char *payload);

/*downwad_error_rsp*/
void if5_hnd_dnward_err_rsp(char *func_name, char *payload);

#endif
