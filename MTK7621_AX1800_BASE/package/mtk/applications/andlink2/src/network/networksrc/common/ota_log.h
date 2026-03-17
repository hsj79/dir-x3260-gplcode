#include <stdbool.h>
#include <stdio.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#if 0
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
#define ONLINE_chkdgs_CGW_URL      "http://anddgs.home.komect.com:8080/anddgs/chkdgs"
#define DEBUG_chkdgs_CGW_URL       "http://112.13.96.205:5080/andfiles/anddgs/chkdgs"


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
#endif


extern int firstboot_if3;
extern int firstboot_if5;
extern int auto_flag;

typedef struct Time_Status_st
{
	int connectTime;
	int onlineTime;
	int bind;
}Time_Status_t;

void seconds_sleep(unsigned seconds);

extern size_t if5_https_post_recv_data(void *buffer, size_t size, size_t nmemb, void *userdata);

int if5_https_post_chkUpgrade(); //OTA auto check upgrade
int	if5_http_post_chkdgs(); //log diagnose

int if5_https_get_chkUpgrade_json_data(char * data);
int if5_https_get_chkdgs_json_data(char * data);
//int chkUpgrade_action(struct curl_https_recv_buff *in);
//int chkdgs_action(struct curl_https_recv_buff *in);

void chkdgs_handle();
void chkUpgrade_handle();
int chkUpgrade_start();
int chkdgs_start();

extern int QlinkGatewayDeviceData(bool isCrypt,char *key, char *eventType, int respCode, char *respCont);
int event_xdata_file(int respCode,char* respCont);

int saveTimeStatus(char *status);
int SelfDetect(char *data);
int LogSwitch_start(int *logTime);
void LogSwitch_handle(void *arg);
int mergeLogFiles(char *localPath);


