#ifndef __STATE_MACHINE__
#define __STATE_MACHINE__

#include "andlink.h"

typedef enum {
    EVENT_START = 0,
    EVENT_SEARCH_GW,
    EVENT_WAIT_CONNECTION,
    EVENT_GET_IP,
    EVENT_CONNECT_QLINK,
    EVENT_CONNECT_NETWORK,
    EVENT_NETWORK_CONFIG,
    EVENT_ENABLE_SOFTAP,
    EVENT_START_IF6,
    EVENT_START_IF3,
    EVENT_START_IF5,
}EVENT;

int get_mac_addr();
int get_ip_addr();

int state_machine_init(andlink_context *andlink_ctx);
#endif
