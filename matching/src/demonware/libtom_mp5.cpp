// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of 80-190 bytes linked into the DemonWare library, named by
// address (trial division, dh_get_size, mp_fwrite, mp_div_2, SHA-1 self test, mp_init_multi,
// mp_expt_d) plus one DemonWare deserialiser. Small callees the original link inlined are written
// out in place.
#include "matching.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574b00(mp_int *a);                         // mp_init
void FUN_574790(mp_int *a);                        // mp_clear
int FUN_574a80(mp_int *a, int size);               // mp_grow
int FUN_575dc0(mp_int *a, mp_int *b);              // mp_copy
void FUN_576950(mp_int *a, mp_digit b);            // mp_set
int FUN_5781c0(mp_int *a, mp_digit b, mp_int *c, mp_digit *d); // mp_div_d
int FUN_578f50(mp_int *a, int radix, int *size);   // mp_radix_size
int FUN_579670(mp_int *a, char *str, int radix);   // mp_toradix
int FUN_578e20(mp_int *a, mp_int *b, mp_int *c);   // mp_mul
int FUN_5793f0(mp_int *a, mp_int *b);              // mp_sqr

// ---------------------------------------------------------------- mp_prime_is_divisible

extern const mp_digit g_616580[256];

int FUN_578ef0(mp_int *a, int *result)
{
    int err, ix;
    mp_digit res;
    *result = 0;
    for (ix = 0; ix < 256; ix++)
    {
        mp_digit b = g_616580[ix];
        if ((err = FUN_5781c0(a, b, 0, &res)) != 0)
            return err;
        if (res == 0)
        {
            *result = 1;
            return 0;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- dh_get_size

struct dh_set_570e40
{
    int size;
    const char *name;
    const char *base;
    const char *prime;
};

extern const dh_set_570e40 g_60d668[];

struct dh_key_570e40
{
    int idx;
};

extern const char s_dhGetSizeExpr[] = "key != NULL";
extern const char s_dhGetSizeFile[] = "src/pk/dh/dh.c";

int FUN_570e40(dh_key_570e40 *key)
{
    if (key == 0)
        FUN_536d60(s_dhGetSizeExpr, s_dhGetSizeFile, 0xf8);
    int n = key->idx;
    int x = 0;
    do
    {
        x++;
    } while (g_60d668[x].size != 0);
    if (n >= 0 && n < x)
        return g_60d668[n].size;
    return 0x7fffffff;
}

// ---------------------------------------------------------------- mp_fwrite

int FUN_57a180(mp_int *a, int radix, FILE *stream)
{
    char *buf;
    int err, len, x;
    if ((err = FUN_578f50(a, radix, &len)) != 0)
        return err;
    int n = len;
    buf = (char *)malloc(n);
    if (buf == 0)
        return -2;
    if ((err = FUN_579670(a, buf, radix)) != 0)
    {
        free(buf);
        return err;
    }
    for (x = 0; x < n; x++)
    {
        if (fputc(buf[x], stream) == EOF)
        {
            free(buf);
            return -3;
        }
    }
    free(buf);
    return 0;
}

// ---------------------------------------------------------------- mp_div_2

int FUN_575e30(mp_int *a, mp_int *b)
{
    int x, res, oldused;
    if (b->alloc < a->used)
    {
        if ((res = FUN_574a80(b, a->used)) != 0)
            return res;
    }
    oldused = b->used;
    b->used = a->used;
    {
        mp_digit r, rr, *tmpa, *tmpb;
        tmpa = a->dp + b->used - 1;
        tmpb = b->dp + b->used - 1;
        r = 0;
        for (x = b->used - 1; x >= 0; x--)
        {
            rr = *tmpa & 1;
            *tmpb-- = (*tmpa-- >> 1) | (r << (28 - 1));
            r = rr;
        }
        tmpb = b->dp + b->used;
        for (x = b->used; x < oldused; x++)
            *tmpb++ = 0;
    }
    b->sign = a->sign;
    while (b->used > 0 && b->dp[b->used - 1] == 0)
        --(b->used);
    if (b->used == 0)
        b->sign = 0;
    return 0;
}

// ---------------------------------------------------------------- sha1_test

struct sha1_state_574640
{
    unsigned long length_lo;
    unsigned long length_hi;
    unsigned long state[5];
    unsigned long curlen;
    unsigned char buf[64];
    unsigned char pad[0x110 - 0x60];
};

int FUN_5743a0(sha1_state_574640 *md, const unsigned char *in, unsigned long inlen); // sha1_process
int FUN_5744c0(sha1_state_574640 *md, unsigned char *out);                          // sha1_done

struct sha1_test_574640
{
    const char *msg;
    unsigned char hash[20];
};

extern const sha1_test_574640 g_6163ac[2];

int FUN_574640(void)
{
    int i;
    unsigned char tmp[20];
    sha1_state_574640 md;
    for (i = 0; i < 2; i++)
    {
        md.state[0] = 0x67452301UL;
        md.state[1] = 0xefcdab89UL;
        md.state[2] = 0x98badcfeUL;
        md.state[3] = 0x10325476UL;
        md.state[4] = 0xc3d2e1f0UL;
        md.curlen = 0;
        md.length_lo = 0;
        md.length_hi = 0;
        FUN_5743a0(&md, (const unsigned char *)g_6163ac[i].msg, (unsigned long)strlen(g_6163ac[i].msg));
        FUN_5744c0(&md, tmp);
        if (memcmp(tmp, g_6163ac[i].hash, 20) != 0)
            return 5;
    }
    return 0;
}

// ---------------------------------------------------------------- mp_init_multi

inline int initInline(mp_int *a)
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

inline void clearInline(mp_int *a)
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

int FUN_574b50(mp_int *mp, ...)
{
    int res = 0;
    int n = 0;
    mp_int *cur_arg = mp;
    va_list args;
    va_start(args, mp);
    while (cur_arg != 0)
    {
        if (initInline(cur_arg) != 0)
        {
            va_list clean_args;
            cur_arg = mp;
            va_start(clean_args, mp);
            while (n--)
            {
                clearInline(cur_arg);
                cur_arg = va_arg(clean_args, mp_int *);
            }
            va_end(clean_args);
            res = -2;
            break;
        }
        n++;
        cur_arg = va_arg(args, mp_int *);
    }
    va_end(args);
    return res;
}

// ---------------------------------------------------------------- mp_expt_d

int FUN_579d70(mp_int *a, mp_digit b, mp_int *c)
{
    int res, x;
    mp_int g;
    if ((res = FUN_574b00(&g)) != 0)
        return res;
    if ((res = FUN_575dc0(a, &g)) != 0)
        return res;
    FUN_576950(c, 1);
    for (x = 0; x < 28; x++)
    {
        if ((res = FUN_5793f0(c, c)) != 0)
        {
            FUN_574790(&g);
            return res;
        }
        if ((b & (((mp_digit)1) << (28 - 1))) != 0)
        {
            if ((res = FUN_578e20(c, &g, c)) != 0)
            {
                FUN_574790(&g);
                return res;
            }
        }
        b <<= 1;
    }
    FUN_574790(&g);
    return 0;
}

// ---------------------------------------------------------------- DemonWare four-field deserialiser

unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

template <class T>
inline bool removeBasic_570ba0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset, T &value)
{
    return FUN_525b30(buffer, size, offset, newOffset, &value, sizeof(T)) ? true : false;
}

struct bdFields_570ba0
{
    unsigned char m_0;
    char pad1[7];
    __int64 m_8;
    unsigned int m_10;
    unsigned int m_14;

    bool FUN_570ba0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

bool bdFields_570ba0::FUN_570ba0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (FUN_525b30(buffer, size, offset, newOffset, &m_0, 1) && FUN_525b30(buffer, size, newOffset, newOffset, &m_8, 8) &&
        FUN_525b30(buffer, size, newOffset, newOffset, &m_10, 4) && FUN_525b30(buffer, size, newOffset, newOffset, &m_14, 4))
        return true;
    newOffset = offset;
    return false;
}

void *keep_dw_m5_0 = (void *)&FUN_578ef0;
void *keep_dw_m5_1 = (void *)&FUN_570e40;
void *keep_dw_m5_2 = (void *)&FUN_57a180;
void *keep_dw_m5_3 = (void *)&FUN_575e30;
void *keep_dw_m5_4 = (void *)&FUN_574640;
void *keep_dw_m5_5 = (void *)&FUN_574b50;
void *keep_dw_m5_6 = (void *)&FUN_579d70;
bool (bdFields_570ba0::*keep_dw_m5_7)(const void *, const unsigned int, const unsigned int, unsigned int &) =
    &bdFields_570ba0::FUN_570ba0;

// ---------------------------------------------------------------- hmac_process

struct hmac_state
{
    unsigned char md[0x110];
    int hash;
};

struct hash_descriptor_573a90
{
    char pad0[0x58];
    int (*process)(void *md, const unsigned char *in, unsigned long inlen);
    char pad5c[0x64 - 0x5c];
};

extern hash_descriptor_573a90 g_85def8[32];

int FUN_536d30(int idx); // hash_is_valid

extern const char s_hmacProcessExpr1[] = "hmac != NULL";
extern const char s_hmacProcessFile1[] = "src/mac/hmac/hmac_process.c";
extern const char s_hmacProcessExpr2[] = "in != NULL";
extern const char s_hmacProcessFile2[] = "src/mac/hmac/hmac_process.c";

int hmac_process(hmac_state *hmac, const unsigned char *in, unsigned long inlen)
{
    int err;
    if (hmac == 0)
        FUN_536d60(s_hmacProcessExpr1, s_hmacProcessFile1, 0x25);
    if (in == 0)
        FUN_536d60(s_hmacProcessExpr2, s_hmacProcessFile2, 0x26);
    if ((err = FUN_536d30(hmac->hash)) != 0)
        return err;
    return g_85def8[hmac->hash].process(hmac->md, in, inlen);
}

void *keep_dw_m5_8 = (void *)&hmac_process;

// ---------------------------------------------------------------- mp_init / mp_set / mp_cmp_mag / mp_2expt / mp_copy

inline void zeroInline(mp_int *a)
{
    int n;
    mp_digit *tmp;
    a->sign = 0;
    a->used = 0;
    tmp = a->dp;
    for (n = 0; n < a->alloc; n++)
        *tmp++ = 0;
}

int FUN_574b00(mp_int *a)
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

void FUN_576950(mp_int *a, mp_digit b)
{
    zeroInline(a);
    a->dp[0] = b & 0xfffffff;
    a->used = (a->dp[0] != 0) ? 1 : 0;
}

int FUN_574870(mp_int *a, mp_int *b)
{
    int n;
    mp_digit *tmpa, *tmpb;
    if (a->used > b->used)
        return 1;
    if (a->used < b->used)
        return -1;
    tmpa = a->dp + (a->used - 1);
    tmpb = b->dp + (a->used - 1);
    for (n = 0; n < a->used; ++n, --tmpa, --tmpb)
    {
        if (*tmpa > *tmpb)
            return 1;
        if (*tmpa < *tmpb)
            return -1;
    }
    return 0;
}

int FUN_575b70(mp_int *a, int b)
{
    int res;
    zeroInline(a);
    if ((res = FUN_574a80(a, b / 28 + 1)) != 0)
        return res;
    a->used = b / 28 + 1;
    a->dp[b / 28] = ((mp_digit)1) << (b % 28);
    return 0;
}

int FUN_575dc0(mp_int *a, mp_int *b)
{
    int res, n;
    if (a == b)
        return 0;
    if (b->alloc < a->used)
    {
        if ((res = FUN_574a80(b, a->used)) != 0)
            return res;
    }
    {
        mp_digit *tmpa, *tmpb;
        tmpa = a->dp;
        tmpb = b->dp;
        for (n = 0; n < a->used; n++)
            *tmpb++ = *tmpa++;
        for (; n < b->used; n++)
            *tmpb++ = 0;
    }
    b->used = a->used;
    b->sign = a->sign;
    return 0;
}

void *keep_dw_m5_9 = (void *)&FUN_574b00;
void *keep_dw_m5_10 = (void *)&FUN_576950;
void *keep_dw_m5_11 = (void *)&FUN_574870;
void *keep_dw_m5_12 = (void *)&FUN_575b70;
void *keep_dw_m5_13 = (void *)&FUN_575dc0;
