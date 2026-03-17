#ifndef _BLOCK_MGMT_H_
#define _BLOCK_MGMT_H_

#include <coap/coap.h>

typedef enum coap_response_xmit_result {
    RESP_RX_RECEIVING = 0,
    RESP_TX_TRANSMITTING,
    RESP_RX_DONE,
    RESP_TX_DONE,
    RESP_FAIL,
} coap_response_xmit_result_t;

typedef struct coap_block_xmit_status {
    int curr_st;

    char *rx_buf;
    int rx_size;
    int rx_last_block_no;
    int rx_block_size_shift;
    int retry_count;

    const char *tx_buf;
    int tx_size;
    int tx_block_size;
    int tx_content_format;
    int tx_response_code;
    int tx_free_buf;
} coap_block_xmit_status_t;

void coap_block_xmit_reset(coap_block_xmit_status_t *cbs);
coap_response_xmit_result_t coap_block_response_start(coap_block_xmit_status_t *cbs, coap_pdu_t *request, coap_pdu_t *response);
void coap_block_response_rx_finish(coap_block_xmit_status_t *cbs, coap_pdu_t *response);
coap_response_xmit_result_t coap_block_response_tx_start_standalone(coap_session_t *session, coap_block_xmit_status_t *cbs, coap_pdu_t *response, const void *data, int size, int content_format, int response_code);
coap_response_xmit_result_t coap_block_response_tx_start(coap_block_xmit_status_t *cbs, coap_pdu_t *response, const void *data, int size, int content_format, int response_code);



#endif /* _BLOCK_MGMT_H_ */
