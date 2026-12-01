// flags: /O2 /Ob1 /Gy
// LibTomMath functions of 250-300 bytes linked into the DemonWare library, named by address
// (mp_toradix, mp_mul_2d, s_mp_add, mp_add_d, mp_radix_size).
#include "matching.h"
#include <stdlib.h>

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574b00(mp_int *a);                                  // mp_init
void FUN_574790(mp_int *a);                                 // mp_clear
int FUN_574a80(mp_int *a, int size);                        // mp_grow
int FUN_575dc0(mp_int *a, mp_int *b);                       // mp_copy
int FUN_576240(mp_int *a, mp_int *b);                       // mp_init_copy
int FUN_5781c0(mp_int *a, mp_digit b, mp_int *c, mp_digit *d); // mp_div_d
void FUN_5750b0(unsigned char *s, int len);                 // bn_reverse
int FUN_574c80(mp_int *a, int b);                           // mp_lshd
int FUN_576b00(mp_int *a, mp_digit b, mp_int *c);           // mp_sub_d

extern const char *g_7351d4; // mp_s_rmap

inline void clampInline9(mp_int *a)
{
    while (a->used > 0 && a->dp[a->used - 1] == 0)
        --(a->used);
    if (a->used == 0)
        a->sign = 0;
}

inline int countBits9(mp_int *a)
{
    int r;
    mp_digit q;
    if (a->used == 0)
        return 0;
    r = (a->used - 1) * 28;
    q = a->dp[a->used - 1];
    while (q > 0)
    {
        ++r;
        q >>= 1;
    }
    return r;
}

// ---------------------------------------------------------------- mp_toradix

inline int initCopyT(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_574b00(a)) != 0)
        return res;
    return FUN_575dc0(b, a);
}

int FUN_579670(mp_int *a, char *str, int radix)
{
    int res, digs;
    mp_int t;
    mp_digit d;
    char *_s = str;
    if (radix < 2 || radix > 64)
        return -3;
    if (a->used == 0)
    {
        *str++ = '0';
        *str = '\0';
        return 0;
    }
    if ((res = initCopyT(&t, a)) != 0)
        return res;
    if (t.sign == 1)
    {
        ++_s;
        *str++ = '-';
        t.sign = 0;
    }
    digs = 0;
    while (t.used != 0)
    {
        if ((res = FUN_5781c0(&t, (mp_digit)radix, &t, &d)) != 0)
        {
            FUN_574790(&t);
            return res;
        }
        *str++ = g_7351d4[d];
        ++digs;
    }
    FUN_5750b0((unsigned char *)_s, digs);
    *str = '\0';
    FUN_574790(&t);
    return 0;
}

// ---------------------------------------------------------------- mp_mul_2d

int FUN_576320(mp_int *a, int b, mp_int *c)
{
    mp_digit d;
    int res;
    if (a != c)
    {
        if ((res = FUN_575dc0(a, c)) != 0)
            return res;
    }
    if (c->alloc < (int)(c->used + b / 28 + 1))
    {
        if ((res = FUN_574a80(c, c->used + b / 28 + 1)) != 0)
            return res;
    }
    if (b >= 28)
    {
        if ((res = FUN_574c80(c, b / 28)) != 0)
            return res;
    }
    d = (mp_digit)(b % 28);
    if (d != 0)
    {
        mp_digit *tmpc, shift, mask, r, rr;
        int x;
        mask = (((mp_digit)1) << d) - 1;
        shift = 28 - d;
        tmpc = c->dp;
        r = 0;
        for (x = 0; x < c->used; x++)
        {
            rr = (*tmpc >> shift) & mask;
            *tmpc = ((*tmpc << d) | r) & 0xfffffff;
            ++tmpc;
            r = rr;
        }
        if (r != 0)
            c->dp[(c->used)++] = r;
    }
    clampInline9(c);
    return 0;
}

// ---------------------------------------------------------------- s_mp_add

int FUN_5750e0(mp_int *a, mp_int *b, mp_int *c)
{
    mp_int *x;
    int olduse, res, min, max;
    if (a->used > b->used)
    {
        min = b->used;
        max = a->used;
        x = a;
    }
    else
    {
        min = a->used;
        max = b->used;
        x = b;
    }
    if (c->alloc < max + 1)
    {
        if ((res = FUN_574a80(c, max + 1)) != 0)
            return res;
    }
    olduse = c->used;
    c->used = max + 1;
    {
        mp_digit u, *tmpa, *tmpb, *tmpc;
        int i;
        tmpa = a->dp;
        tmpb = b->dp;
        tmpc = c->dp;
        u = 0;
        for (i = 0; i < min; i++)
        {
            *tmpc = *tmpa++ + *tmpb++ + u;
            u = *tmpc >> ((mp_digit)28);
            *tmpc++ &= 0xfffffff;
        }
        if (min != max)
        {
            for (; i < max; i++)
            {
                *tmpc = x->dp[i] + u;
                u = *tmpc >> ((mp_digit)28);
                *tmpc++ &= 0xfffffff;
            }
        }
        *tmpc++ = u;
        for (i = c->used; i < olduse; i++)
            *tmpc++ = 0;
    }
    clampInline9(c);
    return 0;
}

// ---------------------------------------------------------------- mp_add_d

int FUN_575c50(mp_int *a, mp_digit b, mp_int *c)
{
    int res, ix, oldused;
    mp_digit *tmpa, *tmpc, mu;
    if (c->alloc < a->used + 1)
    {
        if ((res = FUN_574a80(c, a->used + 1)) != 0)
            return res;
    }
    if (a->sign == 1 && (a->used > 1 || a->dp[0] >= b))
    {
        a->sign = 0;
        res = FUN_576b00(a, b, c);
        a->sign = c->sign = 1;
        return res;
    }
    oldused = c->used;
    c->sign = 0;
    tmpa = a->dp;
    tmpc = c->dp;
    if (a->sign == 0)
    {
        *tmpc = *tmpa++ + b;
        mu = *tmpc >> 28;
        *tmpc++ &= 0xfffffff;
        for (ix = 1; ix < a->used; ix++)
        {
            *tmpc = *tmpa++ + mu;
            mu = *tmpc >> 28;
            *tmpc++ &= 0xfffffff;
        }
        ix++;
        *tmpc++ = mu;
        c->used = a->used + 1;
    }
    else
    {
        c->used = 1;
        if (a->used == 1)
            *tmpc++ = b - a->dp[0];
        else
            *tmpc++ = b;
        ix = 1;
    }
    while (ix++ < oldused)
        *tmpc++ = 0;
    clampInline9(c);
    return 0;
}

// ---------------------------------------------------------------- mp_radix_size

int FUN_578f50(mp_int *a, int radix, int *size)
{
    int res, digs;
    mp_int t;
    mp_digit d;
    *size = 0;
    if (radix == 2)
    {
        *size = countBits9(a) + (a->sign == 1 ? 1 : 0) + 1;
        return 0;
    }
    if (radix < 2 || radix > 64)
        return -3;
    if (a->used == 0)
    {
        *size = 2;
        return 0;
    }
    digs = 0;
    if (a->sign == 1)
        ++digs;
    if ((res = FUN_576240(&t, a)) != 0)
        return res;
    t.sign = 0;
    while (t.used != 0)
    {
        if ((res = FUN_5781c0(&t, (mp_digit)radix, &t, &d)) != 0)
        {
            FUN_574790(&t);
            return res;
        }
        ++digs;
    }
    FUN_574790(&t);
    *size = digs + 1;
    return 0;
}

void *keep_dw_m9_0 = (void *)&FUN_579670;
void *keep_dw_m9_1 = (void *)&FUN_576320;
void *keep_dw_m9_2 = (void *)&FUN_5750e0;
void *keep_dw_m9_3 = (void *)&FUN_575c50;
void *keep_dw_m9_4 = (void *)&FUN_578f50;

// ---------------------------------------------------------------- mp_sub_d / mp_or / mp_xor

int FUN_575c50(mp_int *a, mp_digit b, mp_int *c);

int FUN_576b00(mp_int *a, mp_digit b, mp_int *c)
{
    mp_digit *tmpa, *tmpc, mu;
    int res, ix, oldused;
    if (c->alloc < a->used + 1)
    {
        if ((res = FUN_574a80(c, a->used + 1)) != 0)
            return res;
    }
    if (a->sign == 1)
    {
        a->sign = 0;
        res = FUN_575c50(a, b, c);
        a->sign = c->sign = 1;
        return res;
    }
    oldused = c->used;
    tmpa = a->dp;
    tmpc = c->dp;
    if ((a->used == 1 && a->dp[0] <= b) || a->used == 0)
    {
        if (a->used == 1)
            *tmpc++ = b - *tmpa;
        else
            *tmpc++ = b;
        ix = 1;
        c->sign = 1;
        c->used = 1;
    }
    else
    {
        c->sign = 0;
        c->used = a->used;
        *tmpc = *tmpa++ - b;
        mu = *tmpc >> (sizeof(mp_digit) * 8 - 1);
        *tmpc++ &= 0xfffffff;
        for (ix = 1; ix < a->used; ix++)
        {
            *tmpc = *tmpa++ - mu;
            mu = *tmpc >> (sizeof(mp_digit) * 8 - 1);
            *tmpc++ &= 0xfffffff;
        }
    }
    while (ix++ < oldused)
        *tmpc++ = 0;
    clampInline9(c);
    return 0;
}

inline void clampMacro9(mp_int *a)
{
    while (a->used && a->dp[a->used - 1] == 0)
        --(a->used);
    a->sign = a->used ? a->sign : 0;
}

inline int initCopy9(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_574b00(a)) != 0)
        return res;
    return FUN_575dc0(b, a);
}

inline void exch9(mp_int *a, mp_int *b)
{
    mp_int t;
    t = *a;
    *a = *b;
    *b = t;
}

int FUN_576470(mp_int *a, mp_int *b, mp_int *c)
{
    int res, ix, px;
    mp_int t, *x;
    if (a->used > b->used)
    {
        if ((res = initCopy9(&t, a)) != 0)
            return res;
        px = b->used;
        x = b;
    }
    else
    {
        if ((res = initCopy9(&t, b)) != 0)
            return res;
        px = a->used;
        x = a;
    }
    for (ix = 0; ix < px; ix++)
        t.dp[ix] |= x->dp[ix];
    clampInline9(&t);
    exch9(c, &t);
    FUN_574790(&t);
    return 0;
}

int FUN_577a80(mp_int *a, mp_int *b, mp_int *c)
{
    int res, ix, px;
    mp_int t, *x;
    if (a->used > b->used)
    {
        if ((res = initCopy9(&t, a)) != 0)
            return res;
        px = b->used;
        x = b;
    }
    else
    {
        if ((res = initCopy9(&t, b)) != 0)
            return res;
        px = a->used;
        x = a;
    }
    for (ix = 0; ix < px; ix++)
        t.dp[ix] ^= x->dp[ix];
    clampInline9(&t);
    exch9(c, &t);
    FUN_574790(&t);
    return 0;
}

void *keep_dw_m9_5 = (void *)&FUN_576b00;
void *keep_dw_m9_6 = (void *)&FUN_576470;
void *keep_dw_m9_7 = (void *)&FUN_577a80;

// ---------------------------------------------------------------- mp_toradix_n / mp_dr_reduce

int FUN_579770(mp_int *a, char *str, int radix, int maxlen)
{
    int res, digs;
    mp_int t;
    mp_digit d;
    char *_s = str;
    if (maxlen < 3 || radix < 2 || radix > 64)
        return -3;
    if (a->used == 0)
    {
        *str++ = '0';
        *str = '\0';
        return 0;
    }
    if ((res = FUN_576240(&t, a)) != 0)
        return res;
    if (t.sign == 1)
    {
        ++_s;
        *str++ = '-';
        t.sign = 0;
        --maxlen;
    }
    digs = 0;
    while (t.used != 0)
    {
        if ((res = FUN_5781c0(&t, (mp_digit)radix, &t, &d)) != 0)
        {
            FUN_574790(&t);
            return res;
        }
        *str++ = g_7351d4[d];
        ++digs;
        if (--maxlen == 1)
            break;
    }
    FUN_5750b0((unsigned char *)_s, digs);
    *str = '\0';
    FUN_574790(&t);
    return 0;
}

int FUN_574870(mp_int *a, mp_int *b);               // mp_cmp_mag
int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c);    // s_mp_sub

typedef unsigned __int64 mp_word9;

int FUN_576050(mp_int *x, mp_int *n, mp_digit k)
{
    int err, i, m;
    mp_word9 r;
    mp_digit mu, *tmpx1, *tmpx2;
    m = n->used;
    if (x->alloc < m + m)
    {
        if ((err = FUN_574a80(x, m + m)) != 0)
            return err;
    }
top:
    tmpx1 = x->dp;
    tmpx2 = x->dp + m;
    mu = 0;
    for (i = 0; i < m; i++)
    {
        r = ((mp_word9)*tmpx2++) * ((mp_word9)k) + *tmpx1 + mu;
        *tmpx1++ = (mp_digit)(r & 0xfffffff);
        mu = (mp_digit)(r >> ((mp_word9)28));
    }
    *tmpx1++ = mu;
    for (i = m + 1; i < x->used; i++)
        *tmpx1++ = 0;
    clampInline9(x);
    if (FUN_574870(x, n) != -1)
    {
        FUN_5753e0(x, n, x);
        goto top;
    }
    return 0;
}

void *keep_dw_m9_8 = (void *)&FUN_579770;
void *keep_dw_m9_9 = (void *)&FUN_576050;

// ---------------------------------------------------------------- mp_and

inline void clearInline9(mp_int *a)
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

int FUN_577f30(mp_int *a, mp_int *b, mp_int *c)
{
    int res, ix, px;
    mp_int t, *x;
    if (a->used > b->used)
    {
        if ((res = initCopy9(&t, a)) != 0)
            return res;
        px = b->used;
        x = b;
    }
    else
    {
        if ((res = initCopy9(&t, b)) != 0)
            return res;
        px = a->used;
        x = a;
    }
    for (ix = 0; ix < px; ix++)
        t.dp[ix] &= x->dp[ix];
    for (; ix < t.used; ix++)
        t.dp[ix] = 0;
    clampInline9(&t);
    exch9(c, &t);
    clearInline9(&t);
    return 0;
}

void *keep_dw_m9_10 = (void *)&FUN_577f30;

// ---------------------------------------------------------------- mp_div_2d

void FUN_575070(mp_int *a);                  // mp_zero
int FUN_576270(mp_int *a, int b, mp_int *c); // mp_mod_2d
void FUN_5768e0(mp_int *a, int b);           // mp_rshd
void FUN_574760(mp_int *a);                  // mp_clamp
void FUN_5749f0(mp_int *a, mp_int *b);       // mp_exch

int FUN_578050(mp_int *a, int b, mp_int *c, mp_int *d)
{
    mp_digit D, r, rr;
    int x, res;
    mp_int t;
    if (b <= 0)
    {
        res = FUN_575dc0(a, c);
        if (d != 0)
            FUN_575070(d);
        return res;
    }
    if ((res = FUN_574b00(&t)) != 0)
        return res;
    if (d != 0)
    {
        if ((res = FUN_576270(a, b, &t)) != 0)
        {
            FUN_574790(&t);
            return res;
        }
    }
    if ((res = FUN_575dc0(a, c)) != 0)
    {
        FUN_574790(&t);
        return res;
    }
    if (b >= 28)
        FUN_5768e0(c, b / 28);
    D = (mp_digit)(b % 28);
    if (D != 0)
    {
        mp_digit *tmpc, mask, shift;
        mask = (((mp_digit)1) << D) - 1;
        shift = 28 - D;
        tmpc = c->dp + (c->used - 1);
        r = 0;
        for (x = c->used - 1; x >= 0; x--)
        {
            rr = *tmpc & mask;
            *tmpc = (*tmpc >> D) | (r << shift);
            --tmpc;
            r = rr;
        }
    }
    FUN_574760(c);
    if (d != 0)
        FUN_5749f0(&t, d);
    FUN_574790(&t);
    return 0;
}

void *keep_dw_m9_11 = (void *)&FUN_578050;
