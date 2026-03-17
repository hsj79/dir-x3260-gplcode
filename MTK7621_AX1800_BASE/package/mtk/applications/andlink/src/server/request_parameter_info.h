#ifndef __REQUEST_PARAMETER_INFO__
#define __REQUEST_PARAMETER_INFO__

/************************************************************************************************************/
/* gateway reruest parameter sync parameter definition begin*/
typedef struct {
    const char *RPCMethod_key;
    const char *ID_key;
}gateway_request_parameter_IF6_key;

typedef struct {
    const char *deviceId_key;
    const char *data_key;
	const char *function_key;
} gateway_request_parameter_sync_key;

typedef struct {
    const char *syncCode_key;
    const char *configuration_key;
} gateway_request_parameter_sync_data_key;

typedef struct {
    const char *radio_key;
    const char *index_key;
    const char *enable_key;
    const char *ssid_key;
    const char *securityMode_key;
    const char *pwd_key;
    const char *channel_key;
    const char *maxAssociateNum_key;
    const char *ssidAdvertisementEnabled_key;
} gateway_request_parameter_sync_configurations_key;

typedef struct {
    const char *sync_code;
    const char *configuration;
} wifi_sync_data_content;

typedef struct {
    char *radio_value;
    int  *index_value;
    int  *enable_value;
    char *ssid_value;
    char *securityMode_value;
    char *pwd_value;
    int *channel_value;
    int *maxAssociateNum_value;
    int *ssidAdvertisementEnabled_value;
} gateway_request_parameter_sync_configurations_value;

/* gateway reruest parameter sync parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* app reruest search device definition begin*/

typedef struct {
    const char *searchKey_key;
    const char *andlinkVersion_key;
} search_device_key;

/* app reruest search device definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gw response asynchronous result for the searchgw action of device definition begin*/

typedef struct {
    const char *searchAck_key;
    const char *andlinkVersion_key;
} searchgw_ack_key;

/* gw response asynchronous result for the searchgw action of device definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gw/app notify device netinfo definition begin*/

typedef struct {
    const char *SSID_key;
    const char *password_key;
    const char *encrypt_key;
    const char *channel_key;
    const char *CGW_key;
} notify_netinfo_key;

//extra info for app
typedef struct {
    const char *user_key;
    const char *gwAddress_key;
    const char *gwAddress2_key;
} notify_netinfo_CGW_key;

/* gw/app notify device netinfo definition end*/
/************************************************************************************************************/



/************************************************************************************************************/
/* gateway request wifi switch parameter definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_wifi_switch_key;

typedef struct {
    const char *radio_key;
    const char *enable_key;
} gateway_request_wifi_switch_data_key;

/* gateway request wifi switch parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request radio config parameter definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_radio_config_key;

typedef struct {
    const char *radio_key;
    const char *transmitPower_key;
} gateway_request_radio_config_data_key;

/* gateway request radio config parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request WPS control parameter definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_wps_control_key;

typedef struct {
    const char *radio_key;
} gateway_request_wps_control_data_key;

/* gateway request WPS control parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request MAC filter parameter definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_mac_filter_key;

typedef struct {
    const char *MacFilterEnable_key;
    const char *MacFilterPolicy_key;
    const char *MacFilterEntries_key;
} gateway_request_mac_filter_data_key;

/* gateway request MAC filter parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request device reboot definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_device_reboot_key;

typedef struct {
    const char *ControlType_key;
} gateway_request_device_reboot_data_key;

/* gateway request device reboot parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request led control definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_led_control_key;

typedef struct {
    const char *LEDOnOff_key;
} gateway_request_led_control_data_key;

/* gateway request led control parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request roaming config definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_roaming_config_key;

typedef struct {
    const char *RoamingSwitch_key;
    const char *LowRSSI2Point4G_key;
	const char *LowRSSI24G_key;
    const char *LowRSSI5G_key;
    const char *LowQOS_key;
    const char *DetectPeriod_key;
    const char *RSSISwitchDelta_key;
    const char *DismissTime_key;
} gateway_request_roaming_config_data_key;

typedef struct {
    const char *PacketLoss_key;
    const char *RetryRatio_key;
    const char *XIndex_key;
} gateway_request_roaming_config_Qos_key;

struct gw_rep_low_qos_set {
    unsigned int pkt_loss;/*default 10%*/
    unsigned int retry_ratio;/*default 10%*/
    unsigned int xindex;/*extend for vender*/
};

struct gw_rep_cmd_roaming_set {
    unsigned char RoamingSwitch;
    char LowRSSI2G;
    char LowRSSI5G;
    struct gw_rep_low_qos_set LowQOS;
    unsigned int DetectPeriod;/*default 30000 ms*/
    unsigned char RSSICheckDelta; /*default 30 dbm*/
    unsigned int DismissTime;/*default 5000 ms*/
};

/* gateway request roaming config parameter definition end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* gateway request device unbind definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *childDeviceId_key;
} gateway_request_unbind_key;

/* gateway request unbind parameter definition end*/
/************************************************************************************************************/



/************************************************************************************************************/
/* gateway request upgrade firmware definition begin*/

typedef struct {
    const char *deviceId_key;
    const char *childDeviceId_key;
    const char *fileMode_key;
    const char *fileType_key;
    const char *fileUrl_key;
    const char *downMode_key;
} gateway_request_upgrade_key;

/* gateway request upgrade firmware definition end*/
/************************************************************************************************************/


/* common key*/
typedef struct {
    const char *deviceId_key;
    const char *data_key;
} gateway_request_parameter_common_key;

#endif // !__REQUEST_PARAMETER_INFO__
