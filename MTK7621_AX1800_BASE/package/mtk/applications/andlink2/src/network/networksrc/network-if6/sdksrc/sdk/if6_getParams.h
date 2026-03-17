#ifndef IF6_GETPARAMS_H  
#define IF6_GETPARAMS_H 

#include <stdio.h>

int if6_GetBootParams(char* strParams);
int if6_GetRegisterParams(char* strParams, char *chlgCode);
int if6_GetHeartbeatParams(char* strParams);
int if6_GetPluginParams(char* strParams, int resp, char *devRnd);
int if6_GetReportParams(char* strParams, char* eType, int resp);
int if6_GetReportJson(char* eType, int respCode, cJSON *jsonroot);

#endif
