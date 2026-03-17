#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include "nvram_ext.h"

#include <autoconf.h>

#define DEFAULT_FLASH_ZONE_NAME "2860"

int get_usage(char *aout)
{
#ifndef CONFIG_CC_OPTIMIZE_FOR_SIZE
	int i;

	printf("Usage: \n");
	for (i = 0; i < getNvramNum(); i++){
		printf("\t%s %s ", aout, getNvramName(i));
		printf("lan_ipaddr\n");
	}
#endif
	return -1;
}

int set_usage(char *aout)
{
#ifndef CONFIG_CC_OPTIMIZE_FOR_SIZE
	int i, num;

	printf("Usage example: \n");
	for (i = 0; i < getNvramNum(); i++){
		printf("\t%s %s ", aout, getNvramName(i));
		printf("lan_ipaddr 1.2.3.4\n");
	}
#endif
	return -1;
}

int ra_nv_set(int argc,char **argv)
{
	int index, rc;
	char *fz, *key, *value;

	if (argc == 1 || argc == 2 || argc > 5)
		return set_usage(argv[0]);

	if (argc == 3) {
		fz = DEFAULT_FLASH_ZONE_NAME;
		key = argv[2];
		value = "";
	} else if (argc == 4) {
		fz = DEFAULT_FLASH_ZONE_NAME;
		key = argv[2];
		value = argv[3];
	} else {
		fz = argv[2];
		key = argv[3];
		value = argv[4];
	}

	if ((index = getNvramIndex(fz)) == -1) {
		printf("%s: Error: \"%s\" flash zone not existed\n", argv[0], fz);
		return set_usage(argv[0]);
	}

	nvram_init(index);
	rc = nvram_set(index, key, value);
	nvram_close(index);
	return rc;
}

int ra_nv_bufset(int argc,char **argv)
{
	int index, rc;
	char *fz, *key, *value;

	if (argc == 1 || argc == 2 || argc > 6)
		return set_usage(argv[0]);

	if (argc == 3) {
		fz = DEFAULT_FLASH_ZONE_NAME;
		key = argv[2];
		value = "";
	} else if (argc == 4) {
		fz = DEFAULT_FLASH_ZONE_NAME;
		key = argv[2];
		value = argv[3];
	} else {
		fz = argv[2];
		key = argv[3];
		value = argv[4];
	}

	if ((index = getNvramIndex(fz)) == -1) {
		printf("%s: Error: \"%s\" flash zone not existed\n", argv[0], fz);
		return set_usage(argv[0]);
	}

	nvram_init(index);
	rc = nvram_bufset(index, key, value);
	//nvram_close(index);
	return rc;
}

int ra_nv_get(int argc, char *argv[])
{
	char *fz;
	char *key;
	char *value;

	int index;

	if (argc != 3 && argc != 4)
		return get_usage(argv[0]);

	if (argc == 3) {
		fz = DEFAULT_FLASH_ZONE_NAME;
		key = argv[2];
	} else {
		fz = argv[2];
		key = argv[3];
	}

	if ((index = getNvramIndex(fz)) == -1) {
		printf("%s: Error: \"%s\" flash zone not existed\n", argv[0], fz);
		return get_usage(argv[0]);
	}

	nvram_init(index);
	printf("%s\n", nvram_bufget(index, key));
	nvram_close(index);
	return 0;
}

int nvram_show(int mode)
{
	nvram_init(mode);
	nvram_buflist(mode);
	nvram_close(mode);
	
	return 0;
}

void usage(char *cmd)
{
#ifndef CONFIG_CC_OPTIMIZE_FOR_SIZE
	printf("Usage:\n");
	printf("  %s <command> [<platform>] [<file>]\n\n", cmd);
	printf("command:\n");
	printf("  nvram set/get 2860 - set/get rt2860 values in nvram\n");
	printf("  nvram set/get rtdev   - set/get 2nd ralink device values in nvram\n");
	printf("  nvram set/get wifi3   - set/get 3rd ralink device values in nvram\n");
	printf("  nvram show 2860 - display rt2860 values in nvram\n");
	printf("  nvram show rtdev   - display 2nd ralink device values in nvram\n");
	printf("  nvram show wifi3   - display 3rd ralink device values in nvram\n");
#ifdef CONFIG_DUAL_IMAGE
	printf("  uboot_nvram_show - display uboot parameter values\n");
#endif
#if defined CONFIG_EXTEND_NVRAM
	printf("  nvram set/get config2   - set/get config2 ralink device values in nvram\n");
	printf("  nvram show config2   - display configuration in 2nd nvram\n");
#endif
	printf("  show    - display values in nvram for <platform>\n");
	printf("platform:\n");
	printf("  2860    - rt2860\n");
	printf("  rtdev    - 2nd ralink device\n");
	printf("  wifi3    - 3rd ralink device\n");
#ifdef CONFIG_DUAL_IMAGE
	printf("  uboot    - uboot parameter\n");
#endif
#if defined CONFIG_EXTEND_NVRAM
	printf("  config2    - 2nd nvram\n");
#endif
#endif
	exit(0);
}

int main(int argc, char *argv[])
{
	char *cmd;

	if (argc < 2)
		usage(argv[0]);

	//call nvram get or nvram set or nvram bufset
	if ((cmd = strrchr(argv[1], '/')) != NULL)
		cmd++;
	else
		cmd = argv[1];
	if (!strncmp(cmd, "get", 10))
		return ra_nv_get(argc, argv);
	else if (!strncmp(cmd, "set", 10))
		return ra_nv_set(argc, argv);
	else if(!strncmp(cmd, "bufset", 10))
		return ra_nv_bufset(argc, argv);
	else if(!strncmp(cmd, "show", 10))
	{
		if ( argc == 2 || !strncmp(argv[2], "2860", 18))
			nvram_show(RT2860_NVRAM);
		else if (!strncmp(argv[2], "rtdev", 17))
			nvram_show(RTDEV_NVRAM);
		else if (!strncmp(argv[2], "wifi3", 17))
			nvram_show(WIFI3_NVRAM);
#ifdef CONFIG_DUAL_IMAGE
		else if (!strncmp(argv[2], "uboot", 17))
			nvram_show(UBOOT_NVRAM);
#endif
#if 1 //def CONFIG_RT2860V2_STA_WPA_SUPPLICANT
		else if (!strncmp(argv[2], "cert", 16))
			nvram_show(CERT_NVRAM);
#endif

#ifdef WAPI_SUPPORT
		else if (!strncmp(argv[2], "wapi", 16))
			nvram_show(WAPI_NVRAM);
#endif
#if defined CONFIG_EXTEND_NVRAM
		else if (!strncmp(argv[2], "config2", 19))
			nvram_show(CONFIG2_NVRAM);
		else if (!strncmp(argv[2], "tr069cert", 21))
			nvram_show(TR069CERT_NVRAM);
#endif
		else
			usage(argv[0]);
	}
	else
		usage(argv[0]);
	return 0;
}

int gen_cert(int mode)
{
	char cmd[4120];
	const char *file_name;
	
	nvram_init(mode);
#ifdef CONFIG_RT2860V2_STA_WPA_SUPPLICANT
	if (mode == CERT_NVRAM) {
		file_name = nvram_bufget(CERT_NVRAM, "CACLCertFile");
		if (strlen(file_name) > 0)
		{
			memset(cmd, 0, 4120);
			sprintf(cmd, "nvram_get cert CACLCert > %s", file_name);
			system(cmd);
		}
		file_name = nvram_bufget(CERT_NVRAM, "KeyCertFile");
		if (strlen(file_name) > 0)
		{
			memset(cmd, 0, 4120);
			sprintf(cmd, "nvram_get cert KeyCert > %s", file_name);
			system(cmd);
		}
	}
#endif
#ifdef WAPI_SUPPORT
	if (mode == WAPI_NVRAM) {
		file_name = nvram_bufget(WAPI_NVRAM, "ASCertFile");
		if (strlen(file_name) > 0)
		{
			memset(cmd, 0, 4120);
			sprintf(cmd, "nvram_get wapi ASCert > %s", file_name);
			system(cmd);
		}
		file_name = nvram_bufget(WAPI_NVRAM, "UserCertFile");
		if (strlen(file_name) > 0)
		{
			memset(cmd, 0, 4096);
			sprintf(cmd, "nvram_get wapi UserCert > %s", file_name);
			system(cmd);
		}
	}
#endif
}
#if defined CONFIG_EXTEND_NVRAM
int gen_cert_tr069(char *cert_type)
{
	char cmd[4120];
	const char *file_name;
	
   nvram_init(RT2860_NVRAM);
   if(strcmp(cert_type, "tr069_ca")==0){
		file_name = nvram_bufget(CONFIG2_NVRAM, "TR_CA_CERT_FILE");
		if (strlen(file_name) > 0)
		{
			memset(cmd, 0, 2048);
			sprintf(cmd, "nvram_get tr069cert TR069_CA > %s", file_name);
			system(cmd);
		}
	}else {
		
		file_name = nvram_bufget(CONFIG2_NVRAM, "TR_CLIENT_CERT_FILE");
		if (strlen(file_name) > 0)
		{
			memset(cmd, 0, 4096);
			sprintf(cmd, "nvram_get tr069cert TR069_CC > %s", file_name);
			system(cmd);
		}
	}
}
#endif


