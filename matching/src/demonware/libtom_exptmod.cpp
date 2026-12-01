// flags: /O2 /Ob1 /Gy
// LibTomMath sliding window modular exponentiation (s_mp_exptmod) linked into the DemonWare
// library. The original link inlined mp_init, mp_clear, mp_set and mp_count_bits into it.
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
int FUN_575b70(mp_int *a, int b);                           // mp_2expt
int FUN_579880(mp_int *a, mp_int *b, mp_int *c, mp_int *d); // mp_div
int FUN_576860(mp_int *a, mp_int *d);                       // mp_reduce_2k_setup_l
int FUN_57a2f0(mp_int *a, mp_int *b, mp_int *c);            // mp_mod
int FUN_575dc0(mp_int *a, mp_int *b);                       // mp_copy
int FUN_5793f0(mp_int *a, mp_int *b);                       // mp_sqr
int FUN_578e20(mp_int *a, mp_int *b, mp_int *c);            // mp_mul
int FUN_5790c0(mp_int *x, mp_int *m, mp_int *mu);           // mp_reduce
int FUN_579310(mp_int *a, mp_int *n, mp_int *d);            // mp_reduce_2k_l
void FUN_5749f0(mp_int *a, mp_int *b);                      // mp_exch

inline int countBitsE(mp_int *a)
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

inline int initE(mp_int *a)
{
    int i;
    a->dp = (mp_digit *)malloc(sizeof(mp_digit) * 64);
    if (a->dp == 0)
        return -2;
    for (i = 0; i < 64; i++)
        a->dp[i] = 0;
    a->used = 0;
    a->alloc = 64;
    a->sign = 0;
    return 0;
}

inline void clearE(mp_int *a)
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

inline void zeroE(mp_int *a)
{
    int n;
    mp_digit *tmp;
    a->sign = 0;
    a->used = 0;
    tmp = a->dp;
    for (n = 0; n < a->alloc; n++)
        *tmp++ = 0;
}

inline void setE(mp_int *a, mp_digit b)
{
    zeroE(a);
    a->dp[0] = b & 0xfffffff;
    a->used = (a->dp[0] != 0) ? 1 : 0;
}

inline int reduceSetupE(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_575b70(a, b->used * 2 * 28)) != 0)
        return res;
    return FUN_579880(a, b, a, 0);
}

int FUN_57a960(mp_int *G, mp_int *X, mp_int *P, mp_int *Y, int redmode)
{
    mp_int M[256], res, mu;
    mp_digit buf;
    int err, bitbuf, bitcpy, bitcnt, mode, digidx, x, y, winsize;
    int (*redux)(mp_int *, mp_int *, mp_int *);

    x = countBitsE(X);
    if (x <= 7)
        winsize = 2;
    else if (x <= 36)
        winsize = 3;
    else if (x <= 140)
        winsize = 4;
    else if (x <= 450)
        winsize = 5;
    else if (x <= 1303)
        winsize = 6;
    else if (x <= 3529)
        winsize = 7;
    else
        winsize = 8;

    if ((err = FUN_574b00(&M[1])) != 0)
        return err;
    for (x = 1 << (winsize - 1); x < (1 << winsize); x++)
    {
        if ((err = FUN_574b00(&M[x])) != 0)
        {
            for (y = 1 << (winsize - 1); y < x; y++)
                clearE(&M[y]);
            clearE(&M[1]);
            return err;
        }
    }

    if ((err = initE(&mu)) != 0)
        goto LBL_M;
    if (redmode == 0)
    {
        if ((err = reduceSetupE(&mu, P)) != 0)
            goto LBL_MU;
        redux = FUN_5790c0;
    }
    else
    {
        if ((err = FUN_576860(P, &mu)) != 0)
            goto LBL_MU;
        redux = FUN_579310;
    }

    if ((err = FUN_57a2f0(G, P, &M[1])) != 0)
        goto LBL_MU;
    if ((err = FUN_575dc0(&M[1], &M[1 << (winsize - 1)])) != 0)
        goto LBL_MU;
    for (x = 0; x < (winsize - 1); x++)
    {
        if ((err = FUN_5793f0(&M[1 << (winsize - 1)], &M[1 << (winsize - 1)])) != 0)
            goto LBL_MU;
        if ((err = redux(&M[1 << (winsize - 1)], P, &mu)) != 0)
            goto LBL_MU;
    }
    for (x = (1 << (winsize - 1)) + 1; x < (1 << winsize); x++)
    {
        if ((err = FUN_578e20(&M[x - 1], &M[1], &M[x])) != 0)
            goto LBL_MU;
        if ((err = redux(&M[x], P, &mu)) != 0)
            goto LBL_MU;
    }

    if ((err = initE(&res)) != 0)
        goto LBL_MU;
    setE(&res, 1);

    mode = 0;
    bitcnt = 1;
    buf = 0;
    digidx = X->used - 1;
    bitcpy = 0;
    bitbuf = 0;

    for (;;)
    {
        if (--bitcnt == 0)
        {
            if (digidx == -1)
                break;
            buf = X->dp[digidx--];
            bitcnt = (int)28;
        }
        y = (buf >> (mp_digit)(28 - 1)) & 1;
        buf <<= (mp_digit)1;
        if (mode == 0 && y == 0)
            continue;
        if (mode == 1 && y == 0)
        {
            if ((err = FUN_5793f0(&res, &res)) != 0)
                goto LBL_RES;
            if ((err = redux(&res, P, &mu)) != 0)
                goto LBL_RES;
            continue;
        }
        bitbuf |= (y << (winsize - ++bitcpy));
        mode = 2;
        if (bitcpy == winsize)
        {
            for (x = 0; x < winsize; x++)
            {
                if ((err = FUN_5793f0(&res, &res)) != 0)
                    goto LBL_RES;
                if ((err = redux(&res, P, &mu)) != 0)
                    goto LBL_RES;
            }
            if ((err = FUN_578e20(&res, &M[bitbuf], &res)) != 0)
                goto LBL_RES;
            if ((err = redux(&res, P, &mu)) != 0)
                goto LBL_RES;
            bitcpy = 0;
            bitbuf = 0;
            mode = 1;
        }
    }

    if (mode == 2 && bitcpy > 0)
    {
        for (x = 0; x < bitcpy; x++)
        {
            if ((err = FUN_5793f0(&res, &res)) != 0)
                goto LBL_RES;
            if ((err = redux(&res, P, &mu)) != 0)
                goto LBL_RES;
            bitbuf <<= 1;
            if ((bitbuf & (1 << winsize)) != 0)
            {
                if ((err = FUN_578e20(&res, &M[1], &res)) != 0)
                    goto LBL_RES;
                if ((err = redux(&res, P, &mu)) != 0)
                    goto LBL_RES;
            }
        }
    }

    FUN_5749f0(&res, Y);
    err = 0;
LBL_RES:
    clearE(&res);
LBL_MU:
    clearE(&mu);
LBL_M:
    clearE(&M[1]);
    for (x = 1 << (winsize - 1); x < (1 << winsize); x++)
        clearE(&M[x]);
    return err;
}

void *keep_dw_ex0 = (void *)&FUN_57a960;
