#ifndef __RESPONSE_DATA_INFO__
#define __RESPONSE_DATA_INFO__

/************************************************************************************************************/
/* response data :: for gateway reruest ap config info query begin*/

//first level parameter
typedef struct {
    const char *deviceId_key;
    const char *data_key;
} wifi_response_config_info_key;

//second level parameter
typedef struct {
    const char *hardwareVersion_key;
    const char *softwareVersion_key;
    const char *workingMode_key;
	const char *FlashSize_key;
	const char *RamSize_key;
	const char *CPUOccupancyRate_key;
	const char *RamOccupancyRate_key;
    const char *upTime_key;
    const char *macFilterEnable_key;
    const char *macFilterPolicy_key;
    const char *macFilterEntries_key;
    const char *LEDOnOff_key;
    const char *roamingSwitch_key;
	const char *roamingRssi24g_key;
	const char *roamingRssi5g_key;
    const char *syncCode_key;
    const char *radios_key;
    const char *configurations_key;
} wifi_response_config_info_data_key;

//thd level parameter
typedef struct {
    const char *radio_key;
    const char *enable_key;
    const char *transmitPower_key;
    const char *channel_key;
} wifi_response_config_info_radio_key;

//thd level parameter
typedef struct {
    const char *radio_key;
    const char *index_key;
    const char *enable_key;
    const char *ssid_key;
    const char *securityMode_key;
    const char *pwd_key;
    const char *maxAssociateNum_key;
    const char *ssidAdvertisementEnabled_key;
} wifi_response_config_info_configurations_key;


/* response data :: for gateway reruest ap config info query end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* response data :: for gateway reruest ap uplink status query begin*/

//first level parameter
typedef struct {
    const char *deviceId_key;
    const char *data_key;
} wifi_response_uplink_status_key;

//second level data parameter
typedef struct {
    const char *uplinkType_key;
    const char *macAddress_key;
    const char *radio_key;
    const char *ssid_key;
    const char *channel_key;
    const char *noise_key;
    const char *SNR_key;
    const char *RSSI_key;
    const char *rxRate_key;
    const char *txRate_key;
    const char *rxRate_rt_key;
    const char *txRate_rt_key;
    const char *IPAdress_key;
} wifi_response_uplink_status_data_key;

/* response data :: for gateway reruest ap uplink status query end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* response data :: for gateway reruest STAInfo query begin*/

//first level parameter
typedef struct {
    const char *deviceId_key;
    const char *data_key;
} wifi_response_staInfo_key;

//second level data parameter
typedef struct {
    const char *devices_key;
} wifi_response_staInfo_data_key;

typedef struct {
    const char *macAddress_key;
    const char *vMacAddress_key;
    const char *uptime_key;
    const char *radio_key;
    const char *SSID_key;
    const char *RSSI_key;
    const char *rxRate_key;
    const char *txRate_key;
    const char *rxRate_rt_key;
    const char *txRate_rt_key;
} wifi_response_staInfo_devices_key;

/* response data :: for gateway reruest STAInfo query end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* response data :: for gateway reruest WiFiStatus query begin*/

//first level parameter
typedef struct {
    const char *deviceId_key;
    const char *data_key;
} wifi_response_wifi_status_key;

//second level data parameter
typedef struct {
    const char *sta_key;
} wifi_response_wifi_status_data_key;

typedef struct {
    const char *radio_key;
    const char *index_key;
    const char *SSID_key;
    const char *totalBytesSent_key;
    const char *totalBytesReceived_key;
    const char *totalPacketsSent_key;
    const char *totalPacketsReceived_key;
    const char *errorsSent_key;
    const char *errosReceived_key;
    const char *discardPacketsSent_key;
    const char *discardPacketsReceived_key;
} wifi_response_wifi_status_subSta_key;

/* response data :: for gateway reruest WiFiStatus query end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* response data :: for search device begin*/

typedef struct {
    const char *searchAck_key;
    const char *andlinkVersion_key;
    const char *deviceType_key;
} wifi_response_search_device_key;

/* response data :: for search device end*/
/************************************************************************************************************/


/************************************************************************************************************/
/* response data :: for querygw begin*/

typedef struct {
    const char *gwList_key;
    const char *gwType_key;
    const char *gwAddress_key;
    const char *gwToken_key;
} wifi_response_querygw_key;

/* response data :: for querygw end*/
/************************************************************************************************************/


typedef struct {
    const char *resp_code;
    const char *resp_cont;
} wifi_response_common_key;

//wifi_response_common_key wfRespCommKey = { "respCode","respCont" };

#endif // !__RESPONSE_DATA_INFO__