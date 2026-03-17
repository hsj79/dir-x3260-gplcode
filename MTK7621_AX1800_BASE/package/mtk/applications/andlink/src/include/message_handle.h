#ifndef __MESSAGE_HANDLE__
#define __MESSAGE_HANDLE__

#include <coap/net.h>
#include <coap_server.h>
#include <cJSON.h>
#include "andlink.h"

typedef enum {
    WIFI_PARAMETER_SYNC = 0,
    WIFI_SWITCH = 1,
    RADIO_CONFIG = 2,
    WPS_CONTROL = 3

} gw_action_t;
//APCLI
#define DEV_2G "MT7915D11" //"mt7628"
#define DEV_5G "MT7915D12" //"mt7612"

#define APCLI_SITE_FILE_2G	"/tmp/apcli_site_info_2g"
#define APCLI_SITE_FILE_5G	"/tmp/apcli_site_info_5g"
#define RADIO_IF_2G "ra0"
#define RADIO_IF_5G "rax0"
#define APCLI_IF_2G "apcli0"
#define APCLI_IF_5G "apclix0"
#define WAN_IF_NAME	"eth1"
#define LAN_IF_NAME_NO_VLAN "eth0"
#define LAN_IF_NAME	"eth0.1 eth0.2 eth0.3 eth0.4"
/*
		 ======2G=====
		wireless.@wifi-iface[0]:ra0
		wireless.@wifi-iface[1]:ra1
		wireless.@wifi-iface[2]:ra2
		wireless.@wifi-iface[3]:ra3-->guest
		wireless.@wifi-iface[4]:ra4-->EasymeshBH
		wireless.@wifi-iface[5]:apcli0
		======5G=====
		wireless.@wifi-iface[6]:rax0
		wireless.@wifi-iface[7]:rax1
		wireless.@wifi-iface[8]:rax2
		wireless.@wifi-iface[9]:rax3-->guest
		wireless.@wifi-iface[10]:rax4-->EasymeshBH
		wireless.@wifi-iface[11]:apclix0
*/

#define WLAN_GUEST_INDEX_2G 3
#define WLAN_GUEST_INDEX_5G 9

typedef enum {
    DECRYPT_FAIL = -1,
    NO_NEED_DECRYPT = 0,
    DECRYPT_SUCCESS = 1
} msg_decrypt_status_t;

void hnd_post_qlink_netinfo(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_wifi_parm_sync(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_wifi_switch(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_radio_config(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_wps_control(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_mac_filter(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_reboot(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_led_control(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_roaming_config(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_roaming_inform_data(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_roaming_request(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_get_roaming_config(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_get_ap_config_info(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_get_uplink_status(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_get_sta_info(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_get_wifi_stats(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_get_qlink_querygw(coap_context_t *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_unbind(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_upgrade_fw(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);
void hnd_post_upgrade_fw_new(coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);

void hnd_post_qlink_searchack(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);

void hnd_post_qlink_addgw(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);

void hnd_post_qlink_search_device(
    coap_context_t  *ctx,
    struct coap_resource_t *resource,
    coap_session_t *session,
    coap_pdu_t *request,
    str *token,
    str *query,
    coap_pdu_t *response);

server_status_t getIntValue(int *out, cJSON *root, const char *key);
server_status_t getStringValue(char **out, cJSON *root, const char *key);
server_status_t getLongValue(long *out, cJSON *root, const char *key);

void freeStringPtrItem(char *item);
void freeIntPtrItem(int *item);

int handle_init(andlink_context *ctx);

#endif // !__MESSAGE_HANDLE__

