// flags: /O2 /Ob1 /Gy
// DemonWare hash map removals, reference array shrink and 80-byte element array growth, named by
// address.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

inline void *operator new(unsigned int, void *where)
{
    return where;
}

template <class T>
inline T bdMin(const T a, const T b)
{
    return a < b ? a : b;
}

template <class T>
inline T bdMax(const T a, const T b)
{
    return a > b ? a : b;
}

// ---------------------------------------------------------------- bdArray<bdReference<T>>::decreaseCapacity

struct bdRefObj_52a190;

struct bdRefArray_52a190
{
    bdRefObj_52a190 **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_5281f0(bdRefObj_52a190 **dst, bdRefObj_52a190 *const *src, const unsigned int n);
    void FUN_437a00(bdRefObj_52a190 **objs, unsigned int count);
    void FUN_52a190(const unsigned int n);
};

void bdRefArray_52a190::FUN_52a190(const unsigned int n)
{
    const unsigned int capacity = m_capacity;
    if (capacity > m_size * 4)
    {
        unsigned int dec = n > capacity - m_size ? capacity - m_size : n;
        dec = dec > capacity / 2 ? dec : capacity / 2;
        m_capacity -= dec;
        bdRefObj_52a190 **data = (bdRefObj_52a190 **)bdMemory::operator new(m_capacity * sizeof(bdRefObj_52a190 *));
        FUN_5281f0(data, m_data, m_size);
        FUN_437a00(m_data, m_size);
        bdMemory::operator delete(m_data);
        m_data = data;
    }
}

void (bdRefArray_52a190::*keep_dw_s13_0)(const unsigned int) = &bdRefArray_52a190::FUN_52a190;

// ---------------------------------------------------------------- bdArray<T (80 bytes)>::increaseCapacity

struct Elem80_527ee0
{
    int m_data[20];
};

struct bdArray80_527ee0
{
    Elem80_527ee0 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_527ee0(const unsigned int n);
};

inline void copyConstruct80(Elem80_527ee0 *dst, const Elem80_527ee0 *src, const unsigned int n)
{
    for (unsigned int i = 0; i < n; ++i)
        new (&dst[i]) Elem80_527ee0(src[i]);
}

inline void bdDeallocate80(void *p)
{
    bdMemory::operator delete(p);
}

void bdArray80_527ee0::FUN_527ee0(const unsigned int n)
{
    const unsigned int increase = n > m_capacity ? n : m_capacity;
    const unsigned int capacity = m_capacity + increase;
    Elem80_527ee0 *data = (Elem80_527ee0 *)bdMemory::operator new(capacity * sizeof(Elem80_527ee0));
    copyConstruct80(data, m_data, m_size);
    bdMemory::operator delete(m_data);
    m_data = data;
    m_capacity = capacity;
}

void (bdArray80_527ee0::*keep_dw_s13_1)(const unsigned int) = &bdArray80_527ee0::FUN_527ee0;

// ---------------------------------------------------------------- remove with a key comparison

struct bdAddr_5683d0
{
    unsigned int m_address;
    unsigned short m_port;

    unsigned int FUN_525050() const;
    bool FUN_524f00(const bdAddr_5683d0 &other) const;
};

struct bdNode_5683d0
{
    int m_value;
    bdAddr_5683d0 m_key;
    bdNode_5683d0 *m_next;

    void FUN_5358c0();
};

struct bdMap_5683d0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode_5683d0 **m_buckets;

    bool FUN_5683d0(const bdAddr_5683d0 &key);
};

bool bdMap_5683d0::FUN_5683d0(const bdAddr_5683d0 &key)
{
    const unsigned int index = key.FUN_525050() & (m_capacity - 1);
    bdNode_5683d0 *node = m_buckets[index];
    bdNode_5683d0 *previous = 0;
    while (node)
    {
        if (key.FUN_524f00(node->m_key))
        {
            if (previous)
                previous->m_next = node->m_next;
            else
                m_buckets[index] = node->m_next;
            node->FUN_5358c0();
            bdMemory::operator delete(node);
            m_size--;
            return true;
        }
        previous = node;
        node = node->m_next;
    }
    return false;
}

struct bdAddrHandleKey_531f10
{
    int m_a;
    int m_b;

    bool FUN_5343c0(const bdAddrHandleKey_531f10 &other) const;
};

struct bdHasher_531f10
{
    unsigned int FUN_534440(const bdAddrHandleKey_531f10 &key) const;
};

struct bdNode_531f10
{
    int m_value;
    bdAddrHandleKey_531f10 m_key;
    bdNode_531f10 *m_next;

    void FUN_5319d0();
};

struct bdMap_531f10
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode_531f10 **m_buckets;
    bdHasher_531f10 m_hasher;

    bool FUN_531f10(const bdAddrHandleKey_531f10 &key);
};

bool bdMap_531f10::FUN_531f10(const bdAddrHandleKey_531f10 &key)
{
    const unsigned int index = m_hasher.FUN_534440(key) & (m_capacity - 1);
    bdNode_531f10 *node = m_buckets[index];
    bdNode_531f10 *previous = 0;
    while (node)
    {
        if (key.FUN_5343c0(node->m_key))
        {
            if (previous)
                previous->m_next = node->m_next;
            else
                m_buckets[index] = node->m_next;
            node->FUN_5319d0();
            bdMemory::operator delete(node);
            m_size--;
            return true;
        }
        previous = node;
        node = node->m_next;
    }
    return false;
}

bool (bdMap_5683d0::*keep_dw_s13_2)(const bdAddr_5683d0 &) = &bdMap_5683d0::FUN_5683d0;
bool (bdMap_531f10::*keep_dw_s13_3)(const bdAddrHandleKey_531f10 &) = &bdMap_531f10::FUN_531f10;

// ---------------------------------------------------------------- remove keyed by four bytes

inline unsigned int bdHashBytes(const void *data, const unsigned int length)
{
    const unsigned char *p = (const unsigned char *)data;
    unsigned int hash = 0;
    for (unsigned int i = 0; i < length; ++i)
        hash = hash * 31 + p[i];
    return hash;
}

#define BD_REMOVE4(fn, dtor, valueSize)                                                                \
    struct bdNode_##fn                                                                                 \
    {                                                                                                  \
        char m_value[valueSize];                                                                       \
        unsigned int m_key;                                                                            \
        bdNode_##fn *m_next;                                                                           \
                                                                                                       \
        void dtor();                                                                                   \
    };                                                                                                 \
                                                                                                       \
    struct bdMap_##fn                                                                                  \
    {                                                                                                  \
        unsigned int m_size;                                                                           \
        unsigned int m_capacity;                                                                       \
        int m_8;                                                                                       \
        int m_c;                                                                                       \
        bdNode_##fn **m_buckets;                                                                       \
                                                                                                       \
        bool fn(const unsigned int &key);                                                              \
    };                                                                                                 \
                                                                                                       \
    bool bdMap_##fn::fn(const unsigned int &key)                                                       \
    {                                                                                                  \
        bdNode_##fn **slot = &m_buckets[bdHashBytes(&key, sizeof(key)) & (m_capacity - 1)]; \
        bdNode_##fn *previous = 0;                                                                     \
        bdNode_##fn *node = *slot;                                                                     \
        while (node)                                                                                   \
        {                                                                                              \
            if (key == node->m_key)                                                                    \
            {                                                                                          \
                if (previous)                                                                          \
                    previous->m_next = node->m_next;                                                   \
                else                                                                                   \
                    *slot = node->m_next;                                                              \
                node->dtor();                                                                          \
                bdMemory::operator delete(node);                                                       \
                m_size--;                                                                              \
                return true;                                                                           \
            }                                                                                          \
            previous = node;                                                                           \
            node = node->m_next;                                                                       \
        }                                                                                              \
        return false;                                                                                  \
    }                                                                                                  \
                                                                                                       \
    bool (bdMap_##fn::*keep_dw_s13_##fn)(const unsigned int &) = &bdMap_##fn::fn;

BD_REMOVE4(FUN_5682f0, FUN_567980, 4)
BD_REMOVE4(FUN_56a040, FUN_569f40, 0x30)
BD_REMOVE4(FUN_56e270, FUN_568580, 0xc)
BD_REMOVE4(FUN_56e2f0, FUN_567e80, 0x40)

// ---------------------------------------------------------------- arrays of strings / addresses: shrink

struct Str_523df0
{
    char *m_p;

    ~Str_523df0();
};

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

template <class T>
inline void bdDeallocate(T *p)
{
    bdMemory::operator delete(p);
}

template <class T>
inline void destroyArray(T *p, const unsigned int n)
{
    for (unsigned int i = 0; i < n; ++i)
        p[i].~T();
}

struct Arr_530100
{
    Str_523df0 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_458710(Str_523df0 *dst, const Str_523df0 *src, const unsigned int n);
    void decreaseCapacity(const unsigned int n);
};

void Arr_530100::decreaseCapacity(const unsigned int n)
{
    const unsigned int capacity = m_capacity;
    if (capacity > m_size * 4)
    {
        unsigned int dec = n > capacity - m_size ? capacity - m_size : n;
        m_capacity -= dec > capacity / 2 ? dec : capacity / 2;
        Str_523df0 *data = (Str_523df0 *)bdMemory::operator new(m_capacity * sizeof(Str_523df0));
        FUN_458710(data, m_data, m_size);
        destroyArray(m_data, m_size);
        bdDeallocate(m_data);
        m_data = data;
    }
}

struct Arr_530570
{
    I_524cf0 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_458790(I_524cf0 *dst, const I_524cf0 *src, const unsigned int n);
    void decreaseCapacity(const unsigned int n);
};

void Arr_530570::decreaseCapacity(const unsigned int n)
{
    const unsigned int capacity = m_capacity;
    if (capacity > m_size * 4)
    {
        unsigned int dec = n > capacity - m_size ? capacity - m_size : n;
        m_capacity -= dec > capacity / 2 ? dec : capacity / 2;
        I_524cf0 *data = (I_524cf0 *)bdMemory::operator new(m_capacity * sizeof(I_524cf0));
        FUN_458790(data, m_data, m_size);
        destroyArray(m_data, m_size);
        bdDeallocate(m_data);
        m_data = data;
    }
}

void (Arr_530100::*keep_dw_rf2)(const unsigned int) = &Arr_530100::decreaseCapacity;
void (Arr_530570::*keep_dw_rf3)(const unsigned int) = &Arr_530570::decreaseCapacity;

// ---------------------------------------------------------------- bdArray<bdAddr>::increaseCapacity

struct bdAddr_524770
{
    int m_address;
    int m_port;

    void FUN_432cf0();
};

inline void destroyArray524770(bdAddr_524770 *p, const unsigned int n)
{
    for (unsigned int i = 0; i < n; ++i)
        p[i].FUN_432cf0();
}

struct bdArray_524770
{
    bdAddr_524770 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_433a40(bdAddr_524770 *dst, const bdAddr_524770 *src, const unsigned int n);
    void FUN_524770(const unsigned int n);
};

void bdArray_524770::FUN_524770(const unsigned int n)
{
    const unsigned int increase = n > m_capacity ? n : m_capacity;
    const unsigned int capacity = m_capacity + increase;
    bdAddr_524770 *data = (bdAddr_524770 *)bdMemory::operator new(capacity * sizeof(bdAddr_524770));
    FUN_433a40(data, m_data, m_size);
    destroyArray524770(m_data, m_size);
    bdMemory::operator delete(m_data);
    m_data = data;
    m_capacity = capacity;
}

void (bdArray_524770::*keep_dw_s13_9)(const unsigned int) = &bdArray_524770::FUN_524770;

// ---------------------------------------------------------------- linked list clear

struct R_562260
{
    int m_0;
    int m_4;

    ~R_562260();
};

struct bdAddr
{
    int m_0;
    int m_4;

    ~bdAddr();
};

template <class T>
struct bdLinkedNode
{
    T m_data;
    bdLinkedNode *m_next;

    static void operator delete(void *p)
    {
        bdMemory::operator delete(p);
    }
};

template <class T>
struct bdLinkedList
{
    bdLinkedNode<T> *m_head;
    bdLinkedNode<T> *m_tail;
    unsigned int m_size;

    __forceinline void clear()
    {
        while (m_head)
        {
            bdLinkedNode<T> *next = m_head->m_next;
            delete m_head;
            m_head = next;
        }
        m_tail = 0;
        m_size = 0;
    }
};

struct List_55f2e0 : bdLinkedList<R_562260>
{
    void FUN_55f2e0();
};

void List_55f2e0::FUN_55f2e0()
{
    clear();
}

struct List_568540 : bdLinkedList<bdAddr>
{
    void FUN_568540();
};

void List_568540::FUN_568540()
{
    clear();
}

// ---------------------------------------------------------------- bdArray<T *>::increaseCapacity

struct Arr_567c10
{
    void **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_567c10(const unsigned int n);
};

void Arr_567c10::FUN_567c10(const unsigned int n)
{
    const unsigned int increase = bdMax(n, m_capacity);
    const unsigned int capacity = m_capacity + increase;
    void **data = (void **)bdMemory::operator new(capacity * sizeof(void *));
    if (m_size > 0)
        memcpy(data, m_data, m_size * sizeof(void *));
    bdMemory::operator delete(m_data);
    m_capacity = capacity;
    m_data = data;
}

// ---------------------------------------------------------------- bdArray<bdReference<T>>::removeAt

struct bdRefObj_52a9b0
{
    virtual ~bdRefObj_52a9b0();

    int m_refCount;
};

struct bdRef_52a9b0
{
    bdRefObj_52a9b0 *m_ptr;

    bdRef_52a9b0 &operator=(const bdRef_52a9b0 &other)
    {
        bdRefObj_52a9b0 *p = m_ptr;
        if (p && --p->m_refCount == 0)
            delete m_ptr;
        m_ptr = other.m_ptr;
        if (m_ptr)
            ++m_ptr->m_refCount;
        return *this;
    }
};

struct bdRefArray_52a9b0
{
    bdRef_52a9b0 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_437a00(bdRef_52a9b0 *objs, unsigned int count);
    void FUN_52a190(const unsigned int n);
    void FUN_52a9b0(const unsigned int i);

    void popBack()
    {
        if (m_size > 0)
        {
            --m_size;
            FUN_437a00(&m_data[m_size], 1);
            FUN_52a190(0);
        }
    }
};

void bdRefArray_52a9b0::FUN_52a9b0(const unsigned int i)
{
    if (i < m_size)
    {
        bdRef_52a9b0 *last = &m_data[m_size - 1];
        bdRef_52a9b0 *at = &m_data[i];
        if (last != at)
            *at = *last;
        popBack();
    }
}

// ---------------------------------------------------------------- bdFastArray<T *>::removeAllKeepOrder

void *FUN_523210(void *p, const unsigned int size);

template <class T>
inline T *bdReallocate5340c0(T *p, const unsigned int n)
{
    return (T *)FUN_523210(p, n * sizeof(T));
}

struct bdPtrArray_5340c0
{
    void **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    __forceinline void removeRangeKeepOrder(const unsigned int first, const unsigned int last)
    {
        if (first < m_size && last <= m_size && first < last)
        {
            memmove(&m_data[first], &m_data[last], (m_size - last) * sizeof(void *));
            m_size += first - last;
            const unsigned int capacity = m_capacity;
            if (capacity > m_size * 4)
            {
                m_capacity -= capacity / 2;
                m_data = bdReallocate5340c0(m_data, m_capacity);
            }
        }
    }

    void FUN_5340c0(void *const value);
};

void bdPtrArray_5340c0::FUN_5340c0(void *const value)
{
    for (unsigned int i = 0; i < m_size; ++i)
    {
        if (value == m_data[i])
        {
            removeRangeKeepOrder(i, i + 1);
            --i;
        }
    }
}

// ---------------------------------------------------------------- remove by a common address reference key

struct bdCommonAddr_567330
{
    unsigned int FUN_524370() const;

    bool operator==(const bdCommonAddr_567330 &other) const
    {
        return FUN_524370() == other.FUN_524370();
    }
};

struct bdCommonAddrRef_567330
{
    bdCommonAddr_567330 *m_ptr;

    bool operator==(const bdCommonAddrRef_567330 &other) const
    {
        return m_ptr->FUN_524370() == other.m_ptr->FUN_524370();
    }
};

struct bdNode_567330
{
    void *m_value;
    bdCommonAddrRef_567330 m_key;
    bdNode_567330 *m_next;

    void FUN_55cab0();
};

struct bdMap_567330
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdNode_567330 **m_map;

    bool FUN_567330(const bdCommonAddrRef_567330 &key);
};

bool bdMap_567330::FUN_567330(const bdCommonAddrRef_567330 &key)
{
    const unsigned int hash = key.m_ptr->FUN_524370();
    const unsigned int index = hash & (m_capacity - 1);
    bdNode_567330 *node = m_map[index];
    bdNode_567330 *previous = 0;
    while (node)
    {
        if (*key.m_ptr == *node->m_key.m_ptr)
        {
            if (previous)
                previous->m_next = node->m_next;
            else
                m_map[index] = node->m_next;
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

// ---------------------------------------------------------------- bdFastArray<T (64 bytes)>::operator=

template <class T>
inline T *bdAllocate56dfd0(const unsigned int n)
{
    return (T *)bdMemory::operator new(n * sizeof(T));
}

struct Elem64_56dfd0
{
    int m_data[16];
};

struct bdFastArray64_56dfd0
{
    Elem64_56dfd0 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_56de50(const unsigned int n);
    void FUN_56dfd0(const bdFastArray64_56dfd0 &other);
};

void bdFastArray64_56dfd0::FUN_56dfd0(const bdFastArray64_56dfd0 &other)
{
    if (this != &other)
    {
        const unsigned int size = other.m_size;
        if (size > m_capacity)
        {
            bdMemory::operator delete(m_data);
            m_data = 0;
            m_size = 0;
            m_capacity = 0;
            Elem64_56dfd0 *data = bdAllocate56dfd0<Elem64_56dfd0>(other.m_capacity);
            if (other.m_size > 0)
                memcpy(data, other.m_data, other.m_size * sizeof(Elem64_56dfd0));
            m_data = data;
            m_capacity = other.m_capacity;
            m_size = size;
        }
        else
        {
            if (size > 0)
                memcpy(m_data, other.m_data, size * sizeof(Elem64_56dfd0));
            m_size = size;
            FUN_56de50(0);
        }
    }
}

// ---------------------------------------------------------------- put with reference key and value

struct bdKeyObj_55d010
{
    void *m_vtable;
    int m_refCount;
    char pad8[0x20 - 8];
    unsigned int m_hash;
};

struct bdRefCopy_55d010
{
    bdKeyObj_55d010 *m_ptr;

    bdRefCopy_55d010(const bdRefCopy_55d010 &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
};

struct bdNode_55d010
{
    bdRefCopy_55d010 m_value;
    bdRefCopy_55d010 m_key;
    bdNode_55d010 *m_next;

    bdNode_55d010(const bdRefCopy_55d010 &value, const bdRefCopy_55d010 &key, bdNode_55d010 *next)
        : m_value(value), m_key(key), m_next(next)
    {
    }

    static void *operator new(unsigned int size)
    {
        return bdMemory::operator new(size);
    }
};

struct bdMap_55d010
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdNode_55d010 **m_map;

    void FUN_55d0c0(const unsigned int capacity);
    bool FUN_55d010(const bdRefCopy_55d010 &key, const bdRefCopy_55d010 &value);
};

bool bdMap_55d010::FUN_55d010(const bdRefCopy_55d010 &key, const bdRefCopy_55d010 &value)
{
    const unsigned int hash = key.m_ptr->m_hash;
    unsigned int index = hash & (m_capacity - 1);
    for (bdNode_55d010 *node = m_map[index]; node; node = node->m_next)
    {
        if (hash == node->m_key.m_ptr->m_hash)
            return false;
    }
    if (m_size + 1 > m_threshold)
    {
        FUN_55d0c0(m_capacity * 2);
        index = hash & (m_capacity - 1);
    }
    ++m_size;
    m_map[index] = new bdNode_55d010(value, key, m_map[index]);
    return true;
}

// ---------------------------------------------------------------- put with a common address reference key

struct bdCommonAddr_567150
{
    void *m_vtable;
    int m_refCount;

    unsigned int FUN_524370() const;

    bool operator==(const bdCommonAddr_567150 &other) const
    {
        return FUN_524370() == other.FUN_524370();
    }
};

struct bdCommonAddrRef_567150
{
    bdCommonAddr_567150 *m_ptr;

    bdCommonAddrRef_567150(const bdCommonAddrRef_567150 &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
};

struct bdNode_567150
{
    bdCommonAddrRef_567150 m_value;
    bdCommonAddrRef_567150 m_key;
    bdNode_567150 *m_next;

    bdNode_567150(const bdCommonAddrRef_567150 &value, const bdCommonAddrRef_567150 &key, bdNode_567150 *next)
        : m_value(value), m_key(key), m_next(next)
    {
    }

    static void *operator new(unsigned int size)
    {
        return bdMemory::operator new(size);
    }
};

struct bdMap_567150
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdNode_567150 **m_map;

    void FUN_567240(const unsigned int capacity);
    bool FUN_567150(const bdCommonAddrRef_567150 &key, const bdCommonAddrRef_567150 &value);
};

bool bdMap_567150::FUN_567150(const bdCommonAddrRef_567150 &key, const bdCommonAddrRef_567150 &value)
{
    const unsigned int hash = key.m_ptr->FUN_524370();
    unsigned int index = hash & (m_capacity - 1);
    for (bdNode_567150 *node = m_map[index]; node; node = node->m_next)
    {
        if (*key.m_ptr == *node->m_key.m_ptr)
            return false;
    }
    if (m_size + 1 > m_threshold)
    {
        FUN_567240(m_capacity * 2);
        index = hash & (m_capacity - 1);
    }
    ++m_size;
    m_map[index] = new bdNode_567150(value, key, m_map[index]);
    return true;
}

// ---------------------------------------------------------------- put with a stream id key

struct bdRefObj_532d20
{
    void *m_vtable;
    int m_refCount;
};

struct bdRef_532d20
{
    bdRefObj_532d20 *m_ptr;

    bdRef_532d20(const bdRef_532d20 &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
};

struct bdStreamId_532d20
{
    bdRef_532d20 m_ref;
    unsigned char m_id;

    bool FUN_5343c0(const bdStreamId_532d20 &other) const;
};

struct bdStreamIdHash_532d20
{
    unsigned int FUN_534440(const bdStreamId_532d20 &key);
};

struct bdNode_532d20
{
    bdRef_532d20 m_value;
    bdStreamId_532d20 m_key;
    bdNode_532d20 *m_next;

    bdNode_532d20(const bdRef_532d20 &value, const bdStreamId_532d20 &key, bdNode_532d20 *next)
        : m_value(value), m_key(key), m_next(next)
    {
    }

    static void *operator new(unsigned int size)
    {
        return bdMemory::operator new(size);
    }
};

struct bdMap_532d20
{
    unsigned int m_size;
    unsigned int m_capacity;
    float m_loadFactor;
    unsigned int m_threshold;
    bdNode_532d20 **m_map;
    bdStreamIdHash_532d20 m_hasher;

    void FUN_532df0(const unsigned int capacity);
    bool FUN_532d20(const bdStreamId_532d20 &key, const bdRef_532d20 &value);
};

bool bdMap_532d20::FUN_532d20(const bdStreamId_532d20 &key, const bdRef_532d20 &value)
{
    const unsigned int hash = m_hasher.FUN_534440(key);
    unsigned int index = hash & (m_capacity - 1);
    for (bdNode_532d20 *node = m_map[index]; node; node = node->m_next)
    {
        if (key.FUN_5343c0(node->m_key))
            return false;
    }
    if (m_size + 1 > m_threshold)
    {
        FUN_532df0(m_capacity * 2);
        index = hash & (m_capacity - 1);
    }
    ++m_size;
    m_map[index] = new bdNode_532d20(value, key, m_map[index]);
    return true;
}

// ---------------------------------------------------------------- bdArray<bdInetAddr>::operator=

class bdInetAddr
{
public:
    unsigned int m_addr;

    ~bdInetAddr();
};

template <class T>
inline void destroy5306f0(T *p, unsigned int n)
{
    for (; n; --n)
    {
        p->~T();
        ++p;
    }
}

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    const T &operator[](const unsigned int i) const;
    void FUN_4943d0();
    void FUN_458790(T *dst, const T *src, const unsigned int n);
    void FUN_530570(const unsigned int n);
    void FUN_5306f0(const bdArray &a);
};

template <class T>
void bdArray<T>::FUN_5306f0(const bdArray &a)
{
    if (this != &a)
    {
        const unsigned int size = a.m_size;
        if (size > m_capacity)
        {
            FUN_4943d0();
            T *data = (T *)bdMemory::operator new(a.m_capacity * sizeof(T));
            FUN_458790(data, a.m_data, a.m_size);
            m_data = data;
            m_size = size;
            m_capacity = a.m_capacity;
        }
        else if (size > m_size)
        {
            for (unsigned int i = 0; i < m_size; ++i)
                m_data[i] = a[i];
            FUN_458790(&m_data[m_size], &a.m_data[m_size], size - m_size);
            m_size = size;
        }
        else
        {
            for (unsigned int i = 0; i < size; ++i)
                m_data[i] = a[i];
            destroy5306f0(&m_data[size], m_size - size);
            m_size = size;
            FUN_530570(0);
        }
    }
}

void (bdArray<bdInetAddr>::*keep_dw_s13_ia0)(const bdArray<bdInetAddr> &) = &bdArray<bdInetAddr>::FUN_5306f0;
