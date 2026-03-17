#ifndef __IF6_STATE_MACHINE_H__
#define __IF6_STATE_MACHINE_H__
#include <andlink.h>

typedef enum {
    EVENT_IF6_INIT = 0,
    EVENT_UDP_CONNECT,
    EVENT_UDP_ONLINE,
    EVENT_UDP_AUTH,
    EVENT_UDP_HEARTBEAT,
    EVENT_UDP_PLUG_IN,
    EVENT_TCP_CONNECT,
    EVENT_TCP_DISCONNECT,
    EVENT_TCP_ONLINE,
    EVENT_TCP_AUTH,
    EVENT_TCP_INFO,
    EVENT_UPGRADE_DOWNLOAD,
    EVENT_UPGRADE_WRITE,
    EVENT_UPGRADE_REBOOT
}IF6_EVENT;

int if6_state_machine_init(andlink_context *al_ctx);

/***********************************extren use***********************************/
int do_requestplug_in();
int do_tcp_disconnect();
int if6_tcp_close_heartbeat_timer();/*tcp_timer_close*/
int if6_reset_tcp_hb_timer();

#endif