#include <data.h>
#include <stdlib.h>
#include <sys/file.h>

#include <utils.h>

#include "../../nvram/nvram.h"

#define ANDLINK_SECTION_NAME  "And-Link"

#define KEY_DEVICE_ID "deviceId"
#define KEY_GWTOKEN "gwToken"
#define KEY_DEVICETOKEN "deviceToken"
#define KEY_ANDLINKTOKEN "andlinkToken"
#define KEY_SSID "ssid"
#define KEY_PASSWORD "password"
#define KEY_ENCRYPT "encrypt"
#define KEY_CHANNEL "channel"
#define KEY_USERKEY "user_key"
#define KEY_GWADDRESS "gwAddress"
#define KEY_GWIP "gwip"
#define KEY_GWADDR2 "cgwaddr2"
#define KYE_GWPORT "gwport"
#define KEY_CGWIP "cloud_gwip"
#define KEY_CGWPORT "cloud_gwport"
#define KEY_CGW_GWTOKEN "cgw_gwToken"

int nvram_init() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (nvram_filecache(NVRAM_CACHE_FILE) != OK) {
        DBGPRINT(DEBUG_ERROR, "nvram filecache NG, return\n");
        return -1;
    }

    if (nvram_parse(NULL, NVRAM_CACHE_FILE) != OK) {
        DBGPRINT(DEBUG_ERROR, "nvram parse NG, return\n");
        return -1;
    }
    return 0;
}
int nvram_clear_section(){
    DBGPRINT(DEBUG_TRACE, "==>\n");
#if 0
    nvram_clear(ANDLINK_SECTION_NAME);
    if (nvram_filecache(NVRAM_CACHE_FILE) != OK) {
        DBGPRINT(DEBUG_ERROR, "nvram filecache NG, return\n");
        return -1;
    }

    if (nvram_parse(NULL, NVRAM_CACHE_FILE) != OK) {
        DBGPRINT(DEBUG_ERROR, "nvram parse NG, return\n");
        return -1;
    }

    nvram_commit(1);
#endif    DBGPRINT(DEBUG_TRACE, "==>\n");
	char SetStr[256] = {0}; 
	int UciRet = 0;
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.cloud_gwip=");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
	}		
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.cloud_gwport=");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
	}	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.cgwaddr2=");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
	}
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.userkey=");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
	}

	//Çå³ýif5ÐÅÏ¢
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.gwToken_if5=");
	UciRet = ucix_set(SetStr);
	if(UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "===andlink set gwToken_if5 error\n");
	}
    snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceId_if5=");
	UciRet = ucix_set(SetStr);
	if(UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "===andlink set deviceId_if5 error\n");
	}
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.andlinkToken_if5=");
	UciRet = ucix_set(SetStr);
	if(UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "===andlink set andlinkToken_if5 error\n");
	}

	UciRet = ucix_commit("andlink", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_commit error\n");				
		return -1;
	}
    return 0;
}

int uci_clear_andlink(){
    DBGPRINT(DEBUG_TRACE, "==>\n");
	char SetStr[256] = {0}; 
	int UciRet = 0;

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.gwToken=12345678");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceId=CMCC-30103-000000000000");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}		
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceToken=1234567887654321");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}		
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.andlinkToken=8765432112345678");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}		
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.SyncCode=0");
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}		
	UciRet = ucix_commit("andlink", false); 
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_commit error\n");				
		goto finish;
	}
	if3_isonline = 0;

    return 0;
finish:
	
	ucix_revert("andlink");
	return 0;
}


int set_data(char *key, char *value, bool commit) {
    if(key == NULL || strlen(key) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, key null, return");
        return -1;
    }

    if(value == NULL || strlen(value) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }

    DBGPRINT(DEBUG_TRACE, "==>, key: %s, value: %s\n", key, value);

    nvram_set(ANDLINK_SECTION_NAME, key, value);
    nvram_commit(1);

    return 0;
}

int get_data(char *key, char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, key);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    
    return 0;
}
#if 0
int set_deviceId(char *deviceId, bool commit) {	
    if(deviceId == NULL || strlen(deviceId) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }

    DBGPRINT(DEBUG_TRACE, "==>, deviceId: %s\n", deviceId);

#ifdef TW_SET_UCICFG
	char SetStr[256] = {0}; 
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceId=%s", deviceId);
	ucix_set(SetStr);
	ucix_commit("andlink", false);

#else
		nvram_set(ANDLINK_SECTION_NAME, KEY_DEVICE_ID, deviceId);
		nvram_commit(1);
#endif


    return 0;
}
#endif
int get_deviceId(char **out) {
#ifdef TW_SET_UCICFG
		int ret = -1;
		char szDeviceId[32] = {0};
		ret = ucix_get("andlink.andlink.deviceId", szDeviceId, sizeof(szDeviceId));
		if((0 == strcmp(szDeviceId, "CMCC-30103-000000000000")) || (0 == strlen(szDeviceId)))
		{
			return -1;
		}
		else
		{	 
			*out = (char *)malloc(strlen(szDeviceId) + 1);
			memset(*out, 0, strlen(szDeviceId)+1);
			memcpy(*out, szDeviceId, strlen(szDeviceId));
			return 0;
		}
#else
		char *ret = NULL;
	
		ret = nvram_get(ANDLINK_SECTION_NAME, KEY_DEVICE_ID);
		if(ret == NULL)
			return -1;
		*out = (char *)malloc(strlen(ret) + 1);
		memset(*out, 0, strlen(ret)+1);
		memcpy(*out, ret, strlen(ret));
	
		DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
		return 0;
#endif

}

#if 0
int set_gwToken(char *gwTK, bool commit) {
    if(gwTK == NULL || strlen(gwTK) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>,gwTK: %s\n", gwTK);
#ifdef TW_SET_UCICFG
	char SetStr[256] = {0}; 
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.gwToken=%s", gwTK);
	ucix_set(SetStr);
	ucix_commit("andlink", false);
#else
	nvram_set(ANDLINK_SECTION_NAME, KEY_GWTOKEN, gwTK);
	nvram_commit(1);
#endif
    return 0;
}
#endif
int get_gwToken(char **out) {
#ifdef TW_SET_UCICFG
		int ret = -1;
		char szgwToken[32] = {0};
		ret = ucix_get("andlink.andlink.gwToken", szgwToken, sizeof(szgwToken));
		
		if((0 == strcmp(szgwToken, "12345678")) || (0 == strlen(szgwToken)))
		{
			return -1;
		}
		else
		{
			*out = (char *)malloc(strlen(szgwToken) + 1);
			memset(*out, 0, strlen(szgwToken)+1);
			memcpy(*out, szgwToken, strlen(szgwToken)+1);
			return 0;
		}
#else
		char *ret = NULL;
	
		ret = nvram_get(ANDLINK_SECTION_NAME, KEY_GWTOKEN);
		if(ret == NULL)
			return -1;
		*out = (char *)malloc(strlen(ret) + 1);
		memset(*out, 0, strlen(ret)+1);
		memcpy(*out, ret, strlen(ret));
	
		DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
		return 0;
#endif

}
#if 0
int set_deviceToken(char *deviceTK, bool commit) {
    if(deviceTK == NULL || strlen(deviceTK) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>deviceTK: %s\n", deviceTK);
#ifdef TW_SET_UCICFG
	char SetStr[256] = {0}; 
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceToken=%s", deviceTK);
	ucix_set(SetStr);
	ucix_commit("andlink", false);
	
#else
		nvram_set(ANDLINK_SECTION_NAME, KEY_DEVICETOKEN, deviceTK);
		nvram_commit(1);
#endif

    return 0;
}
#endif
int get_deviceToken(char **out) {
#ifdef TW_SET_UCICFG
		int ret = -1;
		char szdeviceToken[32] = {0};
		ret = ucix_get("andlink.andlink.deviceToken", szdeviceToken, sizeof(szdeviceToken));
	
		if((0 == strcmp(szdeviceToken, "1234567887654321")) || (0 == strlen(szdeviceToken)))
		{
			return -1;
		}
		else
		{
			*out = (char *)malloc(strlen(szdeviceToken) + 1);
			memset(*out, 0, strlen(szdeviceToken)+1);
			memcpy(*out, szdeviceToken, strlen(szdeviceToken)+1);
			return 0;
		}
#else
		char *ret = NULL;
	
		ret = nvram_get(ANDLINK_SECTION_NAME, KEY_DEVICETOKEN);
		if(ret == NULL)
			return -1;
		*out = (char *)malloc(strlen(ret) + 1);
		memset(*out, 0, strlen(ret)+1);
		memcpy(*out, ret, strlen(ret));
	
		DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
	
		return 0;
#endif

}
#if 0
int set_andlinkToken(char *andlinkTK, bool commit) {	
    if(andlinkTK == NULL || strlen(andlinkTK) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>andlinkTK: %s\n", andlinkTK);
#ifdef TW_SET_UCICFG
		char SetStr[256] = {0}; 
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.andlinkToken=%s", andlinkTK);
		ucix_set(SetStr);
		ucix_commit("andlink", false);		
#else
		nvram_set(ANDLINK_SECTION_NAME, KEY_ANDLINKTOKEN, andlinkTK);
		nvram_commit(1);
#endif

    return 0;
}
int set_andlinkMode(char *andlinkMode, bool commit) {
    if(andlinkMode == NULL || strlen(andlinkMode) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>andlinkMode: %s\n", andlinkMode);
	char SetStr[256] = {0}; 
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.mode=%s", andlinkMode);
	ucix_set(SetStr);		
	ucix_commit("andlink", false);
    return 0;
}

int set_andlinkStatus(char *andlinkStatus, bool commit) {
    if(andlinkStatus == NULL || strlen(andlinkStatus) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>andlinkStatus: %s\n", andlinkStatus);
	char SetStr[256] = {0}; 
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.status=%s", andlinkStatus);
	ucix_set(SetStr);
	ucix_commit("andlink", false);
    return 0;
}

int set_andlinkHBtime(int andlinkHBtime, bool commit)
{
	DBGPRINT(DEBUG_TRACE, "==>set_andlinkHBtime: %d\n", andlinkHBtime);
	char SetStr[256] = {0}; 
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.heartBeatTime=%d", andlinkHBtime);
	ucix_set(SetStr);	
	ucix_commit("andlink", false);

    return 0;
}
#endif

int get_andlinkToken(char **out){
#ifdef TW_SET_UCICFG
		int ret = -1;
		char szandlinkToken[32] = {0};
		ret = ucix_get("andlink.andlink.andlinkToken", szandlinkToken, sizeof(szandlinkToken));
		if((0 == strcmp(szandlinkToken, "8765432112345678")) || (0 == strlen(szandlinkToken)))
		{
			return -1;
		}
		else
		{
			*out = (char *)malloc(strlen(szandlinkToken) + 1);
			memset(*out, 0, strlen(szandlinkToken)+1);
			memcpy(*out, szandlinkToken, strlen(szandlinkToken));
			return 0;
		}
#else
		char *ret = NULL;
	
		ret = nvram_get(ANDLINK_SECTION_NAME, KEY_ANDLINKTOKEN);
		if(ret == NULL)
			return -1;
		*out = (char *)malloc(strlen(ret) + 1);
		memset(*out, 0, strlen(ret)+1);
		memcpy(*out, ret, strlen(ret));
	
		DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
	
		return 0;
#endif

}

int set_SSID(char *ssid, bool commit){
    if(ssid == NULL || strlen(ssid) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>ssid: %s\n", ssid);
    nvram_set(ANDLINK_SECTION_NAME, KEY_SSID, ssid);
    nvram_commit(1);
    return 0;
}
int get_SSID(char **out){
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_SSID);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int set_password(char *pw, bool commit) {
    if(pw == NULL || strlen(pw) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>pw: %s\n", pw);
    nvram_set(ANDLINK_SECTION_NAME, KEY_PASSWORD, pw);
    if(commit)
        nvram_commit(1);
    return 0;
}
int get_password(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_PASSWORD);
    if(ret == NULL)
        return -1;

    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int set_encrypt(char *e, bool commit) {
    if(e == NULL || strlen(e) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>e: %s\n", e);
    nvram_set(ANDLINK_SECTION_NAME, KEY_ENCRYPT, e);
    if(commit)
        nvram_commit(1);
    return 0;
}
int get_enctypt(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_ENCRYPT);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int set_channel(int channel, bool commit) {
    char c[4] = {0, 0, 0, 0};
    DBGPRINT(DEBUG_TRACE, "==>channel: %d\n", channel);
    sprintf(c, "%d", channel);

    nvram_set(ANDLINK_SECTION_NAME, KEY_CHANNEL, c);
    if(commit)
        nvram_commit(1);
    return 0;
}
int get_channel(){
    char *ret = NULL;
    int channel = -1;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_CHANNEL);
    if(ret == NULL)
        return -1;
    if(ret != NULL && strlen(ret)>0) {
        channel = atoi(ret);
    }

    DBGPRINT(DEBUG_TRACE, "retvalue: %d\n", channel);
    return channel;
}

int set_userKey(char *uk, bool commit) {
    if (uk == NULL || strlen(uk) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>uk: %s\n", uk);
    nvram_set(ANDLINK_SECTION_NAME, KEY_USERKEY, uk);
    DBGPRINT(DEBUG_TRACE, "==>nvram_set over: %s\n", uk);
    if(commit)
        nvram_commit(1);
    return 0;
}
int get_userKey(char **out) {
#ifdef TW_SET_UCICFG
	int ret = -1;
	char szandlinkuserkey[128] = {0};
	ret = ucix_get("andlink.andlink.userkey", szandlinkuserkey, sizeof(szandlinkuserkey));
	if((szandlinkuserkey == NULL) || (0 == strlen(szandlinkuserkey)))
	{
		DBGPRINT(DEBUG_TRACE, "no user key found\n");
		return -1;
	}
	else
	{
		*out = (char *)malloc(strlen(szandlinkuserkey) + 1);
		memset(*out, 0, strlen(szandlinkuserkey)+1);
		memcpy(*out, szandlinkuserkey, strlen(szandlinkuserkey));
		DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
		return 0;
	}
#else
    char *ret = NULL;
    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_USERKEY);
    if (ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret) + 1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
#endif
}

int set_gwip(char *ip, bool commit) {
    if(ip == NULL || strlen(ip) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>ip: %s\n", ip);
    nvram_set(ANDLINK_SECTION_NAME, KEY_GWIP, ip);
    if(commit)
        nvram_commit(1);
    return 0;

}

int get_gwip(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_GWIP);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int set_gwport(char *port, bool commit) {
    if(port == NULL || strlen(port) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>port: %s\n", port);
    nvram_set(ANDLINK_SECTION_NAME, KYE_GWPORT, port);
    if(commit)
        nvram_commit(1);
    return 0;

}

int get_gwport(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KYE_GWPORT);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}


int set_cgwip(char *ip, bool commit) {
    if(ip == NULL || strlen(ip) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>cgwip: %s\n", ip);
    nvram_set(ANDLINK_SECTION_NAME, KEY_CGWIP, ip);
    if(commit)
        nvram_commit(1);
    return 0;
}

int get_cgwip(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_CGWIP);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int set_cgw_addr2(char *addr2, bool commit) {
    if(addr2 == NULL || strlen(addr2) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>addr2: %s\n", addr2);
    nvram_set(ANDLINK_SECTION_NAME, KEY_GWADDR2, addr2);
    if(commit)
        nvram_commit(1);
    return 0;
}

int get_cgw_addr2(char **out) {	
#ifdef TW_SET_UCICFG
	int ret = -1;
	char szandlinkcgwaddr2[32] = {0};
	ret = ucix_get("andlink.andlink.cgwaddr2", szandlinkcgwaddr2, sizeof(szandlinkcgwaddr2));
	if((szandlinkcgwaddr2 == NULL) || (0 == strlen(szandlinkcgwaddr2)))
	{
		DBGPRINT(DEBUG_TRACE, "no cgw addr2 found\n");
		return -1;
	}
	else
	{
		*out = (char *)malloc(strlen(szandlinkcgwaddr2) + 1);
		memset(*out, 0, strlen(szandlinkcgwaddr2)+1);
		memcpy(*out, szandlinkcgwaddr2, strlen(szandlinkcgwaddr2));
		DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
		return 0;
	}
#else
    char *ret = NULL;
    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_GWADDR2);
    if(ret == NULL)
        return -1;	
	*out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));
    return 0;
#endif
}


int set_cgwport(char *port, bool commit) {
    if(port == NULL || strlen(port) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>port: %s\n", port);
    nvram_set(ANDLINK_SECTION_NAME, KEY_CGWPORT, port);
    if(commit)
        nvram_commit(1);
    return 0;
}

int get_cgwport(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_CGWPORT);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int set_cgw_gwToken(char *gwTK, bool commit) {
    if(gwTK == NULL || strlen(gwTK) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "==>,cloudy gwToken: %s\n", gwTK);
    nvram_set(ANDLINK_SECTION_NAME, KEY_CGW_GWTOKEN, gwTK);
    if(commit)
        nvram_commit(1);
    return 0;
}
int get_cgw_gwToken(char **out) {
    char *ret = NULL;

    ret = nvram_get(ANDLINK_SECTION_NAME, KEY_CGW_GWTOKEN);
    if(ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret)+1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}

int commit_setting(){
    DBGPRINT(DEBUG_TRACE, "==>\n");
#ifdef TW_SET_UCICFG
		ucix_commit("andlink", false); 
#else
		nvram_commit(1);
#endif

    return 0;
}


bool device_registered() {
    char *out = NULL;
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if(get_cgw_addr2(&out) == 0 && 
        get_userKey(&out) == 0) {
        //if5 registered
        DBGPRINT(DEBUG_TRACE, "IF5 already registered, return true\n");
        return  true;
    }
#if 0    
    if(get_gwToken(&out) < 0 || out == NULL)
        return false;
    if(out != NULL)
    {
        free(out);
        out = NULL;
    }

    if(get_deviceId(&out) < 0 || out == NULL)
        return false;
    if(out != NULL)
    {
        free(out);
        out = NULL;
    }

    if(get_deviceToken(&out) < 0 || out == NULL)
        return false;
    if(out != NULL)
    {
        free(out);
        out = NULL;
    }

    if(get_andlinkToken(&out) < 0 || out == NULL)
        return false;
    if(out != NULL)
    {
        free(out);
        out = NULL;
    }
    DBGPRINT(DEBUG_TRACE, "return true\n");
    return true;
#endif

    DBGPRINT(DEBUG_TRACE, "IF5 is not register! goto if5 flow!\n");
    return false;
}


/*
gwToken, deviceId, deviceToken, andlinkToken
return value: 0--already registered; -1 --not registered
*/
int get_register_info(andlink_context *ctx) {
    char *result = NULL;
    DBGPRINT(DEBUG_TRACE, "==>\n");

    //get device id
    if(get_deviceId(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no deviceid stored in nvram\n");
        return -1;
    }
    if(result == NULL || strlen(result) <= 0)
        return -1;
    ctx->deviceID = (char *)malloc(strlen(result) + 1);
    memset(ctx->deviceID, 0, strlen(result) + 1);
    memcpy(ctx->deviceID, result, strlen(result));
    free(result);
    result = NULL;

    //get gateway token
    if(get_gwToken(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no gwToken stored in nvram\n");
        return -1;
    }
    if(result == NULL || strlen(result) <= 0)
        return -1;
    ctx->gwToken= (char *)malloc(strlen(result) + 1);
    memset(ctx->gwToken, 0, strlen(result) + 1);
    memcpy(ctx->gwToken, result, strlen(result));
    free(result);
    result = NULL;

    //get device token
    if(get_deviceToken(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no devicetoken stored in nvram\n");
        return -1;
    }
    if(result == NULL || strlen(result) <= 0)
        return -1;
    ctx->deviceToken= (char *)malloc(strlen(result) + 1);
    memset(ctx->deviceToken, 0, strlen(result) + 1);
    memcpy(ctx->deviceToken, result, strlen(result));
    free(result);
    result = NULL;

    //get andlink token
    if(get_andlinkToken(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no andlinktoken stored in nvram\n");
        return -1;
    }
    if(result == NULL || strlen(result) <= 0)
        return -1;
    ctx->andlinkToken = (char *)malloc(strlen(result) + 1);
    memset(ctx->andlinkToken, 0, strlen(result) + 1);
    memcpy(ctx->andlinkToken, result, strlen(result));
    free(result);
    result = NULL;

    return 0;
}

int andlink_nvram_set(char *key_word,char *value, bool commit) {
    if (value == NULL || strlen(value) <= 0 || key_word == NULL || strlen(key_word) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "key: %s,value: %s\n", key_word, value);
    nvram_set(ANDLINK_SECTION_NAME, key_word, value);
    if(commit)
        nvram_commit(1);
    return 0;
}

int andlink_nvram_get(char **out, char *key_word) {
    char *ret = NULL;
    if (key_word == NULL || strlen(key_word) <= 0) {
        DBGPRINT(DEBUG_WARN, "==>, value null, return");
        return -1;
    }
    ret = nvram_get(ANDLINK_SECTION_NAME, key_word);
    if (ret == NULL)
        return -1;
    *out = (char *)malloc(strlen(ret) + 1);
    memset(*out, 0, strlen(ret) + 1);
    memcpy(*out, ret, strlen(ret));

    DBGPRINT(DEBUG_TRACE, "retvalue: %s\n", *out);
    return 0;
}


