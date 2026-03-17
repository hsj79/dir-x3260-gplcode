#include "wifi_sdk.h"
#include <wifi.h>
#include <cJSON.h>
#include <utils.h>
#include <constants.h>
#include "../server/response_data_info.h"
#include "uci.h"
#include <stdio.h>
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

#define INVALID_PARAMETER_VALUE 1003
#define INVALID_PARAMETER_VALUE_DES "Invalid value"

#define MAX_TRANSMIT_POWER_STR_LEN 3
#define MAX_CHAR_TYPE_STR_LEN 4    //-128~127
#define MAX_UNSIGNED_SHORT_TYPE_STR_LEN 5    //0~65535
#define MAX_UNSIGNED_INT_TYPE_STR_LEN 10    //0~4294967295, 4bytes in openWRT
#define MAX_UNSIGNED_FOLAT_TYPE_STR_LEN 16


#define DECIMAL 10

extern void coap_response_xmit_tx_data_standalone(coap_session_t *session, const char *uri, size_t token_length, uint8_t *token, coap_pdu_t *response, const void *data, int data_len, int free_data, int content_format, int response_code);

//for wifi response configuration information
extern const gateway_request_parameter_sync_key gwReqParaCommonKey;
extern const wifi_response_config_info_data_key wfRespConfigInfoDataKey;
extern const wifi_response_config_info_radio_key wfRespConfigInfoRadioKey;
extern const wifi_response_config_info_configurations_key wfRespConfigInfoCongusKey;

//for wifi response sta information
extern const wifi_response_staInfo_data_key wfRespStaInfoDataKey;
extern const wifi_response_staInfo_devices_key wfRespStaInfoDevicesKey;

//for get wifi stats info
extern const wifi_response_wifi_status_data_key wfRespWfStaDataKey;
extern const wifi_response_wifi_status_subSta_key wfRespWfStaSubStaKey;

//for uplink
extern const wifi_response_uplink_status_data_key wfRespUplkStatusDataKey;

//for extend roaming part:get roaming config info
extern const gateway_request_roaming_config_data_key gwReqroamingCtlDataKey;
extern const gateway_request_roaming_config_Qos_key gwReqroamingCtlQosKey;

extern void freeStringPtrItem(char *item);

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

void get_cpuoccupy (CPU_OCCUPY *cpust) 
{   
    FILE *fd;         
    int n;            
    char buff[256]; 
    CPU_OCCUPY *cpu_occupy;
    cpu_occupy=cpust;
                                                                                                               
    fd = fopen ("/proc/stat", "r"); 
    if(!fd)
    {
        return;
    }    
    fgets (buff, sizeof(buff), fd);
    
    sscanf (buff, "%s %u %u %u %u %u %u %u", cpu_occupy->name, &cpu_occupy->user, &cpu_occupy->nice,&cpu_occupy->system, &cpu_occupy->idle, &cpu_occupy->iowait, &cpu_occupy->irq, &cpu_occupy->softirq);
    
    fclose(fd);     
}

int cal_cpuoccupy (CPU_OCCUPY *o, CPU_OCCUPY *n) 
{   
    unsigned long od, nd, oall, nall;    
    //unsigned long id, sd;
    int cpu_use = 0;   
    
    oall = (unsigned long) (o->user + o->nice + o->system + o->idle + o->iowait + o->irq + o->softirq);
    nall = (unsigned long) (n->user + n->nice + n->system + n->idle + n->iowait + n->irq + n->softirq);
      
    //id = (unsigned long) (n->user - o->user);
    //sd = (unsigned long) (n->system - o->system);
	
	od = (unsigned long) (o->user + o->nice + o->system);
	nd = (unsigned long) (n->user + n->nice + n->system);
	
    if((nd-od) != 0)
    //cpu_use = (int)((sd+id)*10000)/(nd-od);
		cpu_use = (int) ((nd - od)*100/(nall-oall));
    else cpu_use = 0;
    //DBGPRINT(DEBUG_TRACE, "cpu: %u/n",cpu_use);
    return cpu_use;
}

float get_uploadspeed(char ifname[])
{
	FILE *fp = NULL;
	unsigned long long unRx = 0;
	unsigned long long unTime = 0;			
	unsigned long long  beforeunRx = 0;
	unsigned long long  beforeunTime = 0;
	char cmdline[128] = {0}; 
	char *pend;
	char *pszTmp = NULL;
	char uploadspeed[128] = {0};

	char systime[32] = {0};
	float avg;

	sprintf(cmdline, "ifconfig %s |grep 'RX bytes:'", ifname);
	fp = popen(cmdline, "r");
	if(!fp)
		return 0;
	
	fgets(uploadspeed, sizeof(uploadspeed), fp);
	pclose(fp);

	pszTmp = strstr(uploadspeed, "RX bytes:");
	if (NULL == pszTmp)
		return 0;
	beforeunRx = strtoull(pszTmp + strlen("RX bytes:"),&pend,10);

	sleep(1);
	fp = popen(cmdline, "r");
	if(!fp)
		return 0;
	
	fgets(uploadspeed, sizeof(uploadspeed), fp);
	pclose(fp);

	pszTmp = strstr(uploadspeed, "RX bytes:");
	if (NULL == pszTmp)
		return 0;
	
	unRx = strtoull(pszTmp + strlen("RX bytes:"),&pend,10);
	
	avg = (float)(unRx - beforeunRx) / 1024;
	return avg;				
}


float get_downloadspeed(char ifname[])
{
	FILE *fp = NULL;
	unsigned long long unRx = 0;
	unsigned long long unTime = 0;			
	unsigned long long  beforeunRx = 0;
	unsigned long long  beforeunTime = 0;
	char cmdline[128] = {0}; 	

	char *pend;
	char *pszTmp = NULL;
	char uploadspeed[128] = {0};

	char systime[32] = {0};
	float avg;

	sprintf(cmdline, "ifconfig %s |grep 'TX bytes:'", ifname);
	fp = popen(cmdline, "r");
	if(!fp)
		return 0;
	
	fgets(uploadspeed, sizeof(uploadspeed), fp);
	pclose(fp);

	pszTmp = strstr(uploadspeed, "TX bytes:");
	if (NULL == pszTmp)
		return 0;

	beforeunRx = strtoull(pszTmp + strlen("TX bytes:"),&pend,10);
	
	sleep(1);
	fp = popen(cmdline, "r");
	if(!fp)
		return 0;
	
	fgets(uploadspeed, sizeof(uploadspeed), fp);
	pclose(fp);

	pszTmp = strstr(uploadspeed, "TX bytes:");
	if (NULL == pszTmp)
		return 0;
	
	unRx = strtoull(pszTmp + strlen("TX bytes:"),&pend,10);

	avg = (float)(unRx - beforeunRx) /1024;
	return avg;				
}




char *get_radio_string(int mode)
{
    char *strMode;
    DBGPRINT(DEBUG_TRACE, "mode=%d\n", mode);
    switch (mode) {
    case ETHMODE:
        strMode = "0";
        break;
    case BAND_24G:
        strMode = "2.4G";
        break;
    case BAND_5G:
        strMode = "5G";
        break;
    default:
        strMode = "all";
        break;
    };
    return strMode;
}

int wifi_parameter_sync(andlink_context *al_ctx,
                        char *syncCode,
                        gateway_request_parameter_sync_configurations_value *configArray,
                        int configArraySize,
                        coap_session_t *session,
                        int messageId,
                        uint8_t *token, size_t tokenLen,
                        const char *uri,
                        char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *paraSyncArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    paraSyncArg->session = session;
    paraSyncArg->message_id = messageId;
    paraSyncArg->al_ctx = al_ctx;
    paraSyncArg->token = token;
    paraSyncArg->token_len = tokenLen;
    paraSyncArg->uri = uri;
    paraSyncArg->isRespEncrypt = isRespEncrypt;
    int i = 0;
    DBGPRINT(DEBUG_TRACE, "==>\n");
	char SetStr[256] = {0};	
	int UciRet = 0;

	if(syncCode && atoi(syncCode) > 0)
	{
	    //set synccode, store locally
	    al_ctx->syncCode = (char *)malloc(strlen(syncCode) + 1);
	    memset(al_ctx->syncCode, 0, strlen(syncCode) + 1);
	    memcpy(al_ctx->syncCode, syncCode, strlen(syncCode));

		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.SyncCode=%s", syncCode);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "===andlink set SyncCode error\n");			
			return -1;
		}
		UciRet = ucix_commit("andlink", false);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink commit error\n");			
			return -1;
		}	
	}
	else
	{
		DBGPRINT(DEBUG_ERROR, "===syncode not greater than 0, not store===\n");
	}

    if (cmd) {
        cmd->Action = ACTION_PARAM_SET;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = paraSyncArg;
        cmd->data.param_set.cnt = configArraySize;
        for (i = 0; i < configArraySize; i++) {
            if (strcmp(configArray[i].radio_value, "2.4G") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_24G;
            } else if (strcmp(configArray[i].radio_value, "5G") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_5G;
            } else if (strcmp(configArray[i].radio_value, "all") == 0) {
                cmd->data.param_set.config[i].Radio = BAND_24G | BAND_5G;
            } else {
                return -1;
            }
            cmd->data.param_set.config[i].Index = *(configArray[i].index_value);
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
        cmd->call_back = wifi_call_back;
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }
    return -1;
}


int wifi_switch(andlink_context *al_ctx, char *radio, int *enable, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *switchArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    switchArg->session = session;
    switchArg->message_id = messageId;
    switchArg->token = token;
    switchArg->token_len = tokenLen;
    switchArg->al_ctx = al_ctx;
    switchArg->uri = uri;
    switchArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (cmd) {
        cmd->Action = ACTION_WIFI_ONOFF;
        cmd->call_back = wifi_call_back;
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

        cmd->data.wifi_onoff.Enable = *enable;

        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int radio_config(andlink_context *al_ctx, char *radio, char *transmitPower, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *radioArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    radioArg->session = session;
    radioArg->message_id = messageId;
    radioArg->token = token;
    radioArg->token_len = tokenLen;
    radioArg->al_ctx = al_ctx;
    radioArg->uri = uri;
    radioArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (cmd) {
        cmd->Action = ACTION_WIFI_POWER;
        cmd->call_back = wifi_call_back;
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

        cmd->data.wifi_power.TransmitPower = wifi_atoi(transmitPower);

        DBGPRINT(DEBUG_INFO, "enter before enqueue, radio %d power %d\n",
                 cmd->data.wifi_power.Radio, cmd->data.wifi_power.TransmitPower);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}


int wps_control(andlink_context *al_ctx, char *radio, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *wpsArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    wpsArg->session = session;
    wpsArg->message_id = messageId;
    wpsArg->token = token;
    wpsArg->token_len = tokenLen;
    wpsArg->uri = uri;
    wpsArg->al_ctx = al_ctx;
    wpsArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (cmd) {
        cmd->Action = ACTION_WPS_SET;
        cmd->call_back = wifi_call_back;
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

int set_mac_filter(andlink_context *al_ctx,
                   int *macFilterEnable,
                   int *macFilterPolicy,
                   char *macFilterEntries,
                   coap_session_t *session,
                   int messageId,
                   uint8_t *token,
                   size_t tokenLen,
                   const char *uri,
                   char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *filterArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    filterArg->session = session;
    filterArg->message_id = messageId;
    filterArg->token = token;
    filterArg->token_len = tokenLen;
    filterArg->al_ctx = al_ctx;
    filterArg->uri = uri;
    filterArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (cmd) {
        cmd->Action = ACTION_BLACK_WHITE_LIST;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = filterArg;
        DBGPRINT(DEBUG_TRACE, "enter before compare\n");
        cmd->data.blackwhite.MacFilterEnable = *(macFilterEnable);
        cmd->data.blackwhite.MacFilterPolicy = *(macFilterPolicy);
        strncpy(cmd->data.blackwhite.MacFilterEntries, macFilterEntries, MAX_FILTER_NUM * FILTER_ITEM_LEN + 1);

        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int reboot_device(andlink_context *al_ctx, char *controlType, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *rebootArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    rebootArg->session = session;
    rebootArg->message_id = messageId;
    rebootArg->token = token;
    rebootArg->token_len = tokenLen;
    rebootArg->al_ctx = al_ctx;
    rebootArg->uri = uri;
    rebootArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>controlType = %s\n", controlType);
    if (cmd) {
        cmd->Action = ACTION_REBOOT;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = rebootArg;
        strncpy(cmd->data.reboot_cmd, controlType, MAX_CMD_LEN);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int led_control(char *deviceId, int *ledOnOff, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *ledArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));

    DBGPRINT(DEBUG_TRACE, "==>ledOnOff = %d\n", *ledOnOff);

    ledArg->session = session;
    ledArg->message_id = messageId;
    ledArg->token = token;
    ledArg->token_len = tokenLen;
    ledArg->uri = uri;
    ledArg->isRespEncrypt = isRespEncrypt;

    if (cmd) {
        cmd->Action = ACTION_LED_CTRL;//to get from wifi
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = ledArg;
        cmd->data.ledOn = *ledOnOff;
        DBGPRINT(DEBUG_TRACE, "enter before enqueue\n");
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

//data: {roamingSwitch,lowRssi2Point4G,lowRssi5G,packetLoss,retryRatio,xIndex,detectPeriod,RSSISwitchDelta,dismissTime };
int roaming_config(andlink_context *al_ctx,
                   struct gw_rep_cmd_roaming_set *proam_set_info,
                   coap_session_t *session,
                   int messageId,
                   uint8_t *token,
                   size_t tokenLen,
                   const char *uri,
                   char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *roamArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    roamArg->session = session;
    roamArg->message_id = messageId;
    roamArg->token = token;
    roamArg->token_len = tokenLen;
    roamArg->al_ctx = al_ctx;
    roamArg->uri = uri;
    roamArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_ROAM_SETTING_SET;
        cmd->call_back = wifi_call_back;
        cmd->call_back2 = wifi_roaming_call_back;
        cmd->cb_arg = roamArg;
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

//server->receive
int roaming_data_inform(andlink_context *al_ctx,
    gw_rep_cmd_roaming_inform *proam_data_info,
    coap_session_t *session,
    int messageId,
    uint8_t *token,
    size_t tokenLen,
    const char *uri)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1, sizeof(gw_cmd));
    int i = 0;

    DBGPRINT(DEBUG_TRACE, "==>mac=%s,radio=%s,rssi=%s,channel=%d,frewidth=%s,loss=%d,ratio=%d,xindex=%d\n",
        proam_data_info->macAddress, proam_data_info->radio, proam_data_info->RSSI, proam_data_info->channel, 
        proam_data_info->frequencyWidth, proam_data_info->packetLoss, proam_data_info->retryRatio, proam_data_info->xIndex);

    if (cmd) {
        cmd->Action = ACTION_GET_ROAM_LOWQUALITYS;

        cmd->data.low_stas.cnt = 1;//currently,there's only a group data.
        for (i = 0; i < 1; i++) {
            sscanf(proam_data_info->macAddress,"%02x:%02x:%02x:%02x:%02x:%02x",
                            (u32*)&cmd->data.low_stas.infos[i].MacAddress[0], (u32*)&cmd->data.low_stas.infos[i].MacAddress[1],
                            (u32*)&cmd->data.low_stas.infos[i].MacAddress[2], (u32*)&cmd->data.low_stas.infos[i].MacAddress[3],
                            (u32*)&cmd->data.low_stas.infos[i].MacAddress[4], (u32*)&cmd->data.low_stas.infos[i].MacAddress[5]);
            if (strcmp(proam_data_info->radio, "2.4G") == 0) {
                cmd->data.low_stas.infos[i].Radio = BAND_24G;
            }
            else if (strcmp(proam_data_info->radio, "5G") == 0) {
                cmd->data.low_stas.infos[i].Radio = BAND_5G;
            }
            else if (strcmp(proam_data_info->radio, "all") == 0) {
                cmd->data.low_stas.infos[i].Radio = BAND_24G | BAND_5G;
            }
            else {
                return -1;
            }
            cmd->data.low_stas.infos[i].RSSI = wifi_atoi(proam_data_info->RSSI);
            cmd->data.low_stas.infos[i].Channel = proam_data_info->channel;
            strncpy((char *)(cmd->data.low_stas.infos[i].FrequencyWidth), proam_data_info->frequencyWidth, 16);
            cmd->data.low_stas.infos[i].LowQOS.pkt_loss = proam_data_info->packetLoss;
            cmd->data.low_stas.infos[i].LowQOS.retry_ratio = proam_data_info->retryRatio;
            cmd->data.low_stas.infos[i].LowQOS.xindex = proam_data_info->xIndex;
        }
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

//server->receive
int roaming_result_inform(andlink_context *al_ctx,
    gw_rep_cmd_roaming_inform *proam_data_info,
    coap_session_t *session,
    int messageId,
    uint8_t *token,
    size_t tokenLen,
    const char *uri)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1, sizeof(gw_cmd));
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_ROAM_RESULT;
        strncpy(cmd->data.roam_result.eventype, proam_data_info->eventType, strlen(proam_data_info->eventType));
        sscanf(proam_data_info->macAddress, "%02x:%02x:%02x:%02x:%02x:%02x",
                (u32*)&cmd->data.roam_result.MacAddress[0], (u32*)&cmd->data.roam_result.MacAddress[1],
                (u32*)&cmd->data.roam_result.MacAddress[2], (u32*)&cmd->data.roam_result.MacAddress[3],
                (u32*)&cmd->data.roam_result.MacAddress[4], (u32*)&cmd->data.roam_result.MacAddress[5]);
        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

//server->receive
int roaming_request(andlink_context *al_ctx,
    gw_rep_cmd_roaming_inform *proam_data_info,
    coap_session_t *session,
    int messageId,
    uint8_t *token,
    size_t tokenLen,
    const char *uri,
    char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1, sizeof(gw_cmd));
    wifi_response_cb_arg *reqArg = (wifi_response_cb_arg *)calloc(1, sizeof(wifi_response_cb_arg));
    reqArg->session = session;
    reqArg->message_id = messageId;
    reqArg->token = token;
    reqArg->token_len = tokenLen;
    reqArg->al_ctx = al_ctx;
    reqArg->uri = uri;
    reqArg->isRespEncrypt = isRespEncrypt;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if (cmd) {
        cmd->Action = ACTION_ROAM_REQUEST;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = reqArg;

        sscanf(proam_data_info->macAddress, "%02x:%02x:%02x:%02x:%02x:%02x",
            (u32*)&cmd->data.roam_request.MacAddress[0], (u32*)&cmd->data.roam_request.MacAddress[1],
            (u32*)&cmd->data.roam_request.MacAddress[2], (u32*)&cmd->data.roam_request.MacAddress[3],
            (u32*)&cmd->data.roam_request.MacAddress[4], (u32*)&cmd->data.roam_request.MacAddress[5]);
        if (strcmp(proam_data_info->radio, "2.4G") == 0) {
            cmd->data.roam_request.Radio = BAND_24G;
        } else if (strcmp(proam_data_info->radio, "5G") == 0) {
            cmd->data.roam_request.Radio = BAND_5G;
        } else if (strcmp(proam_data_info->radio, "all") == 0) {
            cmd->data.roam_request.Radio = BAND_24G | BAND_5G;
        } else {
            return -1;
        }
        cmd->data.roam_request.RSSI = wifi_atoi(proam_data_info->RSSI);
        cmd->data.roam_request.Channel = proam_data_info->channel;
        strncpy((char *)(cmd->data.roam_request.FrequencyWidth), proam_data_info->frequencyWidth, 16);

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;

}

//query
int get_ap_config(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *configArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    configArg->session = session;
    configArg->message_id = messageId;
    configArg->token = token;
    configArg->token_len = tokenLen;
    configArg->al_ctx = al_ctx;
    configArg->uri = uri;
    configArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_PARAM_GET;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = configArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int get_roaming_config(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1, sizeof(gw_cmd));
    wifi_response_cb_arg *configArg = (wifi_response_cb_arg *)calloc(1, sizeof(wifi_response_cb_arg));
    configArg->session = session;
    configArg->message_id = messageId;
    configArg->token = token;
    configArg->token_len = tokenLen;
    configArg->al_ctx = al_ctx;
    configArg->uri = uri;
    configArg->isRespEncrypt = isRespEncrypt;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_ROAM_SETTING_GET;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = configArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}


int get_uplink_status(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *uplinkArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    uplinkArg->session = session;
    uplinkArg->message_id = messageId;
    uplinkArg->al_ctx = al_ctx;
    uplinkArg->token = token;
    uplinkArg->token_len = tokenLen;
    uplinkArg->uri = uri;
    uplinkArg->isRespEncrypt = isRespEncrypt;
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_UPLINK_STATUS;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = uplinkArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int get_sta_info(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *staArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    staArg->session = session;
    staArg->message_id = messageId;
    staArg->token = token;
    staArg->token_len = tokenLen;
    staArg->al_ctx = al_ctx;
    staArg->uri = uri;
    staArg->isRespEncrypt = isRespEncrypt;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_STA_INFO;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = staArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

int get_wifi_stats(andlink_context *al_ctx, coap_session_t *session, int messageId, uint8_t *token, size_t tokenLen, const char *uri, char isRespEncrypt)
{
    gw_cmd *cmd = (gw_cmd *)calloc(1,sizeof(gw_cmd));
    wifi_response_cb_arg *statsArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    statsArg->session = session;
    statsArg->message_id = messageId;
    statsArg->token = token;
    statsArg->token_len = tokenLen;
    statsArg->al_ctx = al_ctx;
    statsArg->uri = uri;
    statsArg->isRespEncrypt = isRespEncrypt;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (cmd) {
        cmd->Action = ACTION_WIFI_STATS;
        cmd->call_back = wifi_call_back;
        cmd->cb_arg = statsArg;

        EnQueue(&wtbl.cmdQ, cmd);
        return 0;
    }

    return -1;
}

void softap_steup(andlink_context *al_ctx, bool enable){
    gw_cmd *pcmd;
    
    DBGPRINT(DEBUG_TRACE, "==>enable = %d\n", enable);

    al_ctx->is_softap_enable = enable;

    pcmd = (gw_cmd *)malloc(sizeof(gw_cmd));
    memset(pcmd, 0, sizeof(gw_cmd));

    pcmd->Action = ACTION_SOFTAP;
    pcmd->data.softap_control.enable = enable;
#if SIMULATOR_DEBUG
    pcmd->data.softap_control.timeout = 10*60;//1 minute
#else
    pcmd->data.softap_control.timeout = SOFTAP_WINDOW;
#endif


    memset(pcmd->data.softap_control.default_ip, 0, MAX_IP_LEN);
    strncpy((char *)pcmd->data.softap_control.default_ip, SOFTAP_IPADDR, strlen(SOFTAP_IPADDR));

    memset(pcmd->data.softap_control.device_type, 0, MAX_DEVICE_TYPE_LEN);
    strncpy((char *)pcmd->data.softap_control.device_type, al_ctx->deviceType, strlen(al_ctx->deviceType));

    EnQueue(&wtbl.cmdQ, pcmd);

    al_ctx->is_softap_enable = enable;
}

/*************************************************
*
*Function name : disable_dhcp_server
*Description   : disable dhcp server service
*Parameter       :
*        void
*
*Return        : 
*        void
*
*other           :
*        OS       : openwrt
*************************************************/
void disable_dhcp_server() {
    char *cmd = NULL;
    cmd = os_malloc( cmd, 128);
    if (NULL == cmd) {
        DBGPRINT(DEBUG_ERROR, "realloc memory is null!\n");
        return ;
    }
    sprintf(cmd, "uci set dhcp.lan.ignore=1;uci commit dhcp;");
    system(cmd);
    DBGPRINT(DEBUG_TRACE, "[%s]: command: %s\n", __func__,cmd);
    sprintf(cmd,"/etc/init.d/dnsmasq stop;");
    system(cmd);/*fisrt maybe fail*/
    system(cmd);
    DBGPRINT(DEBUG_TRACE, "[%s]: command: %s\n", __func__,cmd);
    if (NULL != cmd){
        free(cmd);
        cmd = NULL;
    }
}

/*************************************************
*
*Function name : enable_dhcp_server
*Description   : enable dhcp server service
*Parameter       :
*        void
*
*Return        : 
*        void
*
*other           :
*        OS       : openwrt
*************************************************/
void enable_dhcp_server() {
    char *cmd = NULL;
    cmd = os_malloc( cmd, 128);
    if (NULL == cmd) {
        DBGPRINT(DEBUG_ERROR, "realloc memory is null!\n");
        return ;
    }
    sprintf(cmd, "uci set dhcp.lan.ignore=0; uci commit; /etc/init.d/dnsmasq restart;");
    system(cmd);
    DBGPRINT(DEBUG_TRACE, "[%s]: command: %s\n", __func__,cmd);
    if (NULL != cmd){
        free(cmd);
        cmd = NULL;
    }
}


/*************************************************
*
*Function name : soft_ap_dhcp_enable
*Description   : enable dhcp server service
*Parameter       :
*        @br_name IN  bridge name   
*
*Return        : 
*        0 success , other fail
*
*other           :
*        OS       : openwrt 
*************************************************/

s8 soft_ap_dhcp_enable(char *br_name) {
    char *cmd = NULL;
    char *br_ip_str = "192.168.188.1";

    if (NULL == br_name) {
        DBGPRINT(DEBUG_ERROR, "input br_name is null!\n");
        return -1;
    }

    cmd = os_malloc( cmd,256);
    if (NULL == cmd) {
        DBGPRINT(DEBUG_ERROR, "realloc memory is null!\n");
        return -1;
    }

    sprintf(cmd, "ifconfig %s %s up;uci set network.lan.ipaddr=%s;uci commit network;uci set dhcp.lan.ignore=\"\"; uci commit dhcp;",
            br_name, br_ip_str, br_ip_str);
    system(cmd);
    DBGPRINT(DEBUG_TRACE, "cmd: %s \n",cmd);
    sprintf(cmd, "/etc/init.d/dnsmasq reload;");
    system(cmd);
    system(cmd);
    DBGPRINT(DEBUG_TRACE, "cmd: %s \n",cmd);
    if (NULL != cmd) {
        free(cmd);
        cmd = NULL;
    }
    return 0;
}


char *get_security_mode_string(int mode)
{
    char *strMode;
    DBGPRINT(DEBUG_TRACE, "mode=%d\n", mode);
    switch (mode) {
        case SECMODE_NONE:
            //strMode = "OPEN";
            strMode = "None";
            break;
        case SECMODE_WEP_64:
            strMode = "WEP-64";
            break;
        case SECMODE_WEP_128:
            strMode = "WEP-128";
            break;
        case SECMODE_WPA_PERSONAL:
            strMode = "WPA-Personal";
            break;
        case SECMODE_WPA2_PERSONAL:
            strMode = "WPA2-Personal";
            break;
        case SECMODE_MIXED_WPAPSK2:
            strMode = "MIXED-WPAPSK2";
            break;
        default:
            strMode = "OPEN";
            break;
    };
    return strMode;
}

char *get_security_mode_string_uci(char *mode)
{
    char *strMode;
    DBGPRINT(DEBUG_TRACE, "mode=%s\n", mode);
	if(0 == strcmp(mode, "none"))
	{
		strMode = "None";
	}
	else if((0 == strcmp(mode, "wep-open"))|| (0 == strcmp(mode, "wep-shared")))
	{
		strMode = "WEP-64";
	}
	else if(0 == strcmp(mode, "psk"))
	{
		strMode = "WPA-Personal";
	}
	else if(0 == strcmp(mode, "psk2"))
	{
		strMode = "WPA2-Personal";
	}	
	else if(0 == strcmp(mode, "psk-mixed"))
	{
		strMode = "MIXED-WPAPSK2";
	}
	else
	{
		strMode = "None";
	}
	
    return strMode;
}

#define RADIO_COUNT 2
#define CONF_COUNT 8

void send_callback_apConfig_info(int result, gw_cmd *gwcmd)
{
    wifi_response_cb_arg *arg = gwcmd->cb_arg;
    coap_pdu_t *response;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    int index;
	int uciindex;
    int arraySize;
    cJSON *result_root = NULL;
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];
    unsigned int workingmode = 0;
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

	char SetStr[256] = {0}; 

    cJSON *config_root = NULL;
    cJSON *data_root;
    cJSON *radio_root;
    cJSON *radioSub_root;
    cJSON *configuration_root;
    cJSON *configurationSub_root;
    char upTime[MAX_UNSIGNED_INT_TYPE_STR_LEN + 1];
    char transmitPower[MAX_TRANSMIT_POWER_STR_LEN + 1];
	char szWlanmaclist_name[512] = {0};
	char szWlanmaclist_total[1024] = {0};	
	char szAndlinkAreaCode[16] = {0};
	char szAndlinkLockWanEnable[8] = {0};
	char macaddrnodelem[32] = {0};
	char *temp = NULL;
	char *temp1 = NULL;
	char *p_mac = NULL;
	char *p_name = NULL;
	char *pSavePtr = NULL;//,&pSavePtr

	CPU_OCCUPY cpu_stat1;
    CPU_OCCUPY cpu_stat2;
    int cpu, memoryuserate;

	char filename[64], line_buffer[256];
	char *pchar, *token;
	int ret,memtotal, memfree;

    // set data
    char *deviceId = ((andlink_context *)(arg->al_ctx))->deviceID;
    char *hardwareVersion = ((andlink_context *)(arg->al_ctx))->firmVersion;
    workingmode = ((andlink_context *)(arg->al_ctx))->workingmode;
    char *softWareVersion = ((andlink_context *)(arg->al_ctx))->swVersion;
    char *syncCode = ((andlink_context *)(arg->al_ctx))->syncCode;
	char szEasyMeshEnable[16] = {0};
	char szFixMasterWLanEncryption[16] = {0};
	char szEasymeshBhApcliMac[256] = {0};
	char *p_Bh_Mac = NULL;
	char *p_Bh_Name = NULL;
	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));

    DBGPRINT(DEBUG_TRACE, "==>deviceId: %s, syncCode = %s, szNetworkMode=%s\n", deviceId, syncCode, szNetworkMode);

    if (result == ACTION_STATUS_SUCCESS) {
        config_root = cJSON_CreateObject();
        cJSON_AddStringToObject(config_root, gwReqParaCommonKey.deviceId_key, deviceId);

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
		//ucix_get("andlink.andlink.wlanacllist", gwcmd->data.param_get.MacFilterEntries, sizeof(gwcmd->data.param_get.MacFilterEntries));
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

		if(strlen(gwcmd->data.param_get.MacFilterEntries) > 0)
			gwcmd->data.param_get.MacFilterEntries[strlen(gwcmd->data.param_get.MacFilterEntries)-1] = '\0';
		DBGPRINT(DEBUG_TRACE, "==>gwcmd->data.param_get.MacFilterEntries=%s\n",gwcmd->data.param_get.MacFilterEntries);

		//0401规范FlashSize, RamSize, CPUOccupancyRate, RamOccupancySize字段
		//arg->al_ctx->CPUOccupancyRate
		//((andlink_context *)(arg->al_ctx))->
		DBGPRINT(DEBUG_TRACE, "WorkingMode=%d, arg->al_ctx->CPUOccupancyRate=%d, arg->al_ctx->RamOccupancyRate=%d, arg->al_ctx->FlashSize=%d, arg->al_ctx->RamSize=%d\n", \
		arg->al_ctx->workingmode, arg->al_ctx->CPUOccupancyRate, arg->al_ctx->RamOccupancyRate, arg->al_ctx->FlashSize, arg->al_ctx->RamSize);

		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.FlashSize_key, arg->al_ctx->FlashSize);
		cJSON_AddNumberToObject(data_root, wfRespConfigInfoDataKey.RamSize_key, arg->al_ctx->RamSize);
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
		
			
			memset(szMasterszWLanStaNum, 0, sizeof(szMasterszWLanStaNum));
            configurationSub_root = cJSON_CreateObject();
			if((index < 4))
			{
				uciindex = index;
				ucix_get("wireless.MT7915D11.radio", szRadioOnOff, sizeof(szRadioOnOff));
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "2.4G");
			}
			else
			{
				uciindex = index + 2;
				ucix_get("wireless.MT7915D12.radio", szRadioOnOff, sizeof(szRadioOnOff));
				cJSON_AddStringToObject(configurationSub_root, wfRespConfigInfoCongusKey.radio_key, "5G");
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled", uciindex);
			ucix_get(SetStr, szMasterWLanDisable, sizeof(szMasterWLanDisable));
			if(atoi(szRadioOnOff) == 0)
				gwcmd->data.param_get.config[index].Enable = 0;
			else
			{
				if(0 == strcmp(szMasterWLanDisable, "0"))
				{
					gwcmd->data.param_get.config[index].Enable = 1;
				}
				else
				{
					gwcmd->data.param_get.config[index].Enable = 0;
				}
			}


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
			DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);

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
#if 0			
			if((index == 0))
			{
				cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, 1);
			}
			else
			{
				cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, 5);
			}
#endif
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.index_key, index + 1);
            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.enable_key,  wlanenable);

//            cJSON_AddNumberToObject(configurationSub_root, wfRespConfigInfoCongusKey.enable_key, gwcmd->data.param_get.config[index].Enable);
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
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    response = coap_new_pdu(arg->session);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(config_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "send_callback_apConfig_info json [%s]\n",rsp);

    if (arg->isRespEncrypt == 1) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }

    coap_add_token(response, arg->token_len, arg->token);
    response->tid = coap_new_message_id(arg->session);
    response->type = COAP_MESSAGE_CON;
    if ((arg->isRespEncrypt == 1) && secretKey && (NULL != encryptOut)) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            128,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, encryptOut, strlen((char *)encryptOut), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    } else {
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, rsp, strlen(rsp), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_apConfig_info\n");
    if (result_root) {
        cJSON_Delete(result_root);
        DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,free result_root\n");
    }
    if (config_root) {
        cJSON_Delete(config_root);
        DBGPRINT(DEBUG_INFO, "send_callback_apConfig_info,freeconfig_root\n");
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


void send_callback_sta_info(int result, gw_cmd *gwcmd)
{
    wifi_response_cb_arg *arg = gwcmd->cb_arg;
    coap_pdu_t *response;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];
	char macaddr[32] = {0};
	char macaddrnodelem[32] = {0};
	char accesstime[32] = {0};	
	char onlinetime[32] = {0};
	char online[32] = {0};
	char accesstype[32] = {0};	
	char systime[32] = {0}, currenttime[32] = {0};		
	char szStr[128] = {0};
	int num = 0;

    cJSON *result_root = NULL;
    cJSON *staInfo_root = NULL;
    cJSON *data_root;
    cJSON *devices_root;
    cJSON *device_root;
    int size = gwcmd->data.sta_info.cnt;
    int i;
    char *deviceId = ((andlink_context *)(arg->al_ctx))->deviceID;
    char macBuf[32] = { 0 };
    char vmacBuf[32] = { 0 };
    char rssi[MAX_CHAR_TYPE_STR_LEN + 1] = { 0 };
    char upTime[MAX_UNSIGNED_INT_TYPE_STR_LEN + 1] = { 0 };
    char rxRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1] = { 0 };
    char txRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1];
    char rxRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = { 0 };/*v2.5 */
    char txRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1] = { 0 };/*v2.5 */
	char szNetworkMode[32] = {0};

    DBGPRINT(DEBUG_TRACE, "==>\n");
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));

    DBGPRINT(DEBUG_TRACE, "==>szNetworkMode=%s\n", szNetworkMode);

    DBGPRINT(DEBUG_TRACE, "==>deviceId=%s\n", deviceId);
    if (result == ACTION_STATUS_SUCCESS) {
        staInfo_root = cJSON_CreateObject();
        cJSON_AddStringToObject(staInfo_root, gwReqParaCommonKey.deviceId_key, deviceId);
        data_root = cJSON_CreateObject();

        //create devices array
        devices_root = cJSON_CreateArray();
        DBGPRINT(DEBUG_TRACE, "send_callback_sta_info,array size=%d\n", size);


        for (i = 0; i < size; i++) {
            device_root = cJSON_CreateObject();
			
            sprintf(macBuf, PRINTMAC_V2(gwcmd->data.sta_info.infos[i].MacAddress));/*v2.5 */
            sprintf(vmacBuf, PRINTMAC_V2(gwcmd->data.sta_info.infos[i].VMacAddress));/*v2.5 */
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.macAddress_key, vmacBuf);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.vMacAddress_key, vmacBuf);

            wifi_itoa(gwcmd->data.sta_info.infos[i].UpTime, upTime, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.uptime_key, upTime);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.radio_key, 
            get_radio_string(gwcmd->data.sta_info.infos[i].Radio));
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.SSID_key, (const char *)gwcmd->data.sta_info.infos[i].SSID);

            wifi_itoa(gwcmd->data.sta_info.infos[i].RSSI, rssi, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.RSSI_key, rssi);

            wifi_itoa(gwcmd->data.sta_info.infos[i].RxRate, rxRate, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_key, rxRate);

            wifi_itoa(gwcmd->data.sta_info.infos[i].TxRate, txRate, DECIMAL);
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_key, txRate);
			
            /*rxRate_rt*/
            snprintf(rxRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.sta_info.infos[i].RxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
            DBGPRINT(DEBUG_TRACE, "rxRate_rt: %s Mbps/s\n", rxRate_rt);    
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, rxRate_rt);/*v2.5 */

            /*txRate_rt*/
            snprintf(txRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
                (float)gwcmd->data.sta_info.infos[i].TxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
            DBGPRINT(DEBUG_TRACE, "rxRate_rt: %s Mbps/s\n", txRate_rt);    
            cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, txRate_rt);/*v2.5 */

            //add device info item to array
            cJSON_AddItemToArray(devices_root, device_root);
        }

		FILE *fpLock = NULL;    
 		int fd = 0;
		if ((fpLock = fopen("/var/file_lock.stad", "r+b")) == NULL) //打开文件
	    	printf("file open error!\n");

	   	fd = fileno(fpLock);

	    flock(fd, LOCK_EX); //文件加锁
	    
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

			if(0 == strcmp(szNetworkMode, "repeater"))
			{
				memcpy(macaddr, "02:0f:b5", 8);
            	DBGPRINT(DEBUG_TRACE, "vmacaddr: %s \n", macaddr);
			}
			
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
				
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.rxRate_rt_key, RxRate_new);/*v2.5 */
				cJSON_AddStringToObject(device_root, wfRespStaInfoDevicesKey.txRate_rt_key, TxRate_new);/*v2.5 */
				//add device info item to array
				cJSON_AddItemToArray(devices_root, device_root);
			}
		
		}
		flock(fd, LOCK_UN); //释放文件锁	
		fclose(fpLock); //关闭文件	

        //add array to data root
        cJSON_AddItemToObject(data_root, wfRespStaInfoDataKey.devices_key, devices_root);

        //add data to staInfo_root
        cJSON_AddItemToObject(staInfo_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "***send_callback_sta_info,result=%d\n", result);
    response = coap_new_pdu(arg->session);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(staInfo_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "1payload.s is:%s\n", rsp);

    if (arg->isRespEncrypt == 1) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }
    coap_add_token(response, arg->token_len, arg->token);
    response->tid = coap_new_message_id(arg->session);
    response->type = COAP_MESSAGE_CON;
    if ((arg->isRespEncrypt == 1) && secretKey && (NULL != encryptOut)) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            128,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, encryptOut, strlen((char *)encryptOut), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    } else {
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, rsp, strlen(rsp), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_sta_info\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }
    if (staInfo_root) {
        cJSON_Delete(staInfo_root);
    }
}

//for extend roaming: get roaming config info
void send_callback_roaming_config_info(int result, gw_cmd *gwcmd)
{
    wifi_response_cb_arg *arg = gwcmd->cb_arg;
    coap_pdu_t *response;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];

    cJSON *config_root = NULL;
    cJSON *result_root = NULL;
    cJSON *data_root;
    cJSON *lowQOS_root;
	char szRoamingSwitch[16] = {0};
	char szLowRSSI2G[16] = {0};	
	char szLowRSSI5G[16] = {0};
	char SetStr[128] = {0};

    char *deviceId = ((andlink_context *)(arg->al_ctx))->deviceID;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (result == ACTION_STATUS_SUCCESS) {

        config_root = cJSON_CreateObject();
        cJSON_AddStringToObject(config_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //add data part
        data_root = cJSON_CreateObject();
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.roamingenable");
		ucix_get(SetStr, szRoamingSwitch, sizeof(szRoamingSwitch));
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.RoamingSwitch_key, atoi(szRoamingSwitch));		
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi24g");
		ucix_get(SetStr, szLowRSSI2G, sizeof(szLowRSSI2G));
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.LowRSSI2Point4G_key, atoi(szLowRSSI2G));
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi5g");
		ucix_get(SetStr, szLowRSSI5G, sizeof(szLowRSSI5G));
		cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.LowRSSI5G_key, atoi(szLowRSSI5G));
        //lowQOS
        lowQOS_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(lowQOS_root, gwReqroamingCtlQosKey.PacketLoss_key, gwcmd->data.roam_setting.LowQOS.pkt_loss);
        cJSON_AddNumberToObject(lowQOS_root, gwReqroamingCtlQosKey.RetryRatio_key, gwcmd->data.roam_setting.LowQOS.retry_ratio);
        cJSON_AddNumberToObject(lowQOS_root, gwReqroamingCtlQosKey.XIndex_key, gwcmd->data.roam_setting.LowQOS.xindex);
        cJSON_AddItemToObject(data_root, gwReqroamingCtlDataKey.LowQOS_key, lowQOS_root);

        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.DetectPeriod_key, gwcmd->data.roam_setting.DetectPeriod);
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.RSSISwitchDelta_key, gwcmd->data.roam_setting.RSSICheckDelta);
        cJSON_AddNumberToObject(data_root, gwReqroamingCtlDataKey.DismissTime_key, gwcmd->data.roam_setting.DismissTime);

        cJSON_AddItemToObject(config_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_roaming_config_info,result=%d\n", result);
    response = coap_new_pdu(arg->session);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(config_root);
    } else {
        rsp = cJSON_Print(result_root);
    }
    if (arg->isRespEncrypt == 1) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }
    coap_add_token(response, arg->token_len, arg->token);
    response->tid = coap_new_message_id(arg->session);
    response->type = COAP_MESSAGE_CON;

    if ((arg->isRespEncrypt == 1) && secretKey && (NULL != encryptOut)) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            128,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, encryptOut, strlen((char *)encryptOut), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    } else {
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, rsp, strlen(rsp), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_stats_info,coap_add_data end...\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }
    if (config_root) {
        cJSON_Delete(config_root);
    }
}

void send_callback_stats_info(int result, gw_cmd *gwcmd)
{
    wifi_response_cb_arg *arg = gwcmd->cb_arg;
    coap_pdu_t *response;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];

    cJSON *result_root = NULL;
    cJSON *wifi_stats_root = NULL;
    cJSON *data_root;
    cJSON *status_array_root;
    cJSON *sub_status_root;
    int size = gwcmd->data.wifi_stats.cnt;
    int i, j, maxindex=0;
    char *deviceId = ((andlink_context *)(arg->al_ctx))->deviceID;

    if (result == ACTION_STATUS_SUCCESS) {
        wifi_stats_root = cJSON_CreateObject();
        cJSON_AddStringToObject(wifi_stats_root, gwReqParaCommonKey.deviceId_key, deviceId);

        data_root = cJSON_CreateObject();

        status_array_root = cJSON_CreateArray();
        DBGPRINT(DEBUG_TRACE, "send_callback_stats_info,array size=%d\n", size);
        //status data part

		for (i = 0; i < size; i++) {
			if(gwcmd->data.wifi_stats.stats[i].Index >  maxindex)
				maxindex = gwcmd->data.wifi_stats.stats[i].Index;
		}
		DBGPRINT(DEBUG_TRACE, "send_callback_stats_info,array maxindex=%d\n", maxindex);
		
		
        // WIFI
        for (j = 0; j <= maxindex; j++)
        {
	        for (i = 0; i < size; i++) {
				//DBGPRINT(DEBUG_TRACE, "j=%d i=%d gwcmd->data.wifi_stats.stats[i].Index=%d gwcmd->data.wifi_stats.stats[i].Radio=%d\n", j, i, gwcmd->data.wifi_stats.stats[i].Index, gwcmd->data.wifi_stats.stats[i].Radio);
				if((gwcmd->data.wifi_stats.stats[i].Index == j) && (gwcmd->data.wifi_stats.stats[i].Radio != 0))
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
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_stats_info,result=%d\n", result);
    response = coap_new_pdu(arg->session);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(wifi_stats_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "send_callback_stats_info json [%s]\n",rsp);

    if (arg->isRespEncrypt == 1) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }

    coap_add_token(response, arg->token_len, arg->token);
    response->tid = coap_new_message_id(arg->session);
    response->type = COAP_MESSAGE_CON;
    if ((arg->isRespEncrypt == 1) && secretKey && (NULL != encryptOut)) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            128,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, encryptOut, strlen((char *)encryptOut), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    } else {
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, rsp, strlen(rsp), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_stats_info\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }
    if (wifi_stats_root) {
        cJSON_Delete(wifi_stats_root);
    }
}

void send_callback_uplink_info(int result, gw_cmd *gwcmd)
{
    wifi_response_cb_arg *arg = gwcmd->cb_arg;
    coap_pdu_t *response;
    char *rsp;
    char macBuf[32] = {0};
	char szNetworkMode[32] = {0};
    int respCode = 1000;
    char *respCont = "fail";
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
	float rxrateRt;
	float txrateRt;
	char RxRate_rt[16] = {0};
	char TxRate_rt[16] = {0};
    unsigned char secretKeyBuf[20];

    char rssi[MAX_CHAR_TYPE_STR_LEN + 1]={0};
    char noise[MAX_CHAR_TYPE_STR_LEN + 1]={0};
    char snr[MAX_CHAR_TYPE_STR_LEN + 1]={0};
    char rxRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1]={0};
    char txRate[MAX_UNSIGNED_SHORT_TYPE_STR_LEN + 1]={0};
    char txRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1]={0};/*v2.5 add*/
    char rxRate_rt[MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1]={0};/*v2.5 add*/

    cJSON *result_root = NULL;
    cJSON *uplink_root = NULL;
    cJSON *data_root;

    char *deviceId = ((andlink_context *)(arg->al_ctx))->deviceID;//to get
    char *uplink_mac = ((andlink_context *)(arg->al_ctx))->deviceMac;
	
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
    if (result == ACTION_STATUS_SUCCESS) {
        uplink_root = cJSON_CreateObject();
        cJSON_AddStringToObject(uplink_root, gwReqParaCommonKey.deviceId_key, deviceId);

        //add data part
        data_root = cJSON_CreateObject();
        
        if (uplink_mac && strlen(uplink_mac) > 0){
            strncpy(macBuf, uplink_mac,strlen(uplink_mac)+1);
        }else {
            sprintf(macBuf, PRINTMAC_V2(gwcmd->data.uplink.mac));/*V2.5 */
        }
        
        if (gwcmd->data.uplink.uplinktype == WLAN) {
               cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, "WLAN");//need get from wifi
        } else if(gwcmd->data.uplink.uplinktype == ETH)
        {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.uplinkType_key, "Ethernet");//need get from wifi
        }
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.macAddress_key, strupr(macBuf));
        if (gwcmd->data.uplink.uplinktype == WLAN) {
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.radio_key, get_radio_string(gwcmd->data.uplink.Radio));
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.ssid_key, gwcmd->data.uplink.SSID);
            cJSON_AddNumberToObject(data_root, wfRespUplkStatusDataKey.channel_key, gwcmd->data.uplink.Channel);

            wifi_itoa(gwcmd->data.uplink.Noise, noise, DECIMAL);
            DBGPRINT(DEBUG_INFO, "noise = %s\n", noise);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.noise_key, noise);

            wifi_itoa(gwcmd->data.uplink.SNR, snr, DECIMAL);
            DBGPRINT(DEBUG_INFO, "snr: %s", snr);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.SNR_key, snr);

            wifi_itoa(gwcmd->data.uplink.RSSI, rssi, DECIMAL);
            DBGPRINT(DEBUG_INFO, "rssi=%s\n", rssi);
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.RSSI_key, rssi);
        }
		else
		{
			cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.radio_key, "");
            cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.ssid_key, "");
    		//cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.channel_key, "");
			//解决陕西IF4平台收不到设备上行的状态信息
			cJSON_AddNumberToObject(data_root, wfRespUplkStatusDataKey.channel_key, 0);
			cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.noise_key, "");
			cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.SNR_key, "");
			cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.RSSI_key, "");
		}

        wifi_itoa(gwcmd->data.uplink.RxRate, rxRate, DECIMAL);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_key, rxRate);

        wifi_itoa(gwcmd->data.uplink.TxRate, txRate, DECIMAL);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_key, txRate);
		
		/*rxRate_rt*/
		if(strcmp(szNetworkMode,"bridge") == 0 || strcmp(szNetworkMode,"repeater") == 0)
		{
			txrateRt = get_uploadspeed("eth0");
			rxrateRt = get_downloadspeed("eth0");
		}
		if(strcmp(szNetworkMode,"router") == 0)
		{
			txrateRt = get_uploadspeed("eth1");
			rxrateRt = get_downloadspeed("eth1");
		}
		sprintf(TxRate_rt, "%f",txrateRt);
		sprintf(RxRate_rt, "%f",rxrateRt);
        //snprintf(rxRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",
		//		(float)gwcmd->data.uplink.RxRate_rt* 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
		//DBGPRINT(DEBUG_TRACE, "rxRate_rt: %s Mbps/s rxrateRt = %d \n", rxRate_rt, rxrateRt);
		cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.rxRate_rt_key, RxRate_rt);
		/*rxRate_rt*/
        //snprintf(txRate_rt, MAX_UNSIGNED_FOLAT_TYPE_STR_LEN + 1, "%.06f",(float)gwcmd->data.uplink.TxRate_rt * 8/(1024 * 1024));/* (n Bytes x 8) / (1024*1024) = (n >> 17) */
		//DBGPRINT(DEBUG_TRACE, "txRate_rt: %s Mbps/s txrateRt = %d \n", txRate_rt, txrateRt);
        cJSON_AddStringToObject(data_root, wfRespUplkStatusDataKey.txRate_rt_key, TxRate_rt);
        cJSON_AddItemToObject(uplink_root, gwReqParaCommonKey.data_key, data_root);
    } else {
        result_root = cJSON_CreateObject();
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_uplink_info,result=%d\n", result);
    response = coap_new_pdu(arg->session);

    if (result == ACTION_STATUS_SUCCESS) {
        rsp = cJSON_Print(uplink_root);
    } else {
        rsp = cJSON_Print(result_root);
    }

	DBGPRINT(DEBUG_TRACE, "send_callback_uplink_info json [%s]\n",rsp);

    if (arg->isRespEncrypt == 1) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }
    coap_add_token(response, arg->token_len, arg->token);
    response->tid = coap_new_message_id(arg->session);
    response->type = COAP_MESSAGE_CON;
    if ((arg->isRespEncrypt == 1) && secretKey && (NULL != encryptOut)) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            128,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, encryptOut, strlen((char *)encryptOut), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    } else {
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, rsp, strlen(rsp), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(205));
    }

    DBGPRINT(DEBUG_TRACE, "send_callback_uplink_info\n");
    if (result_root) {
        cJSON_Delete(result_root);
    }
    if (uplink_root) {
        cJSON_Delete(uplink_root);
    }
}

void send_wifi_excute_result(char ation, int result, wifi_response_cb_arg *arg)
{
    coap_pdu_t *response;
    char *rsp;
    int respCode = 1000;
    char *respCont = "fail";
    const char *encryptKey = NULL;
    unsigned char *encryptOut = NULL;
    int secretKey = 1;
    unsigned char secretKeyBuf[20];

    cJSON *result_root = cJSON_CreateObject();
    response = coap_new_pdu(arg->session);

    DBGPRINT(DEBUG_TRACE, "===>message_id=%d\n", arg->message_id);

    if (result == ACTION_STATUS_SUCCESS) {

        if (ation == ACTION_ROAM_REQUEST) {
            respCode = 0;
        } else {
            respCode = 1;
        }
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
    } else {
        if (ation == ACTION_PARAM_SET) {
            respCode = INVALID_PARAMETER_VALUE;
            respCont = INVALID_PARAMETER_VALUE_DES;
        }
        cJSON_AddNumberToObject(result_root, "respCode", respCode);
        cJSON_AddStringToObject(result_root, "respCont", respCont);
    }

    rsp = cJSON_Print(result_root);
    if (arg->isRespEncrypt == 1) {
        DBGPRINT(DEBUG_INFO, "response data need to be encrypted\n");
        //get encrypt key first
        if ((NULL != andlink_ctx_mh) && (NULL != andlink_ctx_mh->gwToken)) {
            encryptKey = andlink_ctx_mh->gwToken;
            get_encrypt_payload((unsigned char*)rsp, encryptKey, &encryptOut);
            DBGPRINT(DEBUG_INFO, "==>get encryptKey success,encryptKey=%s", encryptKey);
        } else {
            DBGPRINT(DEBUG_INFO, "==>get encryptKey fail...");
            secretKey = 0;
        }
    }

    coap_add_token(response, arg->token_len, arg->token);
    response->tid = coap_new_message_id(arg->session);
    response->type = COAP_MESSAGE_CON;

    if ((arg->isRespEncrypt == 1) && secretKey && (NULL != encryptOut)) {
        DBGPRINT(DEBUG_TRACE, "==>send encrypt response...");
        if (!coap_add_option(response,
            128,
            coap_encode_var_bytes(secretKeyBuf, secretKey),
            secretKeyBuf)) {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option fail\n");
        } else {
            DBGPRINT(DEBUG_INFO, "add 128 secret key option success\n");
        }
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, encryptOut, strlen((char *)encryptOut), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(204));
    } else {
        coap_response_xmit_tx_data_standalone(arg->session, arg->uri, arg->token_len, arg->token, response, rsp, strlen(rsp), 1, COAP_MEDIATYPE_TEXT_PLAIN, COAP_RESPONSE_CODE(204));
    }

    DBGPRINT(DEBUG_TRACE, "send_rsp data:\n%s\n",rsp);
    cJSON_Delete(result_root);
}

void send_device_roaming_request(void *cmd)
{
    gw_rep_cmd_roaming_inform infoData;
    gw_cmd *gwcmd = cmd;
    int *result;
    char macBuf[32];
    char rssi[5];
    int respRes = -1;

    infoData.timestamp = get_timestamp();

    sprintf(macBuf, PRINTMAC(gwcmd->data.roam_request.MacAddress));
    infoData.macAddress = macBuf;

    infoData.radio = get_radio_string(gwcmd->data.roam_request.Radio);

    wifi_itoa(gwcmd->data.roam_request.RSSI, rssi, DECIMAL);
    infoData.RSSI = rssi;

    infoData.channel = gwcmd->data.roam_request.Channel;

    infoData.frequencyWidth = (char *)(gwcmd->data.roam_request.FrequencyWidth);
    respRes = device_request_roaming(&infoData, &result);
    if (respRes == 0) {

        gwcmd->coap_response_result = result;
    }

}

void send_device_roaming_inform_data(void *cmd)
{
    gw_rep_cmd_roaming_inform infoData;
    gw_cmd *gwcmd = cmd;

    char macBuf[32];
    char rssi[5];

    //common data
    infoData.timestamp = get_timestamp();

    sprintf(macBuf, PRINTMAC(gwcmd->data.low_stas.infos[0].MacAddress));
    infoData.macAddress = macBuf;

    //eventType:"RoamingDetect"
    if (gwcmd->Action == ACTION_INFORM_ROAMING_DETECT) {
        infoData.eventType = "RoamingDetect";
        infoData.radio = get_radio_string(gwcmd->data.low_stas.infos[0].Radio);
        wifi_itoa(gwcmd->data.low_stas.infos[0].RSSI, rssi, DECIMAL);
        infoData.RSSI = rssi;
        infoData.channel = gwcmd->data.low_stas.infos[0].Channel;
        infoData.frequencyWidth = (char *)(gwcmd->data.low_stas.infos[0].FrequencyWidth);
        infoData.packetLoss = gwcmd->data.low_stas.infos[0].LowQOS.pkt_loss;
        infoData.retryRatio = gwcmd->data.low_stas.infos[0].LowQOS.retry_ratio;
        infoData.xIndex = gwcmd->data.low_stas.infos[0].LowQOS.xindex;

        device_roaming_inform(&infoData);
    } else if (gwcmd->Action == ACTION_INFORM_ROAMING_RESULT) { 
        infoData.eventType = gwcmd->data.roam_result.eventype;
        sprintf(macBuf, PRINTMAC(gwcmd->data.roam_result.MacAddress));
        infoData.macAddress = macBuf;
        device_roaming_result_inform(&infoData);
    }

}

void wifi_call_back(void *cmd)
{
    gw_cmd *gwcmd = cmd;
    int result = gwcmd->result;
    wifi_response_cb_arg *paraSyncArg;
    uint8_t *token;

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
        send_wifi_excute_result(gwcmd->Action,result, (wifi_response_cb_arg *)(gwcmd->cb_arg));
        break;
    case ACTION_WIFI_STATS:
        send_callback_stats_info(result, gwcmd);
        break;
    case ACTION_PARAM_GET:
        send_callback_apConfig_info(result, gwcmd);
        break;
    case ACTION_UPLINK_STATUS:
        send_callback_uplink_info(result, gwcmd);
        break;
    case ACTION_STA_INFO:
        send_callback_sta_info(result, gwcmd);
        break;
    case ACTION_ROAM_SETTING_GET:
        send_callback_roaming_config_info(result, gwcmd);
        break;
    default:
        break;
    };
    paraSyncArg = (wifi_response_cb_arg *)(gwcmd->cb_arg);
    token = paraSyncArg->token;
    if (token) {
        DBGPRINT(DEBUG_INFO, "Get call back of action end free token\n");
        free(token);
        token = NULL;
    }
    if (paraSyncArg) {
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

void wifi_roaming_call_back(void *cmd)
{
    gw_cmd *gwcmd = cmd;

    DBGPRINT(DEBUG_TRACE, "Get call back of action %d \n", gwcmd->Action);

    switch (gwcmd->Action) {
    case ACTION_INFORM_ROAMING_DETECT:
    case ACTION_INFORM_ROAMING_RESULT:
        send_device_roaming_inform_data(cmd);
        break;
    case ACTION_INFORM_ROAMING_REQUEST:
        send_device_roaming_request(cmd);
        break;
    default:
        break;
    };
}
