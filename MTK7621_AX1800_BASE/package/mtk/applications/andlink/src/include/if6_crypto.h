#ifndef __IF6CRYPTO__
#define __IF6CRYPTO__

typedef unsigned char uint8_t;


int if6_get_decrypt_payload(unsigned char *data, const char *key, unsigned char **out);
int if6_get_encrypt_payload(unsigned char *data, const char *key, unsigned char **out);


#endif
