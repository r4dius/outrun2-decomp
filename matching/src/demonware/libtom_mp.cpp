// flags: /O2 /Ob1 /Gy
// LibTomMath / LibTomCrypt functions of about 100 bytes linked into the DemonWare library, named by
// address (mp_add, mp_sub, mp_init_size, yarrow_start / yarrow_test, is_prime).
#include "matching.h"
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

int FUN_5750e0(mp_int *a, mp_int *b, mp_int *c); // s_mp_add
int FUN_5753e0(mp_int *a, mp_int *b, mp_int *c); // s_mp_sub
int FUN_574870(mp_int *a, mp_int *b);            // mp_cmp_mag
int FUN_574b00(mp_int *a);                       // mp_init
void FUN_574790(mp_int *a);                      // mp_clear
int FUN_5793f0(mp_int *a, mp_int *b);
int FUN_57a2f0(mp_int *a, int b, int c);

int FUN_575be0(mp_int *a, mp_int *b, mp_int *c)
{
    int sa, sb, res;
    sa = a->sign;
    sb = b->sign;
    if (sa == sb)
    {
        c->sign = sa;
        res = FUN_5750e0(a, b, c);
    }
    else
    {
        if (FUN_574870(a, b) == -1)
        {
            c->sign = sb;
            res = FUN_5753e0(b, a, c);
        }
        else
        {
            c->sign = sa;
            res = FUN_5753e0(a, b, c);
        }
    }
    return res;
}

int FUN_576a90(mp_int *a, mp_int *b, mp_int *c)
{
    int sa, sb, res;
    sa = a->sign;
    sb = b->sign;
    if (sa != sb)
    {
        c->sign = sa;
        res = FUN_5750e0(a, b, c);
    }
    else
    {
        if (FUN_574870(a, b) != -1)
        {
            c->sign = sa;
            res = FUN_5753e0(a, b, c);
        }
        else
        {
            c->sign = (sa == 0) ? 1 : 0;
            res = FUN_5753e0(b, a, c);
        }
    }
    return res;
}

int FUN_574c10(mp_int *a, int size)
{
    int x;
    size += (64 * 2) - (size % 64);
    a->dp = (mp_digit *)malloc(sizeof(mp_digit) * size);
    if (a->dp == 0)
        return -2;
    a->used = 0;
    a->alloc = size;
    a->sign = 0;
    for (x = 0; x < size; x++)
        a->dp[x] = 0;
    return 0;
}

int FUN_57a650(mp_int *a, int b, int c)
{
    mp_int t;
    int res;
    if ((res = FUN_574b00(&t)) != 0)
        return res;
    if ((res = FUN_5793f0(a, &t)) != 0)
    {
        FUN_574790(&t);
        return res;
    }
    res = FUN_57a2f0(&t, b, c);
    FUN_574790(&t);
    return res;
}

// ---------------------------------------------------------------- LibTomCrypt yarrow / is_prime

struct ltc_cipher_descriptor_572180;
struct ltc_hash_descriptor_572180;

extern const ltc_cipher_descriptor_572180 g_616ad8; // rijndael_desc
extern const ltc_hash_descriptor_572180 g_616980;   // sha256_desc

int FUN_5729f0(const ltc_cipher_descriptor_572180 *cipher); // register_cipher
int FUN_5361c0(const ltc_hash_descriptor_572180 *hash);     // register_hash
int FUN_57f1f0(int idx);                                    // cipher_is_valid
int FUN_536d30(int idx);                                    // hash_is_valid
void FUN_57cef0(void *out, unsigned long outlen);           // zeromem
int FUN_5723d0(void *prng);                                 // yarrow_done

struct yarrow_prng_572180
{
    int cipher;
    int hash;
    unsigned char pool[0x80];
    char rest[0x32e8 - 0x88];
};

extern const char s_yarrowStartExpr[] = "prng != NULL";
extern const char s_yarrowStartFile[] = "src/prngs/yarrow.c";

int FUN_572180(yarrow_prng_572180 *prng)
{
    int err;
    if (prng == 0)
        FUN_536d60(s_yarrowStartExpr, s_yarrowStartFile, 0x31);
    prng->cipher = FUN_5729f0(&g_616ad8);
    if ((err = FUN_57f1f0(prng->cipher)) != 0)
        return err;
    prng->hash = FUN_5361c0(&g_616980);
    if ((err = FUN_536d30(prng->hash)) != 0)
        return err;
    FUN_57cef0(prng->pool, sizeof(prng->pool));
    return 0;
}

struct cipher_test_572520
{
    char pad0[0x24];
    int (*test)(void);
    char pad28[0x4c - 0x28];
};

struct hash_test_572520
{
    char pad0[0x60];
    int (*test)(void);
};

extern cipher_test_572520 g_85f0d0[32];
extern hash_test_572520 g_85def8[32];

int FUN_572520(void)
{
    int err;
    yarrow_prng_572180 prng;
    if ((err = FUN_572180(&prng)) != 0)
        return err;
    if ((err = g_85f0d0[prng.cipher].test()) != 0)
        return err;
    if ((err = g_85def8[prng.hash].test()) != 0)
        return err;
    FUN_5723d0(&prng);
    return 0;
}

int FUN_574930(mp_int *a);                            // mp_count_bits
int FUN_574ef0(int size);                             // mp_prime_rabin_miller_trials
int FUN_57ca70(mp_int *a, int t, int *result);        // mp_prime_is_prime
int FUN_574700(int err);                              // mpi_to_ltc_error

extern const char s_isPrimeFile2[] = "src/misc/mpi/is_prime.c";

int FUN_57cd80(mp_int *N, int *result)
{
    int err;
    if (N == 0)
        FUN_536d60("N != NULL", "src/misc/mpi/is_prime.c", 0x1f);
    if (result == 0)
        FUN_536d60("result != NULL", s_isPrimeFile2, 0x20);
    if ((err = FUN_57ca70(N, FUN_574ef0(FUN_574930(N)), result)) != 0)
        return FUN_574700(err);
    return 0;
}

void *keep_dw_mp0 = (void *)&FUN_575be0;
void *keep_dw_mp1 = (void *)&FUN_576a90;
void *keep_dw_mp2 = (void *)&FUN_574c10;
void *keep_dw_mp3 = (void *)&FUN_57a650;
void *keep_dw_mp4 = (void *)&FUN_572180;
void *keep_dw_mp5 = (void *)&FUN_572520;
void *keep_dw_mp6 = (void *)&FUN_57cd80;
