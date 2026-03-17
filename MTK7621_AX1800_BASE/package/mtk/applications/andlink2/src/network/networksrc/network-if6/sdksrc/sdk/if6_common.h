#ifndef IF6_COMMON_H
#define IF6_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <pthread.h>
/************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif


//#define TRUE 	1
//#define FALSE	0
#define SUCCESS 0

#include "log.h"
#ifdef ERROR
#undef ERROR
#endif
#define ERROR 			-1
#define	DEVUNBIND		-94		// 设备解绑
#define	SOCKCLOSED		-95		// 主机断开TCP连接
#define	TCPDISCONNECT	-96		// 断开TCP连接
#define OPRETRY			-97		// 重试
#define REBOOT			-98		// 重新boot
#define	LOADBAL			-99		// 负载均衡
#define	EUDPTIMEOUT		-100	// udp超时错误
#define	ETCPTIMEOUT		-100	// tcp超时错误

//#define DBG_PRINT 		printf
//#define DBG_PRINT

//#define	LogWrite

// 默认参数
//#define UDP_SERVER_IP_DFLT		"112.13.96.206"
//#define	UDP_SERVER_PORT_DFLT	9007
#define UDP_SERVER_IP_DFLT		"112.13.96.205"
#define	UDP_SERVER_PORT_DFLT	9007
//#define	UDP_SERVER_IP_DFLT		"192.167.100.222"
//#define	UDP_SERVER_PORT_DFLT	9800

#define MAX_MACSTR_LEN			32					// MAC地址 字符串最大长度
#define MAX_DEV_TYPE_LEN		32					// 设备类型 字符串最大长度
#define MAX_FWSTR_LEN			32					// 固件版本 字符串最大长度
#define MAX_SWSTR_LEN			32					// 软件版本 字符串最大长度
#define MAX_PPPOE_LEN			32					// PPPOE账号 字符串最大长度
#define MAX_ADDRSTR_LEN			64					// IP地址 字符串最大长度
#define MAX_DEVENDOR_LEN		16					// 设备制造厂商 字符串最大长度
#define MAX_DEVMODEL_LEN		16					// 设备模型 字符串最大长度
#define MAX_UPLINK_LEN			16					// 上行链路类型 字符串最大长度
#define MAX_DEVSN_LEN			16					// DeviceSN 字符串最大长度
#define UDP_BUF_MAX_LEN			1024				// UDP缓冲区最大长度
#define TCP_BUF_MAX_LEN			8192				// UDP缓冲区最大长度

#define	UDP_TIMEOUT_INTVL		10					// UDP超时时长间隔(s)
#define	BOOT_INTVL_DFLT			3					// Boot默认重试间隔

#define	AES_CBC_PCSK5_IV		"0000000000000000"	// AES使用的偏移量
#define	CHECKFAILSILENT			10*60				// 校验失败静默时间(s)

#define	WIFIPARAMSYNC_HASH		602746771			// 字符串"WiFiParameterSync"的Hash值
#define	WIFISWITCH_HASH			22468776			// 字符串"WiFiSwitch"的Hash值
#define	RADIOCONFIG_HASH		64079879			// 字符串"RadioConfig"的Hash值
#define	WPS_HASH				23635				// 字符串"WPS"的Hash值
#define	MACFILTER_HASH			131099058			// 字符串"MacFilter"的Hash值
#define	REBOOT_HASH				93034084			// 字符串"Reboot"的Hash值
#define	LEDCTRL_HASH			94323244			// 字符串"LEDControl"的Hash值
#define	ROMINGCFG_HASH			222428391			// 字符串"RoamingConfig"的Hash值
#define	APCONFIGINFO_HASH		142646671			// 字符串"ApConfigInfo"的Hash值
#define	UPLINKSTATUS_HASH		93502355			// 字符串"UplinkStatus"的Hash值
#define	STAINFO_HASH			143000735			// 字符串"STAInfo"的Hash值
#define	WIFISTATS_HASH			51709331			// 字符串"WiFiStats"的Hash值
#define	UNBIND_HASH				130322500			// 字符串"unbind"的Hash值
#define	FILE_HASH				446501				// 字符串"file"的Hash值
#define	DISCONNECT_HASH			1704917812			// 字符串"Disconnect"的Hash值


// if6 状态机
typedef enum
{
	SOCKCREATE = 0,		// 创建Socket
	BOOT = 1,			// 上线
	REGISTER = 2,		// 认证
	ONLINE = 3,			// 在线
	SOCKCLOSE = 4,		// 关闭Socket
	SILENTSTAT = 5		// 静默态
}if6_status_t;

// if6 心跳状态机
typedef enum
{
	S_IDLE = 0,			// 重试状态
	S_WAITRESP = 1,		// 等待响应状态
	S_RETRY = 2		// 重试状态
}if6_HBstatus_t;

// if6 零配置所需连接状态机
typedef enum
{
	IDLE = 1000,			// 休眠
	REGISTERING = 1001,		// 正在注册
	REGSUCCESS = 1002,		// 注册成功
	REGERROR = 1003,		// 注册失败
	AUTHSUCCESS = 1004,		// 认证成功
	AUTHERROR = 1005,		// 认证失败
	REREGISTER = 1006,		// 重新注册
	LOADBALANCE = 1007		// 负载均衡
}if6_CONstatus_t;


extern bool isIF6Running;						// IF6运行标志位

extern char deviceSn[MAX_DEVSN_LEN];			// DeviceSN
extern char md5Sn_key[17];						// DeviceSN的MD5值的前16个字节
extern char provinceCode[16];					// 省份码

extern char DevRND[33];							// Device RND
extern char DevRNDKey[33];						// 由DevRND计算得到的key
extern char PluginKey[33];						// 存储反向触发请求的key


// UDP服务相关参数变量
extern char UDP_ServerIp[MAX_ADDRSTR_LEN];		// UDP服务器IP
extern int UDP_ServerPort;						// UDP服务器端口
extern int udpSock;								// UDP Socket
extern struct sockaddr_in udpSrvAddr;			// UDP服务器地址
extern if6_status_t if6_udp_status;				// UDP服务线程状态
extern bool cryptFlagUDP;						// UDP是否加密
extern bool udpRuningFlag;						// 当前是否有UDP线程正在运行

// UDP心跳服务相关参数变量
extern if6_HBstatus_t if6_UDP_HBstatus;			// UDP心跳状态
extern bool HBRespFlagUDP;						// 是否收到UDP心跳包标志
extern bool HBRebootUDP;						// UDP心跳重启
extern bool HBSendFlagUDP;						// UDP心跳包发送标志
extern int HBPeriodUDP;							// UDP心跳周期(秒)
extern bool isUDPOnline;						// UDP是否认证通过, 处于在线状态

// TCP服务相关参数变量(在反向触发阶段获取)
extern char TCP_ServerIp[MAX_ADDRSTR_LEN];		// TCP服务器IP
extern int TCP_ServerPort;						// TCP服务器端口
extern int tcpSock;								// TCP Socket
extern if6_status_t if6_tcp_status;				// TCP服务线程状态
extern bool cryptFlagTCP;						// TCP是否加密
extern bool tcpRuningFlag;						// 当前是否有TCP连接

// TCP心跳服务相关参数变量
extern if6_HBstatus_t if6_TCP_HBstatus;			// TCP心跳状态
extern bool HBRespFlagTCP;						// 是否收到TCP心跳包标志
extern bool HBRebootTCP;						// TCP心跳重启
extern bool HBSendFlagTCP;						// TCP心跳包发送标志
extern int HBPeriodTCP;							// TCP心跳周期(秒)
extern bool isTCPOnline;						// TCP是否认证通过, 处于在线状态
extern bool isDevUnbind;						// 设备解绑标志

// TCP消息服务相关参数变量(在认证阶段获取, 用于事件上报)
extern char Msg_ServerIp[MAX_ADDRSTR_LEN];
extern int Msg_ServerPort;

//浙江省定制
extern char SoftProbe_ServerIp[MAX_ADDRSTR_LEN];	// 数据采集服务器域名或IP：端口号

// 零配置所需IF6连接状态相关参数变量
extern if6_CONstatus_t if6_con_status;			// IF6连接状态


extern pthread_t if6_udpthread_id;
extern pthread_t if6_udp_hb_th_id;
extern pthread_t if6_tcp_hb_th_id;
extern pthread_t if6_tcpthread_id;


int getIPByDomain(char *strin, int size);
int getIPByProvCode(char *ProvCode, char *ipAddr, int size, int *iport);

int checkNumber(char *str);
int getMD5str(char *strin, char *strout);

void Int2CharArray(int *src, char *dst, int offset);
void CharArray2Int(char *src, int *dst, int offset);


int aes_cbc_pcsk5_encrypt(char *in_str, int nLen, char *out_str, char *key, char *iv);
int aes_cbc_pcsk5_decrypt(char *in_str, int nLen, char *out_str, char *key, char *iv);

int sendEncrypt(char *strSend, int bufLen);
int RecvDecrypt(char *strRecv, int bufLen);

void updateDevRND(void);
void calcKey(char *rnd_in, char *sn_in, char *md5_out);

int ELFHash(char *str);

int if6_getConStatus();

char* if6_getSoftProbeServerIP();

#ifdef __cplusplus
}
#endif

#endif

