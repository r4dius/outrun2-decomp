// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 215-230 bytes linked into the DemonWare library, named by
// address (mp_reduce_2k_l, mp_reduce_2k, yarrow_add_entropy, mp_read_radix, mp_mul_d).
#include "matching.h"
#include <ctype.h>

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

typedef unsigned long mp_digit;
typedef unsigned __int64 mp_word;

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
void FUN_575070(mp_int *a);                                 // mp_zero
int FUN_578050(mp_int *a, int b, mp_int *c, mp_int *d);     // mp_div_2d
int FUN_578e20(mp_int *a, mp_int *b, mp_int *c);            // mp_mul
int FUN_5750e0(mp_int *a, mp_int *b, mp_int *c);            // s_mp_add
int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c);            // s_mp_sub
int FUN_574870(mp_int *a, mp_int *b);                       // mp_cmp_mag
int FUN_574e00(mp_int *a, mp_digit b, mp_int *c);           // mp_mul_d
int FUN_575c50(mp_int *a, mp_digit b, mp_int *c);           // mp_add_d

extern const char *g_7351d4; // mp_s_rmap

inline int countBits8(mp_int *a)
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

// ---------------------------------------------------------------- mp_reduce_2k_l / mp_reduce_2k

int FUN_579310(mp_int *a, mp_int *n, mp_int *d)
{
    mp_int q;
    int p, res;
    if ((res = FUN_574b00(&q)) != 0)
        return res;
    p = countBits8(n);
top:
    if ((res = FUN_578050(a, p, &q, a)) != 0)
        goto ERR;
    if ((res = FUN_578e20(&q, d, &q)) != 0)
        goto ERR;
    if ((res = FUN_5750e0(a, &q, a)) != 0)
        goto ERR;
    if (FUN_574870(a, n) != -1)
    {
        FUN_5753e0(a, n, a);
        goto top;
    }
ERR:
    FUN_574790(&q);
    return res;
}

int FUN_579230(mp_int *a, mp_int *n, mp_digit d)
{
    mp_int q;
    int p, res;
    if ((res = FUN_574b00(&q)) != 0)
        return res;
    p = countBits8(n);
top:
    if ((res = FUN_578050(a, p, &q, a)) != 0)
        goto ERR;
    if (d != 1)
    {
        if ((res = FUN_574e00(&q, d, &q)) != 0)
            goto ERR;
    }
    if ((res = FUN_5750e0(a, &q, a)) != 0)
        goto ERR;
    if (FUN_574870(a, n) != -1)
    {
        FUN_5753e0(a, n, a);
        goto top;
    }
ERR:
    FUN_574790(&q);
    return res;
}

// ---------------------------------------------------------------- yarrow_add_entropy

struct hash_state_5721f0
{
    unsigned char data[0x110];
};

struct hash_descriptor_5721f0
{
    const char *name;
    unsigned char ID;
    unsigned long hashsize;
    char padc[0x54 - 0xc];
    int (*init)(hash_state_5721f0 *md);
    int (*process)(hash_state_5721f0 *md, const unsigned char *in, unsigned long inlen);
    int (*done)(hash_state_5721f0 *md, unsigned char *out);
    char pad60[4];
};

extern hash_descriptor_5721f0 g_85def8[32];

struct yarrow_prng_5721f0
{
    int cipher;
    int hash;
    unsigned char pool[0x80];
};

int FUN_536d30(int idx); // hash_is_valid

extern const char s_yarrowEntropyExpr1[] = "in != NULL";
extern const char s_yarrowEntropyFile1[] = "src/prngs/yarrow.c";
extern const char s_yarrowEntropyExpr2[] = "prng != NULL";
extern const char s_yarrowEntropyFile2[] = "src/prngs/yarrow.c";

int FUN_5721f0(const unsigned char *in, unsigned long inlen, yarrow_prng_5721f0 *prng)
{
    hash_state_5721f0 md;
    int err;
    if (in == 0)
        FUN_536d60(s_yarrowEntropyExpr1, s_yarrowEntropyFile1, 0x88);
    if (prng == 0)
        FUN_536d60(s_yarrowEntropyExpr2, s_yarrowEntropyFile2, 0x89);
    if ((err = FUN_536d30(prng->hash)) != 0)
        return err;
    if ((err = g_85def8[prng->hash].init(&md)) != 0)
        return err;
    if ((err = g_85def8[prng->hash].process(&md, prng->pool, g_85def8[prng->hash].hashsize)) != 0)
        return err;
    if ((err = g_85def8[prng->hash].process(&md, in, inlen)) != 0)
        return err;
    return g_85def8[prng->hash].done(&md, prng->pool);
}

// ---------------------------------------------------------------- mp_read_radix

int FUN_576650(mp_int *a, const char *str, int radix)
{
    int y, res, neg;
    char ch;
    if (radix < 2 || radix > 64)
        return -3;
    if (*str == '-')
    {
        ++str;
        neg = 1;
    }
    else
        neg = 0;
    FUN_575070(a);
    while (*str)
    {
        ch = (char)((radix < 36) ? toupper(*str) : *str);
        for (y = 0; y < 64; y++)
        {
            if (ch == g_7351d4[y])
                break;
        }
        if (y < radix)
        {
            if ((res = FUN_574e00(a, (mp_digit)radix, a)) != 0)
                return res;
            if ((res = FUN_575c50(a, (mp_digit)y, a)) != 0)
                return res;
        }
        else
            break;
        ++str;
    }
    if (a->used != 0)
        a->sign = neg;
    return 0;
}

// ---------------------------------------------------------------- mp_mul_d

int FUN_574e00(mp_int *a, mp_digit b, mp_int *c)
{
    mp_digit u, *tmpa, *tmpc;
    mp_word r;
    int ix, res, olduse;
    if (c->alloc < a->used + 1)
    {
        if ((res = FUN_574a80(c, a->used + 1)) != 0)
            return res;
    }
    olduse = c->used;
    c->sign = a->sign;
    tmpa = a->dp;
    tmpc = c->dp;
    u = 0;
    for (ix = 0; ix < a->used; ix++)
    {
        r = ((mp_word)u) + ((mp_word)*tmpa++) * ((mp_word)b);
        *tmpc++ = (mp_digit)(r & ((mp_word)0xfffffff));
        u = (mp_digit)(r >> ((mp_word)28));
    }
    *tmpc++ = u;
    ++ix;
    while (ix++ < olduse)
        *tmpc++ = 0;
    c->used = a->used + 1;
    while (c->used > 0 && c->dp[c->used - 1] == 0)
        --(c->used);
    if (c->used == 0)
        c->sign = 0;
    return 0;
}

void *keep_dw_m8_0 = (void *)&FUN_579310;
void *keep_dw_m8_1 = (void *)&FUN_579230;
void *keep_dw_m8_2 = (void *)&FUN_5721f0;
void *keep_dw_m8_3 = (void *)&FUN_576650;
void *keep_dw_m8_4 = (void *)&FUN_574e00;

// ---------------------------------------------------------------- s_mp_sub

int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c)
{
    int olduse, res, min, max;
    min = b->used;
    max = a->used;
    if (c->alloc < max)
    {
        if ((res = FUN_574a80(c, max)) != 0)
            return res;
    }
    olduse = c->used;
    c->used = max;
    {
        mp_digit u, *tmpa, *tmpb, *tmpc;
        int i;
        tmpa = a->dp;
        tmpb = b->dp;
        tmpc = c->dp;
        u = 0;
        for (i = 0; i < min; i++)
        {
            *tmpc = *tmpa++ - *tmpb++ - u;
            u = *tmpc >> ((mp_digit)(8 * sizeof(mp_digit) - 1));
            *tmpc++ &= 0xfffffff;
        }
        for (; i < max; i++)
        {
            *tmpc = *tmpa++ - u;
            u = *tmpc >> ((mp_digit)(8 * sizeof(mp_digit) - 1));
            *tmpc++ &= 0xfffffff;
        }
        for (i = c->used; i < olduse; i++)
            *tmpc++ = 0;
    }
    while (c->used > 0 && c->dp[c->used - 1] == 0)
        --(c->used);
    if (c->used == 0)
        c->sign = 0;
    return 0;
}

// ---------------------------------------------------------------- ctr_start

struct cipher_descriptor_57fda0
{
    const char *name;
    unsigned char ID;
    int min_key_length;
    int max_key_length;
    int block_length;
    int default_rounds;
    int (*setup)(const unsigned char *key, int keylen, int num_rounds, void *skey);
    int (*ecb_encrypt)(const unsigned char *pt, unsigned char *ct, void *skey);
    char pad20[0x4c - 0x20];
};

extern cipher_descriptor_57fda0 g_85f0d0[32];

struct symmetric_CTR
{
    int cipher;
    int blocklen;
    int padlen;
    int mode;
    unsigned char ctr[128];
    unsigned char pad[128];
    unsigned char key[1];
};

int FUN_57f1f0(int idx); // cipher_is_valid

extern const char s_ctrStartExpr1[] = "IV != NULL";
extern const char s_ctrStartFile1[] = "src/modes/ctr/ctr_start.c";
extern const char s_ctrStartExpr2[] = "key != NULL";
extern const char s_ctrStartFile2[] = "src/modes/ctr/ctr_start.c";
extern const char s_ctrStartExpr3[] = "ctr != NULL";
extern const char s_ctrStartFile3[] = "src/modes/ctr/ctr_start.c";

int FUN_57fda0(int cipher, const unsigned char *IV, const unsigned char *key, int keylen, int num_rounds, int ctr_mode,
               symmetric_CTR *ctr)
{
    int x, err;
    if (IV == 0)
        FUN_536d60(s_ctrStartExpr1, s_ctrStartFile1, 0x2f);
    if (key == 0)
        FUN_536d60(s_ctrStartExpr2, s_ctrStartFile2, 0x30);
    if (ctr == 0)
        FUN_536d60(s_ctrStartExpr3, s_ctrStartFile3, 0x31);
    if ((err = FUN_57f1f0(cipher)) != 0)
        return err;
    if ((err = g_85f0d0[cipher].setup(key, keylen, num_rounds, ctr->key)) != 0)
        return err;
    ctr->blocklen = g_85f0d0[cipher].block_length;
    ctr->mode = ctr_mode;
    ctr->cipher = cipher;
    ctr->padlen = 0;
    for (x = 0; x < ctr->blocklen; x++)
        ctr->ctr[x] = IV[x];
    g_85f0d0[ctr->cipher].ecb_encrypt(ctr->ctr, ctr->pad, ctr->key);
    return 0;
}

void *keep_dw_m8_5 = (void *)&FUN_5753e0;
void *keep_dw_m8_6 = (void *)&FUN_57fda0;
