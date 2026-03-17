/********************************************************************** 
Copyright (c), 2016-2023, T&W ELECTRONICS(SHENTHEN) Co., Ltd. 
文件名称: utils.c 
文件描述: 通用util 接口 
修订记录:        
	1. 作者: 伍国祥           
	    日期: 2016-4-28           
	    内容: 创建文件       
**********************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <uci.h>
#include <sys/file.h>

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

static struct uci_context * ctx = NULL; //定义一个UCI上下文的静态变量.  

static inline void ucix_init()
{
	if (!ctx)
	{
		ctx = uci_alloc_context();	
	}	
}

static inline void ucix_destroy()
{
	if (ctx)
	{
		uci_free_context(ctx);  
		ctx = NULL; 	
	}
}

/*************************************************************************
功能: 添加UCI section配置
参数: 
	pConfig-->配置名
	pSectionType-->section类型名
	
返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_add_section(const char *pConfig, const char *pSectionType)
{
	struct uci_package *p = NULL;
	struct uci_section *s = NULL;
	int ret;

	ucix_init();

    ret = uci_load(ctx, pConfig, &p);
	if (UCI_OK != ret)		
	{
		//trace(3, T("uci load %s failed\n"), pConfig);
        ret = -1;
		goto ADD_SETCTION_END;
    }	

    ret = uci_add_section(ctx, p, pSectionType, &s);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci add section %s failed\n"), pSectionType);
        ret = -1;
		goto ADD_SETCTION_END;
    }	

    ret = uci_save(ctx, p);
	if (UCI_OK != ret)		
	{
		//trace(3, T("uci save %s failed\n"), pConfig);
        ret = -1;
		goto ADD_SETCTION_END;
    }	

ADD_SETCTION_END:
	ucix_destroy();
    return ret;	

}

int ucix_get_section(const char *pConfig, const char *pStr, char *pvalue, char *pRetCfg)
{
	struct uci_package *p = NULL;
	struct uci_element *e;
  	const char *value = NULL;
	
	int ret;

	ucix_init();
	
    ret = uci_load(ctx, pConfig, &p);
	if (UCI_OK != ret)		
	{
		//trace(3, T("uci load %s failed\n"), pConfig);
        ret = -1;
		goto GET_SETCTION_END;
    }	
	

    uci_foreach_element(&p->sections, e)  
    {

        struct uci_section *s = uci_to_section(e);  
        if (NULL != (value = uci_lookup_option_string(ctx, s, pStr)))  
        {  
      
        	if(0 == strcmp(pvalue, value))
        	{
        		printf("pvalue=%s\n", pvalue);
	        	printf("value = %s\n", value);
	        	printf("name=%s\n", s->e.name);
			strcpy(pRetCfg, s->e.name);
        	}
        }  		
    }

    uci_unload(ctx, p); // 释放 pkg   

GET_SETCTION_END:
    ucix_destroy();
    printf("ucix_get_section end\n");   	
    return ret;	

}

int ucix_get_section_num(const char *pConfig, int *num)
{
	struct uci_package *p = NULL;
	struct uci_element *e;
	
	int ret;

	ucix_init();

    ret = uci_load(ctx, pConfig, &p);
	if (UCI_OK != ret)		
	{
		//trace(3, T("uci load %s failed\n"), pConfig);
        ret = -1;
		goto GET_SETCTION_NUM_END;
    }	

    uci_foreach_element(&p->sections, e)  
    {
	++*num;		
    }
    uci_unload(ctx, p); // 释放 pkg   

GET_SETCTION_NUM_END:
    ucix_destroy();
    return ret;	

}

/*************************************************************************
功能: 添加UCI list配置
参数: 
	pConfig-->配置名
	pAddStr--><config>.<section>.<option>=<string>
	
返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_add_list(const char *pConfig, const char *pAddStr)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pAddStrDup = strdup(pAddStr);

	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pAddStrDup, true);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci lookup ptr %s failed\n"), pAddStrDup);
		ret = -1;
		goto ADD_LIST_END;
	}	

	ret = uci_add_list(ctx, &ptr);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci add list %s failed\n"), pAddStrDup);
		ret = -1;
		goto ADD_LIST_END;
	}		

	ret = uci_save(ctx, ptr.p);
	if (ret != UCI_OK)
	{
	//	trace(3, T("uci save %s failed\n"), pAddStrDup);
		ret = -1;
		goto ADD_LIST_END;		
	}			
	
ADD_LIST_END:
	ucix_destroy(); 
	free(pAddStrDup);
	return ret;
}

/*************************************************************************
功能: 删除UCI list配置
参数: 
	pConfig-->配置名
	pDelStr--><config>.<section>.<option>=<string>
	
返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_del_list(const char *pConfig, const char *pDelStr)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pDelStrDup = strdup(pDelStr);

	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pDelStrDup, true);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci lookup ptr %s failed\n"), pDelStrDup);
		ret = -1;
		goto DEL_LIST_END;
	}	

	ret = uci_del_list(ctx, &ptr);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci del list %s failed\n"), pDelStrDup);
		ret = -1;
		goto DEL_LIST_END;
	}		

	ret = uci_save(ctx, ptr.p);
	if (ret != UCI_OK)
	{
	//	trace(3, T("uci save %s failed\n"), pDelStrDup);
		ret = -1;
		goto DEL_LIST_END;		
	}			
	
DEL_LIST_END:
	ucix_destroy(); 
	free(pDelStrDup);
	return ret;
}


/*************************************************************************
功能: 对UCI setction/option 重新命名
参数: 
	pNameStr--> <config>.<section>[.<option>]=<name>

返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_rename(const char* pNameStr)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pNameDup = strdup(pNameStr);

	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pNameDup, true);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci lookup ptr %s failed\n"), pNameDup);
        ret = -1;
		goto RENAME_END;
    }	

	ret = uci_rename(ctx, &ptr);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci rename %s failed\n"), pNameDup);
        ret = -1;
		goto RENAME_END;
    }		

	ret = uci_save(ctx, ptr.p);
	if (ret != UCI_OK)
	{
	//	trace(3, T("uci save %s failed\n"), pNameDup);
        ret = -1;
		goto RENAME_END;		
	}			
	
RENAME_END:
	ucix_destroy();	
	free(pNameDup);
	return ret;
}

/*************************************************************************
功能: 设置UCI option 
参数: 
	pSetStr--> <config>.<section>[.<option>]=<value>

返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_set(const char* pSetStr)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pSetStrDup = strdup(pSetStr);
	FILE *fpLock = NULL;
	int   fd = 0;

	if ((fpLock = fopen("/var/file_lock.andlink", "r+b")) != NULL)
	{
		fd = fileno(fpLock);
		flock(fd, LOCK_EX);
		//DBGPRINT(DEBUG_TRACE, "file set lock andlink!\n");
	}

	//trace(3, T("ucix_set:  %s \n"), pSetStrDup);
	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pSetStrDup, true);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci lookup ptr %s failed\n"), pSetStrDup);
        ret = -1;
		goto SET_END;
    }	

	ret = uci_set(ctx, &ptr);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci set %s failed\n"), pSetStrDup);
        ret = -1;
		goto SET_END;
    }		

	ret = uci_save(ctx, ptr.p);
	if (ret != UCI_OK)
	{
	//	trace(3, T("uci save %s failed\n"), pSetStrDup);
        ret = -1;
		goto SET_END;		
	}		
	
SET_END:

	ucix_destroy();	
	if(NULL != fpLock)
	{
		flock(fd, LOCK_UN);
		fclose(fpLock);
		//DBGPRINT(DEBUG_TRACE, "file set unlock andlink!\n");
	}
	free(pSetStrDup);
	return ret;
}

/*************************************************************************
功能: 设置UCI option 
参数: 
	pConfigStr--> <config>.<section>[.<option>]
	pValue	 --> config value

返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_set_value(const char* pConfigStr, const char* pValue)
{
	int ret = UCI_OK;
	int buf_len = 0;
	char *pSetStr = NULL;
	
	if (!pConfigStr || !pValue)
		return -1;

	buf_len = strlen(pConfigStr) + strlen(pValue) + 2;

	pSetStr = (char *)malloc(buf_len);
	if (!pSetStr)
		return -1;
	
	memset(pSetStr, 0, buf_len);

	snprintf(pSetStr, buf_len, "%s=%s", pConfigStr, pValue);
	ret = ucix_set(pSetStr);
	
//SET_END:
	free(pSetStr);
	return ret;
}


/*************************************************************************
功能: 获取UCI 配置值
参数: 
	pGetStr--> <config>.<section>[.<option>]
	pValue-->UCI配置值存放buffer
	iLen-->buffer 长度

返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_get(const char* pGetStr, char* pValue, int iLen)
{
	struct uci_element *e;
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pGetStrDup = strdup(pGetStr);	
	FILE *fpLock = NULL;
	int   fd = 0;

	if ((fpLock = fopen("/var/file_lock.andlink", "r+b")) != NULL)
	{
		fd = fileno(fpLock);
		flock(fd, LOCK_EX);
		//DBGPRINT(DEBUG_TRACE, "file commit lock andlink!\n");
	}

	if (!pValue || !iLen)
	{
	//	trace(3, T("value buf %p is empty\n"), pValue);
        ret = -1;
		goto GET_END;
    }			

	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pGetStrDup, true);
	if (UCI_OK != ret)		
	{
	//	trace(3, T("uci lookup ptr %s failed\n"), pGetStrDup);
        ret = -1;
		goto GET_END;
    }	

    if (!(ptr.flags & UCI_LOOKUP_COMPLETE)) 
	{
        ret = -1;
		goto GET_END;
    }	

	e = ptr.last;

	switch(e->type) 
	{
		case UCI_TYPE_SECTION:		
				strncpy(pValue, ptr.s->type, iLen);				
				break;
		case UCI_TYPE_OPTION:
			switch(ptr.o->type)
			{
				case UCI_TYPE_STRING:				
					strncpy(pValue, ptr.o->v.string, iLen);					
					break;
				case UCI_TYPE_LIST:			
	                uci_foreach_element(&ptr.o->v.list, e) 
					{
						if (0 == strlen(pValue))
							strncpy(pValue, e->name, iLen);
						else
							snprintf(pValue, iLen, "%s %s", pValue, e->name);
	                }						
					break;
				default:	
					ret = -1;					
					break;
			}
			break;
		default:
				ret = -1;
				break;
	}		

GET_END:
	ucix_destroy();	
	if(NULL != fpLock)
	{
		flock(fd, LOCK_UN);
		fclose(fpLock);
		//DBGPRINT(DEBUG_TRACE, "file commit unlock andlink!\n");
	}
	free(pGetStrDup);
	return ret;
}


/*************************************************************************
功能: 删除UCI 配置
参数: 
	pName--> <config>[.<section>[[.<option>][=<id>]]]

返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_delete_byname(const char *pName)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pNameDup = strdup(pName);
	
	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pNameDup, true);
	if (UCI_OK != ret)		
	{
//		trace(3, T("uci lookup ptr %s failed\n"), pNameDup);
        ret = -1;
		goto DEL_BYNAME_END;
    }	

	ret = uci_delete(ctx, &ptr);
	if (ret != UCI_OK)
	{
//		trace(3, T("uci delete %s failed\n"), pNameDup);
        ret = -1;
		goto DEL_BYNAME_END;		
	}

	ret = uci_save(ctx, ptr.p);
	if (ret != UCI_OK)
	{
//		trace(3, T("uci save %s failed\n"), pNameDup);
        ret = -1;
		goto DEL_BYNAME_END;		
	}	

DEL_BYNAME_END:
	ucix_destroy();
	free(pNameDup);
	return ret;		
}

/*************************************************************************
功能: 根据option删除UCI 配置
参数: 
	pConfigPath-->uci配置文件路径
	pSectionType--> 要删除的section类型
	pOptionName--> option名称
	pOptionValue--> option值

返回: UCI_OK/其他错误码
备注: 当pOptionName和pOptionValue为NULL时，
		删除所有类型为pSectionType的sections
*************************************************************************/
int ucix_delete_section_byoption(const char* pConfigPath, const char* pSectionType,
							const char* pOptionName, const char* pOptionValue)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pNameDup = NULL;
	struct uci_package * pkg = NULL;  
    struct uci_element *e, *tmp;
	char DelStr[64] = {0};
	const char *pOption = NULL;

	if (!pConfigPath || !strlen(pConfigPath))
	{
//		trace(3, T("ConfigPath can not be empty!!!\n"));	
		return -1;
	}

	if (!pSectionType || !strlen(pSectionType))
	{
//		trace(3, T("SectionType can not be empty!!!\n"));	
		return -1;
	}

	ucix_init();
	
    if (UCI_OK != uci_load(ctx, pConfigPath, &pkg))  
        goto DEL_BYOPTION_END;

	uci_foreach_element_safe(&pkg->sections, tmp, e)  
    {  
        struct uci_section *s = uci_to_section(e);
		int iDelFlg = 0;					

		if (!strncmp(s->type, pSectionType, strlen(pSectionType)))
		{	
			if (pOptionName && pOptionValue)
			{
				pOption = uci_lookup_option_string(ctx, s, pOptionName);

				if (!pOption)
				{
					continue;
				}

				if (!strcmp(pOption, pOptionValue)) 
				{			
					iDelFlg = 1;
				}
			}
			else if (!pOptionName && !pOptionValue)
			{
				iDelFlg = 1;			
			}

			if (iDelFlg)
			{
				snprintf(DelStr, sizeof(DelStr), "%s.%s", pkg->e.name, s->e.name);		
				pNameDup = strdup(DelStr);
				
				ret = uci_lookup_ptr(ctx, &ptr, pNameDup, true);
				if (UCI_OK != ret)		
				{
	//				trace(3, T("uci lookup ptr %s failed\n"), pNameDup);
			        ret = -1;
					goto DEL_BYOPTION_END;
			    }	

				ret = uci_delete(ctx, &ptr);
				if (ret != UCI_OK)
				{
	//				trace(3, T("uci delete %s failed\n"), pNameDup);
			        ret = -1;
					goto DEL_BYOPTION_END;		
				}

				ret = uci_save(ctx, ptr.p);
				if (ret != UCI_OK)
				{
	//				trace(3, T("uci save %s failed\n"), pNameDup);
			        ret = -1;
					goto DEL_BYOPTION_END;		
				}						
			}
		}		
    }	

DEL_BYOPTION_END:	
    uci_unload(ctx, pkg);		
	ucix_destroy();
	if (pNameDup)
	{
		free(pNameDup);
	}	
	return ret;			
}


/*************************************************************************
功能: 回滚UCI 配置修改
参数: 
	pConfig--><config>[.<section>[.<option>]]


返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_revert(const char* pConfig)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pConfigDup = strdup(pConfig);
	FILE *fpLock = NULL;
	int   fd = 0;

	if ((fpLock = fopen("/var/file_lock.andlink", "r+b")) != NULL)
	{
		fd = fileno(fpLock);
		flock(fd, LOCK_EX);
		//DBGPRINT(DEBUG_TRACE, "file commit lock andlink!\n");
	}

	ucix_init();

	ret = uci_lookup_ptr(ctx, &ptr, pConfigDup, true);
	if (UCI_OK != ret)		
	{
//		trace(3, T("uci lookup ptr %s failed\n"), pConfigDup);
        ret = -1;
		goto REVERT_END;
    }	

	ret = uci_revert(ctx, &ptr);
	if (UCI_OK != ret)		
	{
//		trace(3, T("uci revert %s failed\n"), pConfigDup);
        ret = -1;
		goto REVERT_END;
    }	
	
REVERT_END:
	
	ucix_destroy();	
	if(NULL != fpLock)
	{
		flock(fd, LOCK_UN);
		fclose(fpLock);
		//DBGPRINT(DEBUG_TRACE, "file commit unlock andlink!\n");
	}
	free(pConfigDup);
	return ret;
}

/*************************************************************************
功能: 提交UCI 配置修改
参数: 
	pConfig-->配置名

返回: UCI_OK/其他错误码
备注:
*************************************************************************/
int ucix_commit(const char* pConfig, bool bOverWrite)
{
	struct uci_ptr ptr;
	int ret = UCI_OK;
	char *pConfigDup = strdup(pConfig);
	FILE *fpLock = NULL;
	int   fd = 0;

	if ((fpLock = fopen("/var/file_lock.andlink", "r+b")) != NULL)
	{
		fd = fileno(fpLock);
		flock(fd, LOCK_EX);
		//DBGPRINT(DEBUG_TRACE, "file commit lock andlink!\n");
	}
	
	ucix_init();
	ret = uci_lookup_ptr(ctx, &ptr, pConfigDup, true);
	if (UCI_OK != ret)		
	{
		//trace(3, T("uci lookup ptr %s failed\n"), pConfigDup);
        ret = -1;
		goto COMMIT_END;
    }	

	ret = uci_commit(ctx, &ptr.p, bOverWrite);
	if (UCI_OK != ret)		
	{
		//trace(3, T("uci commit %s failed\n"), pConfigDup);
        ret = -1;
		goto COMMIT_END;
    }	

	if (ptr.p)
	{
		uci_unload(ctx, ptr.p);
	}
COMMIT_END:

	ucix_destroy();
	
	if(NULL != fpLock)
	{
		flock(fd, LOCK_UN);
		fclose(fpLock);
		//DBGPRINT(DEBUG_TRACE, "file commit unlock andlink!\n");
	}
	
	free(pConfigDup);
	return ret;
}

char *cs_uci_get_wifi(char *ptype, const char *cContext, char *value, int len)
{
	char cmd[256] = { 0 };

	memset(value, 0, len);
	sprintf(cmd, "uci -q get wireless.%s.%s", ptype, cContext);
	ucix_get(cmd,value,sizeof(value));

	//dprintf("%s=%s.\n", cmd, value);
	return value;
}
int cs_uci_set_wifi(char *ptype, const char *cContext, char *value)
{
	char cmd[256] = { 0 };

	sprintf(cmd, "wireless.%s.%s", ptype, cContext);
		
	ucix_set_value(cmd, value);

	return 0;
}

