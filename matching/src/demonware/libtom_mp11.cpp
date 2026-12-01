// flags: /O2 /Ob1 /Gy
// LibTomMath comba multipliers and squarers linked into the DemonWare library, named by address
// (fast_s_mp_mul_high_digs, fast_s_mp_sqr).
#include "matching.h"
#include <stdlib.h>

typedef unsigned long mp_digit;
typedef unsigned __int64 mp_word;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574a80(mp_int *a, int size); // mp_grow

inline void clampInline11(mp_int *a)
{
    while (a->used > 0 && a->dp[a->used - 1] == 0)
        --(a->used);
    if (a->used == 0)
        a->sign = 0;
}

int FUN_575840(mp_int *a, mp_int *b, mp_int *c, int digs)
{
    int olduse, res, pa, ix, iz;
    mp_digit W[512];
    mp_word _W;
    pa = a->used + b->used;
    if (c->alloc < pa)
    {
        if ((res = FUN_574a80(c, pa)) != 0)
            return res;
    }
    pa = a->used + b->used;
    _W = 0;
    for (ix = digs; ix < pa; ix++)
    {
        int tx, ty, iy;
        mp_digit *tmpx, *tmpy;
        ty = b->used - 1 < ix ? b->used - 1 : ix;
        tx = ix - ty;
        tmpx = a->dp + tx;
        tmpy = b->dp + ty;
        iy = a->used - tx < ty + 1 ? a->used - tx : ty + 1;
        for (iz = 0; iz < iy; iz++)
            _W += ((mp_word)*tmpx++) * ((mp_word)*tmpy--);
        W[ix] = ((mp_digit)_W) & 0xfffffff;
        _W = _W >> ((mp_word)28);
    }
    W[ix] = ((mp_digit)_W) & 0xfffffff;
    olduse = c->used;
    c->used = pa;
    {
        mp_digit *tmpc;
        tmpc = c->dp + digs;
        for (ix = digs; ix <= pa; ix++)
            *tmpc++ = W[ix];
        for (; ix < olduse; ix++)
            *tmpc++ = 0;
    }
    clampInline11(c);
    return 0;
}

int FUN_5759c0(mp_int *a, mp_int *b)
{
    int olduse, res, pa, ix, iz;
    mp_digit W[512], *tmpx;
    mp_word W1;
    pa = a->used + a->used;
    if (b->alloc < pa)
    {
        if ((res = FUN_574a80(b, pa)) != 0)
            return res;
    }
    W1 = 0;
    for (ix = 0; ix < pa; ix++)
    {
        int tx, ty, iy;
        mp_word _W;
        mp_digit *tmpy;
        _W = 0;
        ty = a->used - 1 < ix ? a->used - 1 : ix;
        tx = ix - ty;
        tmpx = a->dp + tx;
        tmpy = a->dp + ty;
        iy = a->used - tx < ty + 1 ? a->used - tx : ty + 1;
        iy = iy < ((ty - tx + 1) >> 1) ? iy : ((ty - tx + 1) >> 1);
        for (iz = 0; iz < iy; iz++)
            _W += ((mp_word)*tmpx++) * ((mp_word)*tmpy--);
        _W = _W + _W + W1;
        if ((ix & 1) == 0)
            _W += ((mp_word)a->dp[ix >> 1]) * ((mp_word)a->dp[ix >> 1]);
        W[ix] = (mp_digit)(_W & 0xfffffff);
        W1 = _W >> ((mp_word)28);
    }
    olduse = b->used;
    b->used = a->used + a->used;
    {
        mp_digit *tmpb;
        tmpb = b->dp;
        for (ix = 0; ix < pa; ix++)
            *tmpb++ = W[ix] & 0xfffffff;
        for (; ix < olduse; ix++)
            *tmpb++ = 0;
    }
    clampInline11(b);
    return 0;
}

// ---------------------------------------------------------------- s_mp_sqr / mp_jacobi

int FUN_574b00(mp_int *a);                                  // mp_init
void FUN_574790(mp_int *a);                                 // mp_clear
int FUN_574c10(mp_int *a, int size);                        // mp_init_size
int FUN_575dc0(mp_int *a, mp_int *b);                       // mp_copy
int FUN_5748e0(mp_int *a);                                  // mp_cnt_lsb
int FUN_578050(mp_int *a, int b, mp_int *c, mp_int *d);     // mp_div_2d
int FUN_574840(mp_int *a, mp_digit b);                      // mp_cmp_d
int FUN_57a2f0(mp_int *a, mp_int *b, mp_int *c);            // mp_mod

inline void exch11(mp_int *a, mp_int *b)
{
    mp_int t;
    t = *a;
    *a = *b;
    *b = t;
}

inline int initCopy11(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_574b00(a)) != 0)
        return res;
    return FUN_575dc0(b, a);
}

int FUN_575200(mp_int *a, mp_int *b)
{
    mp_int t;
    int res, ix, iy, pa;
    mp_word r;
    mp_digit u, tmpx, *tmpt;
    pa = a->used;
    if ((res = FUN_574c10(&t, 2 * pa + 1)) != 0)
        return res;
    t.used = 2 * pa + 1;
    for (ix = 0; ix < pa; ix++)
    {
        r = ((mp_word)t.dp[2 * ix]) + ((mp_word)a->dp[ix]) * ((mp_word)a->dp[ix]);
        t.dp[ix + ix] = (mp_digit)(r & ((mp_word)0xfffffff));
        u = (mp_digit)(r >> ((mp_word)28));
        tmpx = a->dp[ix];
        tmpt = t.dp + (2 * ix + 1);
        for (iy = ix + 1; iy < pa; iy++)
        {
            r = ((mp_word)tmpx) * ((mp_word)a->dp[iy]);
            r = ((mp_word)*tmpt) + r + r + ((mp_word)u);
            *tmpt++ = (mp_digit)(r & ((mp_word)0xfffffff));
            u = (mp_digit)(r >> ((mp_word)28));
        }
        while (u != ((mp_digit)0))
        {
            r = ((mp_word)*tmpt) + ((mp_word)u);
            *tmpt++ = (mp_digit)(r & ((mp_word)0xfffffff));
            u = (mp_digit)(r >> ((mp_word)28));
        }
    }
    clampInline11(&t);
    exch11(&t, b);
    FUN_574790(&t);
    return 0;
}

inline int cmpD11(mp_int *a, mp_digit b)
{
    if (a->sign == 1)
        return -1;
    if (a->used > 1)
        return 1;
    if (a->dp[0] > b)
        return 1;
    else if (a->dp[0] < b)
        return -1;
    else
        return 0;
}

int FUN_57c150(mp_int *a, mp_int *p, int *c)
{
    mp_int a1, p1;
    int k, s, r, res;
    mp_digit residue;
    if (cmpD11(p, 0) != 1)
        return -3;
    if (a->used == 0)
    {
        *c = 0;
        return 0;
    }
    if (cmpD11(a, 1) == 0)
    {
        *c = 1;
        return 0;
    }
    s = 0;
    if ((res = initCopy11(&a1, a)) != 0)
        return res;
    if ((res = FUN_574b00(&p1)) != 0)
        goto LBL_A1;
    k = FUN_5748e0(&a1);
    if ((res = FUN_578050(&a1, k, &a1, 0)) != 0)
        goto LBL_P1;
    if ((k & 1) == 0)
        s = 1;
    else
    {
        residue = p->dp[0] & 7;
        if (residue == 1 || residue == 7)
            s = 1;
        else if (residue == 3 || residue == 5)
            s = -1;
    }
    if (((p->dp[0] & 3) == 3) && ((a1.dp[0] & 3) == 3))
        s = -s;
    if (FUN_574840(&a1, 1) == 0)
        *c = s;
    else
    {
        if ((res = FUN_57a2f0(p, &a1, &p1)) != 0)
            goto LBL_P1;
        if ((res = FUN_57c150(&p1, &a1, &r)) != 0)
            goto LBL_P1;
        *c = s * r;
    }
    res = 0;
LBL_P1:
    FUN_574790(&p1);
LBL_A1:
    FUN_574790(&a1);
    return res;
}

void *keep_dw_m11_2 = (void *)&FUN_575200;
void *keep_dw_m11_3 = (void *)&FUN_57c150;
void *keep_dw_m11_0 = (void *)&FUN_575840;
void *keep_dw_m11_1 = (void *)&FUN_5759c0;

// ---------------------------------------------------------------- mp_to_unsigned_bin / mp_sqrt

void FUN_5750b0(unsigned char *s, int len);                 // bn_reverse
int FUN_579880(mp_int *a, mp_int *b, mp_int *c, mp_int *d); // mp_div
int FUN_575be0(mp_int *a, mp_int *b, mp_int *c);            // mp_add
int FUN_575e30(mp_int *a, mp_int *b);                       // mp_div_2
int FUN_574870(mp_int *a, mp_int *b);                       // mp_cmp_mag
void FUN_5749f0(mp_int *a, mp_int *b);                      // mp_exch
void FUN_575070(mp_int *a);                                 // mp_zero
void FUN_5768e0(mp_int *a, int b);                          // mp_rshd

__forceinline int initInline11(mp_int *a)
{
    int i;
    mp_digit *dp = (mp_digit *)malloc(sizeof(mp_digit) * 64);
    a->dp = dp;
    if (dp == 0)
        return -2;
    for (i = 0; i < 64; i++)
        dp[i] = 0;
    a->used = 0;
    a->alloc = 64;
    a->sign = 0;
    return 0;
}

__forceinline int div2dInline11(mp_int *a, int b, mp_int *c, mp_int *d)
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
    if ((res = initInline11(&t)) != 0)
        return res;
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
    clampInline11(c);
    if (d != 0)
        exch11(&t, d);
    FUN_574790(&t);
    return 0;
}

int FUN_579480(mp_int *a, unsigned char *b)
{
    int x, res;
    mp_int t;
    if ((res = initCopy11(&t, a)) != 0)
        return res;
    x = 0;
    while (t.used != 0)
    {
        b[x++] = (unsigned char)(t.dp[0] & 255);
        if ((res = div2dInline11(&t, 8, &t, 0)) != 0)
        {
            FUN_574790(&t);
            return res;
        }
    }
    FUN_5750b0(b, x);
    FUN_574790(&t);
    return 0;
}

int FUN_57a6c0(mp_int *arg, mp_int *ret)
{
    int res;
    mp_int t1, t2;
    if (arg->sign == 1)
        return -3;
    if (arg->used == 0)
    {
        FUN_575070(ret);
        return 0;
    }
    if ((res = initCopy11(&t1, arg)) != 0)
        return res;
    if ((res = FUN_574b00(&t2)) != 0)
        goto E2;
    FUN_5768e0(&t1, t1.used / 2);
    if ((res = FUN_579880(arg, &t1, &t2, 0)) != 0)
        goto E1;
    if ((res = FUN_575be0(&t1, &t2, &t1)) != 0)
        goto E1;
    if ((res = FUN_575e30(&t1, &t1)) != 0)
        goto E1;
    do
    {
        if ((res = FUN_579880(arg, &t1, &t2, 0)) != 0)
            goto E1;
        if ((res = FUN_575be0(&t1, &t2, &t1)) != 0)
            goto E1;
        if ((res = FUN_575e30(&t1, &t1)) != 0)
            goto E1;
    } while (FUN_574870(&t1, &t2) == 1);
    FUN_5749f0(&t1, ret);
E1:
    FUN_574790(&t2);
E2:
    FUN_574790(&t1);
    return res;
}

void *keep_dw_m11_4 = (void *)&FUN_579480;
void *keep_dw_m11_5 = (void *)&FUN_57a6c0;
