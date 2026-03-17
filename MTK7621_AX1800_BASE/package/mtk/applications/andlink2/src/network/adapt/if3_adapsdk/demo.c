#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "network_pub.h"


/******************************************************************
* @name: int main()
* @brief:
* @param:
* @ return: 0成功，非0失败
******************************************************************/
int main(int argc, char* argv[])
{
#if 0
	int mode = NETWOKR_MODE_WIRED; //local 有线
    //设置模式:有线/wifi
	if(argc >= 2){
		if(0 == strcmp(argv[1], "wireless")){
			mode = NETWOKR_MODE_WIRELESS;
            printf("%s %d: wireless\n",__FUNCTION__, __LINE__);
		}
	}
	setNetworkMode(mode);

    //快连模式
	if(argc >= 3){
		if(0 == strcmp(argv[2], "qlink")){
			printf("%s %d: demo qlinkMode mode\n",__FUNCTION__, __LINE__);
			qlinkMode();
		}
	}

    //coap 日志
    //coap_set_log_level(LOG_DEBUG);
#endif

    LogWrite(INFO,"%s %d: %s",__FUNCTION__, __LINE__,"demo test");
    network_start();
//	config_init();
//	if6_start();
    while(1)
    	{
    	 sleep(1);
    	}

    return 0;
}


