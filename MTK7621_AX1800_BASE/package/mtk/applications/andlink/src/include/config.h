#ifndef __CONFIG_H__
#define __CONFIG_H__
#include <wifi.h>

#define CONFIG_FILE_NAME "/etc/andlink/andlink.conf"

#define SECTION_PRODUCT "Product"
#define KEY_DEVICE_VENDOR "DeviceVendor"
#define KEY_DEVICE_MODEL "DeviceModel"
#define KEY_DEVICE_SN "DeviceSn"

#define SECTION_VERSION "Version"
#define KEY_FIRM_VERSION "FirmVersion"
#define KEY_SW_VERSION "SWVersion"

#define SECTION_DEVICE "Device"
#define KEY_DEVICE_TYPE "DeviceType"
#define KEY_PRODUCT_TOKEN "ProductToken"
#define KEY_UPLINK_TYPE "UplinkType"
#define KEY_RADIO5 "Radio5"

#define SECTION_CUSTOMIZE "Customize"
#define KEY_DATPATH24G "DatPath24G"
#define KEY_DATPATH5G "DatPath5G"
#define KEY_PATFORM "Platform"
#define KEY_CRONTAB "CrontabFile"

/*IF6 infos*/
#define SECTION_IF6 "If6"
#define KEY_SERVERIP "ServerIP"
#define KEY_UDP_SERVERPORT "UDPServerPort"
#define KEY_TCP_SERVERPORT "TCPServerPort"
#define KEY_MSG_SERVER "MessageServer"
#define KEY_MSG_SERVERPORT "MessageServerPort"

/*IF5 infos*/
#define SECTION_IF5 "If5"
#define KEY_OPEN_URL "OpenURL"
#define KEY_OPEN_KEY "OpenKey"



char *get_key_string(char *section, char *key, char *filename);
int get_key_int(char *section, char *key, char *filename);

char *get_dat_value(char *dat_file, char *key, char *value);
char get_wifi_dat_para(wifi_table *table);

#endif
