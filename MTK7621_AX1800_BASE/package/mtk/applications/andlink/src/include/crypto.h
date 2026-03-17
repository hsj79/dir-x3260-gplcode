#ifndef __CRYPTO_H__
#define __CRYPTO_H__

#include <stdint.h>

int aes_encrypt(const uint8_t *plaintext, int plaintext_len, const char *key, const char *iv, uint8_t *ciphertext);
int aes_decrypt(const uint8_t *ciphertext, int ciphertext_len, const char *key, const char *iv, uint8_t *plaintext);
int aes128_size_align(int size);
int base64_encodedata_len(int binarydata_len);
int base64_decode(const uint8_t *encodedata, int encodedata_len, uint8_t *binarydata);


#endif
