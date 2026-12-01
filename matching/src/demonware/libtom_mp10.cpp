// flags: /O2 /Ob1 /Gy
// LibTomMath functions of 350 bytes linked into the DemonWare library, named by address
// (mp_exptmod, mp_div_3, fast_s_mp_mul_digs).
#include "matching.h"

typedef unsigned long mp_digit;
typedef unsigned __int64 mp_word;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574b00(mp_int *a);                                         // mp_init
void FUN_574790(mp_int *a);                                        // mp_clear
void FUN_5747e0(mp_int *mp, ...);                                  // mp_clear_multi
int FUN_574a80(mp_int *a, int size);                               // mp_grow
int FUN_574c10(mp_int *a, int size);                               // mp_init_size
int FUN_57c2f0(mp_int *a, mp_int *b, mp_int *c);                   // mp_invmod
int FUN_577f00(mp_int *a, mp_int *b);                              // mp_abs
int FUN_574fa0(mp_int *a);                                         // mp_reduce_is_2k_l
int FUN_574990(mp_int *a);                                         // mp_dr_is_modulus
int FUN_574f40(mp_int *a);                                         // mp_reduce_is_2k
int FUN_57a960(mp_int *G, mp_int *X, mp_int *P, mp_int *Y, int r); // s_mp_exptmod
int FUN_57b400(mp_int *G, mp_int *X, mp_int *P, mp_int *Y, int r); // mp_exptmod_fast

inline void clampInline10(mp_int *a)
{
    while (a->used > 0 && a->dp[a->used - 1] == 0)
        --(a->used);
    if (a->used == 0)
        a->sign = 0;
}

inline void exch10(mp_int *a, mp_int *b)
{
    mp_int t;
    t = *a;
    *a = *b;
    *b = t;
}

// ---------------------------------------------------------------- mp_exptmod

int FUN_57c330(mp_int *G, mp_int *X, mp_int *P, mp_int *Y)
{
    int dr;
    if (P->sign == 1)
        return -3;
    if (X->sign == 1)
    {
        mp_int tmpG, tmpX;
        int err;
        if ((err = FUN_574b00(&tmpG)) != 0)
            return err;
        if ((err = FUN_57c2f0(G, P, &tmpG)) != 0)
        {
            FUN_574790(&tmpG);
            return err;
        }
        if ((err = FUN_574b00(&tmpX)) != 0)
        {
            FUN_574790(&tmpG);
            return err;
        }
        if ((err = FUN_577f00(X, &tmpX)) != 0)
        {
            FUN_5747e0(&tmpG, &tmpX, (mp_int *)0);
            return err;
        }
        err = FUN_57c330(&tmpG, &tmpX, P, Y);
        FUN_5747e0(&tmpG, &tmpX, (mp_int *)0);
        return err;
    }
    if (FUN_574fa0(P) == 1)
        return FUN_57a960(G, X, P, Y, 1);
    dr = FUN_574990(P);
    if (dr == 0)
        dr = FUN_574f40(P) << 1;
    if (((P->used > 0 && ((P->dp[0] & 1) == 1)) ? 1 : 0) == 1 || dr != 0)
        return FUN_57b400(G, X, P, Y, dr);
    else
        return FUN_57a960(G, X, P, Y, 0);
}

// ---------------------------------------------------------------- mp_div_3

int FUN_575ef0(mp_int *a, mp_int *c, mp_digit *d)
{
    mp_int q;
    mp_word w, t;
    mp_digit b;
    int res, ix;
    b = (mp_digit)((((mp_word)1) << ((mp_word)28)) / ((mp_word)3));
    if ((res = FUN_574c10(&q, a->used)) != 0)
        return res;
    q.used = a->used;
    q.sign = a->sign;
    w = 0;
    for (ix = a->used - 1; ix >= 0; ix--)
    {
        w = (w << ((mp_word)28)) | ((mp_word)a->dp[ix]);
        if (w >= 3)
        {
            t = (w * ((mp_word)b)) >> ((mp_word)28);
            w -= t + t + t;
            while (w >= 3)
            {
                t += 1;
                w -= 3;
            }
        }
        else
        {
            t = 0;
        }
        q.dp[ix] = (mp_digit)t;
    }
    if (d != 0)
        *d = (mp_digit)w;
    if (c != 0)
    {
        clampInline10(&q);
        exch10(&q, c);
    }
    FUN_574790(&q);
    return res;
}

// ---------------------------------------------------------------- fast_s_mp_mul_digs

int FUN_5756e0(mp_int *a, mp_int *b, mp_int *c, int digs)
{
    int olduse, res, pa, ix, iz;
    mp_digit W[512];
    mp_word _W;
    if (c->alloc < digs)
    {
        if ((res = FUN_574a80(c, digs)) != 0)
            return res;
    }
    pa = digs < a->used + b->used ? digs : a->used + b->used;
    _W = 0;
    for (ix = 0; ix < pa; ix++)
    {
        int tx, ty;
        int iy;
        mp_digit *tmpx, *tmpy;
        ty = b->used - 1 < ix ? b->used - 1 : ix;
        tx = ix - ty;
        tmpx = a->dp + tx;
        tmpy = b->dp + ty;
        iy = a->used - tx < ty + 1 ? a->used - tx : ty + 1;
        for (iz = 0; iz < iy; ++iz)
            _W += ((mp_word)*tmpx++) * ((mp_word)*tmpy--);
        W[ix] = ((mp_digit)_W) & 0xfffffff;
        _W = _W >> ((mp_word)28);
    }
    W[ix] = (mp_digit)(_W & 0xfffffff);
    olduse = c->used;
    c->used = pa;
    {
        mp_digit *tmpc;
        tmpc = c->dp;
        for (ix = 0; ix < pa + 1; ix++)
            *tmpc++ = W[ix];
        for (; ix < olduse; ix++)
            *tmpc++ = 0;
    }
    clampInline10(c);
    return 0;
}

void *keep_dw_m10_0 = (void *)&FUN_57c330;
void *keep_dw_m10_1 = (void *)&FUN_575ef0;
void *keep_dw_m10_2 = (void *)&FUN_5756e0;

// ---------------------------------------------------------------- mp_reduce

int FUN_575dc0(mp_int *a, mp_int *b);                      // mp_copy
void FUN_5768e0(mp_int *a, int b);                         // mp_rshd
int FUN_578e20(mp_int *a, mp_int *b, mp_int *c);           // mp_mul
int FUN_577d40(mp_int *a, mp_int *b, mp_int *c, int digs); // s_mp_mul_high_digs
int FUN_576270(mp_int *a, int b, mp_int *c);               // mp_mod_2d
int FUN_577b90(mp_int *a, mp_int *b, mp_int *c, int digs); // s_mp_mul_digs
int FUN_576a90(mp_int *a, mp_int *b, mp_int *c);           // mp_sub
int FUN_574840(mp_int *a, mp_digit b);                     // mp_cmp_d
void FUN_576950(mp_int *a, mp_digit b);                    // mp_set
int FUN_574c80(mp_int *a, int b);                          // mp_lshd
int FUN_575be0(mp_int *a, mp_int *b, mp_int *c);           // mp_add
int FUN_575d80(mp_int *a, mp_int *b);                      // mp_cmp
int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c);           // s_mp_sub

inline int initCopy10(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_574b00(a)) != 0)
        return res;
    return FUN_575dc0(b, a);
}

int FUN_5790c0(mp_int *x, mp_int *m, mp_int *mu)
{
    mp_int q;
    int res, um = m->used;
    if ((res = initCopy10(&q, x)) != 0)
        return res;
    FUN_5768e0(&q, um - 1);
    if (((unsigned long)um) > (((mp_digit)1) << (28 - 1)))
    {
        if ((res = FUN_578e20(&q, mu, &q)) != 0)
            goto CLEANUP;
    }
    else
    {
        if ((res = FUN_577d40(&q, mu, &q, um)) != 0)
            goto CLEANUP;
    }
    FUN_5768e0(&q, um + 1);
    if ((res = FUN_576270(x, 28 * (um + 1), x)) != 0)
        goto CLEANUP;
    if ((res = FUN_577b90(&q, m, &q, um + 1)) != 0)
        goto CLEANUP;
    if ((res = FUN_576a90(x, &q, x)) != 0)
        goto CLEANUP;
    if (FUN_574840(x, 0) == -1)
    {
        FUN_576950(&q, 1);
        if ((res = FUN_574c80(&q, um + 1)) != 0)
            goto CLEANUP;
        if ((res = FUN_575be0(x, &q, x)) != 0)
            goto CLEANUP;
    }
    while (FUN_575d80(x, m) != -1)
    {
        if ((res = FUN_5753e0(x, m, x)) != 0)
            goto CLEANUP;
    }
CLEANUP:
    FUN_574790(&q);
    return res;
}

void *keep_dw_m10_3 = (void *)&FUN_5790c0;

// ---------------------------------------------------------------- mp_montgomery_reduce

int FUN_5754d0(mp_int *x, mp_int *n, mp_digit rho); // fast_mp_montgomery_reduce
int FUN_574870(mp_int *a, mp_int *b);               // mp_cmp_mag

int FUN_578c90(mp_int *x, mp_int *n, mp_digit rho)
{
    int ix, res, digs;
    mp_digit mu;
    digs = n->used * 2 + 1;
    if ((digs < 512) && n->used < 256)
        return FUN_5754d0(x, n, rho);
    if (x->alloc < digs)
    {
        if ((res = FUN_574a80(x, digs)) != 0)
            return res;
    }
    x->used = digs;
    for (ix = 0; ix < n->used; ix++)
    {
        mu = (mp_digit)(((mp_word)x->dp[ix]) * ((mp_word)rho) & 0xfffffff);
        {
            int iy;
            mp_digit *tmpn, *tmpx, u;
            mp_word r;
            tmpn = n->dp;
            tmpx = x->dp + ix;
            u = 0;
            for (iy = 0; iy < n->used; iy++)
            {
                r = ((mp_word)mu) * ((mp_word)*tmpn++) + ((mp_word)u) + ((mp_word)*tmpx);
                u = (mp_digit)(r >> ((mp_word)28));
                *tmpx++ = (mp_digit)(r & ((mp_word)0xfffffff));
            }
            while (u)
            {
                *tmpx += u;
                u = *tmpx >> 28;
                *tmpx++ &= 0xfffffff;
            }
        }
    }
    clampInline10(x);
    FUN_5768e0(x, n->used);
    if (FUN_574870(x, n) != -1)
        return FUN_5753e0(x, n, x);
    return 0;
}

void *keep_dw_m10_4 = (void *)&FUN_578c90;

// ---------------------------------------------------------------- s_mp_mul_digs / s_mp_mul_high_digs

int FUN_575840(mp_int *a, mp_int *b, mp_int *c, int digs); // fast_s_mp_mul_high_digs

int FUN_577b90(mp_int *a, mp_int *b, mp_int *c, int digs)
{
    mp_int t;
    int res, pa, pb, ix, iy;
    mp_digit u;
    mp_word r;
    mp_digit tmpx, *tmpt, *tmpy;
    if (((digs) < 512) && (a->used < b->used ? a->used : b->used) < 256)
        return FUN_5756e0(a, b, c, digs);
    if ((res = FUN_574c10(&t, digs)) != 0)
        return res;
    t.used = digs;
    pa = a->used;
    for (ix = 0; ix < pa; ix++)
    {
        u = 0;
        pb = b->used < digs - ix ? b->used : digs - ix;
        tmpx = a->dp[ix];
        tmpt = t.dp + ix;
        tmpy = b->dp;
        for (iy = 0; iy < pb; iy++)
        {
            r = ((mp_word)*tmpt) + ((mp_word)tmpx) * ((mp_word)*tmpy++) + ((mp_word)u);
            *tmpt++ = (mp_digit)(r & ((mp_word)0xfffffff));
            u = (mp_digit)(r >> ((mp_word)28));
        }
        if (ix + iy < digs)
            *tmpt = u;
    }
    clampInline10(&t);
    exch10(&t, c);
    FUN_574790(&t);
    return 0;
}

int FUN_577d40(mp_int *a, mp_int *b, mp_int *c, int digs)
{
    mp_int t;
    int res, pa, pb, ix, iy;
    mp_digit u;
    mp_word r;
    mp_digit tmpx, *tmpt, *tmpy;
    if (((a->used + b->used + 1) < 512) && (a->used < b->used ? a->used : b->used) < 256)
        return FUN_575840(a, b, c, digs);
    if ((res = FUN_574c10(&t, a->used + b->used + 1)) != 0)
        return res;
    t.used = a->used + b->used + 1;
    pa = a->used;
    pb = b->used;
    for (ix = 0; ix < pa; ix++)
    {
        u = 0;
        tmpx = a->dp[ix];
        tmpt = &(t.dp[digs]);
        tmpy = b->dp + (digs - ix);
        for (iy = digs - ix; iy < pb; iy++)
        {
            r = ((mp_word)*tmpt) + ((mp_word)tmpx) * ((mp_word)*tmpy++) + ((mp_word)u);
            *tmpt++ = (mp_digit)(r & ((mp_word)0xfffffff));
            u = (mp_digit)(r >> ((mp_word)28));
        }
        *tmpt = u;
    }
    clampInline10(&t);
    exch10(&t, c);
    FUN_574790(&t);
    return 0;
}

void *keep_dw_m10_5 = (void *)&FUN_577b90;
void *keep_dw_m10_6 = (void *)&FUN_577d40;

// ---------------------------------------------------------------- mp_gcd

void FUN_575070(mp_int *a);                             // mp_zero
int FUN_5748e0(mp_int *a);                              // mp_cnt_lsb
int FUN_578050(mp_int *a, int b, mp_int *c, mp_int *d); // mp_div_2d
void FUN_5749f0(mp_int *a, mp_int *b);                  // mp_exch
int FUN_576320(mp_int *a, int b, mp_int *c);            // mp_mul_2d

inline int absInline10(mp_int *a, mp_int *b)
{
    int res;
    if (a != b)
    {
        if ((res = FUN_575dc0(a, b)) != 0)
            return res;
    }
    b->sign = 0;
    return 0;
}

int FUN_578360(mp_int *a, mp_int *b, mp_int *c)
{
    mp_int u, v;
    int k, u_lsb, v_lsb, res;
    if (a->used == 0 && b->used != 0)
        return absInline10(b, c);
    if (a->used != 0 && b->used == 0)
        return absInline10(a, c);
    if (a->used == 0)
    {
        FUN_575070(c);
        return 0;
    }
    if ((res = initCopy10(&u, a)) != 0)
        return res;
    if ((res = initCopy10(&v, b)) != 0)
        goto LBL_U;
    u.sign = v.sign = 0;
    u_lsb = FUN_5748e0(&u);
    v_lsb = FUN_5748e0(&v);
    k = u_lsb < v_lsb ? u_lsb : v_lsb;
    if (k > 0)
    {
        if ((res = FUN_578050(&u, k, &u, 0)) != 0)
            goto LBL_V;
        if ((res = FUN_578050(&v, k, &v, 0)) != 0)
            goto LBL_V;
    }
    if (u_lsb != k)
    {
        if ((res = FUN_578050(&u, u_lsb - k, &u, 0)) != 0)
            goto LBL_V;
    }
    if (v_lsb != k)
    {
        if ((res = FUN_578050(&v, v_lsb - k, &v, 0)) != 0)
            goto LBL_V;
    }
    while (v.used != 0)
    {
        if (FUN_574870(&u, &v) == 1)
            FUN_5749f0(&u, &v);
        if ((res = FUN_5753e0(&v, &u, &v)) != 0)
            goto LBL_V;
        if ((res = FUN_578050(&v, FUN_5748e0(&v), &v, 0)) != 0)
            goto LBL_V;
    }
    if ((res = FUN_576320(&u, k, c)) != 0)
        goto LBL_V;
    c->sign = 0;
    res = 0;
LBL_V:
    FUN_574790(&u);
LBL_U:
    FUN_574790(&v);
    return res;
}

void *keep_dw_m10_7 = (void *)&FUN_578360;

// ---------------------------------------------------------------- fast_mp_montgomery_reduce

int FUN_5754d0(mp_int *x, mp_int *n, mp_digit rho)
{
    int ix, res, olduse;
    mp_word W[512];
    olduse = x->used;
    if (x->alloc < n->used + 1)
    {
        if ((res = FUN_574a80(x, n->used + 1)) != 0)
            return res;
    }
    {
        mp_word *_W;
        mp_digit *tmpx;
        _W = W;
        tmpx = x->dp;
        for (ix = 0; ix < x->used; ix++)
            *_W++ = *tmpx++;
        for (; ix < n->used * 2 + 1; ix++)
            *_W++ = 0;
    }
    for (ix = 0; ix < n->used; ix++)
    {
        mp_digit mu;
        mu = (mp_digit)(((W[ix] & 0xfffffff) * rho) & 0xfffffff);
        {
            int iy;
            mp_digit *tmpn;
            mp_word *_W;
            tmpn = n->dp;
            _W = W + ix;
            for (iy = 0; iy < n->used; iy++)
                *_W++ += ((mp_word)mu) * ((mp_word)*tmpn++);
        }
        W[ix + 1] += W[ix] >> ((mp_word)28);
    }
    {
        mp_digit *tmpx;
        mp_word *_W, *_W1;
        _W1 = W + ix;
        _W = W + ++ix;
        for (; ix <= n->used * 2 + 1; ix++)
            *_W++ += *_W1++ >> ((mp_word)28);
        tmpx = x->dp;
        _W = W + n->used;
        for (ix = 0; ix < n->used + 1; ix++)
            *tmpx++ = (mp_digit)(*_W++ & ((mp_word)0xfffffff));
        for (; ix < olduse; ix++)
            *tmpx++ = 0;
    }
    x->used = n->used + 1;
    clampInline10(x);
    if (FUN_574870(x, n) != -1)
        return FUN_5753e0(x, n, x);
    return 0;
}

void *keep_dw_m10_8 = (void *)&FUN_5754d0;

// ---------------------------------------------------------------- mp_karatsuba_sqr

void FUN_574760(mp_int *a);              // mp_clamp
int FUN_5793f0(mp_int *a, mp_int *b);    // mp_sqr
int FUN_5750e0(mp_int *a, mp_int *b, mp_int *c); // s_mp_add

int FUN_578960(mp_int *a, mp_int *b)
{
    mp_int x0, x1, t1, t2, x0x0, x1x1;
    int B, err;
    err = -2;
    B = a->used;
    B = B >> 1;
    if (FUN_574c10(&x0, B) != 0)
        goto ERR;
    if (FUN_574c10(&x1, a->used - B) != 0)
        goto X0;
    if (FUN_574c10(&t1, a->used * 2) != 0)
        goto X1;
    if (FUN_574c10(&t2, a->used * 2) != 0)
        goto T1;
    if (FUN_574c10(&x0x0, B * 2) != 0)
        goto T2;
    if (FUN_574c10(&x1x1, (a->used - B) * 2) != 0)
        goto X0X0;
    {
        int x;
        mp_digit *dst, *src;
        src = a->dp;
        dst = x0.dp;
        for (x = 0; x < B; x++)
            *dst++ = *src++;
        dst = x1.dp;
        for (x = B; x < a->used; x++)
            *dst++ = *src++;
    }
    x0.used = B;
    x1.used = a->used - B;
    FUN_574760(&x0);
    if (FUN_5793f0(&x0, &x0x0) != 0)
        goto X1X1;
    if (FUN_5793f0(&x1, &x1x1) != 0)
        goto X1X1;
    if (FUN_576a90(&x1, &x0, &t1) != 0)
        goto X1X1;
    if (FUN_5793f0(&t1, &t1) != 0)
        goto X1X1;
    if (FUN_5750e0(&x0x0, &x1x1, &t2) != 0)
        goto X1X1;
    if (FUN_576a90(&t2, &t1, &t1) != 0)
        goto X1X1;
    if (FUN_574c80(&t1, B) != 0)
        goto X1X1;
    if (FUN_574c80(&x1x1, B * 2) != 0)
        goto X1X1;
    if (FUN_575be0(&x0x0, &t1, &t1) != 0)
        goto X1X1;
    if (FUN_575be0(&t1, &x1x1, b) != 0)
        goto X1X1;
    err = 0;
X1X1:
    FUN_574790(&x1x1);
X0X0:
    FUN_574790(&x0x0);
T2:
    FUN_574790(&t2);
T1:
    FUN_574790(&t1);
X1:
    FUN_574790(&x1);
X0:
    FUN_574790(&x0);
ERR:
    return err;
}

void *keep_dw_m10_9 = (void *)&FUN_578960;

// ---------------------------------------------------------------- mp_karatsuba_mul

int FUN_578600(mp_int *a, mp_int *b, mp_int *c)
{
    mp_int x0, x1, y0, y1, t1, x0y0, x1y1;
    int B, err;
    err = -2;
    B = a->used < b->used ? a->used : b->used;
    B = B >> 1;
    if (FUN_574c10(&x0, B) != 0)
        goto ERR;
    if (FUN_574c10(&x1, a->used - B) != 0)
        goto X0;
    if (FUN_574c10(&y0, B) != 0)
        goto X1;
    if (FUN_574c10(&y1, b->used - B) != 0)
        goto Y0;
    if (FUN_574c10(&t1, B * 2) != 0)
        goto Y1;
    if (FUN_574c10(&x0y0, B * 2) != 0)
        goto T1;
    if (FUN_574c10(&x1y1, B * 2) != 0)
        goto X0Y0;
    x0.used = y0.used = B;
    x1.used = a->used - B;
    y1.used = b->used - B;
    {
        int x;
        mp_digit *tmpa, *tmpb, *tmpx, *tmpy;
        tmpa = a->dp;
        tmpb = b->dp;
        tmpx = x0.dp;
        tmpy = y0.dp;
        for (x = 0; x < B; x++)
        {
            *tmpx++ = *tmpa++;
            *tmpy++ = *tmpb++;
        }
        tmpx = x1.dp;
        for (x = B; x < a->used; x++)
            *tmpx++ = *tmpa++;
        tmpy = y1.dp;
        for (x = B; x < b->used; x++)
            *tmpy++ = *tmpb++;
    }
    clampInline10(&x0);
    clampInline10(&y0);
    if (FUN_578e20(&x0, &y0, &x0y0) != 0)
        goto X1Y1;
    if (FUN_578e20(&x1, &y1, &x1y1) != 0)
        goto X1Y1;
    if (FUN_576a90(&x1, &x0, &t1) != 0)
        goto X1Y1;
    if (FUN_576a90(&y1, &y0, &x0) != 0)
        goto X1Y1;
    if (FUN_578e20(&t1, &x0, &t1) != 0)
        goto X1Y1;
    if (FUN_575be0(&x0y0, &x1y1, &x0) != 0)
        goto X1Y1;
    if (FUN_576a90(&x0, &t1, &t1) != 0)
        goto X1Y1;
    if (FUN_574c80(&t1, B) != 0)
        goto X1Y1;
    if (FUN_574c80(&x1y1, B * 2) != 0)
        goto X1Y1;
    if (FUN_575be0(&x0y0, &t1, &t1) != 0)
        goto X1Y1;
    if (FUN_575be0(&t1, &x1y1, c) != 0)
        goto X1Y1;
    err = 0;
X1Y1:
    FUN_574790(&x1y1);
X0Y0:
    FUN_574790(&x0y0);
T1:
    FUN_574790(&t1);
Y1:
    FUN_574790(&y1);
Y0:
    FUN_574790(&y0);
X1:
    FUN_574790(&x1);
X0:
    FUN_574790(&x0);
ERR:
    return err;
}

void *keep_dw_m10_10 = (void *)&FUN_578600;

// ---------------------------------------------------------------- mp_div

int FUN_576240(mp_int *a, mp_int *b);        // mp_init_copy
int FUN_574930(mp_int *a);                   // mp_count_bits
int FUN_574e00(mp_int *a, mp_digit b, mp_int *c); // mp_mul_d

int FUN_579880(mp_int *a, mp_int *b, mp_int *c, mp_int *d)
{
    mp_int q, x, y, t1, t2;
    int res, n, t, i, norm, neg;
    if (b->used == 0)
        return -3;
    if (FUN_574870(a, b) == -1)
    {
        if (d != 0)
            res = FUN_575dc0(a, d);
        else
            res = 0;
        if (c != 0)
            FUN_575070(c);
        return res;
    }
    if ((res = FUN_574c10(&q, a->used + 2)) != 0)
        return res;
    q.used = a->used + 2;
    if ((res = FUN_574b00(&t1)) != 0)
        goto LBL_Q;
    if ((res = FUN_574b00(&t2)) != 0)
        goto LBL_T1;
    if ((res = FUN_576240(&x, a)) != 0)
        goto LBL_T2;
    if ((res = FUN_576240(&y, b)) != 0)
        goto LBL_X;
    neg = (a->sign == b->sign) ? 0 : 1;
    x.sign = y.sign = 0;
    norm = FUN_574930(&y) % 28;
    if (norm < (int)(28 - 1))
    {
        norm = (28 - 1) - norm;
        if ((res = FUN_576320(&x, norm, &x)) != 0)
            goto LBL_Y;
        if ((res = FUN_576320(&y, norm, &y)) != 0)
            goto LBL_Y;
    }
    else
    {
        norm = 0;
    }
    n = x.used - 1;
    t = y.used - 1;
    if ((res = FUN_574c80(&y, n - t)) != 0)
        goto LBL_Y;
    while (FUN_575d80(&x, &y) != -1)
    {
        ++(q.dp[n - t]);
        if ((res = FUN_576a90(&x, &y, &x)) != 0)
            goto LBL_Y;
    }
    FUN_5768e0(&y, n - t);
    for (i = n; i >= (t + 1); i--)
    {
        if (i > x.used)
            continue;
        if (x.dp[i] == y.dp[t])
        {
            q.dp[i - t - 1] = ((((mp_digit)1) << 28) - 1);
        }
        else
        {
            mp_word tmp;
            tmp = ((mp_word)x.dp[i]) << ((mp_word)28);
            tmp |= ((mp_word)x.dp[i - 1]);
            tmp /= ((mp_word)y.dp[t]);
            if (tmp > (mp_word)0xfffffff)
                tmp = 0xfffffff;
            q.dp[i - t - 1] = (mp_digit)(tmp & (mp_word)(0xfffffff));
        }
        q.dp[i - t - 1] = (q.dp[i - t - 1] + 1) & 0xfffffff;
        do
        {
            q.dp[i - t - 1] = (q.dp[i - t - 1] - 1) & 0xfffffff;
            FUN_575070(&t1);
            t1.dp[0] = (t - 1 < 0) ? 0 : y.dp[t - 1];
            t1.dp[1] = y.dp[t];
            t1.used = 2;
            if ((res = FUN_574e00(&t1, q.dp[i - t - 1], &t1)) != 0)
                goto LBL_Y;
            t2.dp[0] = (i - 2 < 0) ? 0 : x.dp[i - 2];
            t2.dp[1] = (i - 1 < 0) ? 0 : x.dp[i - 1];
            t2.dp[2] = x.dp[i];
            t2.used = 3;
        } while (FUN_574870(&t1, &t2) == 1);
        if ((res = FUN_574e00(&y, q.dp[i - t - 1], &t1)) != 0)
            goto LBL_Y;
        if ((res = FUN_574c80(&t1, i - t - 1)) != 0)
            goto LBL_Y;
        if ((res = FUN_576a90(&x, &t1, &x)) != 0)
            goto LBL_Y;
        if (x.sign == 1)
        {
            if ((res = FUN_575dc0(&y, &t1)) != 0)
                goto LBL_Y;
            if ((res = FUN_574c80(&t1, i - t - 1)) != 0)
                goto LBL_Y;
            if ((res = FUN_575be0(&x, &t1, &x)) != 0)
                goto LBL_Y;
            q.dp[i - t - 1] = (q.dp[i - t - 1] - 1UL) & 0xfffffff;
        }
    }
    x.sign = x.used == 0 ? 0 : a->sign;
    if (c != 0)
    {
        FUN_574760(&q);
        FUN_5749f0(&q, c);
        c->sign = neg;
    }
    if (d != 0)
    {
        FUN_578050(&x, norm, &x, 0);
        FUN_5749f0(&x, d);
    }
    res = 0;
LBL_Y:
    FUN_574790(&y);
LBL_X:
    FUN_574790(&x);
LBL_T2:
    FUN_574790(&t2);
LBL_T1:
    FUN_574790(&t1);
LBL_Q:
    FUN_574790(&q);
    return res;
}

void *keep_dw_m10_11 = (void *)&FUN_579880;
