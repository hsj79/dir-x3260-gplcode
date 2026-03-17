
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <malloc.h>
#include <errno.h>
#include <sys/types.h>

#include "blockmgmt.h"

#define BLOCK_ST_IDLE               0
#define BLOCK_ST_RX                 1
#define BLOCK_ST_RX_DONE            2
#define BLOCK_ST_TX                 3
#define BLOCK_ST_TX_DONE            4

//#define DEFAULT_TX_BLOCK_SIZE       512 //河北移动修改为512（参考竞品），解决if3平台“操作”会离线
#define DEFAULT_TX_BLOCK_SIZE       1024 //江苏移动为1024（参考竞品），解决APConfig报文不全问题

static int block_size_to_shift(int bs)
{
    switch (bs) {
        case 16:
            return 0;
        case 32:
            return 1;
        case 64:
            return 2;
        case 128:
            return 3;
        case 256:
            return 4;
        case 512:
            return 5;
        case 1024:
            return 6;
        default:
            return -1;
    }
}

static void coap_block_xmit_rx_buf_reset(coap_block_xmit_status_t *cbs)
{
    if (cbs->rx_buf) {
        free(cbs->rx_buf);
    }

    cbs->rx_buf = NULL;
    cbs->rx_size = 0;
}

static int coap_block_xmit_rx_buf_push(coap_block_xmit_status_t *cbs, const char *data, int size)
{
    char *old_ptr;

    if (!cbs->rx_buf) {
        cbs->rx_buf = (char *) malloc(size + 1);
        if (!cbs->rx_buf) {
            fprintf(stderr, "%s line %d: insufficient memory\n", __FUNCTION__, __LINE__);
            return -ENOMEM;
        }

        memcpy(cbs->rx_buf, data, size);
        cbs->rx_size = size;
    } else {
        old_ptr = cbs->rx_buf;

        cbs->rx_buf = (char *) realloc(cbs->rx_buf, cbs->rx_size + size + 1);
        if (!cbs->rx_buf) {
            cbs->rx_buf = old_ptr;
            fprintf(stderr, "%s line %d: insufficient memory\n", __FUNCTION__, __LINE__);
            return -ENOMEM;
        }

        memcpy(cbs->rx_buf + cbs->rx_size, data, size);
        cbs->rx_size += size;
    }

    cbs->rx_buf[cbs->rx_size] = 0;

    return 0;
}

void coap_block_xmit_reset(coap_block_xmit_status_t *cbs)
{
    cbs->curr_st = BLOCK_ST_IDLE;
    cbs->tx_content_format = -1;
    cbs->tx_response_code = -1;
    cbs->tx_block_size = DEFAULT_TX_BLOCK_SIZE;
    cbs->tx_free_buf = 0;

    coap_block_xmit_rx_buf_reset(cbs);
}

coap_response_xmit_result_t coap_block_response_start(coap_block_xmit_status_t *cbs, coap_pdu_t *request, coap_pdu_t *response)
{
    coap_block_t blk1_info, blk2_info;
    int has_blk1, has_blk2;

    size_t size;
    unsigned char *pbuf;
    unsigned char buf[4];

    has_blk1 = coap_get_block(request, COAP_OPTION_BLOCK1, &blk1_info);
    has_blk2 = coap_get_block(request, COAP_OPTION_BLOCK2, &blk2_info);

    if (has_blk2) {
        cbs->tx_block_size = 1 << (blk2_info.szx + 4);
    }

    coap_get_data(request, &size, &pbuf);

    switch (cbs->curr_st) {
        case BLOCK_ST_TX:
            if (!has_blk2) {
                fprintf(stderr, "%s line %d: BUG: no block2 option in tx state\n", __FUNCTION__, __LINE__);
                return (coap_response_xmit_result_t) - 1;
            }

            if (blk2_info.szx != block_size_to_shift(cbs->tx_block_size)) {
                /* change block size */
                cbs->tx_block_size = 1 << (4 + blk2_info.szx);
            }

            if (cbs->tx_response_code >= 0) {
                response->code = cbs->tx_response_code;
            }

            if (cbs->tx_content_format >= 0)
                coap_add_option(response,
                                COAP_OPTION_CONTENT_FORMAT,
                                coap_encode_var_bytes(buf, cbs->tx_content_format), buf);

            coap_write_block_opt(&blk2_info, COAP_OPTION_BLOCK2, response, cbs->tx_size);

            coap_add_block(response, cbs->tx_size, (unsigned char *)(cbs->tx_buf), blk2_info.num, blk2_info.szx);

            if (blk2_info.m) {
                return RESP_TX_TRANSMITTING;
            }

            if (cbs->tx_free_buf) {
                cbs->tx_free_buf = 0;

                if (cbs->tx_buf) {
                    free((void *) cbs->tx_buf);
                    cbs->tx_buf = NULL;
                }
            }

            cbs->curr_st = BLOCK_ST_TX_DONE;
            return RESP_TX_DONE;

        case BLOCK_ST_IDLE:
        case BLOCK_ST_RX_DONE:
        case BLOCK_ST_TX_DONE:
            coap_block_xmit_rx_buf_reset(cbs);

            if (!has_blk1) {
                /* no block option */
                coap_block_xmit_rx_buf_push(cbs, (const char *) pbuf, size);

                printf("Incoming non-block-wise request\n");
                printf("    Payload size = %d\n", size);

                cbs->curr_st = BLOCK_ST_RX_DONE;
                cbs->rx_last_block_no = -1;

                /* response->code = COAP_RESPONSE_CODE(204); */    /* 2.04 Changed */

                return RESP_RX_DONE;
            }

            if (blk1_info.num) {
                fprintf(stderr, "%s line %d: Error: non-zero block number in initial rx state\n", __FUNCTION__, __LINE__);
                fprintf(stderr, "  Maybe in block-wise async transmission?\n");
                return (coap_response_xmit_result_t) - 1;
            }

            if (!blk1_info.m) {
                /* only one block */
                coap_block_xmit_rx_buf_push(cbs, (const char *) pbuf, size);

                printf("Incoming block-wise request, with only 1 block.\n");
                printf("    Block size = %d\n", 1 << (blk1_info.szx + 4));
                printf("    Payload size = %d\n", size);

                cbs->curr_st = BLOCK_ST_RX_DONE;
                cbs->rx_last_block_no = 0;
                cbs->rx_block_size_shift = blk1_info.szx;

                /* response->code = COAP_RESPONSE_CODE(204); */    /* 2.04 Changed */

                return RESP_RX_DONE;
            }

            cbs->rx_last_block_no = 0;
            cbs->rx_block_size_shift = blk1_info.szx;
            cbs->retry_count = 0;
            cbs->curr_st = BLOCK_ST_RX;

            /* first block */
            coap_block_xmit_rx_buf_push(cbs, (const char *) pbuf, size);

            coap_add_option(response,
                            COAP_OPTION_BLOCK1,
                            coap_encode_var_bytes(buf, blk1_info.szx),
                            buf);

            response->code = COAP_RESPONSE_CODE(231);    /* 2.31 Continue */

            printf("Incoming block-wise request, first block\n");
            printf("    Block size = %d\n", 1 << (blk1_info.szx + 4));
            printf("    Payload size = %d\n", size);

            return RESP_RX_RECEIVING;

        case BLOCK_ST_RX:
            /* following block */
            if (blk1_info.num != cbs->rx_last_block_no + 1) {
                printf("Incoming block-wise request, block %d, %s\n", blk1_info.num, (blk1_info.num > cbs->rx_last_block_no + 1 ? "packet loss" : "duplicated"));
                printf("    Payload size = %d\n", size);

                if (cbs->retry_count > 4) {
                    response->code = COAP_RESPONSE_CODE(408);    /* 4.08 Request Entity Incomplete */

                    printf("Terminated\n");

                    return RESP_FAIL;
                }

                response->code = COAP_RESPONSE_CODE(231);    /* 2.31 Continue */

                coap_add_option(response,
                                COAP_OPTION_BLOCK2,
                                coap_encode_var_bytes(buf, (cbs->rx_last_block_no << 4) | blk1_info.szx),
                                buf);

                cbs->retry_count++;

                printf("Requesting for block %d\n", blk1_info.num + 1);

                return RESP_RX_RECEIVING;
            }

            cbs->retry_count = 0;
            cbs->rx_last_block_no++;
            cbs->rx_block_size_shift = blk1_info.szx;

            coap_block_xmit_rx_buf_push(cbs, (const char *) pbuf, size);

            if (blk1_info.m) {
                /* have more blocks */
                response->code = COAP_RESPONSE_CODE(231);    /* 2.31 Continue */

                coap_add_option(response,
                                COAP_OPTION_BLOCK1,
                                coap_encode_var_bytes(buf, (blk1_info.num << 4) | blk1_info.szx),
                                buf);

                printf("Incoming block-wise request, block %d\n", blk1_info.num);
                printf("    Payload size = %d\n", size);

                return RESP_RX_RECEIVING;
            }

            /* last block */
            /* response->code = COAP_RESPONSE_CODE(204); */    /* 2.04 Changed */

            printf("Incoming block-wise request, last block\n");
            printf("    Payload size = %d\n", size);

            cbs->curr_st = BLOCK_ST_RX_DONE;

            return RESP_RX_DONE;

        default:
            return (coap_response_xmit_result_t) - 1;
    }
}

void coap_block_response_rx_finish(coap_block_xmit_status_t *cbs, coap_pdu_t *response)
{
    uint8_t buf[4];

    if (cbs->rx_last_block_no >= 0) {
        coap_add_option(response,
                        COAP_OPTION_BLOCK1,
                        coap_encode_var_bytes(buf, (cbs->rx_last_block_no << 4) | cbs->rx_block_size_shift),
                        buf);
    }
}

coap_response_xmit_result_t coap_block_response_tx_start_standalone(coap_session_t *session, coap_block_xmit_status_t *cbs, coap_pdu_t *response, const void *data, int size, int content_format, int response_code)
{
    coap_block_t blk2_info;
    uint8_t buf[4];

    /* send the first block */
    cbs->tx_response_code = response_code;

    if (cbs->tx_response_code >= 0) {
        response->code = cbs->tx_response_code;
    }

    cbs->tx_content_format = content_format;

    if (cbs->tx_content_format >= 0)
        coap_add_option(response,
                        COAP_OPTION_CONTENT_FORMAT,
                        coap_encode_var_bytes(buf, cbs->tx_content_format), buf);

    if (size <= cbs->tx_block_size) {
        /* no need to use block */
        coap_add_data(response, size, data);

        if (session) {
            coap_send(session, response);
        }
        
        if (cbs->tx_free_buf) {
            cbs->tx_free_buf = 0;

            if (data) {
                free((void *) data);
                cbs->tx_buf = NULL;
            }
        }

        cbs->curr_st = BLOCK_ST_TX_DONE;

        return RESP_TX_DONE;
    }

    cbs->tx_buf = data;
    cbs->tx_size = size;

    blk2_info.num = 0;
    blk2_info.szx = block_size_to_shift(cbs->tx_block_size);

    coap_write_block_opt(&blk2_info, COAP_OPTION_BLOCK2, response, size);

    coap_block_response_rx_finish(cbs, response);

    coap_add_block(response, size, data, blk2_info.num, blk2_info.szx);

    if (session) {
        coap_send(session, response);
    }

    cbs->curr_st = BLOCK_ST_TX;

    return RESP_TX_TRANSMITTING;
}

coap_response_xmit_result_t coap_block_response_tx_start(coap_block_xmit_status_t *cbs, coap_pdu_t *response, const void *data, int size, int content_format, int response_code)
{
    return coap_block_response_tx_start_standalone(NULL, cbs, response, data, size, content_format, response_code);
}
