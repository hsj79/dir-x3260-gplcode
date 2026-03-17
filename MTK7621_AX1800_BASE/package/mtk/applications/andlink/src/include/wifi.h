#ifndef __WIFI_H__
#define __WIFI_H__

#include "al_types.h"
#include <linux/types.h>
#include <sys/ioctl.h>
#include <net/ethernet.h>
#include <netdb.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
//#include <linux/if.h> /*for ifconfg*/
#include <time.h>
#include <sys/time.h>
#include <sys/select.h>
#include <utils.h>
#include <sys/socket.h>
#include <linux/sockios.h> /*for net status mask */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "iwlib.h"/*wirelesss extension*/
#include "wireless.h"
#include "wireless_copy.h"
#include "priv_netlink.h"
#include "ra_ioctl.h"//switch
#include <stdbool.h>
#define MAX_IP_LEN 16 /*maximum length of ip address, xxx.xxx.xxx.xxx*/
#define MAX_DEVICE_TYPE_LEN 10  /*30103*/

/*这个宏用于if6的测试，if6的平台有一些不符合规范的行为，测试时打开这个宏*/
//#define ANDLINK_IF6_TEST

#define MAX_INF_NUM  16 /* maximum interface number of device */
#define MAX_SSID_LEN 32
#define MAX_MAC_LEN  6
#define MAX_INF_LEN  10 /* maximum length of interface name */
#define MAX_INF_NAME_LEN 10 /*maximum length of interface name */

#define MAX_PWD_LEN  64
#define MAX_CMD_LEN  64/* max iwpriv command length */
#define MAC_ADDR_LEN 6 /* max length of the mac addr */

#define PWD_LEN 100
#define BUF_LEN 1024
#define IP_LEN 32
#define CMD_DELAY 20
#define WPS_PIN_LEN 8
#define MAX_TIMER_TASK 32
/* OS */
#define OPEN_WRT 1 /*1: enable, 0: disable*/
#define LINUX 0 /*1: enable, 0: disable*/
/* CHIP_SET */ 
//MT7612 is defined in Makefile
//MT7603 is defined in Makefile


#define MAX_PAYLOAD  2048

#define MAX_FILTER_NUM   32    /* max mac filter entry count */
#define FILTER_ITEM_LEN (64+1) /* mac length of each mac filter entry, including comma ',' */
#define MAC_LENGTH_WITH_COLON   20    /* mac  length,  including comma ','*/
#define NAME_LENGTH   32

#define MAX_ASSOC_NUM 32 /* the max number of STAs that AP allowed to connect */
#define PRINT_MAC_ADDR(arr) arr[0],arr[1],arr[2],arr[3],arr[4],arr[5]

#define MAX_APCLI_NUM                2

#define HOSTNAME_LEN 32

#define AIR_MONITOR_DUR_TIME     200/*ms*/

#define RTPRIV_IOCTL_SHOW  (0x8BE0 + 0x11) /* get private iotcl interface info */
#define RTPRIV_IOCTL_SET   (0x8BE0 + 0x02) /* set private iotcl interface info */
#define RTPRIV_IOCTL_EXT   (0x8BE0 + 0x0E) 
#define RTPRIV_IOCTL_GET_MAC_TABLE (0x8BE0 + 0x0F)
#define OID_ANDLINK_EVENT   0x2766 /* 10086 */
#define OID_ANDLINK_POLL    0x2767
#define OID_ANDLINK_STAINFO 0x2768
#define OID_ANDLINK_UPLINK    0x2769
#define OID_ANDLINK_STACOUNTINFO    0x276a
#define OID_ANDLINK_HOSTNAME_IP     0x276b


#define RADIO_COUNT 2

#define CONF_COUNT 2

#define OID_ANDLINK_SET_AIRMODE (0x1280 | 0x8000)
#define OID_ANDLINK_GET_AIRMODE 0x1281


#define TASK_PERIOD 1
#define INF_DOWN 0
#define INF_UP   1
#define PRINT_MAC(addr)	addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]
#define PRINTMAC_DBG(addr) "%02x:%02x:%02x:%02x:%02x:%02x\n",addr[0],addr[1],addr[2],addr[3],addr[4],addr[5]
#define PRINTMAC(addr) "%02x:%02x:%02x:%02x:%02x:%02x",addr[0],addr[1],addr[2],addr[3],addr[4],addr[5]
#define PRINTMAC_V2(addr) "%02x%02x%02x%02x%02x%02x",addr[0],addr[1],addr[2],addr[3],addr[4],addr[5]
#define IS_VALID_MAC(addr) ((addr[0] == 0 && addr[1] == 0 && addr[2] == 0 && addr[3] == 0 && addr[4] == 0 && addr[5] == 0) ? 0: 1)
#define IS_GOOD_IP(IP)	(IP!= 0)
#define IS_MULTICAST_IP(IP)	(((u32)(IP) & 0xf0000000) == 0xe0000000)


#if OPEN_WRT
#if 0
#if MT7612
#define DAT_FILE_7612 "/etc/wireless/mt7612e/mt7612e.dat"
#endif
#if MT7603
#define DAT_FILE_7603 "/etc/wireless/mt7603e/mt7603e.dat"
#endif
#if MT7620
#define DAT_FILE_7620 "/etc/wireless/mt7620/mt7620.dat"
#endif
#if MT7628
#define DAT_FILE_7628 "/etc/wireless/mt7628/mt7628.dat"
#endif

#if MT7663
#if DMT7663_IF_CARD == 1
    #define DAT_FILE_7663 "/etc/wireless/mt7663/mt7663.1.dat"
#elif DMT7663_IF_CARD == 2
    #define DAT_FILE_7663 "/etc/wireless/mt7663/mt7663.2.dat"
#endif
#endif
#endif
#endif/*OPEN_WRT*/

#define _PATH_PROCNET_DEV               "/proc/net/dev"
#define _PATH_PROCNET_IFINET6           "/proc/net/if_inet6"

#ifndef IFNAMSIZ
#define IFNAMSIZ 16
#endif

#ifdef TW_SET_UCICFG
#define INDEX_BASE_2G 0

#define INDEX_BASE_5G 4

#endif

static const char *const ss_fmt[] = {
    "%n%llu%lu%lu%lu%lu%n%n%n%llu%lu%lu%lu%lu%lu",
    "%llu%llu%lu%lu%lu%lu%n%n%llu%llu%lu%lu%lu%lu%lu",
    "%llu%llu%lu%lu%lu%lu%lu%lu%llu%llu%lu%lu%lu%lu%lu%lu"
};

#define isZeroMacAddr(addr)    (!(addr[0] | addr[1] | addr[2] | addr[3] | addr[4] | addr[5]))

void (*cb_wifi_roaming)(void *);//call_back for roaming;

/* interface band enumeration
    DO NOT CHANGE, the value same with driver setting
*/
enum __wifi_band {
    ETHMODE,
    BAND_5G = 1,
    BAND_24G,
    BAND_ALL
};
enum __wifi_bw {
    BW_20M = 0,
    BW_40M,
    BW_AUTO_20M40M,
    BW_AUTO_20M40M80M
};

enum __wifi_mode {
    AP_MODE = 1,
    STA_MODE,
    SOFT_AP_MODE
};

/* periodic execute task related */
typedef void (*timeout_handler)(void *arg);
struct os_time {
    u64 sec;
    s64 usec;
};

struct wifi_task {
    u32    counter;
    struct os_time timeout;
    timeout_handler handler;
    void *arg;/* handler argument */
};

#define WLAN_APPLY 0
#define GUEST_APPLY 1

/*
structures for mac table
*/
typedef union _MACHTTRANSMIT_SETTING {
    struct {
        USHORT MCS:7;    /* MCS */
        USHORT BW:1;    /*channel bandwidth 20MHz or 40 MHz */
        USHORT ShortGI:1;
        USHORT STBC:2;    /*SPACE */
        USHORT rsv:3;
        USHORT MODE:2;    /* Use definition MODE_xxx. */
    } field;
    USHORT word;
} MACHTTRANSMIT_SETTING, *PMACHTTRANSMIT_SETTING;

typedef struct _RT_802_11_MAC_ENTRY {
    u8 ApIdx;
    u8 Addr[MAC_ADDR_LEN];
    u8 Aid;
    u8 Psm;        /* 0:PWR_ACTIVE, 1:PWR_SAVE */
    u8 MimoPs;        /* 0:MMPS_STATIC, 1:MMPS_DYNAMIC, 3:MMPS_Enabled */
    s8 AvgRssi0;
    s8 AvgRssi1;
    s8 AvgRssi2;
    s8 RSSI;//per avage rssi
    s32 SumRssi;//nums of times avag rssi
    u32 ConnectedTime;
    MACHTTRANSMIT_SETTING TxRate;
    u32 LastRxRate;

    s16 StreamSnr[3];            /* BF SNR from RXWI. Units=0.25 dB. 22 dB offset removed */
    s16 SoundingRespSnr[3];    /* SNR from Sounding Response. Units=0.25 dB. 22 dB offset removed */
    u8 is_low_qos_report;//roaming detected low rssi < thre_rssi report, important should be clear
} RT_802_11_MAC_ENTRY, *PRT_802_11_MAC_ENTRY;

typedef struct _RT_802_11_MAC_TABLE {
    ULONG Num;
    RT_802_11_MAC_ENTRY Entry[MAX_ASSOC_NUM];
} RT_802_11_MAC_TABLE, *PRT_802_11_MAC_TABLE;

struct _low_qos {
    s8 pkt_loss;/*default 10%*/
    s8 retry_ratio;/*default 10%*/
    u16 xindex;/*extend for vender*/
};

//enable/disable SoftAP
struct softap_control {
    bool enable; //0:disable, 1:enable
    u32 timeout; //in second
    u8 default_ip[MAX_IP_LEN];
    u8 device_type[MAX_DEVICE_TYPE_LEN];
    struct os_time enable_time;
};

/*if5 v1.3.2 add timertask*/
struct timer_task_infos {
    s8 Operation[16+1];
    s8 TaskId[32+1];
    s8 Action[16+1];
    int Week;
    int Enable;
    int Index;
    long TimeOffset;
    long TimeOffset2;
};
/*if5 query task infos struct*/
struct query_task_infos{
    int tsk_cnt;
    struct timer_task_infos tsk_infos[MAX_TIMER_TASK];
};

/*if5 v1.3.2 add devicelimit*/
struct device_limit_item{
    char *devicemac;
    char *rx_rate;
    char *tx_rate;
};

struct device_limit{
    int cnt;
    struct device_limit_item *device;
};

/*query*/
struct all_devlimit_item{
    unsigned char devicemac[MAC_ADDR_LEN];
    char rx_rate[16];
	char rx_rate_float[32];
    char tx_rate[16];
	char tx_rate_float[32];
    time_t update_time;/*update time*/
};

struct all_device_limit{
    pthread_mutex_t lock;
    int cnt;
    struct all_devlimit_item device[MAX_ASSOC_NUM * 3];
};


/*
inform low quality STA's info
send and get use the same structure
*/
struct roaming_result {
    s8 eventype[MAX_CMD_LEN];
    u8 MacAddress[MAX_MAC_LEN];
};
struct roaming_lowquality {
    u8 MacAddress[MAX_MAC_LEN];
    u8 Radio;
    s8 RSSI;
    u8 Channel;
    u8 FrequencyWidth[16];/*eg: 80M*/
    struct _low_qos LowQOS;
    u8 air_monitor_enable;//air mode enable flage: 0:disable, 1:enbale
    u8 air_monitor_result;//0: not request 1: request
    u64 air_monitor_stime;//air mode start time
    u64 send_result_time;//sent result start time
};
struct gw_cmd_roaming_lowquality {
    u8 cnt;
    struct roaming_lowquality infos[MAX_ASSOC_NUM];
};

struct blacklist_item {
    u8  MacAddress[MAX_MAC_LEN];
    u64 time;/*create time added into black list*/
    u8 enable;/*0: diable, 1: enable*/
};

struct blacklist_entry {
    u8 cnt;
    struct blacklist_item item[MAX_ASSOC_NUM];//only one can roaming
};
/* 
    interface information 
*/
typedef struct {
    u8 index; /* gateway allocated an unique number */
    u8 enabled;/* interface down(0) or up(1) */
    u8 band;
    u8 isSTA;/* 1: STA to connect gateway, 0: AP */
    u8 is_mbss;
    u8 connected;/*1: apcli connected to root ap*/
    u8 channel;
    s8 inf_name[MAX_INF_LEN];/* for iwpriv use, should be unique */
    s8 ssid[MAX_SSID_LEN];
    u8 mac[MAX_MAC_LEN];
    
    u8 maxAssocNum;/* max clinet count allowed to connect */
    u8 txpower;/* 0 to 100*/
    u8 hide_ssid;/* 1: hide ssid, 0:broadcast ssid */
    u8 ledOn; /* 1:on, 0:off */
    
    u8 securityMode;
    s8 passwd[MAX_PWD_LEN];
    
    u64 allBytesSend;
    u64 allBytesRecv;
    u64 allPktsSend;
    u64 allPktsRecv;
    u64 allErrsSend;
    u64 allErrsRecv;
    u64 allDiscSend; /* the total discarded packets while sending */
    u64 allDiscRecv;

    u64 Send_bytes_per_sec;
    u64 Recv_bytes_per_sec;
    u64 Send_Pkts_per_sec;
    u64 Recv_Pkts_per_sec;

    u8 mac_filter; /* enable(1) or disable(0) mac filter */
    u8 mac_policy; /* current mac filter policy */
    s8 mac_entries[MAX_FILTER_NUM * FILTER_ITEM_LEN + 1];/* mac filter entries string */

    /*AP1 role, STAs originally connected to it*/
    RT_802_11_MAC_TABLE    mac_table;
    struct blacklist_entry blk_list;/* add MAC into it when kick out for roaming*/

    /*AP2 role, candidate*/
    u8 isRoaming;/* 1: handle roaming task now, do not receive new 7.3.9.1 roaming task*/
    s8 ipv4[16];
    u64 roam_time;/*time send 7.2.9.2 roaming request*/
    struct gw_cmd_roaming_lowquality roaming_list;/* store roaming task from 7.3.9.1 package*/
}iface;

/* wifi_table status enumeration */
enum __wifi_tbl_stat {
    TBLSTAT_INIT,
    TBLSTAT_INF_POLL,
    TBLSTAT_POLL_DONE,
    TBLSTAT_READY,
    TBLSTAT_CONNECTING,
    TBLSTAT_RE_CONNECTING,
    TBLSTA_SOFT_AP,
    TBLSTAT_INVALID
};

/* Enum encrypt */
typedef enum __encrypt{
    OPEN=1,
    WEP,
    WEP_128,
    WPAPSK,
    WPAPSK2,
    MIXED_WPAPSK2
}Encrypt;

//#GateWay connect info Struct#
typedef struct _apcli_conn_info{
    s8 br_name[MAX_SSID_LEN];
    s8 ssid[MAX_SSID_LEN];
    u8 keyidx;//only for wep keyidx
    s8 pwd[PWD_LEN];
    Encrypt encrypt;
    iface *pconn_ifn;
    u8 channel;
    u8 Count;
    void *presult;
    u8 b_qlink;//1: qlink, 0:mlink, 2:reconnected
}Apcli_Conn_Info,*pApcli_Conn_Info;

//#Ap config info Struct#
enum __wifi_WPS_MODE{
    WPS_PIN_MODE=1,
    WPS_PBC_MODE=2
};

typedef struct _wps_conf_info{
    u8 WscV2Support;//0:V1; 1: v2 not support WEP , WPA/WPAPSK-TKIP
    u8 WscMode;
    u8 WscConfMode;
    u8 WscConfStatus;
    s8 WscPinCode[WPS_PIN_LEN];
    u8 WscGetConf;
    void *presult;
}Wps_Conf_Info,*pWps_Conf_Info;

typedef struct _gw_cmd_wps_set{
    u8 Radio;
    u8 cnt;
    Wps_Conf_Info wps_param_set_2g;
    Wps_Conf_Info wps_param_set_5g;
}Gw_cmd_wps_set,*pGw_cmd_wps_set;



struct _roam_conf_info{
    u8 roam_switch;     /* 1:on, 0:off */
    s8 lowRssi2G;
    s8 lowRssi5G;
    struct _low_qos LowQOS;
    u32 DetectPeriod;/*default 30000 ms*/
    u8 RSSICheckDelta; /*default 30 dbm*/
    u32 DismissTime;/*default 5000 ms*/
    u8 isRoaming;
};

struct _roam_result{
    u8 req_resp;//start check sta result;
    s8 eventType[MAX_CMD_LEN];//"STA_ONLINE"/"STA_REFUSED"
    u8 MacAddr[MAX_MAC_LEN];//Roaming Result STA ADDR    
};


enum __wifi_err_code {
    WFERR_SUCCESS = 0,
    WFERR_NORMAL = 1,
    WFERR_NOT_INIT,       /* wifi did not initialized yet */
    WFERR_DUPLICATED_INF, /* the interface name already exist in wifi table*/
    WFERR_NO_INF,         /* can not init wifi table if no interface setting */
    WFERR_SOCK_CREATE,    /* create socket failed */
    WFERR_SOCK_BIND,    /* bind socket failed */
    WFERR_INVALID_PARAM,  /* specify a invalid parameter */
    WFERR_IOCTL_FAIL, /* ioctl command return error */
    WFERR_MEMORY /* something wrong with memory */
};
enum __wifi_conn_status {
    CONN_FAIL=0,                /* WIFI Connect fail*/
    CONN_SUCCESS,       /* wifi connect success */
    CONN_ING
};

enum Status {
    SUCCESS = 0,
    FAILURE = 1
};

enum __wifi_security_mode {
    SECMODE_NONE = 1,
    SECMODE_WEP_64,
    SECMODE_WEP_128,
    SECMODE_WPA_PERSONAL,
    SECMODE_WPA2_PERSONAL,
    SECMODE_MIXED_WPAPSK2
};


struct user_net_device_stats {
    unsigned long long rx_packets;    /* total packets received       */
    unsigned long long tx_packets;    /* total packets transmitted    */
    unsigned long long rx_bytes;    /* total bytes received         */
    unsigned long long tx_bytes;    /* total bytes transmitted      */
    unsigned long rx_errors;    /* bad packets received         */
    unsigned long tx_errors;    /* packet transmit problems     */
    unsigned long rx_dropped;    /* no space in linux buffers    */
    unsigned long tx_dropped;    /* no space available in linux  */
    unsigned long rx_multicast;    /* multicast packets received   */
    unsigned long rx_compressed;
    unsigned long tx_compressed;
    unsigned long collisions;

    /* detailed rx_errors: */
    unsigned long rx_length_errors;
    unsigned long rx_over_errors;    /* receiver ring buff overflow  */
    unsigned long rx_crc_errors;    /* recved pkt with crc error    */
    unsigned long rx_frame_errors;    /* recv'd frame alignment error */
    unsigned long rx_fifo_errors;    /* recv'r fifo overrun          */
    unsigned long rx_missed_errors;    /* receiver missed packet     */
    /* detailed tx_errors */
    unsigned long tx_aborted_errors;
    unsigned long tx_carrier_errors;
    unsigned long tx_fifo_errors;
    unsigned long tx_heartbeat_errors;
    unsigned long tx_window_errors;
};

typedef struct interface {
    struct interface *next, *prev;
    char name[IFNAMSIZ];                    /* interface name        */
    short type;                             /* if type               */
    short flags;                            /* various flags         */
    int metric;                             /* routing metric        */
    int mtu;                                /* MTU value             */
    int tx_queue_len;                       /* transmit queue length */
    struct ifmap map;                       /* hardware setup        */
    struct sockaddr addr;                   /* IP address            */
    struct sockaddr dstaddr;                /* P-P IP address        */
    struct sockaddr broadaddr;              /* IP broadcast address  */
    struct sockaddr netmask;                /* IP network mask       */
    int has_ip;
    char hwaddr[32];                        /* HW address            */
    int statistics_valid;
    struct user_net_device_stats stats;     /* statistics            */
    int keepalive;                          /* keepalive value for SLIP */
    int outfill;                            /* outfill value for SLIP */
}ifconf_inf_proc;


/* Helper macros for handling struct os_time */
#define os_time_before(a, b) \
    ((a)->sec < (b)->sec || \
     ((a)->sec == (b)->sec && (a)->usec < (b)->usec))

#define os_time_sub(a, b, res) do { \
    (res)->sec = (a)->sec - (b)->sec; \
    (res)->usec = (a)->usec - (b)->usec; \
    if ((res)->usec < 0) { \
        (res)->sec--; \
        (res)->usec += 1000000; \
    } \
} while (0)

enum gw_action {
    ACTION_GET_CLI_MAC = 0,//0
    ACTION_PARAM_SET,// 1
    ACTION_PARAM_GET,// 2
    ACTION_WIFI_ONOFF,// 3
    ACTION_WIFI_POWER,// 4
    ACTION_BLACK_WHITE_LIST,// 5
    ACTION_UPLINK_STATUS,// 6
    ACTION_STA_INFO,// 7
    ACTION_WIFI_STATS,// 8
    ACTION_LINK,// 9
    ACTION_MLINK,//10
    ACTION_WPS_SET,//11
    ACTION_REBOOT,
    ACTION_LED_CTRL,
    ACTION_DEVICE_LIMIT,
    ACTION_DEVICE_LIMIT_GET,
    ACTION_TIMER_TASK_REQUEST,
    ACTION_TIMER_TASK_GET,
    ACTION_ROAM_SETTING_GET,
    ACTION_ROAM_SETTING_SET,
    ACTION_GET_ROAM_LOWQUALITYS,
    ACTION_ROAM_REQUEST,
    ACTION_ROAM_RESPONSE,
    ACTION_ROAM_RESULT,
    ACTION_SOFTAP,

    //temporarily add
    ACTION_INFORM_ROAMING_DETECT,
    ACTION_INFORM_ROAMING_RESULT,
    ACTION_INFORM_ROAMING_REQUEST,
    ACTION_FIRMWARE_UPGRADE

};

struct config_param {
    u8 Radio;
    u8 Index; /* gateway allocated an unique number */
    u8 Enable;/* interface down(0) or up(1) */
    s8 SSID[MAX_SSID_LEN];
    u8 TransmitPower;/* 0 to 100*/
    u8 Channel;
    u8 SecurityMode;
    s8 Pwd[MAX_PWD_LEN];
    u8 MaxAssociateNum;/* max clinet count allowed to connect */
    u8 SSIDAdvertisementEnabled;/* 1: hide ssid, 0:broadcast ssid */
};

struct gw_cmd_param_set {
    u8 cnt; /* configuration count */
    struct config_param config[MAX_INF_NUM];
};

struct gw_cmd_param_get {
    u8 cnt; /* configuration count */
    u8 MacFilterEnable; /* enable(1) or disable(0) mac filter */
    u8 MacFilterPolicy; /* current mac filter policy */
    s8 MacFilterEntries[MAX_FILTER_NUM * FILTER_ITEM_LEN + 1];
    u8 LEDOnOff; /* 1:on, 0:off */
    u8 RoamingSwitch;
    s8 LowRSSI2G;
    s8 LowRSSI5G;
    u32 uptime;
    struct config_param config[MAX_INF_NUM];
};

struct gw_cmd_wifi_onoff {
    u8 Radio;
    u8 Enable;
    u8 Index;
};

struct gw_cmd_wifi_power {
    u8 Radio;
    u8 TransmitPower;
};

struct gw_cmd_black_white_list {
    u8 MacFilterEnable; /* enable(1) or disable(0) mac filter */
    u8 MacFilterPolicy; /* current mac filter policy */
    s8 MacFilterEntries[MAX_FILTER_NUM * FILTER_ITEM_LEN + 1];
};
struct gw_low_qos_set {
    u8 pkt_loss;/*default 10%*/
    u8 retry_ratio;/*default 10%*/
    u16 xindex;/*extend for vender*/
};

struct gw_cmd_roaming_set {
    u8 RoamingSwitch;
    s8 LowRSSI2G;
    s8 LowRSSI5G;
    struct gw_low_qos_set LowQOS;
    u32 DetectPeriod;/*default 30000 ms*/
    u8 RSSICheckDelta; /*default 30 dbm*/
    u32 DismissTime;/*default 5000 ms*/
};

enum uplink_type{
    WLAN=0,
    ETH
};

struct gw_cmd_uplink_status {
    u8 uplinktype;
    u8 mac[MAX_MAC_LEN];
    u8 Radio;
    s8 SSID[MAX_SSID_LEN];
    u8 Channel;
    s8 Noise;
    s8 SNR;
    s8 RSSI;
    u16 TxRate;/* Mbps */
    u16 RxRate;/* Mbps */
    l32 TxRate_rt;/*v2.5 */
    l32 RxRate_rt;/*v2.5*/
};

struct sta_info_item {
    u8 MacAddress[MAX_MAC_LEN];
    u8 VMacAddress[MAX_MAC_LEN];
    u8 Radio;
    u8 SSID[MAX_SSID_LEN];
    s8 RSSI;
    u32 UpTime;
    u16 TxRate;/* Mbps */
    u16 RxRate;/* Mbps */
    l32 TxRate_rt;
    l32 RxRate_rt;
    u32 IpAddr;/*IPADDR*/
    s8 HostName[HOSTNAME_LEN];/*STA HOSTNAME*/
};

struct gw_cmd_sta_info {
    u16 cnt;/* station counts*/
    u16 rept_cnt;/*rept_info count*/
    pthread_mutex_t lock;
    struct sta_info_item infos[MAX_ASSOC_NUM * 2];
    struct sta_info_item reptinfos[MAX_ASSOC_NUM * 2];
};
/*use for air moniter mode*/
struct mix_peer_parameter {
    UCHAR channel;
    UCHAR center_channel;
    UCHAR bw;
    UCHAR ch_offset;
    UCHAR mac_addr[MAC_ADDR_LEN];
    USHORT duration;/*listen time*/
};
struct statistic {
    s8 inf_name[MAX_SSID_LEN];
    u8 Radio;
    u8 Index; /* gateway allocated an unique number */
    s8 SSID[MAX_SSID_LEN];
    u64 TotalBytesSent;
    u64 TotalBytesReceived;
    u64 TotalPacketsSent;
    u64 TotalPacketsReceived;
    u64 ErrorSent;
    u64 ErrorReceived;
    u64 DiscardPacketsSent; 
    u64 DiscardPacketsReceived;
};

struct gw_cmd_wifi_stats {
    u8 cnt; /* interface count */
    struct statistic stats[MAX_INF_NUM];
};

/*all device limite array*/
struct all_dev_limit_item{
    u8 mac[MAC_ADDR_LEN];
    float rx_rate;
    float tx_rate;
};

struct gw_cmd_all_devlimit {
    u8 cnt; /*DEV count */
    struct all_dev_limit_item device[MAX_ASSOC_NUM * 3];
};


int macaddr2elink(char inmac[], char outmac[]);

/*
settings for roaming settings get and set
*/
struct gw_cmd_roaming_settings {
    u8 RoamingSwitch;
    s8 LowRSSI2G;
    s8 LowRSSI5G;
    struct _low_qos LowQOS;
    u8 RSSICheckDelta; /*default 30 dbm*/
    u32 DetectPeriod;/*default 30000 ms*/
    u32 DismissTime;/*default 5000 ms*/
};

typedef struct __gw_cmd {
    enum gw_action Action;
    void (*call_back)(void *);
    void(*call_back2)(void *);
    //void (*link_call_back)(void *);
    void *cb_arg;
    void *coap_response_result;
    union {
        u8 cli_mac[MAX_MAC_LEN*2+1];              /* ACTION_GET_CLI_MAC */
        u8 sta_mac[MAX_MAC_LEN];                  /* ACTION_ROAM_RESPONSE */
        struct gw_cmd_param_set        param_set; /* ACTION_PARAM_SET */
        struct gw_cmd_param_get        param_get; /* ACTION_PARAM_GET */
        struct gw_cmd_wifi_onoff       wifi_onoff;/* ACTION_WIFI_ONOFF */
        struct gw_cmd_wifi_power       wifi_power;/* ACTION_WIFI_POWER */
        struct gw_cmd_black_white_list blackwhite;/* ACTION_BLACK_WHITE_LIST */
        struct gw_cmd_roaming_set      roaming;   /* ACTION_ROAM_SETTING_SET */
        struct gw_cmd_uplink_status    uplink;    /* ACTION_UPLINK_STATUS */
        struct gw_cmd_sta_info         sta_info;  /* ACTION_STA_INFO */
        struct gw_cmd_wifi_stats       wifi_stats;/* ACTION_WIFI_STATS */
        struct gw_cmd_all_devlimit     all_devlimite;/*ACTION_DEVICE_LIMIT_GET*/
        struct _gw_cmd_wps_set         param_wps_set;/*set wps param*/
        Apcli_Conn_Info                link_param;/*link parameter*/
        u8 wps_radio;/*ACTION_WPS_SET*/
        s8 reboot_cmd[MAX_CMD_LEN];/*ACTION_REBOOT*/
        u8 ledOn;/*ACTION_LED_CTRL*/
        struct gw_cmd_roaming_settings   roam_setting;/*ACTION_ROAM_SETTING_GET/ACTION_ROAM_SETTING_SET*/
        struct gw_cmd_roaming_lowquality low_stas;/*ACTION_ROAM_LOWQUALITY*/
        struct roaming_lowquality        roam_request;/*ACTION_ROAM_REQUEST*/
        struct roaming_result            roam_result;/*ACTION_ROAM_RESULT*/
        struct timer_task_infos timertask;/*ACTION_TIMER_TASK_REQUEST*/        
        struct device_limit devicelimit;/*ACTION_DEVICE_LIMIT*/
        struct all_device_limit alldevicelimit;/*ACTION_DEVICE_LIMIT_GET*/
        struct query_task_infos alltaskinfos;/*ACTION_TIMER_TASK_GET*/
        struct softap_control            softap_control;
    } data;
    u8 result;/* 0: success, other: fail */
} gw_cmd;

/* Command Queue */
typedef gw_cmd ElemType;
typedef struct __QNode {
    ElemType *elem;
    struct __QNode *next;
}QNode, *pQNode;

typedef struct __entry {
    pthread_mutex_t lock;
    pQNode front, tail;
}cmdQueue, *pQueue;

/* Driver Event Report */
struct wifi_event_inf_poll {
    u8 channel;
};
struct wifi_event_inf_stats {
    u64 BytesSent;
    u64 BytesReceived;
    u64 PacketsSent;
    u64 PacketsReceived;
    u64 ErrorSent;
    u64 ErrorReceived;
    u64 DropPacketsSent; 
    u64 DropPacketsReceived;
};
struct wifi_ioctl_up_link {
    u8 mac[MAX_MAC_LEN];
    u8 Radio;
    s8 SSID[MAX_SSID_LEN];
    u8 Channel;
    s8 Noise;
    s8 SNR;
    s8 RSSI;
    u16 TxRate;/* Mbps */
    u16 RxRate;/* Mbps */
    l32 RxRate_rt;/*Mbps*/
    l32 TxRate_rt;/*Mbps*/
};
struct wifi_ioctl_sta_info {
    u8  sta_cnt;
    struct {
        u8  MacAddress[MAX_MAC_LEN];
        u8  VMacAddr[MAX_MAC_LEN];
        s8  RSSI;
        u64 UpTime;
        l32 TxRate;/* Mbps */
        l32 RxRate;/* Mbps */
        l32 RxRate_rt;
        l32 TxRate_rt;
    } item[MAX_ASSOC_NUM];
    u8  rept_sta_cnt;
    struct {
        u8  MacAddress[MAX_MAC_LEN];
        u8  VMacAddr[MAX_MAC_LEN];
        s8  RSSI;
        u64 UpTime;
        l32 TxRate;/* Mbps */
        l32 RxRate;/* Mbps */
        l32 RxRate_rt;
        l32 TxRate_rt;
    } rept_item[MAX_ASSOC_NUM];
};

struct wifi_ioctl_hostname_ip {
    u8  sta_cnt;
    struct {
        u8  MacAddress[MAX_MAC_LEN];
        u32	IpAddr;	/* In network order */
        s8 HostName[HOSTNAME_LEN];/*sta hostname*/
    } item[MAX_ASSOC_NUM];
    u8  rept_sta_cnt;
    struct {
        u8  MacAddress[MAX_MAC_LEN];
        u32	IpAddr;	/* In network order */
        s8 HostName[HOSTNAME_LEN];/*sta hostname*/
    } rept_item[MAX_ASSOC_NUM];
};


/*
*this struct is for app poll stacount infos per station,
*more details about this struct, may be multi-line
*/
struct wifi_ioctl_sta_cnt_node {
    unsigned char macaddr[MAC_ADDR_LEN];/*sta mac address*/
    //unsigned short aid;/*aid of wdev*/
    //unsigned long tx_packets;/*total tx packets get from driver*/
    //unsigned long rx_packets;/*total rx packets get from driver*/
    unsigned long tx_bytes;/*total tx bytes get from driver*/
    unsigned long rx_bytes;/*total rx bytes get from driver*/
    //unsigned long tx_rt_rates;/*tx_rt_rates = deta_tx_bytes/deta_time*/
    //unsigned long rx_rt_rates;/*rx_rt_rates = deta_rx_bytes/deta_time*/
};

/*
*this struct is for total stations by band,
*more details about this struct, may be multi-line
*/
struct wifi_ioctl_stations_cnt_infos {
    unsigned short sta_cnt;/*statons count*/
    unsigned short deta_time;/*deta time */
    struct wifi_ioctl_sta_cnt_node sta_cnt_node[MAX_ASSOC_NUM * 4];
};

/*
*this struct is for Statistics stations count infos 
*of all bands, more details about this struct, may be multi-line
*/
struct all_sta_cnt_infos {
    unsigned short sta_cnt;/*statons count*/
    unsigned short deta_time;/*deta time */
    pthread_mutex_t lock;/*spin lock*/
    struct {
        unsigned long tx_bytes;/*total tx bytes get from driver*/
        unsigned long rx_bytes;/*total rx bytes get from driver*/
        unsigned long tx_rt_rates;/*tx_rt_rates = deta_tx_bytes/deta_time*/
        unsigned long rx_rt_rates;/*rx_rt_rates = deta_rx_bytes/deta_time*/
    }sta_node_cnt_infos[MAX_ASSOC_NUM * 8];
};

enum wifi_event_type {
    EVENTTYPE_INF_POLL = 1, /* Get interface basic info */
    EVENTTYPE_UPLINK_INFO,  /* Get uplink (ApCli) status */
    EVENTTYPE_INF_STATS,    /* Get interface statistics */
    EVENTTYPE_AIR_REPORT,   /* Get STA's monitor report */
};

struct wifi_event {
    u8 type;
    s8 inf_name[MAX_INF_LEN];
    u8 MAC[MAX_MAC_LEN];
    s8 SSID[MAX_SSID_LEN];
    union {
        struct wifi_event_inf_poll  poll;
        struct wifi_event_inf_stats inf_stats;
    } data;
};

/* 
    the root entry of wifi information 
*/
typedef struct {
    u8 initialized; /* 0: not yet, 1: initialized */
    u8 state;       /* enum __wifi_tbl_stat */
    u8 infCnt;      /* interface count */
    
    iface inf[MAX_INF_NUM];
    s32   skfd;     /* ioctl and netlink use it */
    Apcli_Conn_Info apcli_conn_inf;/*connect info*/
    Gw_cmd_wps_set gw_cmd_wps_param;/*wps config info*/
    struct _roam_conf_info roam_conf_info;/*roaming configuration information*/
    struct _roam_result roam_result_info;/*roaming result infotmation*/
    struct all_sta_cnt_infos all_sta_cnt_infos;/*all sta info*/
    cmdQueue cmdQ;
    pthread_t thr;  /* wifi event handling thread */
    struct wifi_task task; /* periodic execute task */
    struct softap_control            softap_control;
    struct all_device_limit     alldevlimit;
    char datpath24G[128];
    char datpath5G[128];
    char br_name[32];/*bridge name*/
    char *platform;
    char *crontabfile;
} wifi_table;

s8 netlink_event_handle(s32 fd, wifi_table *table);
s8 wifi_table_init(wifi_table *table);
s8 wifi_add_interface(char *ifName, wifi_table *table, u8 issta);
s8 wifi_start(wifi_table *table);
s8 wifi_stop(wifi_table *table);
void wifi_reboot(void);
s8 wifi_inf_polling(wifi_table *table, iface *inf);

s8 Wifi_Ioctl_Set_SSID(s32 skfd,iface *pinf, char* pssid);
s8 Wifi_Ioctl_Set_SecurtyMode(s32 skfd,iface *pinf, struct config_param *pconfig_info);
s8 wifi_support_5g(wifi_table *table);
s8 wifi_set_security_mode(wifi_table *table, iface *inf, u8 mode, char *pwd);
s8 wifi_set_max_assoc_num(wifi_table *table, iface *inf, u8 num);
s8 wifi_set_tx_power(wifi_table *table, iface *inf, u8 num);
s8 wifi_set_hide_ssid(wifi_table *table, iface *inf, u8 hide);
s8 wifi_set_interface_downup(iface *inf, u8 downup);
s8 wifi_set_led_onoff(iface *inf, u8 on);
s8 wifi_set_black_white_list(wifi_table *table, iface *inf, u8 enable, u8 policy, char *entries);
s8 wifi_set_channel_selection(wifi_table *table, iface *inf);
s8 wifi_get_inf_stat(wifi_table *table, iface *inf);
s8 wifi_if_readlist_proc(wifi_table *table, struct gw_cmd_wifi_stats * wifi_stats);
s8 wifi_get_uplink(wifi_table *table, iface *inf, struct gw_cmd_uplink_status *uplink_status );
s8 iw_wifi_get_uplink(wifi_table *table, iface *inf, struct gw_cmd_uplink_status *uplink_status);
s8 wifi_get_uplink_rt_rate(wifi_table *table, l32 *uplink_txrate_rt, l32 *uplink_rxrate_rt);
s8 iw_Eth_get_uplink(wifi_table *table, struct gw_cmd_uplink_status *uplink_status);
s8 wifi_get_reptmac(char *Original_Mac, char *Rept_Mac, wifi_table *table);
s8 wifi_get_sta_info(wifi_table *table, iface *inf, struct gw_cmd_sta_info *sta_info);
s8 wifi_find_eth_sta(wifi_table *ptable, struct gw_cmd_sta_info *sta_info);
s8 wifi_get_staname_ip(wifi_table * table,iface * inf,struct gw_cmd_sta_info * sta_info);
s8 wifi_vmac_replace(struct gw_cmd_sta_info *sta_info);
s8 wifi_fill_staname_ip(struct gw_cmd_sta_info * sta_info,struct gw_cmd_sta_info * sta_name_ip_info);
s8 get_arp_list(char * arp_file,char * in_hw_addr,char * out_ip);
s8 wifi_set_air_monitor(wifi_table *table, iface *inf,  struct mix_peer_parameter *air_config);
s8 wifi_get_air_monitor(wifi_table *table, iface *inf,  CHAR *air_result);
s8 wifi_roam_get_measure_qos(wifi_table *table, gw_cmd *cmd);
s8 wifi_roam_request_sta_associated(wifi_table *table, gw_cmd *cmd);
s8 roam_report_flg_clear(wifi_table * table);
s8 roam_update_mac_table(wifi_table *table, iface *inf);
s8 wifi_roam_sta_qos_detected (wifi_table *table);
s8 wifi_get_roam_conf_action(wifi_table *table, gw_cmd *cmd);
s8 wifi_get_roam_request_action(wifi_table *table, gw_cmd *cmd);
s8 wifi_get_roam_result_action(wifi_table *table, gw_cmd *cmd);
s8 roam_inform_low_quality(wifi_table *table, struct gw_cmd_roaming_lowquality *list);
s8 wifi_check_need_roam_measure(wifi_table *table, gw_cmd *cmd);
s8 wifi_roam_measure_config(wifi_table *table , gw_cmd *cmd);
s8 roam_send_roaming_request(void);
s8 roam_result_report(wifi_table *table, iface *inf);

s8 Wifi_Is_Connect(char *inf_name, Apcli_Conn_Info *papcli_conn_info);
s8 Wifi_Ioctl_Apcli_Conn_Ssid(s32 skfd,iface *pinf, Apcli_Conn_Info *papcli_conn_inf);
s8 Wifi_Ioctl_Set_ApCliAutoConn(s32 skfd,iface *pinf, u8 enable);
s8 Wifi_Ioctl_Set_ApcliEn(s32 skfd,iface *pinf, u8 enable);
s8 Wifi_Ioctl_Set_MacRepEn(s32 skfd,iface *pinf, u8 enable);
s8 get_ifinfo_by_ifname(char *pif_name, struct ifreq *out_ifreq);
s8 get_iwinfo_by_ifname(char * pif_name,struct wireless_info * info);

void port_status(unsigned int flags);
s8 get_local_ip(char* br_name, char *ip_buf);
s8 set_local_ip(char* br_name, char *ip);
s8 Eth_Get_Ip(s8 *br_name, s8* get_ip);
s8 regrp_disable_apcli(char* apcli_name);
void kill_dhcp_server();
s8 Wifi_Link(wifi_table *ptable, Apcli_Conn_Info *papcli_conn_inf);
s8 wifi_soft_ap(wifi_table *ptable, iface *pinf, struct softap_control *psoft_apinfo);
s8 Wifi_Ioctl_Link_Connect(wifi_table * ptable, iface *pinf, Apcli_Conn_Info *papcli_conn_inf);
s8 Wifi_Ioctl_WPS_Conf(u32 skfd,iface *pinf, Wps_Conf_Info *pwps_conf_info);
s8 Wifi_Ioctl_WPS_PBC(u32 skfd,iface *pinf, Wps_Conf_Info *pwps_conf_inf);
s8 Wifi_Ioctl_WPS_Conf(u32 skfd,iface *pinf, Wps_Conf_Info *pwps_conf_info);
s8 wifi_set_wps_perband(iface * pinf, wifi_table *ptable,Wps_Conf_Info *pwps_conf_info);
s8 iw_is_get_connected(char * inf_name);
s8 is_get_connected (char *inf_name);
void dump_wifi_table(wifi_table *table);
char* wifi_itoa(int value, char* str, int base);
int wifi_atoi(const char *nptr);
s8 wifi_freqwidth_atoi (u8 *freq_width, u8 *u_fw);
s8 wifi_avg_rssi(s8 v1, s8 v2, s8 v3);

s8 wifi_parse_keyvalue2int(char *src, char *key, int *value);
iface* get_interface_by_name(char *name, wifi_table *table);
iface* get_apinf_by_ssid(char *ssid, wifi_table *table);
iface* get_interface_by_band(u8 band, wifi_table *table);
iface* get_inf_by_idx(u8 index, wifi_table *table);
iface* get_interface_by_sta_mac(u8 *mac, wifi_table *table);
iface* get_apcli_inf_by_band(u8 band, wifi_table *table);
s8 get_connected_apcli_mac(wifi_table *table, char *mac_out);
s8 iw_check_ifcace_ready(iface * inf);
s8 check_iface_ready(iface *inf);
s8 iw_check_iface_onoff(iface *inf);
s8 iw_check_iface_updown(char *inf_name);
s8 check_iface_onoff(iface *inf);
s8 iw_get_mac_of_inf(iface * inf,char * mac_out);
s8 iw_get_mac_of_infname(char *inf_name, char *mac_out);
s8 get_mac_of_inf(iface *inf, char *mac_out);
s8 iw_get_essid(iface * inf,char * apcli_ssid);
s8 iw_get_essid_multi(char *inf_name, char *ssid, int *band, int *index, char *apcli_ssid);
s8 iw_get_rate(iface *inf, u16 *Rate);
s8 iw_get_rssi_noise(iface *inf, s8 *rssi, s8 *noise);
s8 get_apcli_essid(iface *inf, char *apcli_ssid);
s8 iw_get_channel(iface * inf,u8 * channel);
s8 get_apcli_channel(iface *inf, u8 *apcli_channel);
s8 get_apcli_txrate(iface *inf, u16 *txrate);
s8 get_apcli_rxrate(iface * inf, u16 * rxrate);
s8 wireless_assoc_status( wifi_table *table);
s8 write_dat_file(s8 *dat_file, s8 *key_word, s8 *key_value);
s8 write_mbss_dat_file(s8 *dat_file, s8 *key, s8 *value, s8 val_idx);
s8 uci_conf_read(IN s8 * uci_conf_str,OUT s8 * result_value);
s8 uci_conf_write(IN s8 * uci_conf_str,OUT s8 * wirte_value);
s8 wifi_para_sync_dat_file(iface *pinf, struct config_param *pconfig_info);
s8 wifi_para_sync_mbss_dat(iface * pinf,struct config_param * pconfig_info);
s8 wifi_softap_timeout_detected (wifi_table *table, struct os_time *now);
s8 wifi_blk_list_timeout_detected(wifi_table *table, struct os_time *now);
s8 wifi_clear_black_white_list(wifi_table *table, iface *inf);
s8 switch_reg_read(int esw_fd, int offset, int *value);
s8 eth_link_reg_status (char *platform, u8 *link_status);
s8 eth_link_Rate_status (char *platform, u16 *rate);
s8 crontab_timer_task(char * cron_file,struct timer_task_infos * ptimer_tskinfos);
s8 init_poll_eth_sta_stas_inf();
s8 poll_eth_sta_mt7621(struct gw_cmd_sta_info *eth_sta_info ,
                        struct gw_cmd_wifi_stats *wifi_stats,
                        int delta_time);
s8 wifi_add_eth_sta(wifi_table *ptable, struct gw_cmd_sta_info *sta_info);
s8 wifi_set_devicelimit(wifi_table *ptable,struct device_limit *pdevlimit);
s8 wifi_get_alldevlimit(wifi_table * ptable,struct all_device_limit * palldevlimit);
s8 wifi_record_alldev_updatetime(
                    struct gw_cmd_sta_info *sta_info,
                    struct all_device_limit *record_alldevlimit);
s8 wifi_record_alldev_ageout(struct all_device_limit * record_alldevlimit);
void crontab_active(void);

int os_get_time(struct os_time *t);

int InitQueue(pQueue queue);
int isEmptyQueue(pQueue queue);
int EnQueue(pQueue queue, ElemType *val);
int DeQueue(pQueue queue, ElemType **out);
void DestroyQueue(pQueue queue);

bool eth_connected(char *platform);
/*dhcp feature*/
void disable_dhcp_server();
s8 soft_ap_dhcp_enable(char *br_name);



#endif
