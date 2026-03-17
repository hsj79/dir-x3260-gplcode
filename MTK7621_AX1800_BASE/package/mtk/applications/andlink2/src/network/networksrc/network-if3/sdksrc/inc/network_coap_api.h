#ifndef QLINK_API_C_H_
#define QLINK_API_C_H_
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "debug.h"
#include"cJSON.h"

#if __cplusplus
extern "C"
{
#endif



/**********andlink****************************/
typedef int (*onReceiveResponse)(unsigned char* body, char*respCont,int len, int cmdType);
extern onReceiveResponse RecvDataHandle;

//设置上网通道的回调
void Qlink_setReciveInternetChannelCallback(onReceiveResponse _callback);

/************组网****************************/
typedef int (*AP_ReceiveResponse)(unsigned char* body,unsigned char**respCont,int len, int cmdType);
extern AP_ReceiveResponse AP_RecvDataHandle;
//组网回调接收
void APContrl_CallBack(AP_ReceiveResponse func);

// added by zyd
typedef enum _AP_cmcc_control{
    AP_CONTROL_WiFiParameterSync=1,
    AP_CONTROL_WiFiSwitch=2,
    AP_CONTROL_RadioConfig=3,
    AP_CONTROL_WPS=4,
    AP_CONTROL_MacFilter=5,
    AP_CONTROL_Reboot=6,
    AP_CONTROL_LEDControl=7,
    AP_CONTROL_RoamingConfig=8,

    AP_QUERY_ApConfigInfo=9,
    AP_QUERY_UpLinkStatus=10,
    AP_QUERY_STAInfo=11,
    AP_QUERY_WiFiStats=12,

    AP_UNBIND=13,
    AP_FILE=14,
}AP_CONTROL;


int startCoapServer(char *optionstr);

int stopCoapServer(void);



#if 0
/*****************************************************************************/
const char* Qlink_GetVersion();

//返回隐藏wifi的ssid
const char* Qlink_GetHiddenSSID();

//获取隐藏SSID的密码
const char* Qlink_GetHiddenSSIDPWD();

// 返回网关的IP地址
const char* Qlink_FindGatewayIP();

/*加入隐藏ssid后(ssid:CMCC-QLINK pwd:sD5fH%9k),调用此方法*/
int Qlink_notifyGatewayJoinBoot(const char* deviceId, const char* deviceType, const char* ipAddress);

//消息接收服务接口
int Qlink_StartCoapServer();

//应答网关的请求
int Qlink_ackQlinkNetinfo(const char* deviceId);

//发送原始的coap请求接口
int Qlink_SendCaopRequest(const char* coapurl, const char *option, const char *data,const int flags,char *deviceType,  char ** response, int *len);
int Qlink_SendCaopUdpRequest(const char* url, const char *opt, const char *data, char ** response, int *len);
int Qlink_SendCaopping(const char* url, const char *opt, const char *data, char ** response, int *len);

int Qlink_ParseResponse(char *url, char *data);
#endif

//add by
typedef enum _cmcc_run_status{
	CMCC_RUN_STATUS_IDLE = -1,
	CMCC_RUN_STATUS_GETTING_IP = 0,//拿到 Server ip  5.3.2
	CMCC_RUN_STATUS_RESGITER = 1,//网关 注册成功           6.2.1
	CMCC_RUN_STATUS_ONLINE = 2,//网关 上线成功             6.2.3
	CMCC_RUN_STATUS_SEND_DATA = 3,//通信阶段             6.2.6   ??
	CMCC_RUN_STATUS_HEART = 4,//coap心跳使用             6.2.5

	CMCC_RUN_STATUS_CONTROL = 6,//control 回复         6.2.7    7.3.2(细分1-8)
	CMCC_RUN_STATUS_DATA = 7,//平台查询设备属性              6.2.8    7.3.3
	CMCC_RUN_STATUS_FILE = 8,//平台操作网关升级              6.2.10   7.3.4
	CMCC_RUN_STATUS_UNBIND = 9,//平台解绑设备              6.2.9    7.3.5

	CMCC_RUN_STATUS_SEARCHGW = 5,//searchgw 回复       5.3.7
	CMCC_RUN_STATUS_ADDGW = 10,//平台通知设备有其他网关存在                5.3.8
	CMCC_RUN_STATUS_SEARCH = 11,//app或网关发现设备         5.3.3
	CMCC_RUN_STATUS_NETINFO = 12,//netinfo接口返回       5.3.5
	CMCC_RUN_STATUS_QUERY = 13,//query 查询网关列表        5.3.9
	CMCC_RUN_STATUS_STOP = 14,

    CMCC_RUN_STATUS_LOG =15,                       //日志开关操作
    CMCC_RUN_STATUS_SELFDETECT=16,                 //设备自检接口
    CMCC_RUN_STATUS_ENHANCE=17                     //查找广播接口增强
}CMCC_RUN_STATUS;

void SetQlinkCmccRunStatus(CMCC_RUN_STATUS state);
int GetQlinkCmccRunStatus(void);


/************************************************/
#define QLINK_COAP							"coap://"
#define QLINK_COAP_SERIP       			"coap://192.168.1.1:5683"
#define QLINK_COAP_SEARCHGW				"/qlink/searchgw"//"/basic/searchgw"
#define QLINK_COAP_SEARCHACK				"/basic/gwinform"//"/qlink/searchack"
#define QLINK_COAP_ACK         			"/qlink/ack"
#define QLINK_COAP_REQUEST     			"/qlink/request"
#define QLINK_COAP_SUCESS      			"/qlink/success"
#define QLINK_COAP_DEVICE_REGISTER 		"/device/inform/bootstrap"
#define QLINK_COAP_DEVICE_REGISTER_REMOTE 	"/device/inform/bootstrap?user_key="	//"/device/inform/bootstrap?user_key:"
#define QLINK_COAP_BOOT        			"/device/inform/boot"
#define QLINK_COAP_OFFLINE     			"/device/inform/offline"
#define QLINK_COAP_HEARTBEAT   				"/device/inform/heartbeat"
#define QLINK_COAP_DATA        				"/device/inform/data"
#define QLINK_COAP_DEV_CONTROL				"/device/command/Control"
#define QLINK_COAP_DEV_QUERY				"/device/command/data"
#define QLINK_COAP_DEV_UNBIND				"/device/command/unbind"
#define QLINK_COAP_DEV_UPGRADE				"/device/command/upgrade"
#define QLINK_COAP_DEV_REGPUSH				"/qlink/regist"

#define QLINK_PORT_STR         		"5683"



#endif /*QLINK_API_C_H_*/
