#ifndef __WIFI_SDK__
#define __WIFI_SDK__
#include "../server/request_parameter_info.h"
#include <coap/pdu.h>
#include <coap/net.h>
#include <coap/resource.h>
#include <andlink.h>
#include <device_control.h>
#include <coap/block.h>

typedef struct {
    coap_session_t *session;
    int message_id;
    andlink_context *al_ctx;
    uint8_t *token;
    size_t token_len;
    const char *uri;
    char isRespEncrypt;
} wifi_response_cb_arg;

#define WLAN_APPLY 0
#define GUEST_APPLY 1

typedef enum {
    ACTION_STATUS_FAILURE = -1,  /**< Excute wifi action fail. */
    ACTION_STATUS_SUCCESS = 0   /**< Excute wifi action success*/
} wifi_action_status_t;

//control
int wifi_parameter_sync(andlink_context *al_ctx, char *syncCode, gateway_request_parameter_sync_configurations_value *configArray, int configArraySize, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int wifi_switch(andlink_context *al_ctx, char *radio, int *enable, coap_session_t *session,int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int radio_config(andlink_context *al_ctx, char *radio, char *transmitPower, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int wps_control(andlink_context *al_ctx, char *radio, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int set_mac_filter(andlink_context *al_ctx, int *macFilterEnable, int *macFilterPolicy, char *macFilterEntries, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int reboot_device(andlink_context *al_ctx, char *controlType, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int led_control(char *deviceId, int *ledOnOff, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
//int device_search(andlink_context *al_ctx, char *searchKey, char *andlinkVersion, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri);

//for extend roaming part
int roaming_config(andlink_context *al_ctx, struct gw_rep_cmd_roaming_set *proam_set_info, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int roaming_data_inform(andlink_context *al_ctx, gw_rep_cmd_roaming_inform *proam_data_info, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri);
int roaming_result_inform(andlink_context *al_ctx, gw_rep_cmd_roaming_inform *proam_data_info, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri);
int roaming_request(andlink_context *al_ctx, gw_rep_cmd_roaming_inform *proam_data_info, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);

void send_wifi_excute_result(char ation, int result, wifi_response_cb_arg *arg);

//query
int get_ap_config(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int get_uplink_status(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int get_sta_info(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int get_wifi_stats(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int get_roaming_config(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);


int wifi_parameter_sync_uci(andlink_context *al_ctx,
                        char *syncCode,
                        gateway_request_parameter_sync_configurations_value *configArray,
                        int configArraySize,
                        coap_session_t *session,
                        int messageId,
                        uint8_t *token, size_t tokenLen,
                        const char *uri,
                        char isRespEncrypt);
int wifi_switch_uci(andlink_context *al_ctx, char *radio, int *enable, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int radio_config_uci(andlink_context *al_ctx, char *radio, char *transmitPower, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int wps_control_uci(andlink_context *al_ctx, char *radio, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int led_control_uci(char *deviceId, int *ledOnOff, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt);
int set_mac_filter_uci(andlink_context *al_ctx,int *macFilterEnable,int *macFilterPolicy,char *macFilterEntries,coap_session_t *session,int messageId,uint8_t *token,size_t tokenLen,const char *uri,char isRespEncrypt);
int roaming_config_uci(andlink_context *al_ctx,
                   struct gw_rep_cmd_roaming_set *proam_set_info,
                   coap_session_t *session,
                   int messageId,
                   uint8_t *token,
                   size_t tokenLen,
                   const char *uri,
                   char isRespEncrypt);
//enable/disable SoftAP
void softap_steup(andlink_context *al_ctx, bool enable);

void wifi_call_back(void *cmd);
void wifi_roaming_call_back(void *cmd);

/*get untils*/
char *get_radio_string(int mode);
char *get_security_mode_string(int mode);

#endif // !__WIFI_SDK__

