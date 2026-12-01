// flags: /O2 /Ob1 /Gy
// LibTomCrypt 0.9x Diffie-Hellman and CBC decryption linked into the DemonWare library, named by
// address (dh_export, dh_shared_secret, dh_test, cbc_decrypt).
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

int FUN_574b50(mp_int *mp, ...);                                  // mp_init_multi
void FUN_5747e0(mp_int *mp, ...);                                 // mp_clear_multi
int FUN_575030(mp_int *a);                                        // mp_unsigned_bin_size
int FUN_579480(mp_int *a, unsigned char *b);                      // mp_to_unsigned_bin
int FUN_574700(int err);                                          // mpi_to_ltc_error
void FUN_57ce20(unsigned char *dst, int section, int subsection); // packet_store_header
int FUN_576650(mp_int *a, const char *str, int radix);            // mp_read_radix
int FUN_57c330(mp_int *G, mp_int *X, mp_int *P, mp_int *Y);       // mp_exptmod
int FUN_57cd80(mp_int *N, int *result);                           // is_prime
int FUN_576b00(mp_int *a, mp_digit b, mp_int *c);                 // mp_sub_d
int FUN_575e30(mp_int *a, mp_int *b);                             // mp_div_2
int FUN_574840(mp_int *a, mp_digit b);                            // mp_cmp_d

struct dh_set_5710a0
{
    int size;
    const char *name;
    const char *base;
    const char *prime;
};

extern const dh_set_5710a0 g_60d668[];

struct dh_key_5710a0
{
    int idx;
    int type;
    mp_int x;
    mp_int y;
};

// ---------------------------------------------------------------- dh_export

#define OUTPUT_BIGNUM(num, out, y, z)                                                                  \
    {                                                                                                  \
        if ((y + 4) > *outlen)                                                                         \
            return 6;                                                                                  \
        z = (unsigned long)FUN_575030(num);                                                            \
        *((unsigned long *)(out + y)) = z;                                                             \
        y += 4;                                                                                        \
        if ((y + z) > *outlen)                                                                         \
            return 6;                                                                                  \
        if ((err = FUN_579480(num, out + y)) != 0)                                                     \
            return FUN_574700(err);                                                                    \
        y += z;                                                                                        \
    }

extern const char s_dhExportExpr1[] = "out != NULL";
extern const char s_dhExportFile1[] = "src/pk/dh/dh.c";
extern const char s_dhExportExpr2[] = "outlen != NULL";
extern const char s_dhExportFile2[] = "src/pk/dh/dh.c";
extern const char s_dhExportExpr3[] = "key != NULL";
extern const char s_dhExportFile3[] = "src/pk/dh/dh.c";

int FUN_5710a0(unsigned char *out, unsigned long *outlen, int type, dh_key_5710a0 *key)
{
    unsigned long y, z;
    int err;
    if (out == 0)
        FUN_536d60(s_dhExportExpr1, s_dhExportFile1, 0x165);
    if (outlen == 0)
        FUN_536d60(s_dhExportExpr2, s_dhExportFile2, 0x166);
    if (key == 0)
        FUN_536d60(s_dhExportExpr3, s_dhExportFile3, 0x167);
    if (*outlen < (4 + 2))
        return 6;
    if (type == 0 && key->type != 0)
        return 0xf;
    y = 4;
    out[y++] = (unsigned char)type;
    out[y++] = (unsigned char)(g_60d668[key->idx].size / 8);
    OUTPUT_BIGNUM(&key->y, out, y, z);
    if (type == 0)
    {
        OUTPUT_BIGNUM(&key->x, out, y, z);
    }
    FUN_57ce20(out, 1, 0);
    *outlen = y;
    return 0;
}

// ---------------------------------------------------------------- dh_shared_secret

extern const char s_dhSharedExpr1[] = "private_key != NULL";
extern const char s_dhSharedFile1[] = "src/pk/dh/dh.c";
extern const char s_dhSharedExpr2[] = "public_key != NULL";
extern const char s_dhSharedFile2[] = "src/pk/dh/dh.c";
extern const char s_dhSharedExpr3[] = "out != NULL";
extern const char s_dhSharedFile3[] = "src/pk/dh/dh.c";
extern const char s_dhSharedExpr4[] = "outlen != NULL";
extern const char s_dhSharedFile4[] = "src/pk/dh/dh.c";

int FUN_5713c0(dh_key_5710a0 *private_key, dh_key_5710a0 *public_key, unsigned char *out, unsigned long *outlen)
{
    mp_int tmp, p;
    unsigned long x;
    int err;
    if (private_key == 0)
        FUN_536d60(s_dhSharedExpr1, s_dhSharedFile1, 0x1e4);
    if (public_key == 0)
        FUN_536d60(s_dhSharedExpr2, s_dhSharedFile2, 0x1e5);
    if (out == 0)
        FUN_536d60(s_dhSharedExpr3, s_dhSharedFile3, 0x1e6);
    if (outlen == 0)
        FUN_536d60(s_dhSharedExpr4, s_dhSharedFile4, 0x1e7);
    if (private_key->type != 0)
        return 0xf;
    if (private_key->idx != public_key->idx)
        return 0xe;
    if ((err = FUN_574b50(&tmp, &p, (mp_int *)0)) != 0)
        return FUN_574700(err);
    if ((err = FUN_576650(&p, g_60d668[private_key->idx].prime, 64)) != 0)
        goto error;
    if ((err = FUN_57c330(&public_key->y, &private_key->x, &p, &tmp)) != 0)
        goto error;
    x = (unsigned long)FUN_575030(&tmp);
    if (*outlen < x)
    {
        err = 6;
        goto done;
    }
    if ((err = FUN_579480(&tmp, out)) != 0)
        goto error;
    *outlen = x;
    err = 0;
    goto done;
error:
    err = FUN_574700(err);
done:
    FUN_5747e0(&p, &tmp, (mp_int *)0);
    return err;
}

// ---------------------------------------------------------------- dh_test

int FUN_570c60(void)
{
    mp_int p, g, tmp;
    int x, err, primality;
    if ((err = FUN_574b50(&p, &g, &tmp, (mp_int *)0)) != 0)
        goto error;
    x = 0;
    do
    {
        if ((err = FUN_576650(&g, g_60d668[x].base, 64)) != 0)
            goto error;
        if ((err = FUN_576650(&p, g_60d668[x].prime, 64)) != 0)
            goto error;
        if ((err = FUN_57cd80(&p, &primality)) != 0)
            goto done;
        if (primality == 0)
            goto fail;
        if ((err = FUN_576b00(&p, 1, &tmp)) != 0)
            goto error;
        if ((err = FUN_575e30(&tmp, &tmp)) != 0)
            goto error;
        if ((err = FUN_57cd80(&tmp, &primality)) != 0)
            goto done;
        if (primality == 0)
            goto fail;
        if ((err = FUN_57c330(&g, &tmp, &p, &tmp)) != 0)
            goto error;
        if (FUN_574840(&tmp, 1))
            goto fail;
    } while (g_60d668[++x].size != 0);
    err = 0;
    goto done;
error:
    err = FUN_574700(err);
    goto done;
fail:
    err = 5;
done:
    FUN_5747e0(&tmp, &g, &p, (mp_int *)0);
    return err;
}

// ---------------------------------------------------------------- cbc_decrypt

struct cipher_descriptor_572880
{
    const char *name;
    unsigned char ID;
    int min_key_length;
    int max_key_length;
    int block_length;
    int default_rounds;
    int (*setup)(const unsigned char *key, int keylen, int num_rounds, void *skey);
    void (*ecb_encrypt)(const unsigned char *pt, unsigned char *ct, void *skey);
    void (*ecb_decrypt)(const unsigned char *ct, unsigned char *pt, void *skey);
    char pad24[0x3c - 0x24];
    void (*accel_cbc_decrypt)(const unsigned char *ct, unsigned char *pt, unsigned long blocks, unsigned char *IV,
                              void *skey);
    char pad40[0x4c - 0x40];
};

extern cipher_descriptor_572880 g_85f0d0[32];

struct symmetric_CBC_572880
{
    int cipher;
    int blocklen;
    unsigned char IV[128];
    unsigned char key[1];
};

int FUN_57f1f0(int idx); // cipher_is_valid

extern const char s_cbcDecryptExpr1[] = "pt != NULL";
extern const char s_cbcDecryptFile1[] = "src/modes/cbc/cbc_decrypt.c";
extern const char s_cbcDecryptExpr2[] = "ct != NULL";
extern const char s_cbcDecryptFile2[] = "src/modes/cbc/cbc_decrypt.c";
extern const char s_cbcDecryptExpr3[] = "cbc != NULL";
extern const char s_cbcDecryptFile3[] = "src/modes/cbc/cbc_decrypt.c";

int FUN_572880(const unsigned char *ct, unsigned char *pt, unsigned long len, symmetric_CBC_572880 *cbc)
{
    int x, err;
    unsigned char tmp[16];
    unsigned long tmpy;
    if (pt == 0)
        FUN_536d60(s_cbcDecryptExpr1, s_cbcDecryptFile1, 0x2e);
    if (ct == 0)
        FUN_536d60(s_cbcDecryptExpr2, s_cbcDecryptFile2, 0x2f);
    if (cbc == 0)
        FUN_536d60(s_cbcDecryptExpr3, s_cbcDecryptFile3, 0x30);
    if ((err = FUN_57f1f0(cbc->cipher)) != 0)
        return err;
    if (cbc->blocklen < 0 || cbc->blocklen > (int)sizeof(cbc->IV))
        return 0x10;
    if (len % cbc->blocklen)
        return 0x10;
    if (len % sizeof(unsigned long))
        return 0x10;
    if (g_85f0d0[cbc->cipher].accel_cbc_decrypt != 0)
    {
        g_85f0d0[cbc->cipher].accel_cbc_decrypt(ct, pt, len / cbc->blocklen, cbc->IV, cbc->key);
    }
    else
    {
        while (len)
        {
            g_85f0d0[cbc->cipher].ecb_decrypt(ct, tmp, cbc->key);
            for (x = 0; x < cbc->blocklen; x += sizeof(unsigned long))
            {
                tmpy = *((unsigned long *)((unsigned char *)cbc->IV + x)) ^ *((unsigned long *)((unsigned char *)tmp + x));
                *((unsigned long *)((unsigned char *)cbc->IV + x)) = *((unsigned long *)((unsigned char *)ct + x));
                *((unsigned long *)((unsigned char *)pt + x)) = tmpy;
            }
            ct += cbc->blocklen;
            pt += cbc->blocklen;
            len -= cbc->blocklen;
        }
    }
    return 0;
}

void *keep_dw_m12_0 = (void *)&FUN_5710a0;
void *keep_dw_m12_1 = (void *)&FUN_5713c0;
void *keep_dw_m12_2 = (void *)&FUN_570c60;
void *keep_dw_m12_3 = (void *)&FUN_572880;

// ---------------------------------------------------------------- cbc_encrypt

struct cipher_descriptor_572600
{
    const char *name;
    unsigned char ID;
    int min_key_length;
    int max_key_length;
    int block_length;
    int default_rounds;
    int (*setup)(const unsigned char *key, int keylen, int num_rounds, void *skey);
    void (*ecb_encrypt)(const unsigned char *pt, unsigned char *ct, void *skey);
    void (*ecb_decrypt)(const unsigned char *ct, unsigned char *pt, void *skey);
    char pad24[0x38 - 0x24];
    void (*accel_cbc_encrypt)(const unsigned char *pt, unsigned char *ct, unsigned long blocks, unsigned char *IV,
                              void *skey);
    char pad3c[0x4c - 0x3c];
};

extern const char s_cbcEncryptExpr1[] = "pt != NULL";
extern const char s_cbcEncryptFile1[] = "src/modes/cbc/cbc_encrypt.c";
extern const char s_cbcEncryptExpr2[] = "ct != NULL";
extern const char s_cbcEncryptFile2[] = "src/modes/cbc/cbc_encrypt.c";
extern const char s_cbcEncryptExpr3[] = "cbc != NULL";
extern const char s_cbcEncryptFile3[] = "src/modes/cbc/cbc_encrypt.c";

int FUN_572600(const unsigned char *pt, unsigned char *ct, unsigned long len, symmetric_CBC_572880 *cbc)
{
    int x, err;
    cipher_descriptor_572600 *desc = (cipher_descriptor_572600 *)g_85f0d0;
    if (pt == 0)
        FUN_536d60(s_cbcEncryptExpr1, s_cbcEncryptFile1, 0x28);
    if (ct == 0)
        FUN_536d60(s_cbcEncryptExpr2, s_cbcEncryptFile2, 0x29);
    if (cbc == 0)
        FUN_536d60(s_cbcEncryptExpr3, s_cbcEncryptFile3, 0x2a);
    if ((err = FUN_57f1f0(cbc->cipher)) != 0)
        return err;
    if (cbc->blocklen < 0 || cbc->blocklen > (int)sizeof(cbc->IV))
        return 0x10;
    if (len % cbc->blocklen)
        return 0x10;
    if (len % sizeof(unsigned long))
        return 0x10;
    if (desc[cbc->cipher].accel_cbc_encrypt != 0)
    {
        desc[cbc->cipher].accel_cbc_encrypt(pt, ct, len / cbc->blocklen, cbc->IV, cbc->key);
    }
    else
    {
        while (len)
        {
            for (x = 0; x < cbc->blocklen; x += sizeof(unsigned long))
                *((unsigned long *)((unsigned char *)cbc->IV + x)) ^= *((unsigned long *)((unsigned char *)pt + x));
            desc[cbc->cipher].ecb_encrypt(cbc->IV, ct, cbc->key);
            for (x = 0; x < cbc->blocklen; x += sizeof(unsigned long))
                *((unsigned long *)((unsigned char *)cbc->IV + x)) = *((unsigned long *)((unsigned char *)ct + x));
            ct += cbc->blocklen;
            pt += cbc->blocklen;
            len -= cbc->blocklen;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- hmac_done

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct hash_state_573b00
{
    unsigned char data[0x110];
};

struct hash_descriptor_573b00
{
    const char *name;
    unsigned char ID;
    unsigned long hashsize;
    unsigned long blocksize;
    char pad10[0x54 - 0x10];
    int (*init)(hash_state_573b00 *md);
    int (*process)(hash_state_573b00 *md, const unsigned char *in, unsigned long inlen);
    int (*done)(hash_state_573b00 *md, unsigned char *out);
    char pad60[4];
};

extern hash_descriptor_573b00 g_85def8[32];

struct hmac_state
{
    hash_state_573b00 md;
    int hash;
    int pad114;
    hash_state_573b00 hashstate;
    unsigned char *key;
};

int FUN_536d30(int idx); // hash_is_valid

extern const char s_hmacDoneExpr1[] = "hmac != NULL";
extern const char s_hmacDoneFile1[] = "src/mac/hmac/hmac_done.c";
extern const char s_hmacDoneExpr2[] = "out != NULL";
extern const char s_hmacDoneFile2[] = "src/mac/hmac/hmac_done.c";

int hmac_done(hmac_state *hmac, unsigned char *hashOut, unsigned long *outlen)
{
    unsigned char *buf, *isha;
    unsigned long hashsize, i;
    int hash, err;
    if (hmac == 0)
        FUN_536d60(s_hmacDoneExpr1, s_hmacDoneFile1, 0x2a);
    if (hashOut == 0)
        FUN_536d60(s_hmacDoneExpr2, s_hmacDoneFile2, 0x2b);
    hash = hmac->hash;
    if ((err = FUN_536d30(hash)) != 0)
        return err;
    hashsize = g_85def8[hash].hashsize;
    buf = (unsigned char *)bdMemory::operator new(g_85def8[hash].blocksize);
    isha = (unsigned char *)bdMemory::operator new(hashsize);
    if (buf == 0 || isha == 0)
    {
        if (buf != 0)
            bdMemory::operator delete(buf);
        if (isha != 0)
            bdMemory::operator delete(isha);
        return 0xd;
    }
    if ((err = g_85def8[hash].done(&hmac->md, isha)) != 0)
        goto LBL_ERR;
    for (i = 0; i < g_85def8[hash].blocksize; i++)
        buf[i] = hmac->key[i] ^ 0x5c;
    if ((err = g_85def8[hash].init(&hmac->md)) != 0)
        goto LBL_ERR;
    if ((err = g_85def8[hash].process(&hmac->md, buf, g_85def8[hash].blocksize)) != 0)
        goto LBL_ERR;
    if ((err = g_85def8[hash].process(&hmac->md, isha, hashsize)) != 0)
        goto LBL_ERR;
    if ((err = g_85def8[hash].done(&hmac->md, buf)) != 0)
        goto LBL_ERR;
    for (i = 0; i < hashsize && i < *outlen; i++)
        hashOut[i] = buf[i];
    *outlen = i;
    err = 0;
LBL_ERR:
    bdMemory::operator delete(hmac->key);
    bdMemory::operator delete(isha);
    bdMemory::operator delete(buf);
    return err;
}

void *keep_dw_m12_4 = (void *)&FUN_572600;
void *keep_dw_m12_5 = (void *)&hmac_done;
