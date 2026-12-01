// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 110-130 bytes linked into the DemonWare library, named by
// address. Small callees the original link inlined are written out in place.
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

int FUN_574a80(mp_int *a, int size); // mp_grow

int FUN_574a80(mp_int *a, int size)
{
    int i;
    mp_digit *tmp;
    if (a->alloc < size)
    {
        size += (64 * 2) - (size % 64);
        tmp = (mp_digit *)realloc(a->dp, sizeof(mp_digit) * size);
        if (tmp == 0)
            return -2;
        a->dp = tmp;
        i = a->alloc;
        a->alloc = size;
        for (; i < a->alloc; i++)
            a->dp[i] = 0;
    }
    return 0;
}

int FUN_574c80(mp_int *a, int b)
{
    int x, res;
    if (b <= 0)
        return 0;
    if (a->alloc < a->used + b)
    {
        if ((res = FUN_574a80(a, a->used + b)) != 0)
            return res;
    }
    {
        mp_digit *top, *bottom;
        a->used += b;
        top = a->dp + a->used - 1;
        bottom = a->dp + a->used - 1 - b;
        for (x = a->used - 1; x >= b; x--)
            *top-- = *bottom--;
        top = a->dp;
        for (x = 0; x < b; x++)
            *top++ = 0;
    }
    return 0;
}

int FUN_574b00(mp_int *a);                       // mp_init
void FUN_574790(mp_int *a);                      // mp_clear
int FUN_575b70(mp_int *a, int b);                // mp_2expt
int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c); // s_mp_sub
int FUN_576a40(mp_int *a);                       // mp_signed_bin_size
int FUN_575030(mp_int *a);                       // mp_unsigned_bin_size
int FUN_579480(mp_int *a, unsigned char *b);     // mp_to_unsigned_bin

int FUN_576860(mp_int *a, mp_int *d)
{
    int res;
    mp_int tmp;
    if ((res = FUN_574b00(&tmp)) != 0)
        return res;
    {
        int r;
        mp_digit q;
        if (a->used == 0)
            r = 0;
        else
        {
            r = (a->used - 1) * 28;
            q = a->dp[a->used - 1];
            while (q > 0)
            {
                ++r;
                q >>= 1;
            }
        }
        if ((res = FUN_575b70(&tmp, r)) != 0)
            goto ERR;
    }
    res = FUN_5753e0(&tmp, a, d);
ERR:
    FUN_574790(&tmp);
    return res;
}

int FUN_57a8e0(mp_int *a, unsigned char *b, unsigned long *outlen)
{
    int size;
    {
        int r;
        mp_digit q;
        if (a->used == 0)
            r = 0;
        else
        {
            r = (a->used - 1) * 28;
            q = a->dp[a->used - 1];
            while (q > 0)
            {
                ++r;
                q >>= 1;
            }
        }
        size = 1 + r / 8 + ((r & 7) != 0 ? 1 : 0);
    }
    if (*outlen < (unsigned long)size)
        return -3;
    *outlen = FUN_576a40(a);
    {
        int res;
        if ((res = FUN_579480(a, b + 1)) != 0)
            return res;
        b[0] = (unsigned char)((a->sign == 0) ? 0 : 1);
        return 0;
    }
}

int FUN_579600(mp_int *a, unsigned char *b, unsigned long *outlen)
{
    int size;
    {
        int r;
        mp_digit q;
        if (a->used == 0)
            r = 0;
        else
        {
            r = (a->used - 1) * 28;
            q = a->dp[a->used - 1];
            while (q > 0)
            {
                ++r;
                q >>= 1;
            }
        }
        size = r / 8 + ((r & 7) != 0 ? 1 : 0);
    }
    if (*outlen < (unsigned long)size)
        return -3;
    *outlen = FUN_575030(a);
    return FUN_579480(a, b);
}

// ---------------------------------------------------------------- LibTomCrypt dh_sizes, find_prng

struct dh_set_570dc0
{
    int size;
    const char *name;
    const char *base;
    const char *prime;
};

extern const dh_set_570dc0 g_60d668[];
extern const char s_dhSizesFile2[] = "src/pk/dh/dh.c";

void FUN_570dc0(int *low, int *high)
{
    int x;
    if (low == 0)
        FUN_536d60("low != NULL", "src/pk/dh/dh.c", 0xe7);
    if (high == 0)
        FUN_536d60("high != NULL", s_dhSizesFile2, 0xe8);
    *low = 0x7fffffff;
    *high = 0;
    for (x = 0; g_60d668[x].size != 0; x++)
    {
        if (*low > g_60d668[x].size)
            *low = g_60d668[x].size;
        if (*high < g_60d668[x].size)
            *high = g_60d668[x].size;
    }
}

struct prng_descriptor_572100
{
    const char *name;
    int pad[9];
};

extern prng_descriptor_572100 g_85ebd0[32];

int FUN_572100(const char *name)
{
    int x;
    if (name == 0)
        FUN_536d60("name != NULL", "src/misc/crypt/crypt_find_prng.c", 0x21);
    for (x = 0; x < 32; x++)
        if ((g_85ebd0[x].name != 0) && strcmp(g_85ebd0[x].name, name) == 0)
            return x;
    return -1;
}

void *keep_dw_mr0 = (void *)&FUN_574a80;
void *keep_dw_mr1 = (void *)&FUN_574c80;
void *keep_dw_mr2 = (void *)&FUN_576860;
void *keep_dw_mr3 = (void *)&FUN_57a8e0;
void *keep_dw_mr4 = (void *)&FUN_579600;
void *keep_dw_mr5 = (void *)&FUN_570dc0;
void *keep_dw_mr6 = (void *)&FUN_572100;
