#include "coap_client.h"
#include "../include/coap_list.h"
#include <coap/net.h>
#include <coap/block.h>
#include <coap/mem.h>
#include <coap/address.h>
#include <coap/debug.h>

#include <stdio.h>
#include <stdlib.h>
#include <utils.h>

#include <arpa/inet.h>
#include <pthread.h>

static coap_list_t *optlist = NULL;
char *rsp_buffer;
int pingResult = -1; //1: success, others: fail
char gwip[256] = {0};
/* reading is done when this flag is set */
int ready = 0;
typedef unsigned char method_t;
method_t method = 1;                    /* the method we are using in our requests */

#define NODE_TIMEOUT 60// remove node from list if exceed 60s

typedef struct coap_response_data {
    char *data;
    int data_length;
    size_t token_length;
    uint64_t token;
    time_t ts;
    struct coap_response_data *next;
} coap_response_data_node_t;

coap_response_data_node_t *response_data_head;
pthread_mutex_t mutex;

static uint64_t token2int64(size_t token_length, const uint8_t *token)
{
    uint64_t tmp = 0;
    size_t i;
    for (i = 0; i < token_length; i++) {
        tmp |= ((uint64_t)token[i]) << (i << 3);
    }
    return tmp;
}

int checkTokenExisted(size_t token_length, uint8_t *token)
{
    coap_response_data_node_t *out, *tmp;
    uint64_t tmp_token;
    if (!token_length) {
        return 0;
    }

    tmp_token = token2int64(token_length, token);
    LL_FOREACH_SAFE(response_data_head, out, tmp) {
        if (out->token_length) {
            if (out->token_length == token_length && (out->token == tmp_token)) {
                DBGPRINT(DEBUG_INFO, "==>find the right token existed\n");

                return 1;
            }
        }
    }
    //pthread_mutex_unlock(&mutex);
    return 0;
}

int coap_response_data_add(size_t token_length, uint8_t *token, char *data,int len)
{
    coap_response_data_node_t *ndata;
    coap_response_data_node_t *out, *tmp;
    uint64_t tmp_token;

    if (token_length && token) {
        ndata = (coap_response_data_node_t *)malloc(sizeof(coap_response_data_node_t));
        if (!ndata) {
            fprintf(stderr, "%s: Error: insufficient memory\n", __FUNCTION__);
            return 0;
        }
        memset(ndata, 0, sizeof(coap_response_data_node_t));

        ndata->ts = get_timestamp();
        ndata->token_length = token_length;
        ndata->data_length = len;
        tmp_token = token2int64(token_length, token);
        ndata->token = tmp_token;
        DBGPRINT(DEBUG_INFO, "==>add token len=%d,token2int64 value=0x%llx\n", token_length, tmp_token);
        ndata->data = (char *)malloc(len + 1);
        memset(ndata->data, 0, len + 1);
        memcpy(ndata->data, data, len);
    } else {
        DBGPRINT(DEBUG_WARN, "==>Get token fail...\n");
        return 0;
    }
    pthread_mutex_lock(&mutex);
    DBGPRINT(DEBUG_INFO, "==>get mutex\n");
    LL_PREPEND(response_data_head, ndata);
    LL_FOREACH_SAFE(response_data_head, out, tmp) {
        DBGPRINT(DEBUG_INFO, "==>after add current token=0x%16llx\n", out->token);
    }
    DBGPRINT(DEBUG_INFO, "==>free mutex\n");
    pthread_mutex_unlock(&mutex);

    return 1;
}

int coap_response_data_get(size_t token_length, uint8_t *token,char **ret)
{
    coap_response_data_node_t *out,*tmp;
    uint64_t tmp_token;
    if (!token_length) {
        return 0;
    }

    if (token_length && token) {
        
        DBGPRINT(DEBUG_INFO, "excute get object token=0x%02x%02x%02x%02x%02x%02x%02x%02x\n", 
            token[0], token[1], token[2], token[3],
            token[4], token[5], token[6], token[7]);
        
        tmp_token = token2int64(token_length, token);
        DBGPRINT(DEBUG_INFO, "==>excute get object: token len=%d,token2int64 value=0x%llx\n", token_length, tmp_token);
        pthread_mutex_lock(&mutex);

        LL_FOREACH_SAFE(response_data_head, out, tmp) {
            DBGPRINT(DEBUG_INFO, "==>current out->token=0x%llx\n", out->token);
            if (out->token_length) {
                if (out->token_length == token_length && (out->token == tmp_token)) {
                    if (out->data) {
                        DBGPRINT(DEBUG_INFO, "==>get out->data=%s\n", out->data);
                        *ret = (char *)malloc(out->data_length + 1);
                        memset(*ret, 0, out->data_length + 1);
                        memcpy(*ret, out->data, out->data_length);
                    }
                    LL_DELETE(response_data_head, out);
                    if (out->data) {
                        free(out->data);
                    }
                    free(out);

                    pthread_mutex_unlock(&mutex);
                    return 1;
                }

                //remove node stored exceed 60s
                if(get_timestamp() - out->ts > NODE_TIMEOUT) {
                    DBGPRINT(DEBUG_INFO, "remove timeout node\n");
                    LL_DELETE(response_data_head, out);
                }
            }
        }

        pthread_mutex_unlock(&mutex);
    }

    DBGPRINT(DEBUG_WARN, "==>token error\n");
    return 0;
}

static inline int
check_token(coap_pdu_t *received, coap_pdu_t *sent)
{
    char temp1[9] = {0}, temp2[9] = {0};
    DBGPRINT(DEBUG_INFO, "==>\n");
        
    if ((NULL != received) && (NULL != sent)) {
        strncpy(temp1, (char *)received->token, 8);
        strncpy(temp2, (char *)sent->token, 8);
        DBGPRINT(DEBUG_INFO, "received->token: %s, sent->token: %s\n", temp1, temp2);
        return received->token_length == sent->token_length &&
               memcmp(received->token, sent->token, sent->token_length) == 0;
    } else {
        return 0;
    }

}


static void
message_handler(struct coap_context_t *ctx,
                coap_session_t *session,
                coap_pdu_t *sent,
                coap_pdu_t *received,
                const coap_tid_t id)
{

    coap_pdu_t *pdu = NULL;
    coap_opt_t *block_opt;
    coap_opt_iterator_t opt_iter;
    unsigned char buf[4];
    coap_list_t *option;
    size_t len = 0;
    unsigned char *databuf = NULL;
    coap_tid_t tid;
    extern coap_block_t block;
    extern str payload;
    int ipaddr_len = 0;


    coap_address_t r_addr;
    r_addr = session->remote_addr;
    struct sockaddr_in sin = r_addr.addr.sin;
    ipaddr_len =  strlen((char *)inet_ntoa(sin.sin_addr));
    memcpy((char *)gwip, (char *)inet_ntoa(sin.sin_addr), ipaddr_len);

    DBGPRINT(DEBUG_TRACE, "==>received->code = 0x%02x\n", received->code);  

    
    DBGPRINT(DEBUG_INFO, "received token=0x%02x%02x%02x%02x%02x%02x%02x%02x\n", 
        (received->token)[0], (received->token)[1],
        (received->token)[2], (received->token)[3],
        (received->token)[4], (received->token)[5],
        (received->token)[6], (received->token)[7]);
    if(sent != NULL)
        DBGPRINT(DEBUG_INFO, "sent token=0x%02x%02x%02x%02x%02x%02x%02x%02x\n", 
        (sent->token)[0], (sent->token)[1],
        (sent->token)[2], (sent->token)[3],
        (sent->token)[4], (sent->token)[5],
        (sent->token)[7], (sent->token)[7]);

    // check if this is a response to our original request
    //heartbeat COAP_MESSAGE_NON Request will geit COAP_MESSAGE_NON response, and sent is NULL
    if (received->type != COAP_MESSAGE_NON &&  !check_token(received, sent)) {
        // drop if this was just some message, or send RST in case of notification
        if (!sent && (received->type == COAP_MESSAGE_CON ||
                      received->type == COAP_MESSAGE_NON)) {
            coap_send_rst(session, received);
        }
        DBGPRINT(DEBUG_INFO, "no token\n");
        return;
    }

    if (received->type == COAP_MESSAGE_RST) {
        DBGPRINT(DEBUG_INFO, "got RST message\n");
        return;
    }

    /* output the received data, if any */
    if (COAP_RESPONSE_CLASS(received->code) == 2) {

        /* Got some data, check if block option is set. Behavior is undefined if
        * both, Block1 and Block2 are present. */
        block_opt = coap_check_option(received, COAP_OPTION_BLOCK2, &opt_iter);
        if (block_opt) { /* handle Block2 */

            /*  check if we are looking at the correct block number */
            if (coap_get_data(received, &len, &databuf)) {
            }


            
        } else { /* no Block2 option */
            block_opt = coap_check_option(received, COAP_OPTION_BLOCK1, &opt_iter);
            if (block_opt) { /* handle Block1 */
                unsigned int szx = COAP_OPT_BLOCK_SZX(block_opt);

                if (szx != block.szx) {
                    unsigned int bytes_sent = ((block.num + 1) << (block.szx + 4));
                    if (bytes_sent % (1 << (szx + 4)) == 0) {
                        /* Recompute the block number of the previous packet given the new block size */
                        block.num = (bytes_sent >> (szx + 4)) - 1;
                        block.szx = szx;
                        
                    } else {
                       
                    }
                }

                if (payload.length <= (block.num + 1) * (1 << (block.szx + 4))) {
                    //debug("upload ready\n");
                    ready = 1;
                    return;
                }
                
                //if (pdu) {
                if (0) {
                    /* add URI components from optlist */
                    for (option = optlist; option; option = option->next) {
                        coap_option *o = (coap_option *)(option->data);
                        switch (COAP_OPTION_KEY(*o)) {
                            case COAP_OPTION_URI_HOST:
                            case COAP_OPTION_URI_PORT:
                            case COAP_OPTION_URI_PATH:
                            case COAP_OPTION_CONTENT_FORMAT:
                            case COAP_OPTION_URI_QUERY:
                                coap_add_option(pdu,
                                                COAP_OPTION_KEY(*o),
                                                COAP_OPTION_LENGTH(*o),
                                                COAP_OPTION_DATA(*o));
                                break;
                            default:
                                ;     /* skip other options */
                        }
                    }

                    block.num++;
                    block.m = ((block.num + 1) * (1 << (block.szx + 4)) < payload.length);

                    //debug("send block %d\n", block.num);
                    coap_add_option(pdu,
                                    COAP_OPTION_BLOCK1,
                                    coap_encode_var_bytes(buf,
                                                          (block.num << 4) | (block.m << 3) | block.szx), buf);

                    coap_add_block(pdu,
                                   payload.length,
                                   payload.s,
                                   block.num,
                                   block.szx);
                    coap_show_pdu(pdu);

                    tid = coap_send(session, pdu);

                    if (tid == COAP_INVALID_TID) {

                    } else {

                    }

                    return;
                }
            } else {

                /* There is no block option set, just read the data and we are done. */
                if (coap_get_data(received, &len, &databuf)) {

                }
            }
        }
    } else {    /* no 2.05 */

        /* check if an error was signaled and output payload if so */
        DBGPRINT(DEBUG_TRACE, "no 2.05\n");
        if (COAP_RESPONSE_CLASS(received->code) >= 4) {
            fprintf(stderr, "%d.%02d",
                    (received->code >> 5), received->code & 0x1F);
            if (coap_get_data(received, &len, &databuf)) {
                fprintf(stderr, " ");

                while (len--) {
                    fprintf(stderr, "%c", *databuf++);
                }

            }

            fprintf(stderr, "\n");
        }

    }
    if ((0 != len) && (NULL != databuf)) {
        if (sent != NULL && sent->type == COAP_MESSAGE_CON && coap_response_data_add(received->token_length, received->token,(char *)databuf, len)) {
            DBGPRINT(DEBUG_INFO, "==>add rsp node success,resp data=%s\n", databuf);
        } else {
            DBGPRINT(DEBUG_WARN, "==>DO NOT add rsp node\n");
        }

    }
    /* any pdu that has been created in this function must be sent by now */
    assert(pdu == NULL);

    /* our job is done, we can exit at any time */
    ready = coap_check_option(received, COAP_OPTION_SUBSCRIPTION, &opt_iter) == NULL;
}

static void
nack_message_handler(struct coap_context_t *ctx,
    coap_session_t *session,
    coap_pdu_t *sent,
    coap_nack_reason_t nack_reason,
    const coap_tid_t id) {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (nack_reason == COAP_NACK_RST) {
        pingResult = 0;
        ready = 1;
    }

    return;
}

int coap_client_init(coap_context_t *ctx) {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    coap_register_option(ctx, COAP_OPTION_BLOCK2);
    coap_register_response_handler(ctx, message_handler);
    coap_register_nack_handler(ctx, nack_message_handler);

    return 0;
}
