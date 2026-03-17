#include <crypto.h>
#include <utils.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/evp.h>

int aes_encrypt(const uint8_t *plaintext, int plaintext_len, const char *key, const char *iv, uint8_t *ciphertext) {
    EVP_CIPHER_CTX *ctx = NULL;
    int len = 0;
    int ciphertext_len = 0;

    DBGPRINT(DEBUG_TRACE, "key = %s\n", key);

    /*Create and initialise the context */
    if (!(ctx = EVP_CIPHER_CTX_new()))
    {
        return -1;
    }

    /*Initialise the encryption operation */
    if (EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, (const uint8_t *) key, (const uint8_t *) iv) != 1)
    {
        return -1;
    }

    /*Explictly enable padding*/
    EVP_CIPHER_CTX_set_padding(ctx, 1);

    /*
    * Provide the message to be encrypted, and obtain the encrypted output.
    * EVP_EncryptUpdate can be called multiple times if necessary
    */
    if (EVP_EncryptUpdate(ctx, ciphertext, &len, plaintext, plaintext_len) != 1)
    {
        return -1;
    }

    ciphertext_len = len;

    /*
    * Finalise the encryption. Further ciphertext bytes may be written at
    * this stage.
    */
    if (EVP_EncryptFinal_ex(ctx, ciphertext + len, &len) != 1)
    {
        return -1;
    }

    ciphertext_len += len;

    /* Clean up */
    EVP_CIPHER_CTX_free(ctx);

    return ciphertext_len;
}

int aes_decrypt(const uint8_t *ciphertext, int ciphertext_len, const char *key, const char *iv, uint8_t *plaintext) {
    EVP_CIPHER_CTX *ctx;

    int len;

    int plaintext_len;

    DBGPRINT(DEBUG_TRACE, "key = %s\n", key);

    /* Create and initialise the context */
    if (!(ctx = EVP_CIPHER_CTX_new()))
    {
        return -1;
    }

    /* Initialise the decryption operation */
    if (EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, (const uint8_t *) key, (const uint8_t *) iv) != 1)
    {
        return -1;
    }

    /* Explictly enable padding */
    EVP_CIPHER_CTX_set_padding(ctx, 1);

    /*
    * Provide the message to be decrypted, and obtain the plaintext output.
    * EVP_DecryptUpdate can be called multiple times if necessary
    */
    if (EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len) != 1)
    {
        return -1;
    }

    plaintext_len = len;

    /*
    * Finalise the decryption. Further plaintext bytes may be written at
    * this stage.
    */
    if (EVP_DecryptFinal_ex(ctx, plaintext + len, &len) != 1)
    {
        return -1;
    }

    plaintext_len += len;

    /* Clean up */
    EVP_CIPHER_CTX_free(ctx);

    return plaintext_len;
}

int base64_encode(const uint8_t *binarydata, int binarydata_len, uint8_t *encodedata)
{
    EVP_ENCODE_CTX ctx;
    int len, encodedata_len;

    memset(&ctx, 0, sizeof (ctx));

    EVP_EncodeInit(&ctx);

    EVP_EncodeUpdate(&ctx, encodedata, &len, binarydata, binarydata_len);

    encodedata_len = len;

    EVP_EncodeFinal(&ctx, encodedata + len, &len);

    encodedata_len += len;

    memset(&ctx, 0, sizeof (ctx));

    return encodedata_len;
}

int base64_decode(const uint8_t *encodedata, int encodedata_len, uint8_t *binarydata)
{
    EVP_ENCODE_CTX ctx;
    int len, decodedata_len;

    memset(&ctx, 0, sizeof (ctx));

    EVP_DecodeInit(&ctx);

    EVP_DecodeUpdate(&ctx, binarydata, &len, encodedata, encodedata_len);

    decodedata_len = len;

    EVP_DecodeFinal(&ctx, binarydata + len, &len);

    decodedata_len += len;

    memset(&ctx, 0, sizeof (ctx));

    return decodedata_len;
}

int base64_encodedata_len(int binarydata_len)
{
    int encodedata_len;

    encodedata_len = 4 * (binarydata_len / 3);

    if (binarydata_len % 3)
        encodedata_len += 4;

    encodedata_len++;

    return encodedata_len;
}

int aes128_size_align(int size)
{
    if (!size)
        return 16;

    if (size % 16)
        size += 16 - (size % 16);
    else
        size += 16;

    return size;
}


