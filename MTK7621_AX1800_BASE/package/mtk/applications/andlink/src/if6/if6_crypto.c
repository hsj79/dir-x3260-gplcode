#ifndef __IF6CRYPTO__
#define __IF6CRYPTO__
#include <if6_crypto.h>
#include <utils.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
    
#include <openssl/evp.h>

static char IV[16] = {0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30};

static char base64char[64] =
{
    'A','B','C','D','E','F','G','H',
    'I','J','K','L','M','N','O','P',
    'Q','R','S','T','U','V','W','X',
    'Y','Z',
    'a','b','c','d','e','f','g','h',
    'i','j','k','l','m','n','o','p',
    'q','r','s','t','u','v','w','x',
    'y','z',
    '0','1','2','3','4','5','6','7',
    '8','9','+','/'
};

static int base64_decode1( const char * base64, int len, unsigned char * bindata )
{
    int i, j;
    unsigned char k;
    unsigned char temp[4];
    for ( i = 0, j = 0; base64[i] != '\0' && i != len; i += 4 )
    {
        memset( temp, 0xFF, sizeof(temp) );
        for ( k = 0 ; k < 64 ; k ++ )
        {
            if ( base64char[k] == base64[i] )
                temp[0]= k;
        }
        for ( k = 0 ; k < 64 ; k ++ )
        {
            if ( base64char[k] == base64[i+1] )
                temp[1]= k;
        }
        for ( k = 0 ; k < 64 ; k ++ )
        {
            if ( base64char[k] == base64[i+2] )
                temp[2]= k;
        }
        for ( k = 0 ; k < 64 ; k ++ )
        {
            if ( base64char[k] == base64[i+3] )
                temp[3]= k;
        }

        bindata[j++] = ((unsigned char)(((unsigned char)(temp[0] << 2))&0xFC)) |
                ((unsigned char)((unsigned char)(temp[1]>>4)&0x03));
        if ( base64[i+2] == '=' )
            break;

        bindata[j++] = ((unsigned char)(((unsigned char)(temp[1] << 4))&0xF0)) |
                ((unsigned char)((unsigned char)(temp[2]>>2)&0x0F));
        if ( base64[i+3] == '=' )
            break;

        bindata[j++] = ((unsigned char)(((unsigned char)(temp[2] << 6))&0xF0)) |
                ((unsigned char)(temp[3]&0x3F));
    }
    return j;
}

static char * base64_encode_fixlen( const unsigned char * bindata, char * base64, int binlength )
{
    int i, j;
    unsigned char current;

    for ( i = 0, j = 0 ; i < binlength ; i += 3 )
    {
        current = (bindata[i] >> 2) ;
        current &= (unsigned char)0x3F;
        base64[j++] = base64char[(int)current];

        current = ( (unsigned char)(bindata[i] << 4 ) ) & ( (unsigned char)0x30 ) ;
        if ( i + 1 >= binlength )
        {
            base64[j++] = base64char[(int)current];
            base64[j++] = '=';
            base64[j++] = '=';
            break;
        }
        current |= ( (unsigned char)(bindata[i+1] >> 4) ) & ( (unsigned char) 0x0F );
        base64[j++] = base64char[(int)current];

        current = ( (unsigned char)(bindata[i+1] << 2) ) & ( (unsigned char)0x3C ) ;
        if ( i + 2 >= binlength )
        {
            base64[j++] = base64char[(int)current];
            base64[j++] = '=';
            break;
        }
        current |= ( (unsigned char)(bindata[i+2] >> 6) ) & ( (unsigned char) 0x03 );
        base64[j++] = base64char[(int)current];

        current = ( (unsigned char)bindata[i+2] ) & ( (unsigned char)0x3F ) ;
        base64[j++] = base64char[(int)current];
    }
    //base64[j] = '\0';
    return base64;
}

//return encrypted data length
int if6_get_encrypt_payload(unsigned char *data, const char *key, unsigned char **out)
{
    int len_aes128 = 0, len_base64 = 0;
    uint8_t *buff_aes = NULL;
    
    if (data == NULL || key == NULL) {
        DBGPRINT(DEBUG_WARN, "data is null or key is null,return\n");
        return 0;
    }

    DBGPRINT(DEBUG_TRACE, "key: %s, data: %s\n", key, data);
    
    len_aes128 = aes128_size_align(strlen((char *)data));
    buff_aes = (uint8_t *)malloc(len_aes128);
    memset(buff_aes, 0, len_aes128);

    if (aes_encrypt(data, strlen((char *)data), key, (char *)IV, buff_aes) != len_aes128)
    {
        DBGPRINT(DEBUG_WARN, "encrypt error!\n");
        return 0;
    }

#if 1
    //自定义的密文base64编码，解决原来的base64加密报文len比真实要发送的多1，江苏移动if6平台解析不出来
    len_base64 = ((len_aes128 - 1)/3 + 1)*4;
    if (len_base64 <= 0) {
        DBGPRINT(DEBUG_WARN, "base64 error!\n");
        return 0;
    }
    *out = (unsigned char *)malloc(len_base64);
    memset(*out, 0, len_base64);

    base64_encode_fixlen(buff_aes, *out, len_aes128);
#else
    len_base64 = base64_encodedata_len(len_aes128);
    if (len_base64 <= 0) {
        DBGPRINT(DEBUG_WARN, "base64 error!\n");
        return 0;
    }
    *out = (unsigned char *)malloc(len_base64);
    memset(*out, 0, len_base64);

    EVP_EncodeBlock(*out, buff_aes, len_aes128);
#endif
    DBGPRINT(DEBUG_TRACE, "encrypt payload out is:%s\n", *out);
    free(buff_aes);
    
    return len_base64;
}

int if6_get_decrypt_payload(unsigned char *data, const char *key, unsigned char **out)
{
    int len_aes128 = 0, len_base64 = 0, len_orig = 0;
    uint8_t *buff_aes = NULL;

    if (data == NULL || key == NULL) {
        DBGPRINT(DEBUG_WARN, "data is null or key is null,return\n");
        return 0;
    }
    
    DBGPRINT(DEBUG_TRACE, "key: %s, data: %s\n", key, data);
    
    len_base64 = strlen((char *)data);
    buff_aes = (uint8_t *)malloc(len_base64);
    memset(buff_aes, 0, len_base64);
    len_aes128 = base64_decode(data, len_base64, buff_aes);

    *out = (unsigned char *)malloc(len_aes128);
    if ((len_orig = aes_decrypt(buff_aes, len_aes128, key, IV, *out)) < 0) {
        DBGPRINT(DEBUG_WARN, "aes decode error,len_orig = %d\n", len_orig);
        return 0;
    }
    
    (*out)[len_orig] = 0;
    
    DBGPRINT(DEBUG_TRACE, "decrypt payload out is:%s\n", *out);
    free(buff_aes);
    return len_orig;
}


#endif
