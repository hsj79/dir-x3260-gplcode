#ifndef IF6_UDP_FUNC_H
#define IF6_UDP_FUNC_H

 #include <stdio.h>
 #include <stdlib.h>
 #include <unistd.h>
 #include <string.h>

/************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

int if6_UDPboot(char *udpRecvBuf, bool isCrypt, int timeout);
int if6_UDPregister(char *chlgCode, char *udpRecvBuf, bool isCrypt, int timeout);
int if6_UDPSendPlugin(char *udpRecvBuf, bool isCrypt, int timeout, int resp, char *devRnd);
int if6_UDPSendHeartbeat(void);


#ifdef __cplusplus
}
#endif

#endif

