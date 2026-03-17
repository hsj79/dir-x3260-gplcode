#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <string.h>
#include <sys/time.h>
#include <coap_list.h>
#include <queue.h>

#include <cJSON.h>
#include "utils.h"
#include <andlink.h>
#include <if6_session.h>
#include <constants.h>
#include <if6_tx.h>
#include <if6_rx.h>
#include <message_handle.h>
#include <constants.h>
#include <if6_request_handler.h>
#include <if6_state_machine.h>
#include <if6_crypto.h>

pthread_mutex_t hnd_queue_mutex;
pthread_mutex_t rx_queue_mutex;

extern LinkQueue if6_event_q;//if6 event queue

static int if6_udp_skd = -1;
static int if6_tcp_skd = -1;

static int tcp_rx_thread_flg = 0;
static int udp_rx_thread_flg = 0;

//解决陕西贝尔平台兼容问题(20200520)
extern unsigned char SZServer[16];
extern unsigned int SZUDPPort;
extern unsigned int SZTCPPort;

//#define DEFAULT_GW_IP "192.168.1.3"
#define DEFAULT_LC_IP "192.168.1.1"


#define IF6_UDP_SERVPORT 9007
#define IF6_UDP_CLNTPORT 9007

#define IF6_TCP_PORT 9005

#define MAX_LEN 1024

andlink_context *if6_sess_al_ctx = NULL;

/*udp sockaddr*/
static struct sockaddr_in g_udpserv_addr;
static struct sockaddr_in g_tcpserv_addr;

/*************handlder_queue and response queue***************/
static request_handler_node_t *handler_queue;
static response_data_node_t *if6_udp_rx_queue;
static response_data_node_t *if6_tcp_rx_queue;
/*************************************************************/

/*UDP listen thread function*/
static void *if6udp_pthread_recv(void *param);
/*TCP listen thread function*/
static void *if6tcp_pthread_recv(void *param);

/*local use api*/
int if6_message_classify(char *revbuf, tcp_udp_status_t tcp_udp_type);

typedef struct {
    char *method_name;
    request_handler_t handler_func;
}if6_handler;

static if6_handler if6_hnd[] = {
    {"WiFiParameterSync", if6_hnd_set_wifi_parm_sync},
    {"WiFiSwitch", if6_hnd_set_wifi_switch},
    {"RadioConfig", if6_hnd_set_radio_config},
    {"WPS", if6_hnd_set_wps_control},
    {"MacFilter", if6_hnd_set_mac_filter},
    {"Reboot", if6_hnd_set_reboot},
    {"LEDControl", if6_hnd_set_led_control},
    {"RoamingConfig", if6_hnd_set_roaming_config},
    {"unbind", if6_hnd_set_unbind},
    {"file", if6_hnd_set_upgrade_fw},

    {"ApConfigInfo", if6_hnd_get_ap_config_info},
    {"UplinkStatus", if6_hnd_get_uplink_status},
    {"STAInfo", if6_hnd_get_sta_info},
    {"WiFiStats", if6_hnd_get_wifi_stats}   
};

char *plaintext_rpcmethod[5] = {"boot","Register","heartbeat","RequestPlug-in","Disconnect"};

/**********************************************************************************************/

/**********************************************************************************************/

int  if6_session_init(andlink_context *al_ctx) {
    if (al_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "input invalide parameter!\n");
        return -1;
    }
    
    if6_sess_al_ctx = al_ctx;

    DBGPRINT(DEBUG_TRACE, "==>\nServerIP: %s\nUDP_ServerPort: %d\nTCP_ServerPort: %d\nMessageServer: %s\nMessageServerPort: %d\n\n", 
        if6_sess_al_ctx->if6_serverip,
        if6_sess_al_ctx->if6_udp_serverport,
        if6_sess_al_ctx->if6_tcp_serverport,
        if6_sess_al_ctx->if6_messageserver,
        if6_sess_al_ctx->if6_messageport);
	
	//解决陕西贝尔平台兼容问题(20200520)
	if(if6_sess_al_ctx->if6_messageserver != NULL && if6_sess_al_ctx->if6_messageport)
	{
		SZTCPPort = if6_sess_al_ctx->if6_tcp_serverport;
		SZUDPPort = if6_sess_al_ctx->if6_udp_serverport;
		
		memset(SZServer, 0, sizeof(SZServer));
		memcpy(SZServer, if6_sess_al_ctx->if6_messageserver, strlen(if6_sess_al_ctx->if6_messageserver));
		
		DBGPRINT(DEBUG_TRACE, "==> SZServer,%s SZTCPPort,%d SZUDPport,%d <== \n", SZServer, SZTCPPort, SZUDPPort);
	}
   
    if (handler_queue != NULL)
        handler_queue = NULL;
    
    if6_handler_init();
    
    return 0;
}

int if6_register_req_handler(char *rpc_method, request_handler_t handler) {
    DBGPRINT(DEBUG_INFO, "register rpc_medthod: %s\n", rpc_method);
    request_handler_node_t *h = (request_handler_node_t *)malloc(sizeof(request_handler_node_t));
    memset(h, 0, sizeof(request_handler_node_t));
    
    h->rpc_method = rpc_method;
    h->handler = handler;
    h->next = NULL;

    LL_PREPEND(handler_queue, h);
    return 0;
}

int if6_handler_init() {
    int index = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    for(index = 0; index < (sizeof(if6_hnd)/sizeof(if6_handler)); index ++) {
        if6_register_req_handler(if6_hnd[index].method_name, if6_hnd[index].handler_func);
    }

    return 0;
}

/*
*
* udp session
*
*/

int if6udp_create_session(void) {
    struct sockaddr_in serv_addr, local_addr;
    socklen_t addrlen;
    pthread_t thread_recv;
    struct timeval timeout;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if ((if6_udp_skd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        DBGPRINT(DEBUG_ERROR, "create socket fail\n");
        exit(-1);
    }

    /* time out set (no-block)*/
    /* set recev timeout time (NOBLOACKING MODE)*/
    timeout.tv_sec = 1;//seconds
    timeout.tv_usec = 0;//mircoseconds
    if (setsockopt(if6_udp_skd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1) {
        DBGPRINT(DEBUG_ERROR, "set no blocking mode fail\n");       
        perror("setsockopt failed:");
    }

    /*local addr_in*/
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = inet_addr(if6_sess_al_ctx->localIPAddr);
    local_addr.sin_port = htons(IF6_UDP_CLNTPORT);

    /*server add_in*/
    addrlen = sizeof(struct sockaddr_in);
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;

    if (if6_sess_al_ctx->if6_serverip)
        serv_addr.sin_addr.s_addr = inet_addr(if6_sess_al_ctx->if6_serverip);
    if (if6_sess_al_ctx->if6_udp_serverport >= 0)
        serv_addr.sin_port = htons(if6_sess_al_ctx->if6_udp_serverport);

    /*update udp server addr*/
    memset(&g_udpserv_addr, 0, sizeof(struct sockaddr_in));
    memcpy(&g_udpserv_addr, &serv_addr, sizeof(struct sockaddr_in));
    
    /*bind local sin_addr*/
    if(bind(if6_udp_skd,(struct sockaddr*) &local_addr, sizeof(local_addr))==-1) {
        DBGPRINT(DEBUG_ERROR, "bind fail\n");
        perror("error in binding");
        //exit(2);
    }

    /*connected to the server*/
    if(connect(if6_udp_skd,(struct sockaddr*) &serv_addr, addrlen)==-1) {
        DBGPRINT(DEBUG_ERROR, "connect fail\n");
        perror("error in connecting");
        //exit(1);
    }
	if (udp_rx_thread_flg == 1)
		udp_rx_thread_flg = 0;
    if (pthread_create(&thread_recv, NULL, if6udp_pthread_recv, &if6_udp_skd) != 0) {
        DBGPRINT(DEBUG_ERROR, "create pthread_if6_recv fail\n");
        perror("Error ");
        exit(-1);
    }

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

int if6udp_destroy_session(void) {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    close(if6_udp_skd);
	udp_rx_thread_flg = 1;
    return 0;
}

static int if6udp_send_data(unsigned char *pdu, int len, struct sockaddr *dst) {
    int sent_len = 0;
    int temp = 0;
    unsigned char *temp_paylod = NULL;

    DBGPRINT(DEBUG_TRACE, "==>len = %d\n", len);

    if(if6_udp_skd < 0) {
        DBGPRINT(DEBUG_WARN, "sockfd not initiated, return\n");
        return -1;
    }

    if(pdu == NULL || len <=0) {
        DBGPRINT(DEBUG_WARN, "pdu null or len <= 0, return\n");
        return -1;
    }


    if (NULL == temp_paylod) {
        temp_paylod = malloc(len + 1);
        if (NULL == temp_paylod) {
            DBGPRINT(DEBUG_ERROR, "malloc fail!");
            return -1;
        }
        memset(temp_paylod, 0, len + 1);
        memcpy(temp_paylod, pdu, len);
    }

    DBGPRINT(DEBUG_TRACE, "payload:\n%s\n", temp_paylod);
    
    while(sent_len < len) {
        if ((temp = sendto(if6_udp_skd, temp_paylod + sent_len, len - sent_len, 0, (struct sockaddr *) dst, sizeof(struct sockaddr))) <= 0) {
            DBGPRINT(DEBUG_ERROR, "socket sent error, errno = %d, strerror(errno) = %s\n", errno, strerror(errno));
            if (NULL != temp_paylod) {
                free(temp_paylod);
                temp_paylod = NULL;
            }
            return -1;
        }
        sent_len += temp;
    }
    if (NULL != temp_paylod) {
        free(temp_paylod);
        temp_paylod = NULL;
    }
    return 0;
}

static void *if6udp_pthread_recv(void *param) {
    struct sockaddr from_adr;
    int sockfd_in = *(int *)param;;
    socklen_t adr_sz = sizeof(from_adr);
    char recv_buff[MAX_LEN] = { 0 };
    int recvlen = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
	pthread_detach(pthread_self());
    if (sockfd_in < 0 ) {
        DBGPRINT(DEBUG_ERROR, "ERROR ! sockfd_in(%d) is not initialed!\n", sockfd_in);
		pthread_exit(0) ;
        return NULL;
    }
    
    while (!udp_rx_thread_flg) {
        sockfd_in = *(int *)param;
        memset(recv_buff, 0, MAX_LEN);
        if (sockfd_in > 0) {
            recvlen = recvfrom(sockfd_in, recv_buff, MAX_LEN, 0, (struct sockaddr *) &from_adr, &adr_sz);
            if (recvlen > 0) {
                DBGPRINT(DEBUG_TRACE, "MSG Len:%d , Message: \n%s\n", recvlen, recv_buff);
                if6_message_classify(recv_buff, UDP);
            }
        }else {
            DBGPRINT(DEBUG_ERROR, "ERROR, sockfd_in = %d < 0 fail", sockfd_in);
        }
        usleep(100);
    }
	
	pthread_exit(0) ;
    return NULL;
}

/*
*
******************** TCP session for IF6 *******************
*
*/
int if6tcp_create_session(void) {
    pthread_t thread_recv;
    struct sockaddr_in serv_addr;
    struct timeval timeout;

    DBGPRINT(DEBUG_TRACE, "==>serverip: %s, server port: %d\n", if6_sess_al_ctx->if6_serverip, if6_sess_al_ctx->if6_tcp_serverport);
    
    if ((if6_tcp_skd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        DBGPRINT(DEBUG_ERROR, "create socket fail\n");
        return -1;
    }

    /* set recev timeout time (NOBLOACKING MODE)*/
    timeout.tv_sec = 1;//seconds
    timeout.tv_usec = 0;//mircoseconds
    if (setsockopt(if6_tcp_skd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1) {
        DBGPRINT(DEBUG_ERROR, "set no blocking mode fail\n");       
        perror("setsockopt failed:");
    }
    
    /*server addr set*/
    memset(&serv_addr, 0, sizeof(serv_addr)); 
    serv_addr.sin_family = AF_INET;
    if (if6_sess_al_ctx->if6_serverip)
        serv_addr.sin_addr.s_addr = inet_addr(if6_sess_al_ctx->if6_serverip);
    if (if6_sess_al_ctx->if6_tcp_serverport >= 0)
        serv_addr.sin_port = htons(if6_sess_al_ctx->if6_tcp_serverport);

    /*update tcp server g_addr*/
    memset(&g_tcpserv_addr, 0, sizeof(struct sockaddr_in));
    memcpy(&g_tcpserv_addr, &serv_addr, sizeof(struct sockaddr_in));
    
    if (connect(if6_tcp_skd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
        DBGPRINT(DEBUG_ERROR, "connect to gateway error\n");
        perror("Error ");
        return -1;
    }
	if (tcp_rx_thread_flg == 1)
		tcp_rx_thread_flg = 0;
    if(pthread_create(&thread_recv, NULL, if6tcp_pthread_recv, &if6_tcp_skd) != 0) {
        perror("create thread_recv error ");
        exit(-1);
    }
    
    return 0;
}

int if6tcp_destroy_session() {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (if6_tcp_skd < 0) {
        DBGPRINT(DEBUG_TRACE, "if6_tcp_skd is %d\n", if6_tcp_skd);
        return -1;
    }
    
    shutdown(if6_tcp_skd, SHUT_RD);//close read in
    usleep(100);//m_sec 
    close(if6_tcp_skd);
	tcp_rx_thread_flg = 1;/*close rcp_rx thread*/
    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return 0;
}

static int if6tcp_send_data(unsigned char *pdu, int len, struct sockaddr *dst) {
    int sent_len = 0;
    int temp = 0;
    unsigned char *temp_paylod = NULL;

    int be_len = 0;

    if(if6_tcp_skd < 0) {
        DBGPRINT(DEBUG_WARN, "sockfd not initiated, return\n");
        return -1;
    }

    if(pdu == NULL || len <=0) {
        DBGPRINT(DEBUG_WARN, "pdu null or len <= 0, return\n");
        return -1;
    }

    be_len = htonl(len - 4);

    assert(len > 0);

    if (NULL == temp_paylod) {
        temp_paylod = malloc(len + 1);
        if (NULL == temp_paylod) {
            DBGPRINT(DEBUG_ERROR, "malloc fail!");
            return -1;
        }
        memset(temp_paylod, 0, len + 1);
        memcpy(temp_paylod, pdu, len);
    }

    memcpy(temp_paylod, &be_len, 4);
    
    DBGPRINT(DEBUG_TRACE, "payload_len = 0x%04x, Header: 0x%02x 0x%02x 0x%02x 0x%0x\n", len -4, *temp_paylod, *(temp_paylod + 1), *(temp_paylod + 2), *(temp_paylod + 3));
    DBGPRINT(DEBUG_TRACE, "payload: \n%s\n", temp_paylod + 4);

    while(sent_len < len) {
        if ((temp = sendto(if6_tcp_skd, temp_paylod + sent_len, len - sent_len, 0, (struct sockaddr *) dst, sizeof(struct sockaddr))) <= 0) {
            DBGPRINT(DEBUG_ERROR, "socket sent error, errno = %d, strerror(errno) = %s\n", errno, strerror(errno));
            if (NULL != temp_paylod) {
                free(temp_paylod);
                temp_paylod = NULL;
            }
            return -1;
        }
        sent_len += temp;
    }
    if (NULL != temp_paylod) {
        free(temp_paylod);
        temp_paylod = NULL;
    }
    return 0;
}



static void *if6tcp_pthread_recv(void *param) {
    struct sockaddr from_adr;
    int sockfd_in = *(int *)param;;
    socklen_t adr_sz = sizeof(from_adr);
    char recv_buff[MAX_LEN] = { 0 };
    int recvlen = 0;
    unsigned int payload_len = 0;
    unsigned int payload_len_total = 0;
    char *precv_buff = NULL;

    DBGPRINT(DEBUG_TRACE, "sockfd_in = %d ==>\n", sockfd_in);
	
	pthread_detach(pthread_self());
    if (sockfd_in < 0 ) {
        DBGPRINT(DEBUG_ERROR, "ERROR ! sockfd_in(%d) is not initialed!\n", sockfd_in);
		pthread_exit(0) ;
		return NULL;
    }

    while (!tcp_rx_thread_flg) {
        memset(recv_buff, 0, MAX_LEN);
        if (sockfd_in > 0) {
            recvlen = recvfrom(sockfd_in, recv_buff, MAX_LEN, 0, (struct sockaddr *) &from_adr, &adr_sz);
            if (recvlen > 0) {
            #if 1
                //为解决江苏移动if6平台，APConfiginfo、UPLinkStatus等报文和前一个报文是同一个tcp报文发送，导致设备端解析不到后面的APConfiginfo等RPCMethod请求
                /*1: get the len of tcp playload*/
                precv_buff = recv_buff;
                memcpy(&payload_len, precv_buff, 4);
                payload_len = ntohl(payload_len);
                payload_len_total = 0;

                while(recvlen - payload_len_total) {
                    if6_message_classify(precv_buff + payload_len_total, TCP);
                    if(recvlen == (payload_len + 4)) { //根据报文长度来分割报文，如果是单个报文发送的RPCMethod
                        DBGPRINT(DEBUG_TRACE, "========>only one packets, break, recvlen = %d, payload_len + 4 = %d\n", recvlen, payload_len + 4);
                        break;
                    }

                    /*1: get the len of tcp playload*/
                    memcpy(&payload_len, precv_buff + payload_len_total, 4);
                    payload_len = ntohl(payload_len);
                    payload_len += 4;
                    payload_len_total = payload_len_total + payload_len;
                    DBGPRINT(DEBUG_TRACE, "========>more packets, recvlen = %d, payload_len_total = %d\n", recvlen, payload_len_total);
                }
            #else
                if6_message_classify(recv_buff, TCP);
            #endif
            } else {
                 DBGPRINT(DEBUG_INFO, "cant recv data, recvlen=%d\n", recvlen);
            }
        }else {
            DBGPRINT(DEBUG_ERROR, "ERROR,sockfd_in(%d) < 0 fail", sockfd_in);
        }
        usleep(100);
    }
	pthread_exit(0) ;
    return 0;
}


/*
*********************************************TCP/UDP if6 commn API*********************************************
*/
int if6_send_request(unsigned char *pdu, int len, tcp_udp_status_t tcp_udp_type) {
    unsigned char *final_pdu = NULL;
    unsigned char *encrypto_out;
    unsigned char *decrypto_out;
    unsigned int be_len = 0;
    char rpcmethod[33] = {0};
     int count0a = 0, count09 = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>len = %d\n", len);

    if (pdu == NULL || len <= 0) {
        DBGPRINT(DEBUG_ERROR, "input invlide data!\n");
        return -1;
    }

    count0a = removechar((char *)pdu, len, (char)0x0a);
    count09 = removechar((char *)pdu, len, (char)0x09);
    len = len - count0a- count09;

    if (tcp_udp_type == UDP ) {
#ifdef UDP_DAT_ENC
         /*1: encrypt data*/
        if (MSG_ENCRYPT == if6_sess_al_ctx->if6_udp_crypto) {
            /*send inform data need crypto */
            if (if6_req_check((char *) pdu, rpcmethod) == 0 && 0 == strcmp("data", rpcmethod)) {
                if (NULL != if6_sess_al_ctx->if6_crypto_key){
                    len = if6_get_encrypt_payload(pdu, (char *)if6_sess_al_ctx->if6_crypto_key, &encrypto_out);
                    if6_get_decrypt_payload(encrypto_out, (char *)if6_sess_al_ctx->if6_crypto_key, &decrypto_out);
         if6udp_send_data(decrypto_out, len, (struct sockaddr *) &g_udpserv_addr);					
                }else {
                    DBGPRINT(DEBUG_ERROR,"crypto key is NULL\n");
                }
                
            }
	     else  if (if6_req_check((char *) pdu, rpcmethod) == 0 && 0 == strcmp("Register", rpcmethod))
	     {
    			DBGPRINT(DEBUG_TRACE, "len = %d\n", len);
                if (NULL != if6_sess_al_ctx->if6_crypto_key){
                    len = if6_get_encrypt_payload(pdu, (char *)if6_sess_al_ctx->if6_crypto_key, &encrypto_out);
    			DBGPRINT(DEBUG_TRACE, "len = %d\n", len);					
         		if6udp_send_data(encrypto_out, len, (struct sockaddr *) &g_udpserv_addr);					
                }else{
                    DBGPRINT(DEBUG_ERROR,"crypto key is NULL\n");
		      if6udp_send_data(pdu, len, (struct sockaddr *) &g_udpserv_addr);					
                }				
	     }
	     else
	     {
	         DBGPRINT(DEBUG_TRACE, "len = %d\n", len);
		if6udp_send_data(pdu, len, (struct sockaddr *) &g_udpserv_addr);
	     }
        }
	else		
#endif
         if6udp_send_data(pdu, len, (struct sockaddr *) &g_udpserv_addr);
    } else if(tcp_udp_type == TCP) {
         /*1: encrypt data*/
        if (MSG_ENCRYPT == if6_sess_al_ctx->if6_tcp_crypto) {
            /*send inform data need crypto */
            if (if6_req_check((char *) pdu, rpcmethod) == 0 && 0 == strcmp("data", rpcmethod)) {
                if (NULL != if6_sess_al_ctx->if6_crypto_key){
                    len = if6_get_encrypt_payload(pdu, (char *)if6_sess_al_ctx->if6_crypto_key, &encrypto_out);
                    if6_get_decrypt_payload(encrypto_out, (char *)if6_sess_al_ctx->if6_crypto_key, &decrypto_out);
                }else {
                    DBGPRINT(DEBUG_ERROR,"crypto key is NULL\n");
                }
                
            } 
#ifdef UDP_DAT_ENC
            if (if6_req_check((char *) pdu, rpcmethod) == 0 && 0 == strcmp("Register", rpcmethod)) {
                if (NULL != if6_sess_al_ctx->if6_crypto_key){
                    len = if6_get_encrypt_payload(pdu, (char *)if6_sess_al_ctx->if6_crypto_key, &encrypto_out);
                  //  if6_get_decrypt_payload(encrypto_out, (char *)if6_sess_al_ctx->if6_crypto_key, &decrypto_out);
                }else {
                    DBGPRINT(DEBUG_ERROR,"crypto key is NULL\n");
                }
                
            } 
#endif
			
        }
        /*2: add append header for tcp*/
        /* TCP append the length header*/
        if (NULL == final_pdu) {
            final_pdu = (unsigned char *)malloc(len + 4);
            if (NULL == final_pdu) {
                DBGPRINT(DEBUG_ERROR,"malloc fail!");
                return -1;
            }
        }
        memset(final_pdu, 0, len  + 4);
        
        be_len = htonl(len);
        memcpy(final_pdu, &be_len, 4);

        if (MSG_ENCRYPT == if6_sess_al_ctx->if6_tcp_crypto && 0 == strcmp("data", rpcmethod)) {
            memcpy(final_pdu + 4, encrypto_out, len);
        }
#ifdef UDP_DAT_ENC			
	 else if (MSG_ENCRYPT == if6_sess_al_ctx->if6_tcp_crypto && 0 == strcmp("Register", rpcmethod)) {
            memcpy(final_pdu + 4, encrypto_out, len);
        }	
#endif	 
	else {
            memcpy(final_pdu + 4, pdu, len);
        }
        
        if6tcp_send_data(final_pdu, len  + 4, (struct sockaddr *) &g_tcpserv_addr);
        
        if (NULL != final_pdu) {
            free(final_pdu);
            final_pdu = NULL;
        }
    } else {
        DBGPRINT(DEBUG_ERROR,"none of tcp or udp!\n");
        return -1;
    }

    return 0;
}

int if6_send_response(unsigned char *pdu, int len, tcp_udp_status_t tcp_udp_type) {
    unsigned char *final_pdu = NULL;
    unsigned char *encrypto_out;
    int be_len = 0;
    int count0a = 0, count09 = 0;

    DBGPRINT(DEBUG_TRACE, "==>len = %d\n", len);

    if (pdu == NULL || len <= 0) {
        DBGPRINT(DEBUG_ERROR, "input invlide data!\n");
        return -1;
    }
#if 0
    //add to sent queue
    element_sent_record *to_send = (element_sent_record *)malloc(sizeof(element_sent_record));
    //to_send->seq = seq;
    to_send->next = NULL;
    //todo: add into list
    
    // record seqNo. of send
#endif

    count0a = removechar((char *)pdu, len, (char)0x0a);
    count09 = removechar((char *)pdu, len, (char)0x09);
    len = len - count0a- count09;

    if (tcp_udp_type == UDP) {
#ifdef UDP_DAT_ENC
        if (MSG_ENCRYPT == if6_sess_al_ctx->if6_udp_crypto) {
            if (NULL != if6_sess_al_ctx->if6_crypto_key) {
                DBGPRINT(DEBUG_TRACE, "ENCRYPT , key: %s\n", if6_sess_al_ctx->if6_crypto_key);
                len = if6_get_encrypt_payload(pdu, (char *)if6_sess_al_ctx->if6_crypto_key, &encrypto_out);
            if6udp_send_data(encrypto_out, len, (struct sockaddr *) &g_udpserv_addr);				
            }
	     else
		if6udp_send_data(pdu, len, (struct sockaddr *) &g_udpserv_addr);		 	
            
        }

	 else
#endif		
            if6udp_send_data(pdu, len, (struct sockaddr *) &g_udpserv_addr);
    } else if(tcp_udp_type == TCP) {
        if (MSG_ENCRYPT == if6_sess_al_ctx->if6_tcp_crypto) {
            if (NULL != if6_sess_al_ctx->if6_crypto_key) {
                DBGPRINT(DEBUG_TRACE, "ENCRYPT , key: %s\n", if6_sess_al_ctx->if6_crypto_key);
                len = if6_get_encrypt_payload(pdu, (char *)if6_sess_al_ctx->if6_crypto_key, &encrypto_out);
            }
            
        }
        /*2: add append header for tcp*/
        
        if (NULL == final_pdu) {
            final_pdu = (unsigned char *)malloc(len + 4);
            if (NULL == final_pdu) {
                DBGPRINT(DEBUG_ERROR,"malloc fail!");
                return -1;
            }
        }
        memset(final_pdu, 0, len + 4);

        //convert to big endian
        be_len = htonl(len);
        #if TCP_HEARDHER_DBUG
            memcpy(final_pdu, "0000", 4);
        #else
            memcpy(final_pdu, &be_len, 4);
        #endif
        
        if (MSG_ENCRYPT == if6_sess_al_ctx->if6_tcp_crypto) {
            memcpy(final_pdu + 4, encrypto_out, len);
        } else {
            memcpy(final_pdu + 4, pdu, len);
        }

        if6tcp_send_data(final_pdu, len + 4, (struct sockaddr *) &g_tcpserv_addr);
        
        if (NULL != final_pdu) {
            free(final_pdu);
            final_pdu = NULL;
        }
    } else {
        DBGPRINT(DEBUG_ERROR,"none of tcp  or udp!\n");
        return -1;
    }

    return 0;
}



int if6_get_rsp(IN if6_rsp_type rsp_type, IN tcp_udp_status_t tcp_udp_type, OUT response_data_node_t *prsp_node) {
    response_data_node_t *out, *tmp;
    unsigned int len = 0;
    int ret = -1;

    DBGPRINT(DEBUG_INFO, "==>rsp_type = %d\n", rsp_type);
    
    if (prsp_node == NULL){
        DBGPRINT(DEBUG_ERROR, "input prsp_node is NULL!\n");
        return -1;
    }

    pthread_mutex_lock(&rx_queue_mutex);
    LL_FOREACH_SAFE((tcp_udp_type==UDP) ? if6_udp_rx_queue : if6_tcp_rx_queue, out, tmp) {
        if(out->tcp_udp_type == tcp_udp_type && out != NULL) {
            DBGPRINT(DEBUG_INFO, "Have Data in queue!, payload: %s\n", out->payload);
            switch (rsp_type) {
                case if6_online_rsp:
                    ret = if6_online_rsp_check(out->payload, &(prsp_node->node.online_rsp), &(prsp_node->rsp_status));
                    break;
                case if6_auth_rsp:
                    ret = if6_auth_rsp_check(out->payload, &(prsp_node->node.auth_rsp), &(prsp_node->rsp_status), tcp_udp_type);
                    break;
                case if6_heartbeat_rsp:
                    ret = if6_heartbeat_rsp_check(out->payload, &(prsp_node->node.heartbeat_rsp), &(prsp_node->rsp_status), tcp_udp_type);
                    break;
                case if6_plugin_req:
                    ret = if6_server_plugin_req_check(out->payload, &(prsp_node->node.plug_in_req), &(prsp_node->rsp_status));
                    break;
                case if6_plugin_serv_rsp:
                    ret = if6_server_plug_in_rsp_check(out->payload, &(prsp_node->node.plug_in_serv_rsp), &(prsp_node->rsp_status));
                    break;
                case if6_disconn_tcp_req:
                    ret = if6_server_discontcp_req_check(out->payload, &(prsp_node->node.discon_tcp), &(prsp_node->rsp_status));
                    break;
                case if6_inform_serv_rsp:
                    ret = if6_server_inform_rsp_check(out->payload, &(prsp_node->node.plug_in_serv_rsp), &(prsp_node->rsp_status));
                    break;
                case if6_clear_all:
                    DBGPRINT(DEBUG_WARN, "Clear all Node!\n");
                    if (tcp_udp_type == UDP) {
                        LL_DELETE(if6_udp_rx_queue, out);
                    }else if (tcp_udp_type == TCP){
                        LL_DELETE(if6_tcp_rx_queue, out);
                    }
                    
                    if (out->payload) {
                    free(out->payload);
                    out->payload = NULL;
                    DBGPRINT(DEBUG_INFO, "free payload\n");
                    }
                    
                    if (out) {
                        free(out);
                        out = NULL;
                        DBGPRINT(DEBUG_INFO, "free out\n");
                    }
                    pthread_mutex_unlock(&rx_queue_mutex);
                    if (!rsp_type) 
                        return 0;
                    break;
                default:
                    DBGPRINT(DEBUG_ERROR, "default case!\n");
                    pthread_mutex_unlock(&rx_queue_mutex);
                    if (!rsp_type) 
                        return 0;
                    break;
            }

            if(ret == 0) {
                prsp_node->tcp_udp_type = tcp_udp_type;
                if (NULL != prsp_node->payload){
                    free(prsp_node->payload);
                    prsp_node->payload = NULL;
                }
                len = strlen(out->payload);
                prsp_node->payload = malloc(len + 1);
                if (prsp_node->payload == NULL){
                    perror("malloc fail\n");
                    return -1;
                }
                memset(prsp_node->payload, 0, len+1);
                memmove(prsp_node->payload , out->payload, strlen(out->payload));
                if (tcp_udp_type == UDP) {
                        LL_DELETE(if6_udp_rx_queue, out);
                    }else if (tcp_udp_type == TCP) {
                        LL_DELETE(if6_tcp_rx_queue, out);
                }
                if (out->payload) {
                    free(out->payload);
                    out->payload = NULL;
                    DBGPRINT(DEBUG_INFO, "free payload\n");
                }
                if (out) {
                    free(out);
                    out = NULL;
                    DBGPRINT(DEBUG_INFO, "free out\n");
                }
                pthread_mutex_unlock(&rx_queue_mutex);
                return 0;
            }
        }
    }
    pthread_mutex_unlock(&rx_queue_mutex);
    return ret;
}

int if6_message_crypto_check(char *revbuf, tcp_udp_status_t tcp_udp_type, int *decryptRes) {
    char rpcmethod[32] = {0};
    //char *key = "781e5e245d69b566979b86e28d23f2c7";
    unsigned int revbuf_len =0;
    unsigned int decryptout_len = 0;
    int decrypto_len = 0;
    unsigned char *decrypto_out = NULL;
    //cJSON *root = NULL;
    if6_dev_online_rsp_value online_resp;
    if6_dev_auth_rsp_value auth_resp;
    if6_dev_heartbeat_rsp_value heartbeat_resp;
    if6_rsp_status status;

    DBGPRINT(DEBUG_TRACE,"==>recv msg: %s\n", revbuf == NULL ? "NULL": revbuf);
    if (NULL == revbuf ||NULL  == if6_sess_al_ctx){
        perror("invalide input parameter!");
        *decryptRes = DECRYPT_FAIL;
        return -1;
    }
    
    /*TCP check*/
    if (TCP == tcp_udp_type && if6_sess_al_ctx->if6_tcp_crypto == MSG_ENCRYPT) {
        /*check have rpcmethod*/
        if (if6_req_check(revbuf, rpcmethod) != 0 &&
            if6_online_rsp_check(revbuf, &online_resp, &status)!=0 &&
            if6_auth_rsp_check(revbuf, &auth_resp, &status, TCP)!= 0 &&
            if6_heartbeat_rsp_check(revbuf, &heartbeat_resp, &status, TCP) != 0) {
            if (TCP == tcp_udp_type && if6_sess_al_ctx->if6_tcp_crypto == MSG_ENCRYPT) {
                   DBGPRINT(DEBUG_TRACE,"encrypt msg: \n%s\n", revbuf);
                   //key = (UDP == tcp_udp_type)? if6_sess_al_ctx->if6_udp_checksn : if6_sess_al_ctx->if6_tcp_checksn;
                   DBGPRINT(DEBUG_TRACE,"decrypt msg key: \n%s\n", (char *)if6_sess_al_ctx->if6_crypto_key);
                   decrypto_len = if6_get_decrypt_payload((unsigned char *)revbuf, (char *)if6_sess_al_ctx->if6_crypto_key, &decrypto_out);
                   if (decrypto_len > 0) {
                       /*clear memory*/
                       revbuf_len = (strlen(revbuf)+1);
                       decryptout_len = (strlen((char *)decrypto_out)+1);
                       DBGPRINT(DEBUG_TRACE,"revbuf_len: %d , decryptout_len: %d\n", revbuf_len, decryptout_len);
                       memset(revbuf, 0,  revbuf_len > decryptout_len ? revbuf_len : decryptout_len);
                       memmove(revbuf, (char *)decrypto_out, strlen((char *)decrypto_out));
                       *decryptRes = DECRYPT_SUCCESS;
                       /*free decrypto_out*/
                       if (NULL != decrypto_out){
                            free(decrypto_out);
                            decrypto_out = NULL;
                       }
                       DBGPRINT(DEBUG_TRACE,"decrypt msg: \n%s\n", decrypto_out);
                       DBGPRINT(DEBUG_TRACE,"revbuf  msg: \n%s\n", revbuf);
                   } else {
                       DBGPRINT(DEBUG_WARN, "Decrypto Fail!\n");
                       *decryptRes = DECRYPT_FAIL;
                   }
               } else {
                   *decryptRes = NO_NEED_DECRYPT;
               }
            
        }else {
            DBGPRINT(DEBUG_TRACE,"PLAINTXT: %s\n", revbuf);
            *decryptRes = NO_NEED_DECRYPT;
        }
    }
	#ifdef  UDP_DAT_ENC
    /*TCP check*/

    else if (UDP == tcp_udp_type && if6_sess_al_ctx->if6_udp_crypto == MSG_ENCRYPT) {
		DBGPRINT(DEBUG_TRACE, "UDP ENC\n");
        /*check have rpcmethod*/
        if (if6_req_check(revbuf, rpcmethod) != 0 &&
            if6_online_rsp_check(revbuf, &online_resp, &status)!=0 &&
            if6_auth_rsp_check(revbuf, &auth_resp, &status, UDP)!= 0 &&
            if6_heartbeat_rsp_check(revbuf, &heartbeat_resp, &status, UDP) != 0) {
            if (UDP == tcp_udp_type && if6_sess_al_ctx->if6_udp_crypto == MSG_ENCRYPT) {
                   DBGPRINT(DEBUG_TRACE,"encrypt msg: \n%s\n", revbuf);
                   //key = (UDP == tcp_udp_type)? if6_sess_al_ctx->if6_udp_checksn : if6_sess_al_ctx->if6_tcp_checksn;
                   DBGPRINT(DEBUG_TRACE,"decrypt msg key: \n%s\n", (char *)if6_sess_al_ctx->if6_crypto_key);
                   decrypto_len = if6_get_decrypt_payload((unsigned char *)revbuf, (char *)if6_sess_al_ctx->if6_crypto_key, &decrypto_out);
                   if (decrypto_len > 0) {
                       /*clear memory*/
                       revbuf_len = (strlen(revbuf)+1);
                       decryptout_len = (strlen((char *)decrypto_out)+1);
                       DBGPRINT(DEBUG_TRACE,"revbuf_len: %d , decryptout_len: %d\n", revbuf_len, decryptout_len);
                       memset(revbuf, 0,  revbuf_len > decryptout_len ? revbuf_len : decryptout_len);
                       memmove(revbuf, (char *)decrypto_out, strlen((char *)decrypto_out));
                       *decryptRes = DECRYPT_SUCCESS;
                       /*free decrypto_out*/
                       if (NULL != decrypto_out){
                            free(decrypto_out);
                            decrypto_out = NULL;
                       }
                       DBGPRINT(DEBUG_TRACE,"decrypt msg: \n%s\n", decrypto_out);
                       DBGPRINT(DEBUG_TRACE,"revbuf  msg: \n%s\n", revbuf);
                   } else {
                       DBGPRINT(DEBUG_WARN, "Decrypto Fail!\n");
                       *decryptRes = DECRYPT_FAIL;
                   }
               } else {
                   *decryptRes = NO_NEED_DECRYPT;
               }
            
        }else {
            DBGPRINT(DEBUG_TRACE,"PLAINTXT: %s\n", revbuf);
            *decryptRes = NO_NEED_DECRYPT;
        }
    }

#endif
    else {
        *decryptRes = NO_NEED_DECRYPT;
    }
    
    DBGPRINT(DEBUG_TRACE,"<==\n");
    return 0;//
}

int if6_message_classify(char *revbuf, tcp_udp_status_t tcp_udp_type){
    request_handler_node_t *out, *tmp;
    unsigned int payload_len = 0;
    response_data_node_t *padd = NULL;
    char rpcmethod[32] = {0};
    cJSON *root = NULL;
    int decryptRes = -2;

    if (revbuf == NULL) {
        DBGPRINT(DEBUG_ERROR,"input invalid parameter!\n");
        return -1;
    }

    DBGPRINT(DEBUG_TRACE, "==>type = %d\n",tcp_udp_type);

    decryptRes = if6_sess_al_ctx->crypto;
    
    if (tcp_udp_type == TCP) {
        /*1: get the len of tcp playload*/        
        memcpy(&payload_len, revbuf, 4);
        payload_len = ntohl(payload_len);

        revbuf += 4;
    }
    
    DBGPRINT(DEBUG_INFO, "revbuf: \n%s\n", revbuf);
    
    /*2: decode payload*/
    if(TCP == tcp_udp_type  && !if6_message_crypto_check(revbuf, tcp_udp_type, &decryptRes)){
        DBGPRINT(DEBUG_TRACE, "decrypt succcess\n");
    }

#ifdef  UDP_DAT_ENC
    /*2: decode payload*/
    if(UDP == tcp_udp_type  && !if6_message_crypto_check(revbuf, tcp_udp_type, &decryptRes)){
        DBGPRINT(DEBUG_TRACE, "ucp decrypt succcess\n");
    }
#endif
	
    /*3: check the whether is a json string*/
    if (decryptRes == DECRYPT_SUCCESS) {
        DBGPRINT(DEBUG_TRACE, "decrypt succcess, jason check\n");
        root = cJSON_Parse(revbuf);
    } else if (decryptRes == NO_NEED_DECRYPT) {
        root = cJSON_Parse(revbuf);
    } else {
        DBGPRINT(DEBUG_WARN, "%s: decrypt fail, return...\n", __func__);
        goto finish;
    }
    
    if (!root) {
        DBGPRINT(DEBUG_WARN, "get root fail\n");
        goto finish;
    }
    
    /*4: dispatch of recevbuf*/
    if (decryptRes == DECRYPT_SUCCESS || decryptRes == NO_NEED_DECRYPT) {
        payload_len = strlen(revbuf);
        padd = (response_data_node_t *)malloc(sizeof(response_data_node_t));
           if (padd == NULL) {
            DBGPRINT(DEBUG_TRACE, "malloc fail!\n");
            return -1;
        }
        memset(padd, 0, sizeof(response_data_node_t));
        padd->payload = malloc(payload_len + 1);
        if (padd == NULL) {
            DBGPRINT(DEBUG_TRACE, "malloc fail!\n");
            return -1;
        }
        memset(padd->payload, 0, payload_len + 1);
    } else {
        DBGPRINT(DEBUG_WARN, "decrypt fail, return...\n");
        goto finish;
    }

    if (if6_req_check(revbuf, rpcmethod) == 0) {
        DBGPRINT(DEBUG_TRACE, "\n****************rpcmethod(%s), Request Message: ****************\n%s\n", rpcmethod,revbuf);
        if (0 == strcmp("RequestPlug-in", rpcmethod) || 0 == strcmp("Disconnect", rpcmethod)) {
            DBGPRINT(DEBUG_TRACE, "****************RequestPlug-in or Disconnect Enqueue Rsp Msg Queue:**************** \n%s\n", padd->payload);
            padd->tcp_udp_type = tcp_udp_type;

            if (decryptRes == DECRYPT_SUCCESS) {
                memmove(padd->payload, revbuf, strlen(revbuf)+1);
            }else if (decryptRes == NO_NEED_DECRYPT){
                memmove(padd->payload, revbuf, strlen(revbuf)+1);
            }
            
            pthread_mutex_lock(&rx_queue_mutex);
            if (UDP == tcp_udp_type) {
                LL_APPEND(if6_udp_rx_queue, padd);
            } else if (TCP == tcp_udp_type) {
                LL_APPEND(if6_tcp_rx_queue, padd);
            }
            pthread_mutex_unlock(&rx_queue_mutex);
            
            if (0 == strcmp("RequestPlug-in", rpcmethod) && UDP == tcp_udp_type){
                enQueue(&if6_event_q, EVENT_UDP_PLUG_IN);
            }else if(0 == strcmp("Disconnect", rpcmethod)) {
                enQueue(&if6_event_q, EVENT_TCP_DISCONNECT);
            }
        } else {
            if (TCP == tcp_udp_type) {
                 /*close timer*/
                //if6_tcp_close_heartbeat_timer();
                //reset timer
                if6_reset_tcp_hb_timer(1);//reset or create heart beat timer

                LL_FOREACH_SAFE(handler_queue, out, tmp) {
                if (out != NULL) {
                        if (strcmp(out->rpc_method, rpcmethod) == 0) {
                            if (DECRYPT_SUCCESS == decryptRes) {
                                out->handler(out->rpc_method, (char *)revbuf);
                            }else if (NO_NEED_DECRYPT == decryptRes){
                                out->handler(out->rpc_method, revbuf);
                            }
                        }
                    }
                }

                if (NULL != padd->payload){
                    free(padd->payload);
                    padd->payload = NULL;
                }

                if (NULL != padd){
                    free(padd);
                    padd = NULL;
                }
                
            }
        }
    }else {
        DBGPRINT(DEBUG_TRACE, "**************** Rsp or other JSON Message: ****************\n\n");
        padd->tcp_udp_type = tcp_udp_type;
        /*memcpy: data*/
        if (decryptRes == DECRYPT_SUCCESS) {
            memmove(padd->payload, revbuf, strlen(revbuf)+1);
        }else if (decryptRes == NO_NEED_DECRYPT){
            memmove(padd->payload, revbuf, strlen(revbuf)+1);
        }
        DBGPRINT(DEBUG_TRACE, "**************** Rsp response Message: **************** \n%s\n", padd->payload);
        pthread_mutex_lock(&rx_queue_mutex);
        if (UDP == tcp_udp_type) {
            LL_APPEND(if6_udp_rx_queue, padd);
        } else if (TCP == tcp_udp_type) {
            LL_APPEND(if6_tcp_rx_queue, padd);//Dequeue free padd
        }
        pthread_mutex_unlock(&rx_queue_mutex);
    }

finish:
    if (root){
        cJSON_Delete(root);
    }
    return 0;
}

