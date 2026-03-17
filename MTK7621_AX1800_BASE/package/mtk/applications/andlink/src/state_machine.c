#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <signal.h>

#include <state_machine.h>
#include <message_handle.h>
#include <constants.h>
#include <andlink.h>
#include <queue.h>
#include <data.h>
#include <device_control.h>
#include <utils.h>
#include <data.h>
#include <if6_state_machine.h>
#include <if3_state_machine.h>
#include <if5_state_machine.h>
#include <indicator.h>
#include <wifi.h>
#include "./wifi/wifi_sdk.h"
#include <utils.h>
#include "uci.h"
#include <sys/socket.h>   
#include <netinet/in.h>   
#include <arpa/inet.h>   
#include <netdb.h>

LinkQueue event_q;
if_type_t if_type;

static bool b_exit = 0;

#define SEARCH_GW_TIMEOUT 5000 //5s spec 2.5
#define SEARCH_GW_RETRY 6 //6 v2.5 sepc      // 3     //v3.1 spec
#define WAIT_CONNECTION_TIMEOUT 15*60  //15 min

static int online_retry = 3;
extern bool if5_b_exit;
LinkQueue event_q;
bool main_b_exit = 0;
andlink_context *andlink_ctx = NULL;
bool b_waiting_connection = true;
static coap_context_t *ctx = NULL;
char *website[]={"www.baidu.com","www.163.com","www.sina.com"};
char *wan_ping_ipaddr[]={"8.8.8.8","114.114.114.114"};
int wan_ping_timeout = 0;

extern wifi_table wtbl;
extern andlink_context *andlink_ctx_mh;

int get_mac_addr();
int get_ip_addr();
int cb_qlink_connected(int connect_state);

static void softap_dhcpserver_ctrl(bool enable) {
    if(andlink_ctx->is_dhcpserver_enable == enable)
        return;

    DBGPRINT(DEBUG_TRACE, "%s dhcp server\n", enable == true? "enable" : "disable");
    andlink_ctx->is_dhcpserver_enable = enable;
    if(true == enable) {
        soft_ap_dhcp_enable(andlink_ctx->wtbl->br_name);
    } else {
        disable_dhcp_server();

    }
}

static void softap_ctrl(bool enable) {
    if(andlink_ctx->is_softap_enable == enable)
        return;
    DBGPRINT(DEBUG_TRACE, "%s softap\n", enable == true? "enable" : "disable");
    andlink_ctx->is_softap_enable = enable;
    softap_steup(andlink_ctx, enable);
}


//删除字符串中的子串
static char *delstr(char *src, const char *sub)
{
    char *st = src, *s1 = NULL;
    const char *s2 = NULL;
    while (*st&& *sub)
    {
        s1 = st;
        s2 = sub;
        while (*s1 && *s2 &&!(*s1 - *s2))
        {
            s1++;
            s2++;
        }
        if (!*s2)
        {
            while (*st++=*s1++);
            st = src;  
        }
        st++;
    }
    return (src);
}

int switch_to_bridgemode()
{
	int ret = 0;
	char *pszNetworkMode = NULL;
	char szNetworkMode[32] = {0};
	char szDhcpsMode[32] = {0};
	char cmd[256] = {0};	
	char szVlanEnable[8] = {0};
	char lan_ifname[128] = {0};
	char szlan_vlan_enabled[8] = {0};
	char szInterfaces[64] = {0};
	/* 关闭wan接口*/
	ret = ucix_set_value("network.wan.enabled", "0");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;				
	}
	/*关闭br-guest接口*/
	ret = ucix_set_value("network.guest.enabled", "0");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	/*关闭internet vlan 功能*/
	#ifdef VLAN_FEATURE
	ret = ucix_set_value("network.wan.vlanid", "0");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	#endif

	ret = ucix_set_value("network.wan.ifname", "");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;							
	}	
	/* 设置lan接口的proto为dhcp */
	ret = ucix_set_value("network.lan.proto", "dhcp");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;							
	}	
	/* 设置DHCP Server模式为auto */
	ret = ucix_set_value("dhcp.@dnsmasq[0].dhcps_mode", "auto");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;							
	}
	/* 设置lan接口的ifname*/
	#ifdef VLAN_FEATURE
	//获取旧的LAN ifname
	ret = ucix_get("network.lan.ifname", lan_ifname, sizeof(lan_ifname));
	if (ret != UCI_OK) {
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	//如果之前的ifname中已经包含wan ifname,就不需要再添加
	if (strstr(lan_ifname, WAN_IF_NAME) == NULL)
		snprintf(szInterfaces, sizeof(szInterfaces),"%s %s", lan_ifname, WAN_IF_NAME);
	else
		snprintf(szInterfaces, sizeof(szInterfaces),"%s", lan_ifname);
	#else
	if(0 == strcmp(szlan_vlan_enabled, "0"))//LAN Port不划分VLAN
	{
		snprintf(szInterfaces, sizeof(szInterfaces),"%s %s", LAN_IF_NAME_NO_VLAN, WAN_IF_NAME);
	}
	else
	{
		snprintf(szInterfaces, sizeof(szInterfaces),"%s %s", LAN_IF_NAME, WAN_IF_NAME);
	}
	#endif
	ret = ucix_set_value("network.lan.ifname", szInterfaces);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}
	//获取系统之前的模式
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	//只有由路由----->桥的时候，将系统配置同步到用户的配置中
	if (0 == strcmp(szNetworkMode, "router")) {
		ret = ucix_get("dhcp.lan.ignore", szDhcpsMode, sizeof(szDhcpsMode));
		if (UCI_OK != ret)
		{
			DBGPRINT(DEBUG_ERROR, "ERROR! ucix_get_value fail!\n");
			return -1;						
		}
		ret = ucix_set_value("dhcp.lan.usr_config", szDhcpsMode);
		if (UCI_OK != ret)
		{
			DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
			return -1;							
		}
	} else if (0 == strcmp(szNetworkMode, "repeater")) {
		snprintf(cmd, sizeof(cmd), "wireless.%s.apcli_enable=0", APCLI_IF_2G); //apcli enable
		ret = ucix_set(cmd);		
		if (UCI_OK != ret)
		{
			DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
			return -1;	
		}
		snprintf(cmd, sizeof(cmd), "wireless.%s.disabled=1", APCLI_IF_2G); //apcli enable
		ret = ucix_set(cmd);		
		if (UCI_OK != ret)
		{
			DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
			return -1;	
		}

		snprintf(cmd, sizeof(cmd), "wireless.%s.apcli_enable=0", APCLI_IF_5G); //apcli enable
		ret = ucix_set(cmd);
		
		if (UCI_OK != ret)
		{
			DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
			return -1;	
		}

		snprintf(cmd, sizeof(cmd), "wireless.%s.disabled=1", APCLI_IF_5G); //apcli enable
		ret = ucix_set(cmd);		
		if (UCI_OK != ret)
		{
			DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
			return -1;	
		}

	}

	ucix_set_value("wireless.MT7915D11.macrepeateren", "1");
	ucix_set_value("wireless.MT7915D12.macrepeateren", "1");
	//桥接下开放访客网络
	snprintf(cmd, sizeof(cmd), "wireless.@wifi-iface[%d].network=lan", WLAN_GUEST_INDEX_2G);
	ret = ucix_set(cmd);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	snprintf(cmd, sizeof(cmd), "wireless.@wifi-iface[%d].network=lan", WLAN_GUEST_INDEX_5G);
	ret = ucix_set(cmd);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	//修改模式的uci值
	ret = ucix_set_value("network.globals.network_mode", "bridge");
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}	

	ret = ucix_commit("wireless", false);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	ret = ucix_commit("dhcp", false);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;	
	}
	ret = ucix_commit("network", false);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}
	//AUTH_DeleteAllSession();//切换工作模式删除所有浏览器的会话
	system("/etc/init.d/lighttpd restart");//解决andlink切换模式之后，页面显示的模式不对
	system("/etc/init.d/macfilter restart");
	system("/etc/init.d/network restart");
	system("/etc/init.d/stad restart");
	system("/etc/init.d/qos restart");
	system("rm -rf /var/andlink_doing_qlink");

#ifdef _SUPPORT_APCLONE_
	char szApcloneEable[8] = {0};
	ucix_get("apclone.apclone.enable", szApcloneEable, sizeof(szApcloneEable));
	if(0 == strcmp(szApcloneEable, "1"))
	{
		system("/etc/init.d/apclone restart");
	}
#endif
	return 0;
}

int switch_to_routermode()
{
	int ret = 0;
	char cmd[256] = {0};	
	char lan_ifname[128] = {0};
	char szlan_vlan_enabled[8] = {0};
	
	ucix_get("system.@system[0].lan_vlan_enabled", szlan_vlan_enabled, sizeof(szlan_vlan_enabled));

	char szInterfaces[64] = {0};
	
	/* 启用wan接口*/
	//DBGPRINT(DEBUG_ERROR, "<===================== switch_to_routermode 1 ===================>\n");
	ret = ucix_set_value("network.wan.enabled", "1");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}
	/*启用br-guest接口*/
	ret = ucix_set_value("network.guest.enabled", "1");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}
	/* 设置wan接口的ifname*/
	snprintf(szInterfaces, sizeof(szInterfaces),"%s", WAN_IF_NAME);
	ret = ucix_set_value("network.wan.ifname", szInterfaces);
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}

	/* 设置lan接口的proto为static */
	ret = ucix_set_value("network.lan.proto", "static");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}		

	/* 设置DHCP Server模式为manual */
	ret = ucix_set_value("dhcp.@dnsmasq[0].dhcps_mode", "manual");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}		

	/* 设置lan接口的ifname*/
#ifdef VLAN_FEATURE
	ret = ucix_get("network.lan.ifname", lan_ifname, sizeof(lan_ifname));
	if (ret != UCI_OK) {
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_get fail!\n");
		return -1;
	}

	if (strstr(lan_ifname, WAN_IF_NAME) == NULL) {
		snprintf(szInterfaces, sizeof(szInterfaces),"%s", lan_ifname);
	} else {
		//从ifname中去掉WAN接口
		snprintf(szInterfaces, sizeof(szInterfaces),"%s", delstr(lan_ifname,WAN_IF_NAME));
	}
#else
	if(0 == strcmp(szlan_vlan_enabled, "0"))//LAN Port不划分VLAN
	{
		snprintf(szInterfaces, sizeof(szInterfaces),"%s", LAN_IF_NAME_NO_VLAN);
	}
	else
	{
		snprintf(szInterfaces, sizeof(szInterfaces),"%s", LAN_IF_NAME);
	}
#endif
	ret = ucix_set_value("network.lan.ifname", szInterfaces);
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}

	enable_dhcp_server();

	//开启macrepeater
	ret = ucix_set_value("wireless.MT7915D11.macrepeateren", "1");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}
	ret = ucix_set_value("wireless.MT7915D12.macrepeateren", "1");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set_value fail!\n");
		return -1;
	}
	
	snprintf(cmd, sizeof(cmd), "wireless.@wifi-iface[%d].network=guest", WLAN_GUEST_INDEX_2G);
	ret = ucix_set(cmd);
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set fail!\n");
		return -1;
	}
	snprintf(cmd, sizeof(cmd), "wireless.@wifi-iface[%d].network=guest", WLAN_GUEST_INDEX_5G);
	ret = ucix_set(cmd);
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set fail!\n");
		return -1;
	}	

    /*router mode enable dhcpc server*/
	snprintf(cmd, sizeof(cmd), "dhcp.lan.usr_config=0");
	ret = ucix_set(cmd);
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set fail!\n");
		return -1;
	}	
	
	snprintf(cmd, sizeof(cmd), "dhcp.lan.ignore=0");
	ret = ucix_set(cmd);
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set fail!\n");
		return -1;
	}	
	
	ret = ucix_set_value("network.globals.network_mode", "router");
	if (UCI_OK != ret)
	{
        DBGPRINT(DEBUG_ERROR, "ERROR! ucix_set fail!\n");
		return -1;
	}
	ret = ucix_commit("wireless", false);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_commit fail!\n");
		return -1;
	}	
	ret = ucix_commit("dhcp", false);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_commit fail!\n");
		return -1;
	}	
	ret = ucix_commit("network", false);
	if (UCI_OK != ret)
	{
		DBGPRINT(DEBUG_ERROR, "ERROR! ucix_commit fail!\n");
		return -1;
	}
	//DBGPRINT(DEBUG_ERROR, "<===================== switch_to_routermode 2 ===================>\n");
	system("/etc/init.d/lighttpd restart");//解决andlink切换模式之后，页面显示的模式不对
	system("/etc/init.d/macfilter restart");
	system("/etc/init.d/stad restart");
	system("/etc/init.d/qos restart");
	system("/etc/init.d/network restart");
	system("/etc/init.d/dhcpmon restart");	
	return 0;
}

int ScgetValFromFile(char* pathfile,char *pszBuf,int len)
{

	char *pstr = NULL;
	FILE *fp;
	
	fp = fopen(pathfile, "r");
	if (!fp) {
		return -1;
	}
	fgets(pszBuf, len, fp);
	fclose(fp);
	
	if((pstr = strchr(pszBuf, '\n')) != NULL)
		*pstr = '\0';

	return 0;
}

int get_apcli_connect_status(char *intf_name)
{
	FILE * fp_if = NULL;
	char buf[512] = {0};
	char szCmd[256] = {0};
    int iwconfigConnectFlag = 0;
	int drvConnectFlag = 0;
	
	sprintf(szCmd, "iwconfig %s", intf_name);
	fp_if = popen(szCmd, "r");
	if(NULL != fp_if)
	{
	    if(fread(buf, 1, 256, fp_if))
		{
		    //DBG_MSG_TO_CONSOLE("buf=%s\n",buf);
		    if(strstr(buf, "RTWIFI SoftAP  ESSID:\"\"") && strstr(buf, "Access Point: Not-Associated"))
		    {
			    iwconfigConnectFlag = 0;
		    }    
			else
			{
				iwconfigConnectFlag = 1;
			}
		}
	    pclose(fp_if);
	}
	if(1 == iwconfigConnectFlag)
	{
	    char assoc_flag[256] = {0};
		if (0 == strcmp(intf_name, "apcli0"))
		{
		    system("iwpriv apcli0 show connStatus");
			ScgetValFromFile("/proc/mt7621/apcli_status_7603",assoc_flag,sizeof(assoc_flag));
			
		}
	    else if (0 == strcmp(intf_name, "apclix0"))
	    {
	        system("iwpriv apclix0 show connStatus");
			ScgetValFromFile("/proc/mt7621/apcli_status_7613",assoc_flag,sizeof(assoc_flag));
		}
		
        drvConnectFlag = atoi(assoc_flag);
	}
	else
	{
		return 0;//connect  fail
	}

	if((1 == iwconfigConnectFlag) && (1 == drvConnectFlag))
		return 1;//connect succuess
	else 
		return 0;//connect  fail

}

int do_start() {
    DBGPRINT(DEBUG_TRACE, "==> do_start \n");
	char szNetworkMode[32] = {0};
	char szNetworkconfigured[8] = {0};
	char szEasyMeshEnable[16] = {0};
	char szAndlinkAreaCode[16] = {0};
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	ucix_get("andlink.andlink.networkconfigured", szNetworkconfigured, sizeof(szNetworkconfigured));
	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));
	ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
#if 0
    //get mac address
    if(get_mac_addr() < 0)
        return -1;
#endif

//按照移动的新规范，if5/if6只会在路由模式运行，这里不再进行dhcp server的禁用
#if 0
    andlink_ctx->is_dhcpserver_enable = false;
    disable_dhcp_server(andlink_ctx);
#endif
	if((0 == strcmp(szNetworkMode, "repeater")) && (0 == strcmp(szNetworkconfigured, "0")))
	{
		andlink_ctx->linktype=WLAN;
		if(0 == strcmp(szAndlinkAreaCode, "BEJ"))
		{
			//北京移动NetOpen平台需求，中继模式下需要用无线网卡进行配置路由器，快连模式下会不停地扫描信道影响连接从而页面卡顿，不进入快连模式。
			DBGPRINT(DEBUG_TRACE, "[%s] area code do not enter into EVENT_CONNECT_QLINK\n", szAndlinkAreaCode);
			enQueue(&event_q, EVENT_WAIT_CONNECTION);
		}
		else
		{
			enQueue(&event_q, EVENT_CONNECT_QLINK);
		}
	}
	else if((0 == strcmp(szNetworkMode, "repeater")) && (0 == strcmp(szNetworkconfigured, "1")))
	{
		andlink_ctx->linktype=WLAN;	
		enQueue(&event_q, EVENT_WAIT_CONNECTION);
	}
	else if(eth_connected(andlink_ctx->platform) == true) 
	{
		DBGPRINT(DEBUG_TRACE, "==> do search gw <==\n");
		andlink_ctx->linktype=ETH;
		enQueue(&event_q, EVENT_SEARCH_GW);
	}
	else if(0 == strcmp(szEasyMeshEnable, "1"))
	{
		if(0 == get_apcli_connect_status(APCLI_IF_2G) && 0 == get_apcli_connect_status(APCLI_IF_5G))
		{
			DBGPRINT(DEBUG_TRACE, "==> do search gw, easymesh eanble, ETH linktype <==\n");
			andlink_ctx->linktype=ETH;
			enQueue(&event_q, EVENT_SEARCH_GW);
		}
		else
		{
			DBGPRINT(DEBUG_TRACE, "==> do search gw, easymesh eanble, WLAN linktype <==\n");
			andlink_ctx->linktype=WLAN;
			enQueue(&event_q, EVENT_WAIT_CONNECTION);
		}
	}
    return 0;
}

int checkConnect()
{
    struct hostent *he;
    int i = 0;
	char str[32];
	DBGPRINT(DEBUG_TRACE,"===========> Enter internet connect check......\n");
    for(i = 0; i < 3; i++)
    {
        he = gethostbyname(website[i]);
        if (he == NULL) {
            DBGPRINT(DEBUG_TRACE,"gethostbyname:%s fail\n",website[i]);
            //perror("gethostbyname:");
            usleep(500000);
            continue;
        }
        else
    	{
			DBGPRINT(DEBUG_TRACE, "IP addr %d: %s \n", i, inet_ntoa(*(struct in_addr*)he->h_addr_list[0]));
            return 0;
    	}
    }
    return -1;
}

int pingAccessible(const char * pHost)
{
	char sCmd[128] = { 0 };
	char sNeedle[64] = { 0 };
	char sLine[128] = { 0 };
	int iNeedleLen = 0;
	char cmd[128] = {0};
	FILE * fp = NULL;

	sprintf(cmd, "ping -c 1 -W 1 %s > /var/andlink_internet_access &", pHost);
	system(cmd);
	sleep(1);

	fp = fopen("/var/andlink_internet_access", "r");
	if (NULL == fp)
	{
		return 0;
	}

	snprintf(sNeedle, sizeof (sNeedle), "64 bytes from ");
	iNeedleLen = strlen(sNeedle);

	while (NULL != fgets(sLine, sizeof (sLine), fp))
	{
		if (0 == strncmp(sLine, sNeedle, iNeedleLen))
		{
			fclose(fp);
			return 1;
		}
	}

	fclose(fp);
	return 0;
}


int checkConnectbyping()
{
	int i = 0;
    int ret = 0;
	
    for(i = 0; i < sizeof(wan_ping_ipaddr)/sizeof(char *); i++)
    {
		if(1 == pingAccessible(wan_ping_ipaddr[i]))
		{
			ret = 1;//wan internet access ok
			break;
		}
    }
	
    return ret;
}

//判断是否是首次上电或重启
int checkFirstPowerOnReboot()
{
	if(0 == access("/var/andlink_for_first_reboot", F_OK))
		return 1;//是首次上电或重启
	else
		return 0;//非首次上电或重启
}

/*****************************************************************************************
针对杭研客户2020-04-20 19:52邮件中提的需求，V13版本针对某些省份默认IF5，IF6打开，IF3关闭
1、目前关闭的的省份：山东、江西、四川，桥接模式下也关闭。其他省份暂时打开
2、以产测中定义的关闭if3，如果没写则以区域码来判断
4、返回值：1表示开启if3；0表示默认IF5，IF6打开，IF3关闭
*****************************************************************************************/
int disabled_if3_flow_by_protest()
{
	char szAndlinkDefaultFlow[16] = {0};
	char szAndlinkAreaCode[16] = {0};

	ucix_get("andlink.andlink.default_flow", szAndlinkDefaultFlow, sizeof(szAndlinkDefaultFlow));
	ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));

	DBGPRINT(DEBUG_TRACE, "get default_flow = [%s], area_code = [%s] from protest or uci\n", szAndlinkDefaultFlow, szAndlinkAreaCode);
	if(0 == strcmp(szAndlinkDefaultFlow, "if5") || 0 == strcmp(szAndlinkDefaultFlow, "if6"))
	{
		DBGPRINT(DEBUG_TRACE, "disable if3, check by protest, default_flow = [%s], use if5/if6 online, close if3\n", szAndlinkDefaultFlow);
		return 0;
	}

	if(0 == strcmp(szAndlinkAreaCode, "SHD") || 0 == strcmp(szAndlinkAreaCode, "JXI") || 0 == strcmp(szAndlinkAreaCode, "SCH"))
	{
		DBGPRINT(DEBUG_TRACE, "disable if3, check by area code, area_code = [%s], use if5/if6 online, close if3\n", szAndlinkAreaCode);
		return 0;
	}

	return 1;
}

int do_search_gw() {
    int retry = SEARCH_GW_RETRY;
	char setstr[256] = {0};
    int UciRet = 0;
    DBGPRINT(DEBUG_TRACE, "%s==>\n", __FUNCTION__);
	char szNetworkMode[32] = {0};
	char szAndlinkAreaCode[16] = {0};
	char szProto[16] = {0};
	char szEasyMeshRole[16] = {0};
	char szEasyMeshEnable[16] = {0};
	char szGreenPluginOrder[16] = {0};
	ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));
	ucix_get("system.@system[0].easymeshrole", szEasyMeshRole, sizeof(szEasyMeshRole));
	ucix_get("system.@system[0].greenpluginorder", szGreenPluginOrder, sizeof(szGreenPluginOrder));
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
    
    //get mac address
    if (andlink_ctx->linktype == ETH) {
        if(get_mac_addr() < 0)
            return -1;
        DBGPRINT(DEBUG_TRACE, "Ethernt  connected, MAC: %s\n", andlink_ctx->deviceMac);
    }else if (andlink_ctx->linktype == WLAN){
        /*memery init of mac*/
        andlink_ctx->deviceMac = os_malloc(andlink_ctx->deviceMac,MAC_ADDR_LEN*2);
        #if 0
        if(get_connected_apcli_mac(&wtbl, andlink_ctx->deviceMac) != 0)
            return -1;
        #endif
        if(get_ip_addr() < 0) {
            DBGPRINT(DEBUG_WARN, "%s connected, but can't get ip, Please Check network!\n",
            andlink_ctx->linktype == WLAN ? "Ethernet" : "Wireless");
            return 0; 
        }else {
            if(get_mac_addr() < 0) {
                DBGPRINT(DEBUG_ERROR, "ERROR! get IP fail!\n");
                return -1;
            }
            if(0 == strcmp(szEasyMeshEnable, "0")) {
                //北京if6平台要求，if6在中继模式下也可以上线，需要用LAN MAC上线
                if(0 == strcmp(szAndlinkAreaCode, "BEJ")) {
                    if (get_mac_addr() < 0) {
                        DBGPRINT(DEBUG_ERROR, "ERROR! get MAC fail! for [%s] area_code\n", szAndlinkAreaCode);
                        return -1;
                    }
                } else {
                    char *omac = andlink_ctx->deviceMac;
                    if (wifi_get_reptmac(omac, andlink_ctx->deviceMac, andlink_ctx->wtbl) < 0){
                        DBGPRINT(DEBUG_ERROR, "ERROR! get deviceMac fail!\n");
                        return -1;
                    }
                }
            }
            DBGPRINT(DEBUG_TRACE, "andlink_ctx->deviceMac: (%s)\n", andlink_ctx->deviceMac);
        }
        DBGPRINT(DEBUG_TRACE, "wireless connected, MAC: %s\n", andlink_ctx->deviceMac);
    }

    //get ip address
    if(get_ip_addr() < 0) {
        /*get ip fail rewating connecting*/
        DBGPRINT(DEBUG_WARN, "%s connected, but can't get ip, Please Check network!\n",
            andlink_ctx->linktype == WLAN ? "Ethernet" : "Wireless");
        enQueue(&event_q, EVENT_WAIT_CONNECTION);
        return 0;
    }else {
#if 0
	    /*if get ip, so disable local dhcp server*/
	    softap_dhcpserver_ctrl(false);
#endif
	    /*close softap*/
	    softap_ctrl(false);
    }
	
    if(andlink_ctx->localIPAddr != NULL) {
        andlink_ctx->ctx->filter_ip1 = iptonumber(andlink_ctx->localIPAddr);
    }

	//按V13版本客户需求，某些省份关闭if3，默认走if5和if6
	if(0 == disabled_if3_flow_by_protest())
	{
		system("rm -rf /var/andlink_for_first_reboot");//删除首次上电或重启标识
		enQueue(&event_q, EVENT_START_IF6);
		enQueue(&event_q, EVENT_START_IF5);
		return 0;
	}

	if(0 == strcmp(szNetworkMode, "router"))
	{
		if(1 == checkFirstPowerOnReboot())//如果是是首次上电或重启，判断是否是江苏的区域码，非江苏的区域码路由模式直接if6上线。江苏的区域码往下走查找网关search_gw()的逻辑
		{
			if(0 != strcmp(szAndlinkAreaCode, "JSU"))
			{
				system("rm -rf /var/andlink_for_first_reboot");//删除首次上电或重启标识
				enQueue(&event_q, EVENT_START_IF6);
				enQueue(&event_q, EVENT_START_IF5);
				return 0;
			}
		}
		else//非首次上电或重启直接if6上线
		{
			system("rm -rf /var/andlink_for_first_reboot");//删除首次上电或重启标识
			enQueue(&event_q, EVENT_START_IF6);
			enQueue(&event_q, EVENT_START_IF5);
			return 0;
		}
	}

    if(andlink_ctx->gwip.s != NULL) {
        free(andlink_ctx->gwip.s);
        andlink_ctx->gwip.s = NULL;
        andlink_ctx->gwip.length = 0;
    }

    while(retry > 0 && (andlink_ctx->gwip.length == 0 || andlink_ctx->gwip.s == NULL)) {
        search_gw(andlink_ctx->ctx, SEARCH_GW_TIMEOUT);
        DBGPRINT(DEBUG_TRACE, "in search gw loop, retry = %d\n",retry);
        retry --;
        usleep(150*1000);
    }
	DBGPRINT(DEBUG_TRACE, "End retry, retry = %d\n",retry);
    /*IF3*/
    if (andlink_ctx->gwip.length > 0 && andlink_ctx->gwip.s != NULL) {
        DBGPRINT(DEBUG_TRACE, "search_gw success\n");

	if(0 == strcmp(szAndlinkAreaCode, "JSU"))//满足江苏移动测试规范（7.2 IF6接口切换到IF3接口），但路由模式不支持if3，因此DCHP方式下切换回桥接模式走if3
	{
		if(1 == checkFirstPowerOnReboot())
		{
			//search_gw success, if it is router mode and dhcp wan type, switch to bridge mode
			ucix_get("network.wan.proto", szProto, sizeof(szProto));
			if(0 == strcmp(szNetworkMode, "router") && 0 == strcmp(szProto, "dhcp"))
			{
				if(0 != strcmp(szGreenPluginOrder, "1"))//判断是否是绿色插件版本且已经订购了绿色插件，已订购时andlink不切模式
				{
					DBGPRINT(DEBUG_TRACE, "greenpluginorder is [%s], router switch to bridge mode, due to search gw success, enter EVENT_START_IF3\n", szGreenPluginOrder);
					system("rm -rf /var/andlink_for_first_reboot");//查找网关后，删除首次上电或重启标识
					UciRet = switch_to_bridgemode();
					if(0 != UciRet)
					{
						DBGPRINT(DEBUG_ERROR, "ERROR! switch_to_bridgemode fail!\n");
						return -1;
					}
				}
				else
				{
					DBGPRINT(DEBUG_TRACE, "greenpluginorder is [%s], not switch switch to bridge mode, even search gw success\n", szGreenPluginOrder);
				}
			}
		}
		else
		{
			DBGPRINT(DEBUG_TRACE, "==>not the first time power on or reboot, not switch work mode do nothing !!!\n");
		}
    }
        enQueue(&event_q, EVENT_START_IF3);
        enQueue(&event_q, EVENT_START_IF5);
     } else {
     DBGPRINT(DEBUG_WARN, "search_gw fail\n");
#if 1
     //Andlink 集团规范3.1要求查找不到网关时候切换到路由模式     
	 //如果是repeater模式,证明用户是希望无线上行的，这时候即使查找不到网关，也不应该切换到路由模式
	//EasyMesh开启且只有Contoller才切换为路由模式
	if (0 == strcmp(szNetworkMode, "bridge") && (0 == strcmp(szEasyMeshRole, "1") || 0 == strcmp(szEasyMeshEnable, "0")))
	{
		if(1 != checkConnectbyping())
		{
			//查找网关失败后，连接不了互连网，是首次上电或重启才切换为路由模式
			if(1 == checkFirstPowerOnReboot())
			{
				if(0 != strcmp(szGreenPluginOrder, "1"))//判断是否是绿色插件版本且已经订购了绿色插件，已订购时andlink不切模式
				{
					DBGPRINT(DEBUG_TRACE, "==>greenpluginorder is [%s], bridge switch to router mode, due to search gw fail and Internet access fail !!!!\n", szGreenPluginOrder);
					system("rm -rf /var/andlink_for_first_reboot");//查找网关后，删除首次上电或重启标识
					UciRet = switch_to_routermode();
					if(0 != UciRet)
					{
						DBGPRINT(DEBUG_ERROR, "ERROR! switch_to_routermode fail!\n");
						return -1;
					}
				}
				else
				{
					DBGPRINT(DEBUG_TRACE, "==>greenpluginorder is [%s], not switch to router mode, even search gw fail and Internet access fail !!!!\n", szGreenPluginOrder);
				}
			}
			else
			{
				DBGPRINT(DEBUG_TRACE, "==>not the first time power on or reboot, not switch work mode do nothing !!!\n");
			}
		}
		//切换路由模式成功，走if5和if6;如果本来就是路由模式，走if5和if6
		enQueue(&event_q, EVENT_START_IF6);
		enQueue(&event_q, EVENT_START_IF5);
		system("rm -rf /var/andlink_for_first_reboot");//查找网关后，删除首次上电或重启标识
		return 0;
	}
#endif
		DBGPRINT(DEBUG_WARN, "search_gw fail\n");
		enQueue(&event_q, EVENT_GET_IP);
	}
	system("rm -rf /var/andlink_for_first_reboot");//查找网关后，删除首次上电或重启标识
	return 0;
}

//get ip address from DHCP server
int do_get_ip() {

    char ip_dhcp[32] = { 0 };

    DBGPRINT(DEBUG_TRACE, "%s==>\n", __FUNCTION__);

    if ( 0 != Eth_Get_Ip(andlink_ctx->wtbl->br_name, ip_dhcp)){
        DBGPRINT(DEBUG_TRACE, "WARN! Can't get IP, Please check your network, DHCPSERVER IS ENABLE?\n");
    }
	
    DBGPRINT(DEBUG_TRACE, "%s==ip_dhcp=%s>\n", __FUNCTION__,ip_dhcp);
    
    if (strlen(ip_dhcp) > 0) {
        //get ip success 
        enQueue(&event_q, EVENT_START_IF6);
        enQueue(&event_q, EVENT_START_IF5);
    }else {
        /*fail need rewaite connecting*/
        enQueue(&event_q, EVENT_WAIT_CONNECTION);
    }

    return 0;
}


int do_wait_connection() {
    bool b_connected = false;
    u8 link_t = -1;
    time_t now, start;

    DBGPRINT(DEBUG_TRACE, "%s==>\n", __FUNCTION__);
#if 0
    /*enable dhcp*/
    softap_dhcpserver_ctrl(true);

    /*enabale softap*/
    softap_ctrl(true);
#endif
    start = get_timestamp();
    do {

        //check apcli connect status 
        if (wireless_assoc_status(&wtbl) == SUCCESS) {
            b_connected = true;
            andlink_ctx->linktype = WLAN;
            break;
        }
 
        //check eth connect status
        if(eth_link_reg_status(andlink_ctx->platform, &link_t) != FAILURE && link_t == 1) {
            b_connected = true;
            andlink_ctx->linktype = ETH;
            break;
        }


        sleep(1);
        now = get_timestamp();
    }while (!b_connected && (now - start < WAIT_CONNECTION_TIMEOUT) && b_waiting_connection);
    /*
    *NOTICE: if b_waiting_connection is false, it means the qlink start or app 
    *          search softap
    *        is_app_in is a flag: this means the app sent net_config infos to
    *           if5 start, it will close the softap after registered.
    */
    if(!b_waiting_connection && andlink_ctx->is_app_in == false) {
        DBGPRINT(DEBUG_TRACE, "exit while loop forcely\n");
#if 0
        /*disable softap & disable dhcp*/
        /*disable softap*/
        softap_ctrl(false);

        /*disable dhcp*/
        softap_dhcpserver_ctrl(false);
#endif
	}

    if (b_connected) {
        enQueue(&event_q, EVENT_SEARCH_GW);
    } else if(now - start >= WAIT_CONNECTION_TIMEOUT && !b_connected){
        DBGPRINT(DEBUG_WARN, "%s::waite for connecting timeout!\n", __FUNCTION__);
    }

    return 0;
}

int stop_heartbeat_timer();

int do_unbind() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
	
#ifdef TW_SET_UCICFG
		uci_clear_andlink();
#else
		//clear nvram
		nvram_clear_section();
#endif


    //stop heart beat timer
    stop_heartbeat_timer();

    return 0;
}

int do_cycle_heartbeat(int starttime, int interval);

int do_heartbeat() {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    do_cycle_heartbeat(1, andlink_ctx->heart_beat_interval);

    return 0;
}

int do_if6_start() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if6_state_machine_init(andlink_ctx);

    //main_b_exit = true;
    
    return 0;
}

int do_upgrade_fw() {
    char cmd[1024] = { 0 };
    device_inform_reuest_data_value data;
    device_inform_response_value *out = NULL;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

/*移动测试不严格要求上报2002，并且未实现升级文件下载进度获取，这里先不上报*/
#if 0
    //send event 2002
    data.respCode = 2002;
    data.respCont = "11";
    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
#endif
    //download image
    sprintf(cmd, "/usr/sbin/andlink_fw_download.sh %s %s", andlink_ctx->fileMode, andlink_ctx->fileUrl);
    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
    system(cmd);

	if(check_upload_file() == -1)
	{
		//send event 9999, 
	    data.respCode = 9999;
	    data.respCont = "Unknow Error";
	    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
	}
	else
	{
	    //send event 2000
	    data.respCode = 2000;
	    data.respCont = "File Transfer Complete";
	    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);

	    //write image file to upgrade section
	    memset(cmd, 0, 1024);
	    sprintf(cmd, "/usr/sbin/andlink_fw_upgrade.sh %s", andlink_ctx->fileType);
	    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
	    system(cmd);
		
		//send event 2001
	    data.respCode = 2001;
	    data.respCont = "File Upgrade Success";
	    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);

	}
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

int do_upgrade_fw_new() {
    char cmd[1024] = { 0 };
    device_inform_reuest_data_value data;
    device_inform_response_value *out = NULL;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

/*移动测试不严格要求上报2002，并且未实现升级文件下载进度获取，这里先不上报*/
#if 0
    //send event 2002
    data.respCode = 2002;
    data.respCont = "11";
    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
#endif

	//download image
	sprintf(cmd, "/usr/sbin/andlink_fw_download.sh %s %s", andlink_ctx_mh->fileMode, andlink_ctx_mh->fileUrl);
	DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
	system(cmd);

    //send event 2000
    data.respCode = 2000;
    data.respCont = "File Transfer Complete";
    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
	
	if(check_upload_file() == -1)
	{
		//send event 1001, 
		data.respCode = 1001;
		data.respCont = "Invalid argument";
		device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
		return -1;
	}
	else
	{
		//write image file to upgrade section
	    memset(cmd, 0, 1024);
	    sprintf(cmd, "/usr/sbin/andlink_fw_upgrade.sh %s", andlink_ctx->fileType);
	    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
	    system(cmd);
		
		//send event 2001
	    data.respCode = 2001;
	    data.respCont = "File Upgrade Success";
	    device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
	}

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}


void *state_thread_fun() {
    EVENT event;
    
    while (!main_b_exit) {
        event = deQueue(&event_q);
        
        if (event == -1) {
            usleep(200*1000);//sleep 200ms
            continue;
        }

        switch (event) {
        case EVENT_START:
            do_start();
            break;

        case EVENT_SEARCH_GW:
            do_search_gw();
            break;

        case EVENT_GET_IP:
            do_get_ip();
            break;

        case EVENT_WAIT_CONNECTION:
            do_wait_connection();
            break;

        case EVENT_START_IF6:
            do_if6_start();
            break;

        case EVENT_START_IF3:
            do_if3_start();
            break;

        case EVENT_START_IF5:
            do_if5_start();
            break;

        case EVENT_ENABLE_SOFTAP:
            do_enable_softap();
            break;

        case EVENT_CONNECT_QLINK:
            //exit waiting connection
            b_waiting_connection = false;

            //disable softAP
            softap_ctrl(false);
            
            do_connect_qlink();
            break;

        case EVENT_NETWORK_CONFIG:
            do_get_config();
            break;

        case EVENT_CONNECT_NETWORK:
            do_connect_mainssid();
            break;
			
        default:
            DBGPRINT(DEBUG_WARN, "thread_func:: error event: %d\n", event);
            break;
        }

    }

    return NULL;
}

int state_machine_init(andlink_context *al_ctx) {
    int err_sm;
    pthread_t ntid_sm;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    andlink_ctx = al_ctx;
    ctx = al_ctx->ctx;

    initQueue(&event_q);

    err_sm = pthread_create(&ntid_sm, NULL, state_thread_fun, NULL);
    if (err_sm != 0) {
        DBGPRINT(DEBUG_ERROR, "ERROR!!!create thread in state machine fail\n");
        return -1;
    }

    return 0;
}

int do_if3_start() {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    //main_b_exit = true;
    
    if3_state_machine_init(andlink_ctx);
    
    return 0;
}

int do_if5_start() {
    char ip_dhcp[32] = { 0 };
    DBGPRINT(DEBUG_TRACE, "==>\n");
    /*if5 url / userkeys infos checks*/
    if(0 != get_cgw_addr2(&andlink_ctx->cgw_gwaddress2) ||
        0 != get_userKey(&andlink_ctx->userKey)) {
        /*Don't Delete this part:
         spec beta-2019-03-15
         temporary close this part*/
        #if 0
        /*enable dhcp*/
        softap_dhcpserver_ctrl(true);

        /*enabale softap need reopen 15min softap*/
        softap_ctrl(true);
        #endif
        if ( 0 != Eth_Get_Ip(andlink_ctx->wtbl->br_name, ip_dhcp)){
            DBGPRINT(DEBUG_TRACE, "WARN! Can't get IP, Please check your network, DHCPSERVER IS ENABLE?\n");
            return 0;
        }
        andlink_ctx->is_bind = 0;
    }else {
#if 0
        /*disable dhcp*/
        softap_dhcpserver_ctrl(false);
#endif
        /*get ip*/
        if ( 0 != Eth_Get_Ip(andlink_ctx->wtbl->br_name, ip_dhcp)){
            DBGPRINT(DEBUG_TRACE, "WARN! Can't get IP, Please check your network, DHCPSERVER IS ENABLE?\n");
            return 0;
        }
        andlink_ctx->is_bind = 1;
    }
    
    if ( 0 == if5_state_machine_init(andlink_ctx)) {
        //main_b_exit = true;
    }
    return 0;
}

int do_enable_softap() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    /*waite will enbale softap && dhcp server*/
    enQueue(&event_q, EVENT_WAIT_CONNECTION);
    
    return 0;
}

int do_connect_qlink() {
    gw_cmd *pcmd;
    DBGPRINT(DEBUG_TRACE,"==>\n");
	int UciRet = 0;
	char setstr[256] = {0};
#if SIMULATOR_DEBUG
    sleep(2);
    cb_qlink_connected(1);
    return 0;
#endif	
	
	snprintf(setstr, sizeof(setstr), "andlink.andlink.doing_qlink=1"); //apcli enable
	DBGPRINT(DEBUG_TRACE,"set andlink.andlink.doing_qlink=1 ==>\n");
	UciRet = ucix_set(setstr);

	if (0 != access("/var/andlink_doing_qlink",F_OK))
	{
		system("touch /var/andlink_doing_qlink");
	}
	
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink set doing_qlink error\n");			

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

    pcmd = malloc(sizeof(gw_cmd));
    memset(pcmd, 0, sizeof(gw_cmd));

    strcpy(wtbl.apcli_conn_inf.ssid,"CMCC-QLINK");
    wtbl.apcli_conn_inf.channel=0;//auto channel selection
    wtbl.apcli_conn_inf.encrypt=OPEN;//OPEN
    wtbl.apcli_conn_inf.pconn_ifn = malloc(sizeof(iface));
    memset(wtbl.apcli_conn_inf.pconn_ifn,0,sizeof(iface));
    wtbl.apcli_conn_inf.presult= (char *)malloc(sizeof(s8)*MAX_CMD_LEN);
    memset(wtbl.apcli_conn_inf.presult,0, MAX_CMD_LEN);
    wtbl.apcli_conn_inf.Count = 0;
    wtbl.apcli_conn_inf.b_qlink = 1;
    DBGPRINT(DEBUG_TRACE,"QLINK, memove!\n");

    memcpy(&pcmd->data.link_param,&wtbl.apcli_conn_inf, sizeof(Apcli_Conn_Info));
    DBGPRINT(DEBUG_TRACE,"QLINK, memove:br-lan: %s!\n", pcmd->data.link_param.br_name);
    DBGPRINT(DEBUG_TRACE,"QLINK, memove:ssid: %s!\n", pcmd->data.link_param.ssid);
    DBGPRINT(DEBUG_TRACE,"QLINK, memove:pwd: %s!\n", pcmd->data.link_param.pwd);
    DBGPRINT(DEBUG_TRACE,"QLINK, memove:channel: %d!\n", pcmd->data.link_param.channel);

    pcmd->Action = ACTION_LINK;
    //pcmd->link_call_back = cb_qlink_connected;
    DBGPRINT(DEBUG_TRACE,"QLINK!\n");
    EnQueue(&wtbl.cmdQ, pcmd);

    return 0;
}

int cb_qlink_connected(int connect_state) {
    int retry = 3;
    
    DBGPRINT(DEBUG_TRACE, "==>connect_state = %d\n", connect_state);

#if SIMULATOR_DEBUG 
    int retry = SEARCH_GW_RETRY;

    andlink_ctx->ctx->filter_ip1 = iptonumber(LOCALIPADDRE);//192.168.1.119

    //andlink_ctx->gwip.s = (unsigned char *)SIMULATOR_IP;
    andlink_ctx->gwip.s = (unsigned char *)malloc(strlen(SIMULATOR_IP) + 1);
    memset(andlink_ctx->gwip.s, 0, strlen(SIMULATOR_IP) + 1);
    strncpy((char *)andlink_ctx->gwip.s, (char *)SIMULATOR_IP, strlen(SIMULATOR_IP));
    andlink_ctx->gwip.length = strlen((char *)(andlink_ctx->gwip.s));
    set_gwip((char *)(andlink_ctx->gwip.s), true);
    
    coap_ping(andlink_ctx->ctx, SIMULATOR_IP);

    //init to empty before search gw
    if(andlink_ctx->gwip.s != NULL && andlink_ctx->gwip.length >= 0) {
        free(andlink_ctx->gwip.s);
        andlink_ctx->gwip.s = NULL;
        andlink_ctx->gwip.length = 0;
    }
                
    notify_search_gw(SEARCH_GW_ONGOGING);
    while(retry > 0 && andlink_ctx->gwip.length == 0) {
        search_gw(ctx, 2000);
        retry --;
    }
    
    if(andlink_ctx->gwip.length == 0 || andlink_ctx->gwip.s == NULL) {
        DBGPRINT(DEBUG_ERROR, "search gate way fail, return\n");
        notify_search_gw(SEARCH_GW_FAILED);
        return -1;
    }
    notify_search_gw(SEARCH_GW_SUCCESS);

    enQueue(&event_q, EVENT_NETWORK_CONFIG);

    return 0;
#endif

    if (connect_state) {
        //connect QLINK success
        if (wtbl.apcli_conn_inf.presult != NULL && strlen(wtbl.apcli_conn_inf.presult)) {
            andlink_ctx->localIPAddr = malloc(strlen(wtbl.apcli_conn_inf.presult)+1);
            memset(andlink_ctx->localIPAddr,0,strlen(wtbl.apcli_conn_inf.presult)+1);
            strcpy(andlink_ctx->localIPAddr, wtbl.apcli_conn_inf.presult);

            //set fileter to libcoap: drop the packages send by self(broadcast packaget)
            andlink_ctx->ctx->filter_ip1 = iptonumber(andlink_ctx->localIPAddr);
        }

        //get gateway IP
        if(andlink_ctx->gwip.s != NULL) {
            free(andlink_ctx->gwip.s);
            andlink_ctx->gwip.s = NULL;
            andlink_ctx->gwip.length = 0;
        }
        while(retry > 0 && (andlink_ctx->gwip.length == 0 || andlink_ctx->gwip.s == NULL)) {
            search_gw(andlink_ctx->ctx, SEARCH_GW_TIMEOUT);
            DBGPRINT(DEBUG_TRACE, "in search gw loop, retry = %d\n",retry);
            retry --;
            usleep(150*1000);
        }

        if(andlink_ctx->gwip.length == 0 || andlink_ctx->gwip.s == NULL) {
            DBGPRINT(DEBUG_ERROR, "search gate way fail, return\n");
            notify_search_gw(SEARCH_GW_FAILED);
            return -1;
        }
        
        enQueue(&event_q, EVENT_NETWORK_CONFIG);
    }
    else {
        //enable SoftAP again after connect qlink fail
        enQueue(&event_q, EVENT_ENABLE_SOFTAP);
    }

    return 0;
}

/*connect to main ssid*/
int do_connect_mainssid() {
    gw_cmd *pcmd;
    u8 encrypt = OPEN;

    DBGPRINT(DEBUG_TRACE,"==>, linktype = %d\n", andlink_ctx->linktype);

#if SIMULATOR_DEBUG
    sleep(2);
    cb_network_connected(1);
    return 0;
#endif

    pcmd = malloc(sizeof(gw_cmd));
    memset(pcmd, 0, sizeof(gw_cmd));

    strcpy(wtbl.apcli_conn_inf.ssid,andlink_ctx_mh->SSID);
    strcpy(wtbl.apcli_conn_inf.pwd,andlink_ctx_mh->password);
    wtbl.apcli_conn_inf.channel=andlink_ctx_mh->channel;
    if(!strcmp(andlink_ctx_mh->encrpt,"OPEN"))
    {
        encrypt = OPEN;
    } else if(!strcmp(andlink_ctx_mh->encrpt,"WEP"))
    {
        encrypt = WEP;
    } else if(!strcmp(andlink_ctx_mh->encrpt,"WPAPSK"))
    {
        encrypt = WPAPSK;
    } else if(!strcmp(andlink_ctx_mh->encrpt,"WPAPSK2"))
    {
        encrypt = WPAPSK2;
    } else if(!strcmp(andlink_ctx_mh->encrpt,"MIXED-WPAPSK2"))
    {
        encrypt = MIXED_WPAPSK2;
    }else {
        DBGPRINT(DEBUG_ERROR,"NetWork, ERROR:encrypt: %s\n", andlink_ctx_mh->encrpt);
    }

    wtbl.apcli_conn_inf.encrypt = encrypt;
    wtbl.apcli_conn_inf.pconn_ifn = malloc(sizeof(iface));
    memset(wtbl.apcli_conn_inf.pconn_ifn,0,sizeof(iface));
    wtbl.apcli_conn_inf.presult= (char *)malloc(sizeof(s8)*MAX_CMD_LEN);
    memset(wtbl.apcli_conn_inf.presult,0, MAX_CMD_LEN);
    wtbl.apcli_conn_inf.Count = 0;
    wtbl.apcli_conn_inf.b_qlink = 0;
    DBGPRINT(DEBUG_TRACE,"NetWork, memove!\n");

    memcpy(&pcmd->data.link_param,&wtbl.apcli_conn_inf, sizeof(Apcli_Conn_Info));
    DBGPRINT(DEBUG_TRACE,"NetWork LINK, memove:br-lan: %s\n", pcmd->data.link_param.br_name);
    DBGPRINT(DEBUG_TRACE,"NetWork, memove:ssid: %s\n", pcmd->data.link_param.ssid);
    DBGPRINT(DEBUG_TRACE,"NetWork, memove:pwd: %s\n", pcmd->data.link_param.pwd);
    DBGPRINT(DEBUG_TRACE,"NetWork, memove:encrypt: %d\n", pcmd->data.link_param.encrypt);
    DBGPRINT(DEBUG_TRACE,"NetWork, memove:encrypt: %s\n", andlink_ctx_mh->encrpt);
    DBGPRINT(DEBUG_TRACE,"NetWork, memove:channel: %d\n", pcmd->data.link_param.channel);

    pcmd->Action = ACTION_LINK;
    DBGPRINT(DEBUG_TRACE,"Net_LINK!\n");
    EnQueue(&wtbl.cmdQ, pcmd);

    return 0;
}

int cb_network_connected(int connect_state) {

    DBGPRINT(DEBUG_TRACE, "==>connect_state = %d\n", connect_state);

#if SIMULATOR_DEBUG
    andlink_ctx->localIPAddr = LOCALIPADDRE;
    andlink_ctx->deviceMac = DEFAULT_MAC;

    andlink_ctx->ctx->filter_ip1 = iptonumber(LOCALIPADDRE);

    if (b_registered) {
        enQueue(&event_q, EVENT_PUSH_ONLINE);

    }
    else {
        enQueue(&event_q, EVENT_DEVICE_REGISTER);
    }
    return 0;
#endif

    if(connect_state == 0) {
        /*main link fail goto e*/
        enQueue(&event_q, EVENT_WAIT_CONNECTION);
        DBGPRINT(DEBUG_TRACE, "connect to main ssid fail\n");
        return -1;
    }

    /* broadcat connect network success */
    device_broadcast_success_result(andlink_ctx, andlink_ctx->deviceMac, andlink_ctx->deviceType);
    system("rm -rf /var/andlink_doing_qlink");//delete doing qlink status when broadcat success!

    if (wtbl.apcli_conn_inf.presult!=NULL && strlen(wtbl.apcli_conn_inf.presult)) {
        if(andlink_ctx->localIPAddr != NULL) {
            free(andlink_ctx->localIPAddr);
        }
        
        andlink_ctx->localIPAddr = malloc(IP_LEN);
        memset(andlink_ctx->localIPAddr,0,IP_LEN);
        strcpy(andlink_ctx->localIPAddr, wtbl.apcli_conn_inf.presult);

        /* set filter to libcoap: drop the package send by self(broadcast) */
        andlink_ctx->ctx->filter_ip1 = iptonumber(andlink_ctx->localIPAddr);
    }

    if (andlink_ctx->deviceMac == NULL) {
        andlink_ctx->deviceMac = malloc(MAC_ADDR_LEN*2+1);
        memset(andlink_ctx->deviceMac,0,MAC_ADDR_LEN*2+1);
    }
    get_connected_apcli_mac(&wtbl, andlink_ctx->deviceMac);
    DBGPRINT(DEBUG_TRACE, "andlink_ctx->deviceMac: %s\n", andlink_ctx->deviceMac);
    DBGPRINT(DEBUG_TRACE, "andlink_ctx->localIPAddr: %s\n", andlink_ctx->localIPAddr);
    
    enQueue(&event_q, EVENT_SEARCH_GW);

    return 0;
}

int do_get_config() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if(get_mac_addr() < 0) {
        DBGPRINT(DEBUG_ERROR, "get mac addr fail\n");
        return -1;
    }

    get_network_config_info(andlink_ctx->ctx, andlink_ctx->gwip, andlink_ctx->deviceMac, andlink_ctx->deviceType);

    return 0;
}

int get_mac_addr() {
    char *macaddr = NULL;

    DBGPRINT(DEBUG_TRACE, "==>\n");  

    macaddr = malloc(MAC_ADDR_LEN*2+1);
    memset(macaddr, 0, MAC_ADDR_LEN*2+1);
    iw_get_mac_of_infname(wtbl.apcli_conn_inf.br_name, macaddr);

    if(strlen(macaddr) > 0) {
        
        if (andlink_ctx->deviceMac != NULL) {
            free(andlink_ctx->deviceMac);
            andlink_ctx->deviceMac = NULL;
        }
        andlink_ctx->deviceMac = malloc(MAC_ADDR_LEN*2 + 1);
        memset(andlink_ctx->deviceMac, 0, MAC_ADDR_LEN*2 + 1);
    
        memcpy(andlink_ctx->deviceMac, strupr(macaddr), MAC_ADDR_LEN*2 + 1);

        if (macaddr){
            free(macaddr);
            macaddr = NULL;
        }
    } else {
        DBGPRINT(DEBUG_WARN, "get device mac fail\n");
        return -1;
    }

    DBGPRINT(DEBUG_TRACE, "ANDLINK device mac: %s\n",andlink_ctx->deviceMac);
    
    return 0;

}
#include "uci.h"
int get_ip_addr() {


    DBGPRINT(DEBUG_TRACE, "==[test]>\n");

#ifdef TW_SET_UCICFG
	char szNetworkMode[32] = {0};
	char szPPPoEType[64] = {0};
	char szLanIp[32] = {0};
	char szWanIp[32] = {0};
	FILE * fp;
	char szWanProto[16] = {0};		
	char setstr[512] = {0};
	//获取WAN接口协议
	if (ucix_get("network.wan.proto", szWanProto, sizeof(szWanProto)) != UCI_OK) {
		DBGPRINT(DEBUG_WARN,"%s: Get WAN Proto fail !\n", __func__);
	}
	
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
		
	if(0 == strcmp(szNetworkMode, "router"))
	{
		//获取WAN IP
		if (strcmp(szWanProto,"pppoe") == 0) {
			sprintf(setstr, "ifconfig pppoe-wan|grep 'inet addr' |awk '{print $2}'|tr -d 'addr:' |tr '\\n' '\\0'");
			fp=popen(setstr,"r");
	        if (fgets(szWanIp,sizeof(szWanIp),fp) == NULL) {
				DBGPRINT(DEBUG_WARN,"%s: Get WAN IP fail !\n", __func__);
				//RETURN_VAR_ERROR(iGetResult,GET_CONFIG_ERROR,system_status_result);	
        	}
			pclose(fp);
			
			//获取特殊拨号类型
			if(ucix_get("network.wan.pppoetype", szPPPoEType, sizeof(szPPPoEType)) != UCI_OK) {
				DBGPRINT(DEBUG_WARN,"%s: Get WAN pppoetype fail !\n", __func__);
				strcpy(szPPPoEType,"normal");
				//RETURN_VAR_ERROR(iGetResult,GET_CONFIG_ERROR,system_status_result);
			}
		} else {
			sprintf(setstr, "ifconfig eth1|grep 'inet addr' |awk '{print $2}'|tr -d 'addr:' |tr '\\n' '\\0'");
			DBGPRINT(DEBUG_WARN,"%s: setstr=%s !\n", __func__,setstr);
			fp=popen(setstr,"r");
	        if (fgets(szWanIp,sizeof(szWanIp),fp) == NULL) {
				DBGPRINT(DEBUG_WARN,"%s: Get WAN IP fail !\n", __func__);
				//RETURN_VAR_ERROR(iGetResult,GET_CONFIG_ERROR,system_status_result);	
        	}
			pclose(fp);
		}
		andlink_ctx->localIPAddr = (char *)malloc(strlen(szWanIp) + 1);
        memset(andlink_ctx->localIPAddr, 0, strlen(szWanIp)+1);
        memcpy(andlink_ctx->localIPAddr, szWanIp, strlen(szWanIp));

	}
	else
	{
		sprintf(setstr, "ifconfig br-lan|grep 'inet addr' |awk '{print $2}'|tr -d 'addr:' |tr '\\n' '\\0'");
		//获取LAN IP
		fp=popen(setstr,"r");		
		//fp=popen("ifconfig br-lan|grep 'inet addr' |awk '{print $2}'|tr -d 'addr:'","r");
        if (fgets(szLanIp,sizeof(szLanIp),fp) == NULL) {
			printf("%s: Get LAN IP fail !\n", __func__);
			//RETURN_VAR_ERROR(iGetResult,GET_CONFIG_ERROR,system_status_result);	
        }
        pclose(fp);
		andlink_ctx->localIPAddr = (char *)malloc(strlen(szLanIp) + 1);
        memset(andlink_ctx->localIPAddr, 0, strlen(szLanIp)+1);
        memcpy(andlink_ctx->localIPAddr, szLanIp, strlen(szLanIp));
	}
#else
    char ip_local[32] = { 0 };
    char ip_dhcp[32] = { 0 };

    get_local_ip(wtbl.apcli_conn_inf.br_name, ip_local);
    Eth_Get_Ip(wtbl.apcli_conn_inf.br_name, ip_dhcp);
	DBGPRINT(DEBUG_WARN, "ip_local=%s\n",ip_local);

    if(ip_dhcp != NULL && strlen(ip_dhcp) > 0) {
        DBGPRINT(DEBUG_TRACE, "get dhcp ip success: %s\n", ip_dhcp);
        andlink_ctx->localIPAddr = (char *)malloc(strlen(ip_dhcp) + 1);
        memset(andlink_ctx->localIPAddr, 0, strlen(ip_dhcp)+1);
        memcpy(andlink_ctx->localIPAddr, ip_dhcp, strlen(ip_dhcp));
    } else if(ip_local != NULL && strlen(ip_local) > 0) {
        DBGPRINT(DEBUG_TRACE, "get dhcp ip fail, set to local ip: %s\n", ip_local);
        set_local_ip(wtbl.apcli_conn_inf.br_name, ip_local);

        andlink_ctx->localIPAddr = (char *)malloc(strlen(ip_local) + 1);
        memset(andlink_ctx->localIPAddr, 0, strlen(ip_local)+1);
        memcpy(andlink_ctx->localIPAddr, ip_local, strlen(ip_local));
        return -1;
    } else if (strlen(andlink_ctx->localIPAddr) > 0) {
            //do nothing
            ;
    } else{
        DBGPRINT(DEBUG_WARN, "ERROR: get local ip address fail\n");
        return -1;
    }
#endif
    DBGPRINT(DEBUG_TRACE, "andlink_ctx->localIPAddr: %s\n", andlink_ctx->localIPAddr);
    DBGPRINT(DEBUG_TRACE, "strlen(andlink_ctx->localIPAddr): %d\n", strlen(andlink_ctx->localIPAddr));
    return 0;
}

