#include <stdio.h>

#include "network_pub.h"
#include "if6_common.h"
#include "cJSON.h"

//*******************************************************************************
//******************* IF3本地flash存储、获取配置接口              **************************
//*******************************************************************************
#define CFG_PATH	"/tmp/cfgfile"
#define CFG_PATH_TMP	"/tmp/cfgfile.tmp"

/******************************************************************
* @name:    int setcfg()
* @brief:  保存信息到配置文件(注册、上线等的响应信息)
* @param:  item:配置项名称
*          value:出参，返回配置项值
* @return: 0成功，非0失败
******************************************************************/
int setcfg(char *item, char *value){
#if 0
    //todo
    FILE *fp = NULL;
	FILE *fp_tmp = NULL;
	char buf[256];
	char *p = NULL;
	char tmpfile[] = CFG_PATH_TMP;
	int itemExist = 0;

	if((NULL == item) || (NULL == value))
	{
		return -1;
	}

	DBG_PRINT("%s  %d\r\n",__FUNCTION__, __LINE__);

	fp = fopen(CFG_PATH, "r");


	fp_tmp = fopen(tmpfile, "w");
	if(NULL == fp_tmp)
	{
		fclose(fp);
		fp = NULL;
		return -1;
	}

	if(NULL != fp)
	{
		while (NULL != fgets(buf, sizeof(buf), fp))
		{
			p = strstr(buf, item);
			if(NULL != p)
			{
				DBG_PRINT("%s item exist p %s value %s\r\n",__FUNCTION__, p,p+strlen(item)+1);
				strcpy(p+strlen(item)+1, value);
				p += strlen(item)+1+strlen(value);
				*p = 0;
				DBG_PRINT("item new value %s\r\n",buf);
				fprintf(fp_tmp, "%s\n", buf);
				itemExist = 1;
			}
			else
			{
				fprintf(fp_tmp, "%s", buf);
			}
		}

		fclose(fp);
		fp = NULL;

		unlink(CFG_PATH);
	}

	if(0 == itemExist)
	{
		sprintf(buf, "%s=%s", item, value);
		DBG_PRINT("%s new item fputs %s \r\n",__FUNCTION__, buf);
		fprintf(fp_tmp, "%s\n", buf);
	}

	fclose(fp_tmp);
	fp_tmp = NULL;

	rename(tmpfile, CFG_PATH);
	unlink(tmpfile);

 #endif

    return 0;
}


/******************************************************************
* @name:  int getcfg()
* @brief:从配置文件中获取信息（上次注册、上线时保存的响应信息）
* @param:  item:配置项名称
*          value:出参，返回配置项值
*          bufsize: 参数大小
* @return: 0成功，非0失败
******************************************************************/
int getcfg(char *item, char *value,int bufsize)
{
#if 0
	FILE *fp = NULL;
	char buf[256] = {0};
	char *p = NULL;
	int n;

	if((NULL == item) || (NULL == value))
	{
		return -1;
	}

	fp = fopen(CFG_PATH, "r");
	if(NULL == fp)
	{
		return -1;
	}

	while (NULL != fgets(buf, sizeof(buf), fp))
	{
		p = strstr(buf, item);
		if(NULL != p)
		{
			DBG_PRINT("%s item exist p %s value %s\r\n",__FUNCTION__, p,p+strlen(item)+1);
			strcpy(value, p+strlen(item)+1);
			p = strchr(value, '\n');
			if(NULL != p)
				*p = 0;
			fclose(fp);
			fp = NULL;
			return 0;
		}
	}

	fclose(fp);
	fp = NULL;

#endif

    return -1;
}


/******************************************************************
* @name: int wifista_handler()
* @brief:wifi下 进入sta模式，根据热点信息（ssid和password），与热点建立连接
* @param:
    opt；WIFI_OPT_STOP,关闭; WIFI_OPT_start,开启
    wificfg：wifi配置信息(网关隐藏免密热点 or 真实wifi信息)
    msg：返回信息
* @return: 0成功，非0失败
******************************************************************/
int wifista_handler(int opt, wifi_cfg_info_t *wificfg, char *msg)
{
    
    DBG_PRINT("wifista_handler ssid %s \n", wificfg->ssid);
 	DBG_PRINT("wifista_handler password %s \n", wificfg->password);   
 	DBG_PRINT("wifista_handler encrypt %s \n", wificfg->encrypt);   
	DBG_PRINT("wifista_handler channel %s \n", wificfg->channel);  
    
	LogWrite(INFO,"%s %d: %s %s",__FUNCTION__, __LINE__,"wifista_handler ssid",wificfg->ssid);
	LogWrite(INFO,"%s %d: %s %s",__FUNCTION__, __LINE__,"wifista_handler password",wificfg->password);
	LogWrite(INFO,"%s %d: %s %s",__FUNCTION__, __LINE__,"wifista_handler encrypt",wificfg->encrypt);
	LogWrite(INFO,"%s %d: %s %s",__FUNCTION__, __LINE__,"wifista_handler channel",wificfg->channel);

	if (opt == WIFI_OPT_STOP)
	{
        //stop sta
        DBG_PRINT("\n wifiSta_handler stop \n");
		system("killall AssistantCenter > /dev/null");
		system("ifconfig wlan0 down > /dev/null");
	}
	else
	{
		system("ifconfig wlan0 up > /dev/null");
		sleep(2);
        //sart sta: 根据热点信息（ssid和password）,建立连接
        
        
        return 0;
	}
    
    return 0;
}


/******************************************************************
* void config_init(void)
* @brief:初始化
* @param   无
* @ return: 0成功，非0失败
******************************************************************/
void config_init(void)
{
	/********组网(调试专用)********/
	setDBGFlag(1);						    //串口打印开关, 1代表开启，0代表关闭
	setIF3Runnable(1);                      //是否运行IF3，1为运行，0为不运行(直接IF5和IF6)
	 


    
    //回调函数
	cfgCallBakReg(setcfg, getcfg);

    //厂商根据自己的设备情况定义
    setDeviceType("30103");                 //家庭组网终端的产品类型码
    setProductToken("1ImttzrB9t3aShra");    //家庭组网终端在开发者门户注册的产品类型Token
	setFWVersion("V1.3");                   //家庭组网终端的硬件版本
    setSWVersion("V2.0");                   //家庭组网终端的软件版本
    setDeviceVendor("CMHI");                //家庭组网终端的设备厂商
    setDeviceModel("AN1202L");              //家庭组网终端的设备型号名称
    setDeviceSn("110001180666666");         //家庭组网终端的序列号
    setRadio5(1);                           //是否支持5G，1为支持，0为不支持
    setFlashSize(32);                       //获取设备flash大小
    setRamSize(64);                         //获取设备RAM大小
    setPPPOEUser("user");                   //PPPOE账号信息(AP需要使用PPPOE拨号上网的情况下填写此字段，否则为空值)
 	setDmKey("M100000268");                 //终端公司key(可选),可忽略
  
    DBG_PRINT("%s,%d:config_init done\n",__FUNCTION__, __LINE__);
    LogWrite(INFO,"%s %d: %s",__FUNCTION__, __LINE__,"config_init done");
}


/******************************************************************
* void config_dynamic(void)
* @brief:设备信息动态更新
* @param   无
* @ return: 0成功，非0失败
******************************************************************/
void config_dynamic(void)
{
    /********组网(调试专用)********/
    char mac[32]={0};
    char devIP[32]={0};
    ubuntuMac("eth2", mac, devIP);          //ubuntu 虚拟机mac地址,手动修改网卡名;   
    /********组网(调试专用)********/

    
    //获取厂商动态信息
    setApUplinkType("Ethernet");            //上行接入方式:  Wireless、Ethernet、PLC、Cable
    setWorkingMode(0);                      //AP工作模式,0:桥接，默认; 1:路由; 2:中继
    setDeviceIpAddr("192.168.1.4");         //组网设备IP
    setProvCode("Test");					//省份码(IF6服务器相关信息)         
    setDeviceMac(mac);                      //家庭组网终端的mac地址if3上行是有线时，获取lan口mac；若上行为无线，获取wlan口mac:
}


/******************************************************************
* void switchMode(int mode)
* @brief:if3上行方式为Ethernet:路由模式必须切换到桥接模式
* @param   无
* @ return: 0成功，非0失败
******************************************************************/
    int switchMode(int    mode)
    {
        if(mode==0){
            //切换到桥接模式，必须
        }
    
        if(mode==1){
            //切换到路由模式，暂时不需要
        }
    
        if(mode==2){
            //切换到中继模式，暂时不需要
        }
        
        return SUCCESS;
    }


//*******************************************************************************
//******************* IF6功能控制接口 -- 7.3.2 请求内容**************************
//*******************************************************************************

/******************************************************************
* @name:   WiFiParameterSync
* @brief:  厂商适配, WiFi参数同步 -- 7.3.2.1
* @param:  jsonRecv--平台下发的JSON数据包
* @return: 成功返回0，失败返回-1
******************************************************************/
int WiFiParameterSync(cJSON *jsonRecv)
{

	return SUCCESS;
}

/******************************************************************
 * @name:   WiFiSwitchControl
 * @brief:  厂商适配, 控制WiFi开关 -- 7.3.2.2
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 *****************************************************************/
int WiFiSwitchControl(cJSON *jsonRecv)
{

	return SUCCESS;
}

/*******************************************************************
 * @name:   WifiRadioConfig
 * @brief:  厂商适配, WiFi功率配置 -- 7.3.2.3
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 ******************************************************************/
int WifiRadioConfig(cJSON *jsonRecv)
{

	return SUCCESS;
}

/*******************************************************************
 * @name:   WiFiWPSControl
 * @brief:  厂商适配, WiFi WPS 控制 -- 7.3.2.4
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 ******************************************************************/
int WiFiWPSControl(cJSON *jsonRecv)
{

	return SUCCESS;
}

/*******************************************************************
 * @name:   MacFilterConfig
 * @brief:  厂商适配, 设置黑白名单 -- 7.3.2.5
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 ******************************************************************/
int MacFilterConfig(cJSON *jsonRecv)
{

	return SUCCESS;
}

/*******************************************************************
 * @name:   WiFiRebootControl
 * @brief:  厂商适配, 控制设备重启 -- 7.3.2.6
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 ******************************************************************/
int WiFiRebootControl(cJSON *jsonRecv)
{

	return SUCCESS;
}

/*******************************************************************
 * @name:   LEDControl
 * @brief:  厂商适配, 控制指示灯 -- 7.3.2.7
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 ******************************************************************/
int LEDControl(cJSON *jsonRecv)
{

	return SUCCESS;
}

/*******************************************************************
 * @name:   STARoamingConfig
 * @brief:  厂商适配, STA 漫游配置 -- 7.3.2.8
 * @param:  jsonRecv--平台下发的JSON数据包
 * @return: 成功返回0，失败返回-1
 ******************************************************************/
int STARoamingConfig(cJSON *jsonRecv)
{

	return SUCCESS;
}



//**********************************************************************************************
//******************* IF6信息查询接口 -- 7.3.3 响应内容*****************************************
//**********************************************************************************************

/*******************************************************************
 * @name:   getApCfgInfo
 * @brief:  厂商适配, 获取AP配置信息 -- 7.3.3.1
 * @param:  jsonroot--存储"AP配置信息"的JSON对象
 * @return: 成功返回0，失败返回-1
 * @note:   厂商将AP配置信息以JSON形式填充到 jsonroot 中
 ******************************************************************/
int getApCfgInfo(cJSON *jsonroot)
{
	cJSON *Radios = NULL;
	cJSON *Configurations = NULL;
	cJSON *radio1 = NULL, *radio2 = NULL;
	cJSON *cfg1 = NULL, *cfg2 = NULL;

	if(jsonroot != NULL)
	{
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
		cJSON_AddStringToObject(mdata, "SyncCode", "123456");   //sdk已通过setcfg函数保存在设备本地，设备自行读取

		cJSON_AddItemToObject(mdata, "Radios", Radios);
		cJSON_AddItemToObject(mdata, "Configurations", Configurations);

		cJSON_AddItemToObject(jsonroot, "data", mdata);
	}
	return 0;
}

/*******************************************************************
 * @name:   getUplinkSt
 * @brief:  厂商适配, 获取上联状态 -- 7.3.3.2
 * @param:  jsonroot--存储"上联状态信息"的JSON对象
 * @return: 成功返回0，失败返回-1
 * @note:   厂商将上联状态信息以JSON形式填充到 jsonroot 中
 ******************************************************************/
int getUplinkSt(cJSON *jsonroot)
{
	if(jsonroot != NULL)
	{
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

		cJSON_AddItemToObject(jsonroot, "data", mdata);
	}
	return 0;
}

/*******************************************************************
 * @name:   getAPCfgInfo
 * @brief:  厂商适配, 获取下挂设备信息 -- 7.3.3.3
 * @param:  jsonroot--存储"下挂设备信息"的JSON对象
 * @return: 成功返回0，失败返回-1
 * @note:   厂商将下挂设备信息以JSON形式填充到 jsonroot 中
 ******************************************************************/
int getStaInfo(cJSON *jsonroot)
{
	cJSON *Devices = NULL;
	cJSON *dev1 = NULL, *dev2 = NULL,*dev3 = NULL,*dev4 = NULL;

	if(jsonroot != NULL)
	{
		// 构造 Devices
		Devices = cJSON_CreateArray();

		// 构造dev1
		dev1 = cJSON_CreateObject();
		cJSON_AddStringToObject(dev1, "MacAddress", "012233445566");
		cJSON_AddStringToObject(dev1, "VMacAddress", "012233445566");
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
		cJSON_AddStringToObject(dev2, "UpTime", "880");
		cJSON_AddStringToObject(dev2, "Radio", "2.4G");
		cJSON_AddStringToObject(dev2, "SSID", "CMCC-1234");
		cJSON_AddStringToObject(dev2, "RSSI", "-56");
		cJSON_AddStringToObject(dev2, "RxRate", "144");
		cJSON_AddStringToObject(dev2, "TxRate", "144");
		cJSON_AddStringToObject(dev2, "RxRate_rt", "0");
		cJSON_AddStringToObject(dev2, "TxRate_rt", "0");
		cJSON_AddItemToArray(Devices, dev2);

		// 构造dev3
		dev3 = cJSON_CreateObject();
		cJSON_AddStringToObject(dev3, "MacAddress", "0a1133445568");
		cJSON_AddStringToObject(dev3, "VMacAddress", "0a1133445568");
		cJSON_AddStringToObject(dev3, "UpTime", "770");
		cJSON_AddStringToObject(dev3, "Radio", "2.4G");
		cJSON_AddStringToObject(dev3, "SSID", "CMCC-1234");
		cJSON_AddStringToObject(dev3, "RSSI", "-56");
		cJSON_AddStringToObject(dev3, "RxRate", "144");
		cJSON_AddStringToObject(dev3, "TxRate", "144");
		cJSON_AddStringToObject(dev3, "RxRate_rt", "0");
		cJSON_AddStringToObject(dev3, "TxRate_rt", "0");
		cJSON_AddItemToArray(Devices, dev3);

		// 构造dev4
		dev4 = cJSON_CreateObject();
		cJSON_AddStringToObject(dev4, "MacAddress", "0a2233445512");
		cJSON_AddStringToObject(dev4, "VMacAddress", "0a2233445512");
		cJSON_AddStringToObject(dev4, "UpTime", "990");
		cJSON_AddStringToObject(dev4, "Radio", "2.4G");
		cJSON_AddStringToObject(dev4, "SSID", "CMCC-1234");
		cJSON_AddStringToObject(dev4, "RSSI", "-56");
		cJSON_AddStringToObject(dev4, "RxRate", "144");
		cJSON_AddStringToObject(dev4, "TxRate", "144");
		cJSON_AddStringToObject(dev4, "RxRate_rt", "0");
		cJSON_AddStringToObject(dev4, "TxRate_rt", "0");
		cJSON_AddItemToArray(Devices, dev4);

		// 构造data
		cJSON *mdata = cJSON_CreateObject();
		cJSON_AddItemToObject(mdata, "Devices", Devices);
		cJSON_AddItemToObject(jsonroot, "data", mdata);
	}
	return 0;
}

/*******************************************************************
 * @name:   getWifiStats
 * @brief:  厂商适配, 获取收发报文统计信息 -- 7.3.3.4
 * @param:  jsonroot--存储"报文统计信息"的JSON对象
 * @return: 成功返回0，失败返回-1
 * @note:   厂商将收发报文统计信息以JSON形式填充到 jsonroot 中
 ******************************************************************/
int getWifiStats(cJSON *jsonroot)
{
	cJSON *Stats = NULL;
	cJSON *stats1 = NULL, *stats2 = NULL;
	cJSON *stats3 = NULL, *stats4 = NULL;

	if(jsonroot != NULL)
	{
		// 构造 Stats
		Stats = cJSON_CreateArray();

		// 构造stats1
		stats1 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats1, "Radio", "2.4G");
		cJSON_AddNumberToObject(stats1, "Index", 1);
		cJSON_AddStringToObject(stats1, "SSID", "CMCC-1234");
		cJSON_AddNumberToObject(stats1, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats1, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats1, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats1, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats1, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats1, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats1);

		// 构造stats2
		stats2 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats2, "Radio", "5G");
		cJSON_AddNumberToObject(stats2, "Index", 1);
		cJSON_AddStringToObject(stats2, "SSID", "CMCC-1234");
		cJSON_AddNumberToObject(stats2, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats2, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats2, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats2, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats2, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats2, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats2);

		// 构造stats3
		stats1 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats1, "Radio", "2.4G");
		cJSON_AddNumberToObject(stats1, "Index", 2);
		cJSON_AddStringToObject(stats1, "SSID", "CMCC-3");
		cJSON_AddNumberToObject(stats1, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats1, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats1, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats1, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats1, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats1, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats1);

		// 构造stats4
		stats2 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats2, "Radio", "5G");
		cJSON_AddNumberToObject(stats2, "Index", 2);
		cJSON_AddStringToObject(stats2, "SSID", "CMCC-4");
		cJSON_AddNumberToObject(stats2, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats2, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats2, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats2, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats2, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats2, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats2);

#if 0
		cJSON *stats5 = NULL, *stats6 = NULL;
		cJSON *stats7 = NULL, *stats8 = NULL;
		// 构造stats5
		stats1 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats1, "Radio", "2.4G");
		cJSON_AddNumberToObject(stats1, "Index", 3);
		cJSON_AddStringToObject(stats1, "SSID", "CMCC-5");
		cJSON_AddNumberToObject(stats1, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats1, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats1, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats1, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats1, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats1, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats1);

		// 构造stats6
		stats2 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats2, "Radio", "5G");
		cJSON_AddNumberToObject(stats2, "Index", 3);
		cJSON_AddStringToObject(stats2, "SSID", "CMCC-6");
		cJSON_AddNumberToObject(stats2, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats2, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats2, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats2, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats2, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats2, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats2);

		// 构造stats7
		stats1 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats1, "Radio", "2.4G");
		cJSON_AddNumberToObject(stats1, "Index", 4);
		cJSON_AddStringToObject(stats1, "SSID", "CMCC-7");
		cJSON_AddNumberToObject(stats1, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats1, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats1, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats1, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats1, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats1, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats1, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats1);

		// 构造stats8
		stats2 = cJSON_CreateObject();
		cJSON_AddStringToObject(stats2, "Radio", "5G");
		cJSON_AddNumberToObject(stats2, "Index", 4);
		cJSON_AddStringToObject(stats2, "SSID", "CMCC-8");
		cJSON_AddNumberToObject(stats2, "TotalBytesSent", 232343040);
		cJSON_AddNumberToObject(stats2, "TotalBytesReceived", 232456790);
		cJSON_AddNumberToObject(stats2, "TotalPacketsSent", 346870);
		cJSON_AddNumberToObject(stats2, "TotalPacketsReceived", 457321);
		cJSON_AddNumberToObject(stats2, "ErrorsSent", 21);
		cJSON_AddNumberToObject(stats2, "ErrorsReceived", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsSent", 0);
		cJSON_AddNumberToObject(stats2, "DiscardPacketsReceived", 0);
		cJSON_AddItemToArray(Stats, stats2);
#endif

		// 构造data
		cJSON *mdata = cJSON_CreateObject();
		cJSON_AddItemToObject(mdata, "Stats", Stats);
		cJSON_AddItemToObject(jsonroot, "data", mdata);
	}
	return 0;
}

/*******************************************************************
 * @name:   if6_ExtraInterface
 * @brief:  厂商适配, 用于if6各个省平台定制的通用接口
 * @param:  jsonRecv--平台下发的JSON数据包
 			jsonroot--存储新增接口的JSON对象(查询接口用,管控接口不做任何操作)
 * @return: 0--管控接口成功返回
 			1--查询接口成功返回
 			-1-失败返回
 * @note:   厂商将查询接口统计信息以JSON形式填充到 jsonroot 中
 ******************************************************************/
int if6_ExtraInterface(cJSON *jsonRecv,cJSON *jsonroot)
{
	DBG_PRINT("%s %d: IF6 ExtraInterface success!\n");
	return 0;
}


/*******************************************************************
 * @demo:  厂商主动上报数据接口
 ******************************************************************/
 #if 1
int deviceReport(void)
{
    //构造json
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

    //添加if3字段:deviceId
    char if3_deviceid[64]={0}; // 设备的ip地址
    getDeviceid(if3_deviceid);
    cJSON_AddStringToObject(mdata, "deviceId", if3_deviceid);

    //if3 or if6上报接口
    if3_if6_dataReport(mdata);

    // 删除JSON对象
    cJSON_Delete(mdata);

return 0;
}
#endif

