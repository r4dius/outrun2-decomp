// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 185-210 bytes linked into the DemonWare library, named by
// address (mp_mul, mp_fread, mp_rand, cbc_start).
#include "matching.h"
#include <stdio.h>
#include <stdlib.h>

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574a80(mp_int *a, int size);                         // mp_grow
int FUN_576c10(mp_int *a, mp_int *b, mp_int *c);             // mp_toom_mul
int FUN_578600(mp_int *a, mp_int *b, mp_int *c);             // mp_karatsuba_mul
int FUN_5756e0(mp_int *a, mp_int *b, mp_int *c, int digs);   // fast_s_mp_mul_digs
int FUN_577b90(mp_int *a, mp_int *b, mp_int *c, int digs);   // s_mp_mul_digs
int FUN_574e00(mp_int *a, mp_digit b, mp_int *c);            // mp_mul_d
int FUN_575c50(mp_int *a, mp_digit b, mp_int *c);            // mp_add_d

extern int g_7351e0; // TOOM_MUL_CUTOFF
extern int g_7351d8; // KARATSUBA_MUL_CUTOFF
extern const char *g_7351d4; // mp_s_rmap

inline void zeroInline7(mp_int *a)
{
    int n;
    mp_digit *tmp;
    a->sign = 0;
    a->used = 0;
    tmp = a->dp;
    for (n = 0; n < a->alloc; n++)
        *tmp++ = 0;
}

// ---------------------------------------------------------------- mp_mul

int FUN_578e20(mp_int *a, mp_int *b, mp_int *c)
{
    int res, neg;
    neg = (a->sign == b->sign) ? 0 : 1;
    if ((a->used < b->used ? a->used : b->used) >= g_7351e0)
        res = FUN_576c10(a, b, c);
    else if ((a->used < b->used ? a->used : b->used) >= g_7351d8)
        res = FUN_578600(a, b, c);
    else
    {
        int digs = a->used + b->used + 1;
        if ((digs < 512) && (a->used < b->used ? a->used : b->used) <= 256)
            res = FUN_5756e0(a, b, c, digs);
        else
            res = FUN_577b90(a, b, c, a->used + b->used + 1);
    }
    c->sign = (c->used > 0) ? neg : 0;
    return res;
}

// ---------------------------------------------------------------- mp_fread

int FUN_576170(mp_int *a, int radix, FILE *stream)
{
    int err, ch, neg, y;
    zeroInline7(a);
    ch = fgetc(stream);
    if (ch == '-')
    {
        neg = 1;
        ch = fgetc(stream);
    }
    else
        neg = 0;
    for (;;)
    {
        for (y = 0; y < radix; y++)
        {
            if (g_7351d4[y] == ch)
                break;
        }
        if (y == radix)
            break;
        if ((err = FUN_574e00(a, radix, a)) != 0)
            return err;
        if ((err = FUN_575c50(a, y, a)) != 0)
            return err;
        ch = fgetc(stream);
    }
    {
        int cmp;
        if (a->sign == 1)
            cmp = -1;
        else if (a->used > 1)
            cmp = 1;
        else if (a->dp[0] > 0)
            cmp = 1;
        else
            cmp = 0;
        if (cmp != 0)
            a->sign = neg;
    }
    return 0;
}

// ---------------------------------------------------------------- mp_rand

inline int lshdInline(mp_int *a, int b)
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

int FUN_576580(mp_int *a, int digits)
{
    int res;
    mp_digit d;
    zeroInline7(a);
    if (digits <= 0)
        return 0;
    do
    {
        d = ((mp_digit)abs(rand())) & 0xfffffff;
    } while (d == 0);
    if ((res = FUN_575c50(a, d, a)) != 0)
        return res;
    while (--digits > 0)
    {
        if ((res = lshdInline(a, 1)) != 0)
            return res;
        if ((res = FUN_575c50(a, ((mp_digit)abs(rand())), a)) != 0)
            return res;
    }
    return 0;
}

// ---------------------------------------------------------------- cbc_start

struct cipher_descriptor_572740
{
    const char *name;
    unsigned char ID;
    int min_key_length;
    int max_key_length;
    int block_length;
    int default_rounds;
    int (*setup)(const unsigned char *key, int keylen, int num_rounds, void *skey);
    char pad1c[0x4c - 0x1c];
};

extern cipher_descriptor_572740 g_85f0d0[32];

struct symmetric_CBC
{
    int cipher;
    int blocklen;
    unsigned char IV[128];
    unsigned char key[1];
};

int FUN_57f1f0(int idx); // cipher_is_valid

extern const char s_cbcStartExpr1[] = "IV != NULL";
extern const char s_cbcStartFile1[] = "src/modes/cbc/cbc_start.c";
extern const char s_cbcStartExpr2[] = "key != NULL";
extern const char s_cbcStartFile2[] = "src/modes/cbc/cbc_start.c";
extern const char s_cbcStartExpr3[] = "cbc != NULL";
extern const char s_cbcStartFile3[] = "src/modes/cbc/cbc_start.c";

int FUN_572740(int cipher, const unsigned char *IV, const unsigned char *key, int keylen, int num_rounds,
               symmetric_CBC *cbc)
{
    int x, err;
    if (IV == 0)
        FUN_536d60(s_cbcStartExpr1, s_cbcStartFile1, 0x2a);
    if (key == 0)
        FUN_536d60(s_cbcStartExpr2, s_cbcStartFile2, 0x2b);
    if (cbc == 0)
        FUN_536d60(s_cbcStartExpr3, s_cbcStartFile3, 0x2c);
    if ((err = FUN_57f1f0(cipher)) != 0)
        return err;
    if ((err = g_85f0d0[cipher].setup(key, keylen, num_rounds, cbc->key)) != 0)
        return err;
    cbc->blocklen = g_85f0d0[cipher].block_length;
    cbc->cipher = cipher;
    for (x = 0; x < cbc->blocklen; x++)
        cbc->IV[x] = IV[x];
    return 0;
}

void *keep_dw_m7_0 = (void *)&FUN_578e20;
void *keep_dw_m7_1 = (void *)&FUN_576170;
void *keep_dw_m7_2 = (void *)&FUN_576580;
void *keep_dw_m7_3 = (void *)&FUN_572740;

// ---------------------------------------------------------------- dh_free / mp_lcm

void FUN_5747e0(mp_int *mp, ...);                            // mp_clear_multi
int FUN_574b50(mp_int *mp, ...);                             // mp_init_multi
int FUN_578360(mp_int *a, mp_int *b, mp_int *c);             // mp_gcd
int FUN_574870(mp_int *a, mp_int *b);                        // mp_cmp_mag
int FUN_579880(mp_int *a, mp_int *b, mp_int *c, mp_int *d);  // mp_div

struct dh_key_571060
{
    int idx;
    int type;
    mp_int y;
    mp_int x;
};

extern const char s_dhFreeExpr[] = "key != NULL";
extern const char s_dhFreeFile[] = "src/pk/dh/dh.c";

void FUN_571060(dh_key_571060 *key)
{
    if (key == 0)
        FUN_536d60(s_dhFreeExpr, s_dhFreeFile, 0x154);
    FUN_5747e0(&key->y, &key->x, (mp_int *)0);
}

int FUN_57a230(mp_int *a, mp_int *b, mp_int *c)
{
    int res;
    mp_int t1, t2;
    if ((res = FUN_574b50(&t1, &t2, (mp_int *)0)) != 0)
        return res;
    if ((res = FUN_578360(a, b, &t1)) != 0)
        goto LBL_T;
    if (FUN_574870(a, b) == -1)
    {
        if ((res = FUN_579880(a, &t1, &t2, 0)) != 0)
            goto LBL_T;
        res = FUN_578e20(b, &t2, c);
    }
    else
    {
        if ((res = FUN_579880(b, &t1, &t2, 0)) != 0)
            goto LBL_T;
        res = FUN_578e20(a, &t2, c);
    }
    c->sign = 0;
LBL_T:
    FUN_5747e0(&t1, &t2, (mp_int *)0);
    return res;
}

void *keep_dw_m7_4 = (void *)&FUN_571060;
void *keep_dw_m7_5 = (void *)&FUN_57a230;
