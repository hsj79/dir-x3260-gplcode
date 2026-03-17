/* md5.h */

#ifndef _MD5_H_
#define _MD5_H_
#include <memory.h>
#include <stdio.h>

#define R_memset(x, y, z) memset(x, y, z)
#define R_memcpy(x, y, z) memcpy(x, y, z)
#define R_memcmp(x, y, z) memcmp(x, y, z)

typedef unsigned long UINT4;
typedef unsigned char *POINTER;

/* MD5 context. */
typedef struct {
    /* state (ABCD) */
    UINT4 state[4];

    /* number of bits, modulo 2^64 (lsb first) */
    UINT4 count[2];

    /* input buffer */
    unsigned char buffer[64];
} MD5_CTX;

/* md5_res: the length of md5_res must be more than 16 Bytes */
unsigned char * mi_md5(unsigned char * content, int len, unsigned char *md5_res);
unsigned char * mi_md5_hex32(unsigned char *content, int len, unsigned char *md532_res);
void MD5Init (MD5_CTX *context);
void MD5Update(MD5_CTX *context, unsigned char *input, unsigned int inputLen);
void MD5Final (unsigned char digest[16], MD5_CTX *context);
#endif /* _MD5_H_ */

