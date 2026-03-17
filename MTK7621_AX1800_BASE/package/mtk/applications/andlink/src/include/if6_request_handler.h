#ifndef __if6requesthnd__ 
#define __if6requesthnd__
#include <if6_session.h>
#include "../server/request_parameter_info.h"

/*request handler struct*/
typedef request_handler_node_t if6_resuest_handler;

typedef struct {
    andlink_context *al_ctx;
    char *ID;
    int respCode;
} if6_wifi_response_cb_arg;


/********************************************Handler API********************************************/
void if6_send_wifi_excute_result(char ation, int result, if6_wifi_response_cb_arg *arg);
void if6_wifi_call_back(void *cmd);
void if6_send_synchronous_error_result(char *ID);
int if6_wifi_parameter_sync(andlink_context *al_ctx, char *syncCode,
                        gateway_request_parameter_sync_configurations_value *configArray,
                        int configArraySize, char *ID);


/*********************************************Set API**********************************************/
/*wifi parameter sync*/
void if6_hnd_set_wifi_parm_sync(char *rpc_method, char *payload);
void if6_hnd_set_wifi_switch(char *rpc_method, char *payload);
void if6_hnd_set_radio_config(char *rpc_method, char *payload);
void if6_hnd_set_wps_control(char *rpc_method, char *payload);
void if6_hnd_set_mac_filter(char *rpc_method, char *payload);
void if6_hnd_set_reboot(char *rpc_method, char *payload);
void if6_hnd_set_led_control(char *rpc_method, char *payload);
void if6_hnd_set_roaming_config(char *rpc_method, char *payload);
void if6_hnd_set_unbind(char *rpc_method, char *payload);
void if6_hnd_set_upgrade_fw(char *rpc_method, char *payload);

/*********************************************Get API**********************************************/
void if6_hnd_get_ap_config_info(char *rpc_method, char *payload);
void if6_hnd_get_uplink_status(char *rpc_method, char *payload);
void if6_hnd_get_sta_info(char *rpc_method, char *payload);
void if6_hnd_get_wifi_stats(char *rpc_method, char *payload);

/*********************************************PUBLIC API**********************************************/

int if6_handler_init();
extern int uci_clear_andlink();
extern char *get_security_mode_string_uci(char *mode);
#endif
