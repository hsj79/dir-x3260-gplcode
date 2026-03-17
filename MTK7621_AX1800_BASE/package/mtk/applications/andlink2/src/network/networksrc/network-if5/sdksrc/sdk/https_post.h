#ifndef HTTPS_POST_H
#define HTTPS_POST_H

 #include <stdio.h>
 #include <stdlib.h>
 #include <unistd.h>
 #include <string.h>
 #include <fcntl.h>
 #include <sys/stat.h>
 #include <sys/types.h>
 #include <sys/mman.h>
 #include <arpa/inet.h>
 #include <errno.h>
 #include <arpa/inet.h>
 #include <semaphore.h>
 #include <stdarg.h>
 #include <pthread.h>
 #include <signal.h>
 #include <time.h>
 #include <sys/param.h>
 #include <getopt.h>
 #include <math.h>
 //#include <curl/curl.h>

 #include "curl.h"
 #include "cJSON.h"
 //#include "https_adap.h"
 #include "log.h"
 #include "upDownloadFile.h"

#define CURL_SSL_SW 0 //1 开启 0 关闭
#define curl_printf debug_printf

#define CURL_BUF_MAX_LEN  1024
#define CURL_NAME_MAX_LEN 128
#define CURL_URL_MAX_LEN  128
#define TOKEN_MAX_LEN    128
#define DEVICEID_MAX_LEN 32
#define MQTT_CONNETC_URL 64
#define MQTT_USER_PASSWORD_LEN 32
#define FILE_VER_LEN        32
#define HTTPS_HEAD "https://"
#define ONLINE_GET_CGW_URL       "https://open.home.komect.com/espapi/m2m/rest/devices/cgw"
#define ONLINE_BOOTSTRAP_CGW_URL "/device/inform/bootstrap"
#define ONLINE_BOOT_CGW_URL      "/device/inform/boot"
#define ONLINE_chkUpgrade_CGW_URL  "https://fota.home.komect.com:4880/otapolicy/chkUpgrade"
#define DEBUG_chkUpgrade_CGW_URL   "https://112.13.96.205:4880/otapolicy/chkUpgrade"
#define ONLINE_chkdgs_CGW_URL      "http://anddgs.home.komect.com:18080/anddgs/chkdgs"
#define DEBUG_chkdgs_CGW_URL       "http://112.13.96.205:5080/anddgs/chkdgs"

#define MAX_KEY_LEN 	128
#define MAX_TOKEN_LEN	256
#define MAX_DEV_TYPE_LEN	    32
#define MAX_DEV_ID_LEN	        32
#define MAX_MACSTR_LEN	        32
#define MAX_FWSTR_LEN	        32
#define MAX_SWSTR_LEN			32					// 软件版本 字符串最大长度
#define MAX_PPPOE_LEN			32					// PPPOE账号 字符串最大长度
#define MAX_ADDRSTR_LEN			32					// IP地址 字符串最大长度
#define MAX_DEVENDOR_LEN		16					// 设备制造厂商 字符串最大长度
#define MAX_DEVMODEL_LEN		16					// 设备模型 字符串最大长度
#define MAX_UPLINK_LEN			16					// 上行链路类型 字符串最大长度
#define MAX_DEVSN_LEN			16					// DeviceSN 字符串最大长度
#define MAX_SYNCODE_LEN			16					// syncode 字符串最大长度


//#define USER_KEY  "User-key:CMHI-AN1202L"

/***************************test data*****************************************/
#define TESTMQTTURL     "tcp://172.18.38.15:61613"
//#define SSLURL      "ssl://cgw.komect.com:8883"
#define CLIENTID    "testcode"
#define SSLCLIENTID "CMCC-30103-045FA775B4CD"
#define PAYLOAD     "Hello World!"
#define USERNAME    "admin"
#define PASSWORD    "password"
#define SSLUSERNAME "deviceOfALC2018"
#define SSLPASSWORD "4kAVHkSjPNKzX1zE"

/************************************************************************/



#ifdef __cplusplus
extern "C" {
#endif




typedef enum
{
    CURL_METHOD_GET  = 1,
    CURL_METHOD_POST = 2,
}curl_method;

typedef struct curl_https_recv_buff
{
	char *data;
	size_t data_len;
}curl_https_recv_buff_t;

typedef enum         //if5 状态机
{
	IDLE = 0,
	UNREGISTERED  = 1,
	GETCGWURL = 2,
	REGISTERED = 3,
	ONLINE = 4,
	MQTTCONNECT = 5,
	//MQTTDISCONNECT = 6,
}if5_status_t;

typedef enum
{
	UNREG=0,                //  未注册
	RGEANDUNBIND = 1,      //     注册未绑定
	REGANDBIND = 2,        //    注册绑定
	REGISTRING =3,          // 注册中
}if5_register_status_t;  //if5 注册状态

typedef struct curl_https_post_st
{
	struct CURL *curl;
	struct curl_slist * header;

}curl_https_post_t;

typedef struct token_st
{
	char  gwToken_if5[TOKEN_MAX_LEN];
    char  deviceid_if5[DEVICEID_MAX_LEN];
	char  deviceToken_if5[TOKEN_MAX_LEN];
	char  andlinkToken_if5[TOKEN_MAX_LEN];
	//int  if5_status;
}token_st_t;

typedef struct Device_Status_st
{
	int cpuRate;
	int ramRate;
	int rssi;
}Device_Status_t;

typedef struct mqttAsync_connect_st
{
	char mqttUrl[MQTT_CONNETC_URL];
    char mqttClientId[DEVICEID_MAX_LEN];
	char mqttUser[MQTT_USER_PASSWORD_LEN];
	char mqttPassword[MQTT_USER_PASSWORD_LEN];
	int mqttKeepalive;
}mqttAsync_connect_t;


typedef struct chkUpgrade_response_st
{
	int enableInform;
	char version[FILE_VER_LEN];
	int  Size;
	char versionType[FILE_VER_LEN];
	char downloadUrl[CURL_URL_MAX_LEN];
}chkUpgrade_response_t;

typedef struct chkdgs_response_st
{
	int respCode;
	char logUrl[CURL_URL_MAX_LEN];
	int  logTime;
} chkdgs_response_t;


void initStoreMessage();
void if5_register_message_clean();

int if5_https_set_cgw_json_data(struct curl_https_recv_buff *in );
int if5_https_set_bootstrap_json_data(struct curl_https_recv_buff *in);
int if5_https_set_bootstrap_json_data(struct curl_https_recv_buff *in);


int if5_https_post_cgw_url();          // get cloud gw address
int if5_https_post_bootstrap();   //register to cloud gw platform
int if5_https_post_boot();         //online cloud gw platform

int getIf5RegisterStatus();
int setUserRegisterMessage(char * userkey,char * gwAddress);
void saveGwAddrss2(char * gwAddress);
int getGwAddress2(char * gwAddress);
void saveUserkey(char * userkey);
int getUserkey(char * userkey);
int if5_https_get_cgw_json_data(char* data);
int if5_https_get_bootstrap_json_data(char* data);
int if5_https_get_boot_json_data(char * data);

int firmwareUpgrade(char * localPath);

int getCfgPath(char *cfgPath);


char * getUserKeyStr();
char * getIF5DeviceId();
int getDeviceStatus(struct Device_Status_st *status_t);


#ifdef __cplusplus
}

#endif

#endif

