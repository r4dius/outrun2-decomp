// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 60-80 bytes linked into the DemonWare library, named by address.
#include "matching.h"

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574870(mp_int *a, mp_int *b); // mp_cmp_mag
int FUN_575dc0(mp_int *a, mp_int *b); // mp_copy

int FUN_575d80(mp_int *a, mp_int *b)
{
    if (a->sign != b->sign)
    {
        if (a->sign == 1)
            return -1;
        else
            return 1;
    }
    if (a->sign == 1)
        return FUN_574870(b, a);
    else
        return FUN_574870(a, b);
}

int FUN_575030(mp_int *a)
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
        size = r;
    }
    return size / 8 + ((size & 7) != 0 ? 1 : 0);
}

int FUN_576a40(mp_int *a)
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
        size = r;
    }
    return 1 + size / 8 + ((size & 7) != 0 ? 1 : 0);
}

int FUN_576430(mp_int *a, mp_int *b)
{
    int res;
    if (a != b)
    {
        if ((res = FUN_575dc0(a, b)) != 0)
            return res;
    }
    if (b->used != 0)
        b->sign = (a->sign == 0) ? 1 : 0;
    else
        b->sign = 0;
    return 0;
}

int FUN_574fa0(mp_int *a)
{
    int ix, iy;
    if (a->used == 0)
        return 0;
    else if (a->used == 1)
        return 1;
    else if (a->used > 1)
    {
        for (iy = ix = 0; ix < a->used; ix++)
            if (a->dp[ix] == 0xfffffff)
                ++iy;
        return (iy >= (a->used / 2)) ? 1 : 0;
    }
    return 0;
}

extern const int g_616410[16];

int FUN_5748e0(mp_int *a)
{
    int x;
    mp_digit q, qq;
    if (a->used == 0)
        return 0;
    for (x = 0; x < a->used && a->dp[x] == 0; x++)
        ;
    q = a->dp[x];
    x *= 28;
    if ((q & 1) == 0)
    {
        do
        {
            qq = q & 15;
            x += g_616410[qq];
            q >>= 4;
        } while (qq == 0);
    }
    return x;
}

struct sizes_574ef0
{
    int k;
    int t;
};

extern const sizes_574ef0 g_616540[8];

int FUN_574ef0(int size)
{
    int x;
    for (x = 0; x < 8; x++)
    {
        if (g_616540[x].k == size)
            return g_616540[x].t;
        else if (g_616540[x].k > size)
            return (x == 0) ? 0x1c : g_616540[x - 1].t;
    }
    return g_616540[x - 1].t + 1;
}

int FUN_57ce60(unsigned char *src, int section, int subsection)
{
    unsigned long ver;
    if (src == 0)
        FUN_536d60("src != NULL", "src/pk/packet_valid_header.c", 0x1a);
    ver = ((unsigned long)src[1] << 8) | ((unsigned long)src[0]);
    if ((ver > 0x104) || (section != (int)src[2]) || (subsection != (int)src[3]))
        return 7;
    return 0;
}

void *keep_dw_lv0 = (void *)&FUN_575d80;
void *keep_dw_lv1 = (void *)&FUN_575030;
void *keep_dw_lv2 = (void *)&FUN_576a40;
void *keep_dw_lv3 = (void *)&FUN_576430;
void *keep_dw_lv4 = (void *)&FUN_574fa0;
void *keep_dw_lv5 = (void *)&FUN_5748e0;
void *keep_dw_lv6 = (void *)&FUN_574ef0;
void *keep_dw_lv7 = (void *)&FUN_57ce60;

#include <stdarg.h>
#include <stdlib.h>

void FUN_574790(mp_int *a)
{
    int i;
    if (a->dp != 0)
    {
        for (i = 0; i < a->used; i++)
            a->dp[i] = 0;
        free(a->dp);
        a->dp = 0;
        a->alloc = a->used = 0;
        a->sign = 0;
    }
}

void FUN_5747e0(mp_int *mp, ...)
{
    mp_int *next_mp = mp;
    va_list args;
    va_start(args, mp);
    while (next_mp != 0)
    {
        if (next_mp->dp != 0)
        {
            int i;
            for (i = 0; i < next_mp->used; i++)
                next_mp->dp[i] = 0;
            free(next_mp->dp);
            next_mp->dp = 0;
            next_mp->alloc = next_mp->used = 0;
            next_mp->sign = 0;
        }
        next_mp = va_arg(args, mp_int *);
    }
    va_end(args);
}

void FUN_5749f0(mp_int *a, mp_int *b)
{
    mp_int t;
    t = *a;
    *a = *b;
    *b = t;
}

void *keep_dw_lv8 = (void *)&FUN_574790;
void *keep_dw_lv9 = (void *)&FUN_5747e0;
void *keep_dw_lv10 = (void *)&FUN_5749f0;
