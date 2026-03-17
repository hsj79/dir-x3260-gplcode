#ifndef __NETWORK_PUB_H_
#define  __NETWORK_PUB_H_

/*brief:for user ***/

#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>

#include "network_coap_api.h"
#include"cJSON.h"
#include "common.h"
#include "vos_common.h"



#define MAX_FUNCSTR_LEN 		32
#define MAX_CMDDATA_LEN			512
#define MAX_DEV_ID_LEN	        32
#define MAX_ERR_RESP_LEN		32
#define MAX_TOKEN_LEN			256
#define MAX_KEY_LEN 	        128


//**********************************************************************************************
//******************* IF3  -启动    *****************************************************
//**********************************************************************************************
int network_start(void);
int  if3_stop(void);
void config_init(void);
int switchMode(int mode);




//**********************************************************************************************
//******************* IF3 IF6 -厂商传入设备参数   **********************************************
//**********************************************************************************************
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
 int setRadio5(int radio5);
 int setFlashSize(int fSize);
 int setRamSize(int rSize);
 int setWorkingMode(int mode);
 int setPPPOEUser(char * pUser);
 int setDmKey(char *key);
 int setDeviceExtInfo(char *info);
 int setNetworkMode(int mode);
 int setProvCode(char *provCode);


 //**********************************************************************************************
 //******************* IF3 IF6 -厂商获取设备参数   **********************************************
 //**********************************************************************************************
 int getDeviceid(char *deviceid);


 //*******************************************************************************
 //******************* IF3.IF6功能控制接口 -- 7.3.2 ******************************
 //*******************************************************************************
 int WiFiParameterSync(cJSON *jsonRecv);
 int WiFiSwitchControl(cJSON *jsonRecv);
 int WifiRadioConfig(cJSON *jsonRecv);
 int WiFiWPSControl(cJSON *jsonRecv);
 int MacFilterConfig(cJSON *jsonRecv);
 int WiFiRebootControl(cJSON *jsonRecv);
 int LEDControl(cJSON *jsonRecv);
 int STARoamingConfig(cJSON *jsonRecv);


 //**********************************************************************************************
 //******************* IF3.IF6信息查询接口 -- 7.3.3 *********************************************
 //**********************************************************************************************
 int getApCfgInfo(cJSON *jsonroot);
 int getUplinkSt(cJSON *jsonroot);
 int getStaInfo(cJSON *jsonroot);
 int getWifiStats(cJSON *jsonroot);


 //*******************************************************************************
 //******************* IF3 数据主设备数据主动上报   ******************************
 //*******************************************************************************
 int if3_if6_dataReport(char *data);


 //*******************************************************************************
 //******************* IF3.IF6--7.3.2 管控:响应信息 ******************************
 //*******************************************************************************


/*********************************/

/*
 typedef enum {
     ADL_BOOTSTRAP = 0,
     ADL_BOOTSTRAP_SUC,
     ADL_BOOTSTRAP_FAIL,
     ADL_BOOT,
     ADL_BOOT_SUC,
     ADL_BOOT_FAIL,
     ADL_ONLINE,
     ADL_RESET,
     ADL_OFFLINE,
 }adl_dev_stat_e;

 typedef struct {
   char function[MAX_FUNCSTR_LEN];
   char eventtype[MAX_FUNCSTR_LEN];
   char deviceId[MAX_DEV_ID_LEN];
   char childDeviceId[MAX_DEV_ID_LEN];
   char data[MAX_CMDDATA_LEN];
 } dev_mng_t;

 typedef struct {
   int   code;
   char  cont[MAX_ERR_RESP_LEN];
 } err_resp_t;

 typedef struct {
   char Radio[16];
   int Index;
   int Enable;
   char SSID[MAX_DEV_ID_LEN];
   char SecurityMode[MAX_TOKEN_LEN];
   char Pwd[MAX_KEY_LEN];
   int  MaxAssociateNum;
   int  SSIDAdvertisementEnabled;
 } APcontrol_WiFiParaSync_t;

 // APcontrol_WiFiParaSync_t g_APcontrol_WiFiParaSync_5G;
 // APcontrol_WiFiParaSync_t g_APcontrol_WiFiParaSync_2G;

 //7.3.2.5
 typedef struct{
     int MacFilterEnable;
     int MacFilterPolicy;
     char MacFilterEntries[128];
 }APcontrol_MacFilter_t;

 // APcontrol_MacFilter_t g_APcontrol_MacFilter;

 //7.3.2.8
 typedef struct{
     int RoamingSwitch;
     int LowRSSI24G;
     int LowRSSI5G;
 }APcontrol_RoamingConfig_t;
 // APcontrol_RoamingConfig_t g_APcontrol_RoamingConfig;
*/
/*********************************/



#endif
