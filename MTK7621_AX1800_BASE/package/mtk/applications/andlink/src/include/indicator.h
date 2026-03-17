#ifndef __INDICATOR_H__
#define __INDICATOR_H__

#define DEVICE_REGISTER_FAILED 0
#define DEVICE_REGISTER_SUCCESS 1
#define DEVICE_REGISTER_ONGOING 2

#define SEARCH_GW_FAILED 0
#define SEARCH_GW_SUCCESS 1
#define SEARCH_GW_ONGOGING 2

void notify_device_register(int status);
void notify_search_gw(int status);

#endif
