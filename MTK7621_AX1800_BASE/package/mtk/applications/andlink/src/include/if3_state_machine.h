#ifndef __IF3_STATE_MACHINE_H__
#define __IF3_STATE_MACHINE_H__

#include <andlink.h>

typedef enum {
    EVENT_IF3_INIT = 0,
    EVENT_IF3_REGISTER,
    EVENT_IF3_ONLINE,
    EVENT_IF3_HEARTBEAT,
    EVENT_IF3_UNBIND,
    EVENT_IF3_UPGRADE,
	EVENT_IF3_UPGRADE_FW_NEW,
}IF3_EVENT;

int if3_state_machine_init(andlink_context *al_ctx);

#endif
