// flags: /O2 /Ob1 /Gy
// DemonWare helpers of about 90 bytes without a funcsig (list removal, reference array growth),
// plus LibTomCrypt sha1_init, named by address.
#include "matching.h"

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

// ---------------------------------------------------------------- bdLinkedList<T>::removeAt with an element destructor

struct bdElem_55f010
{
    int m_a;
    int m_b;

    void FUN_55e5d0();
    void FUN_432cf0();
};

struct bdNode_55f010
{
    bdElem_55f010 m_data;
    bdNode_55f010 *m_next;
    bdNode_55f010 *m_prev;
};

struct bdList_55f010
{
    bdNode_55f010 *m_head;
    bdNode_55f010 *m_tail;
    unsigned int m_size;

    void FUN_55f010(void *&pos);
    void FUN_567e90(void *&pos);
};

void bdList_55f010::FUN_55f010(void *&pos)
{
    bdNode_55f010 *node = (bdNode_55f010 *)pos;
    if (node)
    {
        pos = node->m_next;
        if (node == m_head)
            m_head = m_head->m_next;
        else
            node->m_prev->m_next = node->m_next;
        if (node == m_tail)
            m_tail = node->m_prev;
        else
            node->m_next->m_prev = node->m_prev;
        node->m_data.FUN_55e5d0();
        bdMemory::operator delete(node);
        m_size--;
    }
}

void bdList_55f010::FUN_567e90(void *&pos)
{
    bdNode_55f010 *node = (bdNode_55f010 *)pos;
    if (node)
    {
        pos = node->m_next;
        if (node == m_head)
            m_head = m_head->m_next;
        else
            node->m_prev->m_next = node->m_next;
        if (node == m_tail)
            m_tail = node->m_prev;
        else
            node->m_next->m_prev = node->m_prev;
        node->m_data.FUN_432cf0();
        bdMemory::operator delete(node);
        m_size--;
    }
}

void (bdList_55f010::*keep_dw_s8_0)(void *&) = &bdList_55f010::FUN_55f010;
void (bdList_55f010::*keep_dw_s8_1)(void *&) = &bdList_55f010::FUN_567e90;

// ---------------------------------------------------------------- bdArray<bdReference<T>>::increaseCapacity

struct bdRefObj_52a130;

struct bdRefArray_52a130
{
    bdRefObj_52a130 **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_5281f0(bdRefObj_52a130 **dst, bdRefObj_52a130 *const *src, const unsigned int n);
    void FUN_437a00(bdRefObj_52a130 **objs, unsigned int count);
    void FUN_52a130(const unsigned int n);
};

void bdRefArray_52a130::FUN_52a130(const unsigned int n)
{
    const unsigned int increase = n > m_capacity ? n : m_capacity;
    const unsigned int capacity = m_capacity + increase;
    bdRefObj_52a130 **data = (bdRefObj_52a130 **)bdMemory::operator new(capacity * sizeof(bdRefObj_52a130 *));
    FUN_5281f0(data, m_data, m_size);
    FUN_437a00(m_data, m_size);
    bdMemory::operator delete(m_data);
    m_capacity = capacity;
    m_data = data;
}

void (bdRefArray_52a130::*keep_dw_s8_2)(const unsigned int) = &bdRefArray_52a130::FUN_52a130;

// ---------------------------------------------------------------- LibTomCrypt sha1_init

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

struct sha1_state_574340
{
    unsigned __int64 length;
    unsigned long state[5];
    unsigned long curlen;
};

int FUN_574340(sha1_state_574340 *md)
{
    if (md == 0)
        FUN_536d60("md != NULL", "src/hashes/sha1.c", 0xad);
    md->state[0] = 0x67452301UL;
    md->state[1] = 0xefcdab89UL;
    md->state[2] = 0x98badcfeUL;
    md->state[3] = 0x10325476UL;
    md->state[4] = 0xc3d2e1f0UL;
    md->curlen = 0;
    md->length = 0;
    return 0;
}

void *keep_dw_s8_3 = (void *)&FUN_574340;
