#include <stdio.h>
#include <time.h>

//#include "mqtt_connect.h"
//#include "mqtt_common.h"
#include "cJSON.h"
#include "log.h"

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_wifiSwitch
*@brief: 厂商适配if5  wifi switch 管控接口
*@param: payload: 云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_wifiSwitch( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_wifiSwitch!\n");

    time_t tim;
    //获取时间戳
    tim=time(NULL);
    int timeStamp = time(&tim); 

    cJSON *data = cJSON_CreateObject();
    char *deviceId = getIF5DeviceId();
    cJSON_AddStringToObject(xdata,"deviceId",deviceId);
    cJSON_AddStringToObject(xdata,"eventType","XData_WiFiSwitch");
    cJSON_AddNumberToObject(xdata,"timestamp",timeStamp);	 
    cJSON_AddItemToObject(xdata,"data",data);        //add
    cJSON_AddStringToObject(data,"Radio","all");
    cJSON_AddNumberToObject(data,"Enable",1);

	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_radioConfig
*@brief:  厂商适配if5  radioconfig 管控接口
*@param: payload: 云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_radioConfig( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_radioConfig!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_wps
*@brief:  厂商适配if5  wps 管控接口
*@param: payload: 云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_wps( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_wps!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_macFilter
*@brief: 厂商适配if5  macFilter 管控接口
*@param: payload: 云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_macFilter( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_macFilter!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_reboot
*@brief:  厂商适配if5  reboot 管控接口
*@param: payload: 云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_reboot( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_reboot!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_ledControl
*@brief:  厂商适配if5  ledControl 管控接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据 
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_ledControl( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_ledControl!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_roamingConfig
*@brief:  厂商适配if5  roamingConfig 管控接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据 
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_roamingConfig( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_roamingConfig!\n");
	return 0;
}


/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_deviceLimit
*@brief:    厂商适配if5  devicelimit 管控接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据 
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_deviceLimit( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_deviceLimit!\n");
	return 0;
}


/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_wifiParameterSync
*@brief:    厂商适配if5  wifiParameterSync 管控接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_wifiParameterSync( void * context,  cJSON* payload,cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_wifiParameterSync!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xcontrol_timerTask
*@brief:    厂商适配if5  timerTask 管控接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xcontrol_timerTask( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xcontrol_timerTask!\n");
	return 0;
}


/**************************************************************************************************************************
*@name: if5_mqtt_xquery_apConfigInfo
*@brief:    厂商适配if5  apConfigInfo查询接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据 
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xquery_apConfigInfo( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xquery_apConfigInfo!\n");
	 time_t tim;
     //获取时间戳
     tim=time(NULL);
     int timeStamp = time(&tim); 

    cJSON *Radios = NULL;
    cJSON *Configurations = NULL;
    cJSON *radio1 = NULL, *radio2 = NULL;
    cJSON *cfg1 = NULL, *cfg2 = NULL;

	// 构造 Radios
	Radios = cJSON_CreateArray();
	radio1 = cJSON_CreateObject();
	cJSON_AddStringToObject(radio1, "Radio", "2.4G");
	cJSON_AddNumberToObject(radio1, "Enable", 1);
	cJSON_AddStringToObject(radio1, "TransmitPower", "100");
	cJSON_AddNumberToObject(radio1, "Channel", 6);
	cJSON_AddItemToArray(Radios, radio1);

	radio2 = cJSON_CreateObject();
	cJSON_AddStringToObject(radio2, "Radio", "5G");
	cJSON_AddNumberToObject(radio2, "Enable", 1);
	cJSON_AddStringToObject(radio2, "TransmitPower", "100");
	cJSON_AddNumberToObject(radio2, "Channel", 36);
	cJSON_AddItemToArray(Radios, radio2);

	// 构造 Configurations
	Configurations = cJSON_CreateArray();
	cfg1 = cJSON_CreateObject();
	cJSON_AddStringToObject(cfg1, "Radio", "2.4G");
	cJSON_AddNumberToObject(cfg1, "Index", 1);
	cJSON_AddNumberToObject(cfg1, "Enable", 1);
	cJSON_AddStringToObject(cfg1, "SSID", "CMCC-2341");
	cJSON_AddStringToObject(cfg1, "SecurityMode", "WPA2-Personal");
	cJSON_AddStringToObject(cfg1, "Pwd", "123456");
	cJSON_AddNumberToObject(cfg1, "MaxAssociateNum", 10);
	cJSON_AddNumberToObject(cfg1, "SSIDAdvertisementEnabled", 1);
	cJSON_AddItemToArray(Configurations, cfg1);

	cfg2 = cJSON_CreateObject();
	cJSON_AddStringToObject(cfg2, "Radio", "5G");
	cJSON_AddNumberToObject(cfg2, "Index", 1);
	cJSON_AddNumberToObject(cfg2, "Enable", 1);
	cJSON_AddStringToObject(cfg2, "SSID", "CMCC-2341-5G");
	cJSON_AddStringToObject(cfg2, "SecurityMode", "MIXED-WPAPSK2");
	cJSON_AddStringToObject(cfg2, "Pwd", "123456");
	cJSON_AddNumberToObject(cfg2, "MaxAssociateNum", 10);
	cJSON_AddNumberToObject(cfg2, "SSIDAdvertisementEnabled", 1);
	cJSON_AddItemToArray(Configurations, cfg2);

	// 构造data
	cJSON *mdata = cJSON_CreateObject();
	cJSON_AddStringToObject(mdata, "hardwareVersion", "1.0");
	cJSON_AddStringToObject(mdata, "softwareVersion", "1.0.0.1");
	cJSON_AddNumberToObject(mdata, "WorkingMode", 0);
	cJSON_AddNumberToObject(mdata, "FlashSize", 32);
	cJSON_AddNumberToObject(mdata, "RamSize", 16);
	cJSON_AddNumberToObject(mdata, "CPUOccupancyRate", 50);
	cJSON_AddNumberToObject(mdata, "RamOccupancyRate", 50);
	cJSON_AddStringToObject(mdata, "UpTime", "1000");
	cJSON_AddNumberToObject(mdata, "MacFilterEnable", 0);
	cJSON_AddNumberToObject(mdata, "MacFilterPolicy", 0);
	cJSON_AddStringToObject(mdata, "MacFilterEntries", "001111334455/pro");
	cJSON_AddNumberToObject(mdata, "LEDOnOff", 1);
	cJSON_AddNumberToObject(mdata, "RoamingSwitch", 1);
	cJSON_AddNumberToObject(mdata, "LowRSSI2.4G", 60);
	cJSON_AddNumberToObject(mdata, "LowRSSI5G", 60);
	cJSON_AddStringToObject(mdata, "SyncCode", "123456");

	cJSON_AddItemToObject(mdata, "Radios", Radios);
	cJSON_AddItemToObject(mdata, "Configurations", Configurations);
    
	cJSON_AddItemToObject(xdata, "data", mdata);
    
    char *deviceId = getIF5DeviceId();
    cJSON_AddStringToObject(xdata,"deviceId",deviceId);
    cJSON_AddStringToObject(xdata,"eventType","XData_ApConfigInfo");
    cJSON_AddNumberToObject(xdata,"timestamp",timeStamp);     

    return 0;
}


/**************************************************************************************************************************
*@name: if5_mqtt_xquery_upLinkStatus
*@brief:    厂商适配if5  uplinkStatus查询接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档 
*******************************************************************************************************************************/
int if5_mqtt_xquery_upLinkStatus( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xquery_upLinkStatus!\n");

    time_t tim;
    //获取时间戳
    tim=time(NULL);
    int timeStamp = time(&tim); 
    
    // 构造data
    cJSON *mdata = cJSON_CreateObject();
    cJSON_AddStringToObject(mdata, "UplinkType", "WLAN");
    cJSON_AddStringToObject(mdata, "MacAddress", "000C2908A8BD");
    cJSON_AddStringToObject(mdata, "Radio", "2.4G");
    cJSON_AddStringToObject(mdata, "SSID", "CMCC-1234");
    cJSON_AddNumberToObject(mdata, "Channel", 6);
    cJSON_AddStringToObject(mdata, "Noise", "-90");
    cJSON_AddStringToObject(mdata, "SNR", "35");
    cJSON_AddStringToObject(mdata, "RSSI", "-55");
    cJSON_AddStringToObject(mdata, "RxRate", "144");
    cJSON_AddStringToObject(mdata, "TxRate", "144");
    cJSON_AddStringToObject(mdata, "RxRate_rt", "0");
    cJSON_AddStringToObject(mdata, "TxRate_rt", "0");

    cJSON_AddItemToObject(xdata, "data", mdata);    

    char *deviceId = getIF5DeviceId();
    cJSON_AddStringToObject(xdata,"deviceId",deviceId);
    cJSON_AddStringToObject(xdata,"eventType","XData_UplinkStatus");
    cJSON_AddNumberToObject(xdata,"timestamp",timeStamp);     
 
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xquery_staInfo
*@brief:    厂商适配if5  staInfo查询接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xquery_staInfo( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xquery_staInfo!\n");
    
    time_t tim;
    //获取时间戳
    tim=time(NULL);
    int timeStamp = time(&tim); 
    
	cJSON *Devices = NULL;
	cJSON *dev1 = NULL, *dev2 = NULL;

    char *deviceId = getIF5DeviceId();
    cJSON_AddStringToObject(xdata,"deviceId",deviceId);
    cJSON_AddStringToObject(xdata,"eventType","XData_STAInfo");
    cJSON_AddNumberToObject(xdata,"timestamp",timeStamp);
    
	// 构造 Devices
	Devices = cJSON_CreateArray();

	// 构造dev1
	dev1 = cJSON_CreateObject();
	cJSON_AddStringToObject(dev1, "MacAddress", "1062e5f6211f");
	cJSON_AddStringToObject(dev1, "VMacAddress", "1062e5f6211f");
	cJSON_AddStringToObject(dev1, "IPAddress", "192.168.1.1");
	cJSON_AddStringToObject(dev1, "HostName", "123sdf");    
	cJSON_AddStringToObject(dev1, "UpTime", "650");
	cJSON_AddStringToObject(dev1, "Radio", "2.4G");
	cJSON_AddStringToObject(dev1, "SSID", "CMCC-1234");
	cJSON_AddStringToObject(dev1, "RSSI", "-60");
	cJSON_AddStringToObject(dev1, "RxRate", "144");
	cJSON_AddStringToObject(dev1, "TxRate", "144");
	cJSON_AddStringToObject(dev1, "RxRate_rt", "0");
	cJSON_AddStringToObject(dev1, "TxRate_rt", "0");
	cJSON_AddItemToArray(Devices, dev1);

	// 构造dev2
	dev2 = cJSON_CreateObject();
	cJSON_AddStringToObject(dev2, "MacAddress", "0a2233445568");
	cJSON_AddStringToObject(dev2, "VMacAddress", "0a2233445568");
	cJSON_AddStringToObject(dev2, "IPAddress", "192.168.1.2");
	cJSON_AddStringToObject(dev2, "HostName", "123sdf123");
	cJSON_AddStringToObject(dev2, "UpTime", "880");
	cJSON_AddStringToObject(dev2, "Radio", "2.4G");
	cJSON_AddStringToObject(dev2, "SSID", "CMCC-1234");
	cJSON_AddStringToObject(dev2, "RSSI", "-56");
	cJSON_AddStringToObject(dev2, "RxRate", "144");
	cJSON_AddStringToObject(dev2, "TxRate", "144");
	cJSON_AddStringToObject(dev2, "RxRate_rt", "0");
	cJSON_AddStringToObject(dev2, "TxRate_rt", "0");
	cJSON_AddItemToArray(Devices, dev2);

	// 构造data
	cJSON *mdata = cJSON_CreateObject();
	cJSON_AddItemToObject(mdata, "Devices", Devices);
	cJSON_AddItemToObject(xdata, "data", mdata);
      
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xquery_wifiStats
*@brief:    厂商适配if5  wifiStats查询接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xquery_wifiStats( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xquery_wifiStats!\n");
	return 0;
}

/**************************************************************************************************************************
*@name: if5_mqtt_xquery_allDeviceLimit
*@brief:    厂商适配if5  allDeviceLimit查询接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xquery_allDeviceLimit( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xquery_allDeviceLimit!\n");
	 time_t tim;
    //获取时间戳
    tim=time(NULL);
    int timeStamp = time(&tim); 
    
	cJSON *Devices = NULL;
	cJSON *dev1 = NULL, *dev2 = NULL;

    char *deviceId = getIF5DeviceId();
    cJSON_AddStringToObject(xdata,"deviceId",deviceId);
    cJSON_AddStringToObject(xdata,"eventType","XData_AllDeviceLimit");
    cJSON_AddNumberToObject(xdata,"timestamp",timeStamp);
    
	// 构造 Devices
	Devices = cJSON_CreateArray();

	// 构造dev1
	dev1 = cJSON_CreateObject();
	cJSON_AddStringToObject(dev1, "DeviceMac", "1062e5f6211f");
	cJSON_AddStringToObject(dev1, "RxRate", "0");
	cJSON_AddStringToObject(dev1, "TxRate", "0");
	cJSON_AddItemToArray(Devices, dev1);

	// 构造dev2
	dev2 = cJSON_CreateObject();
	cJSON_AddStringToObject(dev2, "DeviceMac", "0a2233445568");
	cJSON_AddStringToObject(dev2, "RxRate", "122");
	cJSON_AddStringToObject(dev2, "TxRate", "122");
	cJSON_AddItemToArray(Devices, dev2);

	// 构造data
	cJSON *mdata = cJSON_CreateObject();
	cJSON_AddItemToObject(mdata, "Devices", Devices);
	cJSON_AddItemToObject(xdata, "data", mdata);
	return 0;
}


/**************************************************************************************************************************
*@name: if5_mqtt_xquery_allTimerTask
*@brief:    厂商适配if5  allTimerTask查询接口
*@param:  payload:  云平台下发json格式厂商解析payload数据并根据数据相关配置。
*@              xdata: 根据配置操作成功或者失败封装对应的数据上报和出错上报数据
*@ return: 配置成功:0,失败-1，配置成功和失败都要封装对应xdata，
*@               对应错误码参考云网关协议文档
*******************************************************************************************************************************/
int if5_mqtt_xquery_allTimerTask( void * context,  cJSON* payload, cJSON *xdata)
{
	printf("if5_mqtt_xquery_allTimerTask!\n");
	time_t tim;
    tim=time(NULL);
    int timeStamp = time(&tim); 
    
	cJSON *tasks = NULL;
	cJSON *task1 = NULL, *task2 = NULL;

    char *deviceId = getIF5DeviceId();
    cJSON_AddStringToObject(xdata,"deviceId",deviceId);
    cJSON_AddStringToObject(xdata,"eventType","XData_AllTimerTask");
    cJSON_AddNumberToObject(xdata,"timestamp",timeStamp);
    
	tasks = cJSON_CreateArray();

	task1 = cJSON_CreateObject();
	cJSON_AddStringToObject(task1, "TaskId", "0");
	cJSON_AddStringToObject(task1, "Action", "ToReboot");
	cJSON_AddStringToObject(task1, "ToReboot", "0");
	cJSON_AddNumberToObject(task1,"Enable",1);
	cJSON_AddStringToObject(task1, "Operation", "Add");
	cJSON_AddNumberToObject(task1,"TimeOffset",62820);
	cJSON_AddNumberToObject(task1,"Week",16);
	cJSON_AddItemToArray(tasks, task1);

	task2 = cJSON_CreateObject();
	cJSON_AddStringToObject(task2, "TaskId", "1");
	cJSON_AddStringToObject(task2, "Action", "ToReboot");
	cJSON_AddStringToObject(task2, "ToReboot", "0");
	cJSON_AddNumberToObject(task2,"Enable",1);
	cJSON_AddStringToObject(task2, "Operation", "Add");
	cJSON_AddNumberToObject(task2,"TimeOffset",62820);
	cJSON_AddNumberToObject(task2,"Week",15);
	cJSON_AddItemToArray(tasks, task2);

	cJSON *mdata = cJSON_CreateObject();
	cJSON_AddItemToObject(mdata, "Tasks", tasks);
	cJSON_AddItemToObject(xdata, "data", mdata);
	return 0;
}


/*************************************************************************************************************************************
*@name: if5_store_message_clean
*@brief:    厂商适配if5 当解绑成功后 clean设备保存token ,userkey,云网关地址等信息 
*@param:  none
*@ return: 配置成功:0,失败-1
*****************************************************************************************************************************************/
int if5_store_message_clean( )
{
	printf("if5_store_message_clean!\n");
	/***预留实现***/
	return 0;
}



