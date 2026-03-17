#include <utils.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "../md5/md5.h"
#include <dirent.h>
#include <sys/types.h>
#include <stdlib.h>
#include <fcntl.h>

static char IV[16] = {0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30};

void delay(unsigned long msec) {
    time_t now, start;
    start = get_timestamp();

    do
    {
        now = get_timestamp();
    } while (now - start < (msec / 1000));
}

time_t get_timestamp() {
    time_t ret;

    time(&ret);

    return ret;
}

//192.168.1.119 => 0x7701a8c0
uint32_t iptonumber(char *ip_addr) {
    const char *delim = ".";
    char *token = NULL;
    uint8_t sections[4] = { 0 };
    int i = 0;
    uint32_t ret = 0;
    char *dup = NULL;
    int len = 0;
    char *pSavePtr = NULL;//,&pSavePtr

    if(ip_addr == NULL) {
        DBGPRINT(DEBUG_WARN, "ipaddr == NULL, return\n");
        return -1;
    }

    len = strlen(ip_addr);
    if (ip_addr == NULL || len <= 0) {
        DBGPRINT(DEBUG_ERROR, "input ip_addr illegal\n");
        return -1;
    }

    dup = (char *)malloc(len + 1);
    if(dup == NULL) {
        DBGPRINT(DEBUG_ERROR, "ERROR: malloc mem fail\n");
        exit(-1);
    }
    memset(dup, 0, len + 1);
    strncpy(dup, ip_addr, len);

    token = strtok_r(dup, delim, &pSavePtr);

    while (token != NULL)
    {
        sections[i] = atoi(token);
        token = strtok_r(NULL, delim, &pSavePtr);
        i++;
    }

    free(dup);
    dup = NULL;

    ret = sections[0] + (sections[1] << 8) + (sections[2] << 16) + (sections[3] << 24);
    DBGPRINT(DEBUG_TRACE, "ipaddr: %s, ret: 0x%08x\n", ip_addr, ret);
    return ret;
}

char *strupr(char *str)
{
   char *ptr = str;
   while (*ptr != '\0') {
       if (islower(*ptr)) 
            *ptr = toupper(*ptr);
       ptr++;
   }
   return str;
}
//return encrypted data length
int get_encrypt_payload(unsigned char *data, const char *key, unsigned char **out)
{
    int len_aes128 = 0, len_base64 = 0;
    uint8_t *buff_aes = NULL;
    if (data == NULL || key == NULL) {
        DBGPRINT(DEBUG_WARN, "data is null or key is null,return\n");
        return 0;
    }

    printf("strlen(data) = %d\n", strlen((char *)data));
    len_aes128 = aes128_size_align(strlen((char *)data));
    DBGPRINT(DEBUG_TRACE,"len_aes128 = %d\n", len_aes128);
    buff_aes = (uint8_t *)malloc(len_aes128);
    memset(buff_aes, 0, len_aes128);

    if (aes_encrypt(data, strlen((char *)data), key, (char *)IV, buff_aes) != len_aes128)
    {
        DBGPRINT(DEBUG_WARN, "encrypt error!\n");
        return 0;
    }

    len_base64 = base64_encodedata_len(len_aes128);
    if (len_base64 <= 0) {
        DBGPRINT(DEBUG_WARN, "base64 error!\n");
        return 0;
    }
    *out = (unsigned char *)malloc(len_base64);
    memset(*out, 0, len_base64);
    DBGPRINT(DEBUG_TRACE, "len_base64 = %d\n", len_base64);
    EVP_EncodeBlock(*out, buff_aes, len_aes128);

    DBGPRINT(DEBUG_TRACE, "encrypt payload out is:%s\n", *out);
    free(buff_aes);
    return len_base64;
}

int get_decrypt_payload(unsigned char *data, const char *key, unsigned char **out)
{
    int len_aes128 = 0, len_base64 = 0, len_orig = 0;
    uint8_t *buff_aes = NULL;

    if (data == NULL || key == NULL) {
        DBGPRINT(DEBUG_WARN, "data is null or key is null,return\n");
        return 0;
    }
    DBGPRINT(DEBUG_TRACE, "decrypt data is:%s\n", data);
    len_base64 = strlen((char *)data);
    DBGPRINT(DEBUG_TRACE, "len_base64 = %d\n", len_base64);
    buff_aes = (uint8_t *)malloc(len_base64);
    memset(buff_aes, 0, len_base64);
    len_aes128 = base64_decode(data, len_base64, buff_aes);
    DBGPRINT(DEBUG_TRACE, "len_aes128 = %d\n", len_aes128);

    *out = (unsigned char *)malloc(len_aes128);
    if ((len_orig = aes_decrypt(buff_aes, len_aes128, key, IV, *out)) < 0) {
        DBGPRINT(DEBUG_WARN, "aes decode error,len_orig = %d\n", len_orig);
        return 0;
    }
    DBGPRINT(DEBUG_TRACE, "len_orig = %d\n", len_orig);
    (*out)[len_orig] = 0;
    free(buff_aes);
    return len_orig;
}

//str should similar to: "192.168.1.1:5683", or "192.168.1.1"
void parsing_ip_port(char *str, char **ip, char **port) {
    char *p;

    char *clone = (char *)malloc(strlen(str) + 1);
    char *pSavePtr = NULL;//,&pSavePtr

    DBGPRINT(DEBUG_TRACE, "str: %s\n", str);

    memset(clone, 0, strlen(str) + 1);
    strncpy(clone, str, strlen(str));

    p = strtok_r(clone, ":", &pSavePtr);
    if (p) {
        *ip = (char *)malloc(strlen(p) + 1);
        memset(*ip, 0, strlen(p) + 1);
        strncpy(*ip, p, strlen(p));
    }else {
        *ip = NULL;
    }
    
    p = strtok_r(NULL, ":", &pSavePtr);
    if (p) {
        *port = (char *)malloc(strlen(p) + 1);
        memset(*port, 0, strlen(p) + 1);
        strncpy(*port, p, strlen(p));
    }else {
        *port = NULL;
    }

    free(clone);
}

int genRandomString(char* buff, int length)
{
    char metachar[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    int i = 0;
    srand((unsigned)time(NULL));
    for (i = 0; i < length; i++)
    {
        buff[i] = metachar[rand() % 62];
    }

    buff[length] = '\0';
    return 0;
}

int removechar(char *buf, int len, char target) {
    int i = 0, j = 0; 
    int count = 0;
    for (i = 0; i < len; i++) {
        if (buf[i] == target) {
            count++;
            for (j = i; j < len - 1; j++) {
                buf[j] = buf[j + 1];
            }
            buf[j] = 0;
            --i;
        }
    }

    return count;
}

int is_dir_exist(const char *dir_path)
{
	if(NULL == dir_path)
	{
		return -1;
	}

	if(opendir(dir_path) == NULL)
	{
		return -1;
	}
	else
	{
		return 0;
	}
}

size_t calculate_digest(FILE * fh, size_t size, uint8_t * digest)
{
	MD5_CTX ctx;
	size_t bytes_left, bytes_read, i;
	uint8_t buf[1024];

	bytes_left = size ? size : sizeof(buf);
	bytes_read = 0;

	MD5Init(&ctx);
	while (!feof(fh) && !ferror(fh) && bytes_left > 0)
	{
		i = bytes_left < sizeof(buf) ? bytes_left : sizeof(buf);
		i = fread(buf, sizeof(char), i, fh);
		if (i > 0)
		{
			MD5Update(&ctx, buf, i);
			bytes_read += i;
		}
		if (size) bytes_left -= i;
	}
	MD5Final(digest, &ctx);
	return bytes_read;
}

int remove_identification_from_image(const char *filename)
{
	char product_buf[32] = {0};  //保存产品型号的buf 
	char file_product_buf[32] = {0};  //保存升级文件中产品型号的buf 
	char file_md5_buf[64] = {0};  //保存升级文件MD5的buf
	unsigned char calc_md5_buf[64] = {0};  //计算出来的MD5
	unsigned char calc_md5_buf_tmp[64] = {0};  
	FILE  *fp;
	char buf[256] = {0};
	int fd;
	unsigned int len;
	unsigned char *pcalc_md5_tmp = calc_md5_buf_tmp;
	unsigned char *ppcalc_md5 = calc_md5_buf;
	int i = 0;
	int ret = 0;
	long image_len = 0;
	DBGPRINT(DEBUG_TRACE,"=====>");

	//获取系统的产品型号
	fp=fopen("/etc/version.conf", "r");
	if(fp == NULL) {
		DBGPRINT(DEBUG_ERROR,"open /etc/version.conf");
		return -1;
	}
	fgets(product_buf, sizeof(product_buf), fp);   
	fclose(fp);
	snprintf(buf,sizeof(buf),"product number = %s\n",product_buf);
	
	DBGPRINT(DEBUG_TRACE,"buf=%s",buf);
	

	//获取软件中的image MD5
	fp = fopen(filename, "r");
    if (fp == NULL) {
		DBGPRINT(DEBUG_ERROR,"fopen upgrade file fail!");
        return -1;
    }

	ret = fseek(fp,-33,SEEK_END);
	if (ret != 0) {
		DBGPRINT(DEBUG_ERROR,"fseek upgrade file fail!");
		return -1;
	}
	if((len = fread(file_md5_buf,sizeof(uint8_t),32,fp)) == 0) { //读取长度系统中的产品型号的长度
			DBGPRINT(DEBUG_ERROR,"fread file md5 fail!");
            return -1;		
	}
	snprintf(buf,sizeof(buf),"file md5 = %s\n",file_md5_buf);
	DBGPRINT(DEBUG_TRACE,"buf=%s",buf);

	//获取软件中的产品型号
	ret = fseek(fp,-(33 + strlen(product_buf)),SEEK_END);
	if (ret == -1) {
		DBGPRINT(DEBUG_ERROR,"fseek upgrade file fail!");
		return -1;
	}
	//获取image文件的长度
	image_len = ftell(fp);
	
	if((len = fread(file_product_buf,sizeof(uint8_t),strlen(product_buf),fp)) == 0) {			
			DBGPRINT(DEBUG_ERROR,"fread file product fail!");
            return -1;		
	}

	snprintf(buf,sizeof(buf),"product model = %s\n",file_product_buf);
	DBGPRINT(DEBUG_TRACE,"buf=%s",buf);
	fclose(fp);
	DBGPRINT(DEBUG_TRACE,"product_buf=%s",product_buf);
	DBGPRINT(DEBUG_TRACE,"file_product_buf=%s",file_product_buf);
	//比较系统的产品型号和升级文件中的产品型号是否一致
	if (strncmp(product_buf,file_product_buf,strlen(product_buf)) != 0) {
		DBGPRINT(DEBUG_ERROR,"check product fail!\n");
		return -1;
	}
	
	//去掉添加的产品型号及image文件的MD5
	fd = open(filename, O_RDWR);
	if (fd < 0) {
		DBGPRINT(DEBUG_ERROR,"open upgrade file fail!\n");
		return -1;
	}
	ftruncate(fd,image_len);
    close(fd);
	
	//计算升级软件的MD5
	fp=fopen(filename, "r+");
	if(fp == NULL) {
		DBGPRINT(DEBUG_ERROR,"open upgrade file fail!\n");
		return -1;
	}
	calculate_digest(fp, 0, pcalc_md5_tmp);
	fclose(fp);

	for(i = 0; i < 16; i++) {
		len = sprintf(ppcalc_md5,"%02x", pcalc_md5_tmp[i]);
		ppcalc_md5 += len;
    }
	snprintf(buf,sizeof(buf),"calc md5 = %s\n", calc_md5_buf);
	DBGPRINT(DEBUG_TRACE,"buf=%s",buf);

	//比较计算出的image MD5与原始的MD5是否相同
	if (strncmp(file_md5_buf,calc_md5_buf,strlen(file_md5_buf)) != 0) {
		DBGPRINT(DEBUG_ERROR,"MD5 check fail\n");
		return -1;
	}
	return 0;
	
}
int check_upload_image(const char *filename)
{
	char buf[256] = {0},pcmd[256] = {0},pbuf[256] = {0},p_ucibuf[256] = {0};
	int ret = 0;
	
	snprintf(pcmd,256,PLATFORM_CHECK_IMAGE ,filename);
	DBGPRINT(DEBUG_TRACE, "cmd: %s\n", pcmd);

	if(ret != 0)
	{
		return (-1);
	}
	return (0);
}

int check_upload_file()
{
	char downfilename[128] = {0};
	FILE * fp;
	char szSetstr[64] = {0};
	char szFilename[64] = {0};
	char szFilenamefull[128] = {0};
    DBGPRINT(DEBUG_TRACE, "==>\n");
	if(is_dir_exist(DOWN_FW_URTL) == -1)
	{
		DBGPRINT(DEBUG_TRACE, "==>\n");
		return -1;
	}
	sprintf(szSetstr, "ls %s |tr '\\n' '\\0'" ,DOWN_FW_URTL);
	fp=popen(szSetstr,"r");
	
	if(NULL != fp)
	{
	    if ((fgets(szFilename,sizeof(szFilename),fp) == NULL)||(strlen(szFilename) == 0)) {
			DBGPRINT(DEBUG_ERROR,"%s: Get szFilename fail !\n", __func__);
		}
		fclose(fp);
	}
	else
	{
		return -1;
	}

	sprintf(szFilenamefull, "%s/%s", DOWN_FW_URTL,szFilename);
	
	DBGPRINT(DEBUG_TRACE, "szFilenamefull=%s==>\n",szFilenamefull);
	if(remove_identification_from_image(szFilenamefull) == -1)
	{
		return -1;
	}

	if(check_upload_image(szFilenamefull) == -1)
	{
		return -1;
	}
	
	return 0;
}
void * os_malloc(void *ptr, size_t size) {

    if (NULL != ptr) {
        free(ptr);
        ptr = NULL;
    }

    ptr = malloc(size + 1);
    if (NULL == ptr) {
        DBGPRINT(DEBUG_ERROR,"malloc fail\n");
        exit(1);
    }
    memset(ptr, 0, size + 1);
    return ptr;
}

void os_free(void *ptr) {

    if (NULL != ptr) {
        free(ptr);
        ptr = NULL;
    }
    return;
}

char *strtok_r_tw(char * __restrict s1, const char * __restrict s2,
                                 char ** __restrict next_start)
{
        register char *s;
        register char *p;

#if 1
        if (((s = s1) != NULL) || ((s = *next_start) != NULL)) {
                //if (*(s += strspn(s, s2))) {
                printf("s=%s\n", s);
                if (*s) {
                        if ((p = strpbrk(s, s2)) != NULL) {
                                *p++ = 0;
                                 if (1 == (p - s))
                                        s = NULL;

                        }
                } else {
                        p = s = NULL;
                }
                *next_start = p;
        }
        return s;
#else
        if (!(s = s1)) {
                s = *next_start;
        }
        if (s && *(s += strspn(s, s2))) {
                if (*(p = s + strcspn(s, s2))) {
                        *p++ = 0;
                }
                *next_start = p;
                return s;
        }
        return NULL;                            /* TODO: set *next_start = NULL for safety? */
#endif
} 


