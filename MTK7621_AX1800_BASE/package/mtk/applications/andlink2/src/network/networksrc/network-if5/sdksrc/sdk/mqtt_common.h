#ifndef MQTT_COMMON_H
#define MQTT_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTAsync.h"
#if defined(_WRS_KERNEL)
#include <OsWrapper.h>
#endif
#include "cJSON.h"
#include "upDownloadFile.h"


#define MAX_PARAM_NAME_LEN 64
#define MAX_FUNCTION_LEN 32
#define MQTT_BUF_MAX_LEN  8192

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mqttHandle{
	char  handleName[MAX_PARAM_NAME_LEN];
	int (*mqttHandle) (
		  void * context,
		  cJSON* payload
		);
}mqttHandle_t,*mqttHandle_Ptr;

typedef struct functionParameterNode{
	char	functionName[MAX_PARAM_NAME_LEN];	// The Attribute/Action's name
	void     (*parErrorRespFunc)(              // upward response error     
				void * context,
				char * function,
				char * xdata
		     );
	void	 (*parXDataFunc)(                  //upward  report data
				void * context,
				cJSON* payload,
				cJSON * xdata
							
			);							
	int	 (*parXControlFunc)(             // downward  control ,query, error issured 
				void * context,
				cJSON* payload,
				cJSON * xdata
			);					
}functionParamterNode_t,*functionParameterNode_Ptr;


void mqttSubscribeMessageParse(void* context, int datalen, char* data);

int if5_mqtt_xcontrol(void *context,cJSON * payload);
int if5_mqtt_unbind(void* context,cJSON* payload);
int if5_mqtt_up_error_response(void* context, cJSON* payload);


int if5_mqtt_xcontrol_wifiSwitch( void * context,  cJSON* payload, cJSON *xdata);
int if5_mqtt_xcontrol_radioConfig(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_wps(void * context,  cJSON* payload ,cJSON *xdata);

int if5_mqtt_xcontrol_macFilter(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_reboot(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_ledControl(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_roamingConfig(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_deviceLimit(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_wifiParameterSync(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_timerTask(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xcontrol_file(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xquery_apConfigInfo(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xquery_upLinkStatus(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xquery_staInfo(void * context,  cJSON* payload, cJSON*xdata);

int if5_mqtt_xquery_wifiStats(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xquery_allDeviceLimit(void * context,  cJSON* payload, cJSON *xdata);

int if5_mqtt_xquery_allTimerTask(void * context,  cJSON* payload, cJSON *xdata);
int if5_mqtt_data_report(char * xdata);

int if5_store_message_clean( );


int if5_mqtt_event_xdata_file(int respCode,char* respCont);

int if5_mqtt_xcontrol_Log( void * context,  cJSON* payload,cJSON *xdata);
int if5_mqtt_xcontrol_SelfDetect( void * context,  cJSON* payload,cJSON *xdata);




#ifdef __cplusplus
}
#endif
  
#endif


