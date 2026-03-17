#ifndef __COAP_CLIENT_H__
#define __COAP_CLIENT_H__

#include <coap/net.h>

int coap_client_init(coap_context_t *ctx);
int coap_response_data_get(size_t token_length, uint8_t *token, char **ret);

typedef void (*pcb)(int a);
typedef unsigned char method_t;

/*
method: GET, PUT, POST, DELETE
type: CON, NON, ACK, RST

*/

#endif // !__COAP_CLIENT_H__

