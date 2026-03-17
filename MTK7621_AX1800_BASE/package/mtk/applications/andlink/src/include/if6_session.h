#ifndef __IF6_SESSION_H__
#define __IF6_SESSION_H__

#include <netinet/in.h>
#include <if6_rx.h>
#include <utils.h>
#include <coap_server.h>

typedef enum {
    if6_clear_all = 0,
    if6_online_rsp = 1,  
    if6_auth_rsp = 2,  
    if6_normal_rsp = 3,
    if6_heartbeat_rsp = 4,
    if6_plugin_req = 5,
    if6_plugin_serv_rsp =6,
    if6_disconn_tcp_req = 7,
    if6_inform_serv_rsp = 8,
} if6_rsp_type;

typedef enum {
    FILE_EVENT_2000 = 2000,//file tranfser complete
    FILE_EVENT_2001 = 2001,//file upgrade success
    FILE_EVENT_2002 = 2002,//file transfer process
    FILE_EVENT_2003 = 2003,//file transfer interrupt
    FILE_EVENT_9999 = 9999//unknow error

}info_event_t;

#define IF6_UPGRADE_SUCCESS_CODE 0

/*******************************************************************/
typedef if6_rsp_status node_if6_rsp_status;
typedef if6_dev_online_rsp_value node_if6_dev_online_rsp_value;
typedef if6_dev_auth_rsp_value node_if6_dev_auth_rsp_value;
typedef if6_dev_heartbeat_rsp_value node_if6_dev_heartbeat_rsp_value;
typedef if6_dev_plugin_req_value node_if6_dev_plugin_req_value;
typedef if6_dev_plugin_resp_rx_value node_if6_dev_plugin_resp_rx_value;
typedef if6_dev_serv_disconn_req_value node_if6_dev_serv_disconn_req_value;

/*rep*/
typedef struct {
    char *rpcmethod;
    char *mac;
    char *deviceid;
    char *eventtype;
    unsigned int timestamp;
    int respcode;
    char *restcont;
}if6_dev_send_inform_data_value;


/******************MSG<-->HANDLER PAIRE STRUCT*********************/
typedef void(*response_handler_t)(char *msg_type, char *payload);
typedef void(*request_handler_t)(char *msg_type, char *payload);

typedef struct request_handler_node_t {
    char *rpc_method;
    request_handler_t handler;
    struct request_handler_node_t *next;
}request_handler_node_t;

/******************TX_RX LIST NODE STRUCT*********************/
typedef struct element_sent_record {
    //int seq;
    struct element_sent_record *next;
}element_sent_record;

typedef struct response_data {
    tcp_udp_status_t tcp_udp_type;
    node_if6_rsp_status rsp_status;/*just for parse json success or fail, not respcode of if6*/
    union {
        node_if6_dev_online_rsp_value online_rsp;
        node_if6_dev_auth_rsp_value auth_rsp;
        node_if6_dev_heartbeat_rsp_value heartbeat_rsp;
        node_if6_dev_plugin_req_value plug_in_req;
        node_if6_dev_plugin_resp_rx_value plug_in_serv_rsp;
        node_if6_dev_serv_disconn_req_value discon_tcp;
    }node;
    struct response_data *next;
    char *payload;
}response_data_node_t;




/******************SESS OPS API*********************/
int  if6_session_init(andlink_context *al_ctx);

/******************UDP OPS API*********************/
int if6udp_create_session(void);
int if6udp_destroy_session(void);
int if6udp_send_request(int seq, unsigned char *pdu, int len, struct sockaddr *dst);

/******************TCP OPS API*********************/
int if6tcp_create_session(void);
int if6tcp_destroy_session(void);

/******************PUBLIC OPS API*********************/
int if6_send_request(unsigned char *pdu, int len, tcp_udp_status_t tcp_udp_type);
int if6_send_response(unsigned char *pdu, int len, tcp_udp_status_t tcp_udp_type);
int if6_get_rsp(IN if6_rsp_type rsp_type, IN tcp_udp_status_t tcp_udp_type, OUT response_data_node_t *prsp_node);
#endif

