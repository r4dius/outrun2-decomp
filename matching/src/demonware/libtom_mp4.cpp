// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 130-170 bytes linked into the DemonWare library, named by
// address (register_prng, SHA-2 self tests, yarrow ready / export, Fermat test, mp_mul_2 ...).
// Small callees the original link inlined are written out in place.
#include "matching.h"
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

int FUN_574b00(mp_int *a);                                     // mp_init
void FUN_574790(mp_int *a);                                    // mp_clear
int FUN_574a80(mp_int *a, int size);                           // mp_grow
int FUN_575b70(mp_int *a, int b);                              // mp_2expt
int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c);               // s_mp_sub
int FUN_574870(mp_int *a, mp_int *b);                          // mp_cmp_mag
int FUN_575d80(mp_int *a, mp_int *b);                          // mp_cmp
int FUN_575dc0(mp_int *a, mp_int *b);                          // mp_copy
void FUN_575070(mp_int *a);                                    // mp_zero
void FUN_574760(mp_int *a);                                    // mp_clamp
void FUN_576950(mp_int *a, mp_digit b);                        // mp_set
int FUN_57c330(mp_int *g, mp_int *x, mp_int *p, mp_int *y);    // mp_exptmod

inline int countBits(mp_int *a)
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

int FUN_574d60(mp_int *a, mp_int *b)
{
    int x, res, oldused;
    if (b->alloc < a->used + 1)
    {
        if ((res = FUN_574a80(b, a->used + 1)) != 0)
            return res;
    }
    oldused = b->used;
    b->used = a->used;
    {
        mp_digit r, rr, *tmpa, *tmpb;
        tmpa = a->dp;
        tmpb = b->dp;
        r = 0;
        for (x = 0; x < a->used; x++)
        {
            rr = *tmpa >> ((mp_digit)(28 - 1));
            *tmpb++ = ((*tmpa++ << ((mp_digit)1)) | r) & 0xfffffff;
            r = rr;
        }
        if (r != 0)
        {
            *tmpb = 1;
            ++(b->used);
        }
        tmpb = b->dp + b->used;
        for (x = b->used; x < oldused; x++)
            *tmpb++ = 0;
    }
    b->sign = a->sign;
    return 0;
}

int FUN_5767c0(mp_int *a, mp_digit *d)
{
    int res, p;
    mp_int tmp;
    if ((res = FUN_574b00(&tmp)) != 0)
        return res;
    p = countBits(a);
    if ((res = FUN_575b70(&tmp, p)) != 0)
    {
        FUN_574790(&tmp);
        return res;
    }
    if ((res = FUN_5753e0(&tmp, a, &tmp)) != 0)
    {
        FUN_574790(&tmp);
        return res;
    }
    *d = tmp.dp[0];
    FUN_574790(&tmp);
    return 0;
}

int FUN_576270(mp_int *a, int b, mp_int *c)
{
    int x, res;
    if (b <= 0)
    {
        FUN_575070(c);
        return 0;
    }
    if (b >= (int)(a->used * 28))
    {
        res = FUN_575dc0(a, c);
        return res;
    }
    if ((res = FUN_575dc0(a, c)) != 0)
        return res;
    for (x = (b / 28) + ((b % 28) == 0 ? 0 : 1); x < c->used; x++)
        c->dp[x] = 0;
    c->dp[b / 28] &= (mp_digit)((((mp_digit)1) << (((mp_digit)b) % 28)) - ((mp_digit)1));
    FUN_574760(c);
    return 0;
}

int FUN_578be0(mp_int *a, mp_int *b)
{
    int x, bits, res;
    bits = countBits(b) % 28;
    if (b->used > 1)
    {
        if ((res = FUN_575b70(a, (b->used - 1) * 28 + bits - 1)) != 0)
            return res;
    }
    else
    {
        FUN_576950(a, 1);
        bits = 1;
    }
    for (x = bits - 1; x < 28; x++)
    {
        if ((res = FUN_574d60(a, a)) != 0)
            return res;
        if (FUN_574870(a, b) != -1)
        {
            if ((res = FUN_5753e0(a, b, a)) != 0)
                return res;
        }
    }
    return 0;
}

int FUN_57c490(mp_int *a, mp_int *b, int *result)
{
    mp_int t;
    int err;
    *result = 0;
    if (b->sign == 1)
        return -3;
    if (b->used <= 1 && b->dp[0] <= 1)
        return -3;
    if ((err = FUN_574b00(&t)) != 0)
        return err;
    if ((err = FUN_57c330(b, a, a, &t)) != 0)
        goto LBL_T;
    if (FUN_575d80(&t, b) == 0)
        *result = 1;
    err = 0;
LBL_T:
    FUN_574790(&t);
    return err;
}

// ---------------------------------------------------------------- LibTomCrypt register_prng

struct ltc_prng_descriptor_572570
{
    const char *name;
    int fields[9];
};

extern ltc_prng_descriptor_572570 g_85ebd0[32];

extern const char s_registerPrngExpr[] = "prng != NULL";

int FUN_572570(const ltc_prng_descriptor_572570 *prng)
{
    int x;
    if (prng == 0)
        FUN_536d60(s_registerPrngExpr, "src/misc/crypt/crypt_register_prng.c", 0x22);
    for (x = 0; x < 32; x++)
        if (memcmp(&g_85ebd0[x], prng, sizeof(ltc_prng_descriptor_572570)) == 0)
            return x;
    for (x = 0; x < 32; x++)
    {
        if (g_85ebd0[x].name == 0)
        {
            memcpy(&g_85ebd0[x], prng, sizeof(ltc_prng_descriptor_572570));
            return x;
        }
    }
    return -1;
}

// ---------------------------------------------------------------- SHA-256 / SHA-224 self tests

struct hash_state_57eff0
{
    unsigned char data[0x110];
};

int FUN_57eca0(hash_state_57eff0 *md);                                           // sha256_init
int FUN_57f080(hash_state_57eff0 *md);                                           // sha224_init
int FUN_57ed10(hash_state_57eff0 *md, const unsigned char *in, unsigned long n); // sha256_process
int FUN_57ee30(hash_state_57eff0 *md, unsigned char *out);                       // sha256_done

struct sha256_test_57eff0
{
    const char *msg;
    unsigned char hash[32];
};

struct sha224_test_57f150
{
    const char *msg;
    unsigned char hash[28];
};

extern const sha256_test_57eff0 g_6169e8[2];
extern const sha224_test_57f150 g_616a98[2];

int FUN_57eff0(void)
{
    int i;
    unsigned char tmp[32];
    hash_state_57eff0 md;
    for (i = 0; i < 2; i++)
    {
        FUN_57eca0(&md);
        FUN_57ed10(&md, (const unsigned char *)g_6169e8[i].msg, (unsigned long)strlen(g_6169e8[i].msg));
        FUN_57ee30(&md, tmp);
        if (memcmp(tmp, g_6169e8[i].hash, 32) != 0)
            return 5;
    }
    return 0;
}

int FUN_57f150(void)
{
    int i;
    unsigned char tmp[28];
    hash_state_57eff0 md;
    for (i = 0; i < 2; i++)
    {
        FUN_57f080(&md);
        FUN_57ed10(&md, (const unsigned char *)g_616a98[i].msg, (unsigned long)strlen(g_616a98[i].msg));
        {
            unsigned char buf[32];
            FUN_57ee30(&md, buf);
            memcpy(tmp, buf, 28);
        }
        if (memcmp(tmp, g_616a98[i].hash, 28) != 0)
            return 5;
    }
    return 0;
}

// ---------------------------------------------------------------- yarrow_ready / yarrow_export

struct yarrow_state_5722d0
{
    int cipher;
    int hash;
    unsigned char pool[0x80];
    char ctr[1];
};

struct hash_descriptor_5722d0
{
    const char *name;
    unsigned char ID;
    unsigned long hashsize;
    char pad[0x64 - 0xc];
};

struct cipher_descriptor_5722d0
{
    char pad0[0x2c];
    int (*keysize)(int *keysize);
    char pad30[0x4c - 0x30];
};

extern hash_descriptor_5722d0 g_85def8[32];
extern cipher_descriptor_5722d0 g_85f0d0[32];

int FUN_536d30(int idx); // hash_is_valid
int FUN_57f1f0(int idx); // cipher_is_valid
int FUN_57fda0(int cipher, const unsigned char *IV, const unsigned char *key, int keylen, int num_rounds, int ctr_mode,
               void *ctr); // ctr_start
unsigned long FUN_572360(unsigned char *out, unsigned long outlen, yarrow_state_5722d0 *prng); // yarrow_read

extern const char s_yarrowReadyExpr[] = "prng != NULL";
extern const char s_yarrowReadyFile[] = "src/prngs/yarrow.c";

int FUN_5722d0(yarrow_state_5722d0 *prng)
{
    int ks, err;
    if (prng == 0)
        FUN_536d60(s_yarrowReadyExpr, s_yarrowReadyFile, 0xb0);
    if ((err = FUN_536d30(prng->hash)) != 0)
        return err;
    if ((err = FUN_57f1f0(prng->cipher)) != 0)
        return err;
    ks = (int)g_85def8[prng->hash].hashsize;
    if ((err = g_85f0d0[prng->cipher].keysize(&ks)) != 0)
        return err;
    return FUN_57fda0(prng->cipher, prng->pool, prng->pool, ks, 0, 0, prng->ctr);
}

extern const char s_yarrowExportExpr1[] = "out != NULL";
extern const char s_yarrowExportFile1[] = "src/prngs/yarrow.c";
extern const char s_yarrowExportExpr2[] = "outlen != NULL";
extern const char s_yarrowExportFile2[] = "src/prngs/yarrow.c";
extern const char s_yarrowExportExpr3[] = "prng != NULL";
extern const char s_yarrowExportFile3[] = "src/prngs/yarrow.c";

int FUN_572410(unsigned char *out, unsigned long *outlen, yarrow_state_5722d0 *prng)
{
    if (out == 0)
        FUN_536d60(s_yarrowExportExpr1, s_yarrowExportFile1, 0xf9);
    if (outlen == 0)
        FUN_536d60(s_yarrowExportExpr2, s_yarrowExportFile2, 0xfa);
    if (prng == 0)
        FUN_536d60(s_yarrowExportExpr3, s_yarrowExportFile3, 0xfb);
    if (*outlen < 64)
        return 6;
    if (FUN_572360(out, 64, prng) != 64)
        return 9;
    *outlen = 64;
    return 0;
}

void *keep_dw_ms0 = (void *)&FUN_574d60;
void *keep_dw_ms1 = (void *)&FUN_5767c0;
void *keep_dw_ms2 = (void *)&FUN_576270;
void *keep_dw_ms3 = (void *)&FUN_578be0;
void *keep_dw_ms4 = (void *)&FUN_57c490;
void *keep_dw_ms5 = (void *)&FUN_572570;
void *keep_dw_ms6 = (void *)&FUN_57eff0;
void *keep_dw_ms7 = (void *)&FUN_57f150;
void *keep_dw_ms8 = (void *)&FUN_5722d0;
void *keep_dw_ms9 = (void *)&FUN_572410;
