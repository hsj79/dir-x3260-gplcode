#ifndef IF6_TCP_FUNC_H
#define IF6_TCP_FUNC_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "cJSON.h"

/************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

int if6_TCPRecvPack(char *tcpRecvBuf, bool isCrypt);
int if6_TCPsendStr(char *sendStr, bool isCrypt);

int if6_TCPRecvTimeout(char *tcpRecvBuf, bool isCrypt, int timeout, char *matchStr);
int if6_TCPboot(char *tcpRecvBuf, bool isCrypt, int timeout);
int if6_TCPregister(char *chlgCode, char *tcpRecvBuf, bool isCrypt, int timeout);
int if6_TCPSendHeartbeat(void);
int if6_TCPReport(bool isCrypt, int timeout, char* eType, int resp);

int if6_TCPRequestHandler(cJSON *jsonRecv);


#ifdef __cplusplus
}
#endif

#endif

