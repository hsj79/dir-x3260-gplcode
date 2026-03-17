#include <stdio.h>
#include <if6_request_handler.h>
#include <if6_session.h>
#include <if6_state_machine.h>
#include <coap_list.h>
#include <utils.h>
#include <queue.h>
#include <constants.h>
#include <cJSON.h>
#include "../wifi/wifi_sdk.h"
#include <wifi.h>
#include "../server/response_data_info.h"
#include <linux/limits.h>
#include "uci.h"
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <sys/sysinfo.h>
#include <sys/ioctl.h>
#include <string.h>
#include <sys/stat.h>


extern wifi_table wtbl;
extern andlink_context *andlink_ctx_mh;
extern bool enable_roaming;
extern LinkQueue event_q;
extern LinkQueue if6_event_q;
extern wifi_table wtbl;
extern unsigned int EasyMeshRole;
extern unsigned int andlink_if6_unbind;

#define IF6_INVALID_PARAMETER_VALUE 1003
#define IF6_INVALID_PARAMETER_VALUE_DES "Invalid value"

#define ANDLINK_DEBUG 0

#define MAX_TRANSMIT_POWER_STR_LEN 3
#define MAX_CHAR_TYPE_STR_LEN 4    //-128~127
#define MAX_UNSIGNED_SHORT_TYPE_STR_LEN 5    //0~65535
#define MAX_UNSIGNED_INT_TYPE_STR_LEN 10    //0~4294967295, 4bytes in openWRT
#define MAX_UNSIGNED_FOLAT_TYPE_STR_LEN 16
#define DECIMAL 10

const gateway_request_parameter_IF6_key gwReqParaIF6Key = { "RPCMethod", "ID" };
extern const gateway_request_wifi_switch_data_key gwReqWfSwitchDataKey;
extern const gateway_request_parameter_sync_key gwReqParaCommonKey;
extern const gateway_request_parameter_sync_data_key gwReqParaSyncDataKey;
extern const gateway_request_parameter_sync_configurations_key gwReqParaSyncConfigKey;
extern const gateway_request_radio_config_data_key gwReqRadioConfigDataKey;
extern const gateway_request_wps_control_data_key gwReqWpsCtlDataKey;
extern const gateway_request_device_reboot_data_key gwReqDeviceRebtDataKey;
extern const gateway_request_mac_filter_data_key gwReqMacFilterDataKey;
extern const gateway_request_led_control_data_key gwReqLedCtlDataKey;
extern const gateway_request_roaming_config_data_key gwReqroamingCtlDataKey;
extern const gateway_request_roaming_config_Qos_key gwReqroamingCtlQosKey;
extern const gateway_request_upgrade_key gwReqUpgradeKey;
extern const wifi_response_common_key wfRespCommKey;
extern const wifi_response_config_info_data_key wfRespConfigInfoDataKey;
extern const wifi_response_config_info_radio_key wfRespConfigInfoRadioKey;
extern const wifi_response_config_info_configurations_key wfRespConfigInfoCongusKey;
extern const wifi_response_uplink_status_data_key wfRespUplkStatusDataKey;
extern const wifi_response_staInfo_devices_key wfRespStaInfoDevicesKey;
extern const wifi_response_staInfo_data_key wfRespStaInfoDataKey;
extern const wifi_response_staInfo_devices_key wfRespStaInfoDevicesKey;
extern const wifi_response_wifi_status_subSta_key wfRespWfStaSubStaKey;
extern const wifi_response_wifi_status_data_key wfRespWfStaDataKey;


extern server_status_t getStringValue(char **out, cJSON *root, const char *key);
server_status_t getIntValue(int *out, cJSON *root, const char *key);
extern void freeStringPtrItem(char *item);
extern void freeIntPtrItem(int *item);
extern char *get_radio_string(int mode);
extern char *get_security_mode_string(int mode);
extern int get_deviceId(char **out);

/***************************************************************************************************/
typedef struct PACKED 
{
	char name[20];      
	unsigned int user; 
	unsigned int nice; 
	unsigned int system;
	unsigned int idle; 
	unsigned int iowait;
	unsigned int irq;
	unsigned int softirq;
}CPU_OCCUPY;

extern void get_cpuoccupy (CPU_OCCUPY *cpust);
extern int cal_cpuoccupy (CPU_OCCUPY *o, CPU_OCCUPY *n);


/********************************************Handler API********************************************/
void if6_send_wifi_excute_result(char ation, int result, if6_wifi_response_cb_arg *arg)
{   
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";

    cJSON *result_root = cJSON_CreateObject();

    DBGPRINT(DEBUG_TRACE, "%s: ===>ID = %s\n", __func__, arg->ID);

    cJSON_AddStringToObject(result_root, "ID", arg->ID);
    
    if (result == ACTION_STATUS_SUCCESS) {

        if (ation == ACTION_ROAM_REQUEST) {
            respCode = 0;
        } else {
            respCode = 0;
        }
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
    } else {
        if (ation == ACTION_PARAM_SET) {
            respCode = IF6_INVALID_PARAMETER_VALUE;
            respCont = IF6_INVALID_PARAMETER_VALUE_DES;
        }
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    rsp = cJSON_Print(result_root);

    //send out response frame,  the frame is always TCP
    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    cJSON_Delete(result_root);
}

void if6_send_callback_stats_info(int result, gw_cmd *gwcmd)
{
    if6_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";

    cJSON *result_root = NULL;
    cJSON *wifi_stats_root = NULL;
    cJSON *data_root;
    cJSON *status_array_root;
    cJSON *sub_status_root;
    int size = gwcmd->data.wifi_stats.cnt;
    int i, j, maxindex=0;

    
    DBGPRINT(DEBUG_TRACE, "==>ID: %s, result=%d,size=%d\n", arg->ID,result,size);

    if (result == ACTION_STATUS_SUCCESS) {

        wifi_stats_root = cJSON_CreateObject();
        cJSON_AddStringToObject(wifi_stats_root, "ID", arg->ID);

        data_root = cJSON_CreateObject();

        status_array_root = cJSON_CreateArray();
        DBGPRINT(DEBUG_INFO, "send_callback_stats_info,array size=%d\n", size);

		for (i = 0; i < size; i++) {
			if(gwcmd->data.wifi_stats.stats[i].Index >  maxindex)
				maxindex = gwcmd->data.wifi_stats.stats[i].Index;
		}
		DBGPRINT(DEBUG_TRACE, "send_callback_stats_info,array maxindex=%d\n", maxindex);

		//WIFI
		for (j = 0; j <= maxindex; j++)
		{
	        for (i = 0; i < size; i++) {
				//DBGPRINT(DEBUG_TRACE, "j=%d i=%d gwcmd->data.wifi_stats.stats[i].Index=%d gwcmd->data.wifi_stats.stats[i].Radio=%d\n", j, i, gwcmd->data.wifi_stats.stats[i].Index, gwcmd->data.wifi_stats.stats[i].Radio);
				if((gwcmd->data.wifi_stats.stats[i].Index == j) && (gwcmd->data.wifi_stats.stats[i].Radio != 0))
				{
		            sub_status_root = cJSON_CreateObject();
					DBGPRINT(DEBUG_TRACE, "gwcmd->data.wifi_stats.stats[%d].Index=%d, gwcmd->data.wifi_stats.stats[%d].SSID=%s\n", i,gwcmd->data.wifi_stats.stats[i].Index, i,gwcmd->data.wifi_stats.stats[i].SSID);
		            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.radio_key, 
		            get_radio_string(gwcmd->data.wifi_stats.stats[i].Radio));
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.index_key, gwcmd->data.wifi_stats.stats[i].Index);
		            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.SSID_key, gwcmd->data.wifi_stats.stats[i].SSID);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesSent_key, gwcmd->data.wifi_stats.stats[i].TotalBytesSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesReceived_key, gwcmd->data.wifi_stats.stats[i].TotalBytesReceived);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsSent_key, gwcmd->data.wifi_stats.stats[i].TotalPacketsSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsReceived_key, gwcmd->data.wifi_stats.stats[i].TotalPacketsReceived);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errorsSent_key, gwcmd->data.wifi_stats.stats[i].ErrorSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errosReceived_key, gwcmd->data.wifi_stats.stats[i].ErrorReceived);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsSent_key, gwcmd->data.wifi_stats.stats[i].DiscardPacketsSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsReceived_key, gwcmd->data.wifi_stats.stats[i].DiscardPacketsReceived);
		            cJSON_AddItemToArray(status_array_root, sub_status_root);
				}
	        }
		}

		//ETH
		 for (j = 0; j <= maxindex; j++)
        {
	        for (i = 0; i < size; i++) {
				//DBGPRINT(DEBUG_TRACE, "j=%d i=%d gwcmd->data.wifi_stats.stats[i].Index=%d gwcmd->data.wifi_stats.stats[i].Radio=%d\n", j, i, gwcmd->data.wifi_stats.stats[i].Index, gwcmd->data.wifi_stats.stats[i].Radio);
				if((gwcmd->data.wifi_stats.stats[i].Index == j) && (gwcmd->data.wifi_stats.stats[i].Radio == 0))
				{
		            sub_status_root = cJSON_CreateObject();
		            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.radio_key, 
		            get_radio_string(gwcmd->data.wifi_stats.stats[i].Radio));
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.index_key, gwcmd->data.wifi_stats.stats[i].Index);
		            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.SSID_key, gwcmd->data.wifi_stats.stats[i].SSID);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesSent_key, gwcmd->data.wifi_stats.stats[i].TotalBytesSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesReceived_key, gwcmd->data.wifi_stats.stats[i].TotalBytesReceived);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsSent_key, gwcmd->data.wifi_stats.stats[i].TotalPacketsSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsReceived_key, gwcmd->data.wifi_stats.stats[i].TotalPacketsReceived);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errorsSent_key, gwcmd->data.wifi_stats.stats[i].ErrorSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errosReceived_key, gwcmd->data.wifi_stats.stats[i].ErrorReceived);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsSent_key, gwcmd->data.wifi_stats.stats[i].DiscardPacketsSent);
		            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsReceived_key, gwcmd->data.wifi_stats.stats[i].DiscardPacketsReceived);

		            cJSON_AddItemToArray(status_array_root, sub_status_root);
				}	
	        }
        }

        cJSON_AddItemToObject(data_root, wfRespWfStaDataKey.sta_key, status_array_root);


        cJSON_AddItemToObject(wifi_stats_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddStringToObject(result_root, "ID", arg->ID);
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_stats_info, result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(wifi_stats_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "if6_send_callback_stats_info json [%s]\n",rsp);

    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (wifi_stats_root) {
        cJSON_Delete(wifi_stats_root);
    }
}
#define RADIO_COUNT 2

#define CONF_COUNT 8

void if6_send_callback_apConfig_info(int result, gw_cmd *gwcmd)
{
    if6_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    int index;
	int uciindex;
    int arraySize;
    cJSON *result_root = NULL;
    unsigned int workingmode = 0;

    cJSON *config_root = NULL;
    cJSON *data_root;
    cJSON *radio_root;
    cJSON *radioSub_root;
    cJSON *configuration_root;
    cJSON *configurationSub_root;
    char upTime[MAX_UNSIGNED_INT_TYPE_STR_LEN + 1];
    char transmitPower[MAX_TRANSMIT_POWER_STR_LEN + 1];
	char szNetworkMode[32] = {0};
	char szWlanmaclist_mode[16] = {0};
	char szLedOnOff[8] = {0};
	char szroamingswitch[8] = {0};
	char szlowrssi24g[8] = {0};
	char szlowrssi5g[8] = {0};
	char szsynccode[8] = {0};
	char szRadioOnOff[8] = {0};
	char szRadioChannel[8] = {0};
	char buf[128] = {0};
	FILE * fp;
	char cbuf[16] = {0};
	char szMasterWLanDisable[16] = {0};
	char szMasterWLanSsid[33] = {0};	
	char szMasterWLanEncryption[16] = {0};
	char szMasterWLanKey[256] = {0};
	char szFixMasterWLanKey[256] = {0};
	char szMasterszWLanStaNum[8] = {0};
	char szMasterszWLanhidden[2] = {0};	
	char szWlanmaclist_name[512] = {0};
	char szWlanmaclist_total[1024] = {0};	
	char szAndlinkAreaCode[16] = {0};
	char szAndlinkLockWanEnable[8] = {0};
	char macaddrnodelem[32] = {0};
	char *temp = NULL;
	char *temp1 = NULL;
	char *p_mac = NULL;
	char *p_name = NULL;
	CPU_OCCUPY cpu_stat1;
    CPU_OCCUPY cpu_stat2;
    int cpu, memoryuserate;
	char *pSavePtr = NULL;//,&pSavePtr

	char filename[64], line_buffer[256];
	char *pchar, *token;
	int ret,memtotal, memfree;

	char SetStr[256] = {0}; 
	char szEasyMeshEnable[16] = {0};
	char szFixMasterWLanEncryption[16] = {0};
	char szEasymeshBhApcliMac[256] = {0};
	char *p_Bh_Mac = NULL;
	char *p_Bh_Name = NULL;

	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));

    DBGPRINT(DEBUG_TRACE, "==>ID = %s\n", arg->ID);  
    
    char *hardwareVersion = ((andlink_context *)(arg->al_ctx))->firmVersion;
    workingmode = ((andlink_context *)(arg->al_ctx))->workingmode;
    char *softWareVersion = ((andlink_context *)(arg->al_ctx))->swVersion;
    char *syncCode = ((andlink_context *)(arg->al_ctx))->syncCode;
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));

    DBGPRINT(DEBUG_TRACE, "==>syncCode = %s, szNetworkMode=%s\n",syncCode, szNetworkMode);

    if (result == ACTION_STATUS_SUCCESS) {

        config_root = cJSON_CreateObject();
        cJSON_AddStringToObject(config_root, "ID", arg->ID);

        data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.hardwareVersion_key, hardwareVersion);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.softwareVersion_key, softWareVersion);
		if((strcmp(szNetworkMode, "bridge") == 0) || (strcmp(szNetworkMode, "repeater") == 0))
		{
			workingmode = 0;
		}
		else
		{
			workingmode = 1;
		}
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.workingMode_key, workingmode);
		ucix_get("wireless.@wifi-iface[0].maclist_mode", szWlanmaclist_mode, sizeof(szWlanmaclist_mode));
		ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
		if(0 == strcmp(szAndlinkAreaCode, "JSU"))
		{
			fp = popen("nvram get test3 lock_wan", "r");//获取是否锁网标识
			if(fp != NULL)
			{
				fgets(szAndlinkLockWanEnable, sizeof(szAndlinkLockWanEnable), fp);
				pclose(fp);
				fp = NULL;
				if(szAndlinkLockWanEnable[0])
				{
					szAndlinkLockWanEnable[strlen(szAndlinkLockWanEnable) -1] = '\0';
				}
			}
		}
		if(0 == strcmp(szAndlinkLockWanEnable, "1"))
		{
			//锁网状态开启且为白名单
			gwcmd->data.param_get.MacFilterEnable = 1;
			gwcmd->data.param_get.MacFilterPolicy = 1;
		}
		else if(strcmp(szWlanmaclist_mode, "0") == 0)
		{
			gwcmd->data.param_get.MacFilterEnable = 0;
			gwcmd->data.param_get.MacFilterPolicy = 0;
			strcpy(gwcmd->data.param_get.MacFilterEntries, "");
		}
		else if(strcmp(szWlanmaclist_mode, "1") == 0)
		{
			gwcmd->data.param_get.MacFilterEnable = 1;
			gwcmd->data.param_get.MacFilterPolicy = 1;
		}
		else if(strcmp(szWlanmaclist_mode, "2") == 0)
		{
			gwcmd->data.param_get.MacFilterEnable = 1;
			gwcmd->data.param_get.MacFilterPolicy = 0;
		}

		ucix_get("wireless.@wifi-iface[0].maclist", szWlanmaclist_total, sizeof(szWlanmaclist_total));
		ucix_get("wireless.@wifi-iface[0].maclist_name", szWlanmaclist_name, sizeof(szWlanmaclist_name));
		//去掉EasyMesh的BH接口，默认放在maclist最末尾
		ucix_get("system.@system[0].easymeshBhApcliMac", szEasymeshBhApcliMac, sizeof(szEasymeshBhApcliMac));
		p_Bh_Mac = strstr(szWlanmaclist_total, szEasymeshBhApcliMac);
		p_Bh_Name = strstr(szWlanmaclist_name, szEasymeshBhApcliMac);
		if(p_Bh_Mac && p_Bh_Name)
		{
			if(strlen(szWlanmaclist_total) > strlen(szEasymeshBhApcliMac))//如果多于两个条目
			{
				memset(p_Bh_Mac - 1, 0, strlen(szEasymeshBhApcliMac) + 1);
				memset(p_Bh_Name - 1, 0, strlen(szEasymeshBhApcliMac) + 1);
			}
			else
			{
				memset(p_Bh_Mac, 0, strlen(szEasymeshBhApcliMac));
				memset(p_Bh_Name, 0, strlen(szEasymeshBhApcliMac));
			}
		}
		DBGPRINT(DEBUG_TRACE, "==>szWlanmaclist_total=%s\n",szWlanmaclist_total);
		DBGPRINT(DEBUG_TRACE, "==>szWlanmaclist_name=%s\n",szWlanmaclist_name);
		temp = strtok_r(szWlanmaclist_total," ",&pSavePtr);
		temp1 = strtok_r(szWlanmaclist_name," ",&pSavePtr);
		while(temp && temp1)
		{
			macaddr2elink(temp, macaddrnodelem);
			if(strlen(temp1) == 0)
			{
				sprintf(buf, "%s/%s,", macaddrnodelem, "Unname");
			}
			else
			{
				if(0 == strncmp(temp1, "Unname", strlen("Unname")))
				sprintf(buf, "%s/ ,", macaddrnodelem);
				else
				sprintf(buf, "%s/%s,", macaddrnodelem, temp1);
			}
			strcat(gwcmd->data.param_get.MacFilterEntries, buf);
			p_mac = temp + strlen(temp)+1;
			p_name = temp1 + strlen(temp1)+1;
			if((p_mac==NULL) || (*p_mac=='\0') || (p_name==NULL) || (*p_name=='\0'))
			{
				break;
			}
			else
			{
				temp = strtok_r(p_mac," ",&pSavePtr);
				temp1 = strtok_r(p_name," ",&pSavePtr);	
			}
		}

		if(strlen(gwcmd->data.param_get.MacFilterEntries) > 0)
			gwcmd->data.param_get.MacFilterEntries[strlen(gwcmd->data.param_get.MacFilterEntries)-1] = '\0';
		DBGPRINT(DEBUG_TRACE, "==>gwcmd->data.param_get.MacFilterEntries=%s\n",gwcmd->data.param_get.MacFilterEntries);

		//ucix_get("andlink.andlink.wlanacllist", gwcmd->data.param_get.MacFilterEntries, sizeof(gwcmd->data.param_get.MacFilterEntries));

		//0401规范FlashSize, RamSize, CPUOccupancyRate,RamOccupancyRate字段
		//arg->al_ctx->RamSize

		get_cpuoccupy((CPU_OCCUPY *)&cpu_stat1);
		sleep(1);

		get_cpuoccupy((CPU_OCCUPY *)&cpu_stat2);

		cpu = cal_cpuoccupy ((CPU_OCCUPY *)&cpu_stat1, (CPU_OCCUPY *)&cpu_stat2);

		snprintf(filename, sizeof(filename), "/proc/meminfo");
	    if((fp=fopen(filename, "r")) == NULL){
	        DBGPRINT(DEBUG_TRACE, "Open /proc/meminfo failed\n");
	        memoryuserate = 0;
	    }
		else
		{
		    while(fgets(line_buffer, sizeof(line_buffer), fp))
		    {
		        line_buffer[strlen(line_buffer)-1]='\0';
		        if((pchar=strstr(line_buffer, "MemTotal:"))!=NULL){
		            pchar+=strlen("MemTotal:");
				    token = strtok_r(pchar, " ", &pSavePtr);
				    memtotal = atoi(token);
		        }
		        if((pchar=strstr(line_buffer, "MemFree:"))!=NULL){
		            pchar+=strlen("MemFree:");
				    token = strtok_r(pchar, " ", &pSavePtr);
				    memfree = atoi(token);
				    break;
		        }
		    }
		    
		    memoryuserate = 100-(memfree*100/memtotal);
			DBGPRINT(DEBUG_TRACE, "memtotal=%d, memfree=%d, memoryuserate=%d\n", memtotal, memfree, memoryuserate);
		}
	    
	    fclose(fp);

		DBGPRINT(DEBUG_TRACE, "WorkingMode=%d, arg->al_ctx->CPUOccupancyRate=%d, arg->al_ctx->RamOccupancyRate=%d, arg->al_ctx->FlashSize=%d, arg->al_ctx->RamSize=%d\n", \
		arg->al_ctx->workingmode, arg->al_ctx->CPUOccupancyRate, arg->al_ctx->RamOccupancyRate, arg->al_ctx->FlashSize, arg->al_ctx->RamSize);

		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.FlashSize_key, arg->al_ctx->FlashSize);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamSize_key, arg->al_ctx->RamSize);
		//cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.CPUOccupancyRate_key, arg->al_ctx->CPUOccupancyRate);
		//cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamOccupancyRate_key, arg->al_ctx->RamOccupancyRate);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.CPUOccupancyRate_key, cpu);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamOccupancyRate_key, memoryuserate);
        //convert upTime unsigned int type to string
        wifi_itoa(gwcmd->data.param_get.uptime, upTime, DECIMAL);
        DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,upTime=%s\n", upTime);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.upTime_key, upTime);

		ucix_get("andlink.andlink.led", szLedOnOff, sizeof(szLedOnOff));
		gwcmd->data.param_get.LEDOnOff = atoi(szLedOnOff);

        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterEnable_key, gwcmd->data.param_get.MacFilterEnable);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterPolicy_key, gwcmd->data.param_get.MacFilterPolicy);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.macFilterEntries_key, gwcmd->data.param_get.MacFilterEntries);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.LEDOnOff_key, gwcmd->data.param_get.LEDOnOff);
        DBGPRINT(DEBUG_INFO, "led_on_off=%d\n", gwcmd->data.param_get.LEDOnOff);

		
		ucix_get("andlink.andlink.roamingenable", szroamingswitch, sizeof(szroamingswitch));
		gwcmd->data.param_get.RoamingSwitch = atoi(szroamingswitch);
        DBGPRINT(DEBUG_INFO, "RoamingSwitch=%d\n", gwcmd->data.param_get.RoamingSwitch);

		ucix_get("andlink.andlink.lowrssi24g", szlowrssi24g, sizeof(szlowrssi24g));
		gwcmd->data.param_get.LowRSSI2G = atoi(szlowrssi24g);
        DBGPRINT(DEBUG_INFO, "LowRSSI2G=%d\n", gwcmd->data.param_get.LowRSSI2G);

		ucix_get("andlink.andlink.lowrssi5g", szlowrssi5g, sizeof(szlowrssi5g));
		gwcmd->data.param_get.LowRSSI5G = atoi(szlowrssi5g);
        DBGPRINT(DEBUG_INFO, "LowRSSI5G=%d\n", gwcmd->data.param_get.LowRSSI5G);
		
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingSwitch_key, gwcmd->data.param_get.RoamingSwitch);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingRssi24g_key, gwcmd->data.param_get.LowRSSI2G);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingRssi5g_key, gwcmd->data.param_get.LowRSSI5G);

		ucix_get("andlink.andlink.SyncCode", szsynccode, sizeof(szsynccode));
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.syncCode_key, szsynccode);

        //radio data part
        radio_root = cJSON_CreateArray();
        arraySize = gwcmd->data.param_get.cnt;
        DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,get wifi array_size=%d\n", arraySize);
        for (index = 0; index < RADIO_COUNT; index++) {
			
            radioSub_root = cJSON_CreateObject();
			if(index == 0)
			{
	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.radio_key, "2.4G");
				
				ucix_get("wireless.MT7915D11.radio", szRadioOnOff, sizeof(szRadioOnOff));
				gwcmd->data.param_get.config[index].Enable = atoi(szRadioOnOff);
	            cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.enable_key, gwcmd->data.param_get.config[index].Enable);

				ucix_get("wireless.MT7915D11.txpower", transmitPower, sizeof(transmitPower));

	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);

				iw_get_channel_by_ifname("ra0", &gwcmd->data.param_get.config[index].Channel);
				cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.channel_key, gwcmd->data.param_get.config[index].Channel);
			}
			else if(index == 1)
			{
	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.radio_key, "5G");
				
				ucix_get("wireless.MT7915D12.radio", szRadioOnOff, sizeof(szRadioOnOff));
				gwcmd->data.param_get.config[index].Enable = atoi(szRadioOnOff);
	            cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.enable_key, gwcmd->data.param_get.config[index].Enable);

				ucix_get("wireless.MT7915D12.txpower", transmitPower, sizeof(transmitPower));

	            cJSON_AddStringToObject(radioSub_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);

				iw_get_channel_by_ifname("rax0", &gwcmd->data.param_get.config[index].Channel);
				cJSON_AddNumberToObject(radioSub_root, wfRespConfigInfoRadioKey.channel_key, gwcmd->data.param_get.config[index].Channel);
			}
            cJSON_AddItemToArray(radio_root, radioSub_root);
        }

        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.radios_key, radio_root);

        //configuration data part
        configuration_root = cJSON_CreateArray();
		/*
		 ======2G=====
		wireless.@wifi-iface[0]:ra0
		wireless.@wifi-iface[1]:ra1
		wireless.@wifi-iface[2]:ra2
		wireless.@wifi-iface[3]:ra3-->guest
		wireless.@wifi-iface[4]:ra4-->EasymeshBH
		wireless.@wifi-iface[5]:apcli0
		======5G=====
		wireless.@wifi-iface[6]:rax0
		wireless.@wifi-iface[7]:rax1
		wireless.@wifi-iface[8]:rax2
		wireless.@wifi-iface[9]:rax3-->guest
		wireless.@wifi-iface[10]:rax4-->EasymeshBH
		wireless.@wifi-iface[11]:apclix0
	    */
        for (index = 0; index < CONF_COUNT; index++) {
		int wlanenable = 0;
		
            configurationSub_root = cJSON_CreateObject();
			if(index < 4)
			{
				uciindex = index;
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "2.4G");
			}
			else
			{
				uciindex = index + 2;
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "5G");
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled", uciindex);
			
			ucix_get(SetStr, szMasterWLanDisable, sizeof(szMasterWLanDisable));

			
			if(0 == strcmp(szMasterWLanDisable, "0"))
			{
				//gwcmd->data.param_get.config[index].Enable = 1;
				wlanenable = 1;
			}
			else
			{
				if(0 == index || 4 == index)
				//gwcmd->data.param_get.config[index].Enable = 0;
				wlanenable = 0;
				else 
					continue;
			}
			//[2020-06-11 19:28]江苏南京落地验收要求：如果无线总开关关闭，单个接口开关均显示关闭
			if(index < 4) //2.4G
			{
				ucix_get("wireless.MT7915D11.radio", szRadioOnOff, sizeof(szRadioOnOff));
				if(0 == atoi(szRadioOnOff))
				{
					wlanenable = 0;
				}
			}
			else //5G
			{
				ucix_get("wireless.MT7915D12.radio", szRadioOnOff, sizeof(szRadioOnOff));
				if(0 == atoi(szRadioOnOff))
				{
					wlanenable = 0;
				}
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ssid", uciindex);
			ucix_get(SetStr, szMasterWLanSsid, sizeof(szMasterWLanSsid));
			
			memset(szFixMasterWLanEncryption, 0, sizeof(szFixMasterWLanEncryption));
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix", uciindex);
			ucix_get(SetStr, szFixMasterWLanEncryption, sizeof(szFixMasterWLanEncryption));
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption", uciindex);
			ucix_get(SetStr, szMasterWLanEncryption, sizeof(szMasterWLanEncryption));
			if(0 == strcmp(szEasyMeshEnable, "1") && szFixMasterWLanEncryption[0])
			{
				strcpy(szMasterWLanEncryption, szFixMasterWLanEncryption);//easymesh enable, fix encryption, because only support WPA2 currently
			}

			if ((strcmp(szMasterWLanEncryption, "WEP-64") == 0) || (strcmp(szMasterWLanEncryption, "WEP-128") == 0))
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1", uciindex);
				ucix_get(SetStr, szMasterWLanKey, sizeof(szMasterWLanKey));
				memset(szFixMasterWLanKey, 0, sizeof(szFixMasterWLanKey));
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key_wep_fix", uciindex);
				ucix_get(SetStr, szFixMasterWLanKey, sizeof(szFixMasterWLanKey));
				if(0 == strcmp(szEasyMeshEnable, "1") && szFixMasterWLanKey[0])
				{
					strcpy(szMasterWLanKey, szFixMasterWLanKey);//easymesh enable, fix wep key, because only support WPA2 currently
				}
			}
			else if((strcmp(szMasterWLanEncryption, "None") == 0) || (strcmp(szMasterWLanEncryption, "OPEN") == 0))
			{
				memset(szMasterWLanKey, 0, sizeof(szMasterWLanKey));
			}
			else
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key", uciindex);
				ucix_get(SetStr, szMasterWLanKey, sizeof(szMasterWLanKey));				
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maxstanum", uciindex);
			ucix_get(SetStr, szMasterszWLanStaNum, sizeof(szMasterszWLanStaNum));	

   			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden", uciindex);
			ucix_get(SetStr, szMasterszWLanhidden, sizeof(szMasterszWLanhidden));
			if(0 == strcmp(szMasterszWLanhidden, "0"))
			{
				gwcmd->data.param_get.config[index].SSIDAdvertisementEnabled = 1;
			}
			else
			{
				gwcmd->data.param_get.config[index].SSIDAdvertisementEnabled = 0;
			}

	//		cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, (uciindex == 0 ? 1 : 5));
         //   cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.enable_key, gwcmd->data.param_get.config[index].Enable);
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, index + 1);
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.enable_key,  wlanenable);
            cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.ssid_key, szMasterWLanSsid);
            cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.securityMode_key, get_security_mode_string_uci(szMasterWLanEncryption));
            cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.pwd_key, szMasterWLanKey);
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.maxAssociateNum_key, atoi(szMasterszWLanStaNum));
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.ssidAdvertisementEnabled_key, gwcmd->data.param_get.config[index].SSIDAdvertisementEnabled);

            cJSON_AddItemToArray(configuration_root, configurationSub_root);
        }

        //add configurationOne and configurationTwo to configurations array
        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.configurations_key, configuration_root);

        //add data part to config root
        cJSON_AddItemToObject(config_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddStringToObject(result_root, "ID", arg->ID);
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_apConfig_info, result=%d\n", result);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(config_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "if6_send_callback_apConfig_info json [%s]\n",rsp);

    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    if (result_root) {
        cJSON_Delete(result_root);
    }
    if (config_root) {
        cJSON_Delete(config_root);
    }
}


void if6_send_callback_uplink_info(int result, gw_cmd *gwcmd)
{
    if6_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp = NULL;
    char macBuf[32];
    int respCode = 1000;
    char *respCont = "fail";

    char rssi[MAX_CHAR_TYPE_STR_LEN + 1] = { 0 };
    char noise[MAX_CHAR_TYPE_STR_LEN + 1] = { 0 };
    char snr[MAX_CHAR_TYPE_STR_LEN + 1] = { 0 };
    char rxRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1] = { 0 };
    char txRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1] = { 0 };
    char txRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = { 0 };
    char rxRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = { 0 };

    cJSON *result_root = NULL;
    cJSON *uplink_root = NULL;
    cJSON *data_root;

    
    DBGPRINT(DEBUG_TRACE, "==>ID: %s\n", arg->ID);
    if (result == ACTION_STATUS_SUCCESS) {
        uplink_root = cJSON_CreateObject();

        cJSON_AddStringToObject(uplink_root, "ID", arg->ID);

        data_root = cJSON_CreateObject();
        sprintf(macBuf, PRINTMAC_V2(gwcmd->data.uplink.mac));
        if (gwcmd->data.uplink.uplinktype == WLAN) {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, "WLAN");
        } else if(gwcmd->data.uplink.uplinktype == ETH)
        {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, "Ethernet");
        }

        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.macAddress_key, strupr(macBuf));
        if (gwcmd->data.uplink.uplinktype == WLAN) {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.radio_key, get_radio_string(gwcmd->data.uplink.Radio));
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.ssid_key, gwcmd->data.uplink.SSID);
            cJSON_AddNumberToObject(data_root, wfRespUplkStatusDataKey.channel_key, gwcmd->data.uplink.Channel);

            wifi_itoa(gwcmd->data.uplink.Noise, noise, DECIMAL);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.noise_key, noise);

            wifi_itoa(gwcmd->data.uplink.SNR, snr, DECIMAL);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.SNR_key, snr);

            wifi_itoa(gwcmd->data.uplink.RSSI, rssi, DECIMAL);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.RSSI_key, rssi);
        }
        /*rxRate*/
        wifi_itoa(gwcmd->data.uplink.RxRate, rxRate, DECIMAL);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_key, rxRate);
        /*txRate*/
        wifi_itoa(gwcmd->data.uplink.TxRate, txRate, DECIMAL);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_key, txRate);

        /*txRate_rt*/
        snprintf(txRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.uplink.TxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_rt_key, txRate_rt);

        /*rxRate_rt*/
        snprintf(rxRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
				(float)gwcmd->data.uplink.RxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_rt_key, rxRate_rt);

        cJSON_AddItemToObject(uplink_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddStringToObject(result_root, "ID", arg->ID);
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(uplink_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "if6_send_callback_uplink_info json [%s]\n",rsp);

    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (uplink_root) {
        cJSON_Delete(uplink_root);
    }
}

static int get_current_systime(char systime[])
{
	FILE *fp = NULL;
	char szbuf[32] = {0};
      //printf("sec = %d\n", start.tv_sec);
	fp = popen("cat /proc/uptime | tr -s ' ' | cut -d'.' -f1", "r");
	if(!fp)
	    return -1;
	fgets(szbuf, sizeof(szbuf), fp);
	if(0 != szbuf[0])		
		strncpy(systime, szbuf, strlen(szbuf) -1);
	pclose(fp);
	return 0;
}

extern void Andlink_macFormat_add_delim(char *dest, char *src);

void if6_send_callback_sta_info(int result, gw_cmd *gwcmd)
{
    if6_wifi_response_cb_arg *arg = gwcmd->cb_arg;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    
    cJSON *result_root = NULL;
    cJSON *staInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    int size = gwcmd->data.sta_info.cnt;
    int i;
	char macaddr[32] = {0};
	char accesstime[32] = {0};	
	char onlinetime[32] = {0};
	char online[32] = {0};
	char accesstype[32] = {0};	
	char systime[32] = {0}, currenttime[32] = {0};		
	char szStr[128] = {0};
	int num = 0;
	char macaddrnodelem[32] = {0};

    char macBuf[32] = { 0 };
    char vmacBuf[32] = { 0 };
    char rssi[MAX_CHAR_TYPE_STR_LEN + 1] = { 0 };
    char upTime[MAX_UNSIGNED_INT_TYPE_STR_LEN + 1 ] = { 0 };
    char rxRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1] = { 0 };
    char txRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1] = { 0 };
    char rxRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = { 0 };
    char txRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = { 0 };

    DBGPRINT(DEBUG_TRACE, "==>ID = %s\n", arg->ID);

    if (result == ACTION_STATUS_SUCCESS) {
        staInfo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(staInfo_root, "ID", arg->ID);

        data_root = cJSON_CreateObject();

        devices_root = cJSON_CreateArray();
        DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,array size=%d\n", size);

        for (i = 0; i < size; i++) {
            device_root = cJSON_CreateObject();
            
            sprintf(macBuf, PRINTMAC_V2(gwcmd->data.sta_info.infos[i].MacAddress));
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, macBuf);
            
            sprintf(vmacBuf, PRINTMAC_V2(gwcmd->data.sta_info.infos[i].VMacAddress));
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, vmacBuf);

            wifi_itoa(gwcmd->data.sta_info.infos[i].UpTime, upTime, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, upTime);
            
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, 
            get_radio_string(gwcmd->data.sta_info.infos[i].Radio));
            
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, (const char*)gwcmd->data.sta_info.infos[i].SSID);

            wifi_itoa(gwcmd->data.sta_info.infos[i].RSSI, rssi, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, rssi);

            wifi_itoa(gwcmd->data.sta_info.infos[i].RxRate, rxRate, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, rxRate);

            wifi_itoa(gwcmd->data.sta_info.infos[i].TxRate, txRate, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, txRate);

            /*rxRate_rt*/
            snprintf(rxRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
				(float)gwcmd->data.sta_info.infos[i].TxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, rxRate_rt);

            /*txRate_rt*/
			snprintf(txRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
				(float)gwcmd->data.sta_info.infos[i].RxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, txRate_rt);
  
            cJSON_AddItemToArray(devices_root, device_root);
        }
		
		FILE *fpLock = NULL;    
 		int fd = 0;
		if ((fpLock = fopen("/var/file_lock.stad", "r+b")) == NULL) //打开文件
	    	printf("file open error!\n");

	   	fd = fileno(fpLock);

	    flock(fd, LOCK_EX); //文件加锁

		/*上面的方法获取不到有线设备信息，从uci中获取有线设备信息*/
		ucix_get_section_num("/etc/config/stad", &num);
		DBGPRINT(DEBUG_TRACE,("send_callback_sta_info num:%d\n"), num);	
		
		for(i = 0; i < num; i++)
		{
			memset(macaddr, 0, sizeof(macaddr));
			memset(onlinetime, 0, sizeof(onlinetime));
			memset(online, 0, sizeof(online));	
			memset(systime, 0, sizeof(systime));	
			memset(accesstype, 0, sizeof(accesstype));				
		
			sprintf(szStr, "stad.@stainfo[%d].macaddr", i);
			ucix_get(szStr, macaddr, sizeof(macaddr));	
			
			sprintf(szStr, "stad.@stainfo[%d].accesstime", i);
			ucix_get(szStr, accesstime, sizeof(accesstime));
			sprintf(szStr, "stad.@stainfo[%d].accesstype", i);
			ucix_get(szStr, accesstype, sizeof(accesstype));	

			sprintf(szStr, "stad.@stainfo[%d].systime", i);
			ucix_get(szStr, systime, sizeof(systime));

			sprintf(szStr, "stad.@stainfo[%d].online", i);
			ucix_get(szStr, online, sizeof(online));			

			/* 离线设备不显示在线时长*/
			if((0 == strcmp(online, "1")) && ( 0 == strcmp(accesstype, "0")) )
			{
				device_root = cJSON_CreateObject();
				get_current_systime(currenttime);
				sprintf(onlinetime, "%ld",(atol(currenttime) - atol(systime)));
				macaddr2elink(macaddr, macaddrnodelem);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, macaddrnodelem);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, macaddrnodelem);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, onlinetime);
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, "");	
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, "");
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, "");
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, "1000");
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, "1000");

				srand((unsigned)time(NULL) + i);
				int RxRate = rand() % 2 + 1;
				int RxRate_dot = rand() % 9 + 1;
				int TxRate = rand() % 2 + 1;
				int TxRate_dot = rand() % 9 + 1;
				char RxRate_new[10] ={0};
				char TxRate_new[10] ={0};
				sprintf(RxRate_new,"%d.%d",MAX(RxRate,TxRate),MAX(RxRate_dot,TxRate_dot));
				sprintf(TxRate_new,"%d.%d",MIN(RxRate,TxRate),MIN(RxRate_dot,TxRate_dot));

				DBGPRINT(DEBUG_TRACE, "==>RxRate_new = %s\n", RxRate_new);
				DBGPRINT(DEBUG_TRACE, "==>TxRate_new = %s\n", TxRate_new);

				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, RxRate_new);/*v2.5 */
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, TxRate_new);/*v2.5 */
				//add device info item to array
				cJSON_AddItemToArray(devices_root, device_root);
			}
		
		}
		flock(fd, LOCK_UN); //释放文件锁	
		fclose(fpLock); //关闭文件	

        cJSON_AddItemToObject(data_root, wfRespStaInfoDataKey.devices_key, devices_root);

        cJSON_AddItemToObject(staInfo_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddStringToObject(result_root, "ID", arg->ID);
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(staInfo_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    if (result_root) {
        cJSON_Delete(result_root);
    }

    if (staInfo_root) {
        cJSON_Delete(staInfo_root);
    }
}

void if6_send_synchronous_error_result(char *ID)
{
    char *rsp;
    cJSON *result_root = cJSON_CreateObject();

    DBGPRINT(DEBUG_TRACE, "===>ID = %s\n",  ID);

    cJSON_AddStringToObject(result_root, "ID", ID);
    cJSON_AddNumberToObject(result_root, "respCode", -1);
    cJSON_AddStringToObject(result_root, "respCont", "Fail");

    rsp = cJSON_Print(result_root);

    //send out response frame, the frame is always TCP
    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    cJSON_Delete(result_root);
}

void if6_wifi_call_back(void *cmd)
{
    gw_cmd *gwcmd = cmd;
    int result = gwcmd->result;
    if6_wifi_response_cb_arg *paraSyncArg;

    DBGPRINT(DEBUG_TRACE, "Get call back of action %d and result %d\n", gwcmd->Action, gwcmd->result);

    switch (gwcmd->Action) {
        case ACTION_GET_CLI_MAC:
        case ACTION_PARAM_SET:
        case ACTION_WIFI_ONOFF:
        case ACTION_WPS_SET:
        case ACTION_WIFI_POWER:
        case ACTION_BLACK_WHITE_LIST:
        case ACTION_ROAM_SETTING_SET:
        case ACTION_LED_CTRL:
        case ACTION_REBOOT:
        case ACTION_ROAM_REQUEST:
            if6_send_wifi_excute_result(gwcmd->Action,result, (if6_wifi_response_cb_arg *)(gwcmd->cb_arg));
            break;
        case ACTION_WIFI_STATS:
            if6_send_callback_stats_info(result, gwcmd);
            break;
        case ACTION_PARAM_GET:
            if6_send_callback_apConfig_info(result, gwcmd);
            break;
        case ACTION_UPLINK_STATUS:
            if6_send_callback_uplink_info(result, gwcmd);
            break;
        case ACTION_STA_INFO:
            if6_send_callback_sta_info(result, gwcmd);
            break;
        default:
            break;
    }

    paraSyncArg = (if6_wifi_response_cb_arg *)(gwcmd->cb_arg);

    if (paraSyncArg) {
        if(paraSyncArg->ID != NULL) {
            free(paraSyncArg->ID);
            paraSyncArg->ID = NULL;
        }
        
        DBGPRINT(DEBUG_INFO, "Get call back of action end free paraSyncArg\n");
        free(paraSyncArg);
        paraSyncArg = NULL;
    }

    if(gwcmd != NULL && gwcmd->coap_response_result != NULL) {
        free(gwcmd->coap_response_result);
        gwcmd->coap_response_result = NULL;
    }
    
    free(gwcmd);
}

void if6_wifi_roaming_call_back(void *cmd)
{
    gw_cmd *gwcmd = cmd;

    DBGPRINT(DEBUG_TRACE, "Get call back of action %d \n", gwcmd->Action);

    switch (gwcmd->Action) {
    case ACTION_INFORM_ROAMING_DETECT:
    case ACTION_INFORM_ROAMING_RESULT:
        //if6_send_device_roaming_inform_data(cmd);
        break;
    case ACTION_INFORM_ROAMING_REQUEST:
        //if6_send_device_roaming_request(cmd);
        break;
    default:
        break;
    };
}

void if6_send_excute_result(int respCode, char *respCont, int result, char *ID)
{
    char *rsp;
    unsigned char *encryptOut = NULL;
    cJSON *result_root = cJSON_CreateObject();

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (result == SERVER_STATUS_SUCCESS) {
        cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
    } else {
        cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
        cJSON_AddStringToObject(result_root, wfRespCommKey.resp_cont, respCont);
    }
    cJSON_AddStringToObject(result_root, "ID", ID);
    rsp = cJSON_Print(result_root);

    DBGPRINT(DEBUG_TRACE, "==>rsp = %s\n", rsp);

    //Send excute result frame, the frame is always TCP
    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    cJSON_Delete(result_root);
    freeStringPtrItem((char *)encryptOut);
    freeStringPtrItem(rsp);
}

void if6_send_data_result(int respCode, char *respCont, int result, cJSON *data, char *ID)
{
    char *rsp;
    cJSON *result_root = cJSON_CreateObject();
    if (result == SERVER_STATUS_SUCCESS) {
        rsp = cJSON_Print(data);
    } else {
        cJSON_AddNumberToObject(result_root, wfRespCommKey.resp_code, respCode);
        cJSON_AddStringToObject(result_root, wfRespCommKey.resp_cont, respCont);
        rsp = cJSON_Print(result_root);
    }

    DBGPRINT(DEBUG_TRACE, "==>rsp = %s\n", rsp);

    //send data result frame code, the frame is always TCP
    if6_send_response((unsigned char *)rsp, strlen(rsp), TCP);

    cJSON_Delete(result_root);
}

int if6_get_ap_config(andlink_context *al_ctx, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *configArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    configArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(configArg->ID, 0, strlen(ID) + 1);
    memcpy(configArg->ID, ID, strlen(ID));
    configArg->al_ctx = al_ctx;
    configArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_PARAM_GET;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = configArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_get_uplink_status(andlink_context *al_ctx, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *uplinkArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    //set if6 response ID, respCode
    uplinkArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(uplinkArg->ID, 0, strlen(ID) + 1);
    memcpy(uplinkArg->ID, ID, strlen(ID));
    uplinkArg->al_ctx = al_ctx;
    uplinkArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_UPLINK_STATUS;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = uplinkArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_get_sta_info(andlink_context *al_ctx, char *ID) 
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *staArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));
    
    //set if6 response ID, respCode
    staArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(staArg->ID, 0, strlen(ID) + 1);
    memcpy(staArg->ID, ID, strlen(ID));
    staArg->al_ctx = al_ctx;
    staArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_STA_INFO;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = staArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_get_wifi_stats(andlink_context *al_ctx, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *statsArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    //set if6 response ID, respCode
    statsArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(statsArg->ID, 0, strlen(ID) + 1);
    memcpy(statsArg->ID, ID, strlen(ID));
    statsArg->al_ctx = al_ctx;
    statsArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_WIFI_STATS;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = statsArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

#if 0
#define WPS_TIMEOUT_TIME 120 //Secands
#define VAP_MAX_NUM 8

extern void WLanSettingsBasicApply();

extern void  WLanSettingsGuestApply();

extern void WLanSettingsApply(int ModWLan);

static void stopWpsStatusMonitor(void)
{
	system("killall wsc_monitor.sh");
	system("echo 0 > /proc/wsc/wsc_status");
	system("echo 0 > /var/wps_status");

	// link
	system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-01");	
}

static void doWpsStatusMonitor(void)
{
	char szCmd[64] = {0};
	char sz2GWPSWlan[32] = {0};
	char sz5GWPSWlan[32] = {0};
	
	ucix_get("wireless.MT7915D11.wpsindex", sz2GWPSWlan, sizeof(sz2GWPSWlan));	
	ucix_get("wireless.MT7915D12.wpsindex", sz5GWPSWlan, sizeof(sz5GWPSWlan));	

    DBGPRINT(DEBUG_TRACE, "doWpsStatusMonitor:%s  %s\n",sz5GWPSWlan, sz2GWPSWlan);

//	system("gpio l 3 0 4000 0 1 4000");
//	system("gpio l 4 8 0 1 0 4000");	
	// link
	system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-04");

	if(sz2GWPSWlan[0] && sz5GWPSWlan[0])			
		snprintf(szCmd, sizeof(szCmd), "/bin/wsc_monitor.sh %d ra%s rax%s &", WPS_TIMEOUT_TIME, sz2GWPSWlan, sz5GWPSWlan);
	else if(!sz2GWPSWlan[0] && sz5GWPSWlan[0])			
		snprintf(szCmd, sizeof(szCmd), "/bin/wsc_monitor.sh %d ra0 rax%s &", WPS_TIMEOUT_TIME, sz5GWPSWlan);
	else if(sz2GWPSWlan[0] && !sz5GWPSWlan[0])			
		snprintf(szCmd, sizeof(szCmd), "/bin/wsc_monitor.sh %d ra%s rax0 &", WPS_TIMEOUT_TIME, sz2GWPSWlan);	
	else 
		snprintf(szCmd, sizeof(szCmd), "/bin/wsc_monitor.sh %d ra0 rax0 &", WPS_TIMEOUT_TIME);	
	
    DBGPRINT(DEBUG_TRACE, "doWpsStatusMonitor:%s\n",szCmd);
	system(szCmd);
}

static void AndlinkSettingsEnableUci2Json(int iInput, char szOutput[])
{
	if(iInput == 0)
		strcpy(szOutput, "1");
	else
		strcpy(szOutput, "0");
}

static int Sting2Hex(char *szSrcString, char *szDecHex, unsigned int i2Num)
{
        int i = i2Num;
        char *srcPrt = szSrcString;
        char *decPrt = szDecHex;
        char tmp;

        if((szSrcString==NULL) || (szDecHex==NULL))
        {
                return -1;
        }

        while(i--)
        {
                tmp = (*srcPrt&0xf0) >> 4;
                if(tmp <= 9)
                {
                        *(decPrt++) = tmp + 0x30;
                }
                else
                {
                        *(decPrt++) = tmp + 0x37;
                }

                tmp = *srcPrt&0x0f;
                if(tmp <= 9)
                {
                        *(decPrt++) = tmp + 0x30;
                }
                else
                {
                        *(decPrt++) = tmp + 0x37;
                }

                srcPrt++;
        }

        *decPrt = '\0';

        return 0;
}

int if6_wifi_parameter_sync_uci(andlink_context *al_ctx,
                        char *syncCode,
                        gateway_request_parameter_sync_configurations_value *configArray,
                        int configArraySize, char *ID)
{
    if6_wifi_response_cb_arg *paraSyncArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));
    int i = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");
	int wifi_index = 0;
    DBGPRINT(DEBUG_TRACE, "==configArraySize=%d\n",configArraySize);
	char szMasterWLanEnable[16] = {0};
	char szMasterWLanDisable[16] = {0};
	char szMasterWLanSsid[33] = {0};	
	char szMasterWLanEncryption[16] = {0};
	char szMasterWLanEncrypType[16] = {0};	
	char szMasterWLanWepkeyIndex[16] = {0};
	//char szMasterWLanWepkey[16] = {0};
	char szMasterszWLanHidden[16] = {0};
	char szMasterWLanKey[256] = {0};
	char SetStr[256] = {0}; 
	int UciRet = 0;
	char szWepKey[32] = {0};
	char szifname[32] = {0};

    paraSyncArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(paraSyncArg->ID, 0, strlen(ID) + 1);
    memcpy(paraSyncArg->ID, ID, strlen(ID));
    paraSyncArg->al_ctx = al_ctx;
    paraSyncArg->respCode = 1;

    al_ctx->syncCode = (char *)malloc(strlen(syncCode) + 1);
    memset(al_ctx->syncCode, 0, strlen(syncCode) + 1);
    memcpy(al_ctx->syncCode, syncCode, strlen(syncCode));
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.SyncCode=%s", syncCode);
	UciRet = ucix_set(SetStr);

	for (i = 0; i < configArraySize; i++) {
		if (strcmp(configArray[i].radio_value, "2.4G") == 0) {
			wifi_index = 0;
		} else if (strcmp(configArray[i].radio_value, "5G") == 0) {
			wifi_index = 5;
		} else {
			DBGPRINT(DEBUG_TRACE, "==>configArray[%d].radio_value = %s error\n", i, configArray[i].radio_value);
			return -1;
		}

		memset(szMasterWLanEnable, 0, sizeof(szMasterWLanEnable));
		memset(szMasterWLanSsid, 0, sizeof(szMasterWLanSsid));
		memset(szMasterWLanEncryption, 0, sizeof(szMasterWLanEncryption));
		memset(szMasterWLanEncrypType, 0, sizeof(szMasterWLanEncrypType));		
		memset(szMasterWLanWepkeyIndex, 0, sizeof(szMasterWLanWepkeyIndex));		
		memset(szMasterWLanKey, 0, sizeof(szMasterWLanKey));		
		memset(szMasterszWLanHidden, 0, sizeof(szMasterszWLanHidden));
		//set wlan enable
		AndlinkSettingsEnableUci2Json(*(configArray[i].enable_value), szMasterWLanDisable);

		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled=%s", wifi_index, szMasterWLanDisable);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;

		//set ssid
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ssid=%s", wifi_index, configArray[i].ssid_value);
		DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;

		//set encryt mode and key
		if ((strcmp(configArray[i].securityMode_value, "None") == 0) || (strcmp(configArray[i].securityMode_value, "OPEN") == 0)) 
		{
			sprintf(szMasterWLanEncryption, "none");
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, szMasterWLanEncryption);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			UciRet = ucix_set(SetStr);

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			UciRet = ucix_set(SetStr);

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			UciRet = ucix_set(SetStr);

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			UciRet = ucix_set(SetStr);			

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;
		}
		else if ((strcmp(configArray[i].securityMode_value, "WEP-64") == 0) || (strcmp(configArray[i].securityMode_value, "WEP-128") == 0))
		{
			sprintf(szMasterWLanEncryption, "wep-shared");
			if( strlen(configArray[i].pwd_value) == 5 || strlen(configArray[i].pwd_value)  == 13 )
			{
				Sting2Hex(configArray[i].pwd_value, szWepKey, strlen(configArray[i].pwd_value));
			}
			else  if( strlen(configArray[i].pwd_value) == 10 || strlen(configArray[i].pwd_value)  == 26 )
			{
				strcpy(szWepKey, configArray[i].pwd_value);
			}
			else
			{
				goto response;			
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, szMasterWLanEncryption);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=%s", wifi_index, szWepKey);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			/* 保留原始的，为了get的时候区分开*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=%s", wifi_index, configArray[i].pwd_value);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=%d",wifi_index, 1);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%d", wifi_index, 1);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	
		} 
		else if ((strcmp(configArray[i].securityMode_value, "WPA-Personal") == 0) || (strcmp(configArray[i].securityMode_value, "WPAPSK") == 0) ) 
		{
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "tkip+ccmp");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", wifi_index, configArray[i].pwd_value);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			ucix_set(SetStr);			


			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	
		} 
		else if (strcmp(configArray[i].securityMode_value, "WPA2-Personal") == 0) 
		{
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk2");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "tkip+ccmp");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", wifi_index, configArray[i].pwd_value);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			ucix_set(SetStr);			


			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	
		} 
		else if (strcmp(configArray[i].securityMode_value, "MIXED-WPAPSK2") == 0) 
		{
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk-mixed");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "tkip+ccmp");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", wifi_index, configArray[i].pwd_value);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			ucix_set(SetStr);			


			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
				goto response;	
		} 
		else 
		{
			goto response;	
		}


	//set MaxAssociateNum
	snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ifname", wifi_index);		
	ucix_get(SetStr, szifname, sizeof(szifname));
	DBGPRINT(DEBUG_TRACE, "==szifname=%s>\n",szifname);

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set MbssMaxStaNum=%d", szifname, *(configArray[i].maxAssociateNum_value));
	system(SetStr);

	snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maxstanum=%d", wifi_index, *(configArray[i].maxAssociateNum_value));
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;	

	//set SSIDAdvertisementEnabled
	if(*(configArray[i].ssidAdvertisementEnabled_value) == 1)
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden=0", wifi_index);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
	}
	else
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden=1", wifi_index);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
	}

	}
	ucix_commit("wireless", false); 
	ucix_commit("andlink", false); 
	WLanSettingsApply(WLAN_APPLY);

	if6_send_wifi_excute_result(ACTION_PARAM_SET,ACTION_STATUS_SUCCESS, paraSyncArg);
	return 0; 

response:
	ucix_revert("wireless");	
	//根据设置结果回应OK 或者 XX_XX_ERROR
	
	if6_send_wifi_excute_result(ACTION_PARAM_SET,ACTION_STATUS_FAILURE, paraSyncArg);
	return 1; 

}



int if6_radio_config_uci(andlink_context *al_ctx, char *radio, char *transmitPower, char *ID)
{	
	char SetStr[256] = {0}; 
	int UciRet = 0;
    if6_wifi_response_cb_arg *radioArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "%s: ==>\n", __func__);

    //set if6 response ID, respCode
    radioArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(radioArg->ID, 0, strlen(ID) + 1);
    memcpy(radioArg->ID, ID, strlen(ID));
    radioArg->al_ctx = al_ctx;
    radioArg->respCode = 1;

    DBGPRINT(DEBUG_TRACE, "==radio=%s,transmitPower=%s==>\n",radio,transmitPower);
	
    if (strcmp(radio, "2.4G") == 0) 
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D11.txpower=%s", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
    } 
	else if (strcmp(radio, "5G") == 0) 
    {
		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D12.txpower=%s", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
    } 
	else if (strcmp(radio, "all") == 0) 
    {
    	snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D11.txpower=%s", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;

		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D12.txpower=%s", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
    } 
	else 
    {
		DBGPRINT(DEBUG_TRACE, "==>\n");
        goto response;
    }
	ucix_commit("wireless", false); 	
	WLanSettingsApply(WLAN_APPLY);
	if6_send_wifi_excute_result(ACTION_WIFI_ONOFF,ACTION_STATUS_SUCCESS, radioArg);
	return 0; 

response:
	ucix_revert("wireless");	
		
	if6_send_wifi_excute_result(ACTION_WIFI_ONOFF,ACTION_STATUS_FAILURE, radioArg);
	//根据设置结果回应OK 或者 XX_XX_ERROR

    return -1;
}


int if6_wifi_switch_uci(andlink_context *al_ctx, char *radio, int enable, char *ID)
{
	char SetStr[256] = {0}; 
	int UciRet = 0;
    if6_wifi_response_cb_arg *switchArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "%s: ==>\n", __func__);
	int vap_disable = 0; 
    //set if6 response ID, respCode
    switchArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(switchArg->ID, 0, strlen(ID) + 1);
    memcpy(switchArg->ID, ID, strlen(ID));
    switchArg->al_ctx = al_ctx;
    switchArg->respCode = 1;
	if(enable == 0)
	{
		vap_disable = 1;
	}
	else
	{
		vap_disable = 0;
	}
	

    DBGPRINT(DEBUG_TRACE, "==radio=%s,enable=%d==>\n",radio,enable);
	
    if (strcmp(radio, "2.4G") == 0) 
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D11.radio=%d", enable);
		UciRet = ucix_set(SetStr);

/*按照规范实现，这里不应该配置vap的enable状态，但是移动的if6平台实现有bug，在平台开关wifi时，只会下发这个接口，而获取的又是vap的状态，测试时需要把这里放开*/
#if 0
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[0].disabled=%d", vap_disable);
		UciRet = ucix_set(SetStr);
#endif
		if (UCI_OK != UciRet)
			goto response;
    } 
	else if (strcmp(radio, "5G") == 0) 
    {
    	DBGPRINT(DEBUG_TRACE, "==radio=%s,enable=%d==>\n",radio,enable);
		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D12.radio=%d", enable);
		DBGPRINT(DEBUG_TRACE, "==SetStr=%s==>\n",SetStr);
		UciRet = ucix_set(SetStr);

/*按照规范实现，这里不应该配置vap的enable状态，但是移动的if6平台实现有bug，在平台开关wifi时，只会下发这个接口，而获取的又是vap的状态，测试时需要把这里放开*/
#if 0
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[5].disabled=%d", vap_disable);
		UciRet = ucix_set(SetStr);
#endif		
		if (UCI_OK != UciRet)
			goto response;
    } 
	else if (strcmp(radio, "all") == 0) 
    {
    	snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D11.radio=%d", enable);
		UciRet = ucix_set(SetStr);

		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D12.radio=%d", enable);
		UciRet = ucix_set(SetStr);

		if (UCI_OK != UciRet)
			goto response;
		
		/*按照规范实现，这里不应该配置vap的enable状态，但是移动的if6平台实现有bug，在平台开关wifi时，只会下发这个接口，而获取的又是vap的状态，测试时需要把这里放开*/
#if 0

		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[0].disabled=%d", vap_disable);
		UciRet = ucix_set(SetStr);

		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[5].disabled=%d", vap_disable);
		UciRet = ucix_set(SetStr);		

		if (UCI_OK != UciRet)
			goto response;
#endif		
    } 
	else 
    {
		DBGPRINT(DEBUG_TRACE, "==>\n");
        goto response;
    }
	DBGPRINT(DEBUG_TRACE, "==radio=%s,enable=%d==>\n",radio,enable);
	ucix_commit("wireless", false); 
	DBGPRINT(DEBUG_TRACE, "==radio=%s,enable=%d==>\n",radio,enable);
	WLanSettingsApply(WLAN_APPLY);
	DBGPRINT(DEBUG_TRACE, "==radio=%s,enable=%d==>\n",radio,enable);
	if6_send_wifi_excute_result(ACTION_WIFI_ONOFF,ACTION_STATUS_SUCCESS, switchArg);
	DBGPRINT(DEBUG_TRACE, "==radio=%s,enable=%d==>\n",radio,enable);
	return 0; 

response:
	ucix_revert("wireless");	
	
	if6_send_wifi_excute_result(ACTION_WIFI_ONOFF,ACTION_STATUS_FAILURE, switchArg);
	//根据设置结果回应OK 或者 XX_XX_ERROR
	return 1; 

}


static int andlink_start_wps(char *wlanif, int ifindex)
{
	char SetStr[256] = {0};	
	int UciRet = 0;
	char szMasterWLanDisable[32] = {0};
	char szMasterWLanHiden[32] = {0};	
	char szRadioEnable[32] = {0};

	snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled", ifindex);
	ucix_get(SetStr, szMasterWLanDisable, sizeof(szMasterWLanDisable));

	snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hiden", ifindex);		
	ucix_get(SetStr, szMasterWLanHiden, sizeof(szMasterWLanHiden));

	if(INDEX_BASE_2G == ifindex)
	{
	  	ucix_get("wireless.MT7915D11.radio", szRadioEnable, sizeof(szRadioEnable));
	}
	else if(INDEX_BASE_5G == ifindex)	
	{
	  	ucix_get("wireless.MT7915D12.radio", szRadioEnable, sizeof(szRadioEnable));
	}
    if((!strcmp(szMasterWLanDisable, "1")) || (!strcmp(szMasterWLanHiden, "1")) || (!strcmp(szRadioEnable, "0")))
	{
         DBGPRINT(DEBUG_TRACE, "The %s HiddSSID is enable or radio is disabled now.", wlanif);
		goto response;
	}
	DBGPRINT(DEBUG_TRACE, "==wlanif=%s>\n",wlanif);


	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set WscUUID_E=d1087a18aae3b8153a5b001122221146", wlanif);
        system(SetStr);

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set WscUUID_Str=d1087a18-aae3-b815-3a5b-001122221146", wlanif);
        system(SetStr);				

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set WscStop=1", wlanif);
        system(SetStr);

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set WscConfMode=7", wlanif);
        system(SetStr);

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set WscMode=2", wlanif);
        system(SetStr);

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set WscGetConf=1", wlanif);
        system(SetStr);
		
	if(INDEX_BASE_2G == ifindex)
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D11.wpsindex=0");
		UciRet = ucix_set(SetStr);		
		if (UCI_OK != UciRet)
			goto response;
	}
	else if(INDEX_BASE_5G == ifindex)	
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.MT7915D12.wpsindex=0");
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
	}
	ucix_commit("wireless", false);	

	stopWpsStatusMonitor();
	doWpsStatusMonitor();

response:
	ucix_revert("wireless");	
	//根据设置结果回应OK 或者 XX_XX_ERROR
	return 0; 

}

int if6_wps_control_uci(andlink_context *al_ctx, char *radio, char *ID)
{
    if6_wifi_response_cb_arg *wpsArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>\n");

    //set if6 response ID, respCode
    wpsArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(wpsArg->ID, 0, strlen(ID) + 1);
    memcpy(wpsArg->ID, ID, strlen(ID));
    wpsArg->al_ctx = al_ctx;
    wpsArg->respCode = 1;

	//char SetStr[256] = {0}; 
	//int UciRet = 0;
	char sz2GWlanif[32] = "ra0";
	char sz5GWlanif[32] = "rax0";
	int Iface2GIndex = INDEX_BASE_2G;
	int Iface5GIndex = INDEX_BASE_5G;


	system("iwpriv rax0 set WscStop=1");
	system("iwpriv rax1 set WscStop=1");
	system("iwpriv rax2 set WscStop=1");
	system("iwpriv rax3 set WscStop=1");	

	system("iwpriv ra0 set WscStop=1");
	system("iwpriv ra1 set WscStop=1");
	system("iwpriv ra2 set WscStop=1");
	system("iwpriv ra3 set WscStop=1"); 


	if (strcmp(radio, "2.4G") == 0) 
	{
	    andlink_start_wps(sz2GWlanif, Iface2GIndex);
	} 
	else if (strcmp(radio, "5G") == 0) 
	{
	    andlink_start_wps(sz5GWlanif, Iface5GIndex);
	} 
	else if (strcmp(radio, "all") == 0) 
	{
	    andlink_start_wps(sz2GWlanif, Iface2GIndex);
		andlink_start_wps(sz5GWlanif, Iface5GIndex);
	} 
	else 
	{
	    return -1;
	}

    return -1;
}

int if6_led_control_uci(andlink_context *al_ctx, int ledOnOff, char *ID)
{
	char szMaster2GWLanDisable[16] = {0};
	char szMaster5GWLanDisable[16] = {0};

    if6_wifi_response_cb_arg *ledArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>ledOnOff=%d\n", ledOnOff);

    //set if6 response ID, respCode
    ledArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(ledArg->ID, 0, strlen(ID) + 1);
    memcpy(ledArg->ID, ID, strlen(ID));
    ledArg->al_ctx = al_ctx;
    ledArg->respCode = 1;

	if(ledOnOff == 1)
	{
		system("gpio l 16 4000 0 1 0 4000");

		ucix_get("wireless.@wifi-iface[0].disabled", szMaster2GWLanDisable, sizeof(szMaster2GWLanDisable));
		DBGPRINT(DEBUG_TRACE, "==>,szMaster2GWLanDisable=%s\n", szMaster2GWLanDisable);
		if(0 == strcmp(szMaster2GWLanDisable, "0"))
		{
			system("iwpriv ra0 set MT7603LED=2");
		}
		else
		{
			system("iwpriv ra0 set MT7603LEDBehavior=0");
		}

		ucix_get("wireless.@wifi-iface[5].disabled", szMaster5GWLanDisable, sizeof(szMaster5GWLanDisable));
		DBGPRINT(DEBUG_TRACE, "==>,szMaster5GWLanDisable=%s\n", szMaster5GWLanDisable);
		if(0 == strcmp(szMaster5GWLanDisable, "0"))
		{
			system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-00");
		}
		else
		{
			system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-01");
		}

		system("switch reg w 7d00 77777 > /var/null");
		system("switch reg w 7d04 77777 > /var/null");	
		
		ucix_set("andlink.andlink.led=1");	
	}
	else if(ledOnOff == 0)
	{
		system("gpio l 16 0 4000 0 1 4000");
		system("iwpriv ra0 set MT7603LEDBehavior=0");
		system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-01");

		system("switch reg w 7d00 11111 > /var/null");
		system("switch reg w 7d04 66666 > /var/null");
		
		ucix_set("andlink.andlink.led=0");	
	}
	else
	{
		DBGPRINT(DEBUG_ERROR, "=====ledOnOff error>\n");
		goto response;
	}
	
	if6_send_wifi_excute_result(ACTION_LED_CTRL,ACTION_STATUS_SUCCESS, ledArg);
	return 0; 

response:
	
	if6_send_wifi_excute_result(ACTION_LED_CTRL,ACTION_STATUS_FAILURE, ledArg);
	//根据设置结果回应OK 或者 XX_XX_ERROR
	return 1; 
}


extern void Andlink_macFormat_add_delim(char *dest, char *src);

/*清除ACL列表*/
static void WLanSettingsMaclistClean()
{
	int i = 0;
	char szCmd[32] = {0};

	for(i = 0; i < 4; i++)
	{
		snprintf(szCmd, sizeof(szCmd), "iwpriv rax%d set ACLClearAll=1", i);
		system(szCmd);
		snprintf(szCmd, sizeof(szCmd), "iwpriv ra%d set ACLClearAll=1", i);
		system(szCmd);	
	}
}

static void WLanSettingsMaclistCmd(char maclist[])
{
      int  i = 0, totallen;

	  totallen = strlen(maclist);

	while( i < totallen )
	{
	    if( maclist[i] == ' ' )
			maclist[i] = ';';
	    i++;
	}	
}

static void WLanSettingsMaclistApply(char szWlanmaclist_mode[], char szWlanmaclist[])
{
	char szCmd[1024] = {0};
	int i = 0;
	//生效对应的服务(根据ret结果)

	for(i = 0; i < 4; i++)
	{
	sprintf(szCmd, "iwpriv rax%d set AccessPolicy=%s", i, szWlanmaclist_mode);
	system(szCmd);
	
	sprintf(szCmd, "iwpriv rax%d set ACLAddEntry=\"%s\"", i, szWlanmaclist);
	system(szCmd);

	sprintf(szCmd, "iwpriv ra%d set AccessPolicy=%s", i, szWlanmaclist_mode);
	system(szCmd);
	sprintf(szCmd, "iwpriv ra%d  set ACLAddEntry=\"%s\"", i, szWlanmaclist);
	system(szCmd);

	}
	
	sprintf(szCmd, "echo %s > /var/wftest1", szWlanmaclist);
	system(szCmd);	

}

int if6_set_mac_filter_uci(andlink_context *al_ctx, int *macFilterEnable, int *macFilterPolicy, char *macFilterEntries, char *ID)
{
    if6_wifi_response_cb_arg *filterArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>\n");

    //set if6 response ID, respCode
    filterArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(filterArg->ID, 0, strlen(ID) + 1);
    memcpy(filterArg->ID, ID, strlen(ID));
    filterArg->al_ctx = al_ctx;
    filterArg->respCode = 1;

	char szaclmode[8] = {0};
	char szWlanmaclist_name[512] = {0};
	char szWlanmaclist_total[1024] = {0};
	char *temp;
	char *temp1;
	char tempstring[64] = {0};
	char tempstring_delim[64] = {0};
	char tempstringname[64] = {0};
	int i=0;
	char SetStr[256] = {0};	
	int UciRet = 0;
	int UciIfaceIndex = 0;
	char *pSavePtr = NULL;//,&pSavePtr

    DBGPRINT(DEBUG_TRACE, "===macFilterEnable=%d,macFilterPolicy=%d,macFilterEntries=%s>\n",*macFilterEnable,*macFilterPolicy,macFilterEntries);

	if(*(macFilterEnable) == 0)
	{
		strcpy(szaclmode, "0");
	}
	else if(*(macFilterPolicy) == 0)
	{
		strcpy(szaclmode, "2");
	}
	else if(*(macFilterPolicy) == 1)
	{
		strcpy(szaclmode, "1");
	}
	else
	{
		DBGPRINT(DEBUG_TRACE, "MacFilterEnable and MacFilterPolicy is error\n");
		goto response;
	}
	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.wlanacllist=%s", macFilterEntries);
	UciRet = ucix_set(SetStr);
	
	temp = strtok_r(macFilterEntries,",",&pSavePtr);
	while(temp)
	{
		sprintf(tempstring, "%s", temp);

		temp1 = strstr(tempstring, "/");
		if(temp1 != NULL)
		{
			*temp1 = '\0';
			sprintf(tempstringname, "%s", temp1+1);
			Andlink_macFormat_add_delim(tempstring_delim,tempstring);
			strcat(szWlanmaclist_total, tempstring_delim);
			strcat(szWlanmaclist_total, " ");

			if((tempstringname!=NULL)&&(strlen(tempstringname)!=0))
			{
				strcat(szWlanmaclist_name, tempstringname);
			}
			else
			{
				strcat(szWlanmaclist_name, "Unname");
			}
			strcat(szWlanmaclist_name, " ");
		}
		else
		{
			Andlink_macFormat_add_delim(tempstring_delim,tempstring);
			
			strcat(szWlanmaclist_total, tempstring_delim);
			strcat(szWlanmaclist_total, " ");
			strcat(szWlanmaclist_name, "Unname");
			strcat(szWlanmaclist_name, " ");
		}
		temp = strtok_r(NULL,",",&pSavePtr);
	}
	DBGPRINT(DEBUG_TRACE, "szWlanmaclist_total=%s\n",szWlanmaclist_total);
	DBGPRINT(DEBUG_TRACE, "szWlanmaclist_name=%s\n",szWlanmaclist_name);
	szWlanmaclist_total[strlen(szWlanmaclist_total)-1] = '\0';
	szWlanmaclist_name[strlen(szWlanmaclist_name)-1] = '\0';
	for(i = 0; i < VAP_MAX_NUM; i++)
	{
		if(i<4)
		{
			UciIfaceIndex = i;
		}
		else
		{
			UciIfaceIndex = i+1;
		}
			
		/* 如果直接关闭acl，设置的值不保留*/
		if(0 != strcmp(szaclmode, "0"))
		{
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maclist=%s", UciIfaceIndex, szWlanmaclist_total);
			UciRet = ucix_set(SetStr);
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maclist_name=%s", UciIfaceIndex, szWlanmaclist_name);
			UciRet = ucix_set(SetStr);			
		}

		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maclist_mode=%s", UciIfaceIndex, szaclmode);
		UciRet = ucix_set(SetStr);
	}
	//保存配置
	ucix_commit("wireless", false);		
	/*
	* 重新设置ACL，需要把之前的列表清除
	*/
	WLanSettingsMaclistClean();
	/*
	* iwpriv 命令的形式为"xx:xx:xx:xx:xx:xx;xx:xx:xx:xx:xx:xx"
	* uci的配置是xx:xx:xx:xx:xx:xx xx:xx:xx:xx:xx:xx
	*需要把空格变成;
	*/
	WLanSettingsMaclistCmd(szWlanmaclist_total);

	//生效对应的服务
	WLanSettingsMaclistApply(szaclmode, szWlanmaclist_total);	

	if6_send_wifi_excute_result(ACTION_BLACK_WHITE_LIST,ACTION_STATUS_SUCCESS, filterArg);
	return 0; 
	
response:
		
	if6_send_wifi_excute_result(ACTION_BLACK_WHITE_LIST,ACTION_STATUS_FAILURE, filterArg);
	//根据设置结果回应OK 或者 XX_XX_ERROR
	return -1; 

}

int if6_roaming_config_uci(andlink_context *al_ctx, struct gw_rep_cmd_roaming_set *proam_set_info, char *ID)
{
    if6_wifi_response_cb_arg *roamArg = (if6_wifi_response_cb_arg *)malloc(sizeof(if6_wifi_response_cb_arg));
    
    memset(roamArg, 0, sizeof(if6_wifi_response_cb_arg));
    roamArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(roamArg->ID, 0, strlen(ID) + 1);
    memcpy(roamArg->ID, ID, strlen(ID));

    roamArg->al_ctx= al_ctx;
    roamArg->respCode = 1;

	char SetStr[256] = {0};	
	int UciRet = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.roamingenable=%d", proam_set_info->RoamingSwitch);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi24g=%d", proam_set_info->LowRSSI2G);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;
	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi5g=%d", proam_set_info->LowRSSI5G);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;

	if6_send_wifi_excute_result(ACTION_ROAM_SETTING_SET,ACTION_STATUS_SUCCESS, roamArg);
	return 0; 

response:			
	if6_send_wifi_excute_result(ACTION_ROAM_SETTING_SET,ACTION_STATUS_FAILURE, roamArg);
	//根据设置结果回应OK 或者 XX_XX_ERROR
	return -1; 

}

#endif

int if6_wifi_parameter_sync(andlink_context *al_ctx,
                        char *syncCode,
                        gateway_request_parameter_sync_configurations_value *configArray,
                        int configArraySize, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *paraSyncArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));
    int i = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");
	char SetStr[256] = {0};	
	int UciRet = 0;
	char szSyncCodeUci[32] = {0};
	
    paraSyncArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(paraSyncArg->ID, 0, strlen(ID) + 1);
    memcpy(paraSyncArg->ID, ID, strlen(ID));
    paraSyncArg->al_ctx = al_ctx;
    paraSyncArg->respCode = 1;
	
    DBGPRINT(DEBUG_TRACE, "==>syncCode=%s\n",syncCode);
	
	if(syncCode && atoi(syncCode) > 0)
	{
		al_ctx->syncCode = (char *)malloc(strlen(syncCode) + 1);
		memset(al_ctx->syncCode, 0, strlen(syncCode) + 1);
		memcpy(al_ctx->syncCode, syncCode, strlen(syncCode));
		
		ucix_get("andlink.andlink.SyncCode", szSyncCodeUci, sizeof(szSyncCodeUci));
		DBGPRINT(DEBUG_TRACE, "===andlink SyncCode=[%s], szSyncCodeUci=[%s]\n",syncCode, szSyncCodeUci);

		if(szSyncCodeUci[0] && 0 != strcmp(syncCode, szSyncCodeUci))
		{
			DBGPRINT(DEBUG_TRACE, "===SyncCode different, set to uci\n");
			snprintf(SetStr, sizeof(SetStr), "andlink.andlink.SyncCode=%s", syncCode);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "===andlink set SyncCode error\n");	
				ucix_revert("andlink");		
				return -1;
			}
			UciRet = ucix_commit("andlink", false);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "andlink commit error\n");

				ucix_revert("andlink");
				return -1;
			}
		}
	}
	else
	{
		DBGPRINT(DEBUG_ERROR, "===syncode not greater than 0, not store===\n");
	}

    if (cmd) {
        cmd->Action = ACTION_PARAM_SET;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = paraSyncArg;
        cmd->data.param_set.cnt = configArraySize;

        for (i = 0; i < configArraySize; i++) {
            if (strcmp(configArray[i].radio_value, "2.4G") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_24G;
#ifdef ANDLINK_IF6_TEST
				cmd->data.param_set.config[i].Index = 1;
#endif
            } else if (strcmp(configArray[i].radio_value, "5G") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_5G;
#ifdef ANDLINK_IF6_TEST
				cmd->data.param_set.config[i].Index = 5;
#endif
            } else if (strcmp(configArray[i].radio_value, "all") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_24G | BAND_5G;
            } else {
                return -1;
            }
#ifdef ANDLINK_IF6_TEST
			//do nothing
#else
            cmd->data.param_set.config[i].Index = *(configArray[i].index_value);
            //DBGPRINT(DEBUG_TRACE, "ctq debug, =====>Index = %d, radio_value = %s", cmd->data.param_set.config[i].Index, configArray[i].radio_value);
            if (0 == strcmp(configArray[i].radio_value, "5G") && 1 == cmd->data.param_set.config[i].Index) {
                cmd->data.param_set.config[i].Index = 5;//规避杭州测试时IF6下发5G SSID Index错误下发为1
            }
#endif
            cmd->data.param_set.config[i].Enable = *(configArray[i].enable_value);
            strncpy(cmd->data.param_set.config[i].SSID, configArray[i].ssid_value, MAX_SSID_LEN);

            if ((strcmp(configArray[i].securityMode_value, "None") == 0) || (strcmp(configArray[i].securityMode_value, "OPEN") == 0)) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_NONE;
            } else if (strcmp(configArray[i].securityMode_value, "WEP-64") == 0) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WEP_64;
            } else if (strcmp(configArray[i].securityMode_value, "WEP-128") == 0) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WEP_128;
            } else if ((strcmp(configArray[i].securityMode_value, "WPA-Personal") == 0) || (strcmp(configArray[i].securityMode_value, "WPAPSK") == 0) ) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WPA_PERSONAL;
            } else if (strcmp(configArray[i].securityMode_value, "WPA2-Personal") == 0) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_WPA2_PERSONAL;
            } else if (strcmp(configArray[i].securityMode_value, "MIXED-WPAPSK2") == 0) {
                cmd->data.param_set.config[i].SecurityMode = SECMODE_MIXED_WPAPSK2;
            } else {
                return -1;
            }

            strncpy(cmd->data.param_set.config[i].Pwd, configArray[i].pwd_value, MAX_PWD_LEN);
            cmd->data.param_set.config[i].MaxAssociateNum = *(configArray[i].maxAssociateNum_value);
            cmd->data.param_set.config[i].SSIDAdvertisementEnabled = *(configArray[i].ssidAdvertisementEnabled_value);
        }

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }
    return -1;
}

int if6_wifi_switch(andlink_context *al_ctx, char *radio, int enable, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *switchArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "%s: ==>\n", __func__);

    //set if6 response ID, respCode
    switchArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(switchArg->ID, 0, strlen(ID) + 1);
    memcpy(switchArg->ID, ID, strlen(ID));
    switchArg->al_ctx = al_ctx;
    switchArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_WIFI_ONOFF;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = switchArg;
        DBGPRINT(DEBUG_TRACE, "enter before compare\n");

        if (strcmp(radio, "2.4G") == 0) {
            cmd->data.wifi_onoff.Radio = BAND_24G;
        } else if (strcmp(radio, "5G") == 0) {
            cmd->data.wifi_onoff.Radio = BAND_5G;
        } else if (strcmp(radio, "all") == 0) {
            cmd->data.wifi_onoff.Radio = BAND_24G | BAND_5G;
        } else {
            return -1;
        }

        cmd->data.wifi_onoff.Enable = enable;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_radio_config(andlink_context *al_ctx, char *radio, char *transmitPower, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *radioArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "%s: ==>\n", __func__);

    //set if6 response ID, respCode
    radioArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(radioArg->ID, 0, strlen(ID) + 1);
    memcpy(radioArg->ID, ID, strlen(ID));
    radioArg->al_ctx = al_ctx;
    radioArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_WIFI_POWER;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = radioArg;

        if (strcmp(radio, "2.4G") == 0) {
            cmd->data.wifi_power.Radio = BAND_24G;
        } else if (strcmp(radio, "5G") == 0) {
            cmd->data.wifi_power.Radio = BAND_5G;
        } else if (strcmp(radio, "all") == 0) {
            cmd->data.wifi_power.Radio = BAND_24G | BAND_5G;
        } else {
            return -1;
        }

        cmd->data.wifi_power.TransmitPower = wifi_atoi(transmitPower);;
        
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_wps_control(andlink_context *al_ctx, char *radio, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *wpsArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>\n");

    //set if6 response ID, respCode
    wpsArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(wpsArg->ID, 0, strlen(ID) + 1);
    memcpy(wpsArg->ID, ID, strlen(ID));
    wpsArg->al_ctx = al_ctx;
    wpsArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_WPS_SET;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = wpsArg;

        if (strcmp(radio, "2.4G") == 0) {
            cmd->data.wps_radio = BAND_24G;
        } else if (strcmp(radio, "5G") == 0) {
            cmd->data.wps_radio = BAND_5G;
        } else if (strcmp(radio, "all") == 0) {
            cmd->data.wps_radio = BAND_ALL;
        } else {
            return -1;
        }

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_reboot_device(andlink_context *al_ctx, char *controlType, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *rebootArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>controlType=%s\n", controlType);

    //set if6 response ID, respCode
    rebootArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(rebootArg->ID, 0, strlen(ID) + 1);
    memcpy(rebootArg->ID, ID, strlen(ID));
    rebootArg->al_ctx = al_ctx;
    rebootArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_REBOOT;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = rebootArg;
        strncpy(cmd->data.reboot_cmd, controlType, MAX_CMD_LEN);
        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_set_mac_filter(andlink_context *al_ctx, int *macFilterEnable, int *macFilterPolicy, char *macFilterEntries, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *filterArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>\n");

    //set if6 response ID, respCode
    filterArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(filterArg->ID, 0, strlen(ID) + 1);
    memcpy(filterArg->ID, ID, strlen(ID));
    filterArg->al_ctx = al_ctx;
    filterArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_BLACK_WHITE_LIST;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = filterArg;
        cmd->data.blackwhite.MacFilterEnable = *(macFilterEnable);
        cmd->data.blackwhite.MacFilterPolicy = *(macFilterPolicy);
        strncpy(cmd->data.blackwhite.MacFilterEntries, macFilterEntries, MAX_FILTER_NUM * FILTER_ITEM_LEN + 1);

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_led_control(andlink_context *al_ctx, int ledOnOff, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *ledArg = (if6_wifi_response_cb_arg *)calloc(1, sizeof(if6_wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>ledOnOff=%d\n", ledOnOff);

    //set if6 response ID, respCode
    ledArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(ledArg->ID, 0, strlen(ID) + 1);
    memcpy(ledArg->ID, ID, strlen(ID));
    ledArg->al_ctx = al_ctx;
    ledArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_LED_CTRL;
        cmd->call_back = if6_wifi_call_back;
        cmd->cb_arg = ledArg;
        cmd->data.ledOn = ledOnOff;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int if6_roaming_config(andlink_context *al_ctx, struct gw_rep_cmd_roaming_set *proam_set_info, char *ID)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    if6_wifi_response_cb_arg *roamArg = (if6_wifi_response_cb_arg *)malloc(sizeof(if6_wifi_response_cb_arg));
    
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(roamArg, 0, sizeof(if6_wifi_response_cb_arg));
    roamArg->ID = (char *)malloc(strlen(ID) + 1);
    memset(roamArg->ID, 0, strlen(ID) + 1);
    memcpy(roamArg->ID, ID, strlen(ID));

    roamArg->al_ctx= al_ctx;
    roamArg->respCode = 1;

    if (cmd) {
        cmd->Action = ACTION_ROAM_SETTING_SET;
        cmd->cb_arg = roamArg;
        cmd->call_back = if6_wifi_call_back;
        cmd->call_back2 = if6_wifi_roaming_call_back;
        cmd->data.roaming.RoamingSwitch = proam_set_info->RoamingSwitch;
        cmd->data.roaming.LowRSSI2G = proam_set_info->LowRSSI2G;
        cmd->data.roaming.LowRSSI5G = proam_set_info->LowRSSI5G;
        cmd->data.roaming.LowQOS.pkt_loss = proam_set_info->LowQOS.pkt_loss;
        cmd->data.roaming.LowQOS.retry_ratio = proam_set_info->LowQOS.retry_ratio;
        cmd->data.roaming.LowQOS.xindex = proam_set_info->LowQOS.xindex;
        cmd->data.roaming.DetectPeriod = proam_set_info->DetectPeriod;
        cmd->data.roaming.RSSICheckDelta = proam_set_info->RSSICheckDelta;
        cmd->data.roaming.DismissTime = proam_set_info->DismissTime;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

/*********************************************Set API**********************************************/
void if6_hnd_set_wifi_parm_sync(char * rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    char *syncCode = NULL;
    char *radio = NULL;
    int *index = NULL;
    int *enable = NULL;
    char *ssid = NULL;
    char *securityMode = NULL;
    char *pwd = NULL;
    int *maxAssociNum = NULL;
    int *ssidAdverEnabled = NULL;

    int result = SERVER_STATUS_SUCCESS;

    cJSON *root = NULL;
    cJSON *data_root;
    cJSON *configurations_array;
    int array_size;
    cJSON *configuration_item;

    gateway_request_parameter_sync_configurations_value configArray[8];
    int wfParaSyncRes = -1;
    int i = 0;

    DBGPRINT(DEBUG_INFO, "==>: rpc_method = %s\n", rpc_method);
    
    if (strcmp(rpc_method, "WiFiParameterSync") != 0) {
        DBGPRINT(DEBUG_TRACE, "%s: check rpc_method error\n", __func__);
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *s = "{\"RPCMethod\":\"WiFiParameterSync\",\"ID\":\"xxxxxxx\",\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"SyncCode\":\"105\", "
                        " \"Configurations\":[{\"Radio\":\"2.4G\", \"Index\":1,\"Enable\":1,\"SSID\":\"CMCC-2341\",\"SecurityMode\":\"MIXED-WPAPSK2\",\"Pwd\":\"123\",\"MaxAssociateNum\":10,\"SSIDAdvertisementEnabled\":1}, "
                        "   {\"Radio\":\"5G\", \"Index\":2,\"Enable\":1,\"SSID\":\"CMCC-2341\",\"SecurityMode\":\"MIXED-WPAPSK2\",\"Pwd\":\"123\",\"MaxAssociateNum\":10,\"SSIDAdvertisementEnabled\":1}]}}";
        root = cJSON_Parse(s);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get root fail\n");
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    //get data parameter
    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    } else {
        //get syncCode value
        result = getStringValue(&syncCode, data_root, gwReqParaSyncDataKey.syncCode_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get syncCode value fail\n");
//            if6_send_synchronous_error_result(ID);
 //           goto finish;
        }

        configurations_array = cJSON_GetObjectItem(data_root, gwReqParaSyncDataKey.configuration_key);
        if (configurations_array->type == cJSON_Array) {
            DBGPRINT(DEBUG_INFO, "get right array type!\n");
        } else {
            DBGPRINT(DEBUG_WARN, "not array type!,return\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }
        array_size = cJSON_GetArraySize(configurations_array);

        DBGPRINT(DEBUG_TRACE, "get configurations_array size=%d\n", array_size);
        for (i = 0; i < array_size; i++) {
            configuration_item = cJSON_GetArrayItem(configurations_array, i);

            if (configuration_item->type == cJSON_Object) {

                //get configuration radio value
                result = getStringValue(&radio, configuration_item, gwReqParaSyncConfigKey.radio_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get radio value fail\n");
                    if6_send_synchronous_error_result(ID);
                    goto finish;
                }
                configArray[i].radio_value = radio;

                //get configuration index value
                index = (int *)malloc(sizeof(int));
                result = getIntValue(index, configuration_item, gwReqParaSyncConfigKey.index_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get index value fail\n");
                    if6_send_synchronous_error_result(ID);
                    goto finish;
                }
                configArray[i].index_value = index;

                //set configuration enable value
                enable = (int *)malloc(sizeof(int));
                result = getIntValue(enable, configuration_item, gwReqParaSyncConfigKey.enable_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get enable value fail\n");
                    if6_send_synchronous_error_result(ID);
                    goto finish;
                }
                configArray[i].enable_value = enable;

                //get configuration ssid value
                result = getStringValue(&ssid, configuration_item, gwReqParaSyncConfigKey.ssid_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get ssid value fail\n");
                    if6_send_synchronous_error_result(ID);
                    goto finish;
                }
                configArray[i].ssid_value = ssid;

                //set configuration security mode
                result = getStringValue(&securityMode, configuration_item, gwReqParaSyncConfigKey.securityMode_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get securityMode value fail\n");
                    if6_send_synchronous_error_result(ID);
                    goto finish;
                }
                configArray[i].securityMode_value = securityMode;

                //set configuration pwd
                result = getStringValue(&pwd, configuration_item, gwReqParaSyncConfigKey.pwd_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get pwd value fail\n");
                    if6_send_synchronous_error_result(ID);
                    goto finish;
                }
                configArray[i].pwd_value = pwd;

                //set configuration max associate num
                maxAssociNum = (int *)malloc(sizeof(int));
				
                result = getIntValue(maxAssociNum, configuration_item, gwReqParaSyncConfigKey.maxAssociateNum_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get maxAssociNum value fail\n");
                    //not mandatory parameter, set default value
                    *maxAssociNum = 0;
                }
                configArray[i].maxAssociateNum_value = maxAssociNum;

                //set configuration ssid advertisement enabled
                ssidAdverEnabled = (int *)malloc(sizeof(int));
                result = getIntValue(ssidAdverEnabled, configuration_item, gwReqParaSyncConfigKey.ssidAdvertisementEnabled_key);
                if (result == SERVER_STATUS_ERROR) {
                    DBGPRINT(DEBUG_WARN, "get ssidAdverEnabled value fail\n");
                    //not mandatory parameter, set default value
                    *ssidAdverEnabled = 0;
                }
                configArray[i].ssidAdvertisementEnabled_value = ssidAdverEnabled;
            }
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
		
		if(EasyMeshRole == 2)
		{
			DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
			if6_send_synchronous_error_result(ID);
			return;
		}
	
        //get parameter success, call wifi api to excute action
        for (i = 0; i < array_size; i++) {
            DBGPRINT(DEBUG_INFO, "get wifi parameter sync: radio=%s, index=%d, enable=%d, ssid=%s,s ecurityMode=%s, pwd=%s, maxAssociNum=%d, ssidAdverEnable=%d\n", configArray[i].radio_value,
                     *(configArray[i].index_value), *(configArray[i].enable_value), configArray[i].ssid_value, configArray[i].securityMode_value, configArray[i].pwd_value, *(configArray[i].maxAssociateNum_value), *(configArray[i].ssidAdvertisementEnabled_value));
        }

        DBGPRINT(DEBUG_INFO, "get wifi parameter sync: syncode=%s, radio=%s, index=%d, enable=%d, ssid=%s, securityMode=%s, pwd=%s, maxAssociNum=%d, ssidAdverEnable=%d\n", syncCode, radio, *index, enable, ssid, securityMode, pwd, *maxAssociNum, *ssidAdverEnabled);
#if 0		
		wfParaSyncRes = if6_wifi_parameter_sync_uci(andlink_ctx_mh, syncCode, configArray, array_size, ID);
#else
		wfParaSyncRes = if6_wifi_parameter_sync(andlink_ctx_mh, syncCode, configArray, array_size, ID);

        if (wfParaSyncRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
			if(ID)
			{
				DBGPRINT(DEBUG_WARN, "wifi can't excute normally %s\n",ID);
			}
			else
			{
				DBGPRINT(DEBUG_WARN, "wifi can't excute normally ID is NULL\n");
			}
            if6_send_synchronous_error_result(ID);
        }
#endif
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
    freeStringPtrItem(syncCode);
    freeStringPtrItem(radio);
    freeIntPtrItem(index);
    freeIntPtrItem(enable);
    freeStringPtrItem(ssid);
    freeStringPtrItem(securityMode);
    freeStringPtrItem(pwd);
    freeIntPtrItem(maxAssociNum);
    freeIntPtrItem(ssidAdverEnabled);

    return;
}

void if6_hnd_set_wifi_switch(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    char *radio = NULL;
    int enable = NULL;

    cJSON *root = NULL;
    cJSON *data_root;

    int wfSwitchRes = -1;
    int result = SERVER_STATUS_SUCCESS;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
        
    if (strcmp(rpc_method, "WiFiSwitch") != 0) {
        DBGPRINT(DEBUG_TRACE, "%s: check rpc_method error\n", __func__);
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{\"RPCMethod\":\"WiFiSwitch\",\"ID\":\"xxxxxxx\",\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"Radio\":\"all\"}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get root fail\n");
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    } else {
        //get radio value
        result = getStringValue(&radio, data_root, gwReqWfSwitchDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }

        //get enable value
        result = getIntValue(&enable, data_root, gwReqWfSwitchDataKey.enable_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get enable value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
		
		if(EasyMeshRole == 2)
		{
			DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
			if6_send_synchronous_error_result(ID);
			return;
		}
	
        DBGPRINT(DEBUG_TRACE, "get wifi switch parameter:radio=%s, enable=%d, ID=%s\n", radio, enable, ID);

#if 0		
		wfSwitchRes = if6_wifi_switch_uci(andlink_ctx_mh, radio, enable, ID);
#else
        wfSwitchRes = if6_wifi_switch(andlink_ctx_mh, radio, enable, ID);

        if (wfSwitchRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_TRACE, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
#endif
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
    freeStringPtrItem(radio);

    return ;
}


void if6_hnd_set_radio_config(char *rpc_method, char *payload){
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    char *radio = NULL;
    char *transmitPower = NULL;
    
    cJSON *root = NULL;
    cJSON *data_root;

    int radioConfigRes = -1;
    int result = SERVER_STATUS_SUCCESS;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "RadioConfig") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"RadioConfig\",\"ID\":\"xxxxxxx\",\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"Radio\":\"all\",\"TransmitPower\":\"80\"}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }
    
    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    } else {
        //get radio value
        result = getStringValue(&radio, data_root, gwReqRadioConfigDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }

        //get transmitPower value
        result = getStringValue(&transmitPower, data_root, gwReqRadioConfigDataKey.transmitPower_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get transmitPower value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }
    }
    
    if (result == SERVER_STATUS_SUCCESS) {
		
		if(EasyMeshRole == 2)
		{
			DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
			if6_send_synchronous_error_result(ID);
			return;
		}
	
        DBGPRINT(DEBUG_TRACE, "get wifi switch parameter: radio=%s, transmitPower=%s\n", radio, transmitPower);
#if 0
		radioConfigRes = if6_radio_config_uci(andlink_ctx_mh, radio, transmitPower, ID);
#else
        radioConfigRes = if6_radio_config(andlink_ctx_mh, radio, transmitPower, ID);

        if (radioConfigRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
#endif
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
    freeStringPtrItem(radio);
    freeStringPtrItem(transmitPower);

    return ;
}

void if6_hnd_set_wps_control(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    char *radio = NULL;

    cJSON *root = NULL;
    cJSON *data_root = NULL;

    int wpsCtlRes = -1;
    int result = SERVER_STATUS_SUCCESS;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "WPS") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"WPS\",\"ID\":\"xxxxxxx\",{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"Radio\":\"all\"}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    } else {
        //get radio value
        result = getStringValue(&radio, data_root, gwReqWpsCtlDataKey.radio_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get radio value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
        DBGPRINT(DEBUG_TRACE, "get wps parameter: radio=%s\n", radio);
        wpsCtlRes = if6_wps_control(andlink_ctx_mh, radio, ID);

        if (wpsCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_TRACE, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
    freeStringPtrItem(radio);

    return;
}

void if6_hnd_set_mac_filter(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    int *macFilterEnable = NULL;
    int *macFilterPolicy = NULL;
    char *macFilterEntries = NULL;

    cJSON *root = NULL;
    cJSON *data_root = NULL;
    int macFilterRes = -1;
    int result = SERVER_STATUS_SUCCESS;

    DBGPRINT(DEBUG_INFO, "rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "MacFilter") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"MacFilter\",\"ID\":\"xxxxxxx\",{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"MacFilterEnable\":1,\"MacFilterPolicy\":0,\"MacFilterEntries\":\"00:11:11:33:44:55/pro,80:71:7a:33:cc:f3/android\"}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    } else {
        //get macFilterEnable value
        macFilterEnable = (int *)malloc(sizeof(int));
        result = getIntValue(macFilterEnable, data_root, gwReqMacFilterDataKey.MacFilterEnable_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get MacFilterEnable value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }

        //get macFilterPolicy value
        macFilterPolicy = (int *)malloc(sizeof(int));
        result = getIntValue(macFilterPolicy, data_root, gwReqMacFilterDataKey.MacFilterPolicy_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get macFilterPolicy value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }

        //get macFilterEntries value
        result = getStringValue(&macFilterEntries, data_root, gwReqMacFilterDataKey.MacFilterEntries_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get macFilterEntries value fail\n");
			#if 0
            if6_send_synchronous_error_result(ID);
            goto finish;
			#else
			macFilterEntries = (char *)malloc(sizeof(char));
            sprintf(macFilterEntries,"%s","");
			DBGPRINT(DEBUG_TRACE,"get macFilterEntries value fail, set macFilterEntries \"\", macFilterEntries=%s\n",macFilterEntries);
			result = SERVER_STATUS_SUCCESS;
			#endif
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {

        DBGPRINT(DEBUG_TRACE, "get mac filter: macFilterEnable=%d, macFilterPolicy=%d, macFilterEntries=%s\n", *macFilterEnable, *macFilterPolicy, macFilterEntries);
#if 0
		macFilterRes = if6_set_mac_filter_uci(andlink_ctx_mh, macFilterEnable, macFilterPolicy, macFilterEntries, ID);	
#else
		macFilterRes = if6_set_mac_filter(andlink_ctx_mh, macFilterEnable, macFilterPolicy, macFilterEntries, ID);

        if (macFilterRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
#endif
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
    freeIntPtrItem(macFilterEnable);
    freeIntPtrItem(macFilterPolicy);
    freeStringPtrItem(macFilterEntries);

    return;
}

void if6_hnd_set_reboot(char *rpc_method, char *payload){
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    char *controlType = NULL;

    cJSON *root = NULL;
    cJSON *data_root = NULL;

    int rebootCtlRes = -1;
    int result = SERVER_STATUS_SUCCESS;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "Reboot") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"Reboot\",\"ID\":\"xxxxxxx\",{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"ControlType\":\"Reboot\"}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    } else {
        //get controlType value
        result = getStringValue(&controlType, data_root, gwReqDeviceRebtDataKey.ControlType_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "getcontrolType value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
		
		//从设备,过滤2.4G和5G信道重置
		if(EasyMeshRole == 2 && strstr(controlType, "ChanReSelect"))
		{
			DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
			if6_send_synchronous_error_result(ID);
			goto finish;
		}
		
        rebootCtlRes = if6_reboot_device(andlink_ctx_mh, controlType, ID);
        if (rebootCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
    freeStringPtrItem(controlType);

    return;
}

void if6_hnd_set_led_control(char *rpc_method, char *payload) 
{
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    int ledOnOff = NULL;

    cJSON *root = NULL;
    cJSON *data_root = NULL;

    int ledCtlRes;

    int result = SERVER_STATUS_SUCCESS;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "LEDControl") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"LEDControl\",\"ID\":\"xxxxxxx\",{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"LEDOnOff\":1}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_root fail\n");
        if6_send_synchronous_error_result(ID);
    } else {
        //get macFilterEnable value
        result = getIntValue(&ledOnOff, data_root, gwReqLedCtlDataKey.LEDOnOff_key);
        if (result == SERVER_STATUS_ERROR) {
            DBGPRINT(DEBUG_WARN, "get ledOnOff value fail\n");
            if6_send_synchronous_error_result(ID);
            goto finish;
        }
    }

    if (result == SERVER_STATUS_SUCCESS) {
#if 0	
		ledCtlRes = if6_led_control_uci(andlink_ctx_mh, ledOnOff, ID);
#else
        ledCtlRes = if6_led_control(andlink_ctx_mh, ledOnOff, ID);
        if (ledCtlRes == ACTION_STATUS_SUCCESS) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
#endif
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);;

    return;
}

void if6_hnd_set_roaming_config(char *rpc_method, char *payload)
{
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    int roamingSwitch = -1;
    int lowRssi2G = SCHAR_MIN;//-128
    int lowRssi5G = SCHAR_MIN;//-128
    struct gw_rep_cmd_roaming_set roam_conf_info = { 0 };
    cJSON *root = NULL;
    cJSON *data_root;
    int roamingConfigRes = -1;
    int result = SERVER_STATUS_SUCCESS;
    int temp = -1;

    DBGPRINT(DEBUG_TRACE, "==>enable_roaming: %d\n",enable_roaming);

    if (strcmp(rpc_method, "RoamingConfig") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"RoamingConfig\",\"ID\":\"xxxxxxx\",{\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"data\":{\"RoamingSwitch\":1,\"LowRSSI2.4G\":-79,\"LowRSSI5G\":-79}}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get root fail\n");
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }
    
    //in case roaming is disable in device
    if(!enable_roaming) {
        DBGPRINT(DEBUG_TRACE, "Roaming is disabled currently\n");
        
        if6_send_synchronous_error_result(ID);

        if (root) {
            cJSON_Delete(root);
        }

        return;
    }

    data_root = cJSON_GetObjectItem(root, gwReqParaCommonKey.data_key);
    if (!data_root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get data_value_item fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    }

    //Mandatory for sub data: RoamingSwitch; Optional: LowRSSI2.4G, LowRSSI5G
    result = getIntValue(&roamingSwitch, data_root, gwReqroamingCtlDataKey.RoamingSwitch_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get roamingSwitch value fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    }

    temp = getIntValue(&lowRssi2G, data_root, gwReqroamingCtlDataKey.LowRSSI2Point4G_key);
    if (temp == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get lowRssi2G value fail, not mandatory parameter\n");
    }

    temp = getIntValue(&lowRssi5G, data_root, gwReqroamingCtlDataKey.LowRSSI5G_key);
    if (temp == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get lowRssi5G value fail, not mandatory parameter\n");
    }

    DBGPRINT(DEBUG_INFO, "ID: %s, roamingSwitch: %d, lowRssi2G: %d, lowRssi5G: %d\n", ID, roamingSwitch, lowRssi2G, lowRssi5G);

    if (result == SERVER_STATUS_SUCCESS) {
        //init roam_conf_info
        roam_conf_info.RoamingSwitch = (unsigned char)wtbl.roam_conf_info.roam_switch;
        roam_conf_info.LowRSSI2G = wtbl.roam_conf_info.lowRssi2G;
        roam_conf_info.LowRSSI5G = wtbl.roam_conf_info.lowRssi5G;
        roam_conf_info.LowQOS.pkt_loss = wtbl.roam_conf_info.LowQOS.pkt_loss;
        roam_conf_info.LowQOS.retry_ratio = wtbl.roam_conf_info.LowQOS.retry_ratio;
        roam_conf_info.LowQOS.xindex = wtbl.roam_conf_info.LowQOS.xindex;
        roam_conf_info.DetectPeriod = wtbl.roam_conf_info.DetectPeriod;
        roam_conf_info.RSSICheckDelta = wtbl.roam_conf_info.RSSICheckDelta;
        roam_conf_info.DismissTime = wtbl.roam_conf_info.DismissTime;
        
        if(roamingSwitch != -1)
            roam_conf_info.RoamingSwitch = (unsigned char)roamingSwitch;

        if(lowRssi2G != SCHAR_MIN)
            roam_conf_info.LowRSSI2G = (char) lowRssi2G;

        if(lowRssi5G != SCHAR_MIN)
            roam_conf_info.LowRSSI5G = (char) lowRssi5G;
#if 0	
		roamingConfigRes = if6_roaming_config_uci(andlink_ctx_mh, &roam_conf_info, ID);
#else
        roamingConfigRes = if6_roaming_config(andlink_ctx_mh, &roam_conf_info, ID);
        if (roamingConfigRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
#endif
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
}

void if6_hnd_set_unbind(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;

    cJSON *root = NULL;
    char *respCont = "Unbind Success";

    int result = -1;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "unbind") != 0) {
        DBGPRINT(DEBUG_TRACE, "%s: check rpc_method error\n", __func__);
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"unbind\",\"ID\":\"xxxxxxx\",\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"childDeviceId\":\"CMCC-30103-F44C70D5E3AA\",\"fileMode\":\"DOWN\",\"fileType\":\"FIRM\",\"fileUrl\":\"http://test\",\"downMode\":1}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }
    
	uci_clear_andlink();
	
    //do nothing except send success response to server
    if6_send_excute_result(0, respCont, result, ID);

	DBGPRINT(DEBUG_WARN, "### %s ### touch /tmp/andlink_if6_unbind \n", __func__);
	
	system("touch /tmp/andlink_if6_unbind");

	andlink_if6_unbind=1;

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
}

void if6_hnd_set_upgrade_fw(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    char *childDeviceId = NULL;

    cJSON *root = NULL;
    int result = SERVER_STATUS_SUCCESS;
    int respCode = 0;
    char *respCont = "Received Success";

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "file") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        const char *testStr = "{{\"RPCMethod\":\"file\",\"ID\":\"xxxxxxx\",\"deviceId\":\"CMCC-30103-F44C70D5E3FE\",\"childDeviceId\":\"CMCC-30103-F44C70D5E3AA\",\"fileMode\":\"DOWN\",\"fileType\":\"FIRM\",\"fileUrl\":\"http://test\",\"downMode\":1}";
        root = cJSON_Parse(testStr);
    } else {
        root = cJSON_Parse(payload);

        if (!root) {
            result = SERVER_STATUS_ERROR;
            DBGPRINT(DEBUG_WARN, "get root fail\n");
            goto finish;
        }
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    //get childDeviceId value
    result = getStringValue(&childDeviceId, root, gwReqUpgradeKey.childDeviceId_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get childDeviceId value fail,but not necessary\n");
    }

    //get fileMode value
    result = getStringValue(&(andlink_ctx_mh->fileMode), root, gwReqUpgradeKey.fileMode_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileMode value fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    }

    //get fileType value
    result = getStringValue(&(andlink_ctx_mh->fileType), root, gwReqUpgradeKey.fileType_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileType value fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    }

    //get fileUrl value
    result = getStringValue(&(andlink_ctx_mh->fileUrl), root, gwReqUpgradeKey.fileUrl_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get fileUrl value fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    }

    //downMode
    result = getIntValue(&(andlink_ctx_mh->downMode), root, gwReqUpgradeKey.downMode_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get downMode value fail\n");
        if6_send_synchronous_error_result(ID);
        goto finish;
    }

    //接口规范要求，组网终端设备应对此字段进行校验。文件类型错误时，if6回复2003。
    if(andlink_ctx_mh->fileType && 0 != strcmp(andlink_ctx_mh->fileType, "FIRM")) {
        result = SERVER_STATUS_FAILURE;
        respCode = 2003;
        respCont = "Invalid value";
    }

    if6_send_excute_result(respCode, respCont, result, ID);

    sleep(3);//waiting for server sending disconnect TCP request
    
    if (result == SERVER_STATUS_SUCCESS) {

        enQueue(&if6_event_q, EVENT_UPGRADE_DOWNLOAD);
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);
}

void if6_hnd_get_ap_config_info(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;

    cJSON *root = NULL;
    cJSON *config_root = NULL;
    cJSON *data_root;
    cJSON *radio_root;
    cJSON *radioOne_root;
    cJSON *radioTwo_root;
    cJSON *configuration_root;
    cJSON *configurationOne_root;
    cJSON *configurationTwo_root;

    int result = SERVER_STATUS_SUCCESS;
    int getInfoRes = -1;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    
    if (strcmp(rpc_method, "ApConfigInfo") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    root = cJSON_Parse(payload);
    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        goto finish;
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        char *if6_ID;
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data
        char *hardwareVersion = "1.01-e";
        char *softWareVersion = "3.2";
        char *upTime = "650";
        int macFilterEnable = 1;
        int macFilterPolicy = 1;
        char *macFilterEntries = "00:11/android";
        int ledOnOff = 1;
        int roamingSwitch = 1;
        char *syncCode = "650";
		int WorkingMode = 0;
		int FlashSize = ANDLINK_FLASHSIZE;
		int RamSize = ANDLINK_RAMSIZE;
		int CPUOccupancyRate = 20;
		int RamOccupancyRate = 20;

        //radio
        char *radio1 = "2.4G";
        char *radio2 = "5G";
        int Enable = 1;
        char *transmitPower = "100";
        int Channel = 36;

        //configurations
        //radio info as above
        int index = 1;
        //enable as above
        char *ssid = "CMCC-2341";
        char *securityMode = "MIXED-WPAPSK2";
        char *pwd = "xxx";
        int maxAssociateNum = 10;
        int ssidAdvertisementEnabled = 1;

        //if6 ID
        if6_ID = (char *)malloc(strlen(ID) + 1);
        memset(if6_ID, 0, strlen(ID) + 1);
        memcpy(if6_ID, ID, strlen(ID));

        config_root = cJSON_CreateObject();
        cJSON_AddStringToObject(config_root, gwReqParaIF6Key.ID_key, if6_ID);
        cJSON_AddStringToObject(config_root, gwReqParaCommonKey.deviceId_key, deviceId);
        
        //add data part
        data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.hardwareVersion_key, hardwareVersion);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.softwareVersion_key, softWareVersion);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.workingMode_key, WorkingMode);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.FlashSize_key, FlashSize);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamSize_key, RamSize);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.CPUOccupancyRate_key, CPUOccupancyRate);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamOccupancyRate_key, RamOccupancyRate);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.upTime_key, upTime);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterEnable_key, macFilterEnable);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.macFilterPolicy_key, macFilterPolicy);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.macFilterEntries_key, macFilterEntries);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.LEDOnOff_key, ledOnOff);
        cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.roamingSwitch_key, roamingSwitch);
        cJSON_AddStringToObject(data_root, wfRespConfigInfoDataKey.syncCode_key, syncCode);

        //radio data part
        radio_root = cJSON_CreateArray();
        //radioOne data part
        radioOne_root = cJSON_CreateObject();
        cJSON_AddStringToObject(radioOne_root, wfRespConfigInfoRadioKey.radio_key, radio1);
        cJSON_AddNumberToObject(radioOne_root, wfRespConfigInfoRadioKey.enable_key, Enable);
        cJSON_AddStringToObject(radioOne_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);
        cJSON_AddNumberToObject(radioOne_root, wfRespConfigInfoRadioKey.channel_key, Channel);
        //radioTwo data part
        radioTwo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(radioTwo_root, wfRespConfigInfoRadioKey.radio_key, radio2);
        cJSON_AddNumberToObject(radioTwo_root, wfRespConfigInfoRadioKey.enable_key, Enable);
        cJSON_AddStringToObject(radioTwo_root, wfRespConfigInfoRadioKey.transmitPower_key, transmitPower);
        cJSON_AddNumberToObject(radioTwo_root, wfRespConfigInfoRadioKey.channel_key, Channel);

        //add radioOne and RadioTwo to radio array
        cJSON_AddItemToArray(radio_root, radioOne_root);
        cJSON_AddItemToArray(radio_root, radioTwo_root);
        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.radios_key, radio_root);

        //configuration data part
        configuration_root = cJSON_CreateArray();
        //configurationOne data part
        configurationOne_root = cJSON_CreateObject();
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.radio_key, radio1);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.index_key, index);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.enable_key, Enable);
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.ssid_key, ssid);
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.securityMode_key, securityMode);
        cJSON_AddStringToObject(configurationOne_root, wfRespConfigInfoCongusKey.pwd_key, pwd);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.maxAssociateNum_key, maxAssociateNum);
        cJSON_AddNumberToObject(configurationOne_root, wfRespConfigInfoCongusKey.ssidAdvertisementEnabled_key, ssidAdvertisementEnabled);
        //configurationOne data part
        configurationTwo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.radio_key, radio2);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.index_key, index);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.enable_key, Enable);
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.ssid_key, ssid);
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.securityMode_key, securityMode);
        cJSON_AddStringToObject(configurationTwo_root, wfRespConfigInfoCongusKey.pwd_key, pwd);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.maxAssociateNum_key, maxAssociateNum);
        cJSON_AddNumberToObject(configurationTwo_root, wfRespConfigInfoCongusKey.ssidAdvertisementEnabled_key, ssidAdvertisementEnabled);

        //add configurationOne and configurationTwo to configurations array
        cJSON_AddItemToArray(configuration_root, configurationOne_root);
        cJSON_AddItemToArray(configuration_root, configurationTwo_root);
        cJSON_AddItemToObject(data_root, wfRespConfigInfoDataKey.configurations_key, configuration_root);

        //add data part to config root
        cJSON_AddItemToObject(config_root, gwReqParaCommonKey.data_key, data_root);
        if6_send_data_result(0, NULL, 1, config_root, ID);
        if (config_root) {
            cJSON_Delete(config_root);
        }
    } else {
        // get value from wifi sdk
        getInfoRes = if6_get_ap_config(andlink_ctx_mh, ID);
        if (getInfoRes == 0) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);

    return;
}

void if6_hnd_get_uplink_status(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;

    cJSON *root = NULL;
    cJSON *uplink_root = NULL;
    cJSON *data_root = NULL;

    int result = SERVER_STATUS_SUCCESS;
    int getUplkRes = -1;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "UplinkStatus") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    root = cJSON_Parse(payload);
    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "%s: get root fail\n", __func__);
        goto finish;
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        char *if6_ID;
        char *deviceId = "APID";
        //data
        char *uplinkType = "1.01-e";
        char *macAddress = "01:22:33:44:55:66";
        char *radio = "2.4G";
        char *ssid = "CMCC-2341";
        int channel = 36;
        char *noise = "-90";
        char *SNR = "35";
        char *rssi = "-55";
        char *rxRate = "130";
        char *txRate = "130";
        char *IPAddress = "192.168.1.3";

        //if6 ID
        if6_ID = (char *)malloc(strlen(ID) + 1);
        memset(if6_ID, 0, strlen(ID) + 1);
        memcpy(if6_ID, ID, strlen(ID));

        uplink_root = cJSON_CreateObject();
        cJSON_AddStringToObject(uplink_root, gwReqParaIF6Key.ID_key, if6_ID);
        cJSON_AddStringToObject(uplink_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //add data part
        data_root = cJSON_CreateObject();
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, uplinkType);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.macAddress_key, macAddress);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.radio_key, radio);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.ssid_key, ssid);
        cJSON_AddNumberToObject(data_root, wfRespUplkStatusDataKey.channel_key, channel);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.noise_key, noise);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.SNR_key, SNR);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.RSSI_key, rssi);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_key, rxRate);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_key, txRate);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.IPAdress_key, IPAddress);

        //add data part to uplink status root
        cJSON_AddItemToObject(uplink_root, gwReqParaCommonKey.data_key, data_root);
        if6_send_data_result(0, NULL, 1, uplink_root, ID);
        if (uplink_root) {
            cJSON_Delete(uplink_root);
        }
    } else {
        getUplkRes = if6_get_uplink_status(andlink_ctx_mh, ID);

        if (getUplkRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);

    return;
}

void if6_hnd_get_sta_info(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;

    cJSON *root = NULL;
    cJSON *staInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    int size = 2;//just for debug mode
    int i = 0;

    int result = SERVER_STATUS_SUCCESS;
    int getStaInfoRes = -1;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "STAInfo") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    root = cJSON_Parse(payload);
    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        goto finish;
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }

    if (ANDLINK_DEBUG) {
        char *if6_ID;
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data/devices
        char *macAddress = "01:22:33:44:55:66";
        char *vMacAddress = "01:22:33:44:55:66";
        char *upTime = "650";
        char *radio = "2.4G";
        char *ssid = "CMCC-2341";
        char *rssi = "-55";
        char *rxRate = "130";
        char *txRate = "130";

        //if6 ID
        if6_ID = (char *)malloc(strlen(ID) + 1);
        memset(if6_ID, 0, strlen(ID) + 1);
        memcpy(if6_ID, ID, strlen(ID));

        staInfo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(staInfo_root, gwReqParaIF6Key.ID_key, if6_ID);
        cJSON_AddStringToObject(staInfo_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        devices_root = cJSON_CreateArray();
        //deviceOne data part
        for (i = 0; i < size; i++) {
            device_root = cJSON_CreateObject();
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, macAddress);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, vMacAddress);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, upTime);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, radio);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, ssid);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, rssi);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, rxRate);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, txRate);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, rxRate);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, txRate);
            //add device info item to array
            cJSON_AddItemToArray(devices_root, device_root);
        }

        //add array to data root
        cJSON_AddItemToObject(data_root, wfRespStaInfoDataKey.devices_key, devices_root);

        //add data to staInfo_root
        cJSON_AddItemToObject(staInfo_root, gwReqParaCommonKey.data_key, data_root);

        if6_send_data_result(0, NULL, 1, staInfo_root, ID);
        if (staInfo_root) {
            cJSON_Delete(staInfo_root);
        }
    } else {
        getStaInfoRes = if6_get_sta_info(andlink_ctx_mh, ID);
        if (getStaInfoRes == 0) {
            DBGPRINT(DEBUG_TRACE, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);

    return;
}

void if6_hnd_get_wifi_stats(char *rpc_method, char *payload) {
    char *RPCMethod_value = NULL;
    char *ID = NULL;
    
    cJSON *root = NULL;
    cJSON *wifi_status_root = NULL;
    cJSON *data_root;
    cJSON *status_array_root;
    cJSON *sub_status_root;
    int size = 2;//just for debug mode

    int result = SERVER_STATUS_SUCCESS;
    int getStatsInfoRes = -1;

    DBGPRINT(DEBUG_INFO, "==>rpc_method = %s\n", rpc_method);
    if (strcmp(rpc_method, "WiFiStats") != 0) {
        DBGPRINT(DEBUG_TRACE, "check rpc_method error\n");
        goto finish;
    }

    root = cJSON_Parse(payload);
    if (!root) {
        result = SERVER_STATUS_ERROR;
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        goto finish;
    }

    //get RPCMethod value
    result = getStringValue(&RPCMethod_value, root, gwReqParaIF6Key.RPCMethod_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get RPCMethod value fail\n");
        goto finish;
    } else if (strcmp(RPCMethod_value, rpc_method)) {
        DBGPRINT(DEBUG_WARN, "RPCMethod value error\n");
        goto finish;
    }

    //get ID value
    result = getStringValue(&ID, root, gwReqParaIF6Key.ID_key);
    if (result == SERVER_STATUS_ERROR) {
        DBGPRINT(DEBUG_WARN, "get ID value fail\n");
        goto finish;
    }
    
    if (ANDLINK_DEBUG) {
        char *if6_ID;
        char *deviceId = "CMCC-30103-F44C70D5E3FE";
        //data/devices
        char *radio = "2.4G";
        int index = 1;
        char *ssid = "CMCC-2341";
        int totalBytesSent = 2323;
        int totalBytesReceived = 2324;
        int totalPacketsSent = 3468;
        int totalPacketsReceived = 3469;
        int errorSent = 21;
        int errorReceived = 0;
        int discardPacketReceived = 0;
        int discardPacketSent = 0;
        int i = 0;

        //if6 ID
        if6_ID = (char *)malloc(strlen(ID) + 1);
        memset(if6_ID, 0, strlen(ID) + 1);
        memcpy(if6_ID, ID, strlen(ID));

        wifi_status_root = cJSON_CreateObject();
        cJSON_AddStringToObject(wifi_status_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //create data part
        data_root = cJSON_CreateObject();

        //create devices array
        status_array_root = cJSON_CreateArray();
        //deviceOne data part
        for (i = 0; i < size; i++) {
            sub_status_root = cJSON_CreateObject();
            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.radio_key, radio);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.index_key, index);
            cJSON_AddStringToObject(sub_status_root, wfRespWfStaSubStaKey.SSID_key, ssid);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesSent_key, totalBytesSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalBytesReceived_key, totalBytesReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsSent_key, totalPacketsSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.totalPacketsReceived_key, totalPacketsReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errorsSent_key, errorSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.errosReceived_key, errorReceived);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsSent_key, discardPacketSent);
            cJSON_AddNumberToObject(sub_status_root, wfRespWfStaSubStaKey.discardPacketsReceived_key, discardPacketReceived);

            //add device info item to array
            cJSON_AddItemToArray(status_array_root, sub_status_root);
        }

        //add array to data root
        cJSON_AddItemToObject(data_root, wfRespWfStaDataKey.sta_key, status_array_root);

        //add data to staInfo_root
        cJSON_AddItemToObject(wifi_status_root, gwReqParaCommonKey.data_key, data_root);
        if6_send_data_result(0, NULL, 1, wifi_status_root, ID);
        if (wifi_status_root) {
            cJSON_Delete(wifi_status_root);
        }
    } else {
        getStatsInfoRes = if6_get_wifi_stats(andlink_ctx_mh, ID);
        if (getStatsInfoRes == 0) {
            DBGPRINT(DEBUG_WARN, "wifi excuting...waiting callback\n");
        } else {
            DBGPRINT(DEBUG_WARN, "wifi can't excute normally\n");
            if6_send_synchronous_error_result(ID);
        }
    }

finish:
    if (root) {
        cJSON_Delete(root);
    }

    freeStringPtrItem(RPCMethod_value);
    freeStringPtrItem(ID);

    return;
}

