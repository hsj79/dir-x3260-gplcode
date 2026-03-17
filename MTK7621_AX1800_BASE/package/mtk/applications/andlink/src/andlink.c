#include <stdio.h>
#include <pthread.h>
#include <wifi.h>
#include "wifi/wifi_sdk.h"
#include <andlink.h>
#include <queue.h>
#include <unistd.h>

#include <signal.h>
#include <fcntl.h>
#include <sys/resource.h>


#include <coap/net.h>
#include <coap/resource.h>
#include <utils.h>
#include <data.h>
#include <config.h>
#include <constants.h>

#include <openssl/evp.h>

#include "device_control.h"
#include "message_handle.h"
#include "./md5/md5.h"
#include "include/utils.h"


extern char *optarg;
wifi_table wtbl;
int DebugLevel = DEBUG_TRACE;

int gateway_version = GW_V2;
bool enable_roaming = false;

static andlink_context *andlink_ctx = NULL;
extern LinkQueue event_q;
extern bool b_waiting_connection;

unsigned int EasyMeshRole;

#define DEFAULT_DEVICE_TYPE "30103"
#define DEFAULT_FIRM_VERSION "V1.0"
#define DEFAULT_SW_VERSION "V5.0.00"
#define DEFAULT_PRODUCT_TOKEN "1ImttzrB9t3aShra"
#define DEFAULT_DEVICE_VENDOR "CMHI"
#define DEFAULT_DEVICE_MODEL "AN1201L"
#define DEFAULT_DEVICE_SN "0123456789"
#define DEFAULT_UPLINK_TYPE "Ethernet"
#define DEFAULT_24G_DAT_PATH "/etc/wireless/mediatek/mt7915.dbdc.b0.dat"
#define DEFAULT_5G_DAT_PATH "/etc/wireless/mediatek/mt7915.dbdc.b1.dat"
#define DEFAULT_PLATFORM "MT7621"
#define DEFAULT_CRONTAB "/etc/crontabs/root"
/*if6 default value*/
#define DEFAULT_SERVERIP "192.168.1.3"
#define DEFAULT_UDPSERVERPORT 9007
#define DEFAULT_TCPSERVERPORT 9005
#define DEFAULT_MSG_SERVERIP "192.168.1.3"
#define DEFAULT_MSG_SERVERPORT 9007

/*if5 default value*/
#define DEFAULT_OPENURL "https://open.home.komect.com/espapi/m2m/rest/devices/cgw"
#define DEFAULT_OPENKEY "CMHI-30103"
#define CGW_SERVERURL_SUFFIX "espapi/m2m/rest/devices/cgw"

typedef struct {
    unsigned int irq;        //request irq pin number
    pid_t pid;            //process id to notify
} ralink_gpio_reg_info;

#define RALINK_GPIO_SET_DIR_IN        0x11
#define RALINK_GPIO_ENABLE_INTP        0x08
#define RALINK_GPIO_REG_IRQ        0x0A
#define RALINK_GPIO(x)            (1 << x)

static coap_context_t *
get_context(const char *node, const char *port) {
    coap_context_t *ctx = NULL;
    int s;
    struct addrinfo hints;
    struct addrinfo *result, *rp;
    int so_broadcast = 1;

    ctx = coap_new_context(NULL);
    if (!ctx) {
        return NULL;
    }

    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_UNSPEC;    /* Allow IPv4 or IPv6 */
    hints.ai_socktype = SOCK_DGRAM; /* Coap uses UDP */
    hints.ai_flags = AI_PASSIVE | AI_NUMERICHOST;

    s = getaddrinfo(node, port, &hints, &result);
    if (s != 0) {
        DBGPRINT(DEBUG_TRACE, "getaddrinfo: %s\n", gai_strerror(s));
        coap_free_context(ctx);
        return NULL;
    }

    /* iterate through results until success */
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        coap_address_t addr, addrs;
        coap_endpoint_t *ep_udp = NULL, *ep_dtls = NULL, *ep_tcp = NULL, *ep_tls = NULL;

        if (rp->ai_addrlen <= sizeof(addr.addr)) {
            coap_address_init(&addr);
            addr.size = rp->ai_addrlen;
            memcpy(&addr.addr, rp->ai_addr, rp->ai_addrlen);
            addrs = addr;
            if (addr.addr.sa.sa_family == AF_INET) {
                addrs.addr.sin.sin_port = htons(ntohs(addr.addr.sin.sin_port) + 1);
            }
            else if (addr.addr.sa.sa_family == AF_INET6) {
                addrs.addr.sin6.sin6_port = htons(ntohs(addr.addr.sin6.sin6_port) + 1);
            }
            else {
                goto finish;
            }

            ep_udp = coap_new_endpoint(ctx, &addr, COAP_PROTO_UDP);
            if (ep_udp) {
                setsockopt(ep_udp->sock.fd, SOL_SOCKET, SO_BROADCAST, &so_broadcast, sizeof(so_broadcast));

                if (coap_dtls_is_supported()) {
                    ep_dtls = coap_new_endpoint(ctx, &addrs, COAP_PROTO_DTLS);
                    if (!ep_dtls)
                        DBGPRINT(DEBUG_ERROR, "cannot create DTLS endpoint\n");
                }
            }
            else {
                DBGPRINT(DEBUG_ERROR, "cannot create UDP endpoint\n");
                continue;
            }
            ep_tcp = coap_new_endpoint(ctx, &addr, COAP_PROTO_TCP);
            if (ep_tcp) {
                if (coap_tls_is_supported()) {
                    ep_tls = coap_new_endpoint(ctx, &addrs, COAP_PROTO_TLS);
                    if (!ep_tls)
                        DBGPRINT(DEBUG_ERROR, "cannot create TLS endpoint\n");
                }
            }
            else {
                DBGPRINT(DEBUG_ERROR, "cannot create TCP endpoint\n");
            }
            if (ep_udp)
                goto finish;
        }
    }

finish:
    freeaddrinfo(result);
    return ctx;
}

coap_context_t * init_ctx() {
    char addr_str[NI_MAXHOST] = "::";
    char port_str[NI_MAXSERV] = "5683";
    coap_context_t *context = NULL;

    context = get_context(addr_str, port_str);
    if (!context)
        return NULL;

    coap_startup();

    return context;
}

static int quit = 0;
void *thread_read_func(void *parm) {
    unsigned wait_ms;
    coap_context_t *ctx;

    ctx = (coap_context_t *)parm;

    DBGPRINT(DEBUG_TRACE, "%s ==>\n", __FUNCTION__);

    wait_ms = COAP_RESOURCE_CHECK_TIME * 1000;
    while (!quit) {
        int result = coap_run_once(ctx, wait_ms);
        if (result < 0) {
            break;
        }
        else if ((unsigned)result < wait_ms) {
            wait_ms -= result;
        }
        else {
            wait_ms = COAP_RESOURCE_CHECK_TIME * 1000;
        }
    }
    return NULL;
}

int get_local_network_config() {
    char *result = NULL;
    int ret = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    //get gateway ip
    if(get_gwip(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no gateway ip stored in nvram\n");
        ret = -1;
        goto cgwflow;
    }
    if(result == NULL || strlen(result) <= 0) {
        ret = -1;
        goto cgwflow;
    }
    andlink_ctx->gwip.s = (unsigned char *)malloc(strlen(result) + 1);
    memset(andlink_ctx->gwip.s, 0, strlen(result) + 1);
    memcpy(andlink_ctx->gwip.s, result, strlen(result));
    andlink_ctx->gwip.length = strlen(result);
    free(result);
    result = NULL;

    //SSID
    if(get_SSID(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no ssid stored in nvram\n");
        goto cgwflow;
    }
    if(result == NULL || strlen(result) <= 0)
        goto cgwflow;
    andlink_ctx->SSID= (char *)malloc(strlen(result) + 1);
    memset(andlink_ctx->SSID, 0, strlen(result) + 1);
    memcpy(andlink_ctx->SSID, result, strlen(result));
    free(result);
    result = NULL;

    //password
    if(get_password(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no password stored in nvram\n");
        goto cgwflow;
    }
    if(result == NULL || strlen(result) <= 0)
        goto cgwflow;
    andlink_ctx->password= (char *)malloc(strlen(result) + 1);
    memset(andlink_ctx->password, 0, strlen(result) + 1);
    memcpy(andlink_ctx->password, result, strlen(result));
    free(result);
    result = NULL;

    //encrypt
    if(get_enctypt(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no password stored in nvram\n");
        goto cgwflow;
    }
    if(result == NULL || strlen(result) <= 0)
        goto cgwflow;
    andlink_ctx->encrpt= (char *)malloc(strlen(result) + 1);
    memset(andlink_ctx->encrpt, 0, strlen(result) + 1);
    memcpy(andlink_ctx->encrpt, result, strlen(result));
    free(result);
    result = NULL;

    //get channel
    andlink_ctx->channel = get_channel();
    if(andlink_ctx->channel == -1)
        goto cgwflow;
    
 cgwflow: 
    //get cloud gateway ip
    if(get_cgwip(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no cloud gateway ip stored in nvram\n");
        return ret;
    }
    if(result == NULL || strlen(result) <= 0)
        return ret;

    andlink_ctx->cgw_ipaddr = (char *)malloc(strlen(result) + 1);
    memset(andlink_ctx->cgw_ipaddr, 0, strlen(result) + 1);
    strncpy(andlink_ctx->cgw_ipaddr, result, strlen(result));
    free(result);
    result = NULL;

    //get cloud gateway port
    if(get_cgwport(&result) < 0) {
        DBGPRINT(DEBUG_WARN, "no cloud gateway port stored in nvram\n");
        return ret;
    }
    if(result == NULL || strlen(result) <= 0)
        return ret;

    andlink_ctx->cgw_port= (char *)malloc(strlen(result) + 1);
    memset(andlink_ctx->cgw_port, 0, strlen(result) + 1);
    strncpy(andlink_ctx->cgw_ipaddr, result, strlen(result));
    free(result);
    result = NULL;

    return 0;
}
static int if6_gen_crypto_key(IN andlink_context *al_ctx) {
    int len = 0;
    DBGPRINT(DEBUG_TRACE,"===>IN\n");
    if (al_ctx == NULL){
        DBGPRINT(DEBUG_ERROR,"input invalide parameter!\n");
        return -1;
    }
    if (NULL == al_ctx->deviceSn || strlen(al_ctx->deviceSn) == 0){
        DBGPRINT(DEBUG_ERROR,"error!: devicesn: %s, devicesn len:%d\n", al_ctx->deviceSn, strlen(al_ctx->deviceSn));
        return -1;
    }
    DBGPRINT(DEBUG_ERROR,"devicesn: %s\n", al_ctx->deviceSn);
    //malloc 
    if (NULL != al_ctx->if6_crypto_key) {
        free(al_ctx->if6_crypto_key);
        al_ctx->if6_crypto_key= NULL;
    }
    al_ctx->if6_crypto_key = (unsigned char *)malloc(33);
    if (al_ctx->if6_crypto_key == NULL){
        DBGPRINT(DEBUG_ERROR,"malloc fail!\n");
        return -1;
    }
    len = strlen(al_ctx->deviceSn);
    if(!mi_md5_hex32((unsigned char *)al_ctx->deviceSn, len, al_ctx->if6_crypto_key)){
        DBGPRINT(DEBUG_ERROR,"gen devicesn md5 fail!\n");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE,"gen devicesn md5:%s\n", al_ctx->if6_crypto_key);
    DBGPRINT(DEBUG_TRACE,"<===OUT\n");
    return 0;
    
}

//将域名解释为IP
int get_if6_serverip_by_domain(char *serverip)
{
    struct hostent *he;
    char szAndlinkServerIP[65] = {0};
    char szLanIPUci[32] = {0};
    int i;

    ucix_get("andlink.andlink.serverip", szAndlinkServerIP, sizeof(szAndlinkServerIP));
    ucix_get("network.lan.ipaddr", szLanIPUci, sizeof(szLanIPUci));
    if(!szAndlinkServerIP[0]) {
        DBGPRINT(DEBUG_TRACE,"get serverip form uci fail\n");
        return -1;
    }
    for(i=0; i<10; i++) { //wait 10s
        he = gethostbyname(szAndlinkServerIP);
        if (he == NULL) {
            DBGPRINT(DEBUG_TRACE,"gethostbyname: [%s] fail, need to wait !!!\n", szAndlinkServerIP);
            strncpy(serverip, szAndlinkServerIP, strlen(szAndlinkServerIP));
            sleep(1);//sleep 1s
            continue;
        }
        else {
            strncpy(serverip, inet_ntoa(*(struct in_addr*)he->h_addr_list[0]), strlen(inet_ntoa(*(struct in_addr*)he->h_addr_list[0])));
            DBGPRINT(DEBUG_INFO, "lan ip addr: [%s], gethostbyname ip addr: [%s]\n", szLanIPUci, serverip);
            if(0 == strcmp(szLanIPUci, serverip)) {
                DBGPRINT(DEBUG_TRACE, "the lan ip and gethostbyname ip are the same, need to wait !!!\n");
                sleep(1);//sleep 1s
                continue;
            }
            else {
                DBGPRINT(DEBUG_TRACE, "Parse domain success, Server IP addr: [%s]\n", serverip);
                return 0;
            }
        }
    }
    return -1;
}

int device_config_init() {
    char *temp;
    char *p_serverip;
	char szsynccode[8] = {0};
	char szsn[64] = {0};
	char SetStr[256] = {0}; 
	char szAndlinkServerIP[65] = {0};
	char szAndlinkUDPServerPort[16] = {0};
	char szAndlinkTCPServerPort[16] = {0};
	char szAndlinkCgwSeverURL[65] = {0};

	int UciRet = 0;

    DBGPRINT(DEBUG_TRACE, "==>filename: %s\n", CONFIG_FILE_NAME);
    
    //product init: device vendor, model, sn
    temp = get_key_string(SECTION_PRODUCT, KEY_DEVICE_VENDOR, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get device vendor fail, set to default value Mediatek\n");
        andlink_ctx->deviceVendor = DEFAULT_DEVICE_VENDOR;
    } else {
        andlink_ctx->deviceVendor = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->deviceVendor, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->deviceVendor, temp, strlen(temp));
    }

    temp = get_key_string(SECTION_PRODUCT, KEY_DEVICE_MODEL, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get device model fail, set to default value xxx\n");
        andlink_ctx->deviceModel = DEFAULT_DEVICE_MODEL;
    } else {
        andlink_ctx->deviceModel = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->deviceModel, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->deviceModel, temp, strlen(temp));
    }
    /*device sn*/
#ifdef TW_SET_UCICFG
	ucix_get("protest.settings.device_sn", szsn, sizeof(szsn));
	if(strlen(szsn) == 0) {//如获取不到SN，用CMEI
		ucix_get("protest.settings.cmei", szsn, sizeof(szsn));
		DBGPRINT(DEBUG_WARN, "get device_sn fail, use cmei instead !!!\n");
	}
	andlink_ctx->deviceSn = (char *)malloc(strlen(szsn) + 1);
	memset(andlink_ctx->deviceSn, 0, strlen(szsn) + 1);
	memcpy(andlink_ctx->deviceSn, szsn, strlen(szsn));
	DBGPRINT(DEBUG_WARN, "andlink_ctx->deviceSn=%s\n",andlink_ctx->deviceSn);
#else
    temp = get_key_string(SECTION_PRODUCT, KEY_DEVICE_SN , CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get device sn fail, set to default value 01234564789\n");
        andlink_ctx->deviceSn = DEFAULT_DEVICE_SN;
    } else {
        andlink_ctx->deviceSn = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->deviceSn, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->deviceSn, temp, strlen(temp));
    }
#endif

	
    //version init: firmware version, sw version
    temp = get_key_string(SECTION_VERSION, KEY_FIRM_VERSION, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get firm version fail, set to default value 1.01-e\n");
        andlink_ctx->deviceType = DEFAULT_FIRM_VERSION;
    } else {
        andlink_ctx->firmVersion = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->firmVersion, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->firmVersion, temp, strlen(temp));
    }

    temp = get_key_string(SECTION_VERSION, KEY_SW_VERSION, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get sw version fail, set to default value 1.0\n");
       andlink_ctx->swVersion = DEFAULT_SW_VERSION;
    } else {
        andlink_ctx->swVersion = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->swVersion, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->swVersion, temp, strlen(temp));
    }

     //device customize: device type, product token, uplink type
    temp = get_key_string(SECTION_DEVICE, KEY_DEVICE_TYPE, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get device type fail, set to default value 30103\n");
        andlink_ctx->deviceType = DEFAULT_DEVICE_TYPE;
    } else {
        andlink_ctx->deviceType = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->deviceType, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->deviceType, temp, strlen(temp));
    }

    temp = get_key_string(SECTION_DEVICE, KEY_PRODUCT_TOKEN, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get product token fail, set to default value 1ImttzrB9t3aShra\n");
        andlink_ctx->productToken = DEFAULT_PRODUCT_TOKEN;
    } else {
        andlink_ctx->productToken = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->productToken, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->productToken, temp, strlen(temp));
    }

    temp = get_key_string(SECTION_DEVICE, KEY_UPLINK_TYPE, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get uplink type fail, set to default value Ethernet\n");
        andlink_ctx->apUplinkType = DEFAULT_UPLINK_TYPE;
    } else {
        andlink_ctx->apUplinkType = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->apUplinkType, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->apUplinkType, temp, strlen(temp));
    }

    andlink_ctx->radio5 = get_key_int(SECTION_DEVICE, KEY_RADIO5, CONFIG_FILE_NAME);

    //get dat file path and platform
    temp = get_key_string(SECTION_CUSTOMIZE, KEY_DATPATH24G, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get 2.4G dat path fail, set to default value\n");
        andlink_ctx->datpath24G = DEFAULT_24G_DAT_PATH;
    } else {
        andlink_ctx->datpath24G = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->datpath24G, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->datpath24G, temp, strlen(temp));
    }

    temp = get_key_string(SECTION_CUSTOMIZE, KEY_DATPATH5G, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get 5G dat path fail, set to default value\n");
        andlink_ctx->datpath5G = DEFAULT_5G_DAT_PATH;
    } else {
        andlink_ctx->datpath5G = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->datpath5G, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->datpath5G, temp, strlen(temp));
    }

    /*wtbl->datpath24G*/
    if (andlink_ctx->datpath24G != NULL) {
        memset(wtbl.datpath24G, 0, 128);
        memcpy(wtbl.datpath24G, andlink_ctx->datpath24G, strlen(andlink_ctx->datpath24G));
    } else {
        DBGPRINT(DEBUG_ERROR, "andlink_ctx->datpath24G is NULL!\n");
    }

    if (andlink_ctx->datpath5G != NULL) {
        memset(wtbl.datpath5G, 0, 128);
        memcpy(wtbl.datpath5G, andlink_ctx->datpath5G, strlen(andlink_ctx->datpath5G));
    } else {
        DBGPRINT(DEBUG_ERROR, "andlink_ctx->datpath5G is NULL!\n");
    }

    temp = get_key_string(SECTION_CUSTOMIZE, KEY_PATFORM, CONFIG_FILE_NAME);
    if(temp == NULL || strlen(temp) == 0) {
        DBGPRINT(DEBUG_WARN, "get platform fail, set to default value\n");
        andlink_ctx->platform= DEFAULT_PLATFORM;
    } else {
        andlink_ctx->platform = (char *)malloc(strlen(temp) + 1);
        memset(andlink_ctx->platform, 0, strlen(temp) + 1);
        memcpy(andlink_ctx->platform, temp, strlen(temp));
    }

	if (andlink_ctx->wtbl) {
		andlink_ctx->wtbl->platform = andlink_ctx->platform;
	}

	ucix_get("andlink.andlink.SyncCode", szsynccode, sizeof(szsynccode));
    andlink_ctx->syncCode = (char *)malloc(strlen(szsynccode) + 1);
    memset(andlink_ctx->syncCode, 0, strlen(szsynccode) + 1);
    memcpy(andlink_ctx->syncCode, szsynccode, strlen(szsynccode));
	DBGPRINT(DEBUG_TRACE, "andlink_ctx->deviceSn=%s\n",andlink_ctx->deviceSn);

    /*test add*/
    char *dat_key = "AuthMode";
    char dat_value[128] = {0};
    get_dat_value(wtbl.datpath24G, dat_key, dat_value);
    DBGPRINT(DEBUG_TRACE,"%s:%s", dat_key,dat_value);
    //get_wifi_dat_para(&wtbl);

	 /*crontab*/
	 temp = get_key_string(SECTION_CUSTOMIZE, KEY_CRONTAB, CONFIG_FILE_NAME);
	 if(temp == NULL || strlen(temp) == 0) {
		 DBGPRINT(DEBUG_WARN, "get crontab file fail, set to default value\n");
		 andlink_ctx->crontabfile= DEFAULT_CRONTAB;
	 } else {
		 andlink_ctx->crontabfile = (char *)malloc(strlen(temp) + 1);
		 memset(andlink_ctx->crontabfile, 0, strlen(temp) + 1);
		 memcpy(andlink_ctx->crontabfile, temp, strlen(temp));
	 }

	 if (andlink_ctx->wtbl) {
		 andlink_ctx->wtbl->crontabfile = andlink_ctx->crontabfile;
	 }

	
    /*******************************if6 infos*******************************/
    /*gen if6 crypto key*/
    if (andlink_ctx->deviceSn){
        if6_gen_crypto_key(andlink_ctx);
    }else {
        DBGPRINT(DEBUG_ERROR, "deviceSn is NULL\n");
    }
    
    /*if6 serverip*/
    //ucix_get("andlink.andlink.serverip", szAndlinkServerIP, sizeof(szAndlinkServerIP));
    get_if6_serverip_by_domain(szAndlinkServerIP);
    if(strlen(szAndlinkServerIP) >0) {
        andlink_ctx->if6_serverip = (char *)malloc(strlen(szAndlinkServerIP) + 1);
        memset(andlink_ctx->if6_serverip, 0, strlen(szAndlinkServerIP) + 1);
        memcpy(andlink_ctx->if6_serverip, szAndlinkServerIP, strlen(szAndlinkServerIP));
        DBGPRINT(DEBUG_INFO," serverip(uci):%s\n", andlink_ctx->if6_serverip);
    } else {
        temp = get_key_string(SECTION_IF6, KEY_SERVERIP, CONFIG_FILE_NAME);
        if(temp == NULL || strlen(temp) == 0) {
            DBGPRINT(DEBUG_WARN, "get serverip fail\n");
            andlink_ctx->if6_serverip = NULL;
        } else {
            andlink_ctx->if6_serverip = (char *)malloc(strlen(temp) + 1);
            memset(andlink_ctx->if6_serverip, 0, strlen(temp) + 1);
            memcpy(andlink_ctx->if6_serverip, temp, strlen(temp));
            DBGPRINT(DEBUG_INFO," serverip:%s\n", andlink_ctx->if6_serverip);
        }
    }

	/*if6 serverport--udp*/
    ucix_get("andlink.andlink.udpserverport", szAndlinkUDPServerPort, sizeof(szAndlinkUDPServerPort));
    if(strlen(szAndlinkUDPServerPort) >0) {
        DBGPRINT(DEBUG_INFO, " serverport(uci) str:%s\n", szAndlinkUDPServerPort);
        andlink_ctx->if6_udp_serverport = (unsigned short) atoi(szAndlinkUDPServerPort);
        DBGPRINT(DEBUG_INFO, " serverport(uci):%d\n", andlink_ctx->if6_udp_serverport);
    } else {
        temp = get_key_string(SECTION_IF6, KEY_UDP_SERVERPORT, CONFIG_FILE_NAME);
        if(temp == NULL || strlen(temp) == 0) {
            DBGPRINT(DEBUG_WARN, "get serverip fail\n");
            andlink_ctx->if6_udp_serverport = -1;
        } else {
            DBGPRINT(DEBUG_INFO, " serverport str:%s\n", temp);
            andlink_ctx->if6_udp_serverport = (unsigned short) atoi(temp);
            DBGPRINT(DEBUG_INFO, " serverport:%d\n", andlink_ctx->if6_udp_serverport);
        }
    }

    /*serverport--TCP*/
    ucix_get("andlink.andlink.tcpserverport", szAndlinkTCPServerPort, sizeof(szAndlinkTCPServerPort));
    if(strlen(szAndlinkTCPServerPort) >0) {
        DBGPRINT(DEBUG_INFO, " serverport(uci) str:%s\n", szAndlinkTCPServerPort);
        andlink_ctx->if6_tcp_serverport = (unsigned short) atoi(szAndlinkTCPServerPort);
        DBGPRINT(DEBUG_INFO, " serverport(uci):%d\n", andlink_ctx->if6_tcp_serverport);
    } else {
        temp = get_key_string(SECTION_IF6, KEY_TCP_SERVERPORT, CONFIG_FILE_NAME);
        if(temp == NULL || strlen(temp) == 0) {
            DBGPRINT(DEBUG_WARN, "get serverip fail\n");
            andlink_ctx->if6_tcp_serverport = -1;
        } else {
            DBGPRINT(DEBUG_INFO, " serverport str:%s\n", temp);
            andlink_ctx->if6_tcp_serverport = (unsigned short) atoi(temp);
            DBGPRINT(DEBUG_INFO, " serverport:%d\n", andlink_ctx->if6_tcp_serverport);
        }
    }

    /*messageserver*/
    if(strlen(szAndlinkServerIP) >0) {
        andlink_ctx->if6_messageserver = (char *)malloc(strlen(szAndlinkServerIP) + 1);
        memset(andlink_ctx->if6_messageserver, 0, strlen(szAndlinkServerIP) + 1);
        memcpy(andlink_ctx->if6_messageserver, szAndlinkServerIP, strlen(szAndlinkServerIP));
        DBGPRINT(DEBUG_INFO," messageserver(uci): %s\n", andlink_ctx->if6_messageserver);
    } else {
        temp = get_key_string(SECTION_IF6, KEY_MSG_SERVER, CONFIG_FILE_NAME);
        if(temp == NULL || strlen(temp) == 0) {
            DBGPRINT(DEBUG_WARN, "get msg_server fail\n");
            p_serverip = DEFAULT_MSG_SERVERIP;
            andlink_ctx->if6_messageserver = NULL;
        } else {
            andlink_ctx->if6_messageserver = (char *)malloc(strlen(temp) + 1);
            memset(andlink_ctx->if6_messageserver, 0, strlen(temp) + 1);
            memcpy(andlink_ctx->if6_messageserver, temp, strlen(temp));
            DBGPRINT(DEBUG_INFO," messageserver: %s\n", andlink_ctx->if6_messageserver);
        }
    }

    /*messageserverport*/
    if(strlen(szAndlinkUDPServerPort) >0) {
        DBGPRINT(DEBUG_INFO, " message server port str:%s\n", szAndlinkUDPServerPort);
        andlink_ctx->if6_messageport = (unsigned short) atoi(szAndlinkUDPServerPort);
        DBGPRINT(DEBUG_INFO, " message server port(uci):%d\n", andlink_ctx->if6_messageport);
    } else {
        temp = get_key_string(SECTION_IF6, KEY_MSG_SERVERPORT, CONFIG_FILE_NAME);
        if(temp == NULL || strlen(temp) == 0) {
            DBGPRINT(DEBUG_WARN, "get message serverport fail\n");
            andlink_ctx->if6_messageport= -1;
        } else {
            DBGPRINT(DEBUG_INFO, " message server port str:%s\n", temp);
            andlink_ctx->if6_messageport = (unsigned short) atoi(temp);
            DBGPRINT(DEBUG_INFO, " message server port:%d\n", andlink_ctx->if6_messageport);
        }
    }
	 /*if5 infos*/
	 /*open url*/
	ucix_get("andlink.andlink.cgw_serverurl", szAndlinkCgwSeverURL, sizeof(szAndlinkCgwSeverURL));
	if(strlen(szAndlinkCgwSeverURL) >0) {
		char TempURL[128] = {0};
		if(szAndlinkCgwSeverURL[strlen(szAndlinkCgwSeverURL) -1] == '/') {
			snprintf(TempURL, sizeof(TempURL), "%s%s", szAndlinkCgwSeverURL, CGW_SERVERURL_SUFFIX);
		} else {
			snprintf(TempURL, sizeof(TempURL), "%s/%s", szAndlinkCgwSeverURL, CGW_SERVERURL_SUFFIX);
		}
		DBGPRINT(DEBUG_TRACE, "get if5 open url(uci)=%s\n", TempURL);
		andlink_ctx->if5_open_url = (char *)os_malloc(andlink_ctx->if5_open_url, strlen(TempURL));
		if (!andlink_ctx->if5_open_url) {
			DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
			exit(1);
		}
		memcpy(andlink_ctx->if5_open_url, TempURL, strlen(TempURL)+1);
	} else {
		temp = get_key_string(SECTION_IF5, KEY_OPEN_URL, CONFIG_FILE_NAME);
		if(temp == NULL || strlen(temp) == 0) {
			DBGPRINT(DEBUG_WARN, "get if5 open url fail, set to default value\n");
			andlink_ctx->if5_open_url = DEFAULT_OPENURL;
		} else {
			andlink_ctx->if5_open_url = (char *)os_malloc(andlink_ctx->if5_open_url, strlen(temp));
			if (!andlink_ctx->if5_open_url) {
				DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
				exit(1);
			}
			memcpy(andlink_ctx->if5_open_url, temp, strlen(temp)+1);
		}
	}
	 /*open key*/
	 temp = get_key_string(SECTION_IF5, KEY_OPEN_KEY, CONFIG_FILE_NAME);
	 if(temp == NULL || strlen(temp) == 0) {
		 DBGPRINT(DEBUG_WARN, "get if5 open url fail, set to default value\n");
		 andlink_ctx->if5_open_key= DEFAULT_OPENKEY;
	 } else {
		 andlink_ctx->if5_open_key = (char *)os_malloc(andlink_ctx->if5_open_key, strlen(temp));
		 if (!andlink_ctx->if5_open_key) {
			 DBGPRINT(DEBUG_ERROR, "malloc memory fail!\n");
			 exit(1);
		 }
		 memcpy(andlink_ctx->if5_open_key, temp, strlen(temp)+1);
	 }
	 DBGPRINT(DEBUG_TRACE, "\nIF5 INFOS\nOPENURL: %s\nOPENKEY: %s\n\n",
		 andlink_ctx->if5_open_url, andlink_ctx->if5_open_key);

	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.status=%s", ANDLINK_STATUS_NONE);
	
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}	

	
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.mode=%s", ANDLINK_MODE_NONE);
	UciRet = ucix_set(SetStr);
	if (UCI_OK != UciRet)
	{
		DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
		goto finish;
	}
	snprintf(SetStr, sizeof(SetStr), "andlink.andlink.heartBeatTime=%d", 0);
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
	//初始化时，删除PPPoE零配置状态文件
	snprintf(SetStr, sizeof(SetStr), "rm -rf %s", ANDLINK_ZERO_CONFIG_STATUS_FILE);
	system(SetStr);
	
    DBGPRINT(DEBUG_TRACE, "\nServerIP: %s\nUDP_ServerPort: %d\nTCP_ServerPort: %d\nMessageServer: %s\nMessageServerPort: %d\n\n", 
        andlink_ctx->if6_serverip, andlink_ctx->if6_udp_serverport, andlink_ctx->if6_tcp_serverport,andlink_ctx->if6_messageserver, andlink_ctx->if6_messageport);
    
    DBGPRINT(DEBUG_TRACE, "\nVendor: %s\nModel: %s\nSN: %s\nFirmVersion: %s\nSWVersion: %s\nDeviceType: %s\nProductToken: %s\nUplinkType: %s\nradio5: %d\n2.4G Dat Path: %s\n5G Dat Path:%s\nPlatform:%s\n", 
        andlink_ctx->deviceVendor,
        andlink_ctx->deviceModel,
        andlink_ctx->deviceSn,
        andlink_ctx->firmVersion,
        andlink_ctx->swVersion,
        andlink_ctx->deviceType,
        andlink_ctx->productToken,
        andlink_ctx->apUplinkType,
        andlink_ctx->radio5,
        andlink_ctx->datpath24G,
        andlink_ctx->datpath5G,
        andlink_ctx->platform
        );
	
    return 0;
	
finish:
	ucix_revert("andlink");
	return 0;
}

void usage(void)
{
    DBGPRINT(DEBUG_OFF, "Version: %s \nRelease: %s\n", ANDLINK_VERSION, __DATE__);
    DBGPRINT(DEBUG_OFF, "andlink -i <AP interface> -c <ApCli interface> [-d <debug level>]\n");
    DBGPRINT(DEBUG_OFF, "-i AP interface name\n");
    DBGPRINT(DEBUG_OFF, "\t-i ra0 -i rai0 -i rae0 for tri-band\n");
    DBGPRINT(DEBUG_OFF, "\t-i ra0 -i rai0 for dual-band\n");
    DBGPRINT(DEBUG_OFF, "-c ApCli interface name\n");
    DBGPRINT(DEBUG_OFF, "-d debug level[0-4]\n");
    DBGPRINT(DEBUG_OFF, "\t-d 3 set devug level to 3\n");
    DBGPRINT(DEBUG_OFF, "-t test case\n");
    DBGPRINT(DEBUG_OFF, "\t-t 1 set run test case number 1\n");
    DBGPRINT(DEBUG_OFF, "-h show help infomation\n");
    DBGPRINT(DEBUG_OFF, "-b set bridge name\n");
    DBGPRINT(DEBUG_OFF, "-v set gateway version, 2 or 3\n");
    DBGPRINT(DEBUG_OFF, "-r roaming switch, 0: disable; 1: enable\n");
}

static void signal_handler(int signum)
{
    if (signum == SIGUSR1)
    {   // short press
        DBGPRINT(DEBUG_TRACE, "SIGUSR1\n");
		b_waiting_connection = false;   //add
        enQueue(&event_q, EVENT_CONNECT_QLINK);
    }
    else if(signum == SIGUSR2)
    {   //long press
        DBGPRINT(DEBUG_TRACE, "SIGUSR2\n");
		b_waiting_connection = false;  //add
        enQueue(&event_q, EVENT_CONNECT_QLINK);
    }
    else
    {
        DBGPRINT(DEBUG_TRACE, "signal not register\n");
    }
    return;
}

static void hook_gpio(int pin)
{
    int fd;
    ralink_gpio_reg_info info;

    
    system("mknod /dev/gpio c 252 0");
    fd = open("/dev/gpio", O_RDONLY);
    if (fd < 0)
    {
        perror("/dev/gpio");
        return;
    }
    /* set gpio direction to input */
    if (ioctl(fd, RALINK_GPIO_SET_DIR_IN, RALINK_GPIO(pin)) < 0)
        goto ioctl_err;
    /* enable gpio interrupt */
    if (ioctl(fd, RALINK_GPIO_ENABLE_INTP) < 0)
        goto ioctl_err;
    /* register my information */
    info.pid = getpid();
    info.irq = pin;
    DBGPRINT(DEBUG_TRACE, "thread: pid=%d,irq=%d\n",info.pid,info.irq);
    if (ioctl(fd, RALINK_GPIO_REG_IRQ, &info) < 0)
        goto ioctl_err;
    close(fd);

    return;

ioctl_err:
    perror("ioctl");
    close(fd);
    return;
}

 /*********************************************************************
*  功能: 允许/禁用当前进程崩溃时生成core文件
*  参数: iFlag  1 - 允许, 0 - 禁用
*  返回: TBS_SUCCESS/TBS_FAILED
*  创建: 匡素文 / 2010-08-17
*********************************************************************/
int tbsEnableCoreDump(int iFlag)
{
    int iRes = RLIMIT_CORE;
    struct rlimit stRlim;

    /* 允许生成core文件 */
    stRlim.rlim_cur = stRlim.rlim_max = iFlag ? RLIM_INFINITY : 0;
    if (0 != setrlimit(iRes, &stRlim))
    {
        printf("Error: setrlimit failed, %s\n", strerror(errno));
        return 0;
    }
    else
    {
        /* 设置core文件生成的路径 */
        system("echo /var/core > /proc/sys/kernel/core_pattern");
        printf("Set coredump file size to %lu, path = /var/core\n", stRlim.rlim_cur);
        return 0;
    }

    return 0;
}

int led_init()
{
	char szMaster2GWLanDisable[16] = {0};
	char szMaster5GWLanDisable[16] = {0};
	char szLedOnOff[8] = {0};
	int ledOnOff = 1;
	
	ucix_get("andlink.andlink.led", szLedOnOff, sizeof(szLedOnOff));

	if(strlen(szLedOnOff) != 0)
	{
		ledOnOff = atoi(szLedOnOff);
	}
	else
	{
		return 0;
	}
	
	DBGPRINT(DEBUG_TRACE, "==>,ledOnOff=%d\n", ledOnOff);

	if(ledOnOff == 0)
	{
		system("gpio l 16 0 4000 0 1 4000");
		system("iwpriv ra0 set MT7603LEDBehavior=0");
		system("iwpriv rai0 set led_setting=01-00-00-00-00-00-00-01");

		system("switch reg w 7d00 11111 > /var/null");
		system("switch reg w 7d04 66666 > /var/null");
		system("switch reg w 7d10 11111 > /var/null");
		system("switch reg w 7d14 11111 > /var/null");
		system("switch reg w 7d18 10111 > /var/null");

		system("gpio l 4 0 4000 0 1 4000");//wan_red off
		system("gpio l 3 0 4000 1 0 4000");//wan_blue off
	}
	else
	{
		DBGPRINT(DEBUG_ERROR, "=====ledOnOff error or set 1>\n");
		return 0;
	}
	return 1; 
}

//为规避桥模式重启后偶现andlink进程拉不起来的问题。检测是否获取得到上行网关分配的地址，获取得到之后才往下走。
int check_get_wanip_status(char *interface)
{
	int sockfd;
	struct ifreq ifr;
	struct sockaddr_in sin;
	char szLanIPUci[32] = {0};
	char szNetworkMode[16] = {0};
	
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	if(0 != strcmp(szNetworkMode, "bridge"))
	{
		DBGPRINT(DEBUG_TRACE, "=====>not bridge mode, return 1\n");
		return 1;//如果不是桥模式，直接返回
	}
	
	if((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
	{
		DBGPRINT(DEBUG_ERROR, "=====>socket error\n");
		return -1;
	}
	strcpy(ifr.ifr_name, interface);
	if(ioctl(sockfd, SIOCGIFADDR, &ifr) < 0)
	{
		DBGPRINT(DEBUG_ERROR, "=====>ioctl error\n");
		close(sockfd);
		return -1;
	}
	memcpy(&sin, &ifr.ifr_dstaddr, sizeof(sin));
	
	ucix_get("network.lan.ipaddr", szLanIPUci, sizeof(szLanIPUci));
	if(szLanIPUci[0] && NULL != inet_ntoa(sin.sin_addr))
	{
		DBGPRINT(DEBUG_TRACE, "szLanIPUci=%s, ifaceIP=%s\n",szLanIPUci, inet_ntoa(sin.sin_addr));
		if(0 != strcmp(szLanIPUci, inet_ntoa(sin.sin_addr)))
		{
			DBGPRINT(DEBUG_TRACE, "=====>get the ip success !!! return 1\n");
			close(sockfd);
			return 1;//接口获取得到上行网关的IP
		}
	}
	close(sockfd);
	
	return 0;
}

//检测路由模式下是否获取得到上行网关分配的地址，获取得到之后才往下走。
int check_get_router_wanip_status()
{
	int sockfd;
	struct ifreq ifr;
	struct sockaddr_in sin;
	char szNetworkMode[16] = {0};
	char szWanProto[16] = {0};
	char *interface = "eth1";

	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	ucix_get("network.wan.proto", szWanProto, sizeof(szWanProto));
	if(0 != strcmp(szNetworkMode, "router"))
	{
		DBGPRINT(DEBUG_TRACE, "=====>not router mode, return 1\n");
		return 1;//如果不是路由模式，直接返回
	}

	if((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
	{
		DBGPRINT(DEBUG_ERROR, "=====>socket error\n");
		return -1;
	}

	if(0 == strcmp(szWanProto, "pppoe"))
	{
		interface = "pppoe-wan";
	}

	strcpy(ifr.ifr_name, interface);
	if(ioctl(sockfd, SIOCGIFADDR, &ifr) < 0)
	{
		//wan口不接时，接口不存在，会导致读取失败
		DBGPRINT(DEBUG_TRACE, "=====>interface = %s, ioctl error\n", interface);
		close(sockfd);
		return -1;
	}
	memcpy(&sin, &ifr.ifr_dstaddr, sizeof(sin));

	if(NULL != inet_ntoa(sin.sin_addr))
	{
		DBGPRINT(DEBUG_TRACE, "=====>interface = %s, get the ip success !!! return 1\n", interface, inet_ntoa(sin.sin_addr));
		close(sockfd);
		return 1;//接口获取得到上行网关的IP
	}
	close(sockfd);

	return 0;
}

int getLinkWanStatus()
{
	return 1;//未合入ethstt，暂时返回1
	FILE *fp = NULL;
	char wanStatus[32] = {0};

	fp = popen("ethstt | grep 'port 2 up' | wc -l", "r");
	if(fp)
	{
		fgets(wanStatus, sizeof(wanStatus), fp);		
		pclose(fp);
	}

	if(wanStatus[0] && 0 == strncmp(wanStatus, "0", 1))
		return 0;
	else if(wanStatus[0] && 0 == strncmp(wanStatus, "1", 1))
		return 1;
	else
		return 0;
}

int GetNTPSync()
{
	FILE *pf = NULL;
	char tmptime[32] = {0};

	pf = fopen("/var/ntpd_sync", "r");
	if(!pf)
		return -1;

	fgets(tmptime, sizeof(tmptime), pf);
	fclose(pf);
	if(0 == strncmp(tmptime, "1", 1))
		return 1;
	else
		return 0;
}

int main(int argc, char *argv[]){
    int err;
	int UciRet = 0;
	int getIPNum = 0;
	int NTPSyncCount = 0;
    pthread_t ntid;
    coap_context_t *ctx = NULL;
    char option = 0;
    u8 link_t = -1;
	char szNetworkMode[32] = {0};
	char szEasyMeshRole[16] = {0};
	char szEasyMeshEnable[16] = {0};
	char szGreenPluginOrder[16] = {0};
	char szAndlinkAreaCode[16] = {0};
	ucix_get("system.@system[0].easymeshenable", szEasyMeshEnable, sizeof(szEasyMeshEnable));
	ucix_get("system.@system[0].easymeshrole", szEasyMeshRole, sizeof(szEasyMeshRole));
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	ucix_get("system.@system[0].greenpluginorder", szGreenPluginOrder, sizeof(szGreenPluginOrder));
	ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));

	if(0 == strcmp(szEasyMeshEnable, "1"))
		EasyMeshRole=atoi(szEasyMeshRole);
	else
		EasyMeshRole=0;
	
#if SIMULATOR_DEBUG
    
#else
    //char eth_ip[32] = {0};
    //char temp_ip[32] = {0};
#endif
#if 0
	tbsEnableCoreDump(1);
#endif
	//判断 WAN 是否接上
	//EasyMesh版本，EasyMesh关闭或只有Contoller(1)，如果WAN口没接的话，就不往下走。否则会出现WAN口没接网线切换为路由模式
	while(1 != getLinkWanStatus() && strcmp(szNetworkMode, "repeater") != 0 && (0 == strcmp(szEasyMeshRole, "1") || 0 == strcmp(szEasyMeshEnable, "0")))
	{
		DBGPRINT(DEBUG_TRACE, "=====>[%s] mode, wan port is not plug in !!!, wait here\n", szNetworkMode);
		sleep(2);
	}
	
	//桥模式检测地址是否获取成功
	while(1 != check_get_wanip_status("br-lan"))
	{
		DBGPRINT(DEBUG_TRACE, "=====>bridge mode, get the uplink ip failed !!!, wait here\n");
		getIPNum++;
		//获取IP时间为 1 分钟，获取不到切换为路由模式
		if(getIPNum > 30)
		{
			break;
		}
		sleep(2);
	}
	
	//路由模式下检测地址是否获取成功
	while(1 != check_get_router_wanip_status())
	{
		DBGPRINT(DEBUG_TRACE, "=====>router mode, get the uplink ip failed !!!, wait here\n");
		sleep(2);
	}

#if 0 //暂时去掉江西的需求
	/********************************************************************************************
	针对杭研客户2020-04-20 19:52邮件中提的需求，V13版本针对江西省份，拿到地址上不了网时循环等待
	1、目前省份：江西，参考客户发的附件
	********************************************************************************************/
	if(0 == strcmp(szAndlinkAreaCode, "JXI"))
	{
		if(1 == checkFirstPowerOnReboot())
		{
			if(1 != checkConnectbyping())
			{
				DBGPRINT(DEBUG_TRACE, "==>for [%s] area_code spec, Internet access failed !!!, wait here\n");
				sleep(10);
			}
		}
		else
		{
			DBGPRINT(DEBUG_TRACE, "==>for [%s] area_code spec, not the first time power on or reboot, do nothing !!!\n", szAndlinkAreaCode);
		}
	}
#endif

    wifi_table_init(&wtbl);
    if (argc == 1) {
        usage();
        return -1;
    }
	if (0 != access("/var/file_lock.andlink",F_OK))
	{
		system("touch /var/file_lock.andlink");
	}

    while ((option = getopt(argc, argv, "hi:s:c:d:t:b:v:r:")) != -1) {
        switch (option) {
            case 'h':
                usage();
                return 0;
                break;
            case 'i':
                DBGPRINT(DEBUG_OFF, "add AP  interface:%s\n", optarg);
                wifi_add_interface(optarg, &wtbl, AP_MODE);
                break;
            case 's':
                DBGPRINT(DEBUG_OFF, "add SOFT AP  interface:%s\n", optarg);
                wifi_add_interface(optarg, &wtbl, SOFT_AP_MODE);
                break;
            case 'c':
                DBGPRINT(DEBUG_OFF, "add cli interface:%s\n", optarg);
                wifi_add_interface(optarg, &wtbl, STA_MODE);
                break;
            case 'd':
                if (DEBUG_INFO < wifi_atoi(optarg))
                    DebugLevel = DEBUG_INFO;
                else
                    DebugLevel = wifi_atoi(optarg);
                DBGPRINT(DEBUG_OFF, "Set Debug Level to %d\n", DebugLevel);
                break;
            case 't':
                /*cmd_idx = wifi_atoi(optarg);*/
                break;
            case 'b':
                DBGPRINT(DEBUG_OFF, "set bridge name:%s\n", optarg);
                strncpy(wtbl.apcli_conn_inf.br_name, optarg, MAX_SSID_LEN);
				strncpy(wtbl.br_name, optarg, MAX_SSID_LEN);
                break;
            case 'v':
                if(atoi(optarg) > GW_V3 || atoi(optarg) < GW_V2)
                    gateway_version = GW_V3;
                else
                    gateway_version = atoi(optarg);
                 DBGPRINT(DEBUG_OFF, "set gateway version:%d\n", gateway_version);
                break;
            case 'r':
                if(atoi(optarg) != 0 &&  atoi(optarg) != 1)
                    enable_roaming = false;
                else
                    enable_roaming = atoi(optarg) == 1 ? true: false;
                DBGPRINT(DEBUG_OFF, "enale roaming: %d\n", enable_roaming);
                break;
            default:
                DBGPRINT(DEBUG_OFF, "Wrong option:%c\n", option);
                usage();
                return -1;
                break;
        }
    }

    //andlink context init
    andlink_ctx = (andlink_context *)malloc(sizeof(andlink_context));
    memset(andlink_ctx, 0, sizeof(andlink_context));
    if (andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "andlink_ctx malloc fail!\n");
        return -1;
    }	
    wifi_start(&wtbl);
    andlink_ctx->wtbl = &wtbl;

    device_config_init();
    DBGPRINT(DEBUG_TRACE, "==>platform : %s\n", andlink_ctx->platform);
	

    ctx = init_ctx();
    andlink_ctx->ctx = ctx;

    handle_init(andlink_ctx);
    device_control_init(ctx);

    if (state_machine_init(andlink_ctx) < 0) {
        DBGPRINT(DEBUG_ERROR, "state machine init fail\n");
        exit(-1);
    }

    //start a thread to listen command form gateway
    err = pthread_create(&ntid, NULL, thread_read_func, ctx);
    if (err != 0) {
        DBGPRINT(DEBUG_ERROR, "ERROR!!!create thread in main fail\n");
        exit(-1);
    }
    sleep(1);
	
#ifndef TW_SET_UCICFG
    if(nvram_init()<0){
        DBGPRINT(DEBUG_ERROR, "nvram init fail, return\n");
        exit(-1);
    }
#endif

	

    //get link status, link_t =1: ethernet, 0: wireless
    if(eth_link_reg_status(andlink_ctx->platform, &link_t) == FAILURE){
        DBGPRINT(DEBUG_WARN, "get link status fail, return\n");
        exit(-1); 
    }
    andlink_ctx->linktype = link_t;

    DBGPRINT(DEBUG_TRACE, "link type: %d\n", andlink_ctx->linktype);
	
	led_init();
	if(getIPNum > 30)
	{
		//EasyMesh关闭或只有Contoller(1)才切换为路由模式
		if(0 == strcmp(szNetworkMode, "bridge") && (0 == strcmp(szEasyMeshRole, "1") || 0 == strcmp(szEasyMeshEnable, "0")))
		{
			//拿不到地址，是首次上电或重启才切换为路由模式
			if(1 == checkFirstPowerOnReboot())
			{
				if(0 != strcmp(szGreenPluginOrder, "1"))//判断是否是绿色插件版本且已经订购了绿色插件
				{
					DBGPRINT(DEBUG_TRACE, "==>greenpluginorder is [%s], switch to router mode, due to get WAN IP time out !!!!\n", szGreenPluginOrder);
					system("rm -rf /var/andlink_for_first_reboot");//删除首次上电或重启标识
					UciRet = switch_to_routermode();
					if(0 != UciRet)
					{
						DBGPRINT(DEBUG_ERROR, "ERROR! switch_to_routermode fail!\n");
						return -1;
					}
					getIPNum = 0;
				}
				else
				{
					DBGPRINT(DEBUG_TRACE, "==>greenpluginorder is [%s], not switch to router mode, even get WAN IP time out !!!!\n", szGreenPluginOrder);
				}
			}
			else
			{
				DBGPRINT(DEBUG_TRACE, "==>not the first time power on or reboot, not switch work mode do nothing !!!\n");
			}
		}
		//enQueue(&event_q, EVENT_START_IF6);
	}
	else
	{
		while(1 != GetNTPSync() && NTPSyncCount < 10)
		{
			//为解决广东移动由于时间未同步，上报的时间戮不对导致平台上线不成功。时间未同步次数超过最大之后，不再判断直接往下走。
			NTPSyncCount++;
			DBGPRINT(DEBUG_TRACE, "the system time is not sync !!!, wait here, check retry = %d\n", 10 - NTPSyncCount);
			sleep(2);
		}
    	enQueue(&event_q, EVENT_START);
	}
	DBGPRINT(DEBUG_TRACE, "==>QLINK_BUTTON_GPIO : %d\n", QLINK_BUTTON_GPIO);

//TW的软件不采用按键触发andlink快连，而是采用repeater模式用户未配置过触发快连
#ifndef TW_SET_UCICFG
    hook_gpio(QLINK_BUTTON_GPIO);
    signal(SIGUSR1, signal_handler);
    signal(SIGUSR2, signal_handler);
#endif
    while(1){
        usleep(100*1000);//sleep 100ms
    }

    return 0;

}

