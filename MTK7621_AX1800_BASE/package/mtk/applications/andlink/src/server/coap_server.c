#include <coap_server.h>

#include <coap/resource.h>
#include <coap/pdu.h>
#include <coap/address.h>

static void
init_resources(coap_context_t *ctx, request_handler hnd[], int hnd_count) {
    int index = 0;
    coap_resource_t *r;

    for (index = 0; index < hnd_count; index++) {
        r = coap_resource_init((unsigned char *)hnd[index].path, strlen(hnd[index].path), COAP_RESOURCE_FLAGS_NOTIFY_CON);
        coap_register_handler(r, hnd[index].method, hnd[index].handler);
        coap_add_resource(ctx, r);
    }


}

static void
fill_keystore(coap_context_t *ctx) {
    static uint8_t key[] = "secretPSK";
    size_t key_len = sizeof(key) - 1;
    coap_context_set_psk(ctx, "CoAP", key, key_len);
}

int coap_server_init(coap_context_t *ctx, request_handler hnd[], int hnd_count) {

    fill_keystore(ctx);
    init_resources(ctx, hnd, hnd_count);

    return 0;
}

int coap_server_deinit() {

    return 0;
}

void send_response() {

}