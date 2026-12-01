// flags: /O2 /Ob1 /Gy
// DemonWare hash map iteration / removal helpers and LibTom functions of about 105 bytes, named
// by address.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

inline unsigned int bdHashBytes4(const unsigned char *p)
{
    return ((p[0] * 31 + p[1]) * 31 + p[2]) * 31 + p[3];
}

// ---------------------------------------------------------------- bdHashMap<K, V>::next

struct bdNode4_52ebc0
{
    int m_value;
    unsigned int m_key;
    bdNode4_52ebc0 *m_next;
};

struct bdMap4_52ebc0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode4_52ebc0 **m_buckets;

    void FUN_52ebc0(void *&iterator) const;
};

void bdMap4_52ebc0::FUN_52ebc0(void *&iterator) const
{
    bdNode4_52ebc0 *node = (bdNode4_52ebc0 *)iterator;
    if (node->m_next)
    {
        iterator = node->m_next;
        return;
    }
    for (unsigned int i = (bdHashBytes4((const unsigned char *)&node->m_key) & (m_capacity - 1)) + 1; i < m_capacity; ++i)
    {
        if (m_buckets[i])
        {
            iterator = m_buckets[i];
            return;
        }
    }
    iterator = 0;
}

struct bdNode48_569400
{
    int m_value[12];
    unsigned int m_key;
    bdNode48_569400 *m_next;
};

struct bdMap48_569400
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode48_569400 **m_buckets;

    void FUN_569400(void *&iterator) const;
};

void bdMap48_569400::FUN_569400(void *&iterator) const
{
    bdNode48_569400 *node = (bdNode48_569400 *)iterator;
    if (node->m_next)
    {
        iterator = node->m_next;
        return;
    }
    for (unsigned int i = (bdHashBytes4((const unsigned char *)&node->m_key) & (m_capacity - 1)) + 1; i < m_capacity; ++i)
    {
        if (m_buckets[i])
        {
            iterator = m_buckets[i];
            return;
        }
    }
    iterator = 0;
}

struct bdNode64_56da30
{
    int m_value[16];
    unsigned int m_key;
    bdNode64_56da30 *m_next;
};

struct bdMap64_56da30
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode64_56da30 **m_buckets;

    void FUN_56da30(void *&iterator) const;
};

void bdMap64_56da30::FUN_56da30(void *&iterator) const
{
    bdNode64_56da30 *node = (bdNode64_56da30 *)iterator;
    if (node->m_next)
    {
        iterator = node->m_next;
        return;
    }
    for (unsigned int i = (bdHashBytes4((const unsigned char *)&node->m_key) & (m_capacity - 1)) + 1; i < m_capacity; ++i)
    {
        if (m_buckets[i])
        {
            iterator = m_buckets[i];
            return;
        }
    }
    iterator = 0;
}

void (bdMap4_52ebc0::*keep_dw_s12_0)(void *&) const = &bdMap4_52ebc0::FUN_52ebc0;
void (bdMap48_569400::*keep_dw_s12_1)(void *&) const = &bdMap48_569400::FUN_569400;
void (bdMap64_56da30::*keep_dw_s12_2)(void *&) const = &bdMap64_56da30::FUN_56da30;

// ---------------------------------------------------------------- bdHashMap<K, V>::remove keyed by an object hash

struct bdKeyObj_55d910
{
    char pad0[0x20];
    unsigned int m_hash;
};

struct bdNode_55d910
{
    int m_value;
    bdKeyObj_55d910 *m_key;
    bdNode_55d910 *m_next;

    void FUN_55cab0();
};

struct bdMap_55d910
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode_55d910 **m_buckets;

    bool FUN_55d910(bdKeyObj_55d910 *const &key);
};

bool bdMap_55d910::FUN_55d910(bdKeyObj_55d910 *const &key)
{
    const unsigned int hash = key->m_hash;
    bdNode_55d910 **slot = &m_buckets[hash & (m_capacity - 1)];
    bdNode_55d910 *previous = 0;
    bdNode_55d910 *node = *slot;
    while (node)
    {
        if (hash == node->m_key->m_hash)
        {
            if (previous)
                previous->m_next = node->m_next;
            else
                *slot = node->m_next;
            node->FUN_55cab0();
            bdMemory::operator delete(node);
            m_size--;
            return true;
        }
        previous = node;
        node = node->m_next;
    }
    return false;
}

bool (bdMap_55d910::*keep_dw_s12_3)(bdKeyObj_55d910 *const &) = &bdMap_55d910::FUN_55d910;

// ---------------------------------------------------------------- LibTomCrypt yarrow_read, LibTomMath mp_rshd

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk
void FUN_57cef0(void *out, unsigned long outlen);     // zeromem
int FUN_57fe90(const unsigned char *pt, unsigned char *ct, unsigned long len, void *ctr); // ctr_encrypt

extern const char s_yarrowReadExpr1[] = "out != NULL";
extern const char s_yarrowReadFile1[] = "src/prngs/yarrow.c";
extern const char s_yarrowReadExpr2[] = "prng != NULL";
extern const char s_yarrowReadFile2[] = "src/prngs/yarrow.c";

struct yarrow_prng_572360
{
    char pad0[0x88];
    char ctr[1];
};

unsigned long FUN_572360(unsigned char *out, unsigned long outlen, yarrow_prng_572360 *prng)
{
    if (out == 0)
        FUN_536d60(s_yarrowReadExpr1, s_yarrowReadFile1, 0xd4);
    if (prng == 0)
        FUN_536d60(s_yarrowReadExpr2, s_yarrowReadFile2, 0xd5);
    FUN_57cef0(out, outlen);
    if (FUN_57fe90(out, out, outlen, prng->ctr) != 0)
        return 0;
    return outlen;
}

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

void FUN_575070(mp_int *a); // mp_zero

void FUN_5768e0(mp_int *a, int b)
{
    int x;
    if (b <= 0)
        return;
    if (a->used <= b)
    {
        FUN_575070(a);
        return;
    }
    {
        mp_digit *bottom, *top;
        bottom = a->dp;
        top = a->dp + b;
        for (x = 0; x < (a->used - b); x++)
            *bottom++ = *top++;
        for (; x < a->used; x++)
            *bottom++ = 0;
    }
    a->used -= b;
}

void *keep_dw_s12_4 = (void *)&FUN_572360;
void *keep_dw_s12_5 = (void *)&FUN_5768e0;
