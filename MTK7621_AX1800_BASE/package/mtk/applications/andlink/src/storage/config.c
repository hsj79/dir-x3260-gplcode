#include <config.h>
#include <utils.h>


#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdarg.h>
#include <string.h>

char *get_key_string(char *section, char *key, char *filename) {
    FILE *fp;
    char szLine[1024];
    char tmpstr[1024];
    static char result[1024];
    int rtnval;
    int i = 0, head = 0, tail = 0;
    int flag = 0;
    char *tmp;

    memset(tmpstr, 0, 1024);
    memset(result, 0, 1024);
    if((fp = fopen(filename, "r")) == NULL) {
        DBGPRINT(DEBUG_ERROR, "filename: %s, no such file exist\n", filename);
        return NULL;
    }
    while(!feof(fp)) {
        rtnval = fgetc(fp);
        if(rtnval == EOF) {
            break;
        } else {
            szLine[i++] = rtnval;
        }
        if(rtnval == '\n') {
#ifndef WIN32
            i--;
#endif
            szLine[--i] = '\0';
            i = 0;
            tmp = strchr(szLine, '=');

            if(( tmp != NULL )&&(flag == 1)) {
                if(strstr(szLine,key)!=NULL) {
                    if ('#' == szLine[0]) {
                    } else if ( '/' == szLine[0] && '/' == szLine[1] ) {

                    } else {
                        strcpy(tmpstr,tmp+1);

                        while(tmpstr[head] == ' ')
                            head ++;
                        tail = strlen(tmpstr) - 1;
                        while(tmpstr[tail] == ' ')
                            tail --;
                        strncpy(result, tmpstr+head, tail-head+1);
                        fclose(fp);
                        return result;
                    }
                }
            } else {
                strcpy(tmpstr,"[");
                strcat(tmpstr,section);
                strcat(tmpstr,"]");
                if( strncmp(tmpstr,szLine,strlen(tmpstr)) == 0 ) {
                    flag = 1;
                }
            }
        }
    }
    fclose(fp);
    return NULL;
}



char *get_dat_value(char *dat_file, char *key, char *value){
    FILE *fd;
    char * temp_data = NULL;
    char * temp_data_start = NULL;
    char *temp_value = NULL;
    printf("\ndat_file:%s!\n", dat_file);
    printf("key:%s,len = %d\n", key, strlen(key));
    if (!dat_file || !key || !value) {
        DBGPRINT(DEBUG_ERROR,"input invalide parameter!\n");
        return NULL;
    }
    fd = fopen(dat_file, "r");
    if (!fd) {
        perror("cant not open file!");
        return NULL;
    }
    temp_data = (char *)malloc(sizeof(char) * 128);
    temp_data_start = temp_data;
    if (temp_data == NULL) {
        perror("malloc fail!");
        return NULL;
    }
    while (!feof(fd)) {
        memset(temp_data, 0, 128);
        fgets(temp_data, 128, fd);
        if (!memcmp(temp_data, key, strlen(key))) {
            while (*(temp_data + strlen(key)) != '=') {
                temp_data++;
            }
            temp_value = temp_data + strlen(key) + 1;
            while (*(temp_data + strlen(key) + 1) != ';' && *(temp_data + strlen(key) + 1) != '\n') {
                temp_data++;
            }
            *(temp_data + strlen(key) + 1) = '\0';
            if (strlen(temp_value) != 0) {
                memcpy(value, temp_value, strlen(temp_value) + 1);
                fclose(fd);
                if (NULL != temp_data_start){
                    free(temp_data_start);
                    temp_data_start = NULL;
                }
                return value;
            }
            else {
                fclose(fd);
                if (NULL != temp_data_start){
                    free(temp_data_start);
                    temp_data_start = NULL;
                }
                return NULL;
            }
        }
        
    }
    fclose(fd);
    if (NULL != temp_data_start){
        free(temp_data_start);
        temp_data_start = NULL;
    }
    return NULL;
}

/*************************************************
*
*Function name : get_mbss_dat_value()
*Description   : get data file of mbss config in dat file
*Parameter    :
*        @dat_file£» dat file path
*        @key £» key word
*        @value : value output
*        @val_idx : value idx
*Return        :
*        0: Success, Other fail
*other         :
*        NA
*************************************************/
int get_mbss_dat_value(char *dat_file, char *key, char *value, int val_idx){
	FILE *fd;
	char * temp_data = NULL;
	char * temp_data_start = NULL;
	char *temp_value = NULL;
	char *segmta_char = NULL;
	int idx = 0;
	DBGPRINT(DEBUG_TRACE,"\ndat_file:%s!\n", dat_file);
	DBGPRINT(DEBUG_TRACE,"key:%s,len = %d\n", key, strlen(key));
	if (!dat_file || !key || !value) {
		DBGPRINT(DEBUG_ERROR,"input invalide parameter!\n");
		return -1;
	}
	fd = fopen(dat_file, "r");
	if (!fd) {
		perror("cant not open file!");
		return -1;
	}
	temp_data = (char *)malloc(sizeof(char) * 128);
	temp_data_start = temp_data;

	if (temp_data == NULL) {
		perror("malloc fail!");
		return -1;
	}

	while (!feof(fd)) {
		memset(temp_data, 0, 128);
		fgets(temp_data, 128, fd);
		/*find Primary key*/
		if (!memcmp(temp_data, key, strlen(key))) {
			/*search Secondary key*/
			if (strstr(temp_data, "=")) {
				temp_data = strstr(temp_data, "=") + 1;
			}
			/*move space tab*/	 
			while (* temp_data == ' ') {
				temp_data++;
			}
			temp_value = temp_data ;/*move this ponter to value*/
			/*search Segmentation symbol*/
			if(val_idx > 0 && strstr(temp_value, ";")) {
				 DBGPRINT(DEBUG_TRACE,"temp_value : %s\n", temp_value);
				 while (NULL !=(segmta_char = strstr(temp_value, ";")) ||
						NULL !=(segmta_char = strstr(temp_value, "\n"))) {
					memset(value , 0, strlen(value));
					memcpy(value, temp_value, segmta_char- temp_value);
					idx ++;
					if (idx > 4)
						break;
					if (idx == val_idx) {
						DBGPRINT(DEBUG_TRACE,"break, value[%d]: %s\n", idx, value);
						break;
					}
					temp_value = segmta_char + 1;
				}
			}else {
				/*only one value*/
				memset(value , 0, strlen(value));
				memcpy(value, temp_data, strlen(temp_data));/*remove '\n'*/
				DBGPRINT(DEBUG_TRACE,"value[%d]: %s\n", idx, value);
			}
			

			fclose(fd);
			os_free(temp_data_start);
			return 0;
		}
		
	}
	fclose(fd);
	os_free(temp_data_start);
	return -1;
}


char get_wifi_dat_para(wifi_table *table) {
    char *key_authmode = "AuthMode";
    char *value_authmode = NULL;
    char *key_wpapsk = "WPAPSK";
    char *value_wpapsk = NULL;
    char *key_maxstanum = "MaxStaNum";
    char *value_maxstanum = NULL;
    char *key_hidessid = "HideSSID";
    char *value_hidessid = NULL;
    char *dat_file = NULL;
    //char ssidkey[][16]={"SSID","SSID1","SSID2","SSID3","SSID4"};
    char wapskkey[][16]={"WPAPSK","WPAPSK1","WPAPSK2","WPAPSK3","WPAPSK4"};
    iface *inf = NULL;
    unsigned int idx = 0;
    unsigned int mbss_2g_flg = 0;
    unsigned int mbss_5g_flg = 0;
    unsigned int inf_idx = 0;
    unsigned int val_idx = 0;
    DBGPRINT(DEBUG_TRACE,"==> IN\n");

    /*judge whether it's mbss mode*/
    for(idx = 0; idx < table->infCnt; idx++) {
        inf = &table->inf[idx];
        if (inf && inf->isSTA == SOFT_AP_MODE){
            if ( inf->band == BAND_24G ){
                DBGPRINT(DEBUG_TRACE,"%s, 2G BAND is in mbss Mode\n", inf->inf_name);
                mbss_2g_flg = 1;
            }
            if ( inf->band == BAND_5G ){
                DBGPRINT(DEBUG_TRACE,"%s, 5G BAND is in mbss Mode\n", inf->inf_name);
                mbss_5g_flg = 1;
            }
        }
    }
    
    for (idx = 0; idx < table->infCnt; idx++) {
        inf = &table->inf[idx];
        DBGPRINT(DEBUG_INFO,"idx: %d:%s\n", idx, inf->inf_name);
        if (inf && (inf->isSTA==AP_MODE || inf->isSTA == SOFT_AP_MODE) && (inf->band == BAND_24G || inf->band == BAND_5G)) {
            DBGPRINT(DEBUG_TRACE,"%s\n", inf->inf_name);
            /*band mbss flage*/
            if (inf->band == BAND_24G){
                dat_file = table->datpath24G;
                if (mbss_2g_flg) {
                    inf->is_mbss = 1;
                }
            }else if(inf->band == BAND_5G)
            {
                dat_file = table->datpath5G;
                if (mbss_5g_flg) {
                    inf->is_mbss = 1;
                }
            }
            DBGPRINT(DEBUG_TRACE,"%s\n", dat_file);
            /*authmod*/
            if (value_authmode){
                free(value_authmode);
                value_authmode = NULL;
            }
            value_authmode = (char *)malloc(128);
            if (NULL == value_authmode){
                perror("malloc fail\n");
                return -1;
            }
            memset(value_authmode, 0, 128);
            if (inf->is_mbss){
                inf_idx = (inf->index <=4 ? inf->index : (inf->index - 4));
            }else {
                inf_idx = 0;
            }
            val_idx = inf_idx;
            get_mbss_dat_value(dat_file, key_authmode, value_authmode, inf_idx);
            DBGPRINT(DEBUG_TRACE,"%s:%s\n",key_authmode, value_authmode);
            if ((strcmp(value_authmode, "OPEN") == 0)) {
                inf->securityMode = SECMODE_NONE;
            }
            else if (strcmp(value_authmode,"SHARED") == 0) {
                inf->securityMode = SECMODE_WEP_64;
            }
            else if (strcmp(value_authmode, "WPAPSK") == 0) {
                inf->securityMode = SECMODE_WPA_PERSONAL;
            }
            else if (strcmp(value_authmode, "WPA2PSK") == 0) {
                inf->securityMode = SECMODE_WPA2_PERSONAL;
            }
            else if (strcmp(value_authmode, "WPAPSKWPA2PSK") == 0) {
                inf->securityMode = SECMODE_MIXED_WPAPSK2;
            } else {
                DBGPRINT(DEBUG_ERROR,"ERROR:%s:%s\n",key_authmode, value_authmode);
            }
            //free
            if (value_authmode){
                free(value_authmode);
                value_authmode = NULL;
            }
            
            /*passwd*/
            if (value_wpapsk){
                free(value_wpapsk);
                value_wpapsk = NULL;
            }
            value_wpapsk = (char *)malloc(128);
            if (NULL == value_wpapsk){
                perror("malloc fail\n");
                return -1;
            }
            memset(value_wpapsk, 0, 128);
            /*mbss mode convert interface idx*/
            if (inf->is_mbss){
                inf_idx = (inf->index <=4 ? inf->index : (inf->index - 4));
                key_wpapsk = wapskkey[inf_idx];
            }else {
                inf_idx = 0;
                key_wpapsk = wapskkey[inf_idx];
            }
            val_idx  = 0;
            if (0 == get_mbss_dat_value(dat_file, key_wpapsk, value_wpapsk, val_idx)){
                memcpy(inf->passwd, value_wpapsk, strlen(value_wpapsk)-1);
                DBGPRINT(DEBUG_TRACE,"%s:%s\n", key_wpapsk, inf->passwd);
            }
            //free
            if (value_wpapsk){
                free(value_wpapsk);
                value_wpapsk = NULL;
            }
            
            //maxassocnum
            if (value_maxstanum){
                free(value_maxstanum);
                value_maxstanum = NULL;
            }
            value_maxstanum = (char *)malloc(128);
            if (NULL == value_maxstanum){
                perror("malloc fail\n");
                return -1;
            }
            memset(value_maxstanum, 0, 128);
            if (0 == get_mbss_dat_value(dat_file, key_maxstanum, value_maxstanum, 0)){
                DBGPRINT(DEBUG_TRACE,"%s:%s\n",key_maxstanum, value_maxstanum);
                inf->maxAssocNum = atoi(value_maxstanum);
            }
            //free
            if (value_maxstanum){
                free(value_maxstanum);
                value_maxstanum = NULL;
            }
            
            //hide ssid
            if (value_hidessid){
                free(value_hidessid);
                value_hidessid = NULL;
            }
            value_hidessid = (char *)malloc(128);
            if (NULL == value_hidessid){
                perror("malloc fail\n");
                return -1;
            }
            memset(value_hidessid, 0, 128);
            /*mbss mode convert value idx*/
            if (inf->is_mbss){
                val_idx = (inf->index <=4 ? inf->index : (inf->index - 4));
            }else {
                val_idx = 0;
            }
            if (0 == get_mbss_dat_value(dat_file, key_hidessid, value_hidessid, val_idx)){
                DBGPRINT(DEBUG_TRACE,"%s:%s\n",key_hidessid, value_hidessid);
                inf->hide_ssid= atoi(value_hidessid);
            }
            /*free*/
            if (value_hidessid){
                free(value_hidessid);
                value_hidessid = NULL;
            }

        }
    }
    DBGPRINT(DEBUG_TRACE,"<== OUT\n");
    return 0;
}

int get_key_int(char *title, char *key, char *filename) {
    return atoi(get_key_string(title,key,filename));
}

