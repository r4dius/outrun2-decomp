// flags: /O2 /Ob1 /Gy
// More small LibTomCrypt / LibTomMath functions linked into the DemonWare library, named by address.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

// ---------------------------------------------------------------- LibTomMath

int FUN_576730(mp_int *a, const unsigned char *b, int c); // mp_read_unsigned_bin

int FUN_579080(mp_int *a, const unsigned char *b, int c)
{
    int res;
    if ((res = FUN_576730(a, b + 1, c - 1)) != 0)
        return res;
    if (b[0] == 0)
        a->sign = 0;
    else
        a->sign = 1;
    return 0;
}

int FUN_57b0c0(mp_int *a, mp_int *b, mp_int *c); // fast_mp_invmod
int FUN_57baf0(mp_int *a, mp_int *b, mp_int *c); // mp_invmod_slow

int FUN_57c2f0(mp_int *a, mp_int *b, mp_int *c)
{
    if (b->sign == 1 || b->used == 0)
        return -3;
    if (b->used > 0 && (b->dp[0] & 1) == 1)
        return FUN_57b0c0(a, b, c);
    return FUN_57baf0(a, b, c);
}

void FUN_575070(mp_int *a)
{
    int n;
    mp_digit *tmp;
    a->sign = 0;
    a->used = 0;
    tmp = a->dp;
    for (n = 0; n < a->alloc; n++)
        *tmp++ = 0;
}

unsigned long FUN_574a40(mp_int *a)
{
    int i;
    unsigned long res;
    if (a->used == 0)
        return 0;
    i = (a->used < 2 ? a->used : 2) - 1;
    res = a->dp[i];
    while (--i >= 0)
        res = (res << 28) | a->dp[i];
    return res;
}

int FUN_574ff0(mp_int *a)
{
    mp_digit *tmp;
    if (a->alloc != a->used && a->used > 0)
    {
        if ((tmp = (mp_digit *)realloc(a->dp, sizeof(mp_digit) * a->used)) == 0)
            return -2;
        a->dp = tmp;
        a->alloc = a->used;
    }
    return 0;
}

int FUN_574990(mp_int *a)
{
    int ix;
    if (a->used < 2)
        return 0;
    for (ix = 1; ix < a->used; ix++)
        if (a->dp[ix] != 0xfffffff)
            return 0;
    return 1;
}

// ---------------------------------------------------------------- LibTomCrypt

void FUN_57ce20(unsigned char *dst, int section, int subsection)
{
    if (dst == 0)
        FUN_536d60("dst != NULL", "src/pk/packet_store_header.c", 0x18);
    dst[0] = 4;
    dst[1] = 1;
    dst[2] = (unsigned char)section;
    dst[3] = (unsigned char)subsection;
}

struct hash_descriptor_57ceb0
{
    const char *name;
    unsigned char ID;
    char pad5[0x64 - 5];
};

extern hash_descriptor_57ceb0 g_85def8[32];

int FUN_57ceb0(unsigned char ID)
{
    int x;
    for (x = 0; x < 32; x++)
        if (g_85def8[x].ID == ID)
            return (g_85def8[x].name == 0) ? -1 : x;
    return -1;
}

int FUN_573370(int *keysize)
{
    if (keysize == 0)
        FUN_536d60("keysize != NULL", "src/ciphers/des.c", 0x751);
    if (*keysize < 8)
        return 3;
    *keysize = 8;
    return 0;
}

void FUN_57cef0(void *out, unsigned long outlen)
{
    unsigned char *mem = (unsigned char *)out;
    if (out == 0)
        FUN_536d60("out != NULL", "src/misc/zeromem.c", 0x21);
    while (outlen-- > 0)
        *mem++ = 0;
}

void *keep_dw_lu0 = (void *)&FUN_579080;
void *keep_dw_lu1 = (void *)&FUN_57c2f0;
void *keep_dw_lu2 = (void *)&FUN_575070;
void *keep_dw_lu3 = (void *)&FUN_574a40;
void *keep_dw_lu4 = (void *)&FUN_574ff0;
void *keep_dw_lu5 = (void *)&FUN_574990;
void *keep_dw_lu6 = (void *)&FUN_57ce20;
void *keep_dw_lu7 = (void *)&FUN_57ceb0;
void *keep_dw_lu8 = (void *)&FUN_573370;
void *keep_dw_lu9 = (void *)&FUN_57cef0;

extern const char s_aesKeysizeExpr[] = "keysize != NULL";

int FUN_57fd40(int *keysize)
{
    if (keysize == 0)
        FUN_536d60(s_aesKeysizeExpr, "src/ciphers/aes/aes.c", 0x2e3);
    if (*keysize < 16)
        return 3;
    if (*keysize < 24)
    {
        *keysize = 16;
        return 0;
    }
    else if (*keysize < 32)
    {
        *keysize = 24;
        return 0;
    }
    else
    {
        *keysize = 32;
        return 0;
    }
}

void *keep_dw_lu10 = (void *)&FUN_57fd40;
