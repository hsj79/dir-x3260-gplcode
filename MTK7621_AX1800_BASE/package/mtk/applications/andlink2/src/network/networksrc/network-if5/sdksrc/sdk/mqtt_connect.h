#ifndef MQTT_CONNECT_H
#define MQTT_CONNECT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTAsync.h"

#if defined(_WRS_KERNEL)
#include <OsWrapper.h>
#endif

//#define SUBTOPIC    "/device/CMCC-30103-045FA775B4CD/downward"
//#define PUBTOPIC    "/device/CMCC-30103-045FA775B4CD/upward"
//#define TRUSTSTORE  "./ssl/test-root-ca.crt"
#define QOS         1
#define TIMEOUT     10000L

#define URL_MAX_LEN 128



#ifdef __cplusplus
extern "C" {
#endif

int if5_mqtt_publish(void* context, char* data);
int if5_mqtt_connect();

typedef void if5MqttPublishData(void* context, char* data);


#ifdef __cplusplus
}
#endif
  
#endif






