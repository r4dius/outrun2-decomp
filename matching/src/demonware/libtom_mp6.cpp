// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 110-150 bytes linked into the DemonWare library, named by
// address (cipher registry, mp_read_unsigned_bin, mp_sqr, mp_mod, mp_set_int).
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

int FUN_574b00(mp_int *a);                                  // mp_init
void FUN_574790(mp_int *a);                                 // mp_clear
int FUN_574a80(mp_int *a, int size);                        // mp_grow
void FUN_574760(mp_int *a);                                 // mp_clamp
int FUN_576320(mp_int *a, int b, mp_int *c);                // mp_mul_2d
int FUN_577470(mp_int *a, mp_int *b);                       // mp_toom_sqr
int FUN_578960(mp_int *a, mp_int *b);                       // mp_karatsuba_sqr
int FUN_5759c0(mp_int *a, mp_int *b);                       // fast_s_mp_sqr
int FUN_575200(mp_int *a, mp_int *b);                       // s_mp_sqr
int FUN_579880(mp_int *a, mp_int *b, mp_int *c, mp_int *d); // mp_div
int FUN_575be0(mp_int *a, mp_int *b, mp_int *c);            // mp_add
void FUN_5749f0(mp_int *a, mp_int *b);                      // mp_exch

extern int g_7351e4; // TOOM_SQR_CUTOFF
extern int g_7351dc; // KARATSUBA_SQR_CUTOFF

inline void zeroInline6(mp_int *a)
{
    int n;
    mp_digit *tmp;
    a->sign = 0;
    a->used = 0;
    tmp = a->dp;
    for (n = 0; n < a->alloc; n++)
        *tmp++ = 0;
}

// ---------------------------------------------------------------- cipher registry

struct cipher_descriptor_5729f0
{
    const char *name;
    unsigned char ID;
    char pad5[0x4c - 5];
};

extern cipher_descriptor_5729f0 g_85f0d0[32];

extern const char s_registerCipherExpr[] = "cipher != NULL";
extern const char s_registerCipherFile[] = "src/misc/crypt/crypt_register_cipher.c";

int FUN_5729f0(const cipher_descriptor_5729f0 *cipher)
{
    int x;
    if (cipher == 0)
        FUN_536d60(s_registerCipherExpr, s_registerCipherFile, 0x22);
    for (x = 0; x < 32; x++)
    {
        if (g_85f0d0[x].name != 0 && g_85f0d0[x].ID == cipher->ID)
            return x;
    }
    for (x = 0; x < 32; x++)
    {
        if (g_85f0d0[x].name == 0)
        {
            memcpy(&g_85f0d0[x], cipher, sizeof(cipher_descriptor_5729f0));
            return x;
        }
    }
    return -1;
}

extern const char s_findCipherExpr[] = "name != NULL";
extern const char s_findCipherFile[] = "src/misc/crypt/crypt_find_cipher.c";

int FUN_572800(const char *name)
{
    int x;
    if (name == 0)
        FUN_536d60(s_findCipherExpr, s_findCipherFile, 0x21);
    for (x = 0; x < 32; x++)
    {
        if (g_85f0d0[x].name != 0 && !strcmp(g_85f0d0[x].name, name))
            return x;
    }
    return -1;
}

// ---------------------------------------------------------------- mp_read_unsigned_bin

int FUN_576730(mp_int *a, const unsigned char *b, int c)
{
    int res;
    if (a->alloc < 2)
    {
        if ((res = FUN_574a80(a, 2)) != 0)
            return res;
    }
    zeroInline6(a);
    while (c-- > 0)
    {
        if ((res = FUN_576320(a, 8, a)) != 0)
            return res;
        a->dp[0] |= *b++;
        a->used += 1;
    }
    FUN_574760(a);
    return 0;
}

// ---------------------------------------------------------------- mp_sqr

int FUN_5793f0(mp_int *a, mp_int *b)
{
    int res;
    if (a->used >= g_7351e4)
        res = FUN_577470(a, b);
    else if (a->used >= g_7351dc)
        res = FUN_578960(a, b);
    else if ((a->used * 2 + 1) < 512 && a->used < 128)
        res = FUN_5759c0(a, b);
    else
        res = FUN_575200(a, b);
    b->sign = 0;
    return res;
}

// ---------------------------------------------------------------- mp_mod

int FUN_57a2f0(mp_int *a, mp_int *b, mp_int *c)
{
    mp_int t;
    int res;
    if ((res = FUN_574b00(&t)) != 0)
        return res;
    if ((res = FUN_579880(a, b, 0, &t)) != 0)
    {
        FUN_574790(&t);
        return res;
    }
    if (t.sign != b->sign)
        res = FUN_575be0(b, &t, c);
    else
    {
        res = 0;
        FUN_5749f0(&t, c);
    }
    FUN_574790(&t);
    return res;
}

// ---------------------------------------------------------------- mp_set_int

int FUN_5769a0(mp_int *a, unsigned long b)
{
    int x, res;
    zeroInline6(a);
    for (x = 0; x < 8; x++)
    {
        if ((res = FUN_576320(a, 4, a)) != 0)
            return res;
        a->dp[0] |= (b >> 28) & 15;
        b <<= 4;
        a->used += 1;
    }
    while (a->used > 0 && a->dp[a->used - 1] == 0)
        --(a->used);
    if (a->used == 0)
        a->sign = 0;
    return 0;
}

void *keep_dw_m6_0 = (void *)&FUN_5729f0;
void *keep_dw_m6_1 = (void *)&FUN_572800;
void *keep_dw_m6_2 = (void *)&FUN_576730;
void *keep_dw_m6_3 = (void *)&FUN_5793f0;
void *keep_dw_m6_4 = (void *)&FUN_57a2f0;
void *keep_dw_m6_5 = (void *)&FUN_5769a0;
