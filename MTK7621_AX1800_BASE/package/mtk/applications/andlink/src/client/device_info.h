#ifndef __DEVICE_INFO__
#define __DEVICE_INFO__

typedef struct {
    char *key;
    char *value;
} device_item;

const device_item register_table[] = {
    { "deviceMac", "AABBCCDDEEFF" },
    { "deviceType", "30103" },
    { "productToken", "1ImttzrB9t3aShra"},
    { "timestamp", "734354788" }
};

#endif // !__DEVICE_INFO__