#ifndef __COMMON_H
#define __COMMON_H

#include <stdbool.h>
#include "log.h"
#include"cJSON.h"
#include <pthread.h>

//宏定义布尔类型
#define BOOL int

#ifndef TRUE
#define TRUE 	1
#endif

#ifndef FALSE
#define FALSE	0
#endif

#ifndef SUCCESS
#define SUCCESS 0
#endif

#ifndef ERROR
#define ERROR 	-1
#endif

#define LOCAL_MODE	0
#define CGW_MODE 	1

#define SEARCH_GW_MAX_TIME 3
#define SEARCH_GW_INTERVAL 5	                //5s

#define AP_STOP_DEFAULT_TIMEOUT 15 	            //min
#define MAX_BOOTSTRAP_INTERVAL (30*60)          //30 min

#define ANDLINK_VER	"V3"

#define DEF_gServerIp "192.168.1.1"             //DEF_GW_ADDR
#define DEF_COAP_PORT 5683

//#define DBG_PRINT printf
//#define DBG_PRINT(ftm, ...)

#define NETWOKR_MODE_WIRED		1
#define NETWOKR_MODE_WIRELESS	2

#define WIFI_OPT_START		    1
#define WIFI_OPT_STOP		    2

#define MAX_KEY_LEN 	        128
#define MAX_TOKEN_LEN	        256

#define MAX_DEV_TYPE_LEN	    32
#define MAX_DEV_ID_LEN	        32
#define MAX_MACSTR_LEN	        32
#define MAX_FWSTR_LEN	        32
#define MAX_SWSTR_LEN			32				// 软件版本 字符串最大长度
#define MAX_PPPOE_LEN			32				// PPPOE账号 字符串最大长度
#define MAX_ADDRSTR_LEN			32				// IP地址 字符串最大长度
#define MAX_DEVENDOR_LEN		16				// 设备制造厂商 字符串最大长度
#define MAX_DEVMODEL_LEN		16				// 设备模型 字符串最大长度
#define MAX_UPLINK_LEN			16				// 上行链路类型 字符串最大长度
#define MAX_DEVSN_LEN			16				// DeviceSN 字符串最大长度
#define MAX_SYNCODE_LEN			16				// syncode 字符串最大长度
#define CRYPT_BUF_MAX_LEN       2048            // crypt 加密字符串最大长度
#define MAX_PROVINCE_LEN        16              // provCode 省份码字符串最大长度   

#define MAX_CMEI_LEN			16					// CMEI 字符串最大长度
//if3 状态机    
typedef enum{
    CMCC_CREATE=1,
    CMCC_WIRED=2,
    CMCC_WIRELESS=3,
    CMCC_FALSE=4,
    CMCC_BOOTSTRAP=5,
    CMCC_BOOT=6,
    CMCC_ONLINE=7,
    CMCC_CLOSE=0,
}if3_status_t;

extern bool dbg_print_flag;                     // DBG_PRINT 开关
extern bool isIF3Running;                       // IF3运行标志位
extern if3_status_t if3_status ;                //if3 服务线程状态

extern pthread_t if3_thread_id;                 //if3 服务线程
extern pthread_t if3_HR_thread_id;              //if3 心跳线程

extern unsigned char g_netWorkMode;             //有线，无线
extern unsigned char g_gwMode;                  //本地网关（有线、无线），云网关
extern char g_SoftAPMode;
extern char g_IsReg;

extern int g_waitNetInfoSem;

extern char deviceIp[MAX_ADDRSTR_LEN];          //设备的ip地址 192.168.1.111
extern char gServerIp[MAX_ADDRSTR_LEN];         //gwAddress
extern char g_devBroadcastIpAddr[MAX_ADDRSTR_LEN];

//5.3.2 gw
extern char g_remoteAddrStr[MAX_ADDRSTR_LEN];

//6.2.1 bootstrap 请求
extern char g_eth_mac[MAX_MACSTR_LEN];          // 设备MAC地址
extern char g_deviceType[MAX_DEV_TYPE_LEN] ;    // 设备类型
extern char g_firmwareVersion[MAX_FWSTR_LEN] ;  // 固件版本
extern char g_softwareVersion[MAX_SWSTR_LEN] ;  // 软件版本
extern char g_deviceIp[MAX_ADDRSTR_LEN] ;       // 设备的ip地址
extern char g_productToken[MAX_TOKEN_LEN] ;

//bootstrap 响应
extern char deviceToken[MAX_TOKEN_LEN] ;
extern char deviceId[MAX_DEV_ID_LEN];          // 家庭组网终端id
extern char andlinkToken[MAX_TOKEN_LEN];
extern char gwToken[MAX_TOKEN_LEN];

//6.2.3 boot 请求
extern char g_deviceVendor[MAX_DEVENDOR_LEN];  // 设备制造厂商
extern char g_deviceModel[MAX_DEVMODEL_LEN];   // 设备模型
extern char g_SyncCode[MAX_SYNCODE_LEN];       // 组网同步码
extern char g_apUplinkType[MAX_UPLINK_LEN];    // 上行链路类型
extern int g_radio5 ;                          // 是否支持5G
extern char g_deviceSn[MAX_DEVSN_LEN] ;        // DeviceSN

extern char g_PPPOEuser[MAX_PPPOE_LEN] ;       // PPPOE账号
extern int  g_workingMode;                     // 工作模式
extern int g_flashSize;                        // Flash大小
extern int g_ramSize ;                         // RAM大小

//6.2.3 boot 响应
extern int heartBeatTime;
extern int g_encrypt;
extern int timeStamp;

//7.3.1 report 上报
extern bool g_cryptFlag;                        //上行加密标识符
#ifndef AES_CBC_PCSK5_IV
#define	AES_CBC_PCSK5_IV	"0000000000000000"	// AES使用的偏移量
#endif

//if6 服务器相关信息
extern char g_udpServerIp[MAX_ADDRSTR_LEN];     // UDP服务器IP
extern int g_udpServerPort;                     // UDP服务器端口

//if3通道开关键
extern int g_IF3Runnable;

/******************************************************************
* @Description:响应信息-结构体
******************************************************************/
//5.3.5 netinfo 本地网关 配网信息
typedef struct {
  char ssid[32];
  char password[32];
  char encrypt[32];
  char channel[4];
} wifi_cfg_info_t;

//5.3.5 netinfo APP配网 云网关
typedef struct {
  char usrkey[MAX_KEY_LEN];
  char gwaddr[MAX_ADDRSTR_LEN];  //coap类型云网关
  char gwaddr2[MAX_ADDRSTR_LEN]; //MQTT类型云网关
} cgw_info_t;

//网关信息 for 5.3.8， 5.3.9
typedef struct {
	char gwType[32];
	char gwAddress[MAX_ADDRSTR_LEN];
	char gwToken[MAX_TOKEN_LEN];
} gw_info_t;

//7.3.5 file
#define MAX_URL_LEN			256

typedef struct {
	char fileType[8];             //"FIRM/APP"
	char fileUrl[MAX_URL_LEN];
	char fileMode[8];             //"DOWN/UP"
	int downMode;
} file_data_t;

//5.3.5 netinfo STA模式
extern wifi_cfg_info_t g_wificfg;

//5.3.5 netinfo APP配网
extern cgw_info_t g_cgwinfo;

// 网关信息
extern gw_info_t g_gwInfo[2];


/******************************************************************
* @Description:pub.h
******************************************************************/
#if 1
//5.3.5 netinfo STA模式
extern wifi_cfg_info_t g_wificfg;

//5.3.5 netinfo APP配网
extern cgw_info_t g_cgwinfo;

//6.2.1 bootstrap  网关信息
extern gw_info_t g_gwInfo[2];

typedef struct {
  char gwToken[MAX_TOKEN_LEN];
  char devId[MAX_DEV_ID_LEN];
  char devToken[MAX_TOKEN_LEN];
  char andlinkToken[MAX_TOKEN_LEN];
  int  heartBeatTime;
} bootstrap_resp_t;

typedef struct {
  long timtStamp;
  int encrypt;
  int  heartBeatTime;
} boot_resp_t;
#endif

/******************************************************************
* @Description:回调
******************************************************************/
//钩子（set，get）
typedef int (*setcfg_handler_t)(char *item, char *value);
typedef int (*getcfg_handler_t)(char *item, char *value, int bufsize); //

//钩子（无线下:sta or AP模式）
typedef int (*wifi_sta_handler_t)(int opt, wifi_cfg_info_t *wificfg, char *msg);
typedef int (*wifi_ap_handler_t)(int opt, char *msg);

//钩子（set，get）
extern setcfg_handler_t g_setcfgfunc;
extern getcfg_handler_t g_getcfgfunc;

//钩子（无线下:sta or AP模式）
extern wifi_ap_handler_t g_wifiApHandler;
extern wifi_sta_handler_t g_wifiStaHandler;


//钩子(设备参数)
typedef int (*dev_params_sync_handler_t)(void);
typedef int (*dev_unbind_handler_t)(char *childId);


/************************/
//注册回调接口:注册设置配置、获取配置接口，清除配置使用set接口value传值空字符串
int cfgCallBakReg(setcfg_handler_t setcfgfunc, getcfg_handler_t getcfgfunc);

//注册回调接口:wifi联网设备使用，注册ap、sta模式wifi操作接口
int wifioptCallBakReg(wifi_sta_handler_t wifistafunc, wifi_ap_handler_t wifiapfunc);

//注册回调接口:注册设备参数同步接口，设备上线时sdk调用
int devParamsSyncCBReg(dev_params_sync_handler_t handle);


/************************/
//7.3.2 组网AP控制回调函数
int APcallback(unsigned char *data,unsigned char**respCont, int len,int cmdtype);


/******************************************************************
* @Description:厂商适配，输入信息
******************************************************************/
int setDeviceType(char *type);
int setDeviceMac(char *mac);
int setDeviceIpAddr(char *ip);
int setProductToken(char*token);
int setFWVersion(char *verF);
int setSWVersion(char * verS);
int setDeviceVendor(char *key);
int setDeviceModel(char *key);
int setDeviceSn(char * sn);
int setApUplinkType(char * type);
int setRadio5(int    radio5);
int setFlashSize(int     fSize);
int setRamSize(int    rSize);
int setWorkingMode(int      mode);
int setPPPOEUser(char * pUser);

int setDmKey(char *key);
int setDeviceExtInfo(char *info);
int setNetworkMode(int mode);
int set_devBroadcastIp(char *key);
int setSyncCode(char *key);



int setProvCode(char *provCode);
int getProvCode(char *provCode);


/******************************************************************
* @Description:厂商适配，获取信息
******************************************************************/
int getDeviceType(char *type);
int getDeviceMac_if3(char *mac);
int getProductToken(char *token);
int getDeviceIpAddr(char * ip);
int getFWVersion(char *ver);
int getSWVersion(char * sw_ver);
int getdeviceVendor(char * vendor);
int getDeviceModel(char * model);
int getDeviceSn(char * sn);
int setApUplinkType(char * type);
int getRadio5(int * radio5);
int getFlashSize(int * fSize);
int getRamSize(int * rSize);
int getWorkingMode(int * mode);
int getPPPOEUser(char * pUser);
int getDeviceid(char *deviceid);

int getDmKey(char *key);
unsigned char getNetworkMode(void);
int set_devBroadcastIp(char *key);
int getSyncCode(char *code);

int setCfg(char *item, char *value);
int getCfg(char *item, char *value, int bufsize);

//wifi 模式
int wifista_handler(int opt, wifi_cfg_info_t *wificfg, char *msg);
int wifiap_handler(int opt, char *msg);

 /******************************************************************
 * @Description:sdk_api by zyd
 * 业务逻辑
 ******************************************************************/
void getGWaddr(void);
int  ubuntuMac(char *ens, char *Mac,char *devIP);
int  writeVersion();
void cfgRecover(void);
int  qlinkMode(void); //切换到 快连模式
void cfgClear(void);     //配置清零
//void if3_start(void);
int  network_start(void);
int  if3_stop(void);


//加密
//int aes_encrypt_pkcs5pading(unsigned char *sz_in_buff, int sz_in_len, unsigned char *key,unsigned char *iv, unsigned char *sz_out_buff);
int if3_sendEncrypt(char *strSend, int bufLen, unsigned char *key);

//解密
//int aes_decrypt_pkcs5pading(unsigned char *sz_in_buff, int sz_in_length, unsigned char *key,unsigned char *iv, unsigned char *sz_out_buff);
int if3_recvDecrypt(char *strRecv, int bufLen, unsigned char *key);


/******************************************************************
* @Description:
 网关/应用→设备(回调实现)
 CON-POST
******************************************************************/
//5.3.3
 int searchDeviceResp(unsigned char *recvData, char *respCont, int respBufSize);

//5.3.5
 int setNetInfoResp(unsigned char *recvData, char *respCont, int respBufSize);

//5.3.8
 int addGWResp(unsigned char *recvData, char *respCont, int respBufSize);

//5.3.9
 int queryGWResp(unsigned char *recvData, char *respCont, int respBufSize);

//7.3.4
 int if3_unbindResp(unsigned char *RecvBuf);

//7.3.5
 int if3_fileResp(unsigned char *RecvBuf);



/******************************************************************
* @Description:
 设备->网关/应用
 CON-POST
******************************************************************/
 //6.2.1 bootstrap
 int QlinkGatewayDeviceRegister(void);

 //6.2.3 boot
 int QlinkGatewayDeviceOnline(void);

 //6.2.5 heartbeat
 //int QlinkStartCoapHeartBeat(int);
 void coapHeartBeatHandler(void );

 //6.2.6 inform/data
 int QlinkGatewayDeviceData(bool isCrypt,char *key, char *eventType, int respCode, char *respCont);

 //7.2
 int QlinkGatewayRegisteredPush(int flags,char *if3_deviceId);



#endif
