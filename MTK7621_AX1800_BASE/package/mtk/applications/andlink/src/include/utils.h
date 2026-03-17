#ifndef __UTILS_H__
#define __UTILS_H__

#include <sys/stat.h>
#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <crypto.h>
#include <openssl/evp.h>
#include <stdlib.h>
#include <string.h>
#include <uci.h>
#include <sys/file.h>
#define IN
#define OUT
#define DOWN_FW_URTL "/tmp/andlink_download"
#define ANDLINK_FLASHSIZE 128
#define ANDLINK_RAMSIZE 128

#ifndef DBGPRINT
extern int DebugLevel;
#define DEBUG_OFF    0
#define DEBUG_ERROR    1
#define DEBUG_WARN    2
#define DEBUG_TRACE    3
#define DEBUG_INFO    4
//#define LOGFILE	"/dev/console"
#define LOGFILE "/var/log/andlink.log"
#if 1
#define DBGPRINT(Level, fmt, args...)   \
{                                       \
    if (Level <= DebugLevel)          \
    {                                   \
        if (DEBUG_ERROR == Level)\
        {\
        printf("[%s() - %d] %s! ", __FUNCTION__, __LINE__, "ERROR");\
        }else \
        printf("[%s() - %d]", __FUNCTION__, __LINE__);    \
        printf( fmt, ## args);          \
    }                                   \
}
#else
#define DBGPRINT(Level, fmt, args...)	\
{										\
	if (Level <= DebugLevel)			\
	{									\
		struct stat log_file;						\
		FILE *log_fp;							\
		int ret = stat(LOGFILE, &log_file);					\
		if(ret >= 0 && log_file.st_size > 1024 * 1024 * 1) 			\
			log_fp = fopen(LOGFILE, "w");				\
		else								\
			log_fp = fopen(LOGFILE, "a"); \
		if(log_fp)	\
		{ \
			fprintf(log_fp, "[%s() - %d]", __FUNCTION__, __LINE__);	\
			fprintf(log_fp, fmt, ## args);          \
			fclose(log_fp); \
		} \
	}\
}
#endif
#endif
#define PLATFORM_CHECK_IMAGE ". /lib/functions.sh; include /lib/upgrade; platform_check_image %s >/dev/null"
#define MAX(a,b)  (((a) > (b)) ? (a) : (b))
#define MIN(a,b)  (((a) < (b)) ? (a) : (b))

void delay(unsigned long msec);
time_t get_timestamp();
uint32_t iptonumber(char *ip_addr);
char *strupr(char *str);

//for encrypt/decrypt
int get_encrypt_payload(unsigned char *data, const char *key, unsigned char **out);
int get_decrypt_payload(unsigned char *data, const char *key, unsigned char **out);
void parsing_ip_port(char *str, char **ip, char **port);
int genRandomString(char* buff, int length);
int removechar(char *buf, int len, char target);
int is_dir_exist(const char *dir_path);
size_t calculate_digest(FILE * fh, size_t size, uint8_t * digest);
int remove_identification_from_image(const char *filename);
int check_upload_image(const char *filename);

int check_upload_file();

extern int ucix_add_section(const char *pConfig, const char *pSectionType);
extern int ucix_add_list(const char *pConfig, const char *pAddStr);
extern int ucix_del_list(const char *pConfig, const char *pDelStr);
extern int ucix_rename(const char* pNameStr);
extern int ucix_set(const char* pSetStr);
extern int ucix_get(const char* pGetStr, char* pValue, int iLen);
extern int ucix_delete_byname(const char *pName);
extern int ucix_delete_section_byoption(const char* pConfigPath, const char* pSectionType,
							const char* pOptionName, const char* pOptionValue);
extern int ucix_revert(const char* pConfig);
extern int ucix_commit(const char* pConfig, bool bOverWrite);
void * os_malloc(void *ptr, size_t size);
void os_free(void *ptr);
char *strtok_r_tw(char * __restrict s1, const char * __restrict s2,
                                 char ** __restrict next_start);

int switch_to_routermode();
#endif // !
