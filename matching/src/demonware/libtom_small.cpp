// flags: /O2 /Ob1 /Gy
// Small LibTomCrypt / LibTomMath helpers linked into the DemonWare library, named by address.
#include "matching.h"

// ---------------------------------------------------------------- LibTomCrypt

extern const char *const g_7348a0[24];

const char *error_to_string(int err)
{
    if (err < 0 || err >= 24)
        return "Invalid error code.";
    return g_7348a0[err];
}

void FUN_536d60(const char *v, const char *s, int d);
int FUN_580070(void *ctr);

struct prng_state_5723d0
{
    char pad0[0x88];
    char m_ctr[1];
};

int FUN_5723d0(prng_state_5723d0 *prng)
{
    if (prng == 0)
        FUN_536d60("prng != NULL", "src/prngs/yarrow.c", 0xe8);
    return FUN_580070(prng->m_ctr);
}

struct cipher_descriptor_57cdf0
{
    const char *name;
    int pad[9];
};

extern cipher_descriptor_57cdf0 g_85ebd0[32];

int FUN_57cdf0(int idx)
{
    if (idx < 0 || idx >= 32 || g_85ebd0[idx].name == 0)
        return 0xc;
    return 0;
}

struct hash_descriptor_57f1f0
{
    const char *name;
    int pad[18];
};

extern hash_descriptor_57f1f0 g_85f0d0[32];

int FUN_57f1f0(int idx)
{
    if (idx < 0 || idx >= 32 || g_85f0d0[idx].name == 0)
        return 0xa;
    return 0;
}

void *keep_dw_lt0 = (void *)&error_to_string;
void *keep_dw_lt1 = (void *)&FUN_5723d0;
void *keep_dw_lt2 = (void *)&FUN_57cdf0;
void *keep_dw_lt3 = (void *)&FUN_57f1f0;

// ---------------------------------------------------------------- LibTomMath

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

struct pair_574700
{
    int a;
    int b;
};

extern pair_574700 g_6163dc[3];

int FUN_574700(int x)
{
    int i;
    for (i = 0; i < 3; i++)
        if (x == g_6163dc[i].a)
            return g_6163dc[i].b;
    return 1;
}

struct pair_574730
{
    int code;
    const char *msg;
};

extern pair_574730 g_6163f8[3];
extern const char g_73517c[];

const char *FUN_574730(int code)
{
    int x;
    for (x = 0; x < 3; x++)
        if (g_6163f8[x].code == code)
            return g_6163f8[x].msg;
    return g_73517c;
}

void FUN_574760(mp_int *a)
{
    while (a->used > 0 && a->dp[a->used - 1] == 0)
        --(a->used);
    if (a->used == 0)
        a->sign = 0;
}

int FUN_574840(mp_int *a, mp_digit b)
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

int FUN_574930(mp_int *a)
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

void FUN_5749d0(mp_int *a, mp_digit *d)
{
    *d = (mp_digit)((1UL << 28) - a->dp[0]);
}

void FUN_5750b0(unsigned char *s, int len)
{
    int ix, iy;
    unsigned char t;
    ix = 0;
    iy = len - 1;
    while (ix < iy)
    {
        t = s[ix];
        s[ix] = s[iy];
        s[iy] = t;
        ++ix;
        --iy;
    }
}

int FUN_574b00(mp_int *a);
int FUN_575dc0(mp_int *a, mp_int *b);
void FUN_576950(mp_int *a, mp_digit b);
int FUN_5769a0(mp_int *a, unsigned long b);
int FUN_5781c0(mp_int *a, int b, int c, mp_int *d);
int FUN_575b70(mp_int *a, int size);
int FUN_579880(mp_int *a, mp_int *b, mp_int *c, int d);
int FUN_579480(mp_int *a, unsigned char *b);

int FUN_576240(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_574b00(a)) != 0)
        return res;
    return FUN_575dc0(b, a);
}

int FUN_577f00(mp_int *a, mp_int *b)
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

int FUN_5785a0(mp_int *a, mp_digit b)
{
    int err;
    if ((err = FUN_574b00(a)) != 0)
        return err;
    FUN_576950(a, b);
    return 0;
}

int FUN_5785d0(mp_int *a, unsigned long b)
{
    int err;
    if ((err = FUN_574b00(a)) != 0)
        return err;
    return FUN_5769a0(a, b);
}

int FUN_578bc0(mp_int *a, int b, mp_int *c)
{
    return FUN_5781c0(a, b, 0, c);
}

int FUN_57a620(mp_int *a, mp_int *b)
{
    int res;
    if ((res = FUN_575b70(a, b->used * 0x38)) != 0)
        return res;
    return FUN_579880(a, b, a, 0);
}

int FUN_57a8b0(mp_int *a, unsigned char *b)
{
    int res;
    if ((res = FUN_579480(a, b + 1)) != 0)
        return res;
    b[0] = (unsigned char)((a->sign == 0) ? 0 : 1);
    return 0;
}

void *keep_dw_lm0 = (void *)&FUN_574700;
void *keep_dw_lm1 = (void *)&FUN_574730;
void *keep_dw_lm2 = (void *)&FUN_574760;
void *keep_dw_lm3 = (void *)&FUN_574840;
void *keep_dw_lm4 = (void *)&FUN_574930;
void *keep_dw_lm5 = (void *)&FUN_5749d0;
void *keep_dw_lm6 = (void *)&FUN_5750b0;
void *keep_dw_lm7 = (void *)&FUN_576240;
void *keep_dw_lm8 = (void *)&FUN_577f00;
void *keep_dw_lm9 = (void *)&FUN_5785a0;
void *keep_dw_lm10 = (void *)&FUN_5785d0;
void *keep_dw_lm11 = (void *)&FUN_578bc0;
void *keep_dw_lm12 = (void *)&FUN_57a620;
void *keep_dw_lm13 = (void *)&FUN_57a8b0;
