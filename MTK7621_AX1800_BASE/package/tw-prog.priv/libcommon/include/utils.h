/********************************************************************** 
Copyright (c), 2016-2023, T&W ELECTRONICS(SHENTHEN) Co., Ltd. 
文件名称: utils.h 
文件描述: utils头文件 
修订记录:        
	1. 作者: 伍国祥           
	    日期: 2016-4-28           
	    内容: 创建文件       
**********************************************************************/

#ifndef __util_h__
#define __util_h__

#include <uci.h>

#define JOFREE(p)       {if(p){json_object_put(p);p=NULL;}}

int ucix_add_section(const char *pConfig, const char *pSectionType);
int ucix_add_list(const char *pConfig, const char *pAddStr);
int ucix_del_list(const char *pConfig, const char *pDelStr);
int ucix_rename(const char* pNameStr);
int ucix_set(const char* pSetStr);
int ucix_get(const char* pGetStr, char* pValue, int iLen);
int ucix_delete_byname(const char *pName);
int ucix_delete_section_byoption(const char* pConfigPath, const char* pSectionType,
							const char* pOptionName, const char* pOptionValue);
int ucix_revert(const char* pConfig);
int ucix_commit(const char* pConfig, bool bOverWrite);

int shell_cmd(char *cmd, char *value, int length);

#endif /* #ifndef __util_h__ */



