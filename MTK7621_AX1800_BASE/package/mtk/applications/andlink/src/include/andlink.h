#ifndef __AND_LINK__
#define __AND_LINK__

#include <coap/str.h>
#include <coap/net.h>
#include <coap/coap_session.h>
#include "../../nvram/nvram.h"
#include <arpa/inet.h>
#include <stdbool.h>
#include <wifi.h>

#define UDP_DAT_ENC 

#define ANDLINK_VERSION "andlink_v25_20180831"

//#define V25_DEV
#define TW_SET_UCICFG

//for simulator debug locally ==>
#define SIMULATOR_DEBUG 0
#define IF6_SIMULATOR_DEBUG 0

//用于检测if3或if6的心跳timmer是否被清零
#define TIMMER_DEBUG 0

#define ANDLINK_MODE_NONE "None"
#define ANDLINK_MODE_HGW "HGW"
#define ANDLINK_MODE_CGW "CGW"

#define ANDLINK_STATUS_NONE "0"
#define ANDLINK_STATUS_ONLINE "1"
int if3_isonline;


//for simulator debug locally <==

#define GW_V2 2
#define GW_V3 3

//typedef int bool;
//#define true 1  
//#define false 0

typedef enum {
    HGW = 0, //home gateway
    CGW      //cloud gateway
}gateway_type_t;


typedef enum {
    IF3 = 0,
    IF6,
    IF5
}if_type_t;


typedef struct {
    coap_context_t *ctx;
    char *deviceID;
    char *deviceMac;
    char *deviceToken;
    char *productToken;
    char *andlinkToken;
    char *gwToken;
    char *deviceType;
    char *firmVersion;
    char *swVersion;
    char *localIPAddr;
	char *PPPOEuser;
    str   gwip;

    unsigned int workingmode;//v2.5 spec

    char *deviceVendor;
    char *deviceModel;
    char *deviceSn;
	int FlashSize;
	int RamSize;
	int CPUOccupancyRate;
	int RamOccupancyRate;
    char *apUplinkType;
    int radio5;
    char *syncCode;

    char *SSID;
    char *password;
    char *encrpt;
    int channel;

    int crypto;//1:encrypt message; 0: plaint
    unsigned long long crypto_key;

    unsigned int heart_beat_interval;

    //cloud gateway
    char *userKey;
    char *cgw_ipaddr;
    char *cgw_port;
    char *cgw_gwaddress2;

    gateway_type_t current_gw;

    unsigned char linktype; //1:ethernet, 0: wireless

    bool connect_dhcp_srv;
    
    coap_session_t *session;

    /*****************************if6****************************/
    struct sockaddr *des;
    char *if6_devrnd;
    unsigned int if6_udp_crypto;//1:encrypt message; 0: plaint
    unsigned int if6_tcp_crypto;//1:encrypt message; 0: plaint
    unsigned char *if6_tcp_checksn;/*key*/
    unsigned char *if6_udp_checksn;
    unsigned char *if6_crypto_key;
    char challengecode[16];
    char *if6_messageserver;
    unsigned short if6_messageport;
    char *if6_serverip;
    unsigned short if6_udp_serverport;
    unsigned short if6_tcp_serverport;
    unsigned char *if6_plugin_key;

    //upgrade FW
    char *fileMode;
    char *fileUrl;
    char *fileType;
    int downMode;
    /*****************************if5****************************/
    unsigned char is_app_in;/*app search flag*/
    unsigned char is_softap_enable;
    unsigned char is_dhcpserver_enable;
    unsigned char is_bind;
    char *if5_cgw_ip;
    char *if5_cgw_port;
    char *if5_cgw_address2;
    char *if5_gwToken;
    char *if5_deviceId;
    char *if5_deviceToken;
    char *if5_andlinkToken;
    char *if5_userKey;
    char *if5_mqtturl;
    char *if5_mqttclientid;
    char *if5_mqttuser;
    char *if5_mqttpassword;
    char *if5_mqtt_up_topic;
    char *if5_mqtt_dn_topic;
    char *if5_open_url;/*auto register*/
    char *if5_open_key;
    unsigned int if5_keepalive;
    /******************************end**************************/
    char *datpath24G;
    char *datpath5G;
    char *platform;
    char *crontabfile;

    /*wifi device struct*/
    wifi_table *wtbl;
} andlink_context;


//放装零配置功能，用于获取andlink相关的注册状态文件
#define ANDLINK_ZERO_CONFIG_STATUS_FILE "/tmp/andlink_zero_config_status"
#define SetZeroConfigStatus(code) \
{ \
	char szStrCmd[64] = {0}; \
	snprintf(szStrCmd, sizeof(szStrCmd), "echo %d > %s", code, ANDLINK_ZERO_CONFIG_STATUS_FILE); \
	printf("[%s() - %d]set pppoe zero config status, code = %d, str = %s\n", __FUNCTION__, __LINE__, code, #code); \
	system(szStrCmd); \
}

//放装零配置功能，定义返回码，与infocgi.c中的对应
typedef enum {
	DEFAULT_CONFIGURATION_SUCC,
	AUTH_FAILED_SET,
	BRIDGE_MODE_FAILED,
	SN_ERROR,
	REGISTER_IS_RUNNING,
	OVER_LIMIT,
	SETTING_DEFAULT_CONFIGURATION,
	DEFAULT_CONFIGURATION_FAILED,
	AUTH_FAILED_GET,
	PPPOE_FAILED,
	GETTING_WAN_ADDRESS,
	GETTING_ADDRESS_FAILED,
	REGISTERING_INTELLIGENT_PLATFORM,
	REG_AND_SERVICE_SUCC,
	INTELLIGENT_PLATFORM_NORMAL_ERROR,
	INTELLIGENT_PLATFORM_AUTH_SUCC,
	INTELLIGENT_PLATFORM_AUTH_FAILED,
	RE_REGISTERING_INTELLIGENT_PLATFORM,
	INTELLIGENT_PLATFORM_REGISTER_TO_ANOTHER_SERVER
};

#endif // !__AND_LINK__

