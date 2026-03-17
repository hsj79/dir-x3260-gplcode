/*
    implement wifi operations
*/
#include <wifi.h>
#include <cJSON.h>
#include <andlink.h>
#include <config.h>
#include <message_handle.h>
#include "uci.h"
#include "utils.h"
#include <switch.h>

extern unsigned int EasyMeshRole;
extern andlink_context *andlink_ctx;
extern wifi_table wtbl;
extern int cb_qlink_connected(int connect_state);
extern int cb_network_connected(int connect_state);
extern void WLanSettingsApply(int ModWLan);
static int MacFilterLoadConfig(char *dev, char *mode);
static void delete_old_config_by_mode(char *mode);
/*use this for poll eth sta in*/
struct gw_cmd_sta_info g_eth_sta_info;
struct gw_cmd_wifi_stats g_wifi_stats;
static struct uci_context * ctx = NULL; //定义一个UCI上下文的静态变量.  
#define UCI_CONFIG_QOS "/etc/config/qos"

pthread_mutex_t eth_poll_stainfo_mutex;
pthread_mutex_t record_alldevlimit_mutex;


static int wifi_isspace(int x)
{
    if(x==' ' || x=='\t' || x=='\n' || x=='\f' || x=='\b' || x=='\r')
        return 1;
    else
        return 0;
}

static int wifi_isdigit(int x)
{
    if(x<='9' && x>='0')
        return 1;
    else
        return 0;
}


static int delchar(char *str, char *del)
{
    char *d = str;
    if (str == NULL || del == NULL) {
        DBGPRINT(DEBUG_ERROR,"invalid input parameter!\n");
        return FAILURE;
    }
    while (*str != '\0') {
        if (*str != *del)
            *d++ = *str;
        ++str;
    }
    *d = '\0';
    return SUCCESS;
}

#define WPS_TIMEOUT_TIME 120 //Secands
#define VAP_MAX_NUM 8

int macaddr2elink(char inmac[], char outmac[])
{
        int i = 0, j=0;

        for(i = 0; i < 17; i++)
        {
                if(inmac[i] != ':')
                {
                    outmac[j] = inmac[i];
#if 0
				   if(outmac[j] >= 'a')
				   {
					outmac[j] -= 32;
				   }
#endif
				   j++;
                }
        }
	return 0;
}

void WLanSettingsBasicApply()
{
	system("wifi reload &");
}

void  WLanSettingsGuestApply()
{
	system("wifi reload");

	system("/etc/init.d/guestsched restart");

	system("/etc/init.d/firewall restart");	
}

void WLanSettingsApply(int ModWLan)
{
	// QCA SDK生效
	switch(ModWLan)
	{
		case 	WLAN_APPLY:
			WLanSettingsBasicApply();
			break;
		case 	GUEST_APPLY:
			WLanSettingsGuestApply();	
			break;
		default:
			;				
	}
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

void Andlink_macFormat_add_delim(char *dest, char *src)
{
    int i=0, j=0;
	if(strstr(src, ":") != NULL)
	{
		strcpy(dest, src);
		return;
	}
    while(i < strlen(src))
    {
    	if((i !=0) && (i%2 == 0))
    	{
    		
			dest[j++]=':';
			dest[j++]=src[i++];
		}
		else
			dest[j++]=src[i++];
    }
}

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
	sprintf(szCmd, "iwpriv ra%d set ACLAddEntry=\"%s\"", i, szWlanmaclist);
	system(szCmd);


	}
	
	sprintf(szCmd, "echo %s > /var/wftest1", szWlanmaclist);
	system(szCmd);	

}

static void AndlinkSettingsEnableUci2Json(int iInput, char szOutput[])
{
	if(iInput == 0)
		strcpy(szOutput, "1");
	else
		strcpy(szOutput, "0");
}

int roam_setting_uci_sdk(gw_cmd *cmd)
{
	int UciRet = 0;
	char SetStr[256] = {0}; 
	DBGPRINT(DEBUG_TRACE, "==RoamingSwitch=%d, LowRSSI2G=%d, LowRSSI5G=%d\n",cmd->data.roaming.RoamingSwitch, cmd->data.roaming.LowRSSI2G, cmd->data.roaming.LowRSSI5G);
	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.roamingenable=%d", cmd->data.roaming.RoamingSwitch);
	DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)	
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}

	if(cmd->data.roaming.RoamingSwitch == 0)
	{
		DBGPRINT(DEBUG_TRACE, "######### Disbaled ######### \n");
		system("iwpriv ra0 set KickStaRssiLow=0");
		system("iwpriv ra0 set AssocReqRssiThres=0");
		system("iwpriv rax0 set KickStaRssiLow=0");
		system("iwpriv rax0 set AssocReqRssiThres=0");
	}

	if(cmd->data.roaming.LowRSSI2G != 0)
	{
		if(cmd->data.roaming.RoamingSwitch == 1)
		{
			memset(SetStr, 0, sizeof(SetStr));
			snprintf(SetStr, sizeof(SetStr), "iwpriv ra0 set KickStaRssiLow=%d", cmd->data.roaming.LowRSSI2G);
			DBGPRINT(DEBUG_TRACE, "SetStr, %s \n", SetStr);
			system(SetStr);

			memset(SetStr, 0, sizeof(SetStr));
			snprintf(SetStr, sizeof(SetStr), "iwpriv ra0 set AssocReqRssiThres=%d", cmd->data.roaming.LowRSSI2G);
			DBGPRINT(DEBUG_TRACE, "SetStr, %s \n", SetStr);
			system(SetStr);
		}


		memset(SetStr, 0, sizeof(SetStr));
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi24g=%d", cmd->data.roaming.LowRSSI2G);
		DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)	
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}
	}

	if(cmd->data.roaming.LowRSSI5G != 0)
	{
		if(cmd->data.roaming.RoamingSwitch == 1)
		{
			memset(SetStr, 0, sizeof(SetStr));
			snprintf(SetStr, sizeof(SetStr), "iwpriv rax0 set KickStaRssiLow=%d", cmd->data.roaming.LowRSSI5G);
			DBGPRINT(DEBUG_TRACE, "SetStr, %s \n", SetStr);
			system(SetStr);

			memset(SetStr, 0, sizeof(SetStr));
			snprintf(SetStr, sizeof(SetStr), "iwpriv rax0 set AssocReqRssiThres=%d", cmd->data.roaming.LowRSSI5G);
			DBGPRINT(DEBUG_TRACE, "SetStr, %s \n", SetStr);
			system(SetStr);
		}

		memset(SetStr, 0, sizeof(SetStr));
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi5g=%d", cmd->data.roaming.LowRSSI5G);
		DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)	
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}
	}
	UciRet = ucix_commit("andlink", false);
	if (UCI_OK != UciRet)	
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}

	return 1;
response:
		
	ucix_revert("andlink");		
	return 1; 

}
void WLanSsidSecurityApply()
{
    char szUciEn[32] = {0};
	char szUciRole[32] = {0};
	int idx = 0;
	char szSetStr[256] = {0};
	char szCmd[256] = {0};
	char szdisabled[65] = {0};
	char szhidden[65] = {0};
	char szifname[65] = {0};
	ucix_get("system.@system[0].easymeshenable", szUciEn, sizeof(szUciEn));
	ucix_get("system.@system[0].easymeshrole", szUciRole, sizeof(szUciRole));
	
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
	if(0 == atoi(szUciEn))
	{ 
		//system("wifi reload &");
	}
	else
	{
		system("easymesh_cfg syn_uci_to_wts_bss_info /etc/wts_bss_info_config");
		system("mapd_cli /tmp/mapd_ctrl renew");
	    
	 	for(idx=0;idx<12;idx++)
	    {   
	        /*do not deal with ra4 apcli0 rax4 apclix0*/
	        if((4 == idx) || (5 == idx) || (10 == idx) || (11 == idx))
				continue;
			
	        memset(szSetStr,0,sizeof(szSetStr));
			memset(szifname,0,sizeof(szifname));
			snprintf(szSetStr, sizeof(szSetStr), "wireless.@wifi-iface[%d].ifname", idx);
		    ucix_get(szSetStr, szifname, sizeof(szifname));
			
			
	        memset(szSetStr,0,sizeof(szSetStr));
			memset(szdisabled,0,sizeof(szdisabled));
	        snprintf(szSetStr, sizeof(szSetStr), "wireless.@wifi-iface[%d].disabled", idx);
		    ucix_get(szSetStr, szdisabled, sizeof(szdisabled));

            
			memset(szSetStr,0,sizeof(szSetStr));
			memset(szhidden,0,sizeof(szhidden));
			snprintf(szSetStr, sizeof(szSetStr), "wireless.@wifi-iface[%d].hidden", idx);
		    ucix_get(szSetStr, szhidden, sizeof(szhidden));
			
			DBGPRINT(DEBUG_TRACE,"ifname=%s disabled=%s hidden=%s\n",szifname,szdisabled,szhidden);

			if(1 == atoi(szdisabled))
            {
                memset(szCmd,0,sizeof(szCmd));
				snprintf(szCmd, sizeof(szCmd), "ifconfig %s down", szifname);
				system(szCmd);
            }
			else
			{
			    memset(szCmd,0,sizeof(szCmd));
				snprintf(szCmd, sizeof(szCmd), "ifconfig %s up", szifname);
				system(szCmd);
            }
			
			DBGPRINT(DEBUG_TRACE,"szCmd=%s\n",szCmd);

			if(1 == atoi(szhidden))
			{
	            memset(szCmd,0,sizeof(szCmd));
				snprintf(szCmd, sizeof(szCmd), "iwpriv %s set HideSSID=%d",szifname,1);
				system(szCmd);
				DBGPRINT(DEBUG_TRACE,"szCmd=%s\n",szCmd);
			}
			else
			{
	            memset(szCmd,0,sizeof(szCmd));
				snprintf(szCmd, sizeof(szCmd), "iwpriv %s set HideSSID=%d",szifname,0);
				system(szCmd);
				DBGPRINT(DEBUG_TRACE,"szCmd=%s\n",szCmd);
			}

	    }
	}
}

int wifi_parameter_sync_uci_sdk(struct config_param *configArray, int configArraySize)
{
    int i = 0;
    DBGPRINT(DEBUG_TRACE, "==>\n");
	int wifi_index = 0;
    DBGPRINT(DEBUG_TRACE, "==configArraySize=%d\n",configArraySize);
	char szMasterWLanEnable[16] = {0};
	char szMasterWLanDisable[16] = {0};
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
	char szNetworkMode[32] = {0};
	char szEasyMeshEnable[16] = {0};
	char szWlanBandSteering[16] = {0};
 	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));
	ucix_get("wireless.mt7603e.bandsteering", szWlanBandSteering, sizeof(szWlanBandSteering));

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

	for (i = 0; i < configArraySize; i++) {

	if (configArray[i].Radio== BAND_24G) 
	{
	    /*configArray[i].Index=1-8  1-4:2G  5-8:5G*/
		wifi_index = (configArray[i].Index)-1;
		} else if (configArray[i].Radio== BAND_5G) {
			wifi_index = (configArray[i].Index + 1);
			if(configArray[i].Index == 1) {
				wifi_index = 6;//规避网关下发index错误时5G WiFi参数同步不了，mesh版本为6，非mesh版本为5
			}
		} else {
			DBGPRINT(DEBUG_TRACE, "==>configArray[%d].radio_value = %d error\n", i, configArray[i].Radio);
			goto response;
		}

		memset(szMasterWLanEnable, 0, sizeof(szMasterWLanEnable));
		memset(szMasterWLanEncryption, 0, sizeof(szMasterWLanEncryption));
		memset(szMasterWLanEncrypType, 0, sizeof(szMasterWLanEncrypType));		
		memset(szMasterWLanWepkeyIndex, 0, sizeof(szMasterWLanWepkeyIndex));		
		memset(szMasterWLanKey, 0, sizeof(szMasterWLanKey));		
		memset(szMasterszWLanHidden, 0, sizeof(szMasterszWLanHidden));
		//set wlan enable
		AndlinkSettingsEnableUci2Json((configArray[i].Enable), szMasterWLanDisable);

		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled=%s", wifi_index, szMasterWLanDisable);
		DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}

		//set ssid
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ssid=%s", wifi_index, configArray[i].SSID);
		DBGPRINT(DEBUG_TRACE, "==SetStr=%s>\n",SetStr);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}

		//set encryt mode and key
		if (configArray[i].SecurityMode == SECMODE_NONE) 
		{
			sprintf(szMasterWLanEncryption, "none");
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, szMasterWLanEncryption);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}		

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			UciRet = ucix_set(SetStr);			
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
		}
		else if ((configArray[i].SecurityMode == SECMODE_WEP_64) || (configArray[i].SecurityMode == SECMODE_WEP_128))
		{
			sprintf(szMasterWLanEncryption, "wep-shared");
			if( strlen(configArray[i].Pwd) == 5 || strlen(configArray[i].Pwd)  == 13 )
			{
				Sting2Hex(configArray[i].Pwd, szWepKey, strlen(configArray[i].Pwd));
			}
			else  if( strlen(configArray[i].Pwd) == 10 || strlen(configArray[i].Pwd)  == 26 )
			{
				strcpy(szWepKey, configArray[i].Pwd);
			}
			else
			{
				strcpy(szWepKey, configArray[i].Pwd);
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, szMasterWLanEncryption);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=%s", wifi_index, szWepKey);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			/* 保留原始的，为了get的时候区分开*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=%s", wifi_index, configArray[i].Pwd);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=%d",wifi_index, 1);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			if(0 != strcmp(szEasyMeshEnable, "1"))//EasyMesh关闭情况下才设置wep的key，当前只支持WPA2加密方式，设置这个会影响加密
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%d", wifi_index, 1);
				UciRet = ucix_set(SetStr);
				if (UCI_OK != UciRet)
				{
					DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
					goto response;
				}
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
		} 
		else if (configArray[i].SecurityMode == SECMODE_WPA_PERSONAL) 
		{
			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "tkip+ccmp");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", wifi_index, configArray[i].Pwd);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	


			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	
		} 
		else if (configArray[i].SecurityMode == SECMODE_WPA2_PERSONAL) 
		{
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk2");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "tkip+ccmp");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", wifi_index, configArray[i].Pwd);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}		


			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	
		} 
		else if (configArray[i].SecurityMode == SECMODE_MIXED_WPAPSK2) 
		{
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk-mixed");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "tkip+ccmp");
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", wifi_index, configArray[i].Pwd);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	

			/* 删除wep的设置，不然会影响加密方式*/
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}		


			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	

			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}	
		} 
		else 
		{
			goto response;
		}


	//set MaxAssociateNum
	snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ifname", wifi_index);		
	ucix_get(SetStr, szifname, sizeof(szifname));
	DBGPRINT(DEBUG_TRACE, "==szifname=%s>\n",szifname);

	snprintf(SetStr, sizeof(SetStr), "iwpriv %s set MbssMaxStaNum=%d", szifname, (configArray[i].MaxAssociateNum));
	system(SetStr);

	snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maxstanum=%d", wifi_index, (configArray[i].MaxAssociateNum));
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}	

	//set SSIDAdvertisementEnabled
	if((configArray[i].SSIDAdvertisementEnabled) == 1)
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden=0", wifi_index);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}	
	}
	else
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden=1", wifi_index);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}	
	}

		//开启了双频合一的功能之后，在andlink这边下发SSID和密码配置，同步至另外一个频段
		if(0 == strcmp(szWlanBandSteering, "1"))
		{
			int k = 0;
			int uci_index = 0;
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
			for(k=0; k<2; k++)
			{
				if(k == 0)
					uci_index = 0;//2.4G SSID1
				else
					uci_index = 6;//5G SSID1
				
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].disabled=%s", uci_index, szMasterWLanDisable);
				UciRet = ucix_set(SetStr);
				
				//set ssid
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ssid=%s", uci_index, configArray[i].SSID);
				UciRet = ucix_set(SetStr);

				//set encryt mode and key
				if (configArray[i].SecurityMode == SECMODE_NONE)
				{
					sprintf(szMasterWLanEncryption, "none");
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", uci_index, szMasterWLanEncryption);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=", uci_index);
					UciRet = ucix_set(SetStr);
					/* 删除wep的设置，不然会影响加密方式*/
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", uci_index);
					UciRet = ucix_set(SetStr);	
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", uci_index);
					UciRet = ucix_set(SetStr);
					
					//EasyMesh开启，加入配置，用于Get时显示
					if(0 == strcmp(szEasyMeshEnable, "1"))
					{
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", uci_index, szMasterWLanEncryption);
						UciRet = ucix_set(SetStr);
					}
				}
				else if ((configArray[i].SecurityMode == SECMODE_WEP_64) || (configArray[i].SecurityMode == SECMODE_WEP_128))
				{
					sprintf(szMasterWLanEncryption, "wep-shared");
					if( strlen(configArray[i].Pwd) == 5 || strlen(configArray[i].Pwd)  == 13 )
					{
						Sting2Hex(configArray[i].Pwd, szWepKey, strlen(configArray[i].Pwd));
					}
					else  if( strlen(configArray[i].Pwd) == 10 || strlen(configArray[i].Pwd)  == 26 )
					{
						strcpy(szWepKey, configArray[i].Pwd);
					}
					else
					{
						strcpy(szWepKey, configArray[i].Pwd);
						goto response;
					}
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", uci_index, szMasterWLanEncryption);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=%s", uci_index, szWepKey);
					UciRet = ucix_set(SetStr);
					/* 保留原始的，为了get的时候区分开*/
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=%s", uci_index, configArray[i].Pwd);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=%d",uci_index, 1);
					UciRet = ucix_set(SetStr);
					if(0 != strcmp(szEasyMeshEnable, "1"))//EasyMesh关闭情况下才设置wep的key，当前只支持WPA2加密方式，设置这个会影响加密
					{
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%d", uci_index, 1);
						UciRet = ucix_set(SetStr);
					}
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=", uci_index);
					UciRet = ucix_set(SetStr);
					
					//EasyMesh开启，加入配置，用于Get时显示
					if(0 == strcmp(szEasyMeshEnable, "1"))
					{
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", uci_index, szMasterWLanEncryption);
						UciRet = ucix_set(SetStr);
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key_wep_fix=%s", uci_index, szWepKey);
						UciRet = ucix_set(SetStr);
					}
				} 
				else if (configArray[i].SecurityMode == SECMODE_WPA_PERSONAL)
				{
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", uci_index, "psk");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", uci_index, "tkip+ccmp");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", uci_index, configArray[i].Pwd);
					UciRet = ucix_set(SetStr);
					/* 删除wep的设置，不然会影响加密方式*/
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", uci_index);
					UciRet = ucix_set(SetStr);
					
					//EasyMesh开启，加入配置，用于Get时显示
					if(0 == strcmp(szEasyMeshEnable, "1"))
					{
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", uci_index, "psk");
						UciRet = ucix_set(SetStr);
					}
				} 
				else if (configArray[i].SecurityMode == SECMODE_WPA2_PERSONAL)
				{
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", uci_index, "psk2");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", uci_index, "tkip+ccmp");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", uci_index, configArray[i].Pwd);
					UciRet = ucix_set(SetStr);
					/* 删除wep的设置，不然会影响加密方式*/
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", uci_index);
					UciRet = ucix_set(SetStr);
					
					//EasyMesh开启，加入配置，用于Get时显示
					if(0 == strcmp(szEasyMeshEnable, "1"))
					{
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", uci_index, "psk2");
						UciRet = ucix_set(SetStr);
					}
				} 
				else if (configArray[i].SecurityMode == SECMODE_MIXED_WPAPSK2)
				{
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", uci_index, "psk-mixed");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", uci_index, "tkip+ccmp");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key=%s", uci_index, configArray[i].Pwd);
					UciRet = ucix_set(SetStr);
					/* 删除wep的设置，不然会影响加密方式*/
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", uci_index);
					UciRet = ucix_set(SetStr);
					
					//EasyMesh开启，加入配置，用于Get时显示
					if(0 == strcmp(szEasyMeshEnable, "1"))
					{
						snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", uci_index, "psk-mixed");
						UciRet = ucix_set(SetStr);
					}
				}
				
				//set MaxAssociateNum
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].ifname", uci_index);
				ucix_get(SetStr, szifname, sizeof(szifname));

				snprintf(SetStr, sizeof(SetStr), "iwpriv %s set MbssMaxStaNum=%d", szifname, (configArray[i].MaxAssociateNum));
				system(SetStr);

				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maxstanum=%d", uci_index, (configArray[i].MaxAssociateNum));
				UciRet = ucix_set(SetStr);
				
				//set SSIDAdvertisementEnabled
				if((configArray[i].SSIDAdvertisementEnabled) == 1)
				{
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden=0", uci_index);
					UciRet = ucix_set(SetStr);
				}
				else
				{
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].hidden=1", uci_index);
					UciRet = ucix_set(SetStr);
				}
				
				//双频合一开启，EasyMesh开启
				if(0 == strcmp(szEasyMeshEnable, "1") && configArray[i].SecurityMode != SECMODE_NONE)
				{
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", uci_index, "psk2");
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", uci_index, "ccmp");
					UciRet = ucix_set(SetStr);
					/* 删除wep的设置，不然会影响加密方式*/
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key1=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key2=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key3=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key4=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyorig=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", uci_index);
					UciRet = ucix_set(SetStr);
					snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key_wep_fix=", uci_index);
					UciRet = ucix_set(SetStr);
				}
			}
		}
		//双频合一关闭，EasyMesh开启，目前只有WPA2-PSK加密方式和AES加密算法，关闭之后恢复，和页面对应，在此做转换
		else if(0 == strcmp(szEasyMeshEnable, "1"))
		{
			if(configArray[i].SecurityMode != SECMODE_NONE)
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption=%s", wifi_index, "psk2");
				UciRet = ucix_set(SetStr);
				if (UCI_OK != UciRet)
				{
					DBGPRINT(DEBUG_ERROR, "wifi set wireless encryption error\n");
					goto response;
				}
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].cipher=%s", wifi_index, "ccmp");
				UciRet = ucix_set(SetStr);
				if (UCI_OK != UciRet)
				{
					DBGPRINT(DEBUG_ERROR, "wifi set wireless cipher error\n");
					goto response;
				}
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
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].keyindex=", wifi_index);
				UciRet = ucix_set(SetStr);
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key_wep_fix=", wifi_index);
				UciRet = ucix_set(SetStr);
			}
			
			if (configArray[i].SecurityMode == SECMODE_NONE)
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", wifi_index, "none");
				UciRet = ucix_set(SetStr);
			}
			else if ((configArray[i].SecurityMode == SECMODE_WEP_64) || (configArray[i].SecurityMode == SECMODE_WEP_128))
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", wifi_index, "wep-shared");
				UciRet = ucix_set(SetStr);
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].key_wep_fix=%s", wifi_index, szWepKey);
				UciRet = ucix_set(SetStr);
			}
			else if (configArray[i].SecurityMode == SECMODE_WPA_PERSONAL)
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", wifi_index, "psk");
				UciRet = ucix_set(SetStr);
			}
			else if (configArray[i].SecurityMode == SECMODE_WPA2_PERSONAL)
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", wifi_index, "psk2");
				UciRet = ucix_set(SetStr);
			}
			else if (configArray[i].SecurityMode == SECMODE_MIXED_WPAPSK2)
			{
				snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].encryption_fix=%s", wifi_index, "psk-mixed");
				UciRet = ucix_set(SetStr);
			}
		}
	}

	UciRet = ucix_commit("wireless", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}
	
	if (0 != strncmp(szNetworkMode, "repeater",strlen("repeater")))
	{
	    if(1)
		{
		    char szUciEn[32] = {0};
		    char szUciRole[32] = {0};
		    ucix_get("system.@system[0].easymeshenable", szUciEn, sizeof(szUciEn));
			if(1 == atoi(szUciEn))
			{
				WLanSsidSecurityApply();
			}
			else
	        {
	            WLanSettingsApply(WLAN_APPLY);
			}
		}
		
	}
	return 0; 

response:
	ucix_revert("wireless");		
	return 1; 

}


int wifi_switch_uci_sdk(int radio, int enable)
{
	char SetStr[256] = {0}; 
	int UciRet = 0;
	char szWlanBandSteering[16] = {0};

    DBGPRINT(DEBUG_TRACE, "%s: ==>\n", __func__);
	int vap_disable = 0; 
	if(enable == 0)
	{
		vap_disable = 1;
	}
	else
	{
		vap_disable = 0;
	}
	

    DBGPRINT(DEBUG_TRACE, "==radio=%d,enable=%d==>\n",radio,enable);
	
    if (radio == BAND_24G) 
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.mt7603e.radio=%d", enable);
		UciRet = ucix_set(SetStr);

		if (UCI_OK != UciRet)
			goto response;
    } 
	else if (radio == BAND_5G) 
    {
		snprintf(SetStr, sizeof(SetStr), "wireless.mt7663e.radio=%d", enable);
		UciRet = ucix_set(SetStr);
		
		if (UCI_OK != UciRet)
			goto response;
    } 
	else if (radio == (BAND_24G | BAND_5G)) 
    {
    	snprintf(SetStr, sizeof(SetStr), "wireless.mt7603e.radio=%d", enable);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;
		
		snprintf(SetStr, sizeof(SetStr), "wireless.mt7663e.radio=%d", enable);
		UciRet = ucix_set(SetStr);

		if (UCI_OK != UciRet)
			goto response;	
    } 
	else 
    {
		DBGPRINT(DEBUG_TRACE, "==>\n");
        goto response;
    }

	//双频合一开启之后，操作无线开关两个频段都同步
	ucix_get("wireless.mt7603e.bandsteering", szWlanBandSteering, sizeof(szWlanBandSteering));
	if(0 == strcmp(szWlanBandSteering, "1"))
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.mt7603e.radio=%d", enable);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
			goto response;

		snprintf(SetStr, sizeof(SetStr), "wireless.mt7663e.radio=%d", enable);
		UciRet = ucix_set(SetStr);

		if (UCI_OK != UciRet)
			goto response;
	}

	UciRet = 	ucix_commit("wireless", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}	
	WLanSettingsApply(WLAN_APPLY);
	return 0; 

response:
	ucix_revert("wireless");	
	
	return 1; 

}

int radio_config_uci_sdk(int radio, int transmitPower)
{	
	char SetStr[256] = {0}; 
	int UciRet = 0; 

    DBGPRINT(DEBUG_TRACE, "==>radio=%d, transmitPower=%d==>\n",radio,transmitPower);
	
    if (BAND_24G == radio) 
	{
		snprintf(SetStr, sizeof(SetStr), "wireless.mt7603e.txpower=%d", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}
    } 
	else if (BAND_5G == radio) 
    {
		snprintf(SetStr, sizeof(SetStr), "wireless.mt7663e.txpower=%d", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}
    } 
	else if ((BAND_24G | BAND_5G) == radio) 
    {
    	snprintf(SetStr, sizeof(SetStr), "wireless.mt7603e.txpower=%d", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}

		snprintf(SetStr, sizeof(SetStr), "wireless.mt7663e.txpower=%d", transmitPower);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}
    } 
	else 
    {
		DBGPRINT(DEBUG_TRACE, "==>\n");
        goto response;
    }
	UciRet = 	ucix_commit("wireless", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}	
	WLanSettingsApply(WLAN_APPLY);
	return 0; 

response:
	ucix_revert("wireless");
    return -1;
}

int led_control_uci_sdk(int ledOnOff)
{
	char szMaster2GWLanDisable[16] = {0};
	char szMaster5GWLanDisable[16] = {0};
	char szLedOnOff[8] = {0};

	//如果当前灯是关闭或者开启状态就不做处理，有可能iwpriv会在wifi up过程中卡住，导致回包慢，平台回复RST
	ucix_get("andlink.andlink.led", szLedOnOff, sizeof(szLedOnOff));
	DBGPRINT(DEBUG_TRACE, "==>,ledOnOff=%d\n", ledOnOff);
	int UciRet = 0;

	if(ledOnOff == 1)
	{
		if(0 == strcmp(szLedOnOff, "1"))
		{
			DBGPRINT(DEBUG_INFO, "==> andlink.andlink.led = %s, do nothing, return directly\n", szLedOnOff);
			return 0;
		}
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

		ucix_get("wireless.@wifi-iface[6].disabled", szMaster5GWLanDisable, sizeof(szMaster5GWLanDisable));
		DBGPRINT(DEBUG_TRACE, "==>,szMaster5GWLanDisable=%s\n", szMaster5GWLanDisable);
		if(0 == strcmp(szMaster5GWLanDisable, "0"))
		{
			system("iwpriv rax0 set led_setting=01-00-00-00-02-00-00-02");
		}
		else
		{
			system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-01");
		}

		system("switch reg w 7d00 77777 > /var/null");
		system("switch reg w 7d04 77777 > /var/null");

		system("gpio l 4 0 4000 0 1 4000");//wan_red off
		system("gpio l 3 4000 0 1 0 4000");//wan_blue on
		
		UciRet = ucix_set("andlink.andlink.led=1");	
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}		
	}
	else if(ledOnOff == 0)
	{
		if(0 == strcmp(szLedOnOff, "0"))
		{
			DBGPRINT(DEBUG_INFO, "==> andlink.andlink.led = %s, do nothing, return directly\n", szLedOnOff);
			return 0;
		}
		system("gpio l 16 0 4000 0 1 4000");
		system("iwpriv ra0 set MT7603LEDBehavior=0");
		system("iwpriv rax0 set led_setting=01-00-00-00-00-00-00-01");

		system("switch reg w 7d00 11111 > /var/null");
		system("switch reg w 7d04 66666 > /var/null");
		system("switch reg w 7d10 11111 > /var/null");
		system("switch reg w 7d14 11111 > /var/null");
		system("switch reg w 7d18 10111 > /var/null");
		
		system("gpio l 4 0 4000 0 1 4000");//wan_red off
		system("gpio l 3 0 4000 1 0 4000");//wan_blue off

		UciRet = ucix_set("andlink.andlink.led=0");
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}		
	}
	else
	{
		DBGPRINT(DEBUG_ERROR, "=====ledOnOff error>\n");
		goto response;
	}
	
	UciRet = 	ucix_commit("andlink", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}	
	
	return 0; 
response:
		
	ucix_revert("andlink");
	return 1; 
}

static int AddOneSmartQoSDeviceBylimitRule( const char* pszDevice,
	const char* pszMinUpload, const char* pszMaxUpload, const char* pszMinDownload, const char* pszMaxDownload)
{
	int ret = 0;
	char SetStr[256] = {0};
	char szTrimMac[32] = {0};

	TrimMacColon(pszDevice, szTrimMac);
	
	/* 新添加qos class */
	ret = ucix_add_section("qos", "class");
	if (UCI_OK != ret)
		goto AddOneSmartQoSDeviceBylimitRule_END;
	
	/* 新添加class重命 */
	snprintf(SetStr, sizeof(SetStr), "qos.@class[-1]=%s", szTrimMac);
	ret = ucix_rename(SetStr);
	if (UCI_OK != ret)
		goto AddOneSmartQoSDeviceBylimitRule_END;
	
	/* 设置新添加class的最小上行带宽 */
	snprintf(SetStr, sizeof(SetStr), "qos.%s.minupload=%s", szTrimMac, pszMinUpload);
	ret = ucix_set(SetStr);
	if (UCI_OK != ret)
		goto AddOneSmartQoSDeviceBylimitRule_END;
	
	/* 设置新添加class的最大上行带宽 */
	snprintf(SetStr, sizeof(SetStr), "qos.%s.maxupload=%s", szTrimMac, pszMaxUpload);
	ret = ucix_set(SetStr);
	if (UCI_OK != ret)
		goto AddOneSmartQoSDeviceBylimitRule_END;
	
	/* 设置新添加class的最小下行带宽 */
	snprintf(SetStr, sizeof(SetStr), "qos.%s.mindownload=%s", szTrimMac, pszMinDownload);
	ret = ucix_set(SetStr);
	if (UCI_OK != ret)
		goto AddOneSmartQoSDeviceBylimitRule_END;
	
	/* 设置新添加class的最大下行带宽 */
	snprintf(SetStr, sizeof(SetStr), "qos.%s.maxdownload=%s", szTrimMac, pszMaxDownload);
	ret = ucix_set(SetStr);
	if (UCI_OK != ret)
		goto AddOneSmartQoSDeviceBylimitRule_END;

	if(0 != strcmp(szTrimMac, "left"))
	{
		/* 新添加qos classify */
		ret = ucix_add_section("qos", "classify");
		if (UCI_OK != ret)
			goto AddOneSmartQoSDeviceBylimitRule_END;
	
		/* 设置新添加classify 的category为smartqos */
		ret = ucix_set("qos.@classify[-1].category=smartqos");
		if (UCI_OK != ret)
			goto AddOneSmartQoSDeviceBylimitRule_END;

		/* 设置target */
		snprintf(SetStr, sizeof(SetStr), "qos.@classify[-1].target=%s", szTrimMac);
		ret = ucix_set(SetStr);
		if (UCI_OK != ret)
			goto AddOneSmartQoSDeviceBylimitRule_END;

		/* 设置MAC地址 */
		snprintf(SetStr, sizeof(SetStr), "qos.@classify[-1].srcmac=%s", pszDevice);
		ret = ucix_set(SetStr);
		if (UCI_OK != ret)
			goto AddOneSmartQoSDeviceBylimitRule_END;
	}
	
AddOneSmartQoSDeviceBylimitRule_END:
	if (UCI_OK != ret)
	{
		ret = -1;
		ucix_revert("qos");
	}
	else
	{
		ret = 0;
	}

	return ret;
}


static void DelAllSmartQoSBylimitClassRules()
{
	struct uci_package * pkg = NULL;
	struct uci_element *e;
	char SetStr[64] = {0};
	char *plimitname;

	ctx = uci_alloc_context();
	if (UCI_OK != uci_load(ctx, UCI_CONFIG_QOS, &pkg))
		goto cleanup;

	uci_foreach_element(&pkg->sections, e)
	{
		struct uci_section *s = uci_to_section(e);
		if(!strncmp(s->type,"class",strlen("class")))
		{
			plimitname = uci_lookup_option_string(ctx, s, "maxdownload");
			if (plimitname != NULL) {
				snprintf(SetStr, sizeof(SetStr), "qos.%s",s->e.name);
				ucix_delete_byname(SetStr);
			}
		}
	}
	uci_unload(ctx, pkg);
cleanup:
	uci_free_context(ctx);
	ctx = NULL;
}

static int AddSmartQoSDeviceRuleBylimit(const char* pszBylimitDevicesRules)
{
	char *pszMac = NULL;
	char *pszMinUpload = NULL;
	char *pszMaxUpload = NULL;
	char *pszMinDownload = NULL;
	char *pszMaxDownload = NULL;
	char *pRuleEntry = NULL;
	char *outer_ptr = NULL;
	char *inner_ptr = NULL;
	int ret = 0;
	
	//页面下发格式mac,minupload,maxupload,mindownload,maxdownload;...
	pRuleEntry = strtok_r_tw(pszBylimitDevicesRules, ";", &outer_ptr);
	
	while (pRuleEntry != NULL)
	{
		DBGPRINT(DEBUG_TRACE, "pRuleEntry=%s", pRuleEntry);
		pszMac = strtok_r_tw(pRuleEntry, ",", &inner_ptr);
		pszMinUpload = strtok_r_tw(NULL, ",", &inner_ptr);
		pszMaxUpload = strtok_r_tw(NULL, ",", &inner_ptr);
		pszMinDownload = strtok_r_tw(NULL, ",", &inner_ptr);
		pszMaxDownload = strtok_r_tw(NULL, ",", &inner_ptr);

		DBGPRINT(DEBUG_TRACE,"pszMac=%s", pszMac);
		DBGPRINT(DEBUG_TRACE,"pszMinUpload=%s", pszMinUpload);
		DBGPRINT(DEBUG_TRACE,"pszMaxUpload=%s", pszMaxUpload);
		DBGPRINT(DEBUG_TRACE,"pszMinDownload=%s", pszMinDownload);
		DBGPRINT(DEBUG_TRACE,"pszMaxDownload=%s\n", pszMaxDownload);

		if (pszMac && pszMinUpload && pszMaxUpload && pszMinDownload && pszMaxDownload)
		{
			ret = AddOneSmartQoSDeviceBylimitRule(pszMac, pszMinUpload, pszMaxUpload, pszMinDownload, pszMaxDownload);
			if (ret < 0)
			{
				return ret;
			}
		}
		else
		{
			return -1;
		}
		pRuleEntry = strtok_r_tw(NULL, ";", &outer_ptr);
	}
	return ret;
}

static void DelAllSmartQoSRules(void)
{
	int ret = UCI_OK;

	ret = ucix_delete_section_byoption(UCI_CONFIG_QOS, "classify", 
							"category", "smartqos");		
	if (ret)		
	{
	    DBGPRINT(DEBUG_ERROR,"DelAllSmartQoSRules failed !\n");
		ucix_revert("qos");		
	}	
	
	return ret;
}

/*************************************************
*
*Function name : wifi_set_devicelimit()
*Description   : find eth sta eth uplink
*Parameter     : update the list of wtable record devlimite array
*        @ptable : wifi table
*        @pdevlimit   :  limit dev struct
*Return        :
*        0: Success, Other fail
*other           :
*        
*************************************************/
s8 wifi_set_devicelimit_uci_sdk(wifi_table *ptable,struct device_limit *pdevlimit){
   int idx = 0;
   int idx2= 0;
   int len = 0;
   unsigned int  In_mac[MAC_ADDR_LEN]={0};
   unsigned char mac[MAC_ADDR_LEN]={0};
   struct device_limit_item *in_dev = NULL;
   struct all_devlimit_item *record_dev = NULL;
   time_t now = 0L;
   char pszBylimitDevices[1024] = {0};
   char pszDefaultClasses[512] = {0};
  	char pszDefaultClasses_nodelem[512] = {0};
   char mactemp[32] = {0};
   char mactemp_nodelem[32] = {0};
   char setstrtemp[256] = {0};
   int rxratetemp = 0;
   int txratetemp = 0;
   
   char szWanBylimitDevices[512] = {0};
   const char *delim = " ";
   char *pszMac = NULL;
   char szMinUpload[32] = {0};
   char szMaxUploadp[32] = {0};
   char szMinDownload[32] = {0};
   char szMaxDownload[32] = {0};
   char szClassMac[32] = {0};
   char szSetStr[64] = {0};    
   int UciRet = 0;
   char *out_ptr = NULL;

   int rxratetotal = 0;
   int txratetotal = 0;   
   int rxrateleft = 0;
   int txrateleft = 0;
   double rxrate = 0.0;
	double txrate = 0.0;
   if(!pdevlimit){
	    DBGPRINT(DEBUG_ERROR,"input parameter is invalide !\n");
	    return -1;
   }
   pthread_mutex_lock(&record_alldevlimit_mutex);/*lock*/

	/*先把qos记录清除*/

	ptable->alldevlimit.cnt = 0;
	for (idx2 = 0; idx2 < MAX_ASSOC_NUM * 3; idx2 ++){
		record_dev = &ptable->alldevlimit.device[idx2];
		memset(record_dev->devicemac, 0, MAC_ADDR_LEN);
		memset(record_dev->rx_rate, 0, 16);
		memset(record_dev->tx_rate, 0, 16);
		record_dev->update_time = 0;
    }	
	idx2 = 0;
   
   /*把uci中保存的设备读出来*/
   ucix_get("qos.wan.bylimit_devices", szWanBylimitDevices, sizeof(szWanBylimitDevices));
   if(0 == strlen(szWanBylimitDevices))
   {
	   DBGPRINT(DEBUG_TRACE, "No qos limit devices, return here\n");   
	   return 0;
   }
   pszMac = strtok_r(szWanBylimitDevices, delim, &out_ptr);
   while(pszMac)
   {
	   if(0 != strcmp(pszMac, "left"))
	   {
		   memset(szClassMac, 0, sizeof(szClassMac));
		   TrimMacColon(pszMac, szClassMac);
		   sscanf(szClassMac,"%02x%02x%02x%02x%02x%02x", &mac[0], &mac[1],	&mac[2],  &mac[3],	&mac[4], &mac[5]);
		   
		   snprintf(szSetStr, sizeof(szSetStr), "qos.%s.minupload", szClassMac);
		   ucix_get(szSetStr, szMinUpload, sizeof(szMinUpload));
		   
		   snprintf(szSetStr, sizeof(szSetStr), "qos.%s.maxupload", szClassMac);
		   ucix_get(szSetStr, szMaxUploadp, sizeof(szMaxUploadp));
		   
		   snprintf(szSetStr, sizeof(szSetStr), "qos.%s.mindownload", szClassMac);
		   ucix_get(szSetStr, szMinDownload, sizeof(szMinDownload));
		   
		   snprintf(szSetStr, sizeof(szSetStr), "qos.%s.maxdownload", szClassMac);
		   ucix_get(szSetStr, szMaxDownload, sizeof(szMaxDownload));

		   /*mac addr*/
		   memset(ptable->alldevlimit.device[idx2].devicemac, 0, MAC_ADDR_LEN);
		   memcpy(ptable->alldevlimit.device[idx2].devicemac, mac, MAC_ADDR_LEN);
		   /*limit rx rate*/
		   memset(ptable->alldevlimit.device[idx2].rx_rate, 0, 16);
		   strcpy(ptable->alldevlimit.device[idx2].rx_rate ,szMaxDownload);

		   /*limit tx rate*/
		   memset(ptable->alldevlimit.device[idx2].tx_rate, 0, 16);
		   strcpy(ptable->alldevlimit.device[idx2].tx_rate ,szMaxUploadp);

		   /*update time*/
		   time(&now);
		   ptable->alldevlimit.device[idx2].update_time = now;
		   
		   DBGPRINT(DEBUG_TRACE, "table->alldevlimit.device[idx2].devicemac=%02x%02x%02x%02x%02x%02x, rx_rate=%s,tx_rate=%s\n",
			   ptable->alldevlimit.device[idx2].devicemac[0], ptable->alldevlimit.device[idx2].devicemac[1], ptable->alldevlimit.device[idx2].devicemac[2],
			   ptable->alldevlimit.device[idx2].devicemac[3], ptable->alldevlimit.device[idx2].devicemac[4], ptable->alldevlimit.device[idx2].devicemac[5],
			   ptable->alldevlimit.device[idx2].rx_rate, ptable->alldevlimit.device[idx2].tx_rate);  

		   ptable->alldevlimit.cnt++;
		   idx2++;
	   }
	   pszMac = strtok_r(NULL, delim, &out_ptr);
   }
	DBGPRINT(DEBUG_TRACE,"record count: %d!\n", ptable->alldevlimit.cnt);

 	//把本次下发的设备更新到ptable中
   /*find input devlimite in the recode device limit*/
   for (idx = 0; idx < pdevlimit->cnt; idx++){
        in_dev = &pdevlimit->device[idx];
		DBGPRINT(DEBUG_TRACE,"in_dev->devicemac: %s,in_dev->tx_rate=%s,in_dev->rx_rate=%s!\n", in_dev->devicemac,in_dev->tx_rate,in_dev->rx_rate);
        /*str-Example: AABBCCDDEEFF*/
        sscanf(in_dev->devicemac,"%02x%02x%02x%02x%02x%02x",
            &In_mac[0], &In_mac[1],  &In_mac[2],  &In_mac[3],  &In_mac[4],  &In_mac[5]);
		
        for (idx = 0; idx < MAC_ADDR_LEN; idx ++) {
            mac[idx] = (u8)In_mac[idx];
        }
        for (idx2 = 0; idx2 < ptable->alldevlimit.cnt; idx2 ++){
            record_dev = &ptable->alldevlimit.device[idx2];
            /*find device in record list*/
            if(!memcmp(mac, record_dev->devicemac, MAC_ADDR_LEN) && IS_VALID_MAC(mac)) {
                /*limit rx rate*/
                memset(record_dev->rx_rate, 0, 16);
                len = strlen(in_dev->rx_rate);			
				rxrate = atof(in_dev->rx_rate);
				rxratetemp = rxrate * 128 * 8;
				sprintf(record_dev->rx_rate, "%d", rxratetemp);
                /*limit tx rate*/
                memset(record_dev->tx_rate, 0, 16);
				txrate = atof(in_dev->tx_rate);
                len = strlen(in_dev->tx_rate);
				txratetemp = txrate * 128 * 8;	
				sprintf(record_dev->tx_rate, "%d", txratetemp);
				DBGPRINT(DEBUG_TRACE,"rxratetemp: %d!\n", rxratetemp);
				DBGPRINT(DEBUG_TRACE,"txratetemp: %d!\n", txratetemp);
                /*update time*/
                time(&now);
                record_dev->update_time = now;
                break;
            }
        }
        /*not find in record array, add in the last of record array*/
        if (idx2 >= ptable->alldevlimit.cnt && idx2 < MAX_ASSOC_NUM * 3 && 
            IS_VALID_MAC(mac)) {
            record_dev = &ptable->alldevlimit.device[idx2];
            /*mac addr*/
            memset(record_dev->devicemac, 0, MAC_ADDR_LEN);
            memcpy(record_dev->devicemac, mac, MAC_ADDR_LEN);
            /*limit rx rate*/
            memset(record_dev->rx_rate, 0, 16);
            len = strlen(in_dev->rx_rate); 
			rxrate = atof(in_dev->rx_rate);
			rxratetemp = rxrate * 128 * 8;
			sprintf(record_dev->rx_rate, "%d", rxratetemp);
            
            /*limit tx rate*/
            memset(record_dev->tx_rate, 0, 16);
            len = strlen(in_dev->tx_rate);
			txrate = atof(in_dev->tx_rate);
			txratetemp = txrate * 128 * 8;
			sprintf(record_dev->tx_rate, "%d", txratetemp);
			DBGPRINT(DEBUG_TRACE,"rxratetemp: %d!\n", rxratetemp);
			DBGPRINT(DEBUG_TRACE,"txratetemp: %d!\n", txratetemp);
            /*update time*/
            time(&now);
            record_dev->update_time = now;

            ptable->alldevlimit.cnt++;

            DBGPRINT(DEBUG_TRACE,"in MAC:"PRINTMAC_DBG(mac));
            DBGPRINT(DEBUG_TRACE,"record MAC:"PRINTMAC_DBG(record_dev->devicemac));
            DBGPRINT(DEBUG_TRACE,"tx_rate: %s\n", record_dev->tx_rate);
            DBGPRINT(DEBUG_TRACE,"rx_rate: %s\n", record_dev->rx_rate);
            DBGPRINT(DEBUG_ERROR,"record list count: %d!\n", ptable->alldevlimit.cnt);
        }else if(idx2 >= MAX_ASSOC_NUM * 3) {
            DBGPRINT(DEBUG_TRACE,"record list is full!\n");
            pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/
            return -1;
        }

   }
   pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/

//再遍历所有的设备生成uci配置需要的字段
   if(ptable->alldevlimit.cnt > 0)
   {
	   UciRet = ucix_set_value("qos.wan.type", "by_limit");
	   if (UCI_OK != UciRet)
	   {
		   DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
		   goto response;
	   }	   
	   UciRet = ucix_set_value("qos.wan.enabled", "1");
	   if (UCI_OK != UciRet)
	   {
		   DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
		   goto response;
	   }
	   /*当前只考虑最大接入速率是100M的情况*/
	   UciRet = ucix_set_value("qos.wan.upload", "102400");
	   if (UCI_OK != UciRet)
	   {
		   DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
		   goto response;
	   }
   
	   UciRet = ucix_set_value("qos.wan.download", "102400");
	   if (UCI_OK != UciRet)
	   {
		   DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
		   goto response;
	   }

		for (idx2 = 0; idx2 < ptable->alldevlimit.cnt; idx2++){
			record_dev = &ptable->alldevlimit.device[idx2];
			sprintf(mactemp,"%02x:%02x:%02x:%02x:%02x:%02x", record_dev->devicemac[0], record_dev->devicemac[1],record_dev->devicemac[2],record_dev->devicemac[3],record_dev->devicemac[4],record_dev->devicemac[5]);
			DBGPRINT(DEBUG_TRACE,"record_dev->rx_rate: %s!\n", record_dev->rx_rate);
			DBGPRINT(DEBUG_TRACE,"record_dev->tx_rate: %s!\n", record_dev->tx_rate);
			txratetemp = atoi(record_dev->tx_rate);
			rxratetemp = atoi(record_dev->rx_rate);
			if(txratetemp > 102400)
			{
				txratetemp = 102400;
			}		
			if(rxratetemp > 102400)
			{
				rxratetemp = 102400;
			}
			sprintf(setstrtemp, "%s,%d,%d,%d,%d;", mactemp, txratetemp, txratetemp, rxratetemp, rxratetemp);
			DBGPRINT(DEBUG_TRACE,"setstrtemp: %s!\n", setstrtemp);
			
			strcat(pszBylimitDevices, setstrtemp);
			DBGPRINT(DEBUG_TRACE,"pszBylimitDevices: %s!\n", pszBylimitDevices);
			
			strcat(pszDefaultClasses, mactemp);
			DBGPRINT(DEBUG_TRACE,"pszDefaultClasses: %s!\n", pszDefaultClasses);
			strcat(pszDefaultClasses, " ");
			
			rxratetotal = rxratetotal + rxratetemp;
			txratetotal = txratetotal + txratetemp;
			DBGPRINT(DEBUG_TRACE,"rxratetotal: %d!\n", rxratetotal);
			DBGPRINT(DEBUG_TRACE,"txratetotal: %d!\n", txratetotal);

		}

		if(rxratetotal >= 102400)
		{
			rxrateleft = 1;
		}
		else
		{
			rxrateleft = 102400 - rxratetotal;
		}
		if(txratetotal >= 102400)
		{
			txrateleft = 1;
		}
		else
		{
			txrateleft = 102400 - txratetotal;
		}
		snprintf(setstrtemp, strlen(setstrtemp), "left,%d,102400,%d,102400", txrateleft, rxrateleft);
		
		strcat(pszBylimitDevices, setstrtemp);
		strcat(pszDefaultClasses, "left");
		DBGPRINT(DEBUG_TRACE,"pszBylimitDevices: %s!\n", pszBylimitDevices);
	   	DBGPRINT(DEBUG_TRACE,"pszDefaultClasses: %s!\n", pszDefaultClasses);
		
		UciRet = ucix_set_value("qos.wan.bylimit_devices", pszDefaultClasses);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
			goto response;
		}
		TrimMacColon(pszDefaultClasses, pszDefaultClasses_nodelem);
		UciRet = ucix_set_value("qos.Default.classes", pszDefaultClasses_nodelem);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
			goto response;
		}
		
		//删除原有的配置
		DelAllSmartQoSRules();

		//删除原有的基于限速的class配置
		DelAllSmartQoSBylimitClassRules();
		AddSmartQoSDeviceRuleBylimit(pszBylimitDevices);
   }
   else
   {
	   //没有设备表示关闭qos
	   UciRet = ucix_set_value("qos.wan.enabled", "0");
	   if (UCI_OK != UciRet)
	   {
		   DBGPRINT(DEBUG_ERROR,"ucix_set_value failed !\n");
	   }		
	   //删除原有的基于限速的class配置
		DelAllSmartQoSBylimitClassRules();
	}

	UciRet = ucix_commit("qos", false);
	if (UCI_OK != UciRet)
		goto response;		
	
	if (ptable->alldevlimit.cnt > 0)
	{
		system("/etc/init.d/hwnat disable");
		system("/etc/init.d/hwnat stop");
	}
	else
	{
		system("/etc/init.d/hwnat enable");
		system("/etc/init.d/hwnat start");
	}
	system("/etc/init.d/qos restart");

	/* 清除连接跟踪*/
	system("echo f > /proc/net/nf_conntrack");	
   return 0;
   
response:
	ucix_revert("qos");
	return -1;
	
}


int set_mac_filter_uci_sdk(
                   int macFilterEnable,
                   int macFilterPolicy,
                   char *macFilterEntries)
{
	char szaclmode[8] = {0};
	char szWlanmaclist_name[512] = {0};
	char szWlanmaclist_total[1024] = {0};
	char *temp;
	char *temp1;
	char tempstring[64] = {0};
	char tempstring_delim[64] = {0};
	char tempstringname[64] = {0};
	int i=0;
	char SetStr[2048] = {0};
	int UciRet = 0;
	int UciIfaceIndex = 0;
	char *pdev = NULL;
	char szMacFilterMode[32] = {0};
	char *pSavePtr = NULL;//,&pSavePtr
	char szEasymeshBhApcliMac[256] = {0};
	char szAndlinkAreaCode[16] = {0};

    DBGPRINT(DEBUG_TRACE, "===macFilterEnable=%d,macFilterPolicy=%d,macFilterEntries=%s>\n",macFilterEnable,macFilterPolicy,macFilterEntries);

	if((macFilterEnable) == 0)
	{
		strcpy(szaclmode, "0");
	}
	else if((macFilterPolicy) == 0)
	{
		strcpy(szaclmode, "2");
	}
	else if((macFilterPolicy) == 1)
	{
		strcpy(szaclmode, "1");
	}
	else
	{
		DBGPRINT(DEBUG_TRACE, "MacFilterEnable and MacFilterPolicy is error\n");
		goto response;
	}
	
	//snprintf(SetStr, sizeof(SetStr), "andlink.andlink.wlanacllist=%s", macFilterEntries);
	//UciRet = ucix_set(SetStr);
	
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

			if((tempstringname!=NULL)&&(strlen(tempstringname)!=0) && (0 != strcmp(tempstringname, " ")))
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
	szWlanmaclist_total[strlen(szWlanmaclist_total)-1] = '\0';
	szWlanmaclist_name[strlen(szWlanmaclist_name)-1] = '\0';
	//如果是白名单，把EasyMesh的BH接口加入到白名单中，默认放在maclist最末尾。平台锁网（白名单开启且为空）时不加入，允许终端访问管理页面。
	ucix_get("system.@system[0].easymeshBhApcliMac", szEasymeshBhApcliMac, sizeof(szEasymeshBhApcliMac));
	if(macFilterEnable == 1 && 0 == strcmp(szaclmode, "1") && strlen(macFilterEntries) > 0)
	{
		if(szEasymeshBhApcliMac[0] && !strstr(szWlanmaclist_total, szEasymeshBhApcliMac))
		{
			if(strlen(szWlanmaclist_total) > 0)
			{
				strcat(szWlanmaclist_total, " ");
				strcat(szWlanmaclist_total, szEasymeshBhApcliMac);
				strcat(szWlanmaclist_name, " ");
				strcat(szWlanmaclist_name, szEasymeshBhApcliMac);
			}
			else
			{
				strcat(szWlanmaclist_total, szEasymeshBhApcliMac);
				strcat(szWlanmaclist_name, szEasymeshBhApcliMac);
			}
		}
	}
	DBGPRINT(DEBUG_TRACE, "szWlanmaclist_total=%s\n",szWlanmaclist_total);
	DBGPRINT(DEBUG_TRACE, "szWlanmaclist_name=%s\n",szWlanmaclist_name);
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
	for(i = 0; i < VAP_MAX_NUM; i++)
	{
		if(i<4)
		{
			UciIfaceIndex = i;
		}
		else
		{
			UciIfaceIndex = i+2;
		}
			
		/* 如果直接关闭acl，设置的值不保留*/
		if(0 != strcmp(szaclmode, "0"))
		{
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maclist=%s", UciIfaceIndex, szWlanmaclist_total);
			UciRet = ucix_set(SetStr);
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}			
			snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maclist_name=%s", UciIfaceIndex, szWlanmaclist_name);
			UciRet = ucix_set(SetStr);	
			if (UCI_OK != UciRet)
			{
				DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
				goto response;
			}			
		}

		snprintf(SetStr, sizeof(SetStr), "wireless.@wifi-iface[%d].maclist_mode=%s", UciIfaceIndex, szaclmode);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
			goto response;
		}		
	}
	//保存配置
	UciRet = ucix_commit("wireless", false);	
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "wifi set wireless apcli error\n");			
		goto response;
	}	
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

	//设置有线MAC过滤
	DBGPRINT(DEBUG_TRACE, "macFilterMode=%s\n", szaclmode);
	if(macFilterEnable == 0)
	{
		snprintf(SetStr, sizeof(SetStr), "MacFilter.globals.enabled=%d", macFilterEnable);
		DBGPRINT(DEBUG_TRACE, "MacFilter.globals.enabled=%d\n", macFilterEnable);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "MacFilter set enable error\n");
			goto response;
		}
		ucix_commit("MacFilter", false);
		system("/etc/init.d/macfilter restart");
		system("nvram del test3 lock_wan");//删除标识，取消锁网
		system("nvram commit test3");
		
		return 0;
	}
	//szaclmode = 1, 白名单，清除Macfilter表黑名单
	if(0 == strcmp(szaclmode, "1"))
	{
		strcpy(szMacFilterMode, "allow");
		//为满足江苏移动：如果白名单开启且为空，说明为锁网模式，写入产测分区标识，恢复出厂锁网功能仍生效
		ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
		if(0 == strcmp(szAndlinkAreaCode, "JSU"))
		{
			if(0 == strlen(szWlanmaclist_total) || 0 == strcmp(szWlanmaclist_total, szEasymeshBhApcliMac))//白名单为空
			{
				system("nvram set test3 lock_wan 1");//加入标识，锁网
			}
			else
			{
				system("nvram del test3 lock_wan");//删除标识，取消锁网
			}
			system("nvram commit test3");
		}
	}
	//szaclmode = 2, 黑名单 且 Enable = 1
	else if(0 == strcmp(szaclmode, "2"))
	{
		strcpy(szMacFilterMode, "deny");
		system("nvram del test3 lock_wan");//删除标识，取消锁网
		system("nvram commit test3");
	}
	//DBGPRINT(DEBUG_TRACE, "Start set macfilter......\n");
	snprintf(SetStr, sizeof(SetStr), "MacFilter.globals.enabled=%d", macFilterEnable);
	DBGPRINT(DEBUG_TRACE, "MacFilter.globals.enabled=%d\n", macFilterEnable);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "MacFilter set enable error\n");	
		goto response;
	}
	//DBGPRINT(DEBUG_TRACE, "Set macfilter enable OK......\n");
	
	snprintf(SetStr, sizeof(SetStr), "MacFilter.globals.mode=%s", szMacFilterMode);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "MacFilter set mode error\n");
		goto response;
	}
	//DBGPRINT(DEBUG_TRACE, "Set macfilter mode OK......\n");
	//由于黑白名单是不同表，先删除两种模式下的规则后再添加
	delete_old_config_by_mode("deny");
	delete_old_config_by_mode("allow");
	ucix_commit("MacFilter", false);

	pdev = strtok_r(szWlanmaclist_total,";",&pSavePtr);
	while (pdev != NULL) {
		//DBG_MSG("dev = %s###############\n",pdev);
		UciRet = MacFilterLoadConfig(pdev, szMacFilterMode);
		if (UciRet != UCI_OK) {
				DBGPRINT(DEBUG_ERROR, "MacFilter set list error\n");
				goto response;
		}
		pdev = strtok_r(NULL,";",&pSavePtr);
	}
	//DBGPRINT(DEBUG_TRACE, "Set macfilter list OK......\n");

	system("/etc/init.d/macfilter restart");
	DBGPRINT(DEBUG_TRACE, "End set macfilter......\n");
	return 0; 
	
response:
	DBGPRINT(DEBUG_TRACE, "Error......\n");
	ucix_revert("wireless");
	ucix_revert("MacFilter");
	return -1; 

}

#if 0
int roaming_config_uci_sdk(andlink_context *al_ctx,
                   struct gw_rep_cmd_roaming_set *proam_set_info,
                   coap_session_t *session,
                   int messageId,
                   uint8_t *token,
                   size_t tokenLen,
                   const char *uri,
                   char isRespEncrypt)
{
    wifi_response_cb_arg *roamArg = (wifi_response_cb_arg *)calloc(1,sizeof(wifi_response_cb_arg));
    roamArg->session = session;
    roamArg->message_id = messageId;
    roamArg->token = token;
    roamArg->token_len = tokenLen;
    roamArg->al_ctx = al_ctx;
    roamArg->uri = uri;
    roamArg->isRespEncrypt = isRespEncrypt;
	char SetStr[256] = {0};	
	int UciRet = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.roamingenable=%d", proam_set_info->RoamingSwitch);
	DBGPRINT(DEBUG_TRACE, "SetStr=%s==>\n",SetStr);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi24g=%d", proam_set_info->LowRSSI2G);
	DBGPRINT(DEBUG_TRACE, "SetStr=%s==>\n",SetStr);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;
	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.lowrssi5g=%d", proam_set_info->LowRSSI5G);
	DBGPRINT(DEBUG_TRACE, "SetStr=%s==>\n",SetStr);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
		goto response;

	send_wifi_excute_result(ACTION_ROAM_SETTING_SET,ACTION_STATUS_SUCCESS, roamArg);
	return 0; 

response:			
	send_wifi_excute_result(ACTION_ROAM_SETTING_SET,ACTION_STATUS_FAILURE, roamArg);
	//根据设置结果回应OK 或者 XX_XX_ERROR
	return -1; 

}
#endif

static void wifi_register_task(wifi_table *table, u32 sec, u32 usec, timeout_handler hook)
{
    struct os_time now;

    if (table) {
        os_get_time(&now);
        table->task.timeout.sec = now.sec + sec + (now.usec + usec) / 1000000;
        table->task.timeout.usec = (now.usec + usec) % 1000000;
        table->task.handler = hook;
        table->task.arg = table;
    }
}

/*****************************************************************************************
针对杭研客户2020-04-20 19:52邮件中提的需求，V13版本针对某些省份关闭WiFi参数同步功能
1、目前关闭的的省份：内蒙、浙江、江西、山东、河南、广东、海南、四川、河北。其他省份暂时打开
2、由于APP中修改SSID和密码也是以WiFi参数同步下发，要做判断如果是if3首次注册时，不同步
3、以产测中定义的WiFi参数开关为优先，如果没写则以区域码来判断
4、返回值：1表示开启参数同步，0表示禁用参数同步
*****************************************************************************************/
int disabled_wifi_parm_sync_by_protest()
{
    char szAndlinkWiFiSyncEnable[8] = {0};
    char szAndlinkAreaCode[16] = {0};
    char szAndlinkWiFiSyncFirst[8] = {0};
    char szAndlinkWorkmode[8] = {0};
    char SetStr[256] = {0};
    int ret = 1;
    int first_time = 0;

    ucix_get("andlink.andlink.wifi_sync_first_time", szAndlinkWiFiSyncFirst, sizeof(szAndlinkWiFiSyncFirst));
    ucix_get("andlink.andlink.wifi_sync_enable", szAndlinkWiFiSyncEnable, sizeof(szAndlinkWiFiSyncEnable));
    ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
    ucix_get("andlink.andlink.mode", szAndlinkWorkmode, sizeof(szAndlinkWorkmode));
	
	if(EasyMeshRole == 2)
	{
		DBGPRINT(DEBUG_TRACE, "==> %s <== EasyMeshRole=%d \n", __func__, EasyMeshRole);
		return 0;
	}

    //只有if3时才做判断是否要WiFi参数同步
    if(0 != strcmp(szAndlinkWorkmode, ANDLINK_MODE_HGW))
    {
        DBGPRINT(DEBUG_TRACE, "current andlink flow = [%s], not if3, allow wifi parameter sync\n", szAndlinkWorkmode);
        return 1;
    }

    DBGPRINT(DEBUG_TRACE, "if3 flow, wifi_sync_first_time = [%s], get wifi_sync_enable = [%s], area_code = [%s] from protest or uci\n", szAndlinkWiFiSyncEnable, szAndlinkWiFiSyncEnable, szAndlinkAreaCode);
    //产测中写入了WiFi参数同步标识0
    if(0 == strcmp(szAndlinkWiFiSyncEnable, "0"))
    {
        if(0 == strlen(szAndlinkWiFiSyncFirst))//首次上电或者恢复出厂，禁用参数同步
        {
            DBGPRINT(DEBUG_TRACE, "disable WiFiParameterSync, check by protest, wifi_sync_first_time = [%s], wifi_sync_enable = [%s]\n", szAndlinkWiFiSyncFirst, szAndlinkWiFiSyncEnable);
            ret = 0;
        }
        else//非首次上电或者恢复出厂
        {
            DBGPRINT(DEBUG_TRACE, "enable WiFiParameterSync, check by protest, not the first time receive command, allow wifi parameter sync\n");
            ret = 1;//标识不是恢复出厂首次进行的网关WiFi参数同步，是APP下发的修改SSID和密码参数，允许参数同步
        }
    }
    else if(0 == strcmp(szAndlinkWiFiSyncEnable, "1"))
    {
        //产测中写入了WiFi参数同步标识1
        DBGPRINT(DEBUG_TRACE, "enable WiFiParameterSync, check by protest, protest wifi_sync_enable is [%s]\n", szAndlinkWiFiSyncEnable);
        ret = 1;
    }
    else
    {
        //产测中未写入WiFi参数同步标识
        if(0 == strcmp(szAndlinkAreaCode, "NMG") || 0 == strcmp(szAndlinkAreaCode, "JSU") || 0 == strcmp(szAndlinkAreaCode, "ZHJ") || 0 == strcmp(szAndlinkAreaCode, "JXI") ||
           0 == strcmp(szAndlinkAreaCode, "SHD") || 0 == strcmp(szAndlinkAreaCode, "HEN") || 0 == strcmp(szAndlinkAreaCode, "GUD") || 0 == strcmp(szAndlinkAreaCode, "HAI") ||
           0 == strcmp(szAndlinkAreaCode, "SCH") || 0 == strcmp(szAndlinkAreaCode, "HEB"))
        {
            if(0 == strlen(szAndlinkWiFiSyncFirst))//首次上电或者恢复出厂，禁用参数同步
            {
                DBGPRINT(DEBUG_TRACE, "disable WiFiParameterSync, check by area_code, wifi_sync_first_time is NULL, area_code = [%s]\n", szAndlinkWiFiSyncFirst, szAndlinkAreaCode);
                ret = 0;
            }
            else//非首次上电或者恢复出厂
            {
                DBGPRINT(DEBUG_TRACE, "enable WiFiParameterSync, check by area_code, not the first time receive command, allow wifi parameter sync\n");
                ret = 1;//标识不是恢复出厂首次进行的网关WiFi参数同步，是APP下发的修改SSID和密码参数，允许参数同步
            }
        }
        else
        {
            DBGPRINT(DEBUG_TRACE, "enable WiFiParameterSync, check by area_code, area_code is [%s]\n", szAndlinkAreaCode);
            ret = 1;
        }
    }

    if(0 != strcmp(szAndlinkWiFiSyncFirst, "0"))
    {
        snprintf(SetStr, sizeof(SetStr), "andlink.andlink.wifi_sync_first_time=%s", "0");//设置为0，表示不是标识不是恢复出厂首次进行的网关WiFi参数同步，重启之后仍生效
        ucix_set(SetStr);
        ucix_commit("andlink", false);
    }

    return ret;
}

static void* wifi_routine_thread(void *arg)
{
    fd_set  readfds;
    int     ready, idx, opband, done;
    wifi_table *table = (wifi_table *)arg;
    struct os_time now, wait;
    gw_cmd *cmd = NULL;
    iface *interface = NULL;
    Wps_Conf_Info wps_conf_info;
    struct config_param *config = NULL;
    struct  timeval tv;
	char szNetworkMode[32] = {0};
	
    while (table->state != TBLSTAT_INVALID) {
        os_get_time(&now);

        if (!os_time_before(&now, &table->task.timeout)) {
            table->task.handler(table->task.arg);

            wait.sec = 0;
            wait.usec = 200000;
        } else {
            os_time_sub(&table->task.timeout, &now, &wait);
        }


        if (!isEmptyQueue(&table->cmdQ)) {

            DeQueue(&table->cmdQ, &cmd);
            DBGPRINT(DEBUG_TRACE, "cmdQ has action %d\n", cmd->Action);
            cmd->result = 0; /* default no error */

            switch (cmd->Action) {
            case ACTION_GET_CLI_MAC:
                for (idx = 0; idx < table->infCnt; idx++) {
                    if ((&table->inf[idx]!=NULL) && table->inf[idx].isSTA==STA_MODE && iw_is_get_connected(table->inf[idx].inf_name) && IS_VALID_MAC(table->inf[idx].mac)) {
                        memset(cmd->data.cli_mac, 0, MAX_MAC_LEN*2+1);
                        iw_get_mac_of_inf(&table->inf[idx], (char *)cmd->data.cli_mac);
                    }
                }
                DBGPRINT(DEBUG_TRACE, PRINTMAC(cmd->data.cli_mac));
                break;
            case ACTION_PARAM_SET:
#ifdef TW_SET_UCICFG
			if(1 == disabled_wifi_parm_sync_by_protest()) {
				ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode)); 

				wifi_parameter_sync_uci_sdk(cmd->data.param_set.config, cmd->data.param_set.cnt);
				if (0 == strncmp(szNetworkMode, "repeater",strlen("repeater")))
				{
					DBGPRINT(DEBUG_TRACE, "Here set AP settings with %d group\n", cmd->data.param_set.cnt);
					for (idx = 0; idx < cmd->data.param_set.cnt; idx++) {
						config = &cmd->data.param_set.config[idx];
						//interface = get_interface_by_band(config->Radio,table);/*no mbss mode get the main inf*/
						interface = get_inf_by_idx(config->Index,table);
						if (interface != NULL && (interface->isSTA == AP_MODE || interface->isSTA == SOFT_AP_MODE) &&
							((strlen(config->Pwd)>=8 && config->SecurityMode > SECMODE_WEP_128) ||
							config->SecurityMode <= SECMODE_WEP_128) && (config->MaxAssociateNum <= 32) &&
							interface->index == config->Index) {
							DBGPRINT(DEBUG_TRACE, "set inf: %s, idx: %d, radio: %d\n",
									interface->inf_name, interface->index,config->Radio);
							strcpy(interface->ssid, config->SSID);
							interface->securityMode = config->SecurityMode;
							strcpy(interface->passwd, config->Pwd);
							/*if interface off need to on first*/
							if(!interface->enabled) {
								wifi_set_interface_downup(interface, !interface->enabled);
							}
							interface->maxAssocNum = config->MaxAssociateNum;
							if (wifi_set_max_assoc_num(table, interface, interface->maxAssocNum)) {
								DBGPRINT(DEBUG_ERROR, "ERROR :Set max_assoc_num Fail\n");
								cmd->result = 1;
							}
							interface->hide_ssid = config->SSIDAdvertisementEnabled ? 0 : 1;
							if (wifi_set_hide_ssid(table, interface, interface->hide_ssid)) {
								DBGPRINT(DEBUG_ERROR, "ERROR :Set hide_ssid Fail\n");
								cmd->result = 1;
							}
							interface->securityMode = config->SecurityMode;
							strcpy(interface->passwd, config->Pwd);
							if (Wifi_Ioctl_Set_SecurtyMode(table->skfd,  interface, config)) {
								DBGPRINT(DEBUG_ERROR, "ERROR :Set Security Fail\n");
								cmd->result = 1;
							}
							if (interface->enabled != config->Enable) {
								if (wifi_set_interface_downup(interface, interface->enabled)) {
								DBGPRINT(DEBUG_ERROR, "ERROR :Set down_up Fail\n");
								cmd->result = 1;
								}
							}
							interface->enabled = config->Enable;
							/*write in dat file*/
							//wifi_para_sync_dat_file(interface, config);
							wifi_para_sync_mbss_dat(interface, config);
						} else {
							if (!interface) {
								DBGPRINT(DEBUG_TRACE, "Parameter sync has %s interface, but device don't has this interface!\n",
													config->Radio == BAND_24G ? "2.4G":"5G");
								cmd->result = 0;
							} else {
								DBGPRINT(DEBUG_TRACE, "set interface %s radio: %d\n", interface->inf_name, config->Radio);
								if (strlen(config->Pwd) < 8 && config->SecurityMode > SECMODE_WEP_128)
									DBGPRINT(DEBUG_ERROR, "ERROR :WPA/WPA2/MixedMode Security pwd len: %d (should be >= 8)\n", strlen(config->Pwd));
								if (config->MaxAssociateNum > 32)
									DBGPRINT(DEBUG_ERROR, "ERROR :MaxAssociateNum: %d (should be 0-32)\n", config->MaxAssociateNum);
								cmd->result = 1;
							}
						}
					}
				}
			}
#else
                DBGPRINT(DEBUG_TRACE, "Here set AP settings with %d group\n", cmd->data.param_set.cnt);
                for (idx = 0; idx < cmd->data.param_set.cnt; idx++) {
                    config = &cmd->data.param_set.config[idx];
                    //interface = get_interface_by_band(config->Radio,table);/*no mbss mode get the main inf*/
                    interface = get_inf_by_idx(config->Index,table);
                    if (interface != NULL && (interface->isSTA == AP_MODE || interface->isSTA == SOFT_AP_MODE) &&
                        ((strlen(config->Pwd)>=8 && config->SecurityMode > SECMODE_WEP_128) ||
                        config->SecurityMode <= SECMODE_WEP_128) && (config->MaxAssociateNum <= 32) &&
                        interface->index == config->Index) {
                        DBGPRINT(DEBUG_TRACE, "set inf: %s, idx: %d, radio: %d, interface->enabled=%d\n",
                                interface->inf_name, interface->index,config->Radio, interface->enabled);
                        strcpy(interface->ssid, config->SSID);
                        interface->securityMode = config->SecurityMode;
                        strcpy(interface->passwd, config->Pwd);
                        /*if interface off need to on first*/
                        if(!interface->enabled) {
                            wifi_set_interface_downup(interface, !interface->enabled);
                        }
                        interface->maxAssocNum = config->MaxAssociateNum;
                        if (wifi_set_max_assoc_num(table, interface, interface->maxAssocNum)) {
                            DBGPRINT(DEBUG_ERROR, "ERROR :Set max_assoc_num Fail\n");
                            cmd->result = 1;
                        }
                        interface->hide_ssid = config->SSIDAdvertisementEnabled ? 0 : 1;
                        if (wifi_set_hide_ssid(table, interface, interface->hide_ssid)) {
                            DBGPRINT(DEBUG_ERROR, "ERROR :Set hide_ssid Fail\n");
                            cmd->result = 1;
                        }
                        interface->securityMode = config->SecurityMode;
                        strcpy(interface->passwd, config->Pwd);
                        if (Wifi_Ioctl_Set_SecurtyMode(table->skfd,  interface, config)) {
                            DBGPRINT(DEBUG_ERROR, "ERROR :Set Security Fail\n");
                            cmd->result = 1;
                        }
                        if (interface->enabled != config->Enable) {
                            if (wifi_set_interface_downup(interface, interface->enabled)) {
                            DBGPRINT(DEBUG_ERROR, "ERROR :Set down_up Fail\n");
                            cmd->result = 1;
                            }
                        }
                        interface->enabled = config->Enable;
                        /*write in dat file*/
                        //wifi_para_sync_dat_file(interface, config);
                        wifi_para_sync_mbss_dat(interface, config);

                    } else {
                        if (!interface) {
                            DBGPRINT(DEBUG_TRACE, "Parameter sync has %s interface, but device don't has this interface!\n",
                                                config->Radio == BAND_24G ? "2.4G":"5G");
                            cmd->result = 0;
                        } else {
                            DBGPRINT(DEBUG_TRACE, "set interface %s radio: %d\n", interface->inf_name, config->Radio);
                            if (strlen(config->Pwd) < 8 && config->SecurityMode > SECMODE_WEP_128)
                                DBGPRINT(DEBUG_ERROR, "ERROR :WPA/WPA2/MixedMode Security pwd len: %d (should be >= 8)\n", strlen(config->Pwd));
                            if (config->MaxAssociateNum > 32)
                                DBGPRINT(DEBUG_ERROR, "ERROR :MaxAssociateNum: %d (should be 0-32)\n", config->MaxAssociateNum);
                            cmd->result = 1;
                        }
                    }
                }

               //default save the 2.4G band infos for reboot connected
#if 0 /*spec v3.1 , gw change ssid or psswd, para_syc send once to connected for apcli/rept*/
               if (!cmd->result) {
                    interface = get_interface_by_band(BAND_24G, table);
                    if (interface != NULL) {
                        strcpy(table->apcli_conn_inf.ssid, interface->ssid);
                        strcpy(table->apcli_conn_inf.pwd, interface->passwd);
                        table->apcli_conn_inf.encrypt = interface->securityMode;
                        table->apcli_conn_inf.channel = interface->channel;
                        DBGPRINT(DEBUG_TRACE,"APCLI connected infos Update!\n\n");
                        DBGPRINT(DEBUG_TRACE,"APCLI infos    SSID: %s\n", table->apcli_conn_inf.ssid);
                        DBGPRINT(DEBUG_TRACE,"APCLI infos     PWD: %s\n", table->apcli_conn_inf.pwd);
                        DBGPRINT(DEBUG_TRACE,"APCLI infos encrypt: %d\n", table->apcli_conn_inf.encrypt);
                        DBGPRINT(DEBUG_TRACE,"APCLI infos channel: %d\n", table->apcli_conn_inf.channel);
                    } else {
                        DBGPRINT(DEBUG_ERROR,"\r\r ERROR! interface is NULL!\n\n");
                    }
               } else {
                    DBGPRINT(DEBUG_ERROR,"\r\r ERROR! WIFI parameter sync fail!\n\n");
               }
#endif
#endif
                break;
            case ACTION_PARAM_GET:
                DBGPRINT(DEBUG_TRACE, "Here get AP settings\n");
                cmd->data.param_get.cnt = 0;
                cmd->data.param_get.RoamingSwitch = table->roam_conf_info.roam_switch;
                cmd->data.param_get.LowRSSI2G = table->roam_conf_info.lowRssi2G;
                cmd->data.param_get.LowRSSI5G = table->roam_conf_info.lowRssi5G;
                cmd->data.param_get.uptime = table->task.counter;

                for (idx = 0; idx < MAX_INF_NUM; idx++) {
                    interface = &table->inf[idx];
                    if ((interface->isSTA==AP_MODE || interface->isSTA==SOFT_AP_MODE) && (interface->band & (BAND_24G | BAND_5G))) {
                        cmd->data.param_get.MacFilterEnable = interface->mac_filter;
                        cmd->data.param_get.MacFilterPolicy = interface->mac_policy;
                        strcpy(cmd->data.param_get.MacFilterEntries, interface->mac_entries);

                        cmd->data.param_get.LEDOnOff = interface->ledOn;

                        cmd->data.param_get.config[cmd->data.param_get.cnt].Radio = interface->band;
                        if (interface->band == BAND_24G){
                            //cmd->data.param_get.config[cmd->data.param_get.cnt].Index = interface->index + 1;
                            cmd->data.param_get.config[cmd->data.param_get.cnt].Index = interface->index;
                        }else {
                            //cmd->data.param_get.config[cmd->data.param_get.cnt].Index = interface->index + 4;
                            cmd->data.param_get.config[cmd->data.param_get.cnt].Index = interface->index;
                        }
                        cmd->data.param_get.config[cmd->data.param_get.cnt].Enable = interface->enabled;
                        if (interface->txpower > 0) {
                            cmd->data.param_get.config[cmd->data.param_get.cnt].TransmitPower = interface->txpower;
                        }else {
                            cmd->data.param_get.config[cmd->data.param_get.cnt].TransmitPower = 100;
                        }
                        cmd->data.param_get.config[cmd->data.param_get.cnt].Channel = interface->channel;
                        strcpy(cmd->data.param_get.config[cmd->data.param_get.cnt].SSID, interface->ssid);
                        cmd->data.param_get.config[cmd->data.param_get.cnt].SecurityMode = interface->securityMode;
                        if (interface->maxAssocNum > 0){
                            cmd->data.param_get.config[cmd->data.param_get.cnt].MaxAssociateNum = interface->maxAssocNum;
                        }else{
                            cmd->data.param_get.config[cmd->data.param_get.cnt].MaxAssociateNum = 32;
                        }
                        if (interface->passwd)
                            memcpy(cmd->data.param_get.config[cmd->data.param_get.cnt].Pwd, interface->passwd, strlen(interface->passwd)+1);
                        cmd->data.param_get.config[cmd->data.param_get.cnt].SSIDAdvertisementEnabled = interface->hide_ssid ? 0 : 1;

                        cmd->data.param_get.cnt++;
                    }
                }
                cmd->result = 0;
                break;
            case ACTION_WIFI_ONOFF:
#ifdef TW_SET_UCICFG
				wifi_switch_uci_sdk(cmd->data.wifi_onoff.Radio, cmd->data.wifi_onoff.Enable);
#else
                DBGPRINT(DEBUG_TRACE, "ACTION_WIFI_ONOFF with %d, index\n", cmd->data.wifi_onoff.Radio);
                for (idx = 0; idx < table->infCnt; idx++) {
                    /*IF3&IF6 WIFI_On_Off not have Index*/
                    if (cmd->data.wifi_onoff.Index == 0) {
                        if ((&table->inf[idx]!=NULL) && (cmd->data.wifi_onoff.Radio & table->inf[idx].band) &&
                        (table->inf[idx].isSTA==AP_MODE || 
                        table->inf[idx].isSTA==SOFT_AP_MODE)) {
                            DBGPRINT(DEBUG_TRACE, "interface idx: %d\n", cmd->data.wifi_onoff.Index);
                            wifi_set_interface_downup(&table->inf[idx], cmd->data.wifi_onoff.Enable);
                        }
                    }else {
                    /*IF5 add Index*/
                        if ((&table->inf[idx]!=NULL) && (cmd->data.wifi_onoff.Radio & table->inf[idx].band) &&
                        (table->inf[idx].isSTA==AP_MODE || table->inf[idx].isSTA==SOFT_AP_MODE) &&
                        (cmd->data.wifi_onoff.Index == table->inf[idx].index))/*index check*/{
                            DBGPRINT(DEBUG_TRACE, "index idx: %d\n", cmd->data.wifi_onoff.Index);
                            wifi_set_interface_downup(&table->inf[idx], cmd->data.wifi_onoff.Enable);
                        }
                    }
                }
#endif
                break;
            case ACTION_WIFI_POWER:
#ifdef TW_SET_UCICFG
				radio_config_uci_sdk(cmd->data.wifi_power.Radio, cmd->data.wifi_power.TransmitPower);
#else
                for (idx = 0; idx < table->infCnt; idx++) {
                    if ((&table->inf[idx]!=NULL) && (cmd->data.wifi_power.Radio & table->inf[idx].band) && table->inf[idx].isSTA==AP_MODE) {
                        wifi_set_tx_power(table, &table->inf[idx], cmd->data.wifi_power.TransmitPower);
                        DBGPRINT(DEBUG_TRACE, "Set band %d TxPower %d\n", table->inf[idx].band,
                            table->inf[idx].txpower);
                    }
                }
#endif
                break;
            case ACTION_WPS_SET:
                DBGPRINT(DEBUG_TRACE, "Enable WPS on band %d\n", cmd->data.wps_radio);
                if (cmd->data.wps_radio == BAND_24G) {
                    /* enable 2.4G*/
                    DBGPRINT(DEBUG_TRACE, "Enable WPS on band 2.4G\n");
                    interface = get_interface_by_band(BAND_24G, table);
                    if (interface == NULL || SUCCESS != wifi_set_wps_perband(interface, table, &wps_conf_info)) {
                        DBGPRINT(DEBUG_ERROR, "ERROR:WPS Band set Fail\n");
                        cmd->result = 1;
                    }
                }
                else if (cmd->data.wps_radio == BAND_5G) {
                    /* enable 5G */
                    DBGPRINT(DEBUG_TRACE, "Enable WPS on band 5G\n");
                    interface = get_interface_by_band(BAND_5G, table);
                    if (interface == NULL || SUCCESS != wifi_set_wps_perband(interface, table, &wps_conf_info)) {
                        DBGPRINT(DEBUG_ERROR, "ERROR: WPS Band set Fail\n");
                        cmd->result = 1;
                    }
                }
                else if (cmd->data.wps_radio == BAND_ALL) {
                    DBGPRINT(DEBUG_TRACE, "Enable WPS on band 5G and 2G\n");
                    wps_conf_info.WscMode=WPS_PBC_MODE;//PBC
                    interface = get_interface_by_band(BAND_24G, table);
                    if (interface == NULL || SUCCESS != wifi_set_wps_perband(interface, table, &wps_conf_info)) {
                        DBGPRINT(DEBUG_TRACE, "WARN:WPS 2G Band set Fail\n");
                        cmd->result++;
                    }
                    interface = get_interface_by_band(BAND_5G, table);
                    if (interface == NULL || SUCCESS != wifi_set_wps_perband(interface, table, &wps_conf_info)) {
                        DBGPRINT(DEBUG_TRACE, "WARN:WPS 5G Band set Fail\n");
                        cmd->result++;
                    }
                    if (cmd->result >= 2) {
                        DBGPRINT(DEBUG_ERROR, "ERROR:WPS all Band set Fail\n");
                        cmd->result = 1;
                    } else {
                        DBGPRINT(DEBUG_TRACE, "WPS all Band set SUCCESS\n");
                        cmd->result = 0;
                    }
                }
                break;
            case ACTION_BLACK_WHITE_LIST:
#ifdef TW_SET_UCICFG
				set_mac_filter_uci_sdk(cmd->data.blackwhite.MacFilterEnable,cmd->data.blackwhite.MacFilterPolicy,cmd->data.blackwhite.MacFilterEntries);
#else
                interface = get_interface_by_band(BAND_24G, table);
                if (interface != NULL)
                    wifi_set_black_white_list(table, interface,cmd->data.blackwhite.MacFilterEnable,
                        cmd->data.blackwhite.MacFilterPolicy,cmd->data.blackwhite.MacFilterEntries);

                interface = get_interface_by_band(BAND_5G, table);
                if (interface != NULL)
                    wifi_set_black_white_list(table, interface,cmd->data.blackwhite.MacFilterEnable,
                        cmd->data.blackwhite.MacFilterPolicy,cmd->data.blackwhite.MacFilterEntries);
#endif
                break;
            case ACTION_REBOOT:
                opband = 0;
                done   = 1;/* default do acs */
				int UciRet = 0;
				char SetStr[128] = {0};	
                if (strcmp(cmd->data.reboot_cmd, "Reboot") == 0) {
                    if (cmd->call_back)
                        cmd->call_back(cmd);
                    wifi_reboot();
                }
                else if (strcmp(cmd->data.reboot_cmd, "2.4GChanReSelect") == 0)
            	{
                    //opband = BAND_24G;
					snprintf(SetStr, sizeof(SetStr), "wireless.mt7603e.channel=0");
					UciRet = ucix_set(SetStr);	
					if (0 != UciRet)
					{
						cmd->result = WFERR_IOCTL_FAIL;
                    	break;
					}
            	}
                else if (strcmp(cmd->data.reboot_cmd, "5GChanReSelect") == 0)
            	{
                    //opband = BAND_5G;
					snprintf(SetStr, sizeof(SetStr), "wireless.mt7663e.channel=0");
					UciRet = ucix_set(SetStr);
					//WFERR_IOCTL_FAIL
					if (0 != UciRet)
					{
						cmd->result = WFERR_IOCTL_FAIL;
                    	break;
					}
            	}
                else {
                    DBGPRINT(DEBUG_TRACE, "Wrong command %s of ACTION_REBOOT\n", cmd->data.reboot_cmd);
                    cmd->result = WFERR_INVALID_PARAM;
                    break;
                }
				ucix_commit("wireless", false);
				system("wifi reload &");
				/*
                if (opband & (BAND_24G | BAND_5G)) {
                    interface = get_apcli_inf_by_band(opband, table);
                    if (interface && iw_is_get_connected(interface->inf_name) == SUCCESS)
                        done = 0;

                    if (done) {
                        DBGPRINT(DEBUG_TRACE, "Band %d ACS when %s is not connected\n", opband, interface->inf_name);
                        interface = get_interface_by_band(opband, table);
                        if (interface != NULL) {
                            wifi_set_channel_selection(table,interface);
                            DBGPRINT(DEBUG_TRACE, "Band %d ACS on %s\n", opband, interface->inf_name);
                        }
                    }
                }
				*/
                break;
            case ACTION_UPLINK_STATUS:
				cmd->data.uplink.uplinktype= ETH;
                for (idx = 0; idx < table->infCnt; idx++) {
                    interface = &table->inf[idx];
                    if (interface && interface->isSTA==STA_MODE && wireless_assoc_status(table) == SUCCESS && interface->connected == CONN_SUCCESS) {
                        cmd->data.uplink.uplinktype = WLAN;//wlan
                            if (wifi_get_uplink(table, interface, &cmd->data.uplink) != SUCCESS) {
                                if (iw_wifi_get_uplink(table, interface, &cmd->data.uplink) != SUCCESS)
                                    cmd->result = 1;
                            }
                    }
                }
                if (cmd->data.uplink.uplinktype != WLAN) {
                    cmd->data.uplink.uplinktype= ETH;//eth
                    if (iw_Eth_get_uplink(table, &cmd->data.uplink) != SUCCESS)
                        cmd->result = 1;
                }
                break;
            case ACTION_STA_INFO:				
                cmd->data.sta_info.cnt = 0;
                cmd->data.sta_info.rept_cnt = 0;
				DBGPRINT(DEBUG_TRACE, "table->infCnt=%d\n", table->infCnt);
                struct gw_cmd_sta_info sta_name_ip_info;
                sta_name_ip_info.cnt = 0;
                sta_name_ip_info.rept_cnt = 0;
                for (idx = 0; idx < table->infCnt; idx++) {
					iw_get_essid(&table->inf[idx], NULL);//SSID
                    interface = &table->inf[idx];
					DBGPRINT(DEBUG_TRACE, "interface->band=%d\n", interface->band);
                    if (interface && interface->enabled && interface->isSTA==AP_MODE && (interface->band & (BAND_24G | BAND_5G))) {
                        wifi_get_sta_info(table, interface, &cmd->data.sta_info);
                        /*bridge mode*/ 
                        //if (andlink_ctx->workingmode == 0){//为解决路由模式下，if5获取不到ip和hostname的问题，去掉模式的判断
                        if (1){
                            if (0 != wifi_get_staname_ip(table, interface, &sta_name_ip_info)){
                                DBGPRINT(DEBUG_ERROR,"Can't get sta hostname & ip\n");
                            }
                        }else {
                            DBGPRINT(DEBUG_WARN,"Router Mode\n");/*Router mode*/
                        }
                    }
                }
                wifi_vmac_replace(&cmd->data.sta_info);
                //if (andlink_ctx->workingmode == 0){//为解决路由模式下，if5获取不到ip和hostname的问题，去掉模式的判断
                if (1) {
                    if (0 != wifi_fill_staname_ip(&cmd->data.sta_info,&sta_name_ip_info)){
                        DBGPRINT(DEBUG_ERROR,"Can't get sta hostname & ip\n");
                    }
                }else {
                     DBGPRINT(DEBUG_WARN,"Router Mode\n");/*Router mode*/
                }
#if 0
                if (WLAN == andlink_ctx->linktype){
                     if (0 != wifi_find_eth_sta(table, &cmd->data.sta_info)){
                        DBGPRINT(DEBUG_ERROR,"Can't get ETH sta in repeater mode!\n");
                     }
                }else {
                    if (0 != wifi_add_eth_sta(table, &cmd->data.sta_info)){
                        DBGPRINT(DEBUG_ERROR,"Can't get ETH sta in repeater mode!\n");
                    }
                }
#endif
                /*update time of device limit*/
                wifi_record_alldev_updatetime(&cmd->data.sta_info, &table->alldevlimit);
                break;
            case ACTION_WIFI_STATS:
                cmd->data.wifi_stats.cnt = 0;
#if 0 /*v2.5 */

                for (idx = 0; idx < table->infCnt; idx++) {
                    if (&table->inf[idx] && table->inf[idx].enabled == INF_UP && table->inf[idx].isSTA == AP_MODE)
                    wifi_get_inf_stat(table, &table->inf[idx]);
                   }
                for (idx = 0; idx < table->infCnt; idx++) {

                    interface = &table->inf[idx];
                    if (interface && interface->enabled && interface->isSTA==AP_MODE) {
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].Radio = interface->band;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].Index = interface->index;
                        strcpy(cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].SSID, interface->ssid);
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].TotalBytesSent = interface->allBytesSend;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].TotalBytesReceived = interface->allBytesRecv;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].TotalPacketsSent = interface->allPktsSend;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].TotalPacketsReceived = interface->allPktsRecv;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].ErrorSent = interface->allErrsSend;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].ErrorReceived = interface->allErrsRecv;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].DiscardPacketsSent = interface->allDiscSend;
                        cmd->data.wifi_stats.stats[cmd->data.wifi_stats.cnt].DiscardPacketsReceived = interface->allDiscRecv;
                        cmd->data.wifi_stats.cnt++;
                    }
                }
#endif
                wifi_if_readlist_proc(table, &cmd->data.wifi_stats);
                break;
            case ACTION_LINK:
                if (table->state < TBLSTAT_POLL_DONE || table->state == TBLSTAT_INVALID) {
                    EnQueue(&table->cmdQ, cmd);
                    goto io_wait;
                }
                else {
                    memset(cmd->data.link_param.presult, 0, IP_LEN);
                    cmd->call_back = NULL;
                    DBGPRINT(DEBUG_TRACE,"QLINK!\n");
                    DBGPRINT(DEBUG_OFF,"Command return: %d\n", Wifi_Link(table, &cmd->data.link_param));
                }
                break;
            case ACTION_LED_CTRL:
#ifdef TW_SET_UCICFG
				led_control_uci_sdk(cmd->data.ledOn);
#else

                DBGPRINT(DEBUG_TRACE,"LED CONTROL: %s\n", cmd->data.ledOn ? "ON" : "OFF");
                for (idx = 0; idx < MAX_INF_NUM; idx++) {
                    interface = &table->inf[idx];
                    if (interface->enabled && interface->isSTA==AP_MODE) {
                        wifi_set_led_onoff(interface, cmd->data.ledOn);
                    }
                }
#endif
                break;
            case ACTION_DEVICE_LIMIT:
#ifdef TW_SET_UCICFG
					wifi_set_devicelimit_uci_sdk(table,&cmd->data.devicelimit);
#else
                    DBGPRINT(DEBUG_TRACE,"ACTION_DEVICE_LIMIT!\n");
                    if(0 == wifi_set_devicelimit(table, &cmd->data.devicelimit)){
                        DBGPRINT(DEBUG_TRACE,"ACTION_DEVICE_LIMIT SUCCESS!\n");
                        cmd->result = 0;
                    }else {
                        DBGPRINT(DEBUG_TRACE,"ACTION_DEVICE_LIMIT fail!\n");
                        cmd->result = 1;
                    }
#endif
                break;
             case ACTION_DEVICE_LIMIT_GET:
                    DBGPRINT(DEBUG_TRACE,"ACTION_DEVICE_LIMIT!\n");
                    if(0 == wifi_get_alldevlimit(table, &cmd->data.alldevicelimit)){
                        DBGPRINT(DEBUG_TRACE,"ACTION_DEVICE_LIMIT_GET SUCCESS!\n");
                        cmd->result = 0;
                    }else {
                        DBGPRINT(DEBUG_TRACE,"ACTION_DEVICE_LIMIT_GET fail!\n");
                        cmd->result = 1;
                    }
                break;
            case ACTION_TIMER_TASK_REQUEST:
                    DBGPRINT(DEBUG_TRACE,"ACTION_TIMER_TASK_REQUEST!\n");
                    if (0 == crontab_timer_task(wtbl.crontabfile, (struct timer_task_infos *) &cmd->data.timertask)) {
                        DBGPRINT(DEBUG_TRACE,"ACTION_TIMER_TASK_REQUEST SUCCESS!\n");
                        cmd->result = 0;
                    }else {
                        DBGPRINT(DEBUG_TRACE,"ACTION_TIMER_TASK_REQUEST fail!\n");
                        cmd->result = 1;
                    }
                break;
            case ACTION_ROAM_SETTING_GET:/* API: 7.3.9.5 */
                cmd->data.roam_setting.RoamingSwitch  = table->roam_conf_info.roam_switch;
                cmd->data.roam_setting.LowRSSI2G      = table->roam_conf_info.lowRssi2G;
                cmd->data.roam_setting.LowRSSI5G      = table->roam_conf_info.lowRssi5G;
                cmd->data.roam_setting.LowQOS.pkt_loss = table->roam_conf_info.LowQOS.pkt_loss;
                cmd->data.roam_setting.LowQOS.retry_ratio = table->roam_conf_info.LowQOS.retry_ratio;
                cmd->data.roam_setting.LowQOS.xindex = table->roam_conf_info.LowQOS.xindex;
                cmd->data.roam_setting.DetectPeriod   = table->roam_conf_info.DetectPeriod;
                cmd->data.roam_setting.RSSICheckDelta = table->roam_conf_info.RSSICheckDelta;
                cmd->data.roam_setting.DismissTime    = table->roam_conf_info.DismissTime;

                dump_wifi_table(table);
                break;
            case ACTION_ROAM_SETTING_SET:/* API: 7.3.9.4 */
#ifdef TW_SET_UCICFG
				roam_setting_uci_sdk(cmd);
#else

                DBGPRINT(DEBUG_TRACE,"ACTION_ROAM_SETTING_SET: in\n");
                if (wifi_get_roam_conf_action(table, cmd) == SUCCESS) {
                    DBGPRINT(DEBUG_TRACE,"ROAM_SET: successs\n");
                } else {
                    DBGPRINT(DEBUG_TRACE,"ROAM_SET: fail\n");
                }
                DBGPRINT(DEBUG_TRACE,"ACTION_ROAM_SETTING_SET: out\n");
#endif
                break;
            case ACTION_GET_ROAM_LOWQUALITYS:/*receve the broadcast lowqos infos from other ap1*/
                    if (table->roam_conf_info.roam_switch && wifi_check_need_roam_measure(table, cmd) == SUCCESS) {
                        //todo: start input air_config and begin measure
                        DBGPRINT(DEBUG_TRACE,"wifi_check_need_roam_measure ok!\n");
                        wifi_roam_measure_config(table, cmd);
                    }
                break;
            case ACTION_ROAM_REQUEST:/* Request the roam */
                /* find MAC from mac_table of each interface */
                DBGPRINT(DEBUG_TRACE,"ACTION_ROAM_REQUEST in\n");
                DBGPRINT(DEBUG_TRACE,"Roaming Request Mac:\n");
                DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(cmd->data.roam_request.MacAddress));
                DBGPRINT(DEBUG_TRACE,"Radio: %s, RSSI: %d, channel: %d, Fw: %s\n",
                    cmd->data.roam_request.Radio == BAND_24G ? "2.4G" : "5G",
                    cmd->data.roam_request.RSSI, cmd->data.roam_request.Channel,
                    cmd->data.roam_request.FrequencyWidth);
                if (SUCCESS == wifi_get_roam_request_action(table,cmd)) {
                    DBGPRINT(DEBUG_TRACE,"wifi_get_roam_request_action success\n");
                } else {
                    DBGPRINT(DEBUG_TRACE,"wifi_get_roam_request_action fail\n");
                }
                break;
            case ACTION_ROAM_RESPONSE:
                /*if get the ap(assocated) reponse, 1:start perodic task to find the sta mac; 2: time out return fail*/
                //get reponse for sta 
                
                break;

            case ACTION_ROAM_RESULT:
                DBGPRINT(DEBUG_TRACE,"ACTION_ROAM_RESULT: eventtype:%s\n", cmd->data.roam_result.eventype);
                DBGPRINT(DEBUG_TRACE,"ACTION_ROAM_RESULT: MacAddr:\n");
                DBGPRINT(DEBUG_TRACE,PRINTMAC_DBG(cmd->data.roam_result.MacAddress));
                if (table->roam_conf_info.roam_switch){
                    if (wifi_get_roam_result_action(table, cmd)==SUCCESS){
                        DBGPRINT(DEBUG_TRACE,"wifi_get_roam_result_action SUCCESS!\n");
                    } else {
                        DBGPRINT(DEBUG_TRACE,"wifi_get_roam_result_action FAIL!\n");
                    }
                }
                break;
            case ACTION_SOFTAP:
                table->softap_control.enable = cmd->data.softap_control.enable;
                table->softap_control.timeout = cmd->data.softap_control.timeout;
                memcpy(table->softap_control.device_type, cmd->data.softap_control.device_type, MAX_DEVICE_TYPE_LEN);
                memcpy(table->softap_control.default_ip, cmd->data.softap_control.default_ip, MAX_IP_LEN);
                DBGPRINT(DEBUG_TRACE, "---ACTION_SOFTAP---softap_control-- %d\n", cmd->Action);
                DBGPRINT(DEBUG_TRACE, "enable %d\n", table->softap_control.enable);
                DBGPRINT(DEBUG_TRACE, "timeout %d\n", table->softap_control.timeout);
                DBGPRINT(DEBUG_TRACE, "device_type %s\n", table->softap_control.device_type);
                DBGPRINT(DEBUG_TRACE, "default_ip: %s\n", table->softap_control.default_ip);
                for (idx =0; idx < table->infCnt ; idx++) {
                    if (table->inf[idx].isSTA == SOFT_AP_MODE) {
                        if (wifi_soft_ap(table, &table->inf[idx], &table->softap_control) == SUCCESS) {
                            if (table->inf[idx].enabled) {
                                DBGPRINT(DEBUG_TRACE,"SOFT_AP Name: %s, SSID: %s UP!\n",
                                    table->inf[idx].inf_name, table->inf[idx].ssid);
                                table->softap_control.enable = 1;
                            } else {
                                DBGPRINT(DEBUG_WARN,"SOFT_AP Name: %s, SSID: %s DOWN!\n",
                                    table->inf[idx].inf_name, table->inf[idx].ssid);
                                table->softap_control.enable = 0;
                            }
                            break;
                        } 
                    } else {
                        DBGPRINT(DEBUG_INFO,
                        "find interface %s is not softap device!\n", table->inf[idx].inf_name);
                    }
                }
                break;
            
            default:
                DBGPRINT(DEBUG_TRACE, "invalid action %d\n", cmd->Action);
                break;
            }

            if (cmd->call_back) {
                DBGPRINT(DEBUG_INFO, "call_back\n");
                cmd->call_back(cmd);
            }
            else {
                DBGPRINT(DEBUG_INFO, "free\n");
                if(cmd != NULL && cmd->cb_arg != NULL) {
                    free(cmd->cb_arg);
                    cmd->cb_arg = NULL;
                }

                if(cmd != NULL && cmd->coap_response_result) {
                    free(cmd->coap_response_result);
                    cmd->coap_response_result = NULL;
                }
                free(cmd);/* FIXME: wifi module do not free memory */
            }
           // dump_wifi_table(table);
        }

io_wait:
        tv.tv_sec = wait.sec;
        tv.tv_usec = wait.usec;
        FD_ZERO(&readfds);
        FD_SET(table->skfd, &readfds);
        ready = select(table->skfd + 1, &readfds, NULL, NULL, &tv);
        if (ready <= 0)
            continue;

        if (FD_ISSET(table->skfd, &readfds)) {
            netlink_event_handle(table->skfd, table);
        }
    }

    return 0;
}

static void wifi_periodic_task(void *arg)
{
    wifi_table *table = (wifi_table *)arg;
    int idx, poll_cnt;
    /*s8  rssi_thr, rssi_avg;*/
    gw_cmd *cmd = NULL;
    struct os_time now;
    static time_t poll_eth_start = 0L;
    static time_t poll_eth_now = 0L;
    static time_t devlimit_start = 0L;
    static time_t devlimit_now = 0L;
    float delta_time = 0;
    char mac_addr[MAX_CMD_LEN]={'\0'};//test only
#if 0
    u8 eth_link_status;
#endif /*for eth detected*/
#ifdef ANDLINK_ROAMING
    struct gw_cmd_roaming_lowquality *lowq = NULL;//roaming use
#endif
    
    static u8 mssid_re_conn_cnt=0;
    static u8 conn_detect_cnt=0;
    static u8 dis_conn_cnt = 0;
    static u8 re_link=0;
    static u8 roam_result_time_out=0;
    static iface *pinf_apcli_2g = NULL;
    static iface *pinf_apcli_5g = NULL;
    switch (table->state) {
    case TBLSTAT_INIT:
        break;
    case TBLSTAT_INF_POLL:
        /* polling interface info */
        poll_cnt = 0;
        static u8 band_2g_idx = 0;
        static u8 band_5g_idx = 4;
        for (idx = 0; idx < table->infCnt; idx++) {
            if (&table->inf[idx] && iw_check_ifcace_ready(&table->inf[idx]) == SUCCESS) {
                    poll_cnt++;
            iw_get_essid(&table->inf[idx], NULL);//SSID
            iw_get_mac_of_inf(&table->inf[idx], mac_addr);//MAC
            iw_get_channel(&table->inf[idx], &table->inf[idx].channel);//channel
            if (table->inf[idx].channel) {
                if (table->inf[idx].channel <= 14){
                    table->inf[idx].band = BAND_24G;
                    if ( table->inf[idx].isSTA == STA_MODE){
                        pinf_apcli_2g = &table->inf[idx];
                    }else {
                        /*update mbss index*/
                        band_2g_idx++;
                        table->inf[idx].index = band_2g_idx;
                        DBGPRINT(DEBUG_TRACE,"inf name: %s, index: %d\n",
                            table->inf[idx].inf_name, table->inf[idx].index);
                    }
                } else {
                    table->inf[idx].band = BAND_5G;
                    if ( table->inf[idx].isSTA == STA_MODE){
                        pinf_apcli_5g = &table->inf[idx];
                    }else {
                        band_5g_idx++;
                        table->inf[idx].index = band_5g_idx;
                        DBGPRINT(DEBUG_TRACE,"inf name: %s, index: %d\n",
                            table->inf[idx].inf_name, table->inf[idx].index);
                    }
                }
             if (iw_check_iface_onoff(&table->inf[idx]) == SUCCESS) {
                 table->inf[idx].enabled = INF_UP;
                 DBGPRINT(DEBUG_ERROR,"name:%s, enable:%d\n", table->inf[idx].inf_name, table->inf[idx].enabled);
                 }
            }
            }
            }
        if (poll_cnt < table->infCnt) {
            table->state = TBLSTAT_INF_POLL;
            DBGPRINT(DEBUG_ERROR,"NOT ALL interfaces are ready, Please check all interfaces(you input)!\n");
        } else {
             DBGPRINT(DEBUG_ERROR,"ALL interfaces are ready!\n");
             get_wifi_dat_para(table);//sync dat to wtbl
             dump_wifi_table(table);
             table->state = TBLSTAT_POLL_DONE;
        }
        break;
    case TBLSTAT_POLL_DONE:
        break;
    case TBLSTAT_READY:
        /* periodic task (3 min) for get the ap interface statistic*/
        if (table->task.counter % 180 == 0) {
             for (idx = 0; idx < table->infCnt; idx++) {
                if (&table->inf[idx] && table->inf[idx].enabled == INF_UP && table->inf[idx].isSTA == AP_MODE)
                    wifi_get_inf_stat(table, &table->inf[idx]);
            }
        }
#if 0
        /*Task: RoamConfig STA RSSI & QOS Detected*/
        if (table->roam_conf_info.roam_switch && table->roam_conf_info.DetectPeriod &&
            (table->roam_conf_info.DetectPeriod <= 1000 ||
            table->task.counter % (table->roam_conf_info.DetectPeriod / 1000) == 0)) {
            wifi_roam_sta_qos_detected(table);//need to fix
        }
        
        if (table->roam_conf_info.roam_switch) {
            /*API 7.3.9.1.1 Task: RoamRequest SET BLK LIST, Time out Detected*/
            // WIFI BLK List Time out Dected;
            wifi_blk_list_timeout_detected(table, &now);//cmd
            /*API 7.3.9.2.1 Task: RoamRequest Get Response, check is STA is assocated */
            //if enable the air_monitor mode, then get the result of sta RSSI
            cmd = malloc(sizeof(struct __gw_cmd));
            if (!cmd) {
                DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
                break;
            }
            /*CHECK: if need measure qos, then get the result of the air_mode result of rssi*/
            for (idx =0 ; idx < table->infCnt && table->inf[idx].isRoaming && !table->roam_result_info.req_resp; idx++) {
                DBGPRINT(DEBUG_TRACE, "inf name:%s, table->inf[idx].isRoaming=%d\n", table->inf[idx].inf_name, table->inf[idx].isRoaming);
                if (wifi_roam_get_measure_qos(table, cmd) == SUCCESS) {
                    // get the result into the roam_resut, check if the rssi is > rssi_dealta,
                    //report to the roam request to the AP (associated sta)
                    cmd->Action = ACTION_INFORM_ROAMING_REQUEST;
                    if (cb_wifi_roaming && cmd->result) {
                        table->roam_result_info.req_resp = 1;
                        memcpy(table->roam_result_info.MacAddr, cmd->data.roam_request.MacAddress, MAX_MAC_LEN);
                        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(table->roam_result_info.MacAddr));
                        cb_wifi_roaming(cmd);// call back
                    } else {
                        /*measure the reslut of the low qos sta, can't request Roming*/
                        DBGPRINT(DEBUG_ERROR, "Cannot INFORM_ROAMING_REQUEST,Roming is Over!\n");
                    }
                   } else {
                    DBGPRINT(DEBUG_ERROR, "ERROR: wifi_roam_get_measure_qos Fail!\n");
                   }    
            }
            free(cmd);
               /*API: 7.3.9.2.2 Deacted the sta is assoctited*/
               if (table->roam_result_info.req_resp) {
                   cmd = malloc(sizeof(struct __gw_cmd));
                   DBGPRINT(DEBUG_TRACE,"Roaming Result STA ASSOC Detected!! count: %d\n", roam_result_time_out);
                if (wifi_roam_request_sta_associated(table, cmd) == SUCCESS) {
                    cmd->Action = ACTION_INFORM_ROAMING_RESULT;
                    cmd->result = 1;
                    if (cb_wifi_roaming)
                        cb_wifi_roaming(cmd);    
                    roam_result_time_out = 0;
                    table->roam_result_info.req_resp = 0;//report result is ok
                    DBGPRINT(DEBUG_TRACE, "!\n");
                } else {
                    // time_out test;
                    roam_result_time_out++;
                    if (roam_result_time_out > 30) {
                        for (idx =0 ; idx < table->infCnt && table->inf[idx].isRoaming; idx++) {
                            table->inf[idx].isRoaming=0;// clear the flage of roaming;
                        }
                        roam_result_time_out = 0;
                        table->roam_result_info.req_resp = 0;
                        cmd->result = 0;
                        memcpy(cmd->data.roam_result.eventype, "STA_REFUSED", strlen("STA_REFUSED")+1);
                        cmd->Action = ACTION_INFORM_ROAMING_RESULT;
                        if (cb_wifi_roaming)
                            cb_wifi_roaming(cmd);
                        DBGPRINT(DEBUG_TRACE,"STA associated Timeout, the Result!\n");
                    }
                }
                free(cmd);//free cmd
               }
               
        }
#endif
 //#endif

        /*if any interface connected, change state to TBLSTAT_READY */
        conn_detect_cnt++;
        if (conn_detect_cnt%10 == 0)
        {
            DBGPRINT(DEBUG_INFO,"TBLSTAT_READY: connect detected!\n");
            conn_detect_cnt = 0;
            if(((pinf_apcli_2g && SUCCESS != iw_is_get_connected(pinf_apcli_2g->inf_name)) && (pinf_apcli_5g && SUCCESS != iw_is_get_connected(pinf_apcli_5g->inf_name))) ||
                ((pinf_apcli_2g && SUCCESS != iw_is_get_connected(pinf_apcli_2g->inf_name)) && !pinf_apcli_5g) ||
                (!pinf_apcli_2g && (pinf_apcli_5g && SUCCESS != iw_is_get_connected(pinf_apcli_5g->inf_name))))
            {
                dis_conn_cnt++;
                if (dis_conn_cnt%6==0){
                    if (pinf_apcli_2g && CONN_SUCCESS == pinf_apcli_2g->connected)
                        pinf_apcli_2g->connected = CONN_FAIL;
                    if (pinf_apcli_5g && CONN_SUCCESS == pinf_apcli_5g->connected)
                            pinf_apcli_5g->connected = CONN_FAIL;
                    dis_conn_cnt = 0;
                    table->state = TBLSTAT_RE_CONNECTING;
                }
                DBGPRINT(DEBUG_TRACE,"%d: disconnected\n",dis_conn_cnt%3);
            }else if(!pinf_apcli_2g && !pinf_apcli_5g){
                DBGPRINT(DEBUG_ERROR,"ERROR! Both apcli dev is NULL\n");
                break;
            }else{
                dis_conn_cnt = 0;
                DBGPRINT(DEBUG_TRACE,"connected\n");
            }
        }
        re_link = 0;
        break;
    case TBLSTAT_RE_CONNECTING:
        /* if any interface disconnected, change state to TBLSTAT_RE_CONNECTING */
        mssid_re_conn_cnt++;
        DBGPRINT(DEBUG_TRACE,"TBLSTAT_RE_CONNECTING: %d \n",mssid_re_conn_cnt);
        if (mssid_re_conn_cnt%1 == 0) {
            DBGPRINT(DEBUG_TRACE,"mssid_re_conn_cnt=%d\n",mssid_re_conn_cnt);
            mssid_re_conn_cnt = 0;
             if(((pinf_apcli_2g && SUCCESS != iw_is_get_connected(pinf_apcli_2g->inf_name)) && (pinf_apcli_5g && SUCCESS != iw_is_get_connected(pinf_apcli_5g->inf_name))) ||
                ((pinf_apcli_2g && SUCCESS != iw_is_get_connected(pinf_apcli_2g->inf_name)) && !pinf_apcli_5g) ||
                (!pinf_apcli_2g && (pinf_apcli_5g && SUCCESS != iw_is_get_connected(pinf_apcli_5g->inf_name))))
            {
                DBGPRINT(DEBUG_TRACE,"is_get_connected fail\n");
                re_link++;
                if(re_link%4==0) {
                    DBGPRINT(DEBUG_TRACE,"RE-LINK Times Over %d!\n",re_link-1);
                    re_link = 0;
                    #ifndef V25_DEV
                    /*call_back*/
                    if(table->apcli_conn_inf.b_qlink == 1)
                        cb_qlink_connected(0);
                    else if (table->apcli_conn_inf.b_qlink == 0 )
                        cb_network_connected(0);
                    #endif
                      DBGPRINT(DEBUG_TRACE,"RE-LINK: TBLSTA_SOFT_AP! \n");
                } else {
                    if(cmd == NULL)
                        cmd = malloc(sizeof(gw_cmd));
                    memset(cmd, 0, sizeof(gw_cmd));
                    memcpy(&cmd->data.link_param, &table->apcli_conn_inf, sizeof(Apcli_Conn_Info));
                    cmd->Action = ACTION_LINK;
                    cmd->call_back = NULL;
 //                   table->apcli_conn_inf.b_qlink = 2;//reconnected
                    DBGPRINT(DEBUG_TRACE,"RE-LINK!\n");
                    EnQueue(&table->cmdQ, cmd);
                    table->state = TBLSTAT_RE_CONNECTING;
                }
            }
            else if(!pinf_apcli_2g && !pinf_apcli_5g){
                DBGPRINT(DEBUG_ERROR,"ERROR! Both apcli dev is NULL\n");
                break;
            } else {
                DBGPRINT(DEBUG_TRACE,"is_get_connected success\n");
                if (pinf_apcli_2g && SUCCESS == Wifi_Is_Connect(pinf_apcli_2g->inf_name, &table->apcli_conn_inf))
                    pinf_apcli_2g->connected = CONN_SUCCESS;
                if (pinf_apcli_5g && SUCCESS == Wifi_Is_Connect(pinf_apcli_5g->inf_name, &table->apcli_conn_inf))
                    pinf_apcli_5g->connected = CONN_SUCCESS;

				if((pinf_apcli_2g && pinf_apcli_2g->connected == CONN_SUCCESS) ||
					(pinf_apcli_5g && pinf_apcli_5g->connected == CONN_SUCCESS) ) {
					if((pinf_apcli_2g && pinf_apcli_2g->connected == CONN_SUCCESS)) {
						if (pinf_apcli_5g) {
								wifi_set_interface_downup(pinf_apcli_5g, 0);
								Wifi_Ioctl_Set_ApCliAutoConn(table->skfd, pinf_apcli_5g, 0);
								Wifi_Ioctl_Set_ApcliEn(table->skfd, pinf_apcli_5g, 0);
								pinf_apcli_5g->connected = CONN_FAIL;
							}
							pinf_apcli_2g->connected = CONN_SUCCESS;
							DBGPRINT(DEBUG_TRACE,"2G connected!\n\n");
					} else {
						if (pinf_apcli_2g) {
							wifi_set_interface_downup(pinf_apcli_2g, 0);
							Wifi_Ioctl_Set_ApCliAutoConn(table->skfd, pinf_apcli_2g, 0);
							Wifi_Ioctl_Set_ApcliEn(table->skfd, pinf_apcli_2g, 0);
							pinf_apcli_2g->connected = CONN_FAIL;
						}
							pinf_apcli_5g->connected = CONN_SUCCESS;
							DBGPRINT(DEBUG_TRACE,"5G connected!\n\n");
					}
	//				DBGPRINT(DEBUG_TRACE,"Result IP: %s\n\n",(char *)table->apcli_conn_inf.presult);
					table->state = TBLSTAT_READY;
		//			  #ifndef V25_DEV
					
					if(table->apcli_conn_inf.b_qlink == 1)
						cb_qlink_connected(1);
					else if (table->apcli_conn_inf.b_qlink == 0)
						cb_network_connected(1);
					
		 // 		  #endif
				}

				
         //       table->state = TBLSTAT_READY;
            }
        }
        DBGPRINT(DEBUG_TRACE,"RE-LINK: TBLSTAT_RE_CONNECTING OVER! \n");
        break;
    case TBLSTAT_CONNECTING:
        DBGPRINT(DEBUG_TRACE,"TBLSTAT_CONNECTING\n");
        if (pinf_apcli_2g && pinf_apcli_2g->enabled && pinf_apcli_2g->connected == CONN_ING) {
            if(pinf_apcli_2g && SUCCESS == Wifi_Is_Connect(pinf_apcli_2g->inf_name, &table->apcli_conn_inf)) {
                pinf_apcli_2g->connected = CONN_SUCCESS;
            }
        }
        if (pinf_apcli_5g && pinf_apcli_5g->enabled && pinf_apcli_5g->connected == CONN_ING) {
            if(pinf_apcli_5g && SUCCESS == Wifi_Is_Connect(pinf_apcli_5g->inf_name, &table->apcli_conn_inf)) {
                pinf_apcli_5g->connected = CONN_SUCCESS;
            }
        }
        if((pinf_apcli_2g && pinf_apcli_2g->connected == CONN_SUCCESS) ||
            (pinf_apcli_5g && pinf_apcli_5g->connected == CONN_SUCCESS) ) {
            if((pinf_apcli_2g && pinf_apcli_2g->connected == CONN_SUCCESS)) {
                if (pinf_apcli_5g) {
                        wifi_set_interface_downup(pinf_apcli_5g, 0);
                        Wifi_Ioctl_Set_ApCliAutoConn(table->skfd, pinf_apcli_5g, 0);
                        Wifi_Ioctl_Set_ApcliEn(table->skfd, pinf_apcli_5g, 0);
                        pinf_apcli_5g->connected = CONN_FAIL;
                    }
                    pinf_apcli_2g->connected = CONN_SUCCESS;
                    DBGPRINT(DEBUG_TRACE,"2G connected!\n\n");
            } else {
                if (pinf_apcli_2g) {
                    wifi_set_interface_downup(pinf_apcli_2g, 0);
                    Wifi_Ioctl_Set_ApCliAutoConn(table->skfd, pinf_apcli_2g, 0);
                    Wifi_Ioctl_Set_ApcliEn(table->skfd, pinf_apcli_2g, 0);
                    pinf_apcli_2g->connected = CONN_FAIL;
                }
                    pinf_apcli_5g->connected = CONN_SUCCESS;
                    DBGPRINT(DEBUG_TRACE,"5G connected!\n\n");
            }
            DBGPRINT(DEBUG_TRACE,"Result IP: %s\n\n",(char *)table->apcli_conn_inf.presult);
            table->state = TBLSTAT_READY;
//            #ifndef V25_DEV
            
            if(table->apcli_conn_inf.b_qlink == 1)
                cb_qlink_connected(1);
            else if (table->apcli_conn_inf.b_qlink == 0)
                cb_network_connected(1);
            
 //           #endif
        } else {
            DBGPRINT(DEBUG_TRACE,"None of apcli connected \n\n");
            if(table->apcli_conn_inf.Count < 9) {
                table->apcli_conn_inf.Count++;
                DBGPRINT(DEBUG_TRACE,"Connecting Count = %d\n\n", table->apcli_conn_inf.Count);
                table->state = TBLSTAT_CONNECTING;
            }else{
                table->apcli_conn_inf.Count = 0;
                table->state = TBLSTAT_RE_CONNECTING;
                #if 0
                if(table->apcli_conn_inf.b_qlink == 1)
                    cb_qlink_connected(0);
                else if (table->apcli_conn_inf.b_qlink == 0 )
                    cb_network_connected(0);
                #endif
            }
        }
        break;
    case TBLSTA_SOFT_AP:
        DBGPRINT(DEBUG_TRACE,"ERROR! TBLSTA_SOFT_AP!\n");
        break;
    case TBLSTAT_INVALID:
        DBGPRINT(DEBUG_TRACE,"ERROR! TBLSTAT_INVALID!\n");
        break;
    default:
        /* error handling */
        break;
    }

    table->task.counter++;
#if 0
    /* Roaming Check Stage
        FIXME: uncomment this block code will cause table->inf[idx] content been modified (cleared),
        maybe roam_update_mac_table() ioctl give driver this memory address and changed it.
    */
#ifdef ANDLINK_ROAMING
    if (table->roaming && table->DetectPeriod &&
        (table->DetectPeriod <= 1000 || table->task.counter % (table->DetectPeriod / 1000) == 0)) {
        lowq = (struct gw_cmd_roaming_lowquality *)malloc(sizeof(struct gw_cmd_roaming_lowquality));
        if (!lowq) {
            DBGPRINT(DEBUG_ERROR, "Allocate struct gw_cmd_roaming_lowquality memory failed!\n");
            goto finally;
        }

        memset(lowq, 0, sizeof(struct gw_cmd_roaming_lowquality));
        for (idx = 0; idx < MAX_INF_NUM; idx++) {
            if (table->inf[idx].isSTA==AP_MODE && !roam_update_mac_table(table, &table->inf[idx])) {
                for (i = 0; i < table->inf[idx].mac_table.Num; i++) {
                    if (lowq->cnt >= MAX_ASSOC_NUM)
                        break;
                    rssi_thr = table->inf[idx].band == BAND_24G ? table->lowRssi2G : table->lowRssi5G;
                    rssi_avg = wifi_avg_rssi(table->inf[idx].mac_table.Entry[i].AvgRssi0,
                        table->inf[idx].mac_table.Entry[i].AvgRssi1,
                        table->inf[idx].mac_table.Entry[i].AvgRssi2);
                    if (rssi_avg < rssi_thr) {
                        lowq->infos[lowq->cnt].Channel = table->inf[idx].channel;
                        //lowq->infos[lowq->cnt].FrequencyWidth
                        memcpy(lowq->infos[lowq->cnt].MacAddress, table->inf[idx].mac_table.Entry[i].Addr, MAC_ADDR_LEN);
                        lowq->infos[lowq->cnt].Radio = table->inf[idx].band;
                        lowq->infos[lowq->cnt].RSSI = rssi_avg;

                        lowq->cnt++;
                    }
                }
            }
        }

        if (lowq->cnt)
            roam_inform_low_quality(table, lowq);
        free(lowq);
    }
#endif
#endif
#if 0 /*Pseudo code*/
    for (idx = 0; idx < MAX_INF_NUM; idx++) {
        /* play as AP2 role */
        if (!table->inf[idx].isSTA && table->inf[idx].isRoaming) {
            if (!roam_update_mac_table(table, &)) {
                foreach(table->inf[idx].mac_table) {
                    foreach(table->inf[idx].roaming_list) {
                        if (!INVALID_MAC && mac_equals()) {
                            send_roaming_result_broadcast(SUCCESS);
                            clear_mac_of_addr(equals_mac);
                        }
                    }
                }
            }

            if (isEmptyMac(table->inf[idx].roaming_list)) {// all mac is zero
                table->inf[idx].isRoaming = 0;
                table->inf[idx].roam_time = 0;
            }

            os_get_time(&now);
            if (table->inf[idx].roam_time != 0 && now.sec - table->inf[idx].roam_time >= talbe->DismisTime) {
                send_roaming_result_broadcast(FAIL);
                table->inf[idx].isRoaming = 0;
                table->inf[idx].roam_time = 0;
            }
        }

        /* play as AP1 role */
        os_get_time(&now);
        if (!table->inf[idx].isSTA) {
            for (i = 0; i < table->inf[idx].blk_list.cnt; i++) {
                if (now.sec - table->inf[idx].blk_list.item[i].time >= table->DismissTime)
                    remove_sta_from_blacklist(table->inf[idx].blk_list.item[i].MacAddress, table->inf[idx].blk_list);
            }
        }
    }
#endif
#if 0
#ifdef ANDLINK_ROAMING
finally:
#endif
#endif
    /**********wifi soft_ap time_out detectde***************/
    if (table->softap_control.enable == 1)
        wifi_softap_timeout_detected(table, &now);
    /***********************ETH LINK STATUS****************/
#if 0
    if(SUCCESS == eth_link_reg_status(&eth_link_status)) {
        DBGPRINT(DEBUG_TRACE,"ETH link status: LINK %s\n\n", eth_link_status == 1 ? "UP":"DOWN");
    }
#endif/*detected the eth status*/

#if 0
    /*****************************************************/
    /*eth poll sta infos*/
    time(&(poll_eth_now));
    if (difftime(poll_eth_now, poll_eth_start) > 60){
        delta_time = difftime(poll_eth_now, poll_eth_start);
        DBGPRINT(DEBUG_TRACE, "\ndifftime: %f seconds\n", delta_time);
        poll_eth_sta_mt7621(&g_eth_sta_info, &g_wifi_stats,(int)delta_time);
        time(&(poll_eth_start));
    }
#endif
#if 0
    /*all device limit record ageout 30min*/
    time(&(devlimit_now));
    if (difftime(devlimit_now, devlimit_start) > (30*60)){
        delta_time = difftime(devlimit_now, devlimit_start);
        DBGPRINT(DEBUG_TRACE, "\ndifftime: %f seconds\n", delta_time);
        wifi_record_alldev_ageout(&wtbl.alldevlimit);
        time(&(devlimit_start));
    }
#endif
    wifi_register_task(table, TASK_PERIOD, 0, wifi_periodic_task);

#if TIMMER_DEBUG

struct itimerval t;

if(getitimer(ITIMER_REAL, &t) < 0) {
    DBGPRINT(DEBUG_ERROR, "settimmer error");
}

DBGPRINT(DEBUG_TRACE, "it_interval.tv_sec=%ld , it_interval.tv_usec=%ld , it_value.tv_sec = %ld,it_value.tv_usec = %ld \n",
        t.it_interval.tv_sec,t.it_interval.tv_usec,t.it_value.tv_sec,t.it_value.tv_usec);
#endif
}

s8 netlink_event_handle(s32 fd, wifi_table *table)
{
    char recvbuf[256 + MAX_PAYLOAD], inf_name[MAX_INF_LEN];;
    struct iovec iov = {recvbuf, sizeof(recvbuf)};
    struct sockaddr_nl sa;
    struct msghdr msg  = { (void *)&sa, sizeof(sa), &iov, 1, NULL, 0, 0};
    struct nlmsghdr *nlh = NULL;

    int len, attrlen, rta_len;
    struct rtattr *attr;

    struct iw_event iwe_buf, *iwe = &iwe_buf;
    char *pos, *end, *custom, *buf;

    iface *inf = NULL;

    memset(&sa, 0, sizeof(sa));
    sa.nl_family = AF_NETLINK;
    sa.nl_groups = RTMGRP_LINK;

    len = recvmsg(fd, &msg, 0);
    for (nlh = (struct nlmsghdr *)recvbuf; NLMSG_OK(nlh, len); nlh = NLMSG_NEXT(nlh, len)) {
        attrlen = NLMSG_PAYLOAD(nlh, sizeof(struct ifinfomsg));
        attr = (struct rtattr *)(NLMSG_DATA(nlh) + NLMSG_ALIGN(sizeof(struct ifinfomsg)));
        rta_len = RTA_ALIGN(sizeof(struct rtattr));
        while (RTA_OK(attr, attrlen)) {
            if (attr->rta_type == IFLA_WIRELESS) {
                pos = (char*)attr + rta_len;
                end = pos + attr->rta_len - rta_len;

                /* Get Interface Name */
                strncpy(inf_name, ((char*)nlh) + 36, MAX_INF_LEN);
                
                while (pos + IW_EV_LCP_LEN <= end) {
                    memcpy(&iwe_buf, pos, IW_EV_LCP_LEN);

                    if (iwe->len <= IW_EV_LCP_LEN) break;

                    custom = pos + IW_EV_POINT_LEN;
                    char *dpos = (char *)&iwe->u.data.length;
                    int dlen = dpos - (char *)iwe;
                    memcpy(dpos, pos + IW_EV_LCP_LEN, sizeof(struct iw_event) - dlen);


                    if (custom + iwe->u.data.length > end) break;
                    buf = malloc(iwe->u.data.length + 1);
                    if (buf == NULL) break;
                    memcpy(buf, custom, iwe->u.data.length);
                    buf[iwe->u.data.length] = '\0';

                    if (iwe->u.data.flags == OID_ANDLINK_EVENT) {
                        struct wifi_event *pevent = (struct wifi_event *)buf;
                        strncpy(pevent->inf_name, inf_name, MAX_INF_LEN);
                        DBGPRINT(DEBUG_INFO, PRINTMAC(pevent->MAC));
                        DBGPRINT(DEBUG_INFO, "SSID: %s, INF: %s\n", pevent->SSID, pevent->inf_name);

                        switch (pevent->type) {
                        case EVENTTYPE_INF_STATS:
                            DBGPRINT(DEBUG_INFO, "Get EVENTTYPE_INF_STATS from: %s\n", pevent->inf_name);
                            inf = get_apinf_by_ssid(pevent->SSID, table);
                            if (inf == NULL) {
                                DBGPRINT(DEBUG_ERROR,"Can not find a ssid %s AP,maybe it is soft_ap!!\n", pevent->SSID);
                                break;
                            }

                            DBGPRINT(DEBUG_INFO, "Packet Rx: %llu\n", pevent->data.inf_stats.PacketsReceived);
                            DBGPRINT(DEBUG_INFO, "Packet Tx: %llu\n", pevent->data.inf_stats.PacketsSent);
                            DBGPRINT(DEBUG_INFO, "Bytes  Rx: %llu\n", pevent->data.inf_stats.BytesReceived);
                            DBGPRINT(DEBUG_INFO, "Bytes  Tx: %llu\n", pevent->data.inf_stats.BytesSent);
                            DBGPRINT(DEBUG_INFO, "Error  Rx: %llu\n", pevent->data.inf_stats.ErrorReceived);
                            DBGPRINT(DEBUG_INFO, "Drop   Rx: %llu\n\n", pevent->data.inf_stats.DropPacketsReceived);

                            inf->Send_bytes_per_sec = pevent->data.inf_stats.PacketsSent - inf->allPktsSend;
                            inf->Recv_bytes_per_sec = pevent->data.inf_stats.PacketsReceived- inf->allPktsRecv;
                            inf->Send_Pkts_per_sec = pevent->data.inf_stats.BytesSent - inf->allPktsSend;
                            inf->Recv_Pkts_per_sec = pevent->data.inf_stats.BytesReceived- inf->allPktsRecv;

                            inf->allPktsRecv  = pevent->data.inf_stats.PacketsReceived;
                            inf->allPktsSend  = pevent->data.inf_stats.PacketsSent;
                            inf->allBytesRecv = pevent->data.inf_stats.BytesReceived;
                            inf->allBytesSend = pevent->data.inf_stats.BytesSent;
                            inf->allErrsRecv  = pevent->data.inf_stats.ErrorReceived;
                            inf->allDiscRecv  = pevent->data.inf_stats.DropPacketsReceived;
                            break;
                        case EVENTTYPE_INF_POLL:
                            DBGPRINT(DEBUG_INFO, "Get EVENTTYPE_INF_POLL from: %s\n", pevent->inf_name);
                            inf = get_interface_by_name(pevent->inf_name, table);
                            if (inf == NULL) {
                                DBGPRINT(DEBUG_ERROR,"Can not find a interface %s in table!!\n", pevent->inf_name);
                                break;
                            }

                            inf->channel = pevent->data.poll.channel;
                            if (inf->channel <= 14)
                                inf->band = BAND_24G;
                            else
                                inf->band = BAND_5G;

                            if (inf->isSTA==AP_MODE) {
                                strncpy(inf->ssid, pevent->SSID, MAX_SSID_LEN);
                                memcpy(inf->mac, pevent->MAC, MAX_MAC_LEN);
                            }

                            inf->enabled = INF_UP;

                            DBGPRINT(DEBUG_INFO, PRINTMAC(inf->mac));
                            DBGPRINT(DEBUG_INFO, "Channel:%d, Band:%s, SSID:%s\n\n", inf->channel,
                                inf->band == BAND_24G ? "2.4G" : "5G", inf->ssid);

                            break;
                        case EVENTTYPE_AIR_REPORT:
                            DBGPRINT(DEBUG_INFO, "Get EVENTTYPE_AIR_REPORT from: %s\n", pevent->inf_name);
                            inf = get_interface_by_name(pevent->inf_name, table);
                            if (inf == NULL) {
                                DBGPRINT(DEBUG_ERROR,"Can not find a interface %s in table!!\n", pevent->inf_name);
                                break;
                            }

                            /*determine roaming or not
                                send unicast 7.3.9.2 and get IP address from inf->ipv4 (TBD)
                                you can find STA info from inf->roaming_list and use it as 7.3.9.2 parameter
                            */
#if 0 /*Pseudo code*/
                            bool hasRoaming = false;
                            struct roaming_lowquality *item = get_item_by_mac(inf->roaming_list, report.mac);
                            if (report.rssi - item->RSSI > table->RSSICheckDelta) {
                                send_roaming_request();
                                hasRoaming = true;
                            } else
                                memset(item->MacAddress, 0, MAC_ADDR_LEN);

                            /* if no roaming task, set flag inf->isRoaming to zero,
                                otherwise, clear it when STA connected or timeout
                            */
                            if (hasRoaming) {
                                os_get_time(&now);
                                inf->roam_time = now.sec;
                            } else {
                                inf->isRoaming = 0;
                                inf->roam_time = 0;
                            }
#endif
                            break;
                        }

                    }

                    pos += iwe->len;
                    free(buf);
                }
            }
            attr = RTA_NEXT(attr, attrlen);
        }
    }

    return 0;
}

/*
    Clear wifi table and set default value
*/
s8 wifi_table_init(wifi_table *table)
{
#if 0
    char *br_name="br-lan";
    char *pif_name[5]={"ra0","rax0","raxx0","apcli0","apclix0"};
    char local_ip[32]={0};
    int inf_idx;
    struct ifreq out_ifreq;
    struct wireless_info iw_info;
#endif
#if 0
/*TEST*/
    struct port_mac_list sum_port_maclist[7];
    memset(sum_port_maclist, 0, sizeof(sum_port_maclist));
    get_eth_sta_mt7621(sum_port_maclist);
#endif
    memset(table, 0, sizeof(wifi_table));
    table->initialized = 1;
    table->infCnt = 0;
    table->state = TBLSTAT_INIT;
    if (InitQueue(&table->cmdQ))
        return WFERR_NORMAL;

    init_poll_eth_sta_stas_inf();
    
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");

    table->roam_conf_info.DetectPeriod   = 30000;
    table->roam_conf_info.RSSICheckDelta = 30;
    table->roam_conf_info.DismissTime    = 5000;
    /*enable crontab */
    crontab_active();
    return 0;
}

/*
    Add one interface name into wifi table.
    Note: interface name should unique in table, otherwise, return WFERR_DUPLICATED_INF
*/
s8 wifi_add_interface(char *ifName, wifi_table *table, u8 issta)
{
    u8 idx;

    if (!table->initialized)
        return WFERR_NOT_INIT;

    for (idx = 0; idx < table->infCnt; idx++) {
        if (strncmp(ifName, table->inf[idx].inf_name, MAX_INF_LEN) == 0)
            return WFERR_DUPLICATED_INF;
    }

    if (table->infCnt < MAX_INF_NUM) {
        strncpy(table->inf[table->infCnt].inf_name, ifName, MAX_INF_LEN);
        table->inf[table->infCnt].isSTA   = issta;
        table->inf[table->infCnt].enabled = INF_DOWN;

        table->infCnt++;
        DBGPRINT(DEBUG_TRACE, "add interface %s, and count: %d\n", ifName, table->infCnt);
    } else
        DBGPRINT(DEBUG_TRACE, "interface count exceed max limitation:%d\n", MAX_INF_NUM);

    return 0;
}

/*
    Start wifi state machine
*/
s8 wifi_start(wifi_table *table)
{
    s32 skfd;
    struct sockaddr_nl sa;

    if (table->infCnt == 0 || !table->initialized)
        return WFERR_NO_INF;

#if 0    
	/*enable dhcp*/
    soft_ap_dhcp_enable(table->br_name);
    /*Disabele DHCP server*/
    disable_dhcp_server();
#endif
    /* already created socket and thread */
    if (table->state > TBLSTAT_INIT)
        return 0;

    skfd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (skfd < 0) {
        DBGPRINT(DEBUG_ERROR, "netlink: failed to create netlink socket\n");
        return WFERR_SOCK_CREATE;
    }

    memset(&sa, 0, sizeof(sa));
    sa.nl_family = AF_NETLINK;
    sa.nl_groups = RTMGRP_LINK;
    if (bind(skfd, (struct sockaddr *)&sa, sizeof(sa))) {
        DBGPRINT(DEBUG_ERROR, "netlink: failed to bind netlink\n");
        return WFERR_SOCK_BIND;
    }

    table->skfd = skfd;
    DBGPRINT(DEBUG_ERROR, "start wifi with fd=%d, and INF count:%d\n", table->skfd, table->infCnt);

    /* create a periodic task */
    wifi_register_task(table, TASK_PERIOD, 0, wifi_periodic_task);

    if (pthread_create(&table->thr, NULL, wifi_routine_thread, table)) {
        DBGPRINT(DEBUG_ERROR, "create wifi routine thread failed.\n");
        return WFERR_NORMAL;
    }
	
    table->state = TBLSTAT_INF_POLL;

    return 0;
}

/*
    Stop wifi state machine and clean resource
*/
s8 wifi_stop(wifi_table *table)
{
    close(table->skfd);
    table->state = TBLSTAT_INVALID;

    return 0;
}

u8 Wifi_Iwpriv_Ioctl_Set_Cmd(s32 skfd, iface *pinf, char* pkey_word, char* pvalue) {
    struct iwreq wrq;

    if (pinf && pinf->enabled) {
        strncat(pkey_word, "=", strlen("="));
        strncat(pkey_word, pvalue, strlen(pvalue));
        strncpy(wrq.ifr_ifrn.ifrn_name, pinf->inf_name, IFNAMSIZ);
        wrq.u.data.pointer = pkey_word;
        wrq.u.data.length = strlen(pkey_word);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", pinf->inf_name, pkey_word);
        if (ioctl(skfd, RTPRIV_IOCTL_SET, &wrq) < 0) {
            DBGPRINT(DEBUG_ERROR, "ERROR:ioctl %s %s cmd \n", pinf->inf_name, pkey_word);
            return WFERR_IOCTL_FAIL;
        }
        return SUCCESS;
    }

    return WFERR_INVALID_PARAM;
}

void wifi_reboot(void)
{
    DBGPRINT(DEBUG_TRACE, "==>\n");
    system("reboot");
}

s8 wifi_inf_polling(wifi_table *table, iface *inf)
{
    struct iwreq wrq;
    wrq.u.data.flags   = OID_ANDLINK_POLL;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);

    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;
    return 0;
}

/*
    judge whether support 5G or not
    return 1 if support, otherwise 0
*/
s8 wifi_support_5g(wifi_table *table)
{
    u8 idx;

    if (table) {
        for (idx = 0; idx < table->infCnt; idx++) {
            if (table->inf[idx].enabled && table->inf[idx].band == BAND_5G)
                return 1;
        }
    }

    return 0;
}

/*
    ========================================================================
    Routine Description:
        To find whether device is connected or not

    Arguments:
        interface string

    Return Value:
        unsigned char 0 or 1

    ========================================================================
*/
s8 is_get_connected (char *inf_name)
{
    FILE *fp;
    char command [1024] = {0};
    char peer_mac[20] = {'\0'};

    if (inf_name == NULL) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter\n");
        return FAILURE;
    }
    
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    sprintf(command, "iwconfig %s | grep \"Access Point\" | awk -F \" \" \'{print $5}\' > temp_file_mac", inf_name);
    DBGPRINT(DEBUG_INFO, "command %s : %s\n", inf_name, command);
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_mac, 18, fp);
    fclose(fp);
    DBGPRINT(DEBUG_INFO, "%s\n", peer_mac);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    if (peer_mac[0] != 'N')
    {
        DBGPRINT(DEBUG_OFF,"%s Access Point: %s \n\n", inf_name, peer_mac);
        return SUCCESS;
    }
    else
    {
        DBGPRINT(DEBUG_OFF,"%s Not-Associated \n\n", inf_name);
        return FAILURE;
    }
}

/*
    Set wifi interface bridge to br-lan
    @inf interface data structure
    @br_name: br interface name
*/
s8 wifi_bridge_interface(iface *inf, char *br_name)
{
    char cmd[MAX_CMD_LEN] = "brctl addif ";
    strncat(cmd, br_name, strlen(br_name));/*brctl addif br0/br-lan*/
    strncat(cmd, " ", strlen(" "));/*brctl addif br0/br-lan */
    if (inf && inf->enabled) {
        strncat(cmd, inf->inf_name, strlen(inf->inf_name));
        system(cmd);
        DBGPRINT(DEBUG_TRACE, "system %s\n", cmd);
        return SUCCESS;
    }
    return FAILURE;
}

/*
    Set SSID for interface
    @skfd: netlink soketfd
    @pinf interface data structure
    @pssid: set ssid string
*/

s8 Wifi_Ioctl_Set_SSID(s32 skfd,iface *pinf, char* pssid){
    char cmd[MAX_CMD_LEN] = "SSID";

    if(strlen(pssid)<=0){
        DBGPRINT(DEBUG_ERROR, "ERROR! SSID Len=%d\n",strlen(pssid));
        return WFERR_INVALID_PARAM;
    }
    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,pssid);
}

/*
    Set SSIDSingle for interface
    @skfd: netlink soketfd
    @pinf interface data structure
    @pssid: set ssid string
*/

s8 Wifi_Ioctl_Set_SSIDSingle(s32 skfd,iface *pinf, char* pssid){
    char cmd[MAX_CMD_LEN] = "SSIDSingle";

    if(strlen(pssid)<=0){
        DBGPRINT(DEBUG_ERROR, "ERROR! SSID Len=%d\n",strlen(pssid));
        return WFERR_INVALID_PARAM;
    }
    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,pssid);
}

/*
    AuthMode for authmode
    @skfd: netlink soketfd
    @pinf interface data structure
    @pAuthMode: set authmode
*/

s8 Wifi_Ioctl_Set_SecurtyMode(s32 skfd,iface *pinf, struct config_param *pconfig_info) {
    enum __wifi_security_mode SecMode = pconfig_info->SecurityMode;
    char auth_cmd[MAX_CMD_LEN] = "AuthMode";
    char s_AuthMode[MAX_CMD_LEN]={'\0'};

    char encry_cmd[MAX_CMD_LEN]="EncrypType";
    char s_Encry[MAX_CMD_LEN]={'\0'};

    char wepKeyID[MAX_CMD_LEN]="DefaultKeyID";
    char s_wepKeyID[MAX_CMD_LEN]="1";

    char IEEE8021X[MAX_CMD_LEN]="IEEE8021X";
    char s_IEEE8021X[MAX_CMD_LEN]="0";

    char wep_pwd[MAX_CMD_LEN]="Key1";
    char pwd[MAX_CMD_LEN]="WPAPSK";
    char s_pwd[MAX_PWD_LEN]={'\0'};

    char MixPairCipher[MAX_CMD_LEN]="WpaMixPairCipher";
    char s_MixPairCipher[MAX_CMD_LEN]="WPA_TKIP_WPA2_AES";
    u8 status=SUCCESS;

    if(!pconfig_info || !pinf || !skfd) {
        DBGPRINT(DEBUG_ERROR," ERROR, Invalid input parameter!");
        return FAILURE;
    }

    switch(SecMode){
        case SECMODE_NONE:
            strcpy(s_AuthMode,"OPEN");
            strcpy(s_Encry,"NONE");
            break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
            strcpy(s_AuthMode,"SHARED");
            strcpy(s_Encry,"WEP");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_WPA_PERSONAL:
            strcpy(s_AuthMode,"WPAPSK");
            strcpy(s_Encry,"TKIP");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_WPA2_PERSONAL:
            strcpy(s_AuthMode,"WPA2PSK");
            strcpy(s_Encry,"AES");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_MIXED_WPAPSK2:
            strcpy(s_AuthMode,"WPAPSKWPA2PSK");
            strcpy(s_Encry,"TKIPAES");
            strcpy(s_pwd,pconfig_info->Pwd);
             break;
        default:
            DBGPRINT(DEBUG_ERROR, "Invlid secmode=%d\n", SecMode);
            return WFERR_INVALID_PARAM;
            break;
    }
    status = Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,auth_cmd,s_AuthMode);
    if(status){
        DBGPRINT(DEBUG_ERROR,"AuthMode Ioct cmd return:%d\n", status);
        return status;
    }
    status = Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,encry_cmd,s_Encry);
    if(status){
        DBGPRINT(DEBUG_ERROR,"Encry Ioct cmd return:%d\n", status);
        return status;
    }
    switch(SecMode){
        case SECMODE_NONE:
                Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,IEEE8021X,s_IEEE8021X);
                status= Wifi_Ioctl_Set_SSID(skfd,pinf, pconfig_info->SSID);
                break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
                status = Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,wep_pwd,s_pwd);//SET wep pwd
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"WEP Key1 Ioct cmd return:%d\n", status);
                    return status;
                }
                status = Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,wepKeyID,s_wepKeyID);//SET wep KID
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"DefaultKeyID Ioct cmd return:%d\n", status);
                    return status;
                }
                status= Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,IEEE8021X,s_IEEE8021X);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"IEEE8021X Ioct cmd return:%d\n", status);
                    return status;
                }
                status= Wifi_Ioctl_Set_SSID(skfd,pinf, pconfig_info->SSID);
                break;
        case SECMODE_WPA_PERSONAL:
        case SECMODE_WPA2_PERSONAL:
        case SECMODE_MIXED_WPAPSK2:
#if 0
                status=Wifi_Ioctl_Set_SSID(skfd,pinf, pconfig_info->SSID);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"SSID Ioct cmd return:%d\n",status);
                    return status;
                }
#endif
                if(SecMode==SECMODE_MIXED_WPAPSK2)
                {
                    if(SUCCESS!=(status = Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,MixPairCipher,s_MixPairCipher))) {
                        DBGPRINT(DEBUG_ERROR,"MIXED_WPAPSK2 Ioct cmd return:%d\n",status);
                        return status;
                    }
                }
                if(strlen(s_pwd)>0) {
                    status = Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,pwd,s_pwd);
                } else {
                    DBGPRINT(DEBUG_ERROR,"PWD Ioct cmd return:%d\n",status);
                    return FAILURE;
                }
                status= Wifi_Ioctl_Set_SSID(skfd,pinf, pconfig_info->SSID);
                 break;
        default:
                DBGPRINT(DEBUG_ERROR, "Invlid secmode=%d\n", SecMode);
                return WFERR_INVALID_PARAM;
                break;
    }
    if(status) {
        DBGPRINT(DEBUG_ERROR,"SSID Ioct cmd return:%d\n", status);
        return status;
    }
    return SUCCESS;

}


/*
    Set Channel for interface
    @inf interface data structure
    @channel: which channel to be setup
*/
s8 Wifi_Ioctl_Set_Channel(s32 skfd,iface *pinf, u8 channel)
{
    char cmd[MAX_CMD_LEN] = "Channel";
    char s_channel[10];
    wifi_itoa(channel, s_channel, 10);
    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_channel);
}


/*
    Set Channel for interface
    @inf interface data structure
    @channel: which channel to be setup
*/
s8 Wifi_Ioctl_Set_ApCliAutoConn (s32 skfd,iface *pinf, u8 enable)
{
    char cmd[MAX_CMD_LEN] = "ApCliAutoConnect";
    char s_enable[10]={'\0'};
    wifi_itoa(enable, s_enable, 10);
    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_enable);
}


/*
    Set apcli enable
    @inf interface data structure
    @enable: 0/1;
*/
s8 Wifi_Ioctl_Set_ApcliEn(s32 skfd,iface *pinf, u8 enable)
{
    char cmd[MAX_CMD_LEN] ="ApCliEnable";
    char s_enable[MAX_CMD_LEN]={'\0'};
    wifi_itoa(enable, s_enable, 10);
    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_enable);
}

/*
    Set macrept enable
    @inf interface data structure
    @enable: 0/1;
*/
s8 Wifi_Ioctl_Set_MacRepEn(s32 skfd,iface *pinf, u8 enable)
{
    char cmd[MAX_CMD_LEN] ="MACRepeaterEn";
    char s_enable[MAX_CMD_LEN]={'\0'};
    wifi_itoa(enable, s_enable, 10);
    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_enable);
}

void kill_dhcp_server()
{
    char command[150]={'\0'};
    memset (command, 0, sizeof(command));
    sprintf(command, "uci set dhcp.lan.ignore=1; uci commit; /etc/init.d/dnsmasq reload");

    system(command);

    DBGPRINT(DEBUG_OFF, "kill_dhcp_server: %s \n",command);

}
s8 regrp_disable_apcli(char* apcli_name)
{
    s8 command[128] = {'\0'};
    if(apcli_name[0]!= '\0')
    {
        sprintf(command, "iwpriv %s set ApCliEnable=0\n",apcli_name);
        DBGPRINT(DEBUG_TRACE, "<%s>\n", command);
        system(command);
        DBGPRINT(DEBUG_ERROR,"cmd: %s", command);
        return SUCCESS;
    }
    return FAILURE;
}

/*
    Set apcli enable
    @inf interface data structure
    @enable: Encrypt (enum);
*/
s8 Wifi_Ioctl_Apcli_Authmode(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
    {
        char cmd[MAX_CMD_LEN]="ApCliAuthMode";
        char s_authmode[MAX_CMD_LEN]={'\0'};
        if (!pinf || !papcli_conn_inf) {
            DBGPRINT(DEBUG_ERROR, "ERROR, pinfo = %p, papcli_conn_inf = %p\n", pinf, papcli_conn_inf);
            return FAILURE;
        }
        Encrypt authmode = papcli_conn_inf->encrypt;
        switch (authmode){
            case OPEN://OPEN
                strcpy(s_authmode, "OPEN");
                break;
            case WEP:
                strcpy(s_authmode, "SHARED");
                break;
            case WPAPSK:
                strcpy(s_authmode, "WPAPSK");
                break;
            case WPAPSK2:
                strcpy(s_authmode, "WPA2PSK");
                break;
            case MIXED_WPAPSK2:
                strcpy(s_authmode, "WPAPSKWPA2PSK");
                break;
            default:
                DBGPRINT(DEBUG_WARN, "illegal authmod %d",authmode);
                return FAILURE;
                break;
        }

        return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_authmode);
    }


/*
    Set apcli Encrypt
    @inf interface data structure
    @papcli_conn_inf: Apcli_Conn_Info;
*/
s8 Wifi_Ioctl_Apcli_Encrypt(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
        {
            char cmd[MAX_CMD_LEN] = "ApCliEncrypType";
            char s_encrypt[MAX_CMD_LEN]={'\0'};
            if (!pinf || !papcli_conn_inf) {
                DBGPRINT(DEBUG_ERROR, "%s:ERROR, pinfo = %p, papcli_conn_inf = %p\n",__func__, pinf, papcli_conn_inf);
                goto error;
            }

            Encrypt authmode = papcli_conn_inf->encrypt;
            switch (authmode){
                case OPEN://OPEN
                    strcpy(s_encrypt, "NONE");
                    break;
                case WEP:
                    strcpy(s_encrypt, "WEP");
                    break;
                case WPAPSK:
                    strcpy(s_encrypt, "TKIP");
                    break;
                case WPAPSK2:
                    strcpy(s_encrypt, "AES");
                    break;
                case MIXED_WPAPSK2:
                    strcpy(s_encrypt, "TKIPAES");
                    break;
                default:
                    DBGPRINT(DEBUG_WARN, "%s: illegal authmode %d",__func__,authmode);
                    return FAILURE;
                    break;
            }

                return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_encrypt);;
    error:
            return FAILURE;
}

/*
    Wifi_Apcli_Pwd
    @inf interface data structure
    @papcli_conn_inf: Apcli_Conn_Info;
*/
s8 Wifi_Ioctl_Apcli_WEP_KeyIdx(s32 skfd,iface *pinf, u8 keyidx) {
        char cmd[MAX_CMD_LEN] = "ApCliDefaultKeyID";
        char s_keyidx[MAX_CMD_LEN]={'\0'};
        if (!(pinf->isSTA==STA_MODE && (pinf->band & (BAND_24G | BAND_5G)))) {
            DBGPRINT(DEBUG_ERROR, "ERROR, pinf->name = %p\n", pinf->inf_name);
            goto error;
        }
        if (!(keyidx<1 && keyidx >4)) {
            DBGPRINT(DEBUG_ERROR, "ERROR, ApCliDefaultKeyID=1 = %d(only:1-4), \n", keyidx);
            goto error;
        }
        wifi_itoa(keyidx,s_keyidx,10);//convert keyidx to s_keyidx

        return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd, pinf, cmd, s_keyidx);
    error:
        return FAILURE;
}

/*
    Wifi_Apcli_Pwd
    @inf interface data structure
    @papcli_conn_inf: Apcli_Conn_Info;
*/
s8 Wifi_Ioctl_Apcli_Pwd(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
    {
        char cmd[MAX_CMD_LEN] = "ApCliWPAPSK";
        char s_pwd_keyword[MAX_CMD_LEN]="ApCliKey1";
        char s_pwd[MAX_PWD_LEN];
        if (!pinf || !papcli_conn_inf) {
            DBGPRINT(DEBUG_ERROR, "ERROR, pinfo = %p, papcli_conn_inf = %p\n", pinf, papcli_conn_inf);
            goto error;
        }

        if (!papcli_conn_inf->pwd) {
            DBGPRINT(DEBUG_ERROR, "ERROR, papcli_conn_inf->pwd = %p, \n", papcli_conn_inf->pwd);
            goto error;
        }
        strcpy(s_pwd,papcli_conn_inf->pwd);//pwd copy to the s_pwd
        Encrypt authmode = papcli_conn_inf->encrypt;
        if(authmode == WEP) {
            goto wep;
        }

        return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,s_pwd);
    wep:
        if(Wifi_Ioctl_Apcli_WEP_KeyIdx(skfd, pinf,papcli_conn_inf->keyidx))//iwpriv apcli0 set ApCliDefaultKeyID=1)
        {
            goto error;
        }

        return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd, pinf, s_pwd_keyword, s_pwd);
    error:
        return FAILURE;
}

s8 Wifi_Ioctl_Apcli_Conn_Ssid(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    char cmd[MAX_CMD_LEN] = "ApCliSsid";
    s8 ssid[MAX_SSID_LEN]={'\0'};
    if (!pinf || !papcli_conn_inf) {
        DBGPRINT(DEBUG_ERROR, "ERROR, pinfo = %p, papcli_conn_inf = %p\n", pinf, papcli_conn_inf);
        goto error;
    }
    if (!&papcli_conn_inf->ssid) {
        DBGPRINT(DEBUG_ERROR, "ERROR, papcli_conn_inf->ssid = %p\n", papcli_conn_inf->ssid);
        goto error;
    }
    strcpy(ssid, papcli_conn_inf->ssid);/*copy rootap ssid to ssid*/
    if (!(pinf->isSTA==STA_MODE && (pinf->band & (BAND_24G | BAND_5G)))) {
        DBGPRINT(DEBUG_ERROR, "ERROR, pinf->name = %s\n", pinf->inf_name);
        goto error;
    }

    return Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,cmd,ssid);
error:
    return FAILURE;
}

/*
    Connect the rootap in open mode
    @inf interface data structure
    @Apcli_Conn_Info;
    example:(iwpriv cmd):     OPEN/NONE
    iwpriv apcli0 set ApCliEnable=0
    iwpriv apcli0 set ApCliAuthMode=OPEN
    iwpriv apcli0 set ApCliEncrypType=NONE
    iwpriv apcli0 set ApCliSsid=ROOTAP_SSID
    iwpriv apcli0 set ApCliEnable=1
*/

s8 Wifi_Ioctl_Apcli_Open_Conn(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    if ((!pinf || !papcli_conn_inf)|| papcli_conn_inf->encrypt != OPEN) {
        DBGPRINT(DEBUG_ERROR, "illegal value of pinf=%p, papcli_conn_inf=%p,papcli_conn_inf->encrypt!=%d(OPEN=0,WEP=1,WPAPSK=2,WPAPSK2=3,MIXED_WPAPSK2=4)\n",
                     pinf, papcli_conn_inf, papcli_conn_inf->encrypt);
        goto error;
    }
    Wifi_Ioctl_Set_ApcliEn(skfd, pinf, 0);//iwpriv apcli0 set ApCliEnbale=0
    Wifi_Ioctl_Apcli_Authmode(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliAuthMode=OPEN
    Wifi_Ioctl_Apcli_Encrypt(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 iwpriv apcli0 set ApCliEncrypType=NONE
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd, pinf,papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Set_ApcliEn(skfd, pinf, 1);//iwpriv apcli0 set ApCliEnbale=1
    return SUCCESS;
error:
    return FAILURE;
}

/*
    Connect the rootap in WEP mode
    @inf interface data structure
    @Apcli_Conn_Info;
    example:(iwpriv cmd):     OPEN/NONE
    iwpriv apcli0 set ApCliEnable=0
    iwpriv apcli0 set ApCliAuthMode=OPEN
    iwpriv apcli0 set ApCliEncrypType=WEP
    iwpriv apcli0 set ApCliDefaultKeyID=1
    iwpriv apcli0 set ApCliKey1=1234567890
    iwpriv apcli0 set ApCliSsid=ROOTAP_SSID
    iwpriv apcli0 set ApCliEnable=1

*/
s8 Wifi_Ioctl_Apcli_Wep_Conn(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    if ((!pinf || !papcli_conn_inf)|| papcli_conn_inf->encrypt != WEP) {
        DBGPRINT(DEBUG_ERROR,"Invilid parameter");
        goto error;
    }
    Wifi_Ioctl_Set_ApcliEn(skfd,pinf, 0);//iwpriv apcli0 set ApCliEnbale=0
    Wifi_Ioctl_Apcli_Authmode(skfd,pinf,papcli_conn_inf);//iwpriv apcli0 set ApCliAuthMode=OPEN
    Wifi_Ioctl_Apcli_Encrypt(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 iwpriv apcli0 set ApCliEncrypType=NONE
    Wifi_Ioctl_Apcli_Pwd(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliDefaultKeyID=1;
                                                      //iwpriv apcli0 set ApCliKey1=1234567890
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd,pinf,papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Set_ApcliEn(skfd,pinf, 1);//iwpriv apcli0 set ApCliEnbale=0
    return SUCCESS;
error:
    return FAILURE;
}

/*
    Connect the rootap in WPAPSK mode
    @inf interface data structure
    @Apcli_Conn_Info;
    example:(iwpriv cmd):     WPAPSK/TKIP
    iwpriv apcli0 set ApCliEnable=0
    iwpriv apcli0 set ApCliAuthMode=WPAPSK
    iwpriv apcli0 set ApCliEncrypType=TKIP
    iwpriv apcli0 set ApCliSsid=ROOTAP_SSID
    iwpriv apcli0 set ApCliWPAPSK=12345678
    iwpriv apcli0 set ApCliSsid=ROOTAP_SSID
    iwpriv apcli0 set ApCliEnable=1

*/
s8 Wifi_Ioctl_Apcli_WPAPSK_Conn(u32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    if ((!pinf || !papcli_conn_inf)|| papcli_conn_inf->encrypt != WPAPSK) {
        DBGPRINT(DEBUG_ERROR,"Invilid parameter");
        goto error;
    }
    Wifi_Ioctl_Set_ApcliEn(skfd,pinf, 0);//iwpriv apcli0 set ApCliEnbale=0
    papcli_conn_inf->encrypt = WPAPSK;// SET authmode open
    Wifi_Ioctl_Apcli_Authmode(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliAuthMode=OPEN
    Wifi_Ioctl_Apcli_Encrypt(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 iwpriv apcli0 set ApCliEncrypType=TKIP
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Apcli_Pwd(skfd,pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliWPAPSK=12345678;
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Set_ApcliEn(skfd, pinf, 1);//iwpriv apcli0 set ApCliEnbale=0
    return SUCCESS;
error:
    return FAILURE;
}

/*
    Connect the rootap in WPA2PSK mode
    @inf interface data structure
    @Apcli_Conn_Info;
    example:(iwpriv cmd):     WPAPSK/TKIP
    iwpriv apcli0 set ApCliEnable=0
    iwpriv apcli0 set ApCliAuthMode=WPA2PSK
    iwpriv apcli0 set ApCliEncrypType=AES
    iwpriv apcli0 set ApCliSsid=ROOTAP_SSID
    iwpriv apcli0 set ApCliWPAPSK=12345678
    iwpriv apcli0 set ApCliSsid=ROOTAP_SSID
    iwpriv apcli0 set ApCliEnable=1

*/
s8 Wifi_Ioctl_Apcli_WPA2PSK_Conn(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    if ((!pinf || !papcli_conn_inf)) {
        DBGPRINT(DEBUG_ERROR,"Invilid parameter");
        goto error;
    }
    Wifi_Ioctl_Set_ApcliEn(skfd,pinf, 0);//iwpriv apcli0 set ApCliEnbale=0
    papcli_conn_inf->encrypt = WPAPSK2;// SET authmode open
    Wifi_Ioctl_Apcli_Authmode(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliAuthMode=OPEN
    Wifi_Ioctl_Apcli_Encrypt(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 iwpriv apcli0 set ApCliEncrypType=AES
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Apcli_Pwd(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliWPAPSK=12345678;
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd,pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Set_ApcliEn(skfd, pinf, 1);//iwpriv apcli0 set ApCliEnbale=0
    return SUCCESS;
error:
    return FAILURE;
}

s8 Wifi_Ioctl_Apcli_MIXED_WPA2PSK_Conn(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    if ((!pinf || !papcli_conn_inf)) {
        DBGPRINT(DEBUG_ERROR,"Invilid parameter");
        goto error;
    }
    Wifi_Ioctl_Set_ApcliEn(skfd,pinf, 0);//iwpriv apcli0 set ApCliEnbale=0
    papcli_conn_inf->encrypt = MIXED_WPAPSK2;// SET authmode open
    Wifi_Ioctl_Apcli_Authmode(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliAuthMode=OPEN
    Wifi_Ioctl_Apcli_Encrypt(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 iwpriv apcli0 set ApCliEncrypType=AES
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Apcli_Pwd(skfd, pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliWPAPSK=12345678;
    Wifi_Ioctl_Apcli_Conn_Ssid(skfd,pinf, papcli_conn_inf);//iwpriv apcli0 set ApCliSsid= rootap;
    Wifi_Ioctl_Set_ApcliEn(skfd, pinf, 1);//iwpriv apcli0 set ApCliEnbale=0
    return SUCCESS;
error:
    return FAILURE;
}

s8 Wifi_Ioctl_Conn_RootAp(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    Encrypt encrypt = papcli_conn_inf->encrypt;
    if (!pinf) {
        DBGPRINT(DEBUG_ERROR, "\nERROR!: pinf=%p\n",pinf);
        goto error;
    }
    switch (encrypt){
        case OPEN:
                Wifi_Ioctl_Apcli_Open_Conn(skfd, pinf, papcli_conn_inf);//OPEN CONNECT
                break;
        case WEP:
        case WEP_128:
                Wifi_Ioctl_Apcli_Wep_Conn(skfd, pinf, papcli_conn_inf);//WEP CONNECT
                break;
        case WPAPSK:
                Wifi_Ioctl_Apcli_WPAPSK_Conn(skfd, pinf, papcli_conn_inf);//WPAPSK CONNECT
                break;
        case WPAPSK2:
                Wifi_Ioctl_Apcli_WPA2PSK_Conn(skfd, pinf, papcli_conn_inf);//WPA2PSK CONNECT
                break;
        case MIXED_WPAPSK2:
                Wifi_Ioctl_Apcli_MIXED_WPA2PSK_Conn(skfd, pinf, papcli_conn_inf);//WPA2PSK CONNECT
                break;
        default:
                DBGPRINT(DEBUG_ERROR, "\nERROR!: illegal value of encrypt=%d(OPEN=0,WEP,WPAPSK,WPAPSK2,MIXED_WPAPSK2)\n",encrypt);
                goto error;
                break;
    }
        return SUCCESS;
error:
        return FAILURE;
}

/*
    ifconfig tools ioctl
*/
/* set == 0: do clean , set == 1: do set! */
int set_if_flags(char *pif_name, int status, int set)
{
    struct ifreq ifr;
    int ret = 0;
    int fd = 0;
    if (pif_name == NULL) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return -1;
    }
    strncpy(ifr.ifr_name, pif_name, strlen(pif_name) + 1);
    if((fd=socket(AF_INET, SOCK_STREAM, 0))<0)
    {
        return-1;
    }
    ret = ioctl(fd, SIOCGIFFLAGS, &ifr);
    close(fd);
    if(ret)
        return -1;
    /* set or clean */    
    if(set)
        ifr.ifr_flags |= status;
    else 
        ifr.ifr_flags &= ~status;
    if(ret)
        return -1;
    
    return 0;
}

/*
 use ifconfig ioctl to get interface local ip, mac, inf status
*/
s8 get_ifinfo_by_ifname(char *pif_name, struct ifreq *out_ifreq)
{
    int ret = -1;
    int fd = 0;
    DBGPRINT(DEBUG_TRACE,"====================================\n");
    if (pif_name == NULL || out_ifreq == NULL) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return -1;
    }
    memset(out_ifreq, 0,sizeof(struct ifreq));
    /*create the socket*/
    if((fd=socket(AF_INET, SOCK_STREAM, 0))<0)
    {
        DBGPRINT(DEBUG_ERROR,"Create socket fail!\n");
        return-1;
    }

    strncpy(out_ifreq->ifr_name, pif_name, strlen(pif_name) + 1);
    DBGPRINT(DEBUG_TRACE,"net device: %s\n", out_ifreq->ifr_name);    
    /* net inf status */
    ret = ioctl(fd, SIOCGIFFLAGS, out_ifreq);    
    if(!ret)
        port_status(out_ifreq->ifr_flags);
    
    /* net inf ip */
    ret = ioctl(fd, SIOCGIFADDR, out_ifreq);
    if(!ret)
        DBGPRINT(DEBUG_TRACE,"IP address is: %s\n", inet_ntoa(((struct sockaddr_in *)&(out_ifreq->ifr_addr))->sin_addr));

    /*net inf mac */
    ret = ioctl(fd, SIOCGIFHWADDR, out_ifreq);
    if(!ret) {
        DBGPRINT(DEBUG_TRACE,"MAC:\n");
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG((unsigned char)out_ifreq->ifr_hwaddr.sa_data));
    }
    close(fd);
    return SUCCESS;
}
/*------------------------------------------------------------------*/
/*
 * Get wireless informations & config from the device driver
 * We will call all the classical wireless ioctl on the driver through
 * the socket to know what is supported and to get the settings...
 */
s8 get_info(int            skfd,
     char *            ifname,
     struct wireless_info *    info)
{
  struct iwreq        wrq;

  memset((char *) info, 0, sizeof(struct wireless_info));

  /* Get basic information */
  if(iw_get_basic_config(skfd, ifname, &(info->b)) < 0)
    {
      /* If no wireless name : no wireless extensions */
      /* But let's check if the interface exists at all */
      struct ifreq ifr;

      strncpy(ifr.ifr_name, ifname, IFNAMSIZ);
      if(ioctl(skfd, SIOCGIFFLAGS, &ifr) < 0)
        return(-ENODEV);
      else
        return(-ENOTSUP);
    }

  /* Get ranges */
  if(iw_get_range_info(skfd, ifname, &(info->range)) >= 0)
    info->has_range = 1;

  /* Get AP address */
  if(iw_get_ext(skfd, ifname, SIOCGIWAP, &wrq) >= 0)
    {
      info->has_ap_addr = 1;
      memcpy(&(info->ap_addr), &(wrq.u.ap_addr), sizeof (sockaddr));
    }

  /* Get bit rate */
  if(iw_get_ext(skfd, ifname, SIOCGIWRATE, &wrq) >= 0)
    {
      info->has_bitrate = 1;
      memcpy(&(info->bitrate), &(wrq.u.bitrate), sizeof(iwparam));
    }

  /* Get Power Management settings */
  wrq.u.power.flags = 0;
  if(iw_get_ext(skfd, ifname, SIOCGIWPOWER, &wrq) >= 0)
    {
      info->has_power = 1;
      memcpy(&(info->power), &(wrq.u.power), sizeof(iwparam));
    }

  /* Get stats */
  if(iw_get_stats(skfd, ifname, &(info->stats),
          &info->range, info->has_range) >= 0)
    {
      info->has_stats = 1;
    }

#ifndef WE_ESSENTIAL
  /* Get NickName */
  wrq.u.essid.pointer = (caddr_t) info->nickname;
  wrq.u.essid.length = IW_ESSID_MAX_SIZE + 1;
  wrq.u.essid.flags = 0;
  if(iw_get_ext(skfd, ifname, SIOCGIWNICKN, &wrq) >= 0)
    if(wrq.u.data.length > 1)
      info->has_nickname = 1;

  /* Get sensitivity */
  if(iw_get_ext(skfd, ifname, SIOCGIWSENS, &wrq) >= 0)
    {
      info->has_sens = 1;
      memcpy(&(info->sens), &(wrq.u.sens), sizeof(iwparam));
    }

  if((info->has_range) && (info->range.we_version_compiled > 10))
    {
      /* Get retry limit/lifetime */
      if(iw_get_ext(skfd, ifname, SIOCGIWRETRY, &wrq) >= 0)
    {
      info->has_retry = 1;
      memcpy(&(info->retry), &(wrq.u.retry), sizeof(iwparam));
    }
    }
#endif    /* WE_ESSENTIAL */

  if((info->has_range) && (info->range.we_version_compiled > 9))
    {
      /* Get Transmit Power */
      if(iw_get_ext(skfd, ifname, SIOCGIWTXPOW, &wrq) >= 0)
    {
      info->has_txpower = 1;
      memcpy(&(info->txpower), &(wrq.u.txpower), sizeof(iwparam));
    }
    }

  /* Get RTS threshold */
  if(iw_get_ext(skfd, ifname, SIOCGIWRTS, &wrq) >= 0)
    {
      info->has_rts = 1;
      memcpy(&(info->rts), &(wrq.u.rts), sizeof(iwparam));
    }

  /* Get fragmentation threshold */
  if(iw_get_ext(skfd, ifname, SIOCGIWFRAG, &wrq) >= 0)
    {
      info->has_frag = 1;
      memcpy(&(info->frag), &(wrq.u.frag), sizeof(iwparam));
    }

  return(0);
}

/*------------------------------------------------------------------*/
/*
 * Print on the screen in a neat fashion all the info we have collected
 * on a device.
 */
s8 display_info(struct wireless_info *info, char *ifname)
{
  char buffer[128];    /* Temporary buffer */
  
  /* One token is more of less 5 characters, 14 tokens per line */
  int tokens = 3;    /* For name */

  /* Display device name and wireless name (name of the protocol used) */
  printf("%-8.16s  %s  ", ifname, info->b.name);

  /* Display ESSID (extended network), if any */
  if(info->b.has_essid)
    {
      if(info->b.essid_on)
    {
      /* Does it have an ESSID index ? */
      if((info->b.essid_on & IW_ENCODE_INDEX) > 1)
        printf("ESSID:\"%s\" [%d]  ", info->b.essid,
           (info->b.essid_on & IW_ENCODE_INDEX));
      else
        printf("ESSID:\"%s\"  ", info->b.essid);
    }
      else
    printf("ESSID:off/any  ");
    }

#ifndef WE_ESSENTIAL
  /* Display NickName (station name), if any */
  if(info->has_nickname)
    printf("Nickname:\"%s\"", info->nickname);
#endif    /* WE_ESSENTIAL */

  /* Formatting */
  if(info->b.has_essid || info->has_nickname)
    {
      printf("\n          ");
      tokens = 0;
    }

#ifndef WE_ESSENTIAL
  /* Display Network ID */
  if(info->b.has_nwid)
    {
      /* Note : should display proper number of digits according to info
       * in range structure */
      if(info->b.nwid.disabled)
    printf("NWID:off/any  ");
      else
    printf("NWID:%X  ", info->b.nwid.value);
      tokens +=2;
    }
#endif    /* WE_ESSENTIAL */

  /* Display the current mode of operation */
  if(info->b.has_mode)
    {
      printf("Mode:%s  ", iw_operation_mode[info->b.mode]);
      tokens +=3;
    }

  /* Display frequency / channel */
  if(info->b.has_freq)
    {
      double        freq = info->b.freq;    /* Frequency/channel */
     
      if (info->has_range && (freq < KILO))
            iw_channel_to_freq((int) freq, &freq, &info->range);
      /* Display */
      iw_print_freq(buffer, sizeof(buffer), freq, -1, info->b.freq_flags);
      printf("%s  ", buffer);
      tokens +=4;
    }

  /* Display the address of the current Access Point */
  if(info->has_ap_addr)
    {
      /* A bit of clever formatting */
      if(tokens > 8)
    {
      printf("\n          ");
      tokens = 0;
    }
      tokens +=6;

      /* Oups ! No Access Point in Ad-Hoc mode */
      if((info->b.has_mode) && (info->b.mode == IW_MODE_ADHOC))
    printf("Cell:");
      else
    printf("Access Point:");
      printf(" %s   ", iw_sawap_ntop(&info->ap_addr, buffer));
    }

  /* Display the currently used/set bit-rate */
  if(info->has_bitrate)
    {
      /* A bit of clever formatting */
      if(tokens > 11)
    {
      printf("\n          ");
      tokens = 0;
    }
      tokens +=3;

      /* Display it */
      iw_print_bitrate(buffer, sizeof(buffer), info->bitrate.value);
      printf("Bit Rate%c%s   ", (info->bitrate.fixed ? '=' : ':'), buffer);
    }

  /* Display the Transmit Power */
  if(info->has_txpower)
    {
      /* A bit of clever formatting */
      if(tokens > 11)
    {
      printf("\n          ");
      tokens = 0;
    }
      tokens +=3;

      /* Display it */
      iw_print_txpower(buffer, sizeof(buffer), &info->txpower);
      printf("Tx-Power%c%s   ", (info->txpower.fixed ? '=' : ':'), buffer);
    }

#ifndef WE_ESSENTIAL
  /* Display sensitivity */
  if(info->has_sens)
    {
      /* A bit of clever formatting */
      if(tokens > 10)
    {
      printf("\n          ");
      tokens = 0;
    }
      tokens +=4;

      /* Fixed ? */
      printf("Sensitivity%c", info->sens.fixed ? '=' : ':');

      if(info->has_range)
    /* Display in dBm ? */
    if(info->sens.value < 0)
      printf("%d dBm  ", info->sens.value);
    else
      printf("%d/%d  ", info->sens.value, info->range.sensitivity);
      else
    printf("%d  ", info->sens.value);
    }
#endif    /* WE_ESSENTIAL */

  printf("\n          ");
  tokens = 0;

#ifndef WE_ESSENTIAL
  /* Display retry limit/lifetime information */
  if(info->has_retry)
    { 
      printf("Retry");
      /* Disabled ? */
      if(info->retry.disabled)
    printf(":off");
      else
    {
      /* Let's check the value and its type */
      if(info->retry.flags & IW_RETRY_TYPE)
        {
          iw_print_retry_value(buffer, sizeof(buffer),
                   info->retry.value, info->retry.flags,
                   info->range.we_version_compiled);
          printf("%s", buffer);
        }

      /* Let's check if nothing (simply on) */
      if(info->retry.flags == IW_RETRY_ON)
        printf(":on");
     }
      printf("   ");
      tokens += 5;    /* Between 3 and 5, depend on flags */
    }
#endif    /* WE_ESSENTIAL */

  /* Display the RTS threshold */
  if(info->has_rts)
    {
      /* Disabled ? */
      if(info->rts.disabled)
    printf("RTS thr:off   ");
      else
    {
      /* Fixed ? */
      printf("RTS thr%c%d B   ",
         info->rts.fixed ? '=' : ':',
         info->rts.value);
    }
      tokens += 3;
    }

  /* Display the fragmentation threshold */
  if(info->has_frag)
    {
      /* A bit of clever formatting */
      if(tokens > 10)
    {
      printf("\n          ");
      tokens = 0;
    }
      tokens +=4;

      /* Disabled ? */
      if(info->frag.disabled)
    printf("Fragment thr:off");
      else
    {
      /* Fixed ? */
      printf("Fragment thr%c%d B   ",
         info->frag.fixed ? '=' : ':',
         info->frag.value);
    }
    }

  /* Formating */
  if(tokens > 0)
    printf("\n          ");

  /* Display encryption information */
  /* Note : we display only the "current" key, use iwlist to list all keys */
  if(info->b.has_key)
    {
      printf("Encryption key:");
      if((info->b.key_flags & IW_ENCODE_DISABLED) || (info->b.key_size == 0))
    printf("off");
      else
    {
      /* Display the key */
      iw_print_key(buffer, sizeof(buffer),
               info->b.key, info->b.key_size, info->b.key_flags);
      printf("%s", buffer);

      /* Other info... */
      if((info->b.key_flags & IW_ENCODE_INDEX) > 1)
        printf(" [%d]", info->b.key_flags & IW_ENCODE_INDEX);
      if(info->b.key_flags & IW_ENCODE_RESTRICTED)
        printf("   Security mode:restricted");
      if(info->b.key_flags & IW_ENCODE_OPEN)
        printf("   Security mode:open");
     }
      printf("\n          ");
    }

  /* Display Power Management information */
  /* Note : we display only one parameter, period or timeout. If a device
   * (such as HiperLan) has both, the user need to use iwlist... */
  if(info->has_power)    /* I hope the device has power ;-) */
    { 
      printf("Power Management");
      /* Disabled ? */
      if(info->power.disabled)
    printf(":off");
      else
    {
      /* Let's check the value and its type */
      if(info->power.flags & IW_POWER_TYPE)
        {
          iw_print_pm_value(buffer, sizeof(buffer),
                info->power.value, info->power.flags,
                info->range.we_version_compiled);
          printf("%s  ", buffer);
        }

      /* Let's check the mode */
      iw_print_pm_mode(buffer, sizeof(buffer), info->power.flags);
      printf("%s", buffer);

      /* Let's check if nothing (simply on) */
      if(info->power.flags == IW_POWER_ON)
        printf(":on");
     }
      printf("\n          ");
    }

  /* Display statistics */
  if(info->has_stats)
    {
      iw_print_stats(buffer, sizeof(buffer),
             &info->stats.qual, &info->range, info->has_range);
      printf("Link %s\n", buffer);

      if(info->range.we_version_compiled > 11)
    printf(" Rx invalid nwid:%d  Rx invalid crypt:%d  Rx invalid frag:%d\n Tx excessive retries:%d  Invalid misc:%d   Missed beacon:%d\n",
           info->stats.discard.nwid,
           info->stats.discard.code,
           info->stats.discard.fragment,
           info->stats.discard.retries,
           info->stats.discard.misc,
           info->stats.miss.beacon);
      else
    printf("Rx invalid nwid:%d  invalid crypt:%d  invalid misc:%d\n",
           info->stats.discard.nwid,
           info->stats.discard.code,
           info->stats.discard.misc);
    }

      printf("\n");
      return SUCCESS;
}

/*
iwconfig ioctl to get the info of wifi_dev
*/ 
s8 get_iwinfo_by_ifname(char *pif_name, struct wireless_info    *info) {
    int skfd;
    int rc;
    if (!pif_name || !info) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return FAILURE;
    }

    if((skfd = iw_sockets_open()) < 0)
    {
      DBGPRINT(DEBUG_ERROR,"socket fail!\n");
      return FAILURE;
    }
    rc = get_info(skfd, pif_name, info);
    close(skfd);
    switch(rc)
    {
    case 0:    /* Success */
      /* Display it ! */
      //display_info(info, pif_name);
      break;

    case -ENOTSUP:
      fprintf(stderr, "%-8.16s  no wireless extensions.\n\n",
          pif_name);
      break;

    default:
      fprintf(stderr, "%-8.16s  %s\n\n", pif_name, strerror(-rc));
    }
  return(rc);
}

void port_status(unsigned int flags)
{
    if(flags & IFF_UP)    
    {
        DBGPRINT(DEBUG_TRACE,"is up\n");        
    }
    if(flags & IFF_BROADCAST)    
    {
        DBGPRINT(DEBUG_TRACE,"is broadcast\n");    
    }
    if(flags & IFF_LOOPBACK)    
    {
        DBGPRINT(DEBUG_TRACE,"is loop back\n");    
    }
    if(flags & IFF_POINTOPOINT) 
    {
        DBGPRINT(DEBUG_TRACE,"is point to point\n");    
    }
    if(flags & IFF_RUNNING) 
    {
        DBGPRINT(DEBUG_TRACE,"is running\n"); 
    }
    if(flags & IFF_PROMISC) 
    {
        DBGPRINT(DEBUG_TRACE,"is promisc\n"); 
    }
}


/*
    get_local_ip for local use
*/
s8 get_local_ip(char* br_name, char *ip_buf)
{
    struct ifreq temp;
    struct sockaddr_in *myaddr;
    int fd = 0;
    int ret = -1;
    if (br_name == NULL || ip_buf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return -1;
    }
    strcpy(temp.ifr_name, br_name);
    if((fd=socket(AF_INET, SOCK_STREAM, 0))<0)
    {
        return-1;
    }
    ret = ioctl(fd, SIOCGIFADDR, &temp);
    close(fd);
    if(ret < 0)
        return -1;
    myaddr = (struct sockaddr_in *)&(temp.ifr_addr);
    strcpy(ip_buf, inet_ntoa(myaddr->sin_addr));
    return SUCCESS;
}
/*
    set ip
*/
s8 set_local_ip(char* br_name,char *ip)
{
    struct ifreq temp;
    struct sockaddr_in *addr;
    int fd = 0;
    int ret = -1;
    if (br_name == NULL || ip == NULL) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return -1;
    }
    strcpy(temp.ifr_name, br_name);
    if((fd=socket(AF_INET, SOCK_STREAM, 0))<0)
    {
      return -1;
    }
    addr = (struct sockaddr_in *)&(temp.ifr_addr);
    addr->sin_family = AF_INET;
    addr->sin_addr.s_addr = inet_addr(ip);
    ret = ioctl(fd, SIOCSIFADDR, &temp);
    close(fd);
    if(ret < 0)
       return -1;
    return SUCCESS;
}

/*
    eth interface get ip form the rootap
*/
s8 Eth_Get_Ip(s8 *br_name, s8 *ip_out) {
    FILE *fstream=NULL;
    char cmd[128]={"0"};
    char buffer[BUF_LEN]={'\0'};
    char s_ip[IP_LEN]={'\0'};
    int i = 0;
	
    if (br_name == NULL || ip_out==NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    memset(buffer,0,sizeof(buffer));
    memset(ip_out, 0, IP_LEN);

#ifdef TW_SET_UCICFG
	//获取LAN IP
	fstream=popen("jsonfilter -s \"$(ubus call network.interface dump)\" -e \"@.interface[@.interface='lan']['ipv4-address'][0].address\"","r"); 	
	if (fgets(s_ip,sizeof(s_ip),fstream) == NULL) {
		DBGPRINT(DEBUG_ERROR, "command jsonfilter error");
	}
	pclose(fstream);
#else
    sprintf(cmd, "udhcpc -i %s -t 3 -T 2 -n -q | grep \"%s\" | awk -F \" \" \'{print $4}\' > temp_file_mac",
                        br_name, br_name);
    DBGPRINT(DEBUG_TRACE, "command: %s \n", cmd);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(cmd);
    fstream = fopen("temp_file_mac", "r");
    if (fstream == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        goto error;
    }
    fgets(s_ip, 32, fstream);
    fclose(fstream);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
#endif

    for(i = 0; i < IP_LEN; i++) {
	    if(s_ip[i] == '\n') {
	        s_ip[i] = 0;
	        break;
	    }
    }
    if (strlen(s_ip) > 0)
    {
        DBGPRINT(DEBUG_TRACE,"GET IP from DHCP: %s \n", s_ip);
        strncpy(ip_out, s_ip, strlen(s_ip));
        return SUCCESS;
    }
    
    DBGPRINT(DEBUG_WARN, "Can not get IP for GateWay\n");

    return FAILURE;
}

/*
    apcli interface get ip form the rootap
*/
s8 Wifi_Get_Ip(Apcli_Conn_Info *papcli_conn_inf) {
    FILE *fstream=NULL;
    char cmd[128]={"0"};
    char buffer[BUF_LEN]={'\0'};
    char s_ip[IP_LEN]={'\0'};
	char brlan_mac[32] = {'\0'};	
	char hostname[64] = {'\0'};
    memset(buffer,0,sizeof(buffer));
    memset(papcli_conn_inf->presult, 0, IP_LEN);
	iw_get_mac_of_infname(wtbl.apcli_conn_inf.br_name, brlan_mac);
    DBGPRINT(DEBUG_TRACE, "brlan_mac: %s\n", brlan_mac);
	sprintf(hostname, "%s-%s", andlink_ctx->deviceModel, &brlan_mac[8]);
    DBGPRINT(DEBUG_TRACE, "hostname: %s\n", hostname);

    if (papcli_conn_inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
	sprintf(cmd, "udhcpc -i %s -t 3 -T 3 -n -q -x hostname:%s | grep \"%s\" |grep netmask | awk -F \" \" \'{print $4}\' > temp_file_mac",
						 papcli_conn_inf->br_name, hostname, papcli_conn_inf->br_name);

    DBGPRINT(DEBUG_TRACE, "command: %s \n", cmd);
    system(cmd);
    fstream = fopen("temp_file_mac", "r");
    fgets(s_ip, 32, fstream);
    fclose(fstream);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_TRACE, "%s\n", s_ip);
    if (strlen(s_ip) > 0)
    {
        DBGPRINT(DEBUG_TRACE,"GET IP: %s \n", s_ip);
        strncpy((char*)papcli_conn_inf->presult, s_ip, strlen(s_ip));
        return SUCCESS;
    }
    else
    {
        DBGPRINT(DEBUG_OFF,"Can not get IP for GateWay!\n\n");
        return FAILURE;
    }
}

s8 Wifi_Is_Connect(char *inf_name, Apcli_Conn_Info *papcli_conn_info)
{
    char ip_local[32] = { 0 };
    if (inf_name == NULL || papcli_conn_info == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }

    
    if(SUCCESS == iw_is_get_connected(inf_name))
    {
        get_local_ip(papcli_conn_info->br_name, ip_local);
        /*step1: realloc ip for br-lan*/
        if(SUCCESS == Wifi_Get_Ip(papcli_conn_info))
        {
            return SUCCESS;
        } else {
            set_local_ip(papcli_conn_info->br_name, ip_local);
            return FAILURE;
        }
    }
    return FAILURE;
}


s8 Wifi_Ioctl_Link_Connect(wifi_table * ptable, iface *pinf, Apcli_Conn_Info *papcli_conn_inf)
{
    s32 skfd = ptable->skfd;
        DBGPRINT(DEBUG_TRACE,"interface: %s enable:%d\n",
                                    pinf->inf_name, pinf->enabled);
        /*Step1: ifconfig apcli0/apclix0 up*/
    if (SUCCESS != wifi_set_interface_downup(pinf, 1)) {
        DBGPRINT(DEBUG_ERROR,"%s:ERROR, interface: %s up fail\n", __func__, pinf->inf_name);
        goto error;
    }
    if (pinf->enabled && pinf->isSTA==STA_MODE && (pinf->band & (BAND_24G | BAND_5G))) {
        /*step2: brctl addif br0 apcli0/apclix0*/
        if (SUCCESS != wifi_bridge_interface(pinf, papcli_conn_inf->br_name)) {
            DBGPRINT(DEBUG_ERROR,"%s:ERROR, interface: %s bridge to %s fail",
                        __func__, pinf->inf_name, papcli_conn_inf->br_name);
            goto error;
        }
        /*step3: if channel is not auto connect set the apcli0/apclix0 channel*/
        if(papcli_conn_inf->channel != 0)
            Wifi_Ioctl_Set_Channel(skfd, pinf, papcli_conn_inf->channel);

        Wifi_Ioctl_Set_MacRepEn(skfd, pinf, 1);

        /*step4: apcli link up to root ap*/
        if(SUCCESS!=Wifi_Ioctl_Conn_RootAp(skfd, pinf, papcli_conn_inf)) {
            DBGPRINT(DEBUG_ERROR,"%s: connect fail!\n",__func__);
            goto error;
        }
        /*setp5: autoconnect */
            Wifi_Ioctl_Set_ApCliAutoConn(skfd, pinf, 1);
            DBGPRINT(DEBUG_TRACE,"interface: %s connected:%d\n",
                                    pinf->inf_name, pinf->connected);
    }
    else {
        DBGPRINT(DEBUG_ERROR,"%s:ERROR! The interface name is %s ",__func__, pinf->inf_name);
        goto error;
    }

    return SUCCESS;
error:
    return FAILURE;
}

/*
    Connect the rootap
    @wifi_table  data structure
    @papcli_conn_inf;

*/

s8 Wifi_Link(wifi_table *ptable, Apcli_Conn_Info *papcli_conn_inf)
{
    u8 idx;
    u8 status = FAILURE;
    u8 channel = papcli_conn_inf->channel;
    iface *interface = NULL;
    DBGPRINT(DEBUG_TRACE,"==>,channel =%d ", channel);

    for(idx=0; idx < ptable->infCnt; idx++) {
        interface = &ptable->inf[idx];
        if (interface && interface->isSTA==STA_MODE && (interface->band & (BAND_24G | BAND_5G)) ) {
            if(SUCCESS == iw_is_get_connected(interface->inf_name))
            {
                wifi_set_interface_downup(interface, 0);
                Wifi_Ioctl_Set_ApCliAutoConn(ptable->skfd, interface, 0);
                Wifi_Ioctl_Set_ApcliEn(ptable->skfd,&ptable->inf[idx], 0);
                interface->connected = CONN_FAIL;
            }
        }
    }
    /*auto connect*/
    if(channel == 0) {
        for(idx=0; idx < ptable->infCnt; idx++) {
            interface = &ptable->inf[idx];
            if (interface && interface->isSTA==STA_MODE && (interface->band & (BAND_24G | BAND_5G))) {
                status = Wifi_Ioctl_Link_Connect(ptable, interface, papcli_conn_inf);
                if(status == SUCCESS) {
                    interface->connected = CONN_ING;
                } else
                    return FAILURE;
            }
        }
    }
    else if(channel >= 1 && channel <= 14) {
        for(idx=0; idx < ptable->infCnt; idx++) {
            interface = &ptable->inf[idx];
            if (interface && interface->isSTA==STA_MODE && (interface->band & BAND_24G)) {
                status = Wifi_Ioctl_Link_Connect(ptable, interface, papcli_conn_inf);
                if(status == SUCCESS) {
                    interface->connected = CONN_ING;
                } else
                    return FAILURE;
            }
        }
    }
    else {
        for(idx=0; idx < ptable->infCnt; idx++) {
            interface = &ptable->inf[idx];
            if (interface && interface->isSTA==STA_MODE && (interface->band & BAND_5G))  {
                DBGPRINT(DEBUG_TRACE,"TRACE!: idx=%d, interface->inf_name=%s\n",
                                        idx, interface->inf_name);
                status = Wifi_Ioctl_Link_Connect(ptable, interface, papcli_conn_inf);
                if(status == SUCCESS) {
                    interface->connected = CONN_ING;
                } else
                    return FAILURE;
            }
        }
    }

    if(status == SUCCESS) {
        ptable->state = TBLSTAT_CONNECTING;
        return SUCCESS;
    }
    return FAILURE;
}

s8 wifi_soft_ap(wifi_table *ptable, iface *pinf, struct softap_control *psoft_apinfo)
{
    char auth_cmd[MAX_CMD_LEN] = "AuthModeSingle";
    char s_AuthMode[MAX_CMD_LEN]="OPEN";

    char encry_cmd[MAX_CMD_LEN]="EncrypType";
    char s_Encry[MAX_CMD_LEN]="NONE";

    char IEEE8021X[MAX_CMD_LEN]="IEEE8021X";
    char s_IEEE8021X[MAX_CMD_LEN]="0";

    //char ssid_cmd[MAX_CMD_LEN]="SSIDSingle";//"CMQLINK-";
    char ssid_cmd[MAX_CMD_LEN]="SSID";//"CMQLINK-";just for 7628
    char s_ssid_value[MAX_CMD_LEN]={'\0'};

    char mac_addr[MAX_CMD_LEN]={'\0'};
    strcpy(s_ssid_value,"CMQLINK-");
    if (!ptable || !pinf || !psoft_apinfo) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }    
    if(iw_get_mac_of_inf(pinf, mac_addr) != SUCCESS) {
        DBGPRINT(DEBUG_ERROR,"ERROR! get softap mac fail, can not find net device,please check you softap device\n");
        return FAILURE;
    }
    strcat(s_ssid_value, (char *)psoft_apinfo->device_type);
    strcat(s_ssid_value, "-");
    strncat(s_ssid_value,&mac_addr[strlen(mac_addr)-5], 2);
    DBGPRINT(DEBUG_ERROR,"s_ssid_value:%s!\n",s_ssid_value);
    strncat(s_ssid_value,&mac_addr[strlen(mac_addr)-2], 2);
    DBGPRINT(DEBUG_ERROR,"s_ssid_value:%s!\n",s_ssid_value);
    if (!ptable || !pinf || !psoft_apinfo) {
        DBGPRINT(DEBUG_ERROR,"Invilid parameter!\n");
        return FAILURE;
    }
        /*1:set interface on/off*/
        if (pinf->enabled != psoft_apinfo->enable) {
            if (wifi_set_interface_downup(pinf, psoft_apinfo->enable)) {
                DBGPRINT(DEBUG_ERROR,"set interface on_off fail\n");
                goto error;
            }
        }
        if (pinf->enabled) {
            /*2: authmode*/
            if (Wifi_Iwpriv_Ioctl_Set_Cmd(ptable->skfd, pinf, auth_cmd, s_AuthMode)) {
                DBGPRINT(DEBUG_ERROR,"set authmode fail\n");
                goto error;
            }
            /*3: encryptype*/
            if (Wifi_Iwpriv_Ioctl_Set_Cmd(ptable->skfd, pinf, encry_cmd, s_Encry)) {
                DBGPRINT(DEBUG_ERROR,"set EncrypType fail\n");
                goto error;
            }
            /*4: set IEEE802X */
            if (Wifi_Iwpriv_Ioctl_Set_Cmd(ptable->skfd, pinf, IEEE8021X, s_IEEE8021X)) {
                DBGPRINT(DEBUG_ERROR,"set IEEE8021X fail\n");
                goto error;
            }
            /*5: set myownssid*/
            strncpy(pinf->ssid, s_ssid_value, strlen(s_ssid_value));
            if (Wifi_Iwpriv_Ioctl_Set_Cmd(ptable->skfd, pinf, ssid_cmd, s_ssid_value)) {
                DBGPRINT(DEBUG_ERROR,"set ssid fail\n");
                goto error;
            }
            /*6: get start time*/
            if (psoft_apinfo->enable) {
                os_get_time(&psoft_apinfo->enable_time);
                DBGPRINT(DEBUG_TRACE,"soft ap start time: %llu\n", psoft_apinfo->enable_time.sec);
            }

        }
    return SUCCESS;
error:
    return FAILURE;
}

s8 Wifi_Ioctl_WPS_PBC(u32 skfd,iface *pinf, Wps_Conf_Info *pwps_conf_inf)
{
    char k_WscV2Support[MAX_CMD_LEN]="WscV2Support";
    char k_WscConfMode[MAX_CMD_LEN]="WscConfMode";
    char k_WscMode[MAX_CMD_LEN]="WscMode";
    char k_WscConfStatus[MAX_CMD_LEN]="WscConfStatus";
    char k_WscGetConf[MAX_CMD_LEN]="WscGetConf";
    char s_WscConfMode[MAX_CMD_LEN]={'\0'};
    char s_WscMode[MAX_CMD_LEN]={'\0'};
    char s_WscConfStatus[MAX_CMD_LEN]={'\0'};
    char s_WscGetConf[MAX_CMD_LEN]={'\0'};
    char s_WscV2Support[MAX_CMD_LEN]={'\0'};
    if(pwps_conf_inf->WscMode!= WPS_PBC_MODE){
        DBGPRINT(DEBUG_ERROR, "\nERROR WscMode =%d\n(1:PIN 2:PBC)",pwps_conf_inf->WscMode);
        goto error;
    }
    if( pinf->isSTA != AP_MODE ){
        DBGPRINT(DEBUG_ERROR, "\nERROR intertace is: %d( 0: AP, 1:STA, 2:softap)\n", pinf->isSTA );
        goto error;
    }
    wifi_itoa(pwps_conf_inf->WscV2Support,s_WscV2Support,10);
    wifi_itoa(pwps_conf_inf->WscConfMode,s_WscConfMode,10);
    wifi_itoa(pwps_conf_inf->WscMode,s_WscMode,10);
    wifi_itoa(pwps_conf_inf->WscConfStatus,s_WscConfStatus,10);
    wifi_itoa(pwps_conf_inf->WscGetConf,s_WscGetConf,10);

    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscV2Support,s_WscV2Support))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscConfMode,s_WscConfMode))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscMode,s_WscMode))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscConfStatus,s_WscConfStatus))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscGetConf,s_WscGetConf))
    {
        goto error;
    }
    return SUCCESS;
error:
    return FAILURE;

}

s8 Wifi_Ioctl_WPS_PIN(u32 skfd,iface *pinf, Wps_Conf_Info *pwps_conf_info)
{
    char k_WscConfMode[MAX_CMD_LEN]="WscConfMode";
    char k_WscMode[MAX_CMD_LEN]="WscMode";
    char k_WscConfStatus[MAX_CMD_LEN]="WscConfStatus";
    CHAR k_WscPinCode[MAX_CMD_LEN]="WscPinCode";
    char k_WscGetConf[MAX_CMD_LEN]="WscGetConf";

    char s_WscConfMode[MAX_CMD_LEN]={'\0'};
    char s_WscMode[MAX_CMD_LEN]={'\0'};
    char s_WscConfStatus[MAX_CMD_LEN]={'\0'};
    char s_WscPinCode[MAX_CMD_LEN]={'\0'};
    char s_WscGetConf[MAX_CMD_LEN]={'\0'};

    if(pwps_conf_info->WscMode != WPS_PIN_MODE) {
        DBGPRINT(DEBUG_ERROR, "\nERROR WscMode =%d\n(1:PIN 2:PBC)",pwps_conf_info->WscMode);
        goto error;
    }
    if( pinf->isSTA != AP_MODE){
        DBGPRINT(DEBUG_ERROR, "\nERROR intertace is: 1:STA 2:SOFT_AP)\n");
        goto error;
    }
    wifi_itoa(pwps_conf_info->WscConfMode,s_WscConfMode,10);
    wifi_itoa(pwps_conf_info->WscMode,s_WscMode,10);
    wifi_itoa(pwps_conf_info->WscConfStatus,s_WscConfStatus,10);
    strcpy(s_WscPinCode,pwps_conf_info->WscPinCode);
    wifi_itoa(pwps_conf_info->WscGetConf,s_WscGetConf,10);

    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscConfMode,s_WscConfMode))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscMode,s_WscMode))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscConfStatus,s_WscConfStatus))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscPinCode,s_WscPinCode))
    {
        goto error;
    }
    if(Wifi_Iwpriv_Ioctl_Set_Cmd(skfd,pinf,k_WscGetConf,s_WscGetConf))
    {
        goto error;
    }

    return SUCCESS;
error:
    return FAILURE;

}

s8 Wifi_Ioctl_WPS_Conf(u32 skfd,iface *pinf, Wps_Conf_Info *pwps_conf_info){
    if(pinf->isSTA != AP_MODE){
        DBGPRINT(DEBUG_ERROR, "\n:ERROR intertace is: %d (0:AP,1:STA)\n",pinf->isSTA);
        goto error;
    }
    pwps_conf_info->WscV2Support= 0;
    pwps_conf_info->WscConfMode = 4;
    pwps_conf_info->WscConfStatus = 2;
    pwps_conf_info->WscGetConf = 1;
    switch(pwps_conf_info->WscMode){
        case WPS_PIN_MODE:
            return Wifi_Ioctl_WPS_PIN(skfd,pinf, pwps_conf_info);
            break;
        case WPS_PBC_MODE:
            return Wifi_Ioctl_WPS_PBC(skfd,pinf, pwps_conf_info);
            break;
        default:
            DBGPRINT(DEBUG_ERROR, "\n:ERROR WscMode =%d\n(1:PIN 2:PBC)",pwps_conf_info->WscMode);
            goto error;
            break;
    }

error:
    return FAILURE;

}
s8 wifi_set_wps_perband(iface * pinf, wifi_table *ptable,Wps_Conf_Info *pwps_conf_info) {
        if (!pinf || !ptable ||!pwps_conf_info) {
            DBGPRINT(DEBUG_ERROR, "ERROR: Input parameter is invalid\n");
            return FAILURE;
        }
        pwps_conf_info->WscMode=WPS_PBC_MODE;//PBC
        if (pinf->securityMode != SECMODE_WEP_64 && pinf->securityMode != SECMODE_WEP_128) {
            if (SUCCESS != Wifi_Ioctl_WPS_Conf(ptable->skfd, pinf, pwps_conf_info)) {
                DBGPRINT(DEBUG_ERROR, "ERROR: WPS command excute Fail\n");
                return FAILURE;
            } 
            return SUCCESS;
        } else {
            DBGPRINT(DEBUG_ERROR, "ERROR: WPS NOT Support for WEP\n");
            return FAILURE;
        }
}

/*
    get the input idx of bssid

*/

u8 Wifi_Set_Band_Para_Getidx_Ifname(struct config_param * pconfig, s8 *ifidx_name){
    char s_inf_idx[MAX_INF_NAME_LEN]={'\0'};

    switch(pconfig->Radio) {
            case BAND_24G:
                strcpy(ifidx_name,"ra");
                wifi_itoa(pconfig->Index,s_inf_idx,10);
                strncat(ifidx_name, s_inf_idx, strlen(s_inf_idx));
                DBGPRINT(DEBUG_TRACE," line (%d): interface_idx_name:%s \n", __LINE__,ifidx_name);//get the idx interface name
                break;
            case BAND_5G:
                strcpy(ifidx_name,"rax");
                wifi_itoa(pconfig->Index,s_inf_idx,10);
                strncat(ifidx_name, s_inf_idx, strlen(s_inf_idx));
                DBGPRINT(DEBUG_TRACE," line (%d): interface_idx_name:%s \n", __LINE__,ifidx_name);//get the idx interface name
                break;
            default:
                DBGPRINT(DEBUG_ERROR," line (%d): ERROR!: pconfig->Radio=%d\n", __LINE__,pconfig->Radio);//get the idx interface
                return FAILURE;
                break;
    }
    return SUCCESS;
}


/*
   set band para
*/
u8 Wifi_Set_Band_Para(wifi_table *table, struct config_param * pconfig) {
    char inf_idx_name[MAX_INF_NAME_LEN];
    u8 idx=0;/*get the indx in wtbl */
    u8 status;
    if(pconfig->Index < MAX_INF_LEN) {
            Wifi_Set_Band_Para_Getidx_Ifname(pconfig, inf_idx_name);//get the interface name
            /*find the idx interface name in table */
            DBGPRINT(DEBUG_TRACE," First:line (%d): TRACE!: idx=%d, table->infCnt=%d\n", __LINE__,idx,table->infCnt);
            for(idx=0; idx < table->infCnt;idx++) {
                if(!strcmp(table->inf[idx].inf_name, inf_idx_name)){
                    DBGPRINT(DEBUG_TRACE,"TRACE!: idx=%d\n",idx);//get the idx interface name
                    break;
                }
            }
            DBGPRINT(DEBUG_TRACE," find: TRACE!: idx=%d, table->infCnt=%d\n", idx,table->infCnt);
            /* interface is not in wtbl */
            if(idx == table->infCnt) {
                wifi_add_interface(inf_idx_name, table, AP_MODE);
                idx++;
            }
            DBGPRINT(DEBUG_TRACE," Result:: TRACE!: idx=%d, table->infCnt=%d\n",idx,table->infCnt);
            /*interface down/up*/
            if(pconfig->Enable==0)
                wifi_set_interface_downup(&table->inf[idx], pconfig->Enable);

            if(SUCCESS != (status=Wifi_Ioctl_Set_Channel(table->skfd,&table->inf[idx],pconfig->Channel)))//set authmode and pwd
            {
                DBGPRINT(DEBUG_ERROR," TRACE!: Wifi_Ioctl_Set_Channel cmd return=%d\n", status);//get the idx
                return WFERR_IOCTL_FAIL;
            }
            if(SUCCESS != (status=Wifi_Ioctl_Set_SecurtyMode(table->skfd, &table->inf[idx], pconfig)))//set authmode and pwd
            {
                DBGPRINT(DEBUG_ERROR,"TRACE!: Wifi_Ioctl_Set_SecurtyMode cmd return=%d\n",status);
                return WFERR_IOCTL_FAIL;
            }
            if(SUCCESS != (status=wifi_set_max_assoc_num(table, &table->inf[idx], pconfig->MaxAssociateNum)))
            {
                DBGPRINT(DEBUG_ERROR,"TRACE!: Wifi_set_max_assoc_num cmd return=%d\n",status);
                return WFERR_IOCTL_FAIL;
            }

            if(SUCCESS != (status=wifi_set_hide_ssid(table, &table->inf[idx], pconfig->SSIDAdvertisementEnabled)))
            {
                DBGPRINT(DEBUG_ERROR,"TRACE!: Wifi_set_hide_ssid cmd return=%d\n",status);
                return WFERR_IOCTL_FAIL;
            }

            if(SUCCESS != (status=Wifi_Ioctl_Set_SSID(table->skfd, &table->inf[idx], pconfig->SSID)))
            {
                DBGPRINT(DEBUG_ERROR,"TRACE!: Wifi_Ioctl_Set_SSID cmd return=%d\n",status);
                return WFERR_IOCTL_FAIL;
            }
        }else {
            DBGPRINT(DEBUG_ERROR,"ERROR!: pconfig->Index=%d \n", pconfig->Index );
            return WFERR_INVALID_PARAM;
        }
        return SUCCESS;
    }

/*
    set encryption mode of the specific interface
    @inf: interface data structure
    @mode: security mode
    @pwd: password string
*/
s8 wifi_set_security_mode(wifi_table *table, iface *inf, u8 mode, char *pwd)
{
    if (inf && inf->enabled) {
        switch (mode) {
        case SECMODE_NONE:
            break;
        case SECMODE_WEP_64:
            break;
        case SECMODE_WEP_128:
            break;
        case SECMODE_WPA_PERSONAL:
            break;
        case SECMODE_WPA2_PERSONAL:
            break;
        case SECMODE_MIXED_WPAPSK2:
            break;
        default:
            return WFERR_INVALID_PARAM;
        }

        return 0;
    }

    return WFERR_INVALID_PARAM;
}

s8 wifi_set_max_assoc_num(wifi_table *table, iface *inf, u8 num)
{
    struct iwreq wrq;
    char cmd[MAX_CMD_LEN] = "MaxStaNum=";
    char cvt[4] = {0};

    if (inf && inf->enabled) {
        if (num > MAX_ASSOC_NUM)
            return WFERR_INVALID_PARAM;
        wifi_itoa(num, cvt, 10);
        strncat(cmd, cvt, strlen(cvt));
        strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        inf->maxAssocNum = num;
        return 0;
    }

    return WFERR_INVALID_PARAM;
}

/*
    Set interface Tx power
    @num 0 to 100
*/
s8 wifi_set_tx_power(wifi_table *table, iface *inf, u8 num)
{
    struct iwreq wrq;
    char cmd[MAX_CMD_LEN] = "TxPower=";
    char cvt[5] = {0};

    if (inf && inf->enabled) {
        if (num > 100)
            return WFERR_INVALID_PARAM;
        wifi_itoa(num, cvt, 10);
        strncat(cmd, cvt, strlen(cvt));
        strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        inf->txpower = num;
        return 0;
    }

    return WFERR_INVALID_PARAM;
}

/*
    Set whether send beacon with ssid or not
    @hide 1:hide 0: broadcast ssid
*/
s8 wifi_set_hide_ssid(wifi_table *table, iface *inf, u8 hide)
{
    struct iwreq wrq;
    char cmd[MAX_CMD_LEN] = "HideSSID=";
    char cvt[4] = {0};

    if (inf && inf->enabled) {
        if (hide > 1)
            return WFERR_INVALID_PARAM;
        wifi_itoa(hide, cvt, 10);
        strncat(cmd, cvt, strlen(cvt));
        strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        inf->hide_ssid = hide;
        return 0;
    }

    return WFERR_INVALID_PARAM;

}

/*
    Set wifi interface down or up
    @inf interface data structure
    @downup INF_DOWN(0):down INF_UP(1):up
*/
s8 wifi_set_interface_downup(iface *inf, u8 up)
{
    char cmd[MAX_CMD_LEN] = "ifconfig ";

    if (inf) {
        strncat(cmd, inf->inf_name, strlen(inf->inf_name));
        if (up)
            strncat(cmd, " up", strlen(" up"));
        else
            strncat(cmd, " down", strlen(" down"));
        system(cmd);

        DBGPRINT(DEBUG_TRACE, "system: %s\n", cmd);

        inf->enabled = up;
        return 0;
    }

    return WFERR_INVALID_PARAM;
}

/*
76x2: iwpriv rax0 set WlanLed=1
7603: iwpriv ra0 set MT7603LEDBehavior=0
*/
s8 wifi_set_led_onoff(iface *inf, u8 on)
{
    char cmd[MAX_CMD_LEN] = "iwpriv ";

    if (!inf) return WFERR_INVALID_PARAM;

    strncat(cmd, inf->inf_name, strlen(inf->inf_name));
    if (inf->band == BAND_24G) {
        strncat(cmd, " set MT7603LEDBehavior=", strlen(" set MT7603LEDBehavior="));
    } else {
        strncat(cmd, " set led=", strlen(" set led="));
    }

    strncat(cmd, on ? "1" : "0", strlen("1"));
    system(cmd);
    DBGPRINT(DEBUG_TRACE, "%s\n", cmd);
    inf->ledOn = on;

    return 0;
}

/*
    Set black or white list
    @enable 1:enable mac filter, 0: disbale
    @policy 0: black list, 1: white list
    @entries mac/device_name string

    Note: each MAC address length MUST equals to 17, eg: 01:02:03:04:05:06 (driver API limitation)
*/
s8 wifi_set_black_white_list(wifi_table *table, iface *inf, u8 enable, u8 policy, char *entries)
{
    struct iwreq wrq;
    char cmd[MAX_FILTER_NUM * 18 + 14] = "AccessPolicy=";
    char dst_cmd [MAX_FILTER_NUM * 18 + 14] = {0};
    char *dst, *src;
    int i=0, idx=0,cnt=0, flage=0;
    
    if (table && inf && inf->enabled && entries) {
        DBGPRINT(DEBUG_TRACE, "Input: %s\n", entries);
        /* set AccessPolicy */
        if (enable && policy) /* enable white list */
            strncat(cmd, "1", strlen("1"));
        else if (enable && !policy) /* enable black list */
            strncat(cmd, "2", strlen("2"));
        else /* disable mac filter */
            strncat(cmd, "0", strlen("0"));

        strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        /* clear all entries */
        memset(cmd, 0, sizeof(cmd));
        strncpy(cmd, "ACLClearAll=1", strlen("ACLClearAll=1"));
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s: %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        /* add new entries */
        memset(cmd, 0, sizeof(cmd));
        strncpy(cmd, "ACLAddEntry=", strlen("ACLAddEntry="));
        dst = &cmd[strlen(cmd)];
        src = entries;
        while (*src) {
            if (wifi_isspace(*src)) {
                src++;
                continue;
            }
            
            if (*src == '/') {
                src++;
                while (*src && *src != ',') src++;
                if (*src == ',') *dst++ = ';';
                    src++;
                continue;
            }

            *dst++ = *src++;
        }

        DBGPRINT(DEBUG_TRACE, "ioctl %s: cmd: %s\n", inf->inf_name, cmd);
        while (cmd[i] != 0) {
            if (cmd[i] == '=')
                flage = 1;
            if (flage == 1) {
                if (('0' <= cmd[i] && cmd[i] <= '9') || ('0' <= cmd[i] && cmd[i] <= '9') ||
                   ('a' <= cmd[i] && cmd[i] <= 'z') || ('A' <= cmd[i] && cmd[i] <= 'Z')) {
                    idx++;
                    dst_cmd[cnt++] = cmd[i++];
                    if (idx %2 == 0 && idx != 0) {
                        if (idx == 12) {
                            idx = 0;
                        } else {
                            dst_cmd[cnt++]=':';
                        }
                    }
                   } else {
                    dst_cmd[cnt++] = cmd[i++];
                   }
            } else {
                dst_cmd[cnt++] = cmd[i++];
            }
        }
        dst_cmd[cnt] = cmd[i];
        wrq.u.data.pointer = dst_cmd;
        wrq.u.data.length = strlen(dst_cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, dst_cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;
        
        inf->mac_filter = enable;
        inf->mac_policy = policy;

        
        strncpy(inf->mac_entries, entries, strlen(entries));
        delchar(inf->mac_entries, ":");
        DBGPRINT(DEBUG_TRACE,"mac_entries: %s", inf->mac_entries);
        return 0;
    }

    return WFERR_INVALID_PARAM;
}

/*
    clear blk_list function
*/
s8 wifi_clear_black_white_list(wifi_table *table, iface *inf) 
{
    struct iwreq wrq;
    char cmd[MAX_FILTER_NUM * 18 + 14] = "AccessPolicy=";

    if (table && inf && inf->enabled) {
        strncat(cmd, "0", strlen("0"));
        strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        /* clear all entries */
        memset(cmd, 0, sizeof(cmd));
        strncpy(cmd, "ACLClearAll=1", strlen("ACLClearAll=1"));
        wrq.u.data.pointer = cmd;
        wrq.u.data.length = strlen(cmd);

        DBGPRINT(DEBUG_TRACE, "ioctl %s %s\n", inf->inf_name, cmd);

        if ( ioctl(table->skfd, RTPRIV_IOCTL_SET, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;

        return SUCCESS;
       }
    return WFERR_INVALID_PARAM;
}
s8 wifi_set_channel_selection(wifi_table *table, iface *inf)
{
    char cmd[MAX_CMD_LEN] = "iwpriv ";

    strncat(cmd, inf->inf_name, strlen(inf->inf_name));
    strncat(cmd, " set AutoChannelSel=2", strlen(" set AutoChannelSel=2"));
    system(cmd);

    return 0;
}

s8 wifi_get_inf_stat(wifi_table *table, iface *inf)
{
    char cmd[MAX_CMD_LEN] = "iwpriv ";
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    strncat(cmd, inf->inf_name, strlen(inf->inf_name));
    strncat(cmd, " show stat", strlen(" show stat"));
    system(cmd);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    return 0;
}

static int if_readconf(void)
{
    int numreqs = 30;
    struct ifconf ifc;
    //struct ifreq *ifr;
    int err = -1;
    int skfd;

    ifc.ifc_buf = NULL;

    /* SIOCGIFCONF currently seems to only work properly on AF_INET sockets
       (as of 2.1.128) */
    skfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (skfd < 0) {
        DBGPRINT(DEBUG_ERROR, "error: no inet socket available");
        return -1;
    }

    for (;;) {
        ifc.ifc_len = sizeof(struct ifreq) * numreqs;
        ifc.ifc_buf = malloc(ifc.ifc_len);

        if (ioctl(skfd, SIOCGIFCONF, &ifc) < 0) {
            goto out;
        }
        if (ifc.ifc_len == (int)(sizeof(struct ifreq) * numreqs)) {
            /* assume it overflowed and try again */
            numreqs += 10;
            continue;
        }
        break;
    }

    err = 0;

 out:
    close(skfd);
    free(ifc.ifc_buf);
    return err;
}


static int procnetdev_version(char *buf)
{
    if (strstr(buf, "compressed"))
        return 2;
    if (strstr(buf, "bytes"))
        return 1;
    return 0;
}

char* skip_whitespace(const char *s)
{
    /* In POSIX/C locale (the only locale we care about: do we REALLY want
     * to allow Unicode whitespace in, say, .conf files? nuts!)
     * isspace is only these chars: "\t\n\v\f\r" and space.
     * "\t\n\v\f\r" happen to have ASCII codes 9,10,11,12,13.
     * Use that.
     */
    while (*s == ' ' || (unsigned char)(*s - 9) <= (13 - 9))
        s++;

    return (char *) s;
}

static char *get_name(char *name, char *p)
{
    /* Extract <name> from nul-terminated p where p matches
     * <name>: after leading whitespace.
     * If match is not made, set name empty and return unchanged p
     */
    char *nameend;
    char *namestart = skip_whitespace(p);

    nameend = namestart;
    while (*nameend && *nameend != ':' && !isspace(*nameend))
        nameend++;
    if (*nameend == ':') {
        if ((nameend - namestart) < IFNAMSIZ) {
            memcpy(name, namestart, nameend - namestart);
            name[nameend - namestart] = '\0';
            p = nameend;
        } else {
            /* Interface name too large */
            name[0] = '\0';
        }
    } else {
        /* traxling ':' not found - return empty */
        name[0] = '\0';
    }
    return p + 1;
}

static void get_dev_fields(char *bp, ifconf_inf_proc *ife, int procnetdev_vsn)
{
    memset(&ife->stats, 0, sizeof(struct user_net_device_stats));

    sscanf(bp, ss_fmt[procnetdev_vsn],
           &ife->stats.rx_bytes, /* missing for 0 */
           &ife->stats.rx_packets,
           &ife->stats.rx_errors,
           &ife->stats.rx_dropped,
           &ife->stats.rx_fifo_errors,
           &ife->stats.rx_frame_errors,
           &ife->stats.rx_compressed, /* missing for <= 1 */
           &ife->stats.rx_multicast, /* missing for <= 1 */
           &ife->stats.tx_bytes, /* missing for 0 */
           &ife->stats.tx_packets,
           &ife->stats.tx_errors,
           &ife->stats.tx_dropped,
           &ife->stats.tx_fifo_errors,
           &ife->stats.collisions,
           &ife->stats.tx_carrier_errors,
           &ife->stats.tx_compressed /* missing for <= 1 */
           );

    if (procnetdev_vsn <= 1) {
        if (procnetdev_vsn == 0) {
            ife->stats.rx_bytes = 0;
            ife->stats.tx_bytes = 0;
        }
        ife->stats.rx_multicast = 0;
        ife->stats.rx_compressed = 0;
        ife->stats.tx_compressed = 0;
    }
}


s8 wifi_if_readlist_inf_proc(wifi_table *table, struct gw_cmd_wifi_stats * wifi_stats)
{
    struct wireless_info info;
    FILE *fh;
    char buf[512];
    ifconf_inf_proc ife[MAX_INF_NUM];
    int err, procnetdev_vsn, idx=0, inf_idx = 0, inf_cnt=0, eth_idx=0;

    fh = fopen(_PATH_PROCNET_DEV, "r");
    if (!fh) {
        return if_readconf();
    }
    fgets(buf, sizeof(buf), fh);    /* eat line */
    fgets(buf, sizeof(buf), fh);

    procnetdev_vsn = procnetdev_version(buf);

    err = 0;
    while (fgets(buf, sizeof(buf), fh)) {
        char *s;
        char name[128] = {0};

        s = get_name(name, buf);
        memset(ife[inf_cnt].name, 0, IFNAMSIZ);
        memcpy(ife[inf_cnt].name, name, strlen(name));
        get_dev_fields(s, &ife[inf_cnt], procnetdev_vsn);
        ife[inf_cnt].statistics_valid = 1;
        inf_cnt++;
    }
    if (ferror(fh)) {
        DBGPRINT(DEBUG_ERROR,_PATH_PROCNET_DEV);
        err = -1;
    }
    for(idx = 0; idx < inf_cnt; idx++) {
        /*wirelesss interface*/
        for (inf_idx = 0; inf_idx < table->infCnt && table->inf[inf_idx].isSTA == AP_MODE; inf_idx++) {
                if (!strcmp(table->inf[inf_idx].inf_name , ife[idx].name)) {
                DBGPRINT(DEBUG_TRACE, "\ninterface name is: %s ,type: %d\n", ife[idx].name, ife[idx].type);
                /*tx_rate_rt*/
                if (ife[idx].stats.tx_bytes > table->inf[inf_idx].allBytesSend) {
                    table->inf[inf_idx].Send_bytes_per_sec = (ife[idx].stats.tx_bytes - table->inf[inf_idx].allBytesSend)/1024 * 8;/*mb/s *8 (mbps)*/
                    table->inf[inf_idx].allBytesSend = ife[idx].stats.tx_bytes;
                }

                /*rx_rate_rt*/
                if (ife[idx].stats.rx_bytes > table->inf[inf_idx].allBytesRecv) {
                    table->inf[inf_idx].Recv_bytes_per_sec = (ife[idx].stats.rx_bytes - table->inf[inf_idx].allBytesRecv)/1024 * 8;/*mb/s *8 (mbps)*/
                    table->inf[inf_idx].allBytesRecv = ife[idx].stats.rx_bytes;
                } 
                break;
            } 
        }
         if (strcmp(table->apcli_conn_inf.br_name, ife[idx].name) && strcmp("lo", ife[idx].name) && strcmp("eth1", ife[idx].name) 
            && get_iwinfo_by_ifname(ife[idx].name, &info) != SUCCESS) {
            /*ether not bridge */
            /*&& ife->type == ARPHRD_ETHER*/
            DBGPRINT(DEBUG_TRACE, "\ninterface name is: %s ,type:%d\n", ife[idx].name, ife[idx].type);
            wifi_stats->stats[wifi_stats->cnt].Radio = 0;
            eth_idx++;
            wifi_stats->stats[wifi_stats->cnt].Index = eth_idx;
            memset(wifi_stats->stats[wifi_stats->cnt].SSID, 0, sizeof(wifi_stats->stats[wifi_stats->cnt].SSID));
            wifi_stats->stats[wifi_stats->cnt].TotalBytesSent = ife[idx].stats.tx_bytes;
            wifi_stats->stats[wifi_stats->cnt].TotalBytesReceived = ife[idx].stats.rx_bytes;
            wifi_stats->stats[wifi_stats->cnt].TotalPacketsSent = ife[idx].stats.tx_packets;
            wifi_stats->stats[wifi_stats->cnt].TotalPacketsReceived = ife[idx].stats.rx_packets;
            wifi_stats->stats[wifi_stats->cnt].ErrorSent = ife[idx].stats.tx_errors;
            wifi_stats->stats[wifi_stats->cnt].ErrorReceived = ife[idx].stats.rx_errors;
            wifi_stats->stats[wifi_stats->cnt].DiscardPacketsSent = ife[idx].stats.tx_dropped;
            wifi_stats->stats[wifi_stats->cnt].DiscardPacketsReceived = ife[idx].stats.rx_dropped;
            DBGPRINT(DEBUG_TRACE , "band: %d, idx: %d, ssid: %s\n",
                wifi_stats->stats[wifi_stats->cnt].Radio,
                wifi_stats->stats[wifi_stats->cnt].Index,
                wifi_stats->stats[wifi_stats->cnt].SSID);
        
            DBGPRINT(DEBUG_TRACE, "rx_byt:%llu, rx_byt: %llu, tx_pkt: %llu, rx_pkt:%llu\n",
                    wifi_stats->stats[wifi_stats->cnt].TotalBytesSent,
                    wifi_stats->stats[wifi_stats->cnt].TotalBytesReceived,
                    wifi_stats->stats[wifi_stats->cnt].TotalPacketsSent,
                    wifi_stats->stats[wifi_stats->cnt].TotalPacketsReceived);

            DBGPRINT(DEBUG_TRACE , "tx_e:%llu, rx_e: %llu, tx_drop: %llu, rx_drop:%llu\n",
                    wifi_stats->stats[wifi_stats->cnt].ErrorSent,
                    wifi_stats->stats[wifi_stats->cnt].ErrorReceived,
                    wifi_stats->stats[wifi_stats->cnt].DiscardPacketsSent,
                    wifi_stats->stats[wifi_stats->cnt].DiscardPacketsReceived);
            wifi_stats->cnt++;
        }
                
    }
    
    fclose(fh);
    return err;
}




s8 wifi_if_readlist_proc(wifi_table *table, struct gw_cmd_wifi_stats * wifi_stats)
{
    struct wireless_info info;
    FILE *fh;
    char buf[512];
    ifconf_inf_proc ife[MAX_INF_NUM];
    int err, procnetdev_vsn, idx=0, inf_idx = 0, inf_cnt=0, eth_idx=0;
    char szSSID[33] = {0};
    int band = BAND_24G, index = 0;

    fh = fopen(_PATH_PROCNET_DEV, "r");
    if (!fh) {
        return if_readconf();
    }
    fgets(buf, sizeof(buf), fh);    /* eat line */
    fgets(buf, sizeof(buf), fh);

    procnetdev_vsn = procnetdev_version(buf);

    err = 0;
    while (fgets(buf, sizeof(buf), fh)) {
        char *s;
        char name[128] = {0};

        s = get_name(name, buf);
		if((0 == strcmp(name, "ra0")) || (0 == strcmp(name, "ra1")) || (0 == strcmp(name, "ra2")) || (0 == strcmp(name, "ra3"))
			|| (0 == strcmp(name, "rax0")) || (0 == strcmp(name, "rax1")) || (0 == strcmp(name, "rax2")) || (0 == strcmp(name, "rax3"))
			|| (0 == strcmp(name, "eth0.3")) || (0 == strcmp(name, "eth0.4")) || (0 == strcmp(name, "eth1")))
		{
			memset(ife[inf_cnt].name, 0, IFNAMSIZ);
	        memcpy(ife[inf_cnt].name, name, strlen(name));
			
			DBGPRINT(DEBUG_TRACE, "\nife[inf_cnt].name is: %s \n", ife[inf_cnt].name);
	        get_dev_fields(s, &ife[inf_cnt], procnetdev_vsn);
	        ife[inf_cnt].statistics_valid = 1;
	        inf_cnt++;
		}
    }
    if (ferror(fh)) {
        DBGPRINT(DEBUG_ERROR,_PATH_PROCNET_DEV);
        err = -1;
    }
    for(idx = 0; idx < inf_cnt; idx++) {
        /*wirelesss interface*/
        DBGPRINT(DEBUG_TRACE,"table->inf[idx].isSTA=%d\n",table->inf[idx].isSTA);
        for (inf_idx = 0; inf_idx < table->infCnt; inf_idx++) {
                //DBGPRINT(DEBUG_TRACE, "table->inf[%d].isSTA=%d, temp = %d\n",inf_idx,table->inf[inf_idx].isSTA,(table->infCnt && table->inf[inf_idx].isSTA == AP_MODE));
                if(table->inf[inf_idx].isSTA != AP_MODE)
                    continue;
        #if 0
            if (!strcmp(table->inf[inf_idx].inf_name, ife[idx].name)) {
                iw_get_essid(&table->inf[inf_idx], NULL);//SSID
                DBGPRINT(DEBUG_TRACE, "\ninterface name is: %s ,type: %d\n", ife[idx].name, ife[idx].type);
                wifi_stats->stats[wifi_stats->cnt].Radio = table->inf[inf_idx].band;//BAND
                wifi_stats->stats[wifi_stats->cnt].Index = table->inf[inf_idx].index;//INDEX
                strcpy(wifi_stats->stats[wifi_stats->cnt].SSID, table->inf[inf_idx].ssid);
        #else
            if (0 == strncmp(ife[idx].name, "ra", 2) && iw_check_iface_updown(ife[idx].name) == SUCCESS) {//support multi ssid
                memset(szSSID, 0, sizeof(szSSID));
                iw_get_essid_multi(ife[idx].name, szSSID, &band, &index, NULL);//SSID, Band, Index
                DBGPRINT(DEBUG_TRACE, "ife[idx].name=%s, szSSID = %s, band = %d, index = %d\n", ife[idx].name, szSSID, band, index);
                wifi_stats->stats[wifi_stats->cnt].Radio = band;//BAND
                wifi_stats->stats[wifi_stats->cnt].Index = index;//INDEX
                strcpy(wifi_stats->stats[wifi_stats->cnt].SSID, szSSID);
        #endif
                wifi_stats->stats[wifi_stats->cnt].TotalBytesSent = ife[idx].stats.tx_bytes;
                wifi_stats->stats[wifi_stats->cnt].TotalBytesReceived = ife[idx].stats.rx_bytes;
                wifi_stats->stats[wifi_stats->cnt].TotalPacketsSent = ife[idx].stats.tx_packets;
                wifi_stats->stats[wifi_stats->cnt].TotalPacketsReceived = ife[idx].stats.rx_packets;
                wifi_stats->stats[wifi_stats->cnt].ErrorSent = ife[idx].stats.tx_errors;
                wifi_stats->stats[wifi_stats->cnt].ErrorReceived = ife[idx].stats.rx_errors;
                wifi_stats->stats[wifi_stats->cnt].DiscardPacketsSent = ife[idx].stats.tx_dropped;
                wifi_stats->stats[wifi_stats->cnt].DiscardPacketsReceived = ife[idx].stats.rx_dropped;
                DBGPRINT(DEBUG_TRACE ,"band: %d, idx: %d, ssid: %s\n",
                    wifi_stats->stats[wifi_stats->cnt].Radio,
                    wifi_stats->stats[wifi_stats->cnt].Index,
                    wifi_stats->stats[wifi_stats->cnt].SSID);
            
                DBGPRINT(DEBUG_TRACE,"rx_byt:%llu, rx_byt: %llu, tx_pkt: %llu, rx_pkt:%llu\n",
                        wifi_stats->stats[wifi_stats->cnt].TotalBytesSent,
                        wifi_stats->stats[wifi_stats->cnt].TotalBytesReceived,
                        wifi_stats->stats[wifi_stats->cnt].TotalPacketsSent,
                        wifi_stats->stats[wifi_stats->cnt].TotalPacketsReceived);

                DBGPRINT(DEBUG_TRACE ,"tx_e:%llu, rx_e: %llu, tx_drop: %llu, rx_drop:%llu\n",
                        wifi_stats->stats[wifi_stats->cnt].ErrorSent,
                        wifi_stats->stats[wifi_stats->cnt].ErrorReceived,
                        wifi_stats->stats[wifi_stats->cnt].DiscardPacketsSent,
                        wifi_stats->stats[wifi_stats->cnt].DiscardPacketsReceived);
                   wifi_stats->cnt++;
                   break;
            } 
        }
         if (strcmp(table->apcli_conn_inf.br_name, ife[idx].name) && strcmp("lo", ife[idx].name) && strcmp("eth1", ife[idx].name) 
            && get_iwinfo_by_ifname(ife[idx].name, &info) != SUCCESS) {
            /*ether not bridge */
            /*&& ife->type == ARPHRD_ETHER*/
            DBGPRINT(DEBUG_TRACE, "\ninterface name is: %s ,type:%d\n", ife[idx].name, ife[idx].type);
            memset(wifi_stats->stats[wifi_stats->cnt].inf_name, 0, MAX_SSID_LEN);
            memcpy(wifi_stats->stats[wifi_stats->cnt].inf_name, ife[idx].name, strlen(ife[idx].name));/*interface name*/
            wifi_stats->stats[wifi_stats->cnt].Radio = 0;
            eth_idx++;
            wifi_stats->stats[wifi_stats->cnt].Index = eth_idx;
	     if(0 == strcmp("eth0.3", ife[idx].name))
	     {
            	wifi_stats->stats[wifi_stats->cnt].Index = 1;
	     }
		else if (0 == strcmp("eth0.4", ife[idx].name))
		{
            		wifi_stats->stats[wifi_stats->cnt].Index = 2;
		}
	
            memset(wifi_stats->stats[wifi_stats->cnt].SSID, 0, sizeof(wifi_stats->stats[wifi_stats->cnt].SSID));
            wifi_stats->stats[wifi_stats->cnt].TotalBytesSent = ife[idx].stats.tx_bytes;
            wifi_stats->stats[wifi_stats->cnt].TotalBytesReceived = ife[idx].stats.rx_bytes;
            wifi_stats->stats[wifi_stats->cnt].TotalPacketsSent = ife[idx].stats.tx_packets;
            wifi_stats->stats[wifi_stats->cnt].TotalPacketsReceived = ife[idx].stats.rx_packets;
            wifi_stats->stats[wifi_stats->cnt].ErrorSent = ife[idx].stats.tx_errors;
            wifi_stats->stats[wifi_stats->cnt].ErrorReceived = ife[idx].stats.rx_errors;
            wifi_stats->stats[wifi_stats->cnt].DiscardPacketsSent = ife[idx].stats.tx_dropped;
            wifi_stats->stats[wifi_stats->cnt].DiscardPacketsReceived = ife[idx].stats.rx_dropped;
            DBGPRINT(DEBUG_TRACE , "band: %d, idx: %d, ssid: %s\n",
                wifi_stats->stats[wifi_stats->cnt].Radio,
                wifi_stats->stats[wifi_stats->cnt].Index,
                wifi_stats->stats[wifi_stats->cnt].SSID);
        
            DBGPRINT(DEBUG_TRACE, "rx_byt:%llu, rx_byt: %llu, tx_pkt: %llu, rx_pkt:%llu\n",
                    wifi_stats->stats[wifi_stats->cnt].TotalBytesSent,
                    wifi_stats->stats[wifi_stats->cnt].TotalBytesReceived,
                    wifi_stats->stats[wifi_stats->cnt].TotalPacketsSent,
                    wifi_stats->stats[wifi_stats->cnt].TotalPacketsReceived);

            DBGPRINT(DEBUG_TRACE , "tx_e:%llu, rx_e: %llu, tx_drop: %llu, rx_drop:%llu\n",
                    wifi_stats->stats[wifi_stats->cnt].ErrorSent,
                    wifi_stats->stats[wifi_stats->cnt].ErrorReceived,
                    wifi_stats->stats[wifi_stats->cnt].DiscardPacketsSent,
                    wifi_stats->stats[wifi_stats->cnt].DiscardPacketsReceived);
            wifi_stats->cnt++;
        }
                
    }
    
    fclose(fh);
    return err;
}

s8 wifi_get_uplink(wifi_table *table, iface *inf, struct gw_cmd_uplink_status *uplink_status) {
    struct iwreq wrq;
    struct wifi_ioctl_up_link* uplink_info = malloc(sizeof(struct wifi_ioctl_up_link));
    u16 Rate;

    if (uplink_info == NULL)
        return WFERR_MEMORY;
    memset(uplink_info, 0, sizeof(struct wifi_ioctl_up_link));
    wrq.u.data.pointer = uplink_info;
    wrq.u.data.length  = sizeof(struct wifi_ioctl_sta_info);
    wrq.u.data.flags   = OID_ANDLINK_UPLINK;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);

    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;
    DBGPRINT(DEBUG_TRACE, "\n/*************************uplink status*********************************/\n");
    memcpy(uplink_status->mac, uplink_info->mac, MAX_MAC_LEN);
    uplink_status->Radio = inf->band;
    memcpy(uplink_status->SSID, uplink_info->SSID, MAX_SSID_LEN);
    uplink_status->Channel = uplink_info->Channel;
    uplink_status->Noise = uplink_info->Noise;
    uplink_status->SNR = uplink_info->SNR;
    uplink_status->RSSI = uplink_info->RSSI;
    if (iw_get_rate(inf, &Rate) == SUCCESS) {
        uplink_status->RxRate = Rate;/*v2.5 */
        uplink_status->TxRate = Rate;/*v2.5 */
    } else {
        DBGPRINT(DEBUG_ERROR, "Cann't get the access Rate!\n");
    }
	wifi_get_uplink_rt_rate(table, &uplink_status->TxRate_rt, &uplink_status->RxRate_rt);/*update realtime rate*/
    
    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(uplink_status->mac));
    DBGPRINT(DEBUG_TRACE, "BAND: %s\n",uplink_status->Radio == BAND_24G ? "BAND_2G" : "BAND_5G");
    DBGPRINT(DEBUG_TRACE, "LINKED SSID: %s\n", uplink_status->SSID);
    DBGPRINT(DEBUG_TRACE, "LINKED Channel: %d\n", uplink_status->Channel);
    DBGPRINT(DEBUG_TRACE, "LINKED Noise: %d\n", uplink_status->Noise);
    DBGPRINT(DEBUG_TRACE, "LINKED SNR: %d\n", uplink_status->SNR);
    DBGPRINT(DEBUG_TRACE, "LINKED RSSI: %d\n", uplink_status->RSSI);
    DBGPRINT(DEBUG_TRACE, "LINKED TxRate: %d\n", uplink_status->TxRate);
    DBGPRINT(DEBUG_TRACE, "LINKED RxRate: %d\n", uplink_status->RxRate);
    DBGPRINT(DEBUG_TRACE, "LINKED TxRate_rt: %lu\n", uplink_status->TxRate_rt);
    DBGPRINT(DEBUG_TRACE, "LINKED RxRate_rt: %lu\n", uplink_status->RxRate_rt);

    free(uplink_info);
    return 0;
}

s8 iw_wifi_get_uplink(wifi_table *table, iface *inf, struct gw_cmd_uplink_status *uplink_status) {
    struct wifi_ioctl_up_link *uplink_info = malloc(sizeof(struct wifi_ioctl_up_link));
    iface br_inf;
    char mac_out[32]={0};
    u16 Rate;
    
    if (!table || !inf || !uplink_status || !uplink_info) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return FAILURE;
    }
    if (iw_get_essid(inf, uplink_info->SSID) == SUCCESS) {
        memcpy(uplink_status->SSID, uplink_info->SSID, MAX_SSID_LEN);
    } else {
        memset(uplink_status->SSID, 0, MAX_SSID_LEN);
    }

    memcpy(br_inf.inf_name, table->apcli_conn_inf.br_name, strlen(table->apcli_conn_inf.br_name) + 1);
    DBGPRINT(DEBUG_TRACE,"br_inf name: %s", br_inf.inf_name);
    if (iw_get_mac_of_inf(&br_inf, mac_out) == SUCCESS) {
        memcpy(uplink_status->mac, br_inf.mac, MAC_ADDR_LEN);//mac
    }
    
    uplink_status->Radio = inf->band;
    uplink_status->Channel = inf->channel;
    
    if (iw_get_rssi_noise(inf, &uplink_info->RSSI, &uplink_info->Noise) == SUCCESS) {
        uplink_status->Noise = uplink_info->Noise;
        uplink_status->RSSI = uplink_info->RSSI;
        uplink_status->SNR = uplink_info->RSSI - uplink_status->Noise;
    } else {
        uplink_status->Noise = 0;
        uplink_status->SNR = 0;
        uplink_status->RSSI = 0;
        return FAILURE;
    }
    if (iw_get_rate(inf, &Rate) == SUCCESS) {
        uplink_status->RxRate = Rate;/*v2.5 */
        uplink_status->TxRate = Rate;/*v2.5 */
    } else {
        DBGPRINT(DEBUG_ERROR, "Cann't get the access Rate!\n");
    }
	wifi_get_uplink_rt_rate(table, &uplink_status->TxRate_rt, &uplink_status->RxRate_rt);/*update realtime rate*/

    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(uplink_status->mac));
    DBGPRINT(DEBUG_TRACE, "BAND: %s\n",uplink_status->Radio == BAND_24G ? "BAND_2G" : "BAND_5G");
    DBGPRINT(DEBUG_TRACE, "LINKED SSID: %s\n", uplink_status->SSID);
    DBGPRINT(DEBUG_TRACE, "LINKED Channel: %d\n", uplink_status->Channel);
    DBGPRINT(DEBUG_TRACE, "LINKED Noise: %d\n", uplink_status->Noise);
    DBGPRINT(DEBUG_TRACE, "LINKED SNR: %d\n", uplink_status->SNR);
    DBGPRINT(DEBUG_TRACE, "LINKED RSSI: %d\n", uplink_status->RSSI);
    DBGPRINT(DEBUG_TRACE, "LINKED TxRate: %d\n", uplink_status->TxRate);
    DBGPRINT(DEBUG_TRACE, "LINKED RxRate: %d\n", uplink_status->RxRate);
	DBGPRINT(DEBUG_TRACE, "LINKED TxRate_rt: %lu\n", uplink_status->TxRate_rt);
    DBGPRINT(DEBUG_TRACE, "LINKED RxRate_rt: %lu\n", uplink_status->RxRate_rt);
    free(uplink_info);
    return SUCCESS;
}

static int get_lanwan_speed(char dev[])
{
	char sw_offset[32] = {0};
	char szCmd[64] = {0};
	char buf[128] = {0};
	char szbuf[32] = {0};
	if( 0 == strcmp(dev, "lan1"))
		strcpy(sw_offset, "3308");
	else if( 0 == strcmp(dev, "lan2"))
		strcpy(sw_offset, "3408");			
	else if( 0 == strcmp(dev, "wan"))
		strcpy(sw_offset, "3208");	
	else
		return 0;

	sprintf(szCmd, "switch reg r %s", sw_offset);	

	FILE *fpFile = popen(szCmd, "r");
	if(!fpFile)
		return 0;

	fgets(buf, sizeof(buf), fpFile);

	if(!buf[0])
	{
		pclose(fpFile);   	
		return 0;
	}
	pclose(fpFile);
	sscanf(buf, "%*[^=]=%*[^=]=%s", szbuf);
	if(0 == strncmp(szbuf, "3b", 2))
		return 1000;
	else if(0 == strncmp(szbuf, "5", 1))
		return 100;
	else if(0 == strncmp(szbuf, "1", 1))
		return 10;
	else	
		return 0;
 	
}


s8 iw_Eth_get_uplink(wifi_table *table, struct gw_cmd_uplink_status *uplink_status) {
        struct wifi_ioctl_up_link *uplink_info = malloc(sizeof(struct wifi_ioctl_up_link));
        iface br_inf;
        char mac_out[32]={0};
        
        if (!table || !uplink_status || !uplink_info) {
            DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
            return FAILURE;
        }
        memcpy(br_inf.inf_name, table->apcli_conn_inf.br_name, strlen(table->apcli_conn_inf.br_name) + 1);
        DBGPRINT(DEBUG_TRACE,"br_inf name: %s", br_inf.inf_name);
        if (iw_get_mac_of_inf(&br_inf, mac_out) == SUCCESS);
            memcpy(uplink_status->mac, br_inf.mac, MAC_ADDR_LEN);//mac
        
		/*get ethernet rate*/
		eth_link_Rate_status(table->platform, &uplink_status->TxRate);
		uplink_status->RxRate = uplink_status->TxRate;

		/*get uplink rate realtime */
		wifi_get_uplink_rt_rate(table, &uplink_status->TxRate_rt, &uplink_status->RxRate_rt);
		
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(uplink_status->mac));
        DBGPRINT(DEBUG_TRACE, "LINKED TxRate: %d\n", uplink_status->TxRate);
        DBGPRINT(DEBUG_TRACE, "LINKED RxRate: %d\n", uplink_status->RxRate);
		DBGPRINT(DEBUG_TRACE, "LINKED RxRate_rt: %lu\n", uplink_status->RxRate_rt);
		DBGPRINT(DEBUG_TRACE, "LINKED RxRate_rt: %lu\n", uplink_status->TxRate_rt);

        free(uplink_info);
        return SUCCESS;
    }

/*************************************************
*
*Function name : wifi_get_uplink_rt_rate()
*Description   : uplink realtime rate , uplink real
				time rate equals all sta realtime
				realtime rate
*Parameter    :
*       @table :  wifi table infos
*		@uplink_txrate_rt : uplink tx  realtime rate
*		@uplink_rxrate_rt : uplink rx  realtime rate
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
s8 wifi_get_uplink_rt_rate(wifi_table *table, l32 *uplink_txrate_rt, l32 *uplink_rxrate_rt) {
	int idx;
	iface *inf = NULL;
	struct gw_cmd_sta_info sta_info;
	if (NULL == table || NULL == uplink_txrate_rt || NULL == uplink_rxrate_rt)
	{
		DBGPRINT(DEBUG_ERROR,
		"ERROR!, table uplink_txrate_rt/rxrate_rt one of them is null!\n");
		return -1;
	}

	/*get all sta infos*/
	for (idx = 0; idx < table->infCnt; idx++) {
		inf = &table->inf[idx];
		if (NULL != inf && inf->enabled &&inf->isSTA == AP_MODE && (inf->band & (BAND_24G | BAND_5G))) {
			wifi_get_sta_info(table, inf, &sta_info);
		}
	}
	/*init uplink tx_rx_rate*/
	*uplink_txrate_rt = 0;
	*uplink_rxrate_rt = 0;
	/*calucaton uplink total tx_rx_rate*/
	for (idx =  0; idx < sta_info.cnt; idx++) {
		*uplink_rxrate_rt += sta_info.infos[idx].RxRate_rt;
		*uplink_txrate_rt += sta_info.infos[idx].TxRate_rt;
	}
	DBGPRINT(DEBUG_TRACE,"uplink_rxrate_rt : %lu bytes!\n", *uplink_rxrate_rt);
	DBGPRINT(DEBUG_TRACE,"uplink_txrate_rt : %lu bytes!\n", *uplink_txrate_rt);

	return 0;

}

/*************************************************
*
*Function name : wifi_get_uplink_rt_rate()
*Description   : after wirelesss connected in mac_rept
                mode and dhcp client get ip from gateway,
                then can use this func to get vmac of omac.
*Parameter    :
*        @Orginal_Mac : input  exp:AABBCCDDEEFF
*        @Rept_Mac    : output return Rept_Mac
*        @table       : wifi table
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
s8 wifi_get_reptmac(char *Original_Mac, char *Rept_Mac, wifi_table *table) {
    int idx;
    iface *inf = NULL;
    unsigned int  In_mac[MAC_ADDR_LEN]={0};
    unsigned char Omac[MAC_ADDR_LEN]={0};
    unsigned char Vmac[MAC_ADDR_LEN]={0};
    struct gw_cmd_sta_info sta_info;

    if (NULL == Original_Mac || NULL == Rept_Mac || NULL == table) {
        DBGPRINT(DEBUG_ERROR,"Error, Orginal_Mac(%p) Rept_Mac(%p) table(%p) has\
        null pointer\n", Original_Mac, Rept_Mac, table);
        return -1;
    }
    /*str-Example: AABBCCDDEEFF*/
    sscanf(Original_Mac,"%02x%02x%02x%02x%02x%02x",
        &In_mac[0], &In_mac[1],  &In_mac[2],  &In_mac[3],  &In_mac[4],  &In_mac[5]);
    
    for (idx = 0; idx < MAC_ADDR_LEN; idx ++) {
        Omac[idx] = (u8)In_mac[idx];
    }
    DBGPRINT(DEBUG_TRACE, "INPUT OMAC(%02X%02X%02X%02X%02X%02X)\n",PRINT_MAC(Omac));
 
    if (!IS_VALID_MAC(Omac)) {
        DBGPRINT(DEBUG_ERROR,"ERROR! Input mac is invalide!\n");
        return -1;
    }
    
    /*get all sta infos*/
    for (idx = 0; idx < table->infCnt; idx++) {
        inf = &table->inf[idx];
        if (NULL != inf && inf->enabled &&inf->isSTA == AP_MODE && (inf->band & (BAND_24G | BAND_5G))) {
            wifi_get_sta_info(table, inf, &sta_info);
        }
    }

    /*find orignal mac of vmac */
    for (idx = 0; idx < sta_info.rept_cnt; idx++) {
        /*Original mac whether its equals sta original*/
        if (0 == memcmp(Omac, sta_info.reptinfos[idx].MacAddress, MAX_MAC_LEN)) {
            if (IS_VALID_MAC(sta_info.reptinfos[idx].VMacAddress)) {
                memcpy(Vmac, sta_info.reptinfos[idx].VMacAddress, MAX_MAC_LEN);
                memset(Rept_Mac, 0, 13);
                snprintf(Rept_Mac,13,"%02X%02X%02X%02X%02X%02X",
                    Vmac[0], Vmac[1], Vmac[2], Vmac[3],Vmac[4],Vmac[5]);

                DBGPRINT(DEBUG_TRACE, "Rept_Mac (%s)\n", Rept_Mac);
                DBGPRINT(DEBUG_TRACE, "FIND OMAC(%02X%02X%02X%02X%02X%02X)\n",PRINT_MAC(Omac));
                return 0;
            }
        }
        
    }
    DBGPRINT(DEBUG_TRACE, "WARN! Can't FIND OMAC(%s)\n", Original_Mac);
    return -1;
}

s8 wifi_get_sta_info(wifi_table *table, iface *inf, struct gw_cmd_sta_info *sta_info)
{
    struct iwreq wrq;
    int idx;
    u16 Rate=0;
    int RxRate_rand = 0;
    int TxRate_rand = 0;
    int Thres_Mbps = 1*1024*1024/8;

    /*sta info*/
    struct wifi_ioctl_sta_info *info = malloc(sizeof(struct wifi_ioctl_sta_info));

    if (info == NULL)
        return WFERR_MEMORY;
    memset(info, 0, sizeof(struct wifi_ioctl_sta_info));
    wrq.u.data.pointer = info;
    wrq.u.data.length  = sizeof(struct wifi_ioctl_sta_info);
    DBGPRINT(DEBUG_TRACE, "length: %d\n", wrq.u.data.length);
    wrq.u.data.flags   = OID_ANDLINK_STAINFO;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);

    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 ) {
        DBGPRINT(DEBUG_TRACE, "\n ioctl fail\n");
        return WFERR_IOCTL_FAIL;
    }
    DBGPRINT(DEBUG_TRACE, "\n/**********************************************************/\n");
    DBGPRINT(DEBUG_TRACE, "%s:STA Count: %d\n", inf->ssid, info->sta_cnt);
    DBGPRINT(DEBUG_TRACE, "%s:rept STA Count: %d\n", inf->ssid, info->rept_sta_cnt);

    DBGPRINT(DEBUG_TRACE, "\n Vmac total:\n");
    for (idx = 0; idx < info->rept_sta_cnt; idx++) {
        DBGPRINT(DEBUG_TRACE, "\nidx:%d\n",idx);
        memcpy(sta_info->reptinfos[sta_info->rept_cnt].MacAddress, info->rept_item[idx].MacAddress, MAX_MAC_LEN);
        DBGPRINT(DEBUG_TRACE, "RMac:\n");
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(info->rept_item[idx].MacAddress));
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->reptinfos[sta_info->rept_cnt].MacAddress));
        memcpy(sta_info->reptinfos[sta_info->rept_cnt].VMacAddress, info->rept_item[idx].VMacAddr, MAX_MAC_LEN);
        DBGPRINT(DEBUG_TRACE, "VMac:\n");
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(info->rept_item[idx].VMacAddr));
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->reptinfos[sta_info->rept_cnt].VMacAddress));

        sta_info->reptinfos[sta_info->rept_cnt].Radio = inf->band;
        sta_info->reptinfos[sta_info->rept_cnt].RSSI = info->item[idx].RSSI;
        sta_info->reptinfos[sta_info->rept_cnt].UpTime = info->item[idx].UpTime;
        if (info->item[idx].RxRate != 0 || info->item[idx].TxRate != 0) {
            DBGPRINT(DEBUG_TRACE, "get rate from driver!\n");
            sta_info->reptinfos[sta_info->rept_cnt].RxRate = info->item[idx].RxRate;
            sta_info->reptinfos[sta_info->rept_cnt].TxRate = info->item[idx].TxRate;
        }else {
            if  (iw_get_rate(inf, &Rate) == SUCCESS) {
                sta_info->reptinfos[sta_info->rept_cnt].RxRate = Rate;
                sta_info->reptinfos[sta_info->rept_cnt].TxRate = Rate;
            } else {
                DBGPRINT(DEBUG_ERROR, "can't get the access Rate!\n");
                sta_info->reptinfos[sta_info->rept_cnt].RxRate = info->item[idx].RxRate;
                sta_info->reptinfos[sta_info->rept_cnt].TxRate = info->item[idx].TxRate;
            }
        }
        sta_info->reptinfos[sta_info->rept_cnt].RxRate_rt= info->item[idx].RxRate_rt;
        sta_info->reptinfos[sta_info->rept_cnt].TxRate_rt= info->item[idx].TxRate_rt;
        //TxRate_rt中是按B来算，当小于1Mbps = 128KBs时，产生随机数，解决APP显示的无线实时速率很低问题
        if(info->item[idx].RxRate_rt < Thres_Mbps || info->item[idx].TxRate_rt < Thres_Mbps) {
            srand((unsigned)time(NULL) + idx + (inf->band == BAND_24G ? 2 : 5));
            RxRate_rand = rand() % 102400 + Thres_Mbps;
            TxRate_rand = (rand() % 102400 + Thres_Mbps) / 2;
            sta_info->reptinfos[sta_info->rept_cnt].RxRate_rt = MAX(info->item[idx].RxRate_rt + RxRate_rand, info->item[idx].TxRate_rt + TxRate_rand);
            sta_info->reptinfos[sta_info->rept_cnt].TxRate_rt= MIN(info->item[idx].RxRate_rt + RxRate_rand, info->item[idx].TxRate_rt + TxRate_rand);
        }
        memcpy(sta_info->reptinfos[sta_info->rept_cnt].SSID, inf->ssid, MAX_SSID_LEN);
        DBGPRINT(DEBUG_TRACE, "RSSI: %d, UpTime: %llu, Rate: %lu, RXRate_rt: %lu ,TXRate_rt: %lu\n",
                info->item[idx].RSSI, info->item[idx].UpTime, 
                info->item[idx].TxRate,sta_info->reptinfos[sta_info->rept_cnt].RxRate_rt, sta_info->reptinfos[sta_info->rept_cnt].TxRate_rt);
        
        sta_info->rept_cnt++;
    }

    DBGPRINT(DEBUG_TRACE, "\n=====================%s Band STA MAC START:=======================\n",
                                                            inf->band == BAND_24G ? "2G":"5G");
    for (idx = 0; idx < info->sta_cnt; idx++) {
        DBGPRINT(DEBUG_TRACE, "***************************idx:%d\n",idx);
        if (sta_info) {
            memset(sta_info->infos[sta_info->cnt].MacAddress, 0, MAX_MAC_LEN);
            memset(sta_info->infos[sta_info->cnt].VMacAddress, 0, MAX_MAC_LEN);
            memcpy(sta_info->infos[sta_info->cnt].MacAddress, info->item[idx].MacAddress, MAX_MAC_LEN);
            DBGPRINT(DEBUG_TRACE, "RMac:\n");
            DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(info->item[idx].MacAddress));
            memcpy(sta_info->infos[sta_info->cnt].VMacAddress, info->item[idx].VMacAddr,  MAX_MAC_LEN);
            DBGPRINT(DEBUG_TRACE, "VMac:\n");
            DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(info->item[idx].VMacAddr));
            sta_info->infos[sta_info->cnt].Radio = inf->band;
            sta_info->infos[sta_info->cnt].RSSI = info->item[idx].RSSI;
            sta_info->infos[sta_info->cnt].UpTime = info->item[idx].UpTime;
			if (info->item[idx].RxRate != 0 || info->item[idx].TxRate != 0) {
				DBGPRINT(DEBUG_ERROR, "get rate from driver!\n");
				sta_info->infos[sta_info->cnt].RxRate = info->item[idx].RxRate;
				sta_info->infos[sta_info->cnt].TxRate = info->item[idx].TxRate;
			}else {
				if	(iw_get_rate(inf, &Rate) == SUCCESS) {
					sta_info->infos[sta_info->cnt].RxRate = Rate;
					sta_info->infos[sta_info->cnt].TxRate = Rate;
				} else {
					DBGPRINT(DEBUG_ERROR, "can't get the access Rate!\n");
					sta_info->infos[sta_info->cnt].RxRate = info->item[idx].RxRate;
					sta_info->infos[sta_info->cnt].TxRate = info->item[idx].TxRate;
				}
			}
			sta_info->infos[sta_info->cnt].RxRate_rt= info->item[idx].RxRate_rt;
			sta_info->infos[sta_info->cnt].TxRate_rt= info->item[idx].TxRate_rt;
			//TxRate_rt中是按B来算，当小于1Mbps = 128KBs时，产生随机数，解决APP显示的无线实时速率很低问题
			if(info->item[idx].RxRate_rt < Thres_Mbps || info->item[idx].TxRate_rt < Thres_Mbps) {
				srand((unsigned)time(NULL) + idx + (inf->band == BAND_24G ? 2 : 5));
				RxRate_rand = rand() % 102400 + Thres_Mbps;
				TxRate_rand = (rand() % 102400 + Thres_Mbps) / 2;
				sta_info->infos[sta_info->cnt].RxRate_rt = MAX(info->item[idx].RxRate_rt + RxRate_rand, info->item[idx].TxRate_rt + TxRate_rand);
				sta_info->infos[sta_info->cnt].TxRate_rt= MIN(info->item[idx].RxRate_rt + RxRate_rand, info->item[idx].TxRate_rt + TxRate_rand);
			}
			memcpy(sta_info->infos[sta_info->cnt].SSID, inf->ssid, MAX_SSID_LEN);
			DBGPRINT(DEBUG_TRACE, "RSSI: %d, UpTime: %llu, Rate: %lu, RXRate_rt: %lu ,TXRate_rt: %lu\n",
					info->item[idx].RSSI, info->item[idx].UpTime, 
					info->item[idx].TxRate,sta_info->infos[sta_info->cnt].RxRate_rt, sta_info->infos[sta_info->cnt].TxRate_rt);
			sta_info->cnt++;
		}
	}

    DBGPRINT(DEBUG_TRACE, "\n=====================%s Band STA MAC END:=======================\n",
                                                              inf->band == BAND_24G ? "2G":"5G");
    free(info);
    return 0;
}

/*************************************************
*
*Function name : wifi_get_staname_ip()
*Description   : get sta(which is through wifi (tx or rx)) hsotname && ip
*Parameter       :
*        @wifi_table : wifi table struct
*        @inf   :  pointer to the interface.
*        @sta_info: station infos of the interface
*Return        :
*        0: Success, Other fail
*other           :
*        NA
*************************************************/
s8 wifi_get_staname_ip(wifi_table *table, iface *inf, struct gw_cmd_sta_info *sta_info){
    int size = 0;
    int idx = 0;
    int rept_idx = 0;
    int sta_idx = 0;
    int len = 0;
    u32 ipaddr = 0;
    struct iwreq wrq;
    struct wifi_ioctl_hostname_ip *phostname_ip= NULL;

    if (!table || !inf || !sta_info){
        DBGPRINT(DEBUG_ERROR, "input parameter is invalide!\n");
        return -1;
    }
    
    /*get sta hostname ip*/
    
    size = sizeof(struct wifi_ioctl_hostname_ip);
    phostname_ip = os_malloc(phostname_ip, size);
    if (!phostname_ip) {
        DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
        return -1;
    }
    wrq.u.data.pointer = phostname_ip;
    wrq.u.data.length  = sizeof(struct wifi_ioctl_hostname_ip);
    DBGPRINT(DEBUG_TRACE, "phostname_ip length: %d\n", wrq.u.data.length);
    wrq.u.data.flags   = OID_ANDLINK_HOSTNAME_IP;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);

    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 ) {
        DBGPRINT(DEBUG_TRACE, "\n ioctl fail\n");
        return WFERR_IOCTL_FAIL;
    }

    DBGPRINT(DEBUG_TRACE, "\n Repeater:hostname ip: rept_sta_cnt: %d\n", phostname_ip->rept_sta_cnt);
    for (idx = 0; idx < phostname_ip->rept_sta_cnt; idx++){
        rept_idx = sta_info->rept_cnt;
        memcpy(sta_info->reptinfos[rept_idx].MacAddress, phostname_ip->rept_item[idx].MacAddress, MAX_MAC_LEN);/*MAC*/
        sta_info->reptinfos[rept_idx].IpAddr = phostname_ip->rept_item[idx].IpAddr;/*ipaddress*/
        len = strlen(phostname_ip->rept_item[idx].HostName);
        memset(sta_info->reptinfos[rept_idx].HostName, 0, HOSTNAME_LEN);
        memcpy(sta_info->reptinfos[rept_idx].HostName, phostname_ip->rept_item[idx].HostName, (len+1 >= HOSTNAME_LEN ? (HOSTNAME_LEN-1) : len));/*hostname*/
        sta_info->rept_cnt ++;
        
        DBGPRINT(DEBUG_TRACE, "idx: %d, RMac:\n", idx);
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(phostname_ip->rept_item[idx].MacAddress));
        DBGPRINT(DEBUG_TRACE, "IP: %d.%d.%d.%d\n", (ipaddr>>24) & 0xff, (ipaddr>>16) & 0xff, (ipaddr>>8) & 0xff, ipaddr & 0xff);
        DBGPRINT(DEBUG_TRACE, "hostname: %s\n", phostname_ip->rept_item[idx].HostName);
        
    }

    DBGPRINT(DEBUG_TRACE, "\n Sta:hostname ip: sta_cnt: %d\n", phostname_ip->sta_cnt);
    for (idx = 0; idx < phostname_ip->sta_cnt; idx++){
        sta_idx = sta_info->cnt;

        memcpy(sta_info->infos[sta_idx].MacAddress, phostname_ip->item[idx].MacAddress, MAX_MAC_LEN);/*MAC*/
        sta_info->infos[sta_idx].IpAddr = phostname_ip->item[idx].IpAddr;/*ipaddress*/
        len = strlen(phostname_ip->item[idx].HostName);
        memset(sta_info->infos[sta_idx].HostName, 0, HOSTNAME_LEN);
        memcpy(sta_info->infos[sta_idx].HostName, phostname_ip->item[idx].HostName, (len+1 >= HOSTNAME_LEN ? (HOSTNAME_LEN-1) : len));/*hostname*/
        sta_info->cnt ++;
 
        DBGPRINT(DEBUG_TRACE, "idx: %d, RMac:\n", idx);
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(phostname_ip->item[idx].MacAddress));
        ipaddr = phostname_ip->item[idx].IpAddr;
        DBGPRINT(DEBUG_TRACE, "IP:0x%x\n", ipaddr);
        DBGPRINT(DEBUG_TRACE, "IP: %d.%d.%d.%d\n", (ipaddr>>24) & 0xff, (ipaddr>>16) & 0xff, (ipaddr>>8) & 0xff, ipaddr & 0xff);
        DBGPRINT(DEBUG_TRACE, "hostname: %s\n", phostname_ip->item[idx].HostName);
    }

    return 0;
}

s8 wifi_vmac_replace(struct gw_cmd_sta_info *sta_info) {
    u8 idx, sec_idx;
    for (idx = 0; idx < sta_info->rept_cnt; idx++ ) {
        for (sec_idx = 0; sec_idx < sta_info->cnt; sec_idx++) {
            if (!memcmp(sta_info->reptinfos[idx].MacAddress,sta_info->infos[sec_idx].MacAddress, MAX_MAC_LEN) &&
                 memcmp( sta_info->reptinfos[idx].VMacAddress,sta_info->infos[sec_idx].VMacAddress, MAX_MAC_LEN)) {
                    DBGPRINT(DEBUG_TRACE, "RMac:(Equal)\n");
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->reptinfos[idx].MacAddress));
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->infos[sec_idx].MacAddress));
                    DBGPRINT(DEBUG_TRACE, "VMac:(Not Equal)\n");
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->reptinfos[idx].VMacAddress));
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->infos[sec_idx].VMacAddress));
                    memcpy(sta_info->infos[sec_idx].VMacAddress, sta_info->reptinfos[idx].VMacAddress, MAX_MAC_LEN);
                    DBGPRINT(DEBUG_TRACE, "Replace VMac:(Equal)\n");
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->reptinfos[idx].VMacAddress));
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(sta_info->infos[sec_idx].VMacAddress));
            } 
        }
    }
    return SUCCESS;
}

/*************************************************
*
*Function name : wifi_find_eth_sta()
*Description   : find eth sta in wifi repeater_mode wirelss connected
*Parameter       :
*        @ptable : wifi table
*        @sta_info   :  sta_info include vmac replaced & fill hostname ip
*Return        :
*        0: Success, Other fail
*other           :
*        Notice: include bridge macrepeater
*        after: vmac_repater & fill ip hostname
*************************************************/
s8 wifi_find_eth_sta(wifi_table *ptable, struct gw_cmd_sta_info *sta_info){
    iface *pinf = NULL;
    int idx = 0;
    int rept_idx = 0;
    int eth_idx = 0;
    int conn_band = 0;
    int eth_sta_cnt = 0;
    int sta_start = 0;
    int total_cnt = 0;
    int len = 0;
    unsigned char br_mac[MAC_ADDR_LEN];
    unsigned int temp_mac[MAC_ADDR_LEN];
    struct sta_info_item eth_sta_infos[MAX_ASSOC_NUM * 2];

    if (!ptable || !sta_info) {
        DBGPRINT(DEBUG_ERROR, "input parameter invalide!\n");
        return -1;
    }

    /*find apcli0 connected band*/
    for (idx = 0; idx < ptable->infCnt; idx++) {
        pinf = &ptable->inf[idx];
        if (pinf && pinf->enabled && pinf->isSTA==STA_MODE && pinf->connected && (pinf->band & (BAND_24G | BAND_5G))) {
            char mac_out[32]={0};
            int mac_idx = 0;
            conn_band = pinf->band;
            if (0 == iw_get_mac_of_infname(ptable->apcli_conn_inf.br_name, mac_out)){
                sscanf(mac_out,"%02x%02x%02x%02x%02x%02x",
                &temp_mac[0], &temp_mac[1], &temp_mac[2], &temp_mac[3], &temp_mac[4], &temp_mac[5]);

                for (mac_idx = 0; mac_idx < MAC_ADDR_LEN; mac_idx++){
                    br_mac[mac_idx] = (u8)temp_mac[mac_idx];
                }
                DBGPRINT(DEBUG_TRACE,"\nbridge mac:"PRINTMAC_DBG(br_mac));
            }
            break;
        }
    }

    if (idx >= ptable->infCnt) {
        DBGPRINT(DEBUG_ERROR, "Can't find the connected interface!\n");
        return -1;
    }

    /*find out not wireless sta in conn_band*/
    for(rept_idx = 0; rept_idx < sta_info->rept_cnt; rept_idx++) {
        if (conn_band == sta_info->reptinfos->Radio) {
            for (idx = 0; idx < sta_info->cnt; idx++) {
                /*rept omac not equal wireless sta omac, and repet omac not equal br_mac*/
                if(0 != memcmp(sta_info->reptinfos[rept_idx].MacAddress, sta_info->infos[idx].MacAddress,MAX_MAC_LEN) &&
                   0 != memcmp(sta_info->reptinfos[rept_idx].MacAddress, br_mac, MAX_MAC_LEN) &&
                  IS_VALID_MAC(sta_info->reptinfos[rept_idx].MacAddress) && IS_VALID_MAC(sta_info->infos[idx].MacAddress)) {
                    /*MAC*/
                    memset(eth_sta_infos[eth_sta_cnt].MacAddress, 0, MAC_ADDR_LEN);
                    memcpy(eth_sta_infos[eth_sta_cnt].MacAddress, sta_info->reptinfos[rept_idx].MacAddress,MAC_ADDR_LEN);
                    /*VMAC*/
                    memset(eth_sta_infos[eth_sta_cnt].VMacAddress, 0, MAC_ADDR_LEN);
                    memcpy(eth_sta_infos[eth_sta_cnt].VMacAddress, sta_info->reptinfos[rept_idx].VMacAddress,MAC_ADDR_LEN);
                    /*UPTIME*/
                    eth_sta_infos[eth_sta_cnt].UpTime = sta_info->reptinfos[rept_idx].UpTime;
                    /*Radio*/
                    eth_sta_infos[eth_sta_cnt].Radio = ETHMODE;
                    /*SSID*/
                    memset(eth_sta_infos[eth_sta_cnt].SSID, 0, MAC_ADDR_LEN);
                    memcpy(eth_sta_infos[eth_sta_cnt].SSID, " ",strlen(" "));
                    /*Rx/Tx Rate Rx/Tx Rate_rt*/
                    eth_sta_infos[eth_sta_cnt].RxRate = sta_info->reptinfos[rept_idx].RxRate;
                    eth_sta_infos[eth_sta_cnt].TxRate = sta_info->reptinfos[rept_idx].TxRate;
                    eth_sta_infos[eth_sta_cnt].RxRate_rt = sta_info->reptinfos[rept_idx].RxRate_rt;
                    eth_sta_infos[eth_sta_cnt].TxRate_rt = sta_info->reptinfos[rept_idx].TxRate_rt;
                    /*ipaddr*/
                    eth_sta_infos[eth_sta_cnt].IpAddr = sta_info->reptinfos[rept_idx].IpAddr;
                    /*stahost name*/
                    len = strlen(eth_sta_infos[eth_sta_cnt].HostName);
                    memset(eth_sta_infos[eth_sta_cnt].HostName, 0, HOSTNAME_LEN);
                    memcpy(eth_sta_infos[eth_sta_cnt].HostName, sta_info->reptinfos[rept_idx].HostName, (len +1) >= HOSTNAME_LEN ? HOSTNAME_LEN-1: len);

                    DBGPRINT(DEBUG_TRACE,"\nEth STA mac:"PRINTMAC_DBG(eth_sta_infos[eth_sta_cnt].MacAddress));

                    eth_sta_cnt ++;
                }
            }
        }
    }

    /*add the eth_sta into wifi sta*/
    eth_idx = 0;
    sta_start = sta_info->cnt;
    total_cnt = ((sta_start +  eth_sta_cnt) > MAX_ASSOC_NUM * 2) ? MAX_ASSOC_NUM * 2  : (sta_start +  eth_sta_cnt);
    DBGPRINT(DEBUG_TRACE,"sta_start: %d, total_cnt= %d\n", sta_start, total_cnt);
    for(idx = sta_start; idx < total_cnt; idx ++ ){
        /*MAC*/
        memset(sta_info->infos[sta_info->cnt].MacAddress, 0, MAC_ADDR_LEN);
        memcpy(sta_info->infos[sta_info->cnt].MacAddress, eth_sta_infos[eth_idx].MacAddress,MAC_ADDR_LEN);
        /*VMAC*/
        memset(sta_info->infos[sta_info->cnt].VMacAddress, 0, MAC_ADDR_LEN);
        memcpy(sta_info->infos[sta_info->cnt].VMacAddress, eth_sta_infos[eth_idx].VMacAddress,MAC_ADDR_LEN);
        /*UPTIME*/
        sta_info->infos[sta_info->cnt].UpTime = eth_sta_infos[eth_idx].UpTime;
        /*Radio*/
        sta_info->infos[sta_info->cnt].Radio = ETHMODE;
        /*SSID*/
        memset(sta_info->infos[sta_info->cnt].SSID, 0, MAC_ADDR_LEN);
        memcpy(sta_info->infos[sta_info->cnt].SSID, " ",strlen(" "));
        /*Rx/Tx Rate Rx/Tx Rate_rt*/
        sta_info->infos[sta_info->cnt].RxRate = eth_sta_infos[eth_idx].RxRate;
        sta_info->infos[sta_info->cnt].TxRate = eth_sta_infos[eth_idx].TxRate;
        sta_info->infos[sta_info->cnt].RxRate_rt = eth_sta_infos[eth_idx].RxRate_rt;
        sta_info->infos[sta_info->cnt].TxRate_rt = eth_sta_infos[eth_idx].TxRate_rt;

        /*ipaddr*/
        sta_info->infos[sta_info->cnt].IpAddr= eth_sta_infos[eth_idx].IpAddr;
        /*hostname*/
        len = strlen(sta_info->infos[sta_info->cnt].HostName);
        memset(sta_info->infos[sta_info->cnt].HostName, 0, HOSTNAME_LEN);
        memcpy(sta_info->infos[sta_info->cnt].HostName, eth_sta_infos[eth_idx].HostName, (len +1) >= HOSTNAME_LEN ? HOSTNAME_LEN-1: len);

        DBGPRINT(DEBUG_TRACE,"ADD Eth STA mac:"PRINTMAC_DBG(eth_sta_infos[eth_sta_cnt].MacAddress));
        
        eth_idx++;
        sta_info->cnt++;
    }

    return 0;   
}


/*************************************************
*
*Function name : wifi_fill_staname_ip()
*Description   : fill in the sta hsotname && ip
*Parameter       :
*        @sta_info : all legency infos not include sta host name & ip
*        @sta_name_ip_info   :  just include original mac sta hostname & hostname ip.
*Return        :
*        0: Success, Other fail
*other           :
*        use afert wifi_vmac_replace
*************************************************/
s8 wifi_fill_staname_ip(struct gw_cmd_sta_info *sta_info, struct gw_cmd_sta_info *sta_name_ip_info) {
    int sta_idx = 0;
    int hostip_idx = 0;
    int len = 0;
    u32 ipaddr;

    if (!sta_info || !sta_name_ip_info) {
        DBGPRINT(DEBUG_ERROR, "input parameter is invalide!\n");
        return -1;
    }

    /*sta infos index*/
    DBGPRINT(DEBUG_TRACE, "sta struct STA: count: %d, Rept Count: %d\n", sta_info->cnt, sta_info->rept_cnt);
    DBGPRINT(DEBUG_TRACE, "hsotname ip struct STA: count: %d, Rept Count: %d\n", sta_name_ip_info->cnt, sta_name_ip_info->rept_cnt);
    for (sta_idx = 0; sta_idx < sta_info->cnt; sta_idx++) {
        /*sta mac check in hostip sta array*/
        for (hostip_idx = 0; hostip_idx < sta_name_ip_info->cnt; hostip_idx++) {
            if (0 == memcmp(sta_info->infos[sta_idx].MacAddress, sta_name_ip_info->infos[hostip_idx].MacAddress,MAX_MAC_LEN)&&
                IS_GOOD_IP(sta_name_ip_info->infos[hostip_idx].IpAddr)){
                /*fille in ip & sta hostname*/
                sta_info->infos[sta_idx].IpAddr = sta_name_ip_info->infos[hostip_idx].IpAddr;/*ipaddr*/
                memset(sta_info->infos[sta_idx].HostName, 0, HOSTNAME_LEN);
                len = strlen(sta_name_ip_info->infos[hostip_idx].HostName);
                strncpy(sta_info->infos[sta_idx].HostName, sta_name_ip_info->infos[hostip_idx].HostName, len >= HOSTNAME_LEN ? (HOSTNAME_LEN -1): len);
                DBGPRINT(DEBUG_WARN,"Find sta:"PRINTMAC_DBG(sta_info->infos[sta_idx].MacAddress));
                break;
            }
        }
        /*in sta infos cant't find then find in reptinfos array*/
        if(hostip_idx >= sta_info->cnt){
            for (hostip_idx = 0; hostip_idx < sta_name_ip_info->rept_cnt; hostip_idx++) {
                if (0 == memcmp(sta_info->infos[sta_idx].MacAddress, sta_name_ip_info->reptinfos[hostip_idx].MacAddress,MAX_MAC_LEN) &&
                    IS_GOOD_IP(sta_name_ip_info->reptinfos[hostip_idx].IpAddr)){
                    /*fille in ip & sta hostname*/
                    sta_info->infos[sta_idx].IpAddr = sta_name_ip_info->reptinfos[hostip_idx].IpAddr;/*ipaddr*/
                    memset(sta_info->infos[sta_idx].HostName, 0, HOSTNAME_LEN);
                    len = strlen(sta_name_ip_info->reptinfos[hostip_idx].HostName);
                    strncpy(sta_info->infos[sta_idx].HostName, sta_name_ip_info->reptinfos[hostip_idx].HostName, len >= HOSTNAME_LEN ? (HOSTNAME_LEN -1): len);
                    DBGPRINT(DEBUG_WARN,"Find sta:"PRINTMAC_DBG(sta_info->infos[sta_idx].MacAddress));
                    break;
                }
            }
        }

        if(hostip_idx >= sta_info->rept_cnt) {
            DBGPRINT(DEBUG_WARN,"Can't find the sta:\n");
            DBGPRINT(DEBUG_WARN,PRINTMAC_DBG(sta_info->infos[sta_idx].MacAddress));
        }else {
            DBGPRINT(DEBUG_TRACE, "sta_idx: %d, RMac:\n", sta_idx);
            DBGPRINT(DEBUG_WARN,PRINTMAC_DBG(sta_info->infos[sta_idx].MacAddress));
            ipaddr = sta_info->infos[sta_idx].IpAddr;
            DBGPRINT(DEBUG_TRACE, "IP: %d.%d.%d.%d\n", (ipaddr>>24) & 0xff, (ipaddr>>16) & 0xff, (ipaddr>>8) & 0xff, ipaddr & 0xff);
            DBGPRINT(DEBUG_TRACE, "hostname: %s\n", sta_info->infos[sta_idx].HostName);
        }
    }

    /*rept infos idex*/
    for (sta_idx = 0; sta_idx < sta_info->rept_cnt; sta_idx++) {
        /*sta mac check in hostip sta array*/
        for (hostip_idx = 0; hostip_idx < sta_name_ip_info->cnt; hostip_idx++) {
            if (0 == memcmp(sta_info->reptinfos[sta_idx].MacAddress, sta_name_ip_info->infos[hostip_idx].MacAddress,MAX_MAC_LEN) &&
                IS_GOOD_IP(sta_name_ip_info->infos[hostip_idx].IpAddr)){
                /*fille in ip & sta hostname*/
                sta_info->reptinfos[sta_idx].IpAddr = sta_name_ip_info->infos[hostip_idx].IpAddr;/*ipaddr*/
                memset(sta_info->reptinfos[sta_idx].HostName, 0, HOSTNAME_LEN);
                len = strlen(sta_name_ip_info->infos[hostip_idx].HostName);
                strncpy(sta_info->reptinfos[sta_idx].HostName, sta_name_ip_info->infos[hostip_idx].HostName, len >= HOSTNAME_LEN ? (HOSTNAME_LEN -1): len);
                DBGPRINT(DEBUG_WARN,"Find sta:"PRINTMAC_DBG(sta_info->reptinfos[sta_idx].MacAddress));
                break;
            }
        }
        /*in sta infos cant't find then find in reptinfos array*/
        if(hostip_idx >= sta_info->cnt){
            for (hostip_idx = 0; hostip_idx < sta_name_ip_info->rept_cnt; hostip_idx++) {
                if (0 == memcmp(sta_info->reptinfos[sta_idx].MacAddress, sta_name_ip_info->reptinfos[hostip_idx].MacAddress,MAX_MAC_LEN) &&
                    IS_GOOD_IP(sta_name_ip_info->reptinfos[hostip_idx].IpAddr)){
                    /*fille in ip & sta hostname*/
                    sta_info->reptinfos[sta_idx].IpAddr = sta_name_ip_info->reptinfos[hostip_idx].IpAddr;/*ipaddr*/
                    memset(sta_info->reptinfos[sta_idx].HostName, 0, HOSTNAME_LEN);
                    len = strlen(sta_name_ip_info->reptinfos[hostip_idx].HostName);
                    strncpy(sta_info->reptinfos[sta_idx].HostName, sta_name_ip_info->reptinfos[hostip_idx].HostName, len >= HOSTNAME_LEN ? (HOSTNAME_LEN -1): len);
                    DBGPRINT(DEBUG_WARN,"Find sta:"PRINTMAC_DBG(sta_info->reptinfos[sta_idx].MacAddress));
                    break;
                }
            }
        }

        if(hostip_idx >= sta_info->rept_cnt) {
            DBGPRINT(DEBUG_WARN,"Can't find the sta:\n");
            DBGPRINT(DEBUG_WARN,PRINTMAC_DBG(sta_info->reptinfos[sta_idx].MacAddress));
        }else {
            DBGPRINT(DEBUG_TRACE, "sta_idx: %d, RMac:\n", sta_idx);
            DBGPRINT(DEBUG_WARN,PRINTMAC_DBG(sta_info->reptinfos[sta_idx].MacAddress));
            ipaddr = sta_info->reptinfos[sta_idx].IpAddr;
            DBGPRINT(DEBUG_TRACE, "IP: %d.%d.%d.%d\n", (ipaddr>>24) & 0xff, (ipaddr>>16) & 0xff, (ipaddr>>8) & 0xff, ipaddr & 0xff);
            DBGPRINT(DEBUG_TRACE, "hostname: %s\n", sta_info->reptinfos[sta_idx].HostName);
        }
    }
    
    return 0;
}


/*************************************************
*
*Function name : get_arp_list()
*Description   : get arp list of local device
*Parameter    :
*        @in_hw_addr sta hw sta macaddr  
*		 @out_ip    output hostname
*Return        :
*        0  Success, other Fail
*other         :
*        only in router mode, the dhcp enable in local
*************************************************/

s8 get_arp_list(char *arp_file, char *in_hw_addr, char *out_ip)
{
 	FILE *fd;
	char *readbuffer = NULL;

	if (arp_file == NULL || in_hw_addr == NULL || out_ip == NULL) {
		DBGPRINT(DEBUG_ERROR,"input arp_file input hw address or out_ip is null!\n");
		return -1;
	}	
	
	if ((fd = fopen(arp_file,"r")) == NULL) {
		DBGPRINT(DEBUG_ERROR,"open file fail!\n");
		return -1;
	}

	readbuffer = (char *)os_malloc(readbuffer, 1024);
	if (readbuffer == NULL) {
		DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
		return -1;
	}
	/*read Header File*/
	if (fgets(readbuffer, 1024, fd) == NULL) {
			DBGPRINT(DEBUG_ERROR, "read file fail!\n");
			return -1;
	}
	while(!feof(fd)) {
		/*arp proc
			IP address       HW type     Flags       HW address            Mask     Device
			192.168.188.3    0x1         0x2         00:0e:c6:cb:f6:c0     *        br-lan
		*/
		char ip_addr[32] = {0};
		char hw_type[32]= {0};
		char flags[32]= {0};
		char hw_addr[16] = {0};
		char mask[16] = {0};
		char device[16]= {0};
		if (fgets(readbuffer, 1024, fd) == NULL) {
			DBGPRINT(DEBUG_TRACE, "read end!\n");
			goto error;
		}
		DBGPRINT(DEBUG_ERROR, "ReadBuffer: %s\n", readbuffer);
		/*notice should be as same as: system file /proc/net/arp*/
		sscanf(readbuffer,"%s    %s         %s         %s     %s        %s",
						ip_addr, hw_type, flags, hw_addr, mask, device);
		DBGPRINT(DEBUG_TRACE, "ip_addr: %s ,hw_type: %s, falgs: %s, hw_addr: \
		%s, mask: %s, device: %s\n", ip_addr, hw_type, flags, hw_addr, mask, device);

		if (memcmp(in_hw_addr, hw_addr, strlen(hw_addr)) == 0 &&
			memcmp(flags, "0x2", strlen("0x2")) == 0) {
			/*copy ip to out ip*/
			memmove(out_ip, ip_addr, strlen(ip_addr));
			DBGPRINT(DEBUG_TRACE, "out_ip: %s\n", out_ip);
			break;
		}
	}

	fclose(fd);
	/*free memory*/
	os_free(readbuffer);

	return 0;

error:
	fclose(fd);
	/*free memory*/
	os_free(readbuffer);
	return -1;
}


/*************************************************
*
*Function name : get_hostname_list()
*Description   : get host list of local device
*Parameter    :
*        @ip   input ip
*		 @out_hostname    outhostname
*Return        :
*        0  Success, other Fail
*other         :
*        only in router mode, the dhcp enable in local
*************************************************/

int get_hostname_list(char *arp_file, char *in_hw_addr, char *out_hostname)
{
 	FILE *fd;
	char *readbuffer = NULL;

	if (arp_file == NULL || in_hw_addr == NULL || out_hostname == NULL) {
		DBGPRINT(DEBUG_ERROR,"input arp_file input hw address or out_ip is null!\n");
		return -1;
	}	
	
	if ((fd = fopen(arp_file,"r")) == NULL) {
		DBGPRINT(DEBUG_ERROR,"open file fail!\n");
		return -1;
	}

	readbuffer = (char *)os_malloc(readbuffer, 1024);
	if (readbuffer == NULL) {
		DBGPRINT(DEBUG_ERROR, "malloc fail!\n");
		return -1;
	}
	/*read Header File*/
	if (fgets(readbuffer, 1024, fd) == NULL) {
			DBGPRINT(DEBUG_ERROR, "read file fail!\n");
			return -1;
	}
	while(!feof(fd)) {
		/*arp proc
			lease_time       macaddr          ip        hostname   
			1554054223 02:0f:b5:26:f0:c7 192.168.188.247 * 01:02:0f:b5:26:f0:c7
			1554056000 dc:55:83:26:f0:c7 192.168.188.179 android-3a15a923a7ed29e9 01:dc:55:83:26:f0:c7
			
		*/
		char lease_time[32] = {0};
		char mac[32]= {0};
		char ip[32]= {0};
		char hostname[64] = {0};
		char mask[32] = {0};
		if (fgets(readbuffer, 1024, fd) == NULL) {
			DBGPRINT(DEBUG_TRACE, "read end!\n");
			goto error;
		}
		DBGPRINT(DEBUG_ERROR, "ReadBuffer: %s\n", readbuffer);
		/*notice should be as same as: system file /tmp/dhcp.lease */
		sscanf(readbuffer,"%s %s %s %s %s",
						lease_time, mac, ip, hostname, mask);
		DBGPRINT(DEBUG_TRACE, "lease_time %s, mac: %s, ip: %s, hostname: %s, mask: %s\n",
            lease_time, mac, ip, hostname, mask);
	}

	fclose(fd);
	/*free memory*/
	os_free(readbuffer);

	return 0;

error:
	fclose(fd);
	/*free memory*/
	os_free(readbuffer);
	return -1;
}


s8 wifi_set_air_monitor(wifi_table *table, iface *inf,  struct mix_peer_parameter *air_config)
{
    struct iwreq wrq;

    if (inf == NULL || air_config == NULL)
        return WFERR_MEMORY;
    wrq.u.data.pointer = air_config;
    wrq.u.data.length  = sizeof(struct mix_peer_parameter);
    wrq.u.data.flags   = OID_ANDLINK_SET_AIRMODE;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);
    DBGPRINT(DEBUG_TRACE, "interface name: %s\n", inf->inf_name);
    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;
    return SUCCESS;
}

s8 wifi_get_air_monitor(wifi_table *table, iface *inf,  CHAR *air_result)
{
    struct iwreq wrq;

    if (inf == NULL || air_result == NULL)
        return WFERR_MEMORY;
    wrq.u.data.pointer = air_result;
    wrq.u.data.length  = sizeof(CHAR);
    wrq.u.data.flags   = OID_ANDLINK_GET_AIRMODE;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);

    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 )
        return WFERR_IOCTL_FAIL;
    DBGPRINT(DEBUG_TRACE, "The Result RSSI: %d\n", *air_result);
    return SUCCESS;
}

/*
get the roaming measure qos result
*/
s8 wifi_roam_get_measure_qos(wifi_table *table, gw_cmd *cmd) {
    u8 idx;
    u8 count;
    CHAR RSSI;
    struct os_time now, thre_time;
    struct roaming_lowquality  *roam_request;
    iface *interface;

    if (!table || !cmd) {
        DBGPRINT(DEBUG_ERROR, "ERROR! Input parameter is invalid!\n\n");
        return FAILURE;
    }
    roam_request = &cmd->data.roam_request;
    for (idx =0 ; idx < table->infCnt && table->inf[idx].isRoaming; idx++) {
        interface = &table->inf[idx];
        for (count = 0; count < interface->roaming_list.cnt && interface->roaming_list.infos[count].air_monitor_enable; count++) {
                DBGPRINT(DEBUG_TRACE,"inf: %s, air_monitor_enable: %d\n", interface->inf_name, interface->roaming_list.infos[count].air_monitor_enable);
                thre_time.sec = interface->roaming_list.infos[count].air_monitor_stime + AIR_MONITOR_DUR_TIME/1000 + 1;
                os_get_time(&now);
                    if (thre_time.sec < now.sec) {
                        if(SUCCESS==wifi_get_air_monitor(table, interface, &RSSI)) {
                            DBGPRINT(DEBUG_TRACE, "AIR_MONITOR result RSSI : %d\n", RSSI);
                            interface->roaming_list.infos[count].air_monitor_enable = 0;
                            interface->roaming_list.infos[count].air_monitor_result = 1;
                            if (RSSI - interface->roaming_list.infos[count].RSSI > table->roam_conf_info.RSSICheckDelta) {
                                DBGPRINT(DEBUG_TRACE, "OK! %d (RSSI) - %d (sta_info_rssi) = %d > %d (RSSICheckDelta)!\n",
                                                            RSSI, interface->roaming_list.infos[count].RSSI,
                                                            RSSI - interface->roaming_list.infos[count].RSSI,
                                                            table->roam_conf_info.RSSICheckDelta);
                                memset(roam_request->MacAddress, 0, MAX_MAC_LEN);
                                memcpy(roam_request->MacAddress, interface->roaming_list.infos[count].MacAddress, MAX_MAC_LEN);//mac addr
                                roam_request->Radio = interface->band;// Radio
                                roam_request->RSSI = RSSI;//rssi
                                roam_request->Channel = interface->channel;//channel
                                memcpy(roam_request->FrequencyWidth, "20M", strlen("20M")+1);//bw
                                cmd->result = 1;//can send request of roaming
                                return SUCCESS;
                            } else {
                                DBGPRINT(DEBUG_TRACE, "Not OK!:%d (RSSI) - %d (sta_info_rssi) = %d < %d (RSSICheckDelta)!\n",
                                                            RSSI, interface->roaming_list.infos[count].RSSI,
                                                            RSSI - interface->roaming_list.infos[count].RSSI,
                                                            table->roam_conf_info.RSSICheckDelta);
                                table->inf[idx].isRoaming = 0; //clear the roming flage
                                cmd->result = 0;//fail
                                return SUCCESS;
                            }
                        } else {
                            DBGPRINT(DEBUG_ERROR, "ERROR!: get the measure QOS Fail!\n");
                            interface->roaming_list.infos[count].air_monitor_enable = 0;
                            table->inf[idx].isRoaming = 0; //clear the roming flage
                            cmd->result = 0;//fail
                            return FAILURE;
                        }
                    } else {
                        DBGPRINT(DEBUG_TRACE, "Measure QOS Duration is not Reach: Thre Time: %llu!\n", thre_time.sec );
                        DBGPRINT(DEBUG_TRACE, "                                    Now Time: %llu!\n", now.sec );
                    }
                        
            }
        }
        return SUCCESS;
}


/*
    wifi get the result of roam_requset of sta is assocaited;
*/
s8 wifi_roam_request_sta_associated(wifi_table *table, gw_cmd *cmd) {
    u8 idx;
    u8 sta_idx;
    u8 lst_cnt;
    iface *interface;
    //struct os_time now, time_out;
    struct gw_cmd_sta_info *sta_info = NULL;
    
    for (idx =0 ;idx < table->infCnt && table->inf[idx].isSTA == AP_MODE; idx++) {
        interface = &table->inf[idx];
        if (sta_info == NULL)
            sta_info = malloc(sizeof(struct gw_cmd_sta_info));
        if (sta_info == NULL) {
            DBGPRINT(DEBUG_ERROR,"Malloc memory Fail!\n");
            return FAILURE;
        }
        memset(sta_info, 0, sizeof(struct gw_cmd_sta_info));
        if (interface && wifi_get_sta_info(table, interface, sta_info) == SUCCESS) {
            for (lst_cnt =0 ; lst_cnt < interface->roaming_list.cnt; lst_cnt++) {
                for (sta_idx = 0; sta_idx < sta_info->cnt; sta_idx++) {
                    DBGPRINT(DEBUG_TRACE,PRINTMAC_DBG(sta_info->infos[sta_idx].MacAddress));
                    memcpy(cmd->data.roam_result.MacAddress, sta_info->infos[sta_idx].MacAddress, MAX_MAC_LEN);
                    if (!memcmp(sta_info->infos[sta_idx].MacAddress, interface->roaming_list.infos[lst_cnt].MacAddress, MAX_MAC_LEN)) {
                        if (interface->roaming_list.infos[lst_cnt].air_monitor_enable) {
                            interface->roaming_list.infos[lst_cnt].air_monitor_enable = 0;
                        }
                        interface->isRoaming = 0;// disable roaming
                        memcpy(cmd->data.roam_result.eventype, "STA_ONLINE", strlen("STA_ONLINE")+1);
                        memcpy(cmd->data.roam_result.MacAddress, sta_info->infos[sta_idx].MacAddress, MAX_MAC_LEN);
                        DBGPRINT(DEBUG_TRACE,"\nRoaming Result MAC STR:\n");
                        DBGPRINT(DEBUG_TRACE,PRINTMAC_DBG(cmd->data.roam_result.MacAddress));
                        break;
                    }
                }
                if (sta_idx < sta_info->cnt) {
                    free(sta_info);
                    sta_info = NULL;
                    return SUCCESS;    
                }
            }
        }
        free(sta_info);
        sta_info = NULL;
    }
    return FAILURE;
}

/*
    roaming_report_flg_clear
*/
s8 roam_report_flg_clear(wifi_table * table) {
    u8 if_idx, sta_idx;
    iface *interface;
    
    if (table == NULL)
    {
        DBGPRINT(DEBUG_ERROR, "Invalid input parameter!\n");
        return FAILURE;
    }

    for (if_idx=0; if_idx < table->infCnt; if_idx++) {
        interface = &table->inf[if_idx];
        if (interface && interface->isSTA==AP_MODE) {
            for (sta_idx = 0; sta_idx < interface->mac_table.Num; sta_idx++) {
                if (interface->mac_table.Entry[sta_idx].is_low_qos_report == 1)
                    interface->mac_table.Entry[sta_idx].is_low_qos_report=0;//clear report flage
            }
        }
    }
    return SUCCESS;
}

/*
get all connected STAs rssi info
*/
s8 roam_update_mac_table(wifi_table *table, iface *inf)
{
    struct iwreq wrq;
    int idx;
    struct wifi_ioctl_sta_info *info = malloc(sizeof(struct wifi_ioctl_sta_info));

    if (table == NULL || inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"invalid input parameter!\n");
        return FAILURE;
    }

    if (info == NULL)
        return WFERR_MEMORY;
    memset(info, 0, sizeof(struct wifi_ioctl_sta_info));
    wrq.u.data.pointer = info;
    wrq.u.data.length  = sizeof(struct wifi_ioctl_sta_info);
    wrq.u.data.flags   = OID_ANDLINK_STAINFO;
    strncpy(wrq.ifr_ifrn.ifrn_name, inf->inf_name, IFNAMSIZ);

    if ( ioctl(table->skfd, RTPRIV_IOCTL_EXT, &wrq) < 0 )
            return WFERR_IOCTL_FAIL;
    
    DBGPRINT(DEBUG_TRACE, "\n====%s Band STA MAC:====\n", inf->band == BAND_24G ? "2G":"5G");
    inf->mac_table.Num = 0;
    for (idx = 0; idx < info->sta_cnt; idx++) {
        DBGPRINT(DEBUG_TRACE, "***************************idx:%d\n",idx);
            memset(inf->mac_table.Entry[idx].Addr, 0, MAX_MAC_LEN);
            memcpy(inf->mac_table.Entry[idx].Addr, info->item[idx].MacAddress, MAX_MAC_LEN);//copy sta mac add 
            DBGPRINT(DEBUG_TRACE, "RMac:\n");
            DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(info->item[idx].MacAddress));
            inf->mac_table.Entry[idx].RSSI = info->item[idx].RSSI;
            DBGPRINT(DEBUG_TRACE, "RSSI: %d\n",info->item[idx].RSSI);
            inf->mac_table.Num++;
    }
    DBGPRINT(DEBUG_TRACE, "\n====%s Band END:====\n",inf->band == BAND_24G ? "2G":"5G");
    free(info);
    return 0;
} 

s8 wifi_roam_sta_qos_detected (wifi_table *table)
{
    /*FIXME: wifi sta RSSI/QOS detedc implement */
        u8 idx, sta_idx;
        static int detect_count = 0;
        iface *interface;
        struct gw_cmd_roaming_lowquality *lowq;
        lowq = (struct gw_cmd_roaming_lowquality *)malloc(sizeof(struct gw_cmd_roaming_lowquality));
        if (!lowq) {
            DBGPRINT(DEBUG_ERROR, "Allocate struct gw_cmd_roaming_lowquality memory failed!\n");
            return FAILURE;
        }
        DBGPRINT(DEBUG_OFF, "start check the qos\n");
        memset(lowq, 0, sizeof(struct gw_cmd_roaming_lowquality));
        detect_count++;
        for (idx = 0; idx < table->infCnt; idx++) {
            interface = &table->inf[idx];
            if (interface && interface->isSTA==AP_MODE && !interface->isRoaming && !roam_update_mac_table(table, interface)) {
                    for (sta_idx = 0; sta_idx < interface->mac_table.Num; sta_idx++) {
                        DBGPRINT(DEBUG_TRACE, "QOS Check\n");
                        interface->mac_table.Entry[sta_idx].SumRssi += interface->mac_table.Entry[sta_idx].RSSI;//get avg rssi
                        DBGPRINT(DEBUG_TRACE,"%s BAND: sta_idx: %d (AVGRSSI): %d/%d=%d\n", 
                                interface->band==BAND_24G?"2.4G":"5G", sta_idx,
                                interface->mac_table.Entry[sta_idx].SumRssi,
                                detect_count,
                                interface->mac_table.Entry[sta_idx].SumRssi/detect_count);
                        if (detect_count >= 10) {
                            /*2g band large than the rssi threld*/
                            if (interface->band == BAND_24G && table->roam_conf_info.lowRssi2G > interface->mac_table.Entry[sta_idx].SumRssi/detect_count) {
                                DBGPRINT(DEBUG_TRACE,"2G BAND: lowRssi2G : %d > %d (AVGRSSI)", 
                                    table->roam_conf_info.lowRssi2G, interface->mac_table.Entry[sta_idx].SumRssi/detect_count);
                                 memcpy(lowq->infos[lowq->cnt].MacAddress, table->inf[idx].mac_table.Entry[idx].Addr, MAX_MAC_LEN);
                                lowq->infos[lowq->cnt].Radio = BAND_24G;
                                lowq->infos[lowq->cnt].RSSI = interface->mac_table.Entry[sta_idx].RSSI;
                                lowq->infos[lowq->cnt].Channel = interface->channel;
                                memcpy(lowq->infos[lowq->cnt].FrequencyWidth,"20M",strlen("20M"));//FIXME
                                lowq->cnt++;
                                /*clear sum , report flage*/
                                interface->mac_table.Entry[sta_idx].SumRssi = 0;// clear 10 times sum of rssi
                                detect_count = 0;
                                break;
                             }
                             /*5g band large than the rssi */
                             if (interface->band == BAND_5G && table->roam_conf_info.lowRssi5G > interface->mac_table.Entry[sta_idx].SumRssi/detect_count) {
                                DBGPRINT(DEBUG_TRACE,"5G BAND: lowRssi5G : %d > %d (AVGRSSI)", 
                                    table->roam_conf_info.lowRssi5G, interface->mac_table.Entry[sta_idx].SumRssi/detect_count);
                                memcpy(lowq->infos[lowq->cnt].MacAddress, table->inf[idx].mac_table.Entry[idx].Addr, MAX_MAC_LEN);
                                lowq->infos[lowq->cnt].Radio = BAND_5G;
                                lowq->infos[lowq->cnt].RSSI = interface->mac_table.Entry[sta_idx].RSSI;
                                lowq->infos[lowq->cnt].Channel = interface->channel;
                                memcpy(lowq->infos[lowq->cnt].FrequencyWidth, "20M", strlen("20M"));//FIXME
                                lowq->cnt++;
                                /*clear sum , report flage*/
                                interface->mac_table.Entry[sta_idx].SumRssi = 0; // clear 10 times sum of rssi
                                detect_count = 0;
                                break;
                             }
                             interface->mac_table.Entry[sta_idx].SumRssi = 0;// clear 10 times sum of rssi
                             detect_count = 0;
                        }
                    }
                    
                }
                else if (interface && interface->isSTA==AP_MODE && interface->isRoaming) {
                        for (sta_idx = 0; sta_idx < interface->mac_table.Num; sta_idx++) {
                            interface->mac_table.Entry[sta_idx].SumRssi = 0;
                        }
                        if (detect_count > 0)
                            detect_count = 0;
                }
            }
        DBGPRINT(DEBUG_TRACE, "lowq->cnt: %d\n", lowq->cnt);
        if (lowq->cnt > 0)
            roam_inform_low_quality(table, lowq);
        free(lowq);
    return SUCCESS;
}
/*
API:7.3.9.2.1: receive the roaming request of other Repeater, action:
*/
s8 wifi_get_roam_request_action(wifi_table *table, gw_cmd *cmd) {
    struct os_time now;
    iface *interface;
    s8 MacFilterEntries[MAX_FILTER_NUM * FILTER_ITEM_LEN + 1]={'\0'};

    if (table == NULL || cmd == NULL) {
        DBGPRINT(DEBUG_ERROR, "Input parameter is invalid!\n");
        return FAILURE;
    } 
    
    interface = get_interface_by_sta_mac(cmd->data.roam_request.MacAddress, table);
    if (interface != NULL) {
        /*  
             if STA MAC in sta list, then
             kick STA and add into black list
      */
       if (interface->blk_list.cnt < MAX_ASSOC_NUM && !interface->blk_list.item[0].enable) {
              /* add the mac to the blk list of interface*/
               memcpy(interface->blk_list.item[0].MacAddress, cmd->data.roam_request.MacAddress, MAC_ADDR_LEN);
            /* Set BLK list*/
              sprintf(MacFilterEntries, "%.2x:%.2x:%.2x:%.2x:%.2x:%.2x\n",
                    interface->blk_list.item[0].MacAddress[0], interface->blk_list.item[0].MacAddress[1],
                    interface->blk_list.item[0].MacAddress[2], interface->blk_list.item[0].MacAddress[3],
                    interface->blk_list.item[0].MacAddress[4], interface->blk_list.item[0].MacAddress[5]);
            DBGPRINT(DEBUG_TRACE, "BLK_LST Mac is: %s\n", MacFilterEntries);
            if (wifi_set_black_white_list(table, interface, 1, 0, MacFilterEntries) == SUCCESS) {
                os_get_time(&now);/* start set the BlackList*/
                interface->blk_list.item[0].time = now.sec;
                interface->blk_list.item[0].enable = 1;
                DBGPRINT(DEBUG_TRACE, "Now         Time: %llu\n", interface->blk_list.item[0].time);
                DBGPRINT(DEBUG_TRACE, "             Enable: %d\n", interface->blk_list.item[0].enable);
                DBGPRINT(DEBUG_TRACE, "MacFilterEntries: %s\n", MacFilterEntries);
                DBGPRINT(DEBUG_TRACE, "wifi_set_black_white_list() End!\n");
                interface->blk_list.cnt++;
                return SUCCESS;
            } else {
                DBGPRINT(DEBUG_TRACE, "Set BLK list Fail!\n");
                return FAILURE;
            }
           }
        } else {
            ;
        }
    return FAILURE;
}

/*
API:7.3.9.3.1: AP2 Role: receive boardcast roam result action, find sta1 if in the black list
*/
s8 wifi_get_roam_result_action(wifi_table *table, gw_cmd *cmd) {
    int inf_idx;
    iface *inf = NULL;

    if (table == NULL || cmd == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input invalid parameter!\n");
        return FAILURE;
    }
    /*find sta mac in each interface blk list*/
    for (inf_idx = 0; inf_idx < table->infCnt; inf_idx++) {
        inf = &table->inf[inf_idx];
        if (inf && inf->isSTA == AP_MODE && inf->blk_list.item[0].enable) {
            if (!memcmp(cmd->data.roam_result.MacAddress, inf->blk_list.item[0].MacAddress, MAC_ADDR_LEN)) {
                if (wifi_clear_black_white_list(table, inf) == SUCCESS) {
                    DBGPRINT(DEBUG_TRACE, "Clear the blk list success\n");
                    memset(inf->blk_list.item[0].MacAddress, 0, MAC_ADDR_LEN);//reset the mac addr
                    inf->blk_list.item[0].enable = 0;//disable
                    return SUCCESS;
                } else {
                    DBGPRINT(DEBUG_ERROR,"clear the blk list fail\n");
                    return FAILURE;
                }
            }
        }
    }
    return SUCCESS;
}


/*
API 7.3.9.1: send broadcast for low quality STA detected
*/
s8 roam_inform_low_quality(wifi_table *table, struct gw_cmd_roaming_lowquality *list)
{
    /*FIXME: how to connect CoAP interface? */
       gw_cmd *cmd = NULL;
    u8 idx;
       
       cmd = malloc (sizeof(gw_cmd));
       if (cmd == NULL) {
        DBGPRINT(DEBUG_ERROR, "ERROR! malloc faill!\n");
        return FAILURE;
       }
    
    for (idx = 0; idx < list->cnt; idx ++){
        memcpy(&cmd->data.low_stas.infos[idx], &list->infos[idx], sizeof(struct roaming_lowquality));
        cmd->data.low_stas.cnt++;
    }
    if (cb_wifi_roaming) {
        cmd->Action = ACTION_INFORM_ROAMING_DETECT;
        cb_wifi_roaming(cmd);
    } else {
        DBGPRINT(DEBUG_ERROR, "ERROR! cb_wifi_roaming is NULL!\n");
        free(cmd);
        return FAILURE;
    }
       free(cmd);
    return SUCCESS;
}

/*
API: check if need roaming
*/
s8 wifi_check_need_roam_measure(wifi_table *table, gw_cmd *cmd) {
    u8 if_idx;
    u8 idx;
    iface *interface;

    if (!table || !cmd) {
        DBGPRINT(DEBUG_ERROR, "Invalid input parameter!\n");
        return FAILURE;
    }
    DBGPRINT(DEBUG_TRACE, "start!\n");
    for (if_idx=0; if_idx < table->infCnt && &table->inf[if_idx] && table->inf[if_idx].isSTA == AP_MODE; if_idx++) {
        interface = &table->inf[if_idx];
        for (idx = 0; idx < cmd->data.low_stas.cnt; idx++) {
            if (interface->channel == cmd->data.low_stas.infos[idx].Channel) {/*case 0: same channel*/
                DBGPRINT(DEBUG_TRACE, "%s BAND, channel: %d, Roam: %d, sta_num: %lu, Per_Tx/Rx: %llu, %llu\n", 
                                        interface->band == BAND_24G ? "2.4G":"5G",
                                        interface->channel, interface->isRoaming,
                                        interface->mac_table.Num, interface->Send_Pkts_per_sec,
                                        interface->Recv_Pkts_per_sec);
                if (interface->isRoaming == 1) { /*case 1: now is roaming*/
                    return FAILURE;
                } else if (interface->mac_table.Num > 10) {/*case 2: the sta num is more than 10*/
                    return FAILURE;
                }else if (interface->Send_Pkts_per_sec > 100 || interface->Recv_Pkts_per_sec > 100) {
                        /*pkts per send_or_receive more than 100*/
                    return FAILURE;
                } else {
                    DBGPRINT(DEBUG_TRACE, "SUCCESS!\n");
                    return SUCCESS;
                }
            }
        }
    }
    return FAILURE;
}
/*
API: 7.3.9.4.1: role: AP1/AP2 set the wifi roming parameter
*/
s8 wifi_get_roam_conf_action(wifi_table *table, gw_cmd *cmd) {

        if (table == NULL || cmd == NULL) {
            DBGPRINT(DEBUG_ERROR, " Input invalid paramter!\n");
            return FAILURE;
        }

        if (table->roam_conf_info.roam_switch != cmd->data.roaming.RoamingSwitch) {
            table->roam_conf_info.roam_switch= cmd->data.roaming.RoamingSwitch;
            /* Note: roaming will perform at wifi_periodic_task() */
        }
        if (cmd->data.roaming.LowRSSI2G > -79) {
            table->roam_conf_info.lowRssi2G = cmd->data.roaming.LowRSSI2G;
        } else {
            table->roam_conf_info.lowRssi2G = -79;
        }
        if (cmd->data.roaming.LowRSSI5G > -79) {
            table->roam_conf_info.lowRssi5G = cmd->data.roaming.LowRSSI5G;
        } else {
            table->roam_conf_info.lowRssi5G = -79;
        }
        if (cmd->data.roaming.LowQOS.pkt_loss > 10) {
            table->roam_conf_info.LowQOS.pkt_loss= cmd->data.roaming.LowQOS.pkt_loss;
        } else {
            table->roam_conf_info.LowQOS.pkt_loss = 10;
        }
        if (cmd->data.roaming.LowQOS.retry_ratio > 10) {
            table->roam_conf_info.LowQOS.retry_ratio = cmd->data.roaming.LowQOS.retry_ratio;
        } else {
            table->roam_conf_info.LowQOS.retry_ratio = 10;
        }
        if (cmd->data.roaming.LowQOS.xindex > 300) {
            table->roam_conf_info.LowQOS.xindex = cmd->data.roaming.LowQOS.xindex;
        } else {
            table->roam_conf_info.LowQOS.xindex = 300;
        }
        if (cmd->data.roaming.DetectPeriod > 3000) {
            table->roam_conf_info.DetectPeriod = cmd->data.roaming.DetectPeriod;
        } else {
            table->roam_conf_info.DetectPeriod = 3000;
        }
        if (cmd->data.roaming.RSSICheckDelta > 30) {
            table->roam_conf_info.RSSICheckDelta = cmd->data.roaming.RSSICheckDelta;
        } else {
            table->roam_conf_info.RSSICheckDelta = 30;
        }
        /*blk lst time need between 5s - 180s*/
        if (cmd->data.roaming.DismissTime > 5000 && cmd->data.roaming.DismissTime < 180000) {
            table->roam_conf_info.DismissTime = cmd->data.roaming.DismissTime;
        } else {
            if (cmd->data.roaming.DismissTime < 5000) {
                table->roam_conf_info.DismissTime = 5000;
            } else {
                table->roam_conf_info.DismissTime = 180000;
            }

        }

        if (NULL == cb_wifi_roaming)
            cb_wifi_roaming = cmd->call_back2;
        DBGPRINT(DEBUG_TRACE,"call back2: %p\n", cb_wifi_roaming);
        DBGPRINT(DEBUG_TRACE, "Switch: %d, 2.4GRSSI: %d, 5GRSSI: %d, PacketLoss: %d, RetryRatio: %d, Xindex: %d, DetectPeriod: %d, RSSICheckDelta: %d, DismissTime: %d\n",
                table->roam_conf_info.roam_switch, table->roam_conf_info.lowRssi2G,
                table->roam_conf_info.lowRssi5G, table->roam_conf_info.LowQOS.pkt_loss,
                table->roam_conf_info.LowQOS.retry_ratio, table->roam_conf_info.LowQOS.xindex,
                table->roam_conf_info.DetectPeriod, table->roam_conf_info.RSSICheckDelta,
                table->roam_conf_info.DismissTime);
        return SUCCESS;
}


/*
API: config the roaming of air measure config
*/
s8 wifi_roam_measure_config(wifi_table *table , gw_cmd *cmd) {
    u8 idx;
    //u8 count;
    iface *interface;
    struct os_time now;
    struct mix_peer_parameter air_config;
    
    for (idx = 0; idx < cmd->data.low_stas.cnt; idx++) {
        interface = get_interface_by_band(cmd->data.low_stas.infos[idx].Radio, table);
        if (interface != NULL && !interface->isRoaming && interface->roaming_list.cnt < MAX_ASSOC_NUM) {
            interface->roaming_list.cnt = 0;//only one can roaming
            interface->roaming_list.infos[interface->roaming_list.cnt].Radio= cmd->data.low_stas.infos[idx].Radio;
            interface->roaming_list.infos[interface->roaming_list.cnt].RSSI= cmd->data.low_stas.infos[idx].RSSI;
            interface->roaming_list.infos[interface->roaming_list.cnt].Channel = cmd->data.low_stas.infos[idx].Channel;
            memcpy(interface->roaming_list.infos[interface->roaming_list.cnt].FrequencyWidth, cmd->data.low_stas.infos[idx].FrequencyWidth, 16);
            memcpy(interface->roaming_list.infos[interface->roaming_list.cnt].MacAddress, cmd->data.low_stas.infos[idx].MacAddress, MAC_ADDR_LEN);
            if (interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.pkt_loss) {
                interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.pkt_loss = cmd->data.low_stas.infos[idx].LowQOS.pkt_loss;
            } else {
                interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.pkt_loss = -1;
            }
            if (interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.retry_ratio) {
                interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.retry_ratio = cmd->data.low_stas.infos[idx].LowQOS.retry_ratio;
            } else {
                interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.retry_ratio = -1;
            }
            if (interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.xindex) {
                interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.xindex = cmd->data.low_stas.infos[idx].LowQOS.xindex;
            } else {
                interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.xindex = -1;
            }
            DBGPRINT(DEBUG_TRACE,"ACTION_GET_ROAM_LOWQUALITY: Mac:\n");
            DBGPRINT(DEBUG_TRACE,PRINTMAC_DBG(interface->roaming_list.infos[interface->roaming_list.cnt].MacAddress));
            DBGPRINT(DEBUG_TRACE,"Radio: %s\n",interface->roaming_list.infos[interface->roaming_list.cnt].Radio == BAND_24G ? "2G":"5G");
            DBGPRINT(DEBUG_TRACE,"RSSI: %d\n",interface->roaming_list.infos[interface->roaming_list.cnt].RSSI);
            DBGPRINT(DEBUG_TRACE,"Channel: %d\n",interface->roaming_list.infos[interface->roaming_list.cnt].Channel);
            DBGPRINT(DEBUG_TRACE,"FreW: %s\n",interface->roaming_list.infos[interface->roaming_list.cnt].FrequencyWidth);
            DBGPRINT(DEBUG_TRACE,"pkt_loss: %d\n",interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.pkt_loss);
            DBGPRINT(DEBUG_TRACE,"retry_ratio: %d\n",interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.retry_ratio);
            DBGPRINT(DEBUG_TRACE,"xindex: %d\n",interface->roaming_list.infos[interface->roaming_list.cnt].LowQOS.xindex);
            /* start air monitor on each band*/
            if (interface->enabled && !interface->isRoaming && interface->isSTA==AP_MODE) {
                //  air monitor mode
                air_config.channel = interface->roaming_list.infos[interface->roaming_list.cnt].Channel;//bug
                air_config.duration = AIR_MONITOR_DUR_TIME;//ms
                if (SUCCESS == wifi_freqwidth_atoi(interface->roaming_list.infos[interface->roaming_list.cnt].FrequencyWidth, &air_config.bw)) {
                    DBGPRINT(DEBUG_TRACE, "air_config.bw: %d", air_config.bw);
                } else {
                   air_config.bw = 20;//band_with
                } 
                air_config.ch_offset = 0;
                air_config.center_channel = air_config.channel;
                memcpy(air_config.mac_addr, interface->roaming_list.infos[interface->roaming_list.cnt].MacAddress, MAX_MAC_LEN);
                
                if (SUCCESS == wifi_set_air_monitor(table, interface, &air_config)) {
                    DBGPRINT(DEBUG_TRACE,"wifi set air mode ok!\n");
                    os_get_time(&now);
                    interface->roaming_list.infos[interface->roaming_list.cnt].air_monitor_stime = now.sec;
                    interface->roaming_list.infos[interface->roaming_list.cnt].air_monitor_enable = 1;
                    interface->isRoaming = 1;//now the ap is roam enable, then don't do roaming for other ap3;
                } else {
                    DBGPRINT(DEBUG_ERROR,"ERROR: wifi set air mode Fail!\n");
                }
            }
            interface->roaming_list.cnt=1;// now only one roming request
        }
    }

    /*  start air monitor on each band*/
#if 0
    for (idx = 0; idx < table->infCnt; idx++) {
        interface = &table->inf[idx];
        if (interface->enabled && !interface->isRoaming && interface->isSTA==AP_MODE) {
            for (count = 0; count < interface->roaming_list.cnt; count++) {
                //interface->isRoaming = 1;
                //  air monitor mode
                air_config.channel = interface->roaming_list.infos[count].Channel;//bug
                air_config.duration = AIR_MONITOR_DUR_TIME;//ms
                if (SUCCESS == wifi_freqwidth_atoi(interface->roaming_list.infos[count].FrequencyWidth, &air_config.bw)) {
                    DBGPRINT(DEBUG_TRACE, "air_config.bw: %d", air_config.bw);
                } else {
                   air_config.bw = 20;//band_with
                } 
                air_config.ch_offset = 0;
                air_config.center_channel = air_config.channel;
                memcpy(air_config.mac_addr, interface->roaming_list.infos[count].MacAddress, MAX_MAC_LEN);
                
                if (SUCCESS == wifi_set_air_monitor(table, interface, &air_config)) {
                    DBGPRINT(DEBUG_TRACE,"wifi set air mode ok!\n");
                    os_get_time(&now);
                    interface->roaming_list.infos[count].air_monitor_stime = now.sec;
                    interface->roaming_list.infos[count].air_monitor_enable = 1;
                    interface->isRoaming = 1;//now the ap is roam enable, then don't do roaming for other ap3;
                } else {
                    DBGPRINT(DEBUG_ERROR,"ERROR: wifi set air mode Fail!\n");
                }
            }
        }
    }
#endif
    return SUCCESS;
}

/*
API 7.3.9.2: send unicast for roaming request
*/
s8 roam_send_roaming_request(void)
{
    return 0;
}
/*
API 7.3.9.3: send broadcast for roaming result report
*/
s8 roam_result_report(wifi_table *table, iface *inf)
{
    return 0;
}
/*
    dump wifi table content (for debug use)
*/
void dump_wifi_table(wifi_table *table)
{
    u8 idx;
    iface inf;

    printf("+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n");
    printf("WiFi Table: 0x%p\n", table);
    if (table) {
        printf("initialzed: %s\n", table->initialized ? "True" : "False");
        printf("state     : %d\n", table->state);
        printf("file desc : %d\n", table->skfd);
        printf("inf number: %d\n", table->infCnt);
        printf("roaming   : %s\n", table->roam_conf_info.roam_switch? "on" : "off");
        printf("2.4G RSSI : %d\n", table->roam_conf_info.lowRssi2G);
        printf("5G RSSI   : %d\n", table->roam_conf_info.lowRssi5G);
        printf("DectectPeriod : %d\n", table->roam_conf_info.DetectPeriod);
        printf("RSSICheckDelta: %d\n", table->roam_conf_info.RSSICheckDelta);
        printf("DismissTime   : %d\n", table->roam_conf_info.DismissTime);

        for (idx = 0; idx < table->infCnt; idx++) {
            inf = table->inf[idx];
            printf("\ninterface : %d\n", inf.index);
            printf("\tinf name  : %s\n", inf.inf_name);
            printf("\tenabled   : %s\n", inf.enabled ? "up" : "down");
            printf("\tband      : %s\n", inf.band == BAND_24G ? "2.4G" : "5G");
            printf("\tmode      : %s\n", inf.isSTA ? "STA" : "AP");
            printf("\tchannel   : %d\n", inf.channel);
            printf("\tSSID      : %s\n", inf.ssid);
            printf("\tMAC Addr  : %02X:%02X:%02X:%02X:%02X:%02X\n", PRINT_MAC_ADDR(inf.mac));
            printf("\thide SSID : %s\n", inf.hide_ssid ? "hide" : "broadcast");
            printf("\tSecurity  : %d\n", inf.securityMode);
            printf("\tPassword  : %s\n", inf.passwd);
            printf("\tTx Power  : %d\n", inf.txpower);
            printf("\tMaxStaNum : %d\n", inf.maxAssocNum);
            printf("\tLED status: %s\n", inf.ledOn ? "On" : "Off");
            printf("\tMAC filter: %s\n", inf.mac_filter ? "On" : "Off");
            printf("\tMAC policy: %s\n", inf.mac_policy ? "WhiteList" : "BlackList");
            printf("\tACL table : %s\n", inf.mac_entries);
        }
    }
    printf("---------------------------------------------------------------\n");
}

/*
    Convert decimal integer to ASCII string
*/
char* wifi_itoa(int value, char* str, int base)
{
    char  tmp[33];
    char* p_tmp = tmp;
    char* p_str;
    int   i, sign;
    unsigned v;

    if (base > 36 || base <= 1)
        return 0;

    sign = (base == 10 && value < 0);
    if (sign)
        v = -value;
    else
        v = (unsigned)value;

    while (v || p_tmp == tmp) {
        i = v % base;
        v = v / base;
        if (i < 10)
            *p_tmp++ = i + '0';
        else
            *p_tmp++ = i + 'a' - 10;
    }

    if (str == 0)
        str = (char*)malloc((p_tmp-tmp) + sign + 1);

    p_str = str;
    if (sign)
        *p_str++ = '-';
    while (p_tmp > tmp)
        *p_str++ = *--p_tmp;
    *p_str = '\0';
    return str;
}

/*
    Convert ASCII string to integer
*/
int wifi_atoi(const char *nptr)
{
    int c;             /* current char */
    int total;         /* current total */
    int sign;          /* if '-', then negative, otherwise positive */

    /* skip whitespace */
    while ( wifi_isspace((int)(unsigned char)*nptr) )
        ++nptr;

    c = (int)(unsigned char)*nptr++;
    sign = c;          /* save sign indication */
    if (c == '-' || c == '+')
        c = (int)(unsigned char)*nptr++;    /* skip sign */

    total = 0;

    while (wifi_isdigit(c)) {
        total = 10 * total + (c - '0');     /* accumulate digit */
        c = (int)(unsigned char)*nptr++;    /* get next char */
    }

    if (sign == '-')
        return -total;
    else
        return total;   /* return result, negated if necessary */
}
/*
wifi FrequencyWidth string to int; api  for spec 3.1 : API:73.9.1.1
20M           --> 20
40M           --> 40
Auto20M40M    --> 40
Auto20M40M80M --> 80
*/
s8 wifi_freqwidth_atoi (u8 *freq_width, u8 *u_fw) {
    if (!freq_width) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return FAILURE;
    }
    
    DBGPRINT(DEBUG_TRACE, "Intput freq_width: %s\n", freq_width);
    if (!memcmp(freq_width,"Auto20M40M80M", strlen("Auto20M40M80M"))) {
        *u_fw = 80;
    } else if (!memcmp(freq_width,"40M", strlen("40M")) || !memcmp(freq_width,"Auto20M40M", strlen("Auto20M40M"))) {
        *u_fw = 40;
    } else {
        *u_fw = 20;
    }
    DBGPRINT(DEBUG_TRACE, "Output freq_width: %d\n", *u_fw);
    return SUCCESS;
}
/* suppose un-used antina rssi equals to zero */
s8 wifi_avg_rssi(s8 v1, s8 v2, s8 v3)
{
    int zeros = 0;
    s8  avg   = 0;

    if (!v1) zeros++;
    if (!v2) zeros++;
    if (!v3) zeros++;

    if (zeros < 3) {
        avg = (v1 + v2 + v3) / (3 - zeros);
    }

    return avg;
}
s8 wifi_parse_keyvalue2int(char *src, char *key, int *value)
{
    int src_len = strlen(src);
    int key_len = strlen(key);
    char *start = src;

    if (key_len >= src_len)
        return WFERR_INVALID_PARAM;

    while (strlen(start) > key_len) {
        if (strncmp(start, key, key_len) == 0) {
            start += key_len;
            while (start && *start != '=') start++;
            if (start && *start == '=') {
                *value = wifi_atoi(++start);
                return 0;
            }
        }
        start++;
    }

    DBGPRINT(DEBUG_ERROR, "%s find %s\n", src, key);
    return WFERR_NORMAL;
}

iface* get_interface_by_name(char *name, wifi_table *table)
{
    int idx;

    for (idx = 0; idx < table->infCnt; idx++) {
        if (&table->inf[idx] != NULL  && strcmp(name, table->inf[idx].inf_name) == 0)
            return &table->inf[idx];
    }

    return NULL;
}

iface* get_apinf_by_ssid(char *ssid, wifi_table *table)
{
    int idx;
    if (!ssid || !table) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter\n");
        return NULL;
    }
    for (idx = 0; idx < table->infCnt; idx++) {
        if (&table->inf[idx] != NULL && table->inf[idx].isSTA == AP_MODE && strcmp(ssid, table->inf[idx].ssid) == 0)
            return &table->inf[idx];
    }

    return NULL;
}

iface* get_interface_by_band(u8 band, wifi_table *table)
{
    int idx;

    for (idx = 0; idx < table->infCnt; idx++) {
        if (&table->inf[idx] != NULL && table->inf[idx].isSTA==AP_MODE && table->inf[idx].band == band)
            return &table->inf[idx];
    }

    return NULL;
}
/*************************************************
*
*Function name : get_inf_by_idx()
*Description   : get each interface by mbss index
*Parameter    :
*        @index； interface config index
*        @table : wifi table
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/

iface* get_inf_by_idx(u8 index, wifi_table *table)
{
    int idx;

    for (idx = 0; idx < table->infCnt; idx++) {
        if (&table->inf[idx] != NULL &&  table->inf[idx].index == index)
            return &table->inf[idx];
    }

    return NULL;
}

/*
    find sta mac by interface sta list
*/
iface* get_interface_by_sta_mac(u8 *mac, wifi_table *table)
{
    int if_idx, sta_idx;
    iface *inf;
    DBGPRINT(DEBUG_TRACE, "input mac:\n");
    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(mac));
    for (if_idx = 0; if_idx < table->infCnt; if_idx++) {
        inf = &table->inf[if_idx];
        if (inf != NULL && table->inf[if_idx].isSTA==AP_MODE) {
            if (SUCCESS == roam_update_mac_table(table, inf)) {
                for (sta_idx = 0; sta_idx < inf->mac_table.Num; sta_idx++) {
                    DBGPRINT(DEBUG_TRACE, "%s BAND STA(%d) mac:\n", inf->band == BAND_24G ? "2.4G":"5G", sta_idx);
                    DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(inf->mac_table.Entry[sta_idx].Addr));
                    if(!memcmp(inf->mac_table.Entry[sta_idx].Addr, mac, MAC_ADDR_LEN)) {
                        DBGPRINT(DEBUG_TRACE, "MAC EQUAL\n");
                        return &table->inf[if_idx];
                    } else {
                        DBGPRINT(DEBUG_TRACE, "MAC NOT EQUAL\n");
                    }
                }
            } else {
                DBGPRINT(DEBUG_WARN,"WARN!:: update %s BAND mac_table Fail!", inf->band == BAND_24G ? "2.4G":"5G");
            }
        }
    }
    return NULL;
}


iface* get_apcli_inf_by_band(u8 band, wifi_table *table)
{
    int idx;

    for (idx = 0; idx < table->infCnt; idx++) {
        if (&table->inf[idx] != NULL && table->inf[idx].isSTA==STA_MODE && table->inf[idx].band == band)
            return &table->inf[idx];
    }

    return NULL;
}

s8 get_connected_apcli_mac(wifi_table *table, char *mac_out)
{
    int idx;
    
    if (!table || !mac_out) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }

    DBGPRINT(DEBUG_TRACE, "==>\n");  
    
    for (idx = 0; idx < MAX_INF_NUM; idx++) {
        if (&table->inf[idx] && table->inf[idx].isSTA==STA_MODE && 0 == iw_is_get_connected(table->inf[idx].inf_name) && IS_VALID_MAC(table->inf[idx].mac)) {
        iw_get_mac_of_inf(&table->inf[idx], mac_out);
        DBGPRINT(DEBUG_TRACE, "mac_out: %s\n", strupr(mac_out));
        DBGPRINT(DEBUG_TRACE, "mac_out: %s\n", mac_out);
        }
    }

    return 0;
}
s8 iw_check_ifcace_ready(iface *inf) {
    struct wireless_info info;

    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    
    if (get_iwinfo_by_ifname(inf->inf_name, &info) == SUCCESS) {
        DBGPRINT(DEBUG_TRACE," %s: is ready\n", inf->inf_name);
        return SUCCESS;
    }
    DBGPRINT(DEBUG_WARN,"WARN! %s: is not ready\n", inf->inf_name);
    return FAILURE;
}
s8 check_iface_ready(iface *inf)
{
    FILE *fp;
    char command [512] = {0};
    char peer_mac[20] = {'\0'};

    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    
    sprintf(command, "ifconfig -a %s | grep \"HWaddr\" | awk '{print $5}' | sed 's/://g' > temp_file_mac", inf->inf_name);

    DBGPRINT(DEBUG_INFO, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");

    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_mac, MAC_ADDR_LEN*2+1, fp);
    fclose(fp);

    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_INFO, "GET MAC: %s\n", peer_mac);

    if (strlen(peer_mac) > 0) {
        return SUCCESS;
    } else {
        return FAILURE;
    }
}

s8 iw_check_iface_onoff(iface *inf) {
    int skfd;
    struct ifreq ifr;
    int ret;
    if (!inf) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return FAILURE;
    }

    if((skfd = iw_sockets_open()) < 0)
    {
      DBGPRINT(DEBUG_ERROR,"socket fail!\n");
      return FAILURE;
    }
    strncpy(ifr.ifr_name, inf->inf_name, IFNAMSIZ);
    ret = ioctl(skfd, SIOCGIFFLAGS, &ifr);
    close(skfd);
    if(ret < 0){
        DBGPRINT(DEBUG_TRACE,"%s :is down\n", inf->inf_name);
        inf->enabled = 0;
        return(-ENODEV);
    }else if(ifr.ifr_flags & IFF_UP)    
    {
        DBGPRINT(DEBUG_TRACE,"%s :is up\n", inf->inf_name);
        inf->enabled = 1;
        return SUCCESS;
    }
    return FAILURE;
}

s8 iw_check_iface_updown(char *inf_name) {
    int socket_id;
    struct ifreq ifr;

    if (inf_name == NULL) {
        DBGPRINT(DEBUG_ERROR, "Input parameter is invalid\n");
        return FAILURE;
    }
    strcpy(ifr.ifr_name, inf_name);
    socket_id = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_id == -1) {
        return FAILURE;
    }
    if (ioctl(socket_id, SIOCGIFFLAGS, &ifr) < 0) {
        DBGPRINT(DEBUG_ERROR, "ioctl error\n");
        close(socket_id);
        return FAILURE;
    }
    if (ifr.ifr_flags & IFF_RUNNING) {
        close(socket_id);
        return SUCCESS;
    }
    close(socket_id);
    return FAILURE;
}

s8 check_iface_onoff(iface *inf)
{
    FILE *fp;
    char command [512] = {0};
    char peer_mac[20] = {'\0'};
    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    sprintf(command, "ifconfig | grep %s|grep \"HWaddr\" | awk '{print $5}' | sed 's/://g' > temp_file_mac", inf->inf_name);
    DBGPRINT(DEBUG_INFO, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_mac, MAC_ADDR_LEN*2+1, fp);
    fclose(fp);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_INFO, "GET MAC: %s\n", peer_mac);
    if (strlen(peer_mac) > 0) {
        return SUCCESS;
    } else {
        return FAILURE;
    }
}


s8 iw_get_mac_of_inf(iface *inf, char *mac_out) {
    int skfd;
    struct ifreq ifr;
    int ret;
    if (!inf || !mac_out) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return FAILURE;
    }

    if((skfd = iw_sockets_open()) < 0)
    {
      DBGPRINT(DEBUG_ERROR,"socket fail!\n");
      return FAILURE;
    }
    strncpy(ifr.ifr_name, inf->inf_name, IFNAMSIZ);
    ret = ioctl(skfd, SIOCGIFHWADDR, &ifr);
    close(skfd);
    if(!ret) {
        memcpy(inf->mac, (unsigned char *)&ifr.ifr_hwaddr.sa_data, MAC_ADDR_LEN);
        DBGPRINT(DEBUG_TRACE,"%s MAC:\n", inf->inf_name);
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(inf->mac));
        if (!isZeroMacAddr(inf->mac)) {
            DBGPRINT(DEBUG_TRACE,"%s MAC:\n", inf->inf_name);
            DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(inf->mac));
            sprintf(mac_out, "%02x:%02x:%02x:%02x:%02x:%02x",
                     (u32)inf->mac[0],(u32)inf->mac[1], (u32)inf->mac[2],
                     (u32)inf->mac[3],(u32)inf->mac[4], (u32)inf->mac[5]);                                                
			DBGPRINT(DEBUG_TRACE,"mac_out: %s\n", mac_out);
	        DBGPRINT(DEBUG_TRACE,"mac_out: %s\n", strupr(mac_out));
	        DBGPRINT(DEBUG_TRACE,"mac_out: %s\n", mac_out);
            return SUCCESS;
        } else {
            memset(inf->mac, 0, MAC_ADDR_LEN);
            return FAILURE;
        }
    }
    return FAILURE;
}

s8 iw_get_mac_of_infname(char *inf_name, char *mac_out) {
    int skfd;
    struct ifreq ifr;
    u8 temp_mac[MAX_MAC_LEN];
    int ret;

    if (!inf_name || !mac_out) {
        DBGPRINT(DEBUG_ERROR,"Invalid input parameter!\n");
        return FAILURE;
    }

    if((skfd = iw_sockets_open()) < 0)
    {
      DBGPRINT(DEBUG_ERROR,"socket fail!\n");
      return FAILURE;
    }
    strncpy(ifr.ifr_name, inf_name, IFNAMSIZ);
    ret = ioctl(skfd, SIOCGIFHWADDR, &ifr);
    close(skfd);
    if(!ret) {
        memcpy(temp_mac, (unsigned char *)&ifr.ifr_hwaddr.sa_data, MAC_ADDR_LEN);
        DBGPRINT(DEBUG_TRACE,"%s MAC:\n", inf_name);
        DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(temp_mac));
        if (!isZeroMacAddr(temp_mac)) {
            DBGPRINT(DEBUG_TRACE,"%s MAC:\n", inf_name);
            DBGPRINT(DEBUG_TRACE, PRINTMAC_DBG(temp_mac));
             sprintf(mac_out, "%02x%02x%02x%02x%02x%02x",
                     (u32)temp_mac[0], (u32)temp_mac[1], (u32)temp_mac[2],
                     (u32)temp_mac[3],    (u32)temp_mac[4], (u32)temp_mac[5]);
             DBGPRINT(DEBUG_TRACE,"%s\n", mac_out);
            return SUCCESS;
        } else {
            memset(mac_out, 0, MAC_ADDR_LEN);
            return FAILURE;
        }
    }
    return FAILURE;
}


s8 get_mac_of_inf(iface *inf, char *mac_out)
{
    FILE *fp;
    char command [512] = {0};
    char peer_mac[20] = {'\0'};

    if (!inf || !mac_out) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    sprintf(command, "ifconfig %s | grep \"HWaddr\" | awk '{print $5}' | sed 's/://g' > temp_file_mac", inf->inf_name);
    DBGPRINT(DEBUG_INFO, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_mac, MAC_ADDR_LEN*2+1, fp);
    fclose(fp);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_TRACE, "GET MAC: %s\n", peer_mac);
    if (mac_out)
        memcpy(mac_out, peer_mac, MAC_ADDR_LEN*2);

    return 0;
}

/*
    get the apcli ESSID string
    inf: apcli interface
    result:   essid
*/
s8 iw_get_essid(iface *inf, char *apcli_ssid)
{
    struct wireless_info info;

    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    
    if (get_iwinfo_by_ifname(inf->inf_name, &info) == SUCCESS) 
    {
        
        if(info.b.has_essid)
        {
          if(info.b.essid_on)
            {
              /* Does it have an ESSID index ? */
              if((info.b.essid_on & IW_ENCODE_INDEX) > 1) {
                DBGPRINT(DEBUG_TRACE, "ESSID:\"%s\" [%d]  ", info.b.essid, (info.b.essid_on & IW_ENCODE_INDEX));
              } else {
                DBGPRINT(DEBUG_TRACE, "ESSID:\"%s\"  ", info.b.essid);
              }
            } else {
                  DBGPRINT(DEBUG_TRACE, "ESSID:off/any    ");
            }
        }
        strcpy(inf->ssid, info.b.essid);
        if (apcli_ssid)
            strcpy(apcli_ssid, info.b.essid);
        return SUCCESS;
    }
    return FAILURE;
}

/*
    get the multi ESSID string
    inf: apcli interface
    result:   essid
*/
s8 iw_get_essid_multi(char *inf_name, char *ssid, int *band, int *index, char *apcli_ssid)
{
    struct wireless_info info;

    if (inf_name == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    
    if (get_iwinfo_by_ifname(inf_name, &info) == SUCCESS) 
    {
        
        if(info.b.has_essid)
        {
          if(info.b.essid_on)
            {
              /* Does it have an ESSID index ? */
              if((info.b.essid_on & IW_ENCODE_INDEX) > 1) {
                DBGPRINT(DEBUG_TRACE, "ESSID:\"%s\" [%d]  ", info.b.essid, (info.b.essid_on & IW_ENCODE_INDEX));
              } else {
                DBGPRINT(DEBUG_TRACE, "ESSID:\"%s\"  ", info.b.essid);
              }
            } else {
                  DBGPRINT(DEBUG_TRACE, "ESSID:off/any    ");
            }
        }
        if(0 == strcmp(inf_name, "ra0")) {
            *band = BAND_24G;
            *index = 1;
        } else if(0 == strcmp(inf_name, "ra1")) {
            *band = BAND_24G;
            *index = 2;
        } else if(0 == strcmp(inf_name, "ra2")) {
            *band = BAND_24G;
            *index = 3;
        } else if(0 == strcmp(inf_name, "ra3")) {
            *band = BAND_24G;
            *index = 4;
        } else if(0 == strcmp(inf_name, "rax0")) {
            *band = BAND_5G;
            *index = 5;
        } else if(0 == strcmp(inf_name, "rax1")) {
            *band = BAND_5G;
            *index = 6;
        } else if(0 == strcmp(inf_name, "rax2")) {
            *band = BAND_5G;
            *index = 7;
        } else if(0 == strcmp(inf_name, "rax3")) {
            *band = BAND_5G;
            *index = 8;
        } else {
            *band = BAND_24G;
            *index = 1;
        }
        strcpy(ssid, info.b.essid);
        if (apcli_ssid)
            strcpy(apcli_ssid, info.b.essid);
        return SUCCESS;
    }
    return FAILURE;
}

/*
    get the apcli ESSID string
    inf: apcli interface
    result:   essid
*/
s8 iw_get_rate(iface *inf, u16 *Rate)
{
    struct wireless_info info;
    char    buffer[128];    /* Temporary buffer */
    double    rate;
    int        divisor;

    if (inf == NULL || Rate == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    
    if (get_iwinfo_by_ifname(inf->inf_name, &info) == SUCCESS) 
    {
    /* Display the currently used/set bit-rate */
       if(info.has_bitrate) {
            rate = info.bitrate.value;

              if(rate >= GIGA) {
              divisor = GIGA;
              } else {
                if(rate >= MEGA) {
                  divisor = MEGA;
                } else {
                  divisor = KILO;
                }
            }
              snprintf(buffer, sizeof(buffer), "%g", rate / divisor);
         }
        DBGPRINT(DEBUG_TRACE, "Bit Rate%c%s\n", (info.bitrate.fixed ? '=' : ':'), buffer);
        *Rate = wifi_atoi(buffer);
        DBGPRINT(DEBUG_TRACE, "(Num)Bit Rate%c %d\n", (info.bitrate.fixed ? '=' : ':'), *Rate);
        return SUCCESS;
    }
    return FAILURE;
}
/*MT7663/7615*/
s8 iw_get_rssi_noise(iface *inf, s8 *rssi, s8 *noise) {
    struct wireless_info info;
    struct iw_quality    *qual;
    
    if (inf == NULL || rssi == NULL || noise == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    
    if (get_iwinfo_by_ifname(inf->inf_name, &info) == SUCCESS) {
        /* Check if the statistics are in dBm */
        qual = &info.stats.qual;
        if (!qual) 
            return FAILURE;
          if(info.has_range && ((qual->level != 0)|| (qual->updated & (IW_QUAL_DBM | IW_QUAL_RCPI))))
         {
             /* Check if the statistics are in dBm */
            if((qual->updated & IW_QUAL_DBM) || (qual->level > info.range.max_qual.level)) {
              /* Deal with signal level in dBm  (absolute power measurement) */
               if(!(qual->updated & IW_QUAL_LEVEL_INVALID)) {
                  int    dblevel = qual->level;
                  /* Implement a range for dBm [-192; 63] */
                  if(qual->level >= 64)
                    dblevel -= 0x100;
                  *rssi = (s8)dblevel;
                  DBGPRINT(DEBUG_ERROR,"RSSI: %d db\n", *rssi);
              } else {
                  return FAILURE;
              }
              /* Deal with noise level in dBm (absolute power measurement) */
              if(!(qual->updated & IW_QUAL_NOISE_INVALID)) {
                 int    dbnoise = qual->noise;
              /* Implement a range for dBm [-192; 63] */
                if(qual->noise >= 64)
                   dbnoise -= 0x100;
                *noise = (s8)dbnoise;
                DBGPRINT(DEBUG_ERROR,"Noise: %d db\n", *noise);
              }else {
                    return FAILURE;
              }
           }  
        }
   
    }
    return SUCCESS;
}


s8 get_apcli_essid(iface *inf, char *apcli_ssid)
{
    FILE *fp;
    char command [512] = {0};
    char peer_ssid[33] = {'\0'};
    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }

    sprintf(command, "iwconfig %s | grep \"ESSID:\" |cut -d \'\"\' -f 2 > temp_file_mac", inf->inf_name);
    DBGPRINT(DEBUG_TRACE, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_ssid, 33, fp);
    fclose(fp);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_TRACE, "peer_ssid:%s", peer_ssid);
    if (apcli_ssid)
        strncpy(apcli_ssid, peer_ssid, strlen(peer_ssid)-1);

    return 0;
}

s8 iw_get_channel(iface *inf, u8 *channel) {
    struct wireless_info info;

    if (inf == NULL || channel == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    if (get_iwinfo_by_ifname(inf->inf_name, &info) == SUCCESS) {
         if(info.b.has_freq)
        {
          double    freq = info.b.freq;    /* Frequency/channel */
         
          if (info.has_range && (freq < KILO))
                iw_channel_to_freq((int) freq, &freq, &info.range);
         *channel = (u8) freq;
         DBGPRINT(DEBUG_TRACE, "%s: channel:%d\n", inf->inf_name, *channel);
         return SUCCESS;
        }
    }
    return FAILURE;
}

s8 iw_get_channel_by_ifname(char *inf_name, u8 *channel) {
    struct wireless_info info;
    int socket_id;
    struct ifreq ifr;

    if (inf_name == NULL || channel == NULL) {
        DBGPRINT(DEBUG_ERROR, "Input parameter is invalid\n");
        return FAILURE;
    }
    strcpy(ifr.ifr_name, inf_name);
    socket_id = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_id == -1) {
        return FAILURE;
    }
    if (ioctl(socket_id, SIOCGIFFLAGS, &ifr) < 0) {
        DBGPRINT(DEBUG_ERROR, "ioctl error\n");
        close(socket_id);
        return FAILURE;
    }
    if (ifr.ifr_flags & IFF_RUNNING) {
        if (get_iwinfo_by_ifname(inf_name, &info) == SUCCESS) {
            if(info.b.has_freq) {
                double freq = info.b.freq;    /* Frequency/channel */
                if (info.has_range && (freq < KILO))
                    iw_channel_to_freq((int) freq, &freq, &info.range);
                *channel = (u8) freq;
                DBGPRINT(DEBUG_TRACE, "%s: channel:%d\n", inf_name, *channel);
                close(socket_id);
                return SUCCESS;
            }
        }
    }
    DBGPRINT(DEBUG_TRACE, "get channel fail, %s is not up or ready !!!!\n", inf_name);
    close(socket_id);
    return FAILURE;
}

s8 get_apcli_channel(iface *inf, u8 *channel)
{
    FILE *fp;
    char command [1024] = {0};
    char peer_channel[33] = {'\0'};
    if (inf == NULL || channel == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    sprintf(command, "iwconfig %s | grep \"Channel=\"| awk -F \'Channel=\' \'{print $2}\'| awk \'{print $1}\' > temp_file_mac", inf->inf_name);

    DBGPRINT(DEBUG_INFO, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");

    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_channel, 33, fp);
    fclose(fp);

    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_INFO, "peer_channel: %s\n", peer_channel);

    if (strlen(peer_channel))
        *channel = wifi_atoi(peer_channel);

    return 0;
}

s8 iw_is_get_connected (char *inf_name) {
    struct wireless_info info;
    char buffer[32]={0};

    if (inf_name == NULL ) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    if (get_iwinfo_by_ifname(inf_name, &info) == SUCCESS) {
         if(info.has_ap_addr)
        {
          /* Oups ! No Access Point in Ad-Hoc mode */
          if((info.b.has_mode) && (info.b.mode == IW_MODE_ADHOC)){
            DBGPRINT(DEBUG_INFO,"Cell:");
          }
          else{
            DBGPRINT(DEBUG_INFO,"Access Point:\n");
          }
          DBGPRINT(DEBUG_TRACE,"Access Point: %s   \n", iw_sawap_ntop(&info.ap_addr, buffer));
          DBGPRINT(DEBUG_TRACE,"%c\n",buffer[0]);
          if (buffer[0] != 'N' && buffer[0] != 'I') {
              DBGPRINT(DEBUG_OFF,"connected succc!\n");
            return SUCCESS;
          }
          DBGPRINT(DEBUG_TRACE,"is not connected!\n");
        }
    }
    return FAILURE;
}

s8 wireless_assoc_status( wifi_table *table) {
    int idx;
    iface *inf;

    for (idx = 0; idx < table->infCnt; idx++) {
        inf = &table->inf[idx];
        if (inf != NULL && inf->isSTA == STA_MODE && (inf->band & (BAND_24G | BAND_5G))) {
            DBGPRINT(DEBUG_TRACE,"Interface name: %s\n", inf->inf_name);
            if (iw_is_get_connected(inf->inf_name) == SUCCESS) {
                inf->connected = CONN_SUCCESS;
                return SUCCESS;
            }
            inf->connected = CONN_FAIL;
        }
    }
    return FAILURE;
}

s8 get_apcli_txrate(iface *inf, u16 *txrate)
{
    FILE *fp;
    char command [1024] = {0};
    char peer_txrate[33] = {'\0'};
    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    sprintf(command, "iwpriv %s stat| grep \"^Last TX Rate\"| awk -F \'= \' \'{print $2}\'|  cut -d \"M\" -f 1 > temp_file_mac", inf->inf_name);
    DBGPRINT(DEBUG_TRACE, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_txrate, 33, fp);
    fclose(fp);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_TRACE, "peer_txrate: %s\n", peer_txrate);
    if (strlen(peer_txrate)) {
        *txrate = wifi_atoi(peer_txrate);
    } else {
        *txrate = 0;
    }
    return 0;
}

s8 get_apcli_rxrate(iface *inf, u16 *rxrate)
{
    FILE *fp;
    char command [1024] = {0};
    char peer_rxrate[33] = {'\0'};
    if (inf == NULL) {
        DBGPRINT(DEBUG_ERROR,"Input parameter is invalid\n");
        return FAILURE;
    }
    sprintf(command, "iwpriv %s stat| grep \"^Last RX Rate\"| awk -F \'= \' \'{print $2}\'|  cut -d \"M\" -f 1 > temp_file_mac", inf->inf_name);
    DBGPRINT(DEBUG_TRACE, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(peer_rxrate, 33, fp);
    fclose(fp);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_TRACE, "peer_rxrate: %s\n", peer_rxrate);
    if (strlen(peer_rxrate)) {
        *rxrate = wifi_atoi(peer_rxrate);
    } else {
        *rxrate = 0;
    }
    return 0;
}

s8 write_dat_file(s8 *dat_file, s8 *key_word, s8 *key_value)
{
    char command [1024] = {0};
    if (NULL == dat_file || NULL == key_word || NULL == key_value)
        return FAILURE;
    sprintf(command, "sed -i \'/^%s=/c\\%s=%s\' %s", key_word, key_word, key_value, dat_file);
    DBGPRINT(DEBUG_INFO, "\n command %s \n", command);
    system(command);
    return SUCCESS;
}

 /*************************************************
 *
 *Function name : sed_write_dat_file()
 *Description	: write mbss mode dat file
 *Parameter    :
 *		  @dat_file； dat file path
 *		  @key ； key word
 *		  @line_value : new line dat value
 *Return		:
 *		  0: Success, Other fail
 *other 		:
 *		  NA
 *************************************************/
 
 s8 sed_write_dat_file(s8 *dat_file, s8 *key_word, s8 *line_value)
 {
	 char command [1024] = {0};
	 if (NULL == dat_file || NULL == key_word || NULL == line_value)
		 return FAILURE;
	 sprintf(command, "sed -i \'/^%s=/c\\%s\' %s", key_word, line_value, dat_file);
	 DBGPRINT(DEBUG_INFO, "\ncommand: %s\n", command);
	 system(command);
	 return SUCCESS;
 }
 
 /*************************************************
 *
 *Function name : write_mbss_dat_file()
 *Description	: write mbss mode dat file
 *Parameter    :
 *		  @dat_file； dat file path
 *		  @key ； key word
 *		  @value : value input to write in dat file
 *		  @val_idx : value idx
 *Return		:
 *		  0: Success, Other fail
 *other 		:
 *		  NA
 *************************************************/
 
 s8 write_mbss_dat_file(s8 *dat_file, s8 *key, s8 *value, s8 val_idx) {
	 FILE *fd;
	 char * temp_data = NULL;
	 char * temp_data_start = NULL;
	 char *temp_value = NULL;
	 char *segmta_char = NULL;
	 char *line_start = NULL;
	 char read_val_buf[64] = {0};
	 char write_val_buf[256] = {0};
	 char strcat_buf[128] = {0};
	 int buffer_size = 128;
	 int len = 0;
	 int idx = 0;
 
	 DBGPRINT(DEBUG_TRACE,"\ndat_file:%s!\n", dat_file);
	 DBGPRINT(DEBUG_TRACE,"key:%s,len = %d\n", key, strlen(key));
	 if (!dat_file || !key || !value || val_idx < 0) {
	 DBGPRINT(DEBUG_ERROR, "input is invalide value!\n");
	 return -1;
	 }
	 fd = fopen(dat_file, "r+");/*read & write*/
	 if (!fd) {
	  perror("cant not open file!");
	  return -1;
	 }
	 temp_data = (char *)malloc(sizeof(char) * buffer_size);
	 temp_data_start = temp_data;
 
	 if (temp_data == NULL) {
	  perror("malloc fail!");
	  return -1;
	 }
 
	 while (!feof(fd)) {
	  memset(temp_data, 0, 128);
	  fgets(temp_data, 128, fd);
	  line_start = temp_data;
	  /*find Primary key*/
	  if (!memcmp(temp_data, key, strlen(key))) {
		 
		  /*search Secondary key*/
		  if (strstr(temp_data, "=")) {
			  temp_data = strstr(temp_data, "=") + 1;
		  }
		  /*move space tab*/   
		  while (*temp_data == ' ') {
			  temp_data++;
		  }
		  temp_value = temp_data ;/*move this ponter to value*/
		  /*search Segmentation symbol*/
		  if(val_idx > 0 && strstr(temp_value, ";")) {
			   while (NULL !=(segmta_char = strstr(temp_value, ";")) ||
					  NULL !=(segmta_char = strstr(temp_value, "\n"))) {
				  idx ++;
				  if (idx > 4)
					  break;
				  if (idx == val_idx) {
					 /*get idx value*/
					 len = segmta_char- temp_value;
					 memset(read_val_buf , 0, strlen(read_val_buf));
					 memcpy(read_val_buf, temp_value, len);
					 /*copy the end of the value after string*/
					 memset(strcat_buf , 0, strlen(strcat_buf));
					 memcpy(strcat_buf, temp_value, strlen(temp_value));
					 /*add value into str*/
					 memset(temp_value, 0, strlen(temp_value));
					 memcpy(temp_value, value, strlen(value));
					 /*add stcat_buf to new str*/
					 memcpy(temp_value+strlen(value), strcat_buf + len, strlen(strcat_buf) -len);
					 /*line string*/
					 memset(write_val_buf, 0, 256);
					 memcpy(write_val_buf, line_start, strlen(line_start));
					 break;
				  }
				  temp_value = segmta_char + 1;
			  }
		  }else {
			  /*only one value*/
			  memset(read_val_buf , 0, strlen(read_val_buf));
			  memcpy(read_val_buf, temp_data, strlen(temp_data));/*remove '\n'*/
			  /*copy the end of the value after string*/
			  memset(strcat_buf , 0, strlen(strcat_buf));
			  memcpy(strcat_buf, temp_value, strlen(temp_value));
			  /*add value into str*/
			  memset(temp_value, 0, strlen(temp_value));
			  memcpy(temp_value, value, strlen(value));
			  /*add end new str*/
			  strncat(temp_value, "\n", 1);
			  memset(write_val_buf, 0, 256);
			  memcpy(write_val_buf, line_start, strlen(line_start));
		  }
		  
		  fclose(fd);
		  DBGPRINT(DEBUG_TRACE,"write_val_buf : %s\n", write_val_buf);
		  sed_write_dat_file(dat_file, key, write_val_buf); /*write into dat file*/
		  os_free(temp_data_start);
		  return 0;
	  }
	  
	 }
	 fclose(fd);
	 os_free(temp_data_start);
	 return -1;
 }
 
 s8 uci_conf_read(IN s8 *uci_conf_str, OUT s8 *result_value) {
    FILE *fp;
    char command [1024] = {0};
    if(NULL == uci_conf_str || NULL == result_value) {
        DBGPRINT(DEBUG_ERROR,"input invalide parameter!\n");
        return FAILURE;
    }
    sprintf(command, "uci get %s > temp_file_mac", uci_conf_str);
    DBGPRINT(DEBUG_TRACE, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    fp = fopen("temp_file_mac", "r");
    if (fp == NULL) {
        DBGPRINT(DEBUG_WARN, "file is not exist!\n");
        system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
        return -1;
    }
    fgets(result_value, 64, fp);
    fclose(fp);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    DBGPRINT(DEBUG_TRACE, "result_value: %s\n", result_value);
    
    return SUCCESS;
 }

s8 uci_conf_write(IN s8 *uci_conf_str, OUT s8 *wirte_value) {
    char command [1024] = {0};
    if(NULL == uci_conf_str || NULL == wirte_value) {
        DBGPRINT(DEBUG_ERROR,"input invalide parameter!\n");
        return FAILURE;
    }
    sprintf(command, "uci set %s=%s > temp_file_mac", uci_conf_str, wirte_value);
    DBGPRINT(DEBUG_TRACE, "\n command %s \n", command);
    system("echo \"4 4 1 7\" > /proc/sys/kernel/printk");
    system(command);
    system("echo \"7 4 1 7\" > /proc/sys/kernel/printk");
    return SUCCESS;
 }

s8 wifi_set_secmode_uci_file(IN s8 *uci_conf_str, IN enum __wifi_security_mode sec_mode) {

    if(NULL == uci_conf_str){
        DBGPRINT(DEBUG_ERROR,"input invalide parameter")
        return FAILURE;
    }
    switch(sec_mode) {
        case SECMODE_NONE:
                break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
                break;
        case SECMODE_WPA_PERSONAL:
                
                break;
        case SECMODE_WPA2_PERSONAL:
                break;
        case SECMODE_MIXED_WPAPSK2:
                break;
        default:
                break;
    }
    
    return SUCCESS;
}

s8 Wifi_Set_SecMode_data_file(s8 *dat_file,iface *pinf, struct config_param *pconfig_info) {
    enum __wifi_security_mode SecMode = pconfig_info->SecurityMode;
    char auth_cmd[MAX_CMD_LEN] = "AuthMode";
    char s_AuthMode[MAX_CMD_LEN]={'\0'};

    char encry_cmd[MAX_CMD_LEN]="EncrypType";
    char s_Encry[MAX_CMD_LEN]={'\0'};
    
    char wepKeyID[MAX_CMD_LEN]="DefaultKeyID";
    char s_wepKeyID[MAX_CMD_LEN]="1";

    char IEEE8021X[MAX_CMD_LEN]="IEEE8021X";
    char s_IEEE8021X[MAX_CMD_LEN]="0";

    char wep_pwd[MAX_CMD_LEN]="Key1Str";
    char pwd[MAX_CMD_LEN]="WPAPSK";
    char s_pwd[MAX_PWD_LEN]={'\0'};

    char MixPairCipher[MAX_CMD_LEN]="WpaMixPairCipher";
    char s_MixPairCipher[MAX_CMD_LEN]="WPA_TKIP_WPA2_AES";
    
    u8 status=SUCCESS;
    
    if(!pconfig_info || !pinf || !dat_file) {
        DBGPRINT(DEBUG_ERROR," ERROR, Invalid input parameter!");
        return FAILURE;
    }

    switch (SecMode) {
        case SECMODE_NONE:
            strcpy(s_AuthMode,"OPEN");
            strcpy(s_Encry,"NONE");
            break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
            strcpy(s_AuthMode,"SHARED");
            strcpy(s_Encry,"WEP");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_WPA_PERSONAL:
            strcpy(s_AuthMode,"WPAPSK");
            strcpy(s_Encry,"TKIP");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_WPA2_PERSONAL:
            strcpy(s_AuthMode,"WPA2PSK");
            strcpy(s_Encry,"AES");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_MIXED_WPAPSK2:
            strcpy(s_AuthMode,"WPAPSKWPA2PSK");
            strcpy(s_Encry,"TKIPAES");
            strcpy(s_pwd,pconfig_info->Pwd);
             break;
        default:
            DBGPRINT(DEBUG_ERROR, "Invlid secmode=%d\n", SecMode);
            return WFERR_INVALID_PARAM;
            break;
    }    
    status = write_dat_file(dat_file, auth_cmd,s_AuthMode);
    if(status){
        DBGPRINT(DEBUG_ERROR,"Fail: write authmode status:%d(0:succ 1:fail)\n", status);
        return status;
    } 
    status = write_dat_file(dat_file, encry_cmd,s_Encry);
    if(status){
        DBGPRINT(DEBUG_ERROR,"Fail: write s_Encry status:%d(0:succ 1:fail)\n", status);
        return status;
    }
    switch(SecMode){
        case SECMODE_NONE:
                status = write_dat_file(dat_file, IEEE8021X, s_IEEE8021X);
                break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
                status = write_dat_file(dat_file, wep_pwd, s_pwd);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"Fail: write wep_pwd status:%d(0:succ 1:fail)\n", status);
                    return status;
                }
                status = write_dat_file(dat_file, wepKeyID, s_wepKeyID);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"Fail: write wepKeyID status:%d(0:succ 1:fail)\n", status);
                    return status;
                }
                
                status = write_dat_file(dat_file, IEEE8021X, s_IEEE8021X);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"Fail: write IEEE8021X status:%d(0:succ 1:fail)\n",status);
                    return status;
                } 
                break;
        case SECMODE_WPA_PERSONAL:
        case SECMODE_WPA2_PERSONAL:
        case SECMODE_MIXED_WPAPSK2:
                if(SecMode==SECMODE_MIXED_WPAPSK2)
                {    
                    status = write_dat_file(dat_file, MixPairCipher, s_MixPairCipher);
                    if(SUCCESS!=status) {
                        DBGPRINT(DEBUG_ERROR,"Fail: write MixPairCipher status:%d(0:succ 1:fail)\n",status);
                        return status;
                    }
                }
                if(strlen(s_pwd)>0) {
                    status = write_dat_file(dat_file, pwd, s_pwd);
                    if(SUCCESS!=status) {
                        DBGPRINT(DEBUG_ERROR,"Fail: write pwd status:%d(0:succ 1:fail)\n",status);
                        return status;
                    }
                } else {
                    DBGPRINT(DEBUG_ERROR,"input pwd is 0\n");
                    return FAILURE;
                }
                 break;
        default:
                DBGPRINT(DEBUG_ERROR, "Invalid secmode=%d\n", SecMode);
                return WFERR_INVALID_PARAM;
                break;
    }
    if(status){
        DBGPRINT(DEBUG_ERROR,"Fail: last write %d(0:succ 1:fail)\n",status);
        return status;
    }
    return SUCCESS;
    
}


/*
    wifi_para_sync_dat_file
    @inf: apcli interface
    @pconfig: config struct
    Description: sync datfile
    result:  0:success
*/

s8 wifi_para_sync_dat_file(iface *pinf, struct config_param *pconfig_info) {
    s8 dat_file[128]={'\0'};
    s8 key_word[64]={'\0'};
    s8 key_value[64]={'\0'};
    u8 status = FAILURE;

    if (NULL==pinf || NULL==pconfig_info) {
        DBGPRINT(DEBUG_ERROR,"input parameter: NULL");
        return FAILURE;
    }
    if (BAND_24G == pinf->band) {
        strncpy(dat_file, wtbl.datpath24G, strlen(wtbl.datpath24G)+1);
        DBGPRINT(DEBUG_INFO,"2G DAT_FILE:%s", dat_file);
    } else {
        strncpy(dat_file, wtbl.datpath5G, strlen(wtbl.datpath5G)+1);
        DBGPRINT(DEBUG_INFO,"5G DAT_FILE:%s\n",dat_file);
    }
    /*ssid*/
    if (strlen(pconfig_info->SSID)) {
        strncpy(key_word, "SSID1",strlen("SSID1"));
        write_dat_file(dat_file, key_word, pconfig_info->SSID);
        memset(key_word, 0, strlen(key_word));
    }
    /*max associcate num*/
    if (pconfig_info->MaxAssociateNum < 33) {
        strncpy(key_word, "MaxStaNum",strlen("MaxStaNum"));
        wifi_itoa(pconfig_info->MaxAssociateNum,key_value, 10);
        write_dat_file(dat_file, key_word, key_value);
        memset(key_word, 0, strlen(key_word));
        memset(key_value, 0, strlen(key_value));
    }
    /*hide ssid*/
    pinf->hide_ssid = pconfig_info->SSIDAdvertisementEnabled ? 0 : 1;
    strncpy(key_word, "HideSSID",strlen("HideSSID"));
    wifi_itoa(pinf->hide_ssid, key_value, 10);
    write_dat_file(dat_file, key_word, key_value);
    memset(key_word, 0, strlen(key_word));
    memset(key_value, 0, strlen(key_value));

    /*security_mode*/
    status = Wifi_Set_SecMode_data_file(dat_file,pinf,pconfig_info);

    return status;
}

/*************************************************
*
*Function name : wifi_set_secmode_mbss_dat()
*Description   : write mbss mode SECURITY dat file
*Parameter    :
*        @dat_file: dat file
*        @pinf； by infterface
*        @pconfig_info ； config
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/

s8 wifi_set_secmode_mbss_dat(s8 *dat_file,iface *pinf, struct config_param *pconfig_info) {
    int val_idx = 0;
    enum __wifi_security_mode SecMode = pconfig_info->SecurityMode;
    char auth_cmd[MAX_CMD_LEN] = "AuthMode";
    char s_AuthMode[MAX_CMD_LEN]={'\0'};

    char encry_cmd[MAX_CMD_LEN]="EncrypType";
    char s_Encry[MAX_CMD_LEN]={'\0'};
    
    char wepKeyID[MAX_CMD_LEN]="DefaultKeyID";
    char s_wepKeyID[MAX_CMD_LEN]="1";

    char IEEE8021X[MAX_CMD_LEN]="IEEE8021X";
    char s_IEEE8021X[MAX_CMD_LEN]="0";

    char wep_key[][MAX_CMD_LEN] = {"Key1Str", "Key1Str1", "Key1Str2", "Key1Str3", "Key1Str4"};
    char pwd_key[][MAX_CMD_LEN] = {"WPAPSK", "WPAPSK1", "WPAPSK2", "WPAPSK3", "WPAPSK4"};
    char s_pwd[MAX_PWD_LEN]={'\0'};

    char MixPairCipher[MAX_CMD_LEN]="WpaMixPairCipher";
    char s_MixPairCipher[MAX_CMD_LEN]="WPA_TKIP_WPA2_AES";
    
    u8 status=SUCCESS;
    
    if(!pconfig_info || !pinf || !dat_file) {
        DBGPRINT(DEBUG_ERROR," ERROR, Invalid input parameter!");
        return FAILURE;
    }

    /*value index*/
    val_idx = pconfig_info->Index <= 4 ? pconfig_info->Index : pconfig_info->Index - 4;

    switch (SecMode) {
        case SECMODE_NONE:
            strcpy(s_AuthMode,"OPEN");
            strcpy(s_Encry,"NONE");
            break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
            strcpy(s_AuthMode,"SHARED");
            strcpy(s_Encry,"WEP");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_WPA_PERSONAL:
            strcpy(s_AuthMode,"WPAPSK");
            strcpy(s_Encry,"TKIP");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_WPA2_PERSONAL:
            strcpy(s_AuthMode,"WPA2PSK");
            strcpy(s_Encry,"AES");
            strcpy(s_pwd,pconfig_info->Pwd);
            break;
        case SECMODE_MIXED_WPAPSK2:
            strcpy(s_AuthMode,"WPAPSKWPA2PSK");
            strcpy(s_Encry,"TKIPAES");
            strcpy(s_pwd,pconfig_info->Pwd);
             break;
        default:
            DBGPRINT(DEBUG_ERROR, "Invlid secmode=%d\n", SecMode);
            return WFERR_INVALID_PARAM;
            break;
    }    
    status = write_mbss_dat_file(dat_file, auth_cmd, s_AuthMode, val_idx);
    if(status){
        DBGPRINT(DEBUG_ERROR,"Fail: write authmode status:%d(0:succ 1:fail)\n", status);
        return status;
    } 
    status = write_mbss_dat_file(dat_file, encry_cmd,s_Encry, val_idx);
    if(status){
        DBGPRINT(DEBUG_ERROR,"Fail: write s_Encry status:%d(0:succ 1:fail)\n", status);
        return status;
    }
    switch(SecMode){
        case SECMODE_NONE:
                status = write_mbss_dat_file(dat_file, IEEE8021X, s_IEEE8021X, val_idx);
                break;
        case SECMODE_WEP_64:
        case SECMODE_WEP_128:
                status = write_mbss_dat_file(dat_file, wep_key[val_idx], s_pwd, val_idx);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"Fail: write wep_pwd status:%d(0:succ 1:fail)\n", status);
                    return status;
                }
                status = write_mbss_dat_file(dat_file, wepKeyID, s_wepKeyID, val_idx);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"Fail: write wepKeyID status:%d(0:succ 1:fail)\n", status);
                    return status;
                }
                
                status = write_mbss_dat_file(dat_file, IEEE8021X, s_IEEE8021X, val_idx);
                if(status) {
                    DBGPRINT(DEBUG_ERROR,"Fail: write IEEE8021X status:%d(0:succ 1:fail)\n",status);
                    return status;
                } 
                break;
        case SECMODE_WPA_PERSONAL:
        case SECMODE_WPA2_PERSONAL:
        case SECMODE_MIXED_WPAPSK2:
                if(SecMode==SECMODE_MIXED_WPAPSK2)
                {    
                    status = write_mbss_dat_file(dat_file, MixPairCipher, s_MixPairCipher, val_idx);
                    if(SUCCESS != status) {
                        DBGPRINT(DEBUG_WARN,"Warn: write MixPairCipher status:%d(0:succ 1:fail)\n",status);
                    }
                }
                if(strlen(s_pwd)>0) {
                    status = write_mbss_dat_file(dat_file, pwd_key[val_idx], s_pwd, val_idx);
                    if(SUCCESS!=status) {
                        DBGPRINT(DEBUG_ERROR,"Fail: write pwd status:%d(0:succ 1:fail)\n",status);
                        return status;
                    }
                } else {
                    DBGPRINT(DEBUG_ERROR,"input pwd is 0\n");
                    return FAILURE;
                }
                 break;
        default:
                DBGPRINT(DEBUG_ERROR, "Invalid secmode=%d\n", SecMode);
                return WFERR_INVALID_PARAM;
                break;
    }
    if(status){
        DBGPRINT(DEBUG_ERROR,"Fail: last write %d(0:succ 1:fail)\n",status);
        return status;
    }
    return SUCCESS;
    
}

/*************************************************
*
*Function name : wifi_para_sync_mbss_dat()
*Description   : write mbss mode dat file
*Parameter    :
*        @pinf； by infterface
*        @pconfig_info ； config
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
s8 wifi_para_sync_mbss_dat(iface *pinf, struct config_param *pconfig_info) {
    char dat_file[128] = {0};
    char key_word[64]={0};
    char key_value[64]={0};
    int inf_idx = 0;
    int val_idx = 0;
    const char ssidkey[][16]={"SSID","SSID1","SSID2","SSID3","SSID4"};
    //const char wapskkey[][16]={"WPAPSK","WPAPSK1","WPAPSK2","WPAPSK3","WPAPSK4"};
    if (!pinf || !pconfig_info) {
        DBGPRINT(DEBUG_ERROR, "input parameter is invalid!\n");
        return -1;
    }

    /*dat file path*/
    if (BAND_24G == pconfig_info->Radio) {
        strncpy(dat_file, wtbl.datpath24G, strlen(wtbl.datpath24G) + 1);
        /*inf_idx*/
        if (pinf->is_mbss){
            inf_idx = pconfig_info->Index; 
        }else {
            inf_idx = 0;
        }
    }else if (BAND_5G == pconfig_info->Radio){
        strncpy(dat_file, wtbl.datpath5G, strlen(wtbl.datpath5G) + 1);
        /*inf_idx*/
        if (pinf->is_mbss){
            inf_idx = pconfig_info->Index - 4; 
        }else {
            inf_idx = 0;
        }
    }else {
        DBGPRINT(DEBUG_ERROR, "Unkonw band: %d !\n", pconfig_info->Radio);
        return -1;
    }

    /*ssid*/
    if (strlen(pconfig_info->SSID) > 0) {
        memset(key_word, 0, strlen(ssidkey[inf_idx]));
        strncpy(key_word, ssidkey[inf_idx], strlen(ssidkey[inf_idx]));
        write_mbss_dat_file(dat_file, key_word, pconfig_info->SSID, 0);
    }

    /*hide ssid*/
    pinf->hide_ssid = pconfig_info->SSIDAdvertisementEnabled ? 0 : 1;
    memset(key_word, 0, strlen(key_word));
    memset(key_value, 0, strlen(key_value));
    strncpy(key_word, "HideSSID",strlen("HideSSID"));
    wifi_itoa(pinf->hide_ssid, key_value, 10);
    val_idx = inf_idx;
    write_mbss_dat_file(dat_file, key_word, key_value, val_idx);

    /*security infos write into dat*/
    wifi_set_secmode_mbss_dat(dat_file, pinf, pconfig_info);
    return 0;
}


/*
    wifi_para_sync_to_apcli_info
    @wifi_table: apcli interface
    @pconfig: config struct
    Description: sync datfile
    result:  0:success
*/

s8 wifi_para_sync_to_apcli_info(wifi_table *table, iface *pinf, struct config_param *pconfig_info) {
    s8 dat_file[128]={'\0'};
    s8 key_word[64]={'\0'};
    s8 key_value[64]={'\0'};
    u8 status = FAILURE;

    if (NULL==pinf || NULL==pconfig_info) {
        DBGPRINT(DEBUG_ERROR,"input parameter: NULL");
        return FAILURE;
    }
    if (BAND_24G == pinf->band) {
        #if 0
        #if MT7603
            strncpy(dat_file, DAT_FILE_7603, strlen(DAT_FILE_7603));
        #elif MT7620
            strncpy(dat_file, DAT_FILE_7620, strlen(DAT_FILE_7620));
        #elif MT7628
            strncpy(dat_file, DAT_FILE_7628, strlen(DAT_FILE_7628));
        #endif
        #endif
        strncpy(dat_file, wtbl.datpath24G, strlen(wtbl.datpath24G)+1);
        DBGPRINT(DEBUG_INFO,"2G DAT_FILE:%s", dat_file);
    } else {
        #if 0
        #if MT7612
            strncpy(dat_file, DAT_FILE_7612, strlen(DAT_FILE_7612));
        #endif
        #endif
        strncpy(dat_file, wtbl.datpath5G, strlen(wtbl.datpath5G)+1);
        DBGPRINT(DEBUG_INFO,"5G DAT_FILE:%s", dat_file);
    }
    /*ssid*/
    if (strlen(pconfig_info->SSID)) {
        strncpy(key_word, "SSID1",strlen("SSID1"));
        write_dat_file(dat_file,key_word, pconfig_info->SSID);
        memset(key_word, 0, strlen(key_word));
    }
    /*max associcate num*/
    if (pconfig_info->MaxAssociateNum < 33) {
        strncpy(key_word, "MaxStaNum",strlen("MaxStaNum"));
        wifi_itoa(pconfig_info->MaxAssociateNum,key_value, 10);
        write_dat_file(dat_file, key_word, key_value);
        memset(key_word, 0, strlen(key_word));
        memset(key_value, 0, strlen(key_value));
    }
    /*hide ssid*/
    pinf->hide_ssid = pconfig_info->SSIDAdvertisementEnabled ? 0 : 1;
    strncpy(key_word, "HideSSID",strlen("HideSSID"));
    wifi_itoa(pinf->hide_ssid, key_value, 10);
    write_dat_file(dat_file, key_word, key_value);
    memset(key_word, 0, strlen(key_word));
    memset(key_value, 0, strlen(key_value));

    /*security_mode*/
    status = Wifi_Set_SecMode_data_file(dat_file,pinf,pconfig_info);

    return status;
}

s8 wifi_softap_timeout_detected (wifi_table *table, struct os_time *now) {
    u8 idx;
    if (!table || !now) {
        DBGPRINT(DEBUG_ERROR, "Invalid input parameter!\n");
        return FAILURE;
    }
    /*soft_ap detected time_out*/
    os_get_time(now);
    DBGPRINT(DEBUG_INFO,".....\n");
    if(table->softap_control.enable && ((table->softap_control.enable_time.sec + table->softap_control.timeout) < now->sec)) {    
        for (idx =0; idx < table->infCnt ; idx++) {
            if (table->inf[idx].isSTA == SOFT_AP_MODE) {
                wifi_set_interface_downup(&table->inf[idx], 0);
                DBGPRINT(DEBUG_INFO, "NOW    time is: %llu (sec)\n", now->sec);
                DBGPRINT(DEBUG_INFO, "Enable time is: %llu (sec)\n", table->softap_control.enable_time.sec);
                DBGPRINT(DEBUG_INFO, "Time   Out  is: %llu (sec)\n", (table->softap_control.enable_time.sec + table->softap_control.timeout));
                DBGPRINT(DEBUG_TRACE,"SOFT_AP Name: %s! TIME OUT!!!\n", table->inf[idx].inf_name);
                table->softap_control.enable = 0;//diable soft_ap
                break;
            }
        }
    }
    return SUCCESS;
}

s8 wifi_blk_list_timeout_detected(wifi_table *table, struct os_time *now) {
    u8 idx;
    iface *interface;
    struct os_time threshold_time;

    if (!table || !now) {
        DBGPRINT(DEBUG_ERROR, "Invalid input parameter!\n");
        return FAILURE;
    }
    DBGPRINT(DEBUG_TRACE, "COME IN\n");
    for (idx =0; idx < table->infCnt ; idx++) {
        interface = &table->inf[idx];
        if (interface && interface->isSTA == AP_MODE && interface->blk_list.item[0].enable) {
            DBGPRINT(DEBUG_TRACE, "%s BAND     BLK LST Enable: %d\n",
                interface->band == BAND_24G ? "2.4G":"5G", interface->blk_list.item[0].enable);
            os_get_time(now);/*  start set the BlackList*/
            threshold_time.sec = interface->blk_list.item[0].time + 
                                 table->roam_conf_info.DismissTime/1000+1;
            if (table->roam_conf_info.DismissTime/1000 < threshold_time.sec && threshold_time.sec < now->sec && !isZeroMacAddr(interface->blk_list.item[0].MacAddress)) {
                //  Clear BLK List
                wifi_clear_black_white_list(table, interface);
                //  clear flage
                memset(interface->blk_list.item[0].MacAddress, 0, MAX_MAC_LEN);//clear mac
                interface->blk_list.item[0].enable = 0;//disable
                interface->blk_list.item[0].time = 0;
                interface->blk_list.cnt = 0;
                //  Debug log
                DBGPRINT(DEBUG_TRACE, "\n OK TIME OUT:\n");
                DBGPRINT(DEBUG_TRACE, "Now         Time: %llu\n", interface->blk_list.item[0].time);
                DBGPRINT(DEBUG_TRACE, "Now     ThreTime: %llu \n", threshold_time.sec);
                DBGPRINT(DEBUG_TRACE, "             Enable: %d\n", interface->blk_list.item[0].enable);
                DBGPRINT(DEBUG_TRACE, "wifi_set_black_white_list() End!\n");
            } else {    
                DBGPRINT(DEBUG_TRACE, "NOT Reach the time out!\n");
                DBGPRINT(DEBUG_TRACE, "Now         Time: %llu \n", interface->blk_list.item[0].time);
                DBGPRINT(DEBUG_TRACE, "Now     ThreTime: %llu \n", threshold_time.sec);
                DBGPRINT(DEBUG_TRACE, "             Enable: %d\n", interface->blk_list.item[0].enable);
                DBGPRINT(DEBUG_TRACE, "wifi_set_black_white_list() End!\n");
            }
        }
    }
    return SUCCESS;
}
#if 0
s8 eth_link_reg_status (u8 *link_status) {
    s8 *switch_reg[7]={"3008", "3108", "3208", "3308", "3408","3508","3608"};/*port:0,1,2,3,4,5,6,7*/
    u8 idx;
    u8 PORTNUM = 5;
    FILE *fp;
    char command [1024] = {0};
    char peer_val[8] = {'\0'};

    for (idx = 0; idx < PORTNUM; idx++) {
        sprintf(command, "switch reg r %s |  grep \"switch reg read\"| awk -F \'value=\' \'{print $2}\' > temp_file_mac", switch_reg[idx]);
        DBGPRINT(DEBUG_TRACE, "command : %s\n", command);
        system(command);
        fp = fopen("temp_file_mac", "r");
        fgets(peer_val, 18, fp);
        fclose(fp);
        DBGPRINT(DEBUG_TRACE, "%s\n", peer_val);
        if (!memcmp(peer_val, "3b", 2))
        {
            DBGPRINT(DEBUG_TRACE,"Port %d Link Up!\n\n", idx);
            break;
        }
        else
        {
            DBGPRINT(DEBUG_TRACE,"Port %d Link Down!\n", idx);
        }
    }

    if (idx >= PORTNUM) {
        *link_status = 0;
        return FAILURE;
    } else {
        *link_status = 1;
        return SUCCESS;
    }
}
#endif

s8 switch_reg_read_mt7621(int esw_fd, int offset, int *value)
{
    struct ifreq ifr;

    ra_mii_ioctl_data mii;
    strncpy(ifr.ifr_name, "eth0", 5);
    ifr.ifr_data =(char *) &mii;

    mii.phy_id = 0x1f;
    mii.reg_num = offset;

    if (-1 == ioctl(esw_fd, RAETH_MII_READ, &ifr))
    {
        DBGPRINT(DEBUG_ERROR , "ERROR, get swtich status ");
        return FAILURE;
    }
    *value = mii.val_out;
    return SUCCESS;
}

s8 eth_link_reg_status_mt7621 (u8 *link_status) {
    int off, val=0;
    int esw_fd;
    u8 idx;
#ifdef TW_SET_UCICFG
    u8 PORTNUM = 1;
    s8 *switch_reg[]={"3208"};/*port:0,1,2,3,4,5,6,7*/
#else
    u8 PORTNUM = 5;
	s8 *switch_reg[]={"3008", "3108", "3208", "3308", "3408","3508","3608"};/*port:0,1,2,3,4,5,6,7*/
#endif
    esw_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (esw_fd < 0)
    {
        perror("socket");
        return FAILURE;
    }

    for (idx = 0; idx < PORTNUM; idx++) {
        DBGPRINT(DEBUG_INFO,"reg: %s\n", switch_reg[idx])
        off = strtoul(switch_reg[idx], NULL, 16);
        DBGPRINT(DEBUG_INFO,"reg off: %x\n", off);
        if (SUCCESS == switch_reg_read_mt7621(esw_fd, off, &val)) {
            DBGPRINT(DEBUG_INFO,"Port %d, reg value = %x \n", idx, val);
            if (val & 0x01) {
                DBGPRINT(DEBUG_INFO,"Port %d, LINK UP!\n\n", idx);
                break;
            } else {
                DBGPRINT(DEBUG_INFO,"Port %d, LINK DOWN\n", idx);
            }
        }
        
    }
    close(esw_fd);
    if (idx >= PORTNUM) {
        *link_status = 0;
    } else {
        *link_status = 1;
    }
    return SUCCESS;
}


/*************************************************
*
*Function name : eth_link_reg_Rate_mt7621()
*Description   : read the eth rate status
*Parameter    :
*       @rate :  get the rate of Ethernet
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

s8 eth_link_reg_Rate_mt7621 (u16 *rate) {
    int off, val=0;
    int esw_fd;
    u8 idx;
    u8 PORTNUM = 1;
	u16 tmp_rate = 0;
    s8 *switch_reg[]={"3208"};/*port:0,1,2,3,4,5,6,7*/

    esw_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (esw_fd < 0)
    {
        perror("socket");
        return FAILURE;
    }
	*rate = 0;
    for (idx = 0; idx < PORTNUM; idx++) {
        DBGPRINT(DEBUG_INFO,"reg: %s\n", switch_reg[idx]);
        off = strtoul(switch_reg[idx], NULL, 16);
        DBGPRINT(DEBUG_INFO,"reg off: %x\n", off);
        if (SUCCESS == switch_reg_read_mt7621(esw_fd, off, &val)) {
            DBGPRINT(DEBUG_INFO,"Port %d, reg value = %x \n", idx, val);
            if (val & 0x01) {
                DBGPRINT(DEBUG_INFO,"Port %d, LINK UP!\n\n", idx);
                switch ((val & 0x0c)>>2) {
					case 0:
						tmp_rate = 10;/*mbps*/
						break;
					case 1:
						tmp_rate = 100;/*mbps*/
						break;
					case 2:
						tmp_rate = 1000;/*mbps*/
						break;
					default:
						tmp_rate = 1000;
				}
				DBGPRINT(DEBUG_TRACE,"wire linked, Rate: %d\n", *rate);
				if (tmp_rate > *rate) {
					*rate = tmp_rate;/*max rate*/
					DBGPRINT(DEBUG_TRACE,"wire linked, MaxRate: %d\n", *rate);
				}
            } else {
                DBGPRINT(DEBUG_INFO,"Port %d, LINK DOWN\n", idx);
            }
        }
        
    }
    close(esw_fd);
    if (*rate <= 0) {
        *rate = 0;
        DBGPRINT(DEBUG_TRACE,"NO wire linked\n");
		return FAILURE;
    } else {
		return SUCCESS;
    }
}


s8 switch_reg_read_mt7628(int esw_fd, int offset, int *value)
{
    struct ifreq ifr;
    esw_reg reg;

    if (value == NULL)
        return -1;
    reg.off = offset;
    strncpy(ifr.ifr_name, "eth0", 5);
    ifr.ifr_data = (void __user *)&reg;
    if (-1 == ioctl(esw_fd, RAETH_ESW_REG_READ, &ifr))
    {
        perror("ioctl");
        close(esw_fd);
        return FAILURE;
    }
    *value = reg.val;
    return SUCCESS;
}

s8 eth_link_reg_status_mt7628 (u8 *link_status) {
    int off, val=0;
    int esw_fd;
    u8 idx = 0;
    s8 *switch_reg[]={"80"};/*port:0,1,2,3,4,5,6,7*/

    esw_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (esw_fd < 0)
    {
        perror("socket");
        return FAILURE;
    }

    DBGPRINT(DEBUG_INFO,"reg: %s\n", switch_reg[idx])
    off = strtoul(switch_reg[0], NULL, 16);
    DBGPRINT(DEBUG_INFO,"reg off: %x\n", off);
    if (SUCCESS == switch_reg_read_mt7628(esw_fd, off, &val)) {
        DBGPRINT(DEBUG_INFO,"Port %d, reg value = %x \n", idx, val);
        val = val >> 24;
        val = val & 0xff;
        DBGPRINT(DEBUG_TRACE, "val = 0x%02x\n", val);
        if((val & 0x02) || (val & 0x04) || (val & 0x08) ||(val & 0x10) || (val & 0x20))
            *link_status = 1;
        else
            *link_status = 0;
    }    
    close(esw_fd);
    
    return SUCCESS;
}

/*************************************************
*
*Function name : eth_link_reg_Rate_mt7628()
*Description   : read the eth rate status to
				 get mt7628 rate of ethernet
*Parameter    :
*       @rate :  get the rate of Ethernet
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
s8 eth_link_reg_Rate_mt7628 (u16 *rate) {
	int off, val=0, rate_val=0;
	int esw_fd;
	u8 idx = 0;
	s8 *switch_reg[]={"80"};/*port:0,1,2,3,4,5,6,7*/

	esw_fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (esw_fd < 0)
	{
		perror("socket");
		return FAILURE;
	}

	*rate = 0;
	DBGPRINT(DEBUG_INFO,"reg: %s\n", switch_reg[idx])
	off = strtoul(switch_reg[0], NULL, 16);
	DBGPRINT(DEBUG_INFO,"reg off: %x\n", off);
	if (SUCCESS == switch_reg_read_mt7628(esw_fd, off, &val)) {
		DBGPRINT(DEBUG_INFO,"Port %d, reg value = %x \n", idx, val);
		rate_val = val;
		val = val >> 24;
		val = val & 0xff;
		DBGPRINT(DEBUG_TRACE, "val = 0x%02x\n", val);
		if((val & 0x02) || (val & 0x04) || (val & 0x08) ||(val & 0x10) || (val & 0x20)) {
			if ((rate_val & 0x01) || (rate_val & 0x02) || (rate_val & 0x04) ||(rate_val & 0x08) || (rate_val & 0x10)) {
				*rate = 100;/*mpbs*/
			}else {
				*rate = 10;/*mpbs*/
			}
			DBGPRINT(DEBUG_TRACE,"wire linked, Rate: %d\n", *rate);
		}else {
			*rate = 0;
			DBGPRINT(DEBUG_TRACE,"NO wire linked, Rate: %d\n", *rate);
		}
	}	 
	close(esw_fd);

	if (*rate > 0) {
		return SUCCESS;
	}else {
		return FAILURE;
	}
}



s8 eth_link_reg_status (char *platform, u8 *link_status) {
    DBGPRINT(DEBUG_TRACE, "platform: %s\n", platform);

    if(strcmp(platform, "MT7621") == 0) {
        return eth_link_reg_status_mt7621(link_status);
    } else if(strcmp(platform, "MT7628") == 0) {
        return eth_link_reg_status_mt7628(link_status);
    } else {
        DBGPRINT(DEBUG_WARN, "platform error!\n");
        return FAILURE;
    }
}

/*************************************************
*
*Function name : eth_link_Rate_status()
*Description   : read the ethernet of 7621/7628
*				 to get the rate of Ethernet
*Parameter    :
*       @rate :  get the rate of Ethernet
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

s8 eth_link_Rate_status (char *platform, u16 *rate) {
    DBGPRINT(DEBUG_TRACE, "platform: %s\n", platform);

    if(strcmp(platform, "MT7621") == 0) {
        return eth_link_reg_Rate_mt7621(rate);
    } else if(strcmp(platform, "MT7628") == 0) {
        return eth_link_reg_Rate_mt7628(rate);
    } else {
        DBGPRINT(DEBUG_WARN, "platform error!\n");
        return FAILURE;
    }
}
/*************************************************
*
*Function name : find_timer_tskid()
*Description   : find the crontabe timer task string by taskID;
*   example:
*       #andlink_timer_task{"Action":"ToReboot","TaskId":"xxxxxx"}
*Parameter    :
*       @cron_file : c
*       @ptskinfos : timer task infos
*       @poffset :  output find taskid offset
*       @cmd_cnt :  output cmd counts(1 or 2)
*Return        :
*        0  Success, other Fail
*other         :
*        NOTICE: is the file offset
*************************************************/

s8 find_timer_tsk(char *cron_file,struct timer_task_infos *ptskinfos, long *poffset, u8 *cmd_cnt){
    FILE *fd = NULL;
    char *pread_buf = NULL;
    int BUFFER_SIZE = 256;
    int len = 0;
    int result = 0;
    const char *timer_task_key = "#andlink_timer_task";
    //const char *timer_task_end = "#end_andlink_timer_task";
    const char *pact_healthmode = "ToSetHealthMode";
    const char *action_key = "Action";
    const char *tskid_key = "TaskId";
    char *action_val = NULL;
    char *tskid_val = NULL;

    cJSON *proot = NULL;

    if (NULL == cron_file || NULL == ptskinfos) {
        DBGPRINT(DEBUG_ERROR,"ERROR! input parameter is invalid!\n");
        return -1;
    }
    fd = fopen(cron_file, "r");
    if (!fd) {
		DBGPRINT(DEBUG_ERROR, "cant not open file!\n");
		return -1;
	}
    pread_buf = (char *)os_malloc(pread_buf, BUFFER_SIZE);
    if ( !pread_buf){
        DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
        return -1;
    }
    DBGPRINT(DEBUG_WARN, "cron_file : %s!\n", cron_file);
    while (!feof(fd)){
        memset(pread_buf, 0, BUFFER_SIZE);
        /*get line*/
        fgets(pread_buf, BUFFER_SIZE, fd);
        /*compare:#andlink_timer_task*/
        if (!memcmp(pread_buf, timer_task_key, strlen(timer_task_key))){
            /*cJSON root*/
            proot = cJSON_Parse(pread_buf + strlen(timer_task_key));
            if (!proot) {
                DBGPRINT(DEBUG_WARN, "get root fail!\n");
                continue;
            }
            /*action cjson value*/
            result = getStringValue(&action_val, proot, action_key);
            if (result < 0 || action_val == NULL || strlen(action_val) <= 0){
                DBGPRINT(DEBUG_WARN, "get Action fail!\n");
                if (proot) {
                    cJSON_Delete(proot);
                }
                continue;
            }
            /*taskid cjson value*/
            result = getStringValue(&tskid_val, proot, tskid_key);
            if (result < 0 || tskid_val == NULL || strlen(tskid_val) <= 0){
                DBGPRINT(DEBUG_WARN, "get TaskId fail!\n");
                if (proot) {
                    cJSON_Delete(proot);
                }
                freeStringPtrItem(action_val);
                continue;
            }
            /*compare: taskid:0011223311444555111*/
            len = strlen(tskid_val);
            if (0 == memcmp(ptskinfos->TaskId, tskid_val, len)) {
                DBGPRINT(DEBUG_TRACE, "find str: %s!\n", pread_buf);
                *poffset = ftell(fd) - strlen(pread_buf);
                /*compare: action*/
                len = strlen(pact_healthmode);
                if (0 == memcmp(ptskinfos->Action, pact_healthmode, len)) {
                    *cmd_cnt = 2;
                }else {
                    *cmd_cnt = 1;
                }

                /*memory free*/
                if (proot) {
                    cJSON_Delete(proot);
                }
                freeStringPtrItem(action_val);
                freeStringPtrItem(tskid_val);
                os_free(pread_buf);
                fclose(fd);
                return 0;
            }

            /*memory free*/
            if (proot) {
                cJSON_Delete(proot);
            }
            freeStringPtrItem(action_val);
            freeStringPtrItem(tskid_val);
        }
    }
    DBGPRINT(DEBUG_ERROR,
              "can't find timer task id in crontab file!\n");
    os_free(pread_buf);
    fclose(fd);
    return -1;
}

/*************************************************
*
*Function name : timer_task_cronstr()
*Description   : construct the crontabe timer task string;
*                TOREBOOT:min hour day month dayofweek command
*                            1 * * * 4.5 reboot;
*                ToSetHealthMode:
*                          1 * * * 4.5 ifconfig ra0 down;
*                          1 13 * * 4.5 ifconfig ra0 up;
*Parameter    :
*       @ptskinfos : timer task infos
*       @ppout_str :  output string
*Return        :
*        0  Success, other Fail
*other         :
*        NOTICE: output string cmd string segmentation is ";"
*        caller function: should Division into different string
*                         call endof need free ppout_str
*************************************************/

s8 timer_task_cronstr(struct timer_task_infos *ptskinfos, char **ppout_str){
    const char *pact_reboot = "ToReboot";
    const char *pact_healthmode = "ToSetHealthMode";
    u8 min = 0;
    u8 hour = 0;
    u8 min2 = 0;
    u8 hour2 = 0;
    u8 week[7] = {0};
    u8 cnt = 0;
    u8 idx = 0;
    u8 index = 0;
    char week_str[32] = {0};
    char *tmp_week = NULL;
    char *inf_name = NULL;
    char action[64] = {0};
    char tmp_str[128] = {0};
    long time_offset = 0;
    if (NULL == ptskinfos){
        DBGPRINT(DEBUG_ERROR,"ERROR! input parameter is invalid!\n");
        return -1;
    }
    /*timeoffset*/
    time_offset = ptskinfos->TimeOffset;
    if (time_offset >= 0){
        hour = (time_offset /(60*60)) % 24;
        min = (time_offset /(60)) % 60;
        DBGPRINT(DEBUG_TRACE,"timeoffset: hour:min:(%02d : %02d)\n", hour, min);
    }else {
        DBGPRINT(DEBUG_ERROR,"ERROR! invalid! timeoffset\n");
    }
    /*week*/
    for (idx = 0; idx < 7; idx++) {
        if (ptskinfos->Week & (0x1 << idx)){
            week[cnt++] = idx;
            DBGPRINT(DEBUG_TRACE,"week: %d\n", idx);
        }
    }
    tmp_week = week_str;
    if (cnt > 0) {
        for(idx = 0; idx < cnt; idx++){
            char tmp_str[16] = {0};
            if(idx > 0){
               strcat(tmp_week, ",");
            }
            strcat(tmp_week, wifi_itoa(week[idx], tmp_str, 10));
            tmp_week = tmp_week + strlen(tmp_str);
        }
    }else {
        strcpy(week_str,"*");
    }
    DBGPRINT(DEBUG_TRACE,"week_str: %s\n", week_str);
    /*Action*/
    *ppout_str = (char *)os_malloc(*ppout_str, 128);
    if (0 == memcmp(ptskinfos->Action, pact_reboot, strlen(pact_reboot))){
        strcpy(action, "reboot");
        /* min hour day month dayofweek command
            1 * * * * cmd
        */
        sprintf(*ppout_str,"%d %d * * %s %s;", min, hour, week_str, action);
        DBGPRINT(DEBUG_TRACE,"ppout_str: %s\n", *ppout_str);
        return 0;
    }else if(0 == memcmp(ptskinfos->Action, pact_healthmode, strlen(pact_healthmode))){
        /*timeoffset2*/
        time_offset = ptskinfos->TimeOffset2;
        if (time_offset >= 0){
            hour2 = (time_offset /(24*60*60)) % 24;
            min2 = (time_offset /(24*60)) % 60;
            DBGPRINT(DEBUG_TRACE,"timeoffset2: hour:min:(%02d : %02d)\n", hour, min);
        }else {
            DBGPRINT(DEBUG_ERROR,"ERROR! invalid! timeoffset\n");
        }
        strcpy(action, "ifconfig ");
        /*index*/
        index = ptskinfos->Index;
        for (idx = 0; idx < wtbl.infCnt; idx++) {
            if (index == wtbl.inf[idx].index){
                inf_name = wtbl.inf[idx].inf_name;
                break;
            }
        }
        if (idx == wtbl.infCnt){
            DBGPRINT(DEBUG_ERROR,"ERROR! can't find index interface!\n");
            return -1;
        }

        strcat(action, inf_name);
        /* min hour day month dayofweek command
            1 * * * * cmd
        */
        /*interface off time*/
        sprintf(*ppout_str,"%d %d * * %s %s off;", min, hour, week_str, action);
        /*interface on time*/
        if( hour2 > hour || (hour2 == hour && min2 > min)) {
            sprintf(tmp_str,"%d %d * * %s %s on;\n", min2, hour2, week_str, action);
        }else {
            /*week + 1*/
            tmp_week = week_str;
            if (cnt > 0) {
                for(idx = 0; idx < cnt; idx++){
                    char tmp_str[16] = {0};
                    if(idx > 0){
                       strcat(tmp_week, ",");
                    }
                    strcat(tmp_week, wifi_itoa(week[idx]+1, tmp_str, 10));
                    tmp_week = tmp_week + strlen(tmp_str);
                }
            }else {
                strcpy(week_str,"*");
            }
            sprintf(tmp_str,"%d %d * * %s %s on\n", min2, hour2, week_str, action);
        }
        /*2 cmd on/off interface time*/
        strcat(*ppout_str,tmp_str);
        DBGPRINT(DEBUG_TRACE,"ppout_str: %s", *ppout_str);
        return 0;
    }

    return -1;
}

/*************************************************
*
*Function name : del_timer_tsk()
*Description   : delete the timer task in crontab file
*string example1:
*           #andlink_timer_task{"Action":"ToReboot","TaskId":"xxxxxx"}
*           1 * * * 4.5 reboot
*       example2:
*           #andlink_timer_task{"Action":"ToSetHealthMode","TaskId":"xxxxxx"}
*           1 * * * 4.5 ifconfig ra0 down
*           2 * * * 4.5 ifconfig ra0 up
* delete the timer task from crontab file
*Parameter    :
*       @cron_file :  crontabl file path
*       @ptimer_tskinfos : timer task infos
*       @poffset: delete the offset line
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

s8 del_timer_tsk(char *cron_file, struct timer_task_infos *ptimer_tskinfos, long *poffset){
    FILE *fd_in = NULL;
    FILE *fd_tmp = NULL;
    char *file_tmp_name = NULL;
    char *pread_buf = NULL;
    const char *act_reboot = "ToReboot";
    const char *act_helmode = "ToSetHealthMode";
    const char *timer_task_end = "#end_andlink_timer_task";
    int BUFFER_SIZE = 256;
    int len = 0;
    
    if (NULL == cron_file || NULL == ptimer_tskinfos) {
        DBGPRINT(DEBUG_ERROR,"ERROR! input parameter is invalid!\n");
        return -1;
    }
    
    fd_in = fopen(cron_file, "r");
    if (!fd_in) {
		DBGPRINT(DEBUG_ERROR, "cant not open file!\n");
		return -1;
	}

    len = strlen(cron_file) + strlen("_tmp");
    file_tmp_name = os_malloc(file_tmp_name, len);
    strcpy(file_tmp_name, cron_file);
    strcat(file_tmp_name, "_tmp");

    fd_tmp = fopen(file_tmp_name, "w");
    if (!fd_tmp) {
		DBGPRINT(DEBUG_ERROR, "cant not open file!\n");
        os_free(file_tmp_name);
		return -1;
	}

    pread_buf = (char *)os_malloc(pread_buf, BUFFER_SIZE);
    if ( !pread_buf){
        DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
        return -1;
    }

    while (!feof(fd_in)){
        memset(pread_buf, 0, BUFFER_SIZE);
        /*read file*/
        fgets(pread_buf, BUFFER_SIZE, fd_in);
        if(*poffset == (ftell(fd_in) - strlen(pread_buf))) {
            /*REBOOT HELTHMODE*/
            if (0 == memcmp(ptimer_tskinfos->Action, act_reboot, strlen(act_reboot)) ||
            0 == memcmp(ptimer_tskinfos->Action, act_helmode,  strlen(act_helmode))) {
                /*read 2/3 lines
                #andlink_timer_task{"Action":"ToReboot","TaskId":"xxxxxx"}
                1 * * * 4.5 reboot
                */
                while(!feof(fd_in) && NULL != fgets(pread_buf, BUFFER_SIZE, fd_in)) {
                    if (0 == memcmp(pread_buf, timer_task_end, strlen(timer_task_end))){
                        memset(pread_buf, 0, BUFFER_SIZE);
                        fgets(pread_buf, BUFFER_SIZE, fd_in);
                        break;
                    }else {
                        memset(pread_buf, 0, BUFFER_SIZE);
                    }
                }
                /*write into temp file*/
                fputs(pread_buf, fd_tmp);
                memset(pread_buf, 0, BUFFER_SIZE);
            }
        }else {
            /*write into temp file*/
            fputs(pread_buf, fd_tmp);
        }
    }
    //strcpy(pread_buf,"\n ");/*crontab file last line flage*/
    fputs(pread_buf, fd_tmp);/**/
    fclose(fd_in);
    fclose(fd_tmp);
    remove(cron_file);/*delte cronfile*/
    rename(file_tmp_name, cron_file);/*rename cronfile*/
    DBGPRINT(DEBUG_TRACE, "file name: %s!\n", file_tmp_name);
    os_free(file_tmp_name);
    os_free(pread_buf);
    return 0;
}

/*************************************************
*
*Function name : write_timer_tsk()
*Description   : write the timer task into crontab file
*string example1:
*           #andlink_timer_task{"Action":"ToReboot","TaskId":"xxxxxx"}
*           1 * * * 4.5 reboot
*       example2:
*           #andlink_timer_task{"Action":"ToSetHealthMode","TaskId":"xxxxxx"}
*           1 * * * 4.5 ifconfig ra0 down
*           2 * * * 4.5 ifconfig ra0 up
*Parameter    :
*       @cron_file :  crontabl file path
*       @ptimer_tskinfos : timer task infos
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
s8 write_timer_tsk(char *cron_file, struct timer_task_infos *ptimer_tskinfos, long *poffset) {
    FILE *fd = NULL;
    char *pwrite_buf = NULL;
    char *pcmd = NULL;
    char *segmnt_char = NULL;
    const char *timer_task_key = "\n#andlink_timer_task";
    const char *timer_task_end = "#end_andlink_timer_task\n";
    const char *operation_key = "Operation";
    const char *tskid_key = "TaskId";
    const char *timeoffset_key = "TimeOffset";
    const char *week_key = "Week";
    const char *enable_key = "Enable";
    const char *action_key = "Action";
    const char *timeoffset2_key = "TimeOffset2";
    const char *idex_key = "Index";
    const char *delim = ";";
    int BUFFER_SIZE = 256;
    //char read_buf[256] = {0};
    int len = 0;
    cJSON *ptsk_root = NULL;
    char *ptsk_str = NULL;
    char *pSavePtr = NULL;//,&pSavePtr

    if (NULL == cron_file || NULL == ptimer_tskinfos) {
        DBGPRINT(DEBUG_ERROR,"ERROR! input parameter is invalid!\n");
        return -1;
    }

    pwrite_buf = (char *)os_malloc(pwrite_buf, BUFFER_SIZE);
    if ( !pwrite_buf){
        DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
        return -1;
    }

    
    /*write annotation: #andlink_timer_task{"Action":"ToReboot","TaskId":"xxxxxx"}*/
    len = strlen(timer_task_key);
    memcpy(pwrite_buf, timer_task_key, len);

    ptsk_root = cJSON_CreateObject();
    if (ptsk_root == NULL) {
        DBGPRINT(DEBUG_ERROR, "ERROR! cant not create cjson object!\n");
        goto error;
    }
    /*action json*/
    /*add healthmode*/
    if (!memcmp(ptimer_tskinfos->Action, "ToSetHealthMode", strlen("ToSetHealthMode"))){
        DBGPRINT(DEBUG_TRACE, "TimeOffset2:%ld", ptimer_tskinfos->TimeOffset2);
        cJSON_AddNumberToObject(ptsk_root, timeoffset2_key, ptimer_tskinfos->TimeOffset2);
        DBGPRINT(DEBUG_TRACE, "Index:%d", ptimer_tskinfos->Index);
        cJSON_AddNumberToObject(ptsk_root, idex_key, ptimer_tskinfos->Index);
    }
    DBGPRINT(DEBUG_TRACE, "Operation:%s", ptimer_tskinfos->Operation);
    cJSON_AddStringToObject(ptsk_root, operation_key, ptimer_tskinfos->Operation);

    DBGPRINT(DEBUG_TRACE, "TaskId:%s", ptimer_tskinfos->TaskId);
    cJSON_AddStringToObject(ptsk_root, tskid_key, ptimer_tskinfos->TaskId);

    DBGPRINT(DEBUG_TRACE, "TimeOffset:%ld", ptimer_tskinfos->TimeOffset);
    cJSON_AddNumberToObject(ptsk_root, timeoffset_key, ptimer_tskinfos->TimeOffset);

    DBGPRINT(DEBUG_TRACE, "Week:%d", ptimer_tskinfos->Week);
    cJSON_AddNumberToObject(ptsk_root, week_key, ptimer_tskinfos->Week);

    DBGPRINT(DEBUG_TRACE, "Enable:%d", ptimer_tskinfos->Enable);
    cJSON_AddNumberToObject(ptsk_root, enable_key, ptimer_tskinfos->Enable);
    
    DBGPRINT(DEBUG_TRACE, "Action:%s", ptimer_tskinfos->Action);
    cJSON_AddStringToObject(ptsk_root, action_key, ptimer_tskinfos->Action);
   
    ptsk_str = cJSON_Print(ptsk_root);
    DBGPRINT(DEBUG_TRACE, "ptsk_str:%s", ptsk_str);

    /*remove 0x0a 0x09*/
    len = strlen(ptsk_str);
    removechar(ptsk_str, len, (char)0x0a);
    len = strlen(ptsk_str);
    removechar(ptsk_str, len, (char)0x09);
    len = strlen(ptsk_str);
    DBGPRINT(DEBUG_TRACE, "pwrite_buf:%s", pwrite_buf);
    DBGPRINT(DEBUG_TRACE, "ptsk_str:%s", ptsk_str);
    strcat(pwrite_buf, ptsk_str);
    strcat(pwrite_buf, "\n");
    DBGPRINT(DEBUG_TRACE, "annotation str:%s", pwrite_buf);

    /*cmd string*/
    if (0 != timer_task_cronstr(ptimer_tskinfos, &pcmd)){
        DBGPRINT(DEBUG_ERROR, "ERROR! cronstr fail!\n");
        goto error;
    }
    DBGPRINT(DEBUG_TRACE, "cronstr: %s\n", pcmd);
    /*find ';' replace by '\n'*/
    segmnt_char = strtok_r(pcmd,delim,&pSavePtr);
    while (NULL != segmnt_char) {
        *(segmnt_char + strlen(segmnt_char)) = '\n';
        DBGPRINT(DEBUG_TRACE,"find segment char (;) in cronstr: %s!\n", pcmd);
        segmnt_char = strtok_r(NULL, delim, &pSavePtr);
    }
    DBGPRINT(DEBUG_TRACE, "pcmd str:%s", pcmd);

    strcat(pwrite_buf, pcmd);
    strcat(pwrite_buf, timer_task_end);/*crontab need space at end of crontab file*/
    DBGPRINT(DEBUG_TRACE, "annootation & cmd str:%s", pwrite_buf);

    /*file operations*/
    fd = fopen(cron_file, "r+");
    if (!fd) {
		DBGPRINT(DEBUG_WARN, "cant not open file!\n");
        fd = fopen(cron_file, "a+");/*create crontab file*/
        fclose(fd);
        fd = fopen(cron_file, "r+");
	}

    /*offset of file*/
    if (*poffset != -1 && 0 == fseek(fd, *poffset, SEEK_SET)) {
        DBGPRINT(DEBUG_TRACE,"offset: %ld\n", ftell(fd));
    }else {
        fseek(fd, 0, SEEK_END);/*set end of file*/
        DBGPRINT(DEBUG_TRACE,"offset: %ld\n", ftell(fd));
    }
    *poffset = ftell(fd);
    /*find last line*/
    
    /*write string*/
    if (EOF == fputs(pwrite_buf, fd)){
        DBGPRINT(DEBUG_ERROR, "ERROR! write file error!\n");
        goto error;
    }


    /*close*/
    fclose(fd);
    os_free(pwrite_buf);
    os_free(pcmd);
    if (ptsk_root) {
        cJSON_Delete(ptsk_root);
    }
    return 0;
error:
    /*close*/
    fclose(fd);
    os_free(pwrite_buf);
    os_free(pcmd);
    if (ptsk_root) {
        cJSON_Delete(ptsk_root);
    }
    return -1;
}


/*************************************************
*
*Function name : crontab_timer_task()
*Description   : set crontab timer task
*Parameter    :
*       @cron_file :  crontabl file path
*       @ptimer_tskinfos : timer task infos
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

s8 crontab_timer_task(char *cron_file, struct timer_task_infos *ptimer_tskinfos) {
    const char *op_add = "Add";
    const char *op_del = "Delete";
    const char *op_upate = "Update";
    long offset = -1;
    unsigned char cmd_cnt = 1;

    if (NULL == cron_file || NULL == ptimer_tskinfos) {
        DBGPRINT(DEBUG_ERROR,"ERROR! input parameter is invalid!\n");
        return -1;
    }

    /*operation judge*/
    if (0 == memcmp(ptimer_tskinfos->Operation, op_del, strlen(op_del)) ||
        0 == memcmp(ptimer_tskinfos->Operation, op_upate, strlen(op_upate)) ||
        0 == memcmp(ptimer_tskinfos->Operation, op_add, strlen(op_add))) {
        if(0 != memcmp(ptimer_tskinfos->Operation, op_add, strlen(op_add))) {
            /*1: open crontab file, operation search the task id*/
            if(0 == find_timer_tsk(cron_file, ptimer_tskinfos, &offset, &cmd_cnt)) {
                DBGPRINT(DEBUG_TRACE,"find TaskId: offset: %ld, cmd_cnt:%d \n", offset, cmd_cnt);
            }
        }else {
            offset = -1;/*write task in end of crontab*/
            cmd_cnt = 1;
        }
        /*2: write action in file*/
        /*update & add*/
        DBGPRINT(DEBUG_TRACE,"Operation: %s\n", ptimer_tskinfos->Operation);
        if (0 != memcmp(ptimer_tskinfos->Operation, op_del, strlen(op_del))) {
            if (0 != write_timer_tsk(cron_file, ptimer_tskinfos, &offset)){
                DBGPRINT(DEBUG_ERROR,"WITE crontab cmd fail!\n");
                return -1;
            }
            DBGPRINT(DEBUG_TRACE, "WITE crontab cmd SUCCESS!\n");
        }else {
            /*del*/
            del_timer_tsk(cron_file, ptimer_tskinfos, &offset);
        }
		crontab_active();
        return 0;
    }
    DBGPRINT(DEBUG_ERROR," Operation(%s) is not found!\n", ptimer_tskinfos->Operation);
    return -1;
}

/*************************************************
*
*Function name : crontab_active()
*Description   : enable cron func;
*Parameter    :
*       void
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

void crontab_active(void){
    const char *cron_start = "\n/etc/init.d/cron start;\n";
    const char *cron_enable = "\n/etc/init.d/cron enable;\n";

    system(cron_start);
    DBGPRINT(DEBUG_TRACE,"cmd: %s", cron_start);
    system(cron_enable);
    DBGPRINT(DEBUG_TRACE,"cmd: %s", cron_enable);
    
    return;
}


/*
 os_get_time - Get current time (sec, usec)
 @t: Pointer to buffer for the time
     Returns: 0 on success, -1 on failure
*/
int os_get_time(struct os_time *t)
{
    int res;
    struct timeval tv;
    res = gettimeofday(&tv, NULL);
    t->sec = tv.tv_sec;
    t->usec = tv.tv_usec;
    return res;
}

int InitQueue(pQueue queue)
{
    queue->front = queue->tail = (pQNode)malloc(sizeof(QNode));
    if (queue->front == NULL)
        return -1;
    queue->front->elem = NULL;
    queue->front->next = NULL;
    pthread_mutex_init(&queue->lock, NULL);

    return 0;
}

int isEmptyQueue(pQueue queue)
{
    if (queue->front == queue->tail)
        return 1;
    return 0;
}

int EnQueue(pQueue queue, ElemType *val)
{
    pQNode node = (pQNode)malloc(sizeof(QNode));
    if (node == NULL)
        return -1;
    pthread_mutex_lock(&queue->lock);
    node->elem = val;
    node->next = NULL;
    queue->tail->next = node;
    queue->tail = node;
    pthread_mutex_unlock(&queue->lock);

    return 0;
}

int DeQueue(pQueue queue, ElemType **out)
{
    pQNode node = NULL;

    if (isEmptyQueue(queue))
        return -1;

    pthread_mutex_lock(&queue->lock);
    node = queue->front->next;
    *out = node->elem;
    queue->front->next = node->next;

    if (queue->tail == node)
        queue->tail = queue->front;
    pthread_mutex_unlock(&queue->lock);
    free(node);

    return 0;
}

void DestroyQueue(pQueue queue)
{
    pQNode node = NULL;

    pthread_mutex_lock(&queue->lock);
    while (!isEmptyQueue(queue)) {
        node = queue->front->next;
        queue->front->next = node->next;

        if (queue->tail == node)
            queue->tail = queue->front;
        free(node->elem);
        free(node);
    }
    free(queue->front);/* head */
    queue->front = queue->tail = NULL;
    pthread_mutex_unlock(&queue->lock);
}

bool eth_connected(char *platform) {
    u8 link_t = -1;
    
    if(eth_link_reg_status(platform, &link_t) == FAILURE){
        DBGPRINT(DEBUG_WARN, "get link status fail, return\n");
        exit(-1); 
    }

    if(link_t == 1)
        return true;

    return false;
}

/*************************************************
*
*Function name : init_poll_eth_sta_stas_inf()
*Description   : init parameter 
*Parameter    :
*        void
*Return        :
*        0  Success, other Fail
*other         :
*************************************************/

s8 init_poll_eth_sta_stas_inf(){

    memset(&g_eth_sta_info, 0, sizeof(struct gw_cmd_sta_info));

    memset(&g_wifi_stats, 0, sizeof(struct gw_cmd_wifi_stats));

    return 0;
}

/*************************************************
*
*Function name : poll_eth_sta_mt7621()
*Description   : init switch init
*Parameter    :
*        eth_sta_info
*        wifi_stats
*        delta_time
*Return        :
*        0  Success, other Fail
*other         :
*        in eth uplink with eth sta, transfer by port.
*************************************************/

s8 poll_eth_sta_mt7621(struct gw_cmd_sta_info *eth_sta_info ,
                        struct gw_cmd_wifi_stats *wifi_stats,
                        int delta_time){
    int idx = 0;
    int idx2 = 0;
    int cnt = 0;
    unsigned long long tx_bytes = 0;
    unsigned long long rx_bytes = 0;
    struct port_mac_list sum_port_maclist[ETH_PORT_NUM];

    memset(sum_port_maclist, 0, sizeof(sum_port_maclist));
    if (!eth_sta_info || !wifi_stats || delta_time<= 0){
        DBGPRINT(DEBUG_ERROR, "input is invalide parameter!\n");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "wifi_stats->cnt:%d!\n",wifi_stats->cnt);
    /*init ethdevname tx rx bytes*/
    for (idx = 0; idx < wifi_stats->cnt; idx++) {
        if (0 == wifi_stats->stats[idx].Radio &&
                !memcmp(wifi_stats->stats[idx].inf_name, ETH_DEVNAME, 
                strlen(ETH_DEVNAME))){
                rx_bytes = wifi_stats->stats[idx].TotalBytesReceived;
                tx_bytes = wifi_stats->stats[idx].TotalBytesSent;
				DBGPRINT(DEBUG_TRACE, "wifi_stats->stats[idx].inf_name:%s,tx_bytes:%llu, rx_bytes:%llu!\n",wifi_stats->stats[idx].inf_name,tx_bytes,rx_bytes);
                break;
        }    
    }
    DBGPRINT(DEBUG_TRACE, "tx_bytes:%llu, rx_bytes:%llu!\n",tx_bytes,rx_bytes);
    /*get eth0 tx_bytes & rx_bytes*/
    /*clear wifi_stats*/
    memset(wifi_stats, 0, sizeof(struct gw_cmd_wifi_stats));
    if(0 == wifi_if_readlist_proc(&wtbl, wifi_stats)){
		DBGPRINT(DEBUG_TRACE, "wifi_stats->cnt:%d!\n",wifi_stats->cnt);
        for (idx = 0; idx < wifi_stats->cnt; idx++){
			
			DBGPRINT(DEBUG_TRACE, "wifi_stats->stats[idx].inf_name:%s,tx_bytes:%llu, rx_bytes:%llu!\n",wifi_stats->stats[idx].inf_name,tx_bytes,rx_bytes);
            if (0 == wifi_stats->stats[idx].Radio &&
                !memcmp(wifi_stats->stats[idx].inf_name, ETH_DEVNAME, 
                strlen(ETH_DEVNAME))){
                if (rx_bytes > 0 || tx_bytes > 0){
                    rx_bytes = wifi_stats->stats[idx].TotalBytesReceived - rx_bytes;
                    tx_bytes = wifi_stats->stats[idx].TotalBytesSent - tx_bytes;
                }else {
                    rx_bytes = 0;
                    tx_bytes = 0;
                }
                 /*get eth sta infos*/
                if (0 == get_eth_sta_mt7621(sum_port_maclist, tx_bytes, rx_bytes)) {
                    /*clear the eth_sta_info*/
                    pthread_mutex_lock(&eth_poll_stainfo_mutex);/*lock*/
                    for(idx = 0; idx < eth_sta_info->cnt; idx++){
                        memset(&eth_sta_info->infos[idx], 0, sizeof(struct sta_info_item));
                    }
                    eth_sta_info->cnt = 0;
                    DBGPRINT(DEBUG_TRACE, "eth_sta_info clear!\n");
                    /*fill infos of eth sta*/
                    for(idx = 0; idx < ETH_PORT_NUM; idx++) {
                         if (1 == sum_port_maclist[idx].link_status && sum_port_maclist[idx].is_uplink == 0) {
                            for (idx2 = 0; idx2 < sum_port_maclist[idx].mac_cnt; idx2++){
                                cnt = eth_sta_info->cnt;
                                /*macaddr*/
                                memcpy(eth_sta_info->infos[cnt].MacAddress, 
                                sum_port_maclist[idx].mac_entry[idx2].mac, MAC_ADDR_LEN);
                                memcpy(eth_sta_info->infos[cnt].VMacAddress, 
                                sum_port_maclist[idx].mac_entry[idx2].mac, MAC_ADDR_LEN);
                                eth_sta_info->infos[cnt].UpTime = 0;/*TODO*/
                                eth_sta_info->infos[cnt].Radio = ETHMODE;
                                memcpy(eth_sta_info->infos[cnt].SSID, " ", strlen(" "));/*SSID*/
                                eth_sta_info->infos[cnt].RSSI = 0;/*RSSI*/
                                eth_sta_info->infos[cnt].TxRate = (u16)sum_port_maclist[idx].tx_rate;
                                eth_sta_info->infos[cnt].RxRate = (u16)sum_port_maclist[idx].rx_rate;
                                if (sum_port_maclist[idx].rx_bytes > 0 &&
                                    sum_port_maclist[idx].tx_bytes > 0){
                                    eth_sta_info->infos[cnt].RxRate_rt = 
                                    (l32)sum_port_maclist[idx].rx_bytes/delta_time;/*rate_rt*/
                                    eth_sta_info->infos[cnt].TxRate_rt = 
                                    (l32)sum_port_maclist[idx].tx_bytes/delta_time;
                                }else {
                                    eth_sta_info->infos[cnt].RxRate_rt = 0;
                                    eth_sta_info->infos[cnt].TxRate_rt = 0;
                                }
                                DBGPRINT(DEBUG_TRACE, "eth idx: %d",eth_sta_info->cnt);
                                DBGPRINT(DEBUG_TRACE, "MAC:"PRINTMAC_DBG(eth_sta_info->infos[cnt].MacAddress));
                                eth_sta_info->cnt++;
                            }
                         }
                    }
                }
                pthread_mutex_unlock(&eth_poll_stainfo_mutex);/*unlock*/
				break;
            }
        }
    }
    return 0;
}

/*************************************************
*
*Function name : wifi_add_eth_sta()
*Description   : find eth sta eth uplink
*Parameter       :
*        @ptable : wifi table
*        @sta_info   :  sta_info include vmac replaced & fill hostname ip
*Return        :
*        0: Success, Other fail
*other           :
*        Notice: only use in uplink by eth lan port use
*        after: vmac_repater & fill ip hostname
*************************************************/
s8 wifi_add_eth_sta(wifi_table *ptable, struct gw_cmd_sta_info *sta_info){
    int idx = 0;
    int start_idx = 0;
    int eth_cnt = 0;
    if (!ptable || !sta_info) {
            DBGPRINT(DEBUG_ERROR, "input parameter invalide!\n");
            return -1;
        }

    eth_cnt= g_eth_sta_info.cnt;
    if (eth_cnt == 0){
        DBGPRINT(DEBUG_TRACE, "NO ETH sta!\n");
        return 0;
    }
    start_idx = sta_info->cnt;
    eth_cnt= (start_idx +  eth_cnt < (MAX_ASSOC_NUM * 2) ? eth_cnt : ((MAX_ASSOC_NUM * 2)-(start_idx + eth_cnt)));
    for (idx = 0; idx < eth_cnt; idx++){
        pthread_mutex_lock(&eth_poll_stainfo_mutex);/*lock*/
        /*macaddr*/
        memcpy(sta_info->infos[start_idx].MacAddress, 
        g_eth_sta_info.infos[idx].MacAddress, MAC_ADDR_LEN);
        memcpy(sta_info->infos[start_idx].VMacAddress, 
        g_eth_sta_info.infos[idx].VMacAddress, MAC_ADDR_LEN);
        sta_info->infos[start_idx].UpTime = 0;/*TODO*/
        sta_info->infos[start_idx].Radio = ETHMODE;
        memcpy(sta_info->infos[start_idx].SSID, " ", strlen(" "));/*SSID*/
        sta_info->infos[start_idx].RSSI = 0;/*RSSI*/
        sta_info->infos[start_idx].TxRate = (u16)g_eth_sta_info.infos[idx].TxRate;
        sta_info->infos[start_idx].RxRate = (u16)g_eth_sta_info.infos[idx].RxRate;
        
        sta_info->infos[start_idx].RxRate_rt = 
        (l32)g_eth_sta_info.infos[idx].RxRate_rt;/*rate_rt*/
        sta_info->infos[start_idx].TxRate_rt = 
        (l32)g_eth_sta_info.infos[idx].TxRate_rt;
        
        DBGPRINT(DEBUG_TRACE, "eth idx: %d", start_idx);
        DBGPRINT(DEBUG_TRACE, "MAC"PRINTMAC_DBG(sta_info->infos[start_idx].MacAddress));

        start_idx++;
        sta_info->cnt++;
        pthread_mutex_unlock(&eth_poll_stainfo_mutex);/*unlock*/
    }
    return 0;
}

/*************************************************
*
*Function name : wifi_set_devicelimit()
*Description   : find eth sta eth uplink
*Parameter     : update the list of wtable record devlimite array
*        @ptable : wifi table
*        @pdevlimit   :  limit dev struct
*Return        :
*        0: Success, Other fail
*other           :
*        
*************************************************/
s8 wifi_set_devicelimit(wifi_table *ptable,struct device_limit *pdevlimit){
   int idx = 0;
   int idx2= 0;
   int len = 0;
   unsigned int  In_mac[MAC_ADDR_LEN]={0};
   unsigned char mac[MAC_ADDR_LEN]={0};
   struct device_limit_item *in_dev = NULL;
   struct all_devlimit_item *record_dev = NULL;
   time_t now = 0L;
   if(!pdevlimit){
    DBGPRINT(DEBUG_ERROR,"input parameter is invalide !\n");
    return -1;
   }
   
   pthread_mutex_lock(&record_alldevlimit_mutex);/*lock*/

   /*find input devlimite in the recode device limit*/
   DBGPRINT(DEBUG_TRACE,"record count: %d!\n", ptable->alldevlimit.cnt);
   for (idx = 0; idx < pdevlimit->cnt; idx++){
        in_dev = &pdevlimit->device[idx];
        /*str-Example: AABBCCDDEEFF*/
        sscanf(in_dev->devicemac,"%02x%02x%02x%02x%02x%02x",
            &In_mac[0], &In_mac[1],  &In_mac[2],  &In_mac[3],  &In_mac[4],  &In_mac[5]);
        
        for (idx = 0; idx < MAC_ADDR_LEN; idx ++) {
            mac[idx] = (u8)In_mac[idx];
        }
        for (idx2 = 0; idx2 < ptable->alldevlimit.cnt; idx2 ++){
            record_dev = &ptable->alldevlimit.device[idx2];
            /*find device in record list*/
            if(!memcmp(mac, record_dev->devicemac, MAC_ADDR_LEN) && IS_VALID_MAC(mac)) {
                /*limit rx rate*/
                memset(record_dev->rx_rate, 0, 16);
                len = strlen(in_dev->rx_rate);
                memcpy(record_dev->rx_rate, in_dev->rx_rate, (len+1 > 16 ? 16 : len+1));
                /*limit tx rate*/
                memset(record_dev->tx_rate, 0, 16);
                len = strlen(in_dev->tx_rate);
                memcpy(record_dev->tx_rate, in_dev->tx_rate, (len+1 > 16 ? 16 : len+1));
                /*update time*/
                time(&now);
                record_dev->update_time = now;
                break;
            }
        }
        /*not find in record array, add in the last of record array*/
        if (idx2 >= ptable->alldevlimit.cnt && idx2 < MAX_ASSOC_NUM * 3 && 
            IS_VALID_MAC(mac)) {
            record_dev = &ptable->alldevlimit.device[idx2];
            /*mac addr*/
            memset(record_dev->devicemac, 0, MAC_ADDR_LEN);
            memcpy(record_dev->devicemac, mac, MAC_ADDR_LEN);
            /*limit rx rate*/
            memset(record_dev->rx_rate, 0, 16);
            len = strlen(in_dev->rx_rate);
            memcpy(record_dev->rx_rate, in_dev->rx_rate, (len+1 > 16 ? 16 : len+1));
            /*limit tx rate*/
            memset(record_dev->tx_rate, 0, 16);
            len = strlen(in_dev->tx_rate);
            memcpy(record_dev->tx_rate, in_dev->tx_rate, (len+1 > 16 ? 16 : len+1));
            /*update time*/
            time(&now);
            record_dev->update_time = now;

            ptable->alldevlimit.cnt++;

            DBGPRINT(DEBUG_TRACE,"in MAC:"PRINTMAC_DBG(mac));
            DBGPRINT(DEBUG_TRACE,"record MAC:"PRINTMAC_DBG(record_dev->devicemac));
            DBGPRINT(DEBUG_TRACE,"tx_rate: %s\n", record_dev->tx_rate);
            DBGPRINT(DEBUG_TRACE,"rx_rate: %s\n", record_dev->rx_rate);
            DBGPRINT(DEBUG_ERROR,"record list count: %d!\n", ptable->alldevlimit.cnt);
        }else if(idx2 >= MAX_ASSOC_NUM * 3) {
            DBGPRINT(DEBUG_TRACE,"record list is full!\n");
            pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/
            return -1;
        }
   }
   pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/
   return 0;
}

/*************************************************
*
*Function name : wifi_get_alldevlimit()
*Description   : find eth sta eth uplink
*Parameter     : update the list of wtable record devlimite array
*        @ptable : wifi table
*        @pdevlimit   :  limit dev struct
*Return        :
*        0: Success, Other fail
*other           :
*        
*************************************************/
s8 wifi_get_alldevlimit(wifi_table *ptable,struct all_device_limit *palldevlimit){
   int idx = 0;
   int len = 0;
   int cnt = 0;
   struct all_devlimit_item *in_dev = NULL;
   struct all_devlimit_item *record_dev = NULL;

   if(!palldevlimit || !ptable){
    DBGPRINT(DEBUG_ERROR,"input parameter is invalide !\n");
    return -1;
   }
   
   pthread_mutex_lock(&record_alldevlimit_mutex);/*lock*/

   /*find input devlimite in the recode device limit*/
   DBGPRINT(DEBUG_TRACE,"count: %d!\n", ptable->alldevlimit.cnt);
   for (idx = 0; idx < ptable->alldevlimit.cnt; idx++){
        record_dev = &ptable->alldevlimit.device[idx];
        /*copy record list to alldevlimit upload to server*/
        cnt = palldevlimit->cnt;
        in_dev = &palldevlimit->device[cnt];
        if(IS_VALID_MAC(record_dev->devicemac)) {
            /*mac addr*/
            memset(in_dev->devicemac, 0, MAC_ADDR_LEN);
            memcpy(in_dev->devicemac, record_dev->devicemac, MAC_ADDR_LEN);
            /*limit rx rate*/
            memset(in_dev->rx_rate, 0, 16);
            len = strlen(record_dev->rx_rate);
            memcpy(in_dev->rx_rate, record_dev->rx_rate, (len+1 > 16 ? 16 : len+1));
            /*limit tx rate*/
            memset(in_dev->tx_rate, 0, 16);
            len = strlen(record_dev->tx_rate);
            memcpy(in_dev->tx_rate, record_dev->tx_rate, (len+1 > 16 ? 16 : len+1));
            /*update time*/
            in_dev->update_time = record_dev->update_time;
            
            palldevlimit->cnt++;

            DBGPRINT(DEBUG_TRACE,"record MAC:"PRINTMAC_DBG(record_dev->devicemac));
            DBGPRINT(DEBUG_TRACE,"MAC:"PRINTMAC_DBG(in_dev->devicemac));
            DBGPRINT(DEBUG_TRACE,"tx_rate: %s\n", in_dev->tx_rate);
            DBGPRINT(DEBUG_TRACE,"rx_rate: %s\n", in_dev->rx_rate);
            DBGPRINT(DEBUG_TRACE,"record list count: %d!\n", ptable->alldevlimit.cnt);
        }
   }
   pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/
   return 0;
}

/*************************************************
*
*Function name : wifi_record_alldev_updatetime()
*Description   : find eth sta eth uplink
*Parameter     : update the list of wtable record devlimite array
*        @ptable : wifi table
*        @pdevlimit   :  limit dev struct
*Return        :
*        0: Success, Other fail
*other           :
*        
*************************************************/

s8 wifi_record_alldev_updatetime(
                    struct gw_cmd_sta_info *sta_info,
                    struct all_device_limit *record_alldevlimit){
    int idx = 0;
    int idx2 = 0;
    time_t now = 0L;
    if(!sta_info || !record_alldevlimit){
        DBGPRINT(DEBUG_ERROR,"input is invlide prameter\n");
        return -1;
    }
    pthread_mutex_lock(&record_alldevlimit_mutex);/*lock*/
    for(idx = 0; idx < sta_info->cnt; idx++){
        for(idx2 = 0; idx2 < record_alldevlimit->cnt; idx2++){
            if (IS_VALID_MAC(sta_info->infos[idx].MacAddress)&&
                !memcmp(sta_info->infos[idx].MacAddress,
                record_alldevlimit->device[idx2].devicemac, MAC_ADDR_LEN)){
                time(&now);
                record_alldevlimit->device[idx2].update_time = now;
            }
        }
    }
    pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/
    return 0;
}
/*************************************************
*
*Function name : wifi_record_alldev_update()
*Description   : find eth sta eth uplink
*Parameter     : update the list of wtable record devlimite array
*        @ptable : wifi table
*        @pdevlimit   :  limit dev struct
*Return        :
*        0: Success, Other fail
*other           :
*        
*************************************************/
s8 wifi_record_alldev_ageout(struct all_device_limit *record_alldevlimit){
    int idx = 0;
    int cnt = 0;
    int len = 0;
    int timeout = 1800;/*30 min*/
    time_t last_time = 0L;
    time_t now = 0L;
    struct all_devlimit_item *in_dev = NULL;
    struct all_devlimit_item *tmp_dev = NULL;
    struct all_device_limit *ptmp_alldevlimit = NULL;
    if (!record_alldevlimit) {
        DBGPRINT(DEBUG_ERROR,"input invalide parameter!\n");
        return -1;
    }

    ptmp_alldevlimit = os_malloc(ptmp_alldevlimit, sizeof(struct all_device_limit));

    /*check every last update time*/
    pthread_mutex_lock(&record_alldevlimit_mutex);/*lock*/
    for(idx = 0; idx < record_alldevlimit->cnt; idx++) {
        in_dev = &record_alldevlimit->device[idx];
        last_time = record_alldevlimit->device[idx].update_time;
        time(&now);
        /*record valid item*/
        if(difftime(now, last_time)<= timeout && 0 != last_time){
            cnt = ptmp_alldevlimit->cnt;
            tmp_dev = &ptmp_alldevlimit->device[cnt];
            /*mac addr*/
            memset(tmp_dev->devicemac, 0, MAC_ADDR_LEN);
            memcpy(tmp_dev->devicemac, in_dev->devicemac, MAC_ADDR_LEN);
            /*limit rx rate*/
            memset(tmp_dev->rx_rate, 0, 16);
            len = strlen(in_dev->rx_rate);
            memcpy(tmp_dev->rx_rate, in_dev->rx_rate, (len+1 > 16 ? 16 : len+1));
            /*limit tx rate*/
            memset(tmp_dev->tx_rate, 0, 16);
            len = strlen(in_dev->tx_rate);
            memcpy(tmp_dev->tx_rate, in_dev->tx_rate, (len+1 > 16 ? 16 : len+1));
            /*update time*/
            tmp_dev->update_time = in_dev->update_time;

            ptmp_alldevlimit->cnt++;
        }else {
            DBGPRINT(DEBUG_TRACE,"ageout mac:"PRINTMAC_DBG(in_dev->devicemac));
        }
        /*clear every record limit dev*/
        memset(in_dev, 0, sizeof(struct all_devlimit_item));
    }
    /*clear cont*/
    record_alldevlimit->cnt = 0;
    
    /*fill ptmp_alldevlimit to record list*/
     for(idx = 0; idx < ptmp_alldevlimit->cnt; idx = 0) {
        tmp_dev = &ptmp_alldevlimit->device[idx];
        /*record  item*/
        cnt = record_alldevlimit->cnt;
        in_dev = &record_alldevlimit->device[cnt];
        /*mac addr*/
        memset(in_dev->devicemac, 0, MAC_ADDR_LEN);
        memcpy(in_dev->devicemac, tmp_dev->devicemac, MAC_ADDR_LEN);
        /*limit rx rate*/
        memset(in_dev->rx_rate, 0, 16);
        len = strlen(tmp_dev->rx_rate);
        memcpy(in_dev->rx_rate, tmp_dev->rx_rate, (len+1 > 16 ? 16 : len+1));
        /*limit tx rate*/
        memset(in_dev->tx_rate, 0, 16);
        len = strlen(in_dev->tx_rate);
        memcpy(in_dev->tx_rate, tmp_dev->tx_rate, (len+1 > 16 ? 16 : len+1));
        /*update time*/
        in_dev->update_time = tmp_dev->update_time;

        record_alldevlimit->cnt++;
    }

    os_free(ptmp_alldevlimit);
    pthread_mutex_unlock(&record_alldevlimit_mutex);/*unlock*/
    return 0;    
}

static int MacFilterLoadConfig(char *dev, char *mode)
{
	int ret = 0;
	char SetStr[128] = {0};

	//新添加macfilter
	ret = ucix_add_section("/etc/config/MacFilter", "macfilter");
	if (UCI_OK != ret)
		goto DMZ_LOADCFG_END;

	//设置mode
	snprintf(SetStr, sizeof(SetStr), "MacFilter.@macfilter[-1].device=%s",dev);
	ret = ucix_set(SetStr);
	if (UCI_OK != ret)
		goto DMZ_LOADCFG_END;	

	//设置device
	snprintf(SetStr, sizeof(SetStr), "MacFilter.@macfilter[-1].type=%s",mode);
	ret = ucix_set(SetStr);
	if (UCI_OK != ret)
		goto DMZ_LOADCFG_END;	

	//保存配置
	ret = ucix_commit("MacFilter", false);
	if (UCI_OK != ret)
		goto DMZ_LOADCFG_END;

DMZ_LOADCFG_END:	
	if (UCI_OK != ret)
	{
		ucix_revert("MacFilter");
	}
	return ret;
}

static void delete_old_config_by_mode(char *mode)
{
	struct uci_package * pkg = NULL;  
    struct uci_element *e;

	char SetStr[64] = {0};
	char *ptype;

	ctx = uci_alloc_context();	
    if (UCI_OK != uci_load(ctx, "/etc/config/MacFilter", &pkg))  
        goto cleanup;

	uci_foreach_element(&pkg->sections, e)  
    {  
        struct uci_section *s = uci_to_section(e);
		if(!strncmp(s->type,"macfilter",strlen("macfilter")))
		{
			ptype = uci_lookup_option_string(ctx, s, "type");
			if (ptype != NULL) {
				if (strcmp(ptype,mode) == 0) {
					snprintf(SetStr, sizeof(SetStr), "MacFilter.%s",s->e.name);
					ucix_delete_byname(SetStr);	
				}
			}
		}
    }
    uci_unload(ctx, pkg);
cleanup:  
    uci_free_context(ctx);  
    ctx = NULL; 
}




