#ifndef __DATA_H__
#define __DATA_H__

#include "andlink.h"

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

#define IF5_KEY_GW_TOKEN "if5_gwToken"
#define IF5_KEY_DEVICE_ID "if5_deviceId"
#define IF5_KEY_DEVICE_TOKE "if5_deviceToken"
#define IF5_KEY_ANDLINK_TOKEN "if5_andlinkToken"

int nvram_init();
int nvram_clear_section();
int uci_clear_andlink();

int set_data(char *key, char *value, bool commit);
int get_data(char *key, char **out);

int set_deviceId(char *deviceId, bool commit);
int get_deviceId(char **out);

int set_gwToken(char *gwTK, bool commit);
int get_gwToken(char **out);

int set_deviceToken(char *deviceTK, bool commit);
int get_deviceToken(char **out);

int set_andlinkToken(char *andlinkTK, bool commit);
int get_andlinkToken(char **out);

int set_SSID(char *ssid, bool commit);
int get_SSID(char **out);

int set_andlinkMode(char *andlinkMode, bool commit);
int set_andlinkStatus(char *andlinkStatus, bool commit);
int set_andlinkHBtime(int andlinkHBtime, bool commit);

int set_password(char *pw, bool commit);
int get_password(char **out);

int set_encrypt(char *e, bool commit);
int get_enctypt(char **out);

int set_channel(int channel, bool commit);
int get_channel();

int set_userKey(char *uk, bool commit);
int get_userKey(char **out);

int set_gwip(char *ip, bool commit);
int get_gwip(char **out);
int set_gwport(char *port, bool commit);
int get_gwport(char **out);

//cloud gatway ip address and port
int set_cgwip(char *ip, bool commit);
int get_cgwip(char **out);
int set_cgwport(char *port, bool commit);
int get_cgwport(char **out);
int set_cgw_gwToken(char *gwTK, bool commit);
int get_cgw_gwToken(char **out);
int set_cgw_addr2(char *addr2, bool commit);
int get_cgw_addr2(char **out);

int commit_setting();


//return true if already registered
bool device_registered();

int get_register_info(andlink_context *ctx);

/*nvaram*/
int andlink_nvram_set(char * key_word, char * uk, bool commit);
int andlink_nvram_get(char * * out, char * key_word);

#endif
