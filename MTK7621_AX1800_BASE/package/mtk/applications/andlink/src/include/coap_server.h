#ifndef __COAP_SERVER__
#define __COAP_SERVER__

#include <coap/net.h>
#include <coap/resource.h>

typedef struct {
    int method;//method: GET, PUT, POST, DELETE 
    const char *path;//to improve
    coap_method_handler_t handler;
} request_handler;

typedef enum {
    SERVER_STATUS_ERROR = -1,   /**< An error occurred during get parameter. */
    SERVER_STATUS_FAILURE = 0,  /**< Excute wifi action fail. */
    SERVER_STATUS_SUCCESS = 1   /**< Excute wifi action success*/
} server_status_t;

#define UPGRADE_SUCCESS_CODE 0 //河北移动测试要求上报0
//#define UPGRADE_SUCCESS_CODE 1

int coap_server_init(coap_context_t *ctx, request_handler hnd[], int hnd_count);
int coap_server_deinit();

void send_response();

#endif // !__COAP_SERVER__

