// flags: /O2 /Ob1 /Gy
// LibTomMath modular helpers, SHA-2 init and yarrow import linked into the DemonWare library,
// named by address.
#include "matching.h"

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
int FUN_57a2f0(mp_int *a, mp_int *b, mp_int *c);   // mp_mod
int FUN_578e20(mp_int *a, mp_int *b, mp_int *c);   // mp_mul
int FUN_576a90(mp_int *a, mp_int *b, mp_int *c);   // mp_sub
int FUN_575be0(mp_int *a, mp_int *b, mp_int *c);   // mp_add

int FUN_57a380(mp_int *a, mp_int *b, mp_int *c, mp_int *d)
{
    int res;
    mp_int t;
    if ((res = FUN_574b00(&t)) != 0)
        return res;
    if ((res = FUN_578e20(a, b, &t)) != 0)
    {
        FUN_574790(&t);
        return res;
    }
    res = FUN_57a2f0(&t, c, d);
    FUN_574790(&t);
    return res;
}

int FUN_57a840(mp_int *a, mp_int *b, mp_int *c, mp_int *d)
{
    int res;
    mp_int t;
    if ((res = FUN_574b00(&t)) != 0)
        return res;
    if ((res = FUN_576a90(a, b, &t)) != 0)
    {
        FUN_574790(&t);
        return res;
    }
    res = FUN_57a2f0(&t, c, d);
    FUN_574790(&t);
    return res;
}

int FUN_57b390(mp_int *a, mp_int *b, mp_int *c, mp_int *d)
{
    int res;
    mp_int t;
    if ((res = FUN_574b00(&t)) != 0)
        return res;
    if ((res = FUN_575be0(a, b, &t)) != 0)
    {
        FUN_574790(&t);
        return res;
    }
    res = FUN_57a2f0(&t, c, d);
    FUN_574790(&t);
    return res;
}

// ---------------------------------------------------------------- SHA-224 / SHA-256 init

struct sha256_state_57eca0
{
    unsigned __int64 length;
    unsigned long state[8];
    unsigned long curlen;
};

extern const char s_sha256InitExpr[] = "md != NULL";
extern const char s_sha224InitExpr[] = "md != NULL";
extern const char s_sha224InitFile[] = "z:\\or2plus\\net\\dw\\win32\\external\\libtomcrypt-1.04\\src\\hashes\\sha2\\sha224.c";

int FUN_57eca0(sha256_state_57eca0 *md)
{
    if (md == 0)
        FUN_536d60(s_sha256InitExpr, "src/hashes/sha2/sha256.c", 0xd6);
    md->curlen = 0;
    md->length = 0;
    md->state[0] = 0x6a09e667UL;
    md->state[1] = 0xbb67ae85UL;
    md->state[2] = 0x3c6ef372UL;
    md->state[3] = 0xa54ff53aUL;
    md->state[4] = 0x510e527fUL;
    md->state[5] = 0x9b05688cUL;
    md->state[6] = 0x1f83d9abUL;
    md->state[7] = 0x5be0cd19UL;
    return 0;
}

int FUN_57f080(sha256_state_57eca0 *md)
{
    if (md == 0)
        FUN_536d60(s_sha224InitExpr, s_sha224InitFile, 0x30);
    md->curlen = 0;
    md->length = 0;
    md->state[0] = 0xc1059ed8UL;
    md->state[1] = 0x367cd507UL;
    md->state[2] = 0x3070dd17UL;
    md->state[3] = 0xf70e5939UL;
    md->state[4] = 0xffc00b31UL;
    md->state[5] = 0x68581511UL;
    md->state[6] = 0x64f98fa7UL;
    md->state[7] = 0xbefa4fa4UL;
    return 0;
}

// ---------------------------------------------------------------- yarrow_import

struct prng_state_5724b0;

int FUN_572180(prng_state_5724b0 *prng);                                               // yarrow_start
int FUN_5721f0(const unsigned char *in, unsigned long inlen, prng_state_5724b0 *prng); // yarrow_add_entropy

extern const char s_yarrowImportExpr1[] = "in != NULL";
extern const char s_yarrowImportFile1[] = "src/prngs/yarrow.c";
extern const char s_yarrowImportExpr2[] = "prng != NULL";
extern const char s_yarrowImportFile2[] = "src/prngs/yarrow.c";

int FUN_5724b0(const unsigned char *in, unsigned long inlen, prng_state_5724b0 *prng)
{
    int err;
    if (in == 0)
        FUN_536d60(s_yarrowImportExpr1, s_yarrowImportFile1, 0x115);
    if (prng == 0)
        FUN_536d60(s_yarrowImportExpr2, s_yarrowImportFile2, 0x116);
    if (inlen != 64)
        return 16;
    if ((err = FUN_572180(prng)) != 0)
        return err;
    return FUN_5721f0(in, 64, prng);
}

void *keep_dw_mq0 = (void *)&FUN_57a380;
void *keep_dw_mq1 = (void *)&FUN_57a840;
void *keep_dw_mq2 = (void *)&FUN_57b390;
void *keep_dw_mq3 = (void *)&FUN_57eca0;
void *keep_dw_mq4 = (void *)&FUN_57f080;
void *keep_dw_mq5 = (void *)&FUN_5724b0;
