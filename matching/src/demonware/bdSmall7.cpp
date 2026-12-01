// flags: /O2 /Ob1 /Gy
// DemonWare helpers of 75-90 bytes without a funcsig (byte arrays, aligned memory, hash map
// lookups, address / DTLS packet (de)serialisation, host lookup), named by address.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

extern bool g_85dea4;

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    bdReference &operator=(const bdReference &other)
    {
        if (&other != this)
        {
            T *p = m_ptr;
            if (p && --p->m_refCount == 0)
                delete m_ptr;
            m_ptr = other.m_ptr;
            if (m_ptr)
                ++m_ptr->m_refCount;
        }
        return *this;
    }
};

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);
unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

template <class T>
inline bool removeBasicType(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                            unsigned int &newOffset, T &value)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) ? true : false;
}

template <class T>
__forceinline bool removeBasicTypeV7(T &value, const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                                     unsigned int &newOffset)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) ? true : false;
}

// ---------------------------------------------------------------- bdFastArray<unsigned char>

struct bdByteArray_523640
{
    unsigned char *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_5232a0(const unsigned int n);
    void FUN_523640(const void *data, const unsigned int n);
};

void bdByteArray_523640::FUN_5232a0(const unsigned int n)
{
    const unsigned int increase = n > m_capacity ? n : m_capacity;
    const unsigned int capacity = m_capacity + increase;
    unsigned char *data = (unsigned char *)bdMemory::operator new(capacity);
    if (m_size > 0)
        memcpy(data, m_data, m_size);
    bdMemory::operator delete(m_data);
    m_capacity = capacity;
    m_data = data;
}

void bdByteArray_523640::FUN_523640(const void *data, const unsigned int n)
{
    const unsigned int needed = m_size + n;
    if (m_capacity < needed)
        FUN_5232a0(needed - m_capacity);
    if (n > 0)
        memcpy(m_data + m_size, data, n);
    m_size += n;
}

void (bdByteArray_523640::*keep_dw_s7_0)(const unsigned int) = &bdByteArray_523640::FUN_5232a0;
void (bdByteArray_523640::*keep_dw_s7_1)(const void *, const unsigned int) = &bdByteArray_523640::FUN_523640;

// ---------------------------------------------------------------- bdAlignedOffsetMemory

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);

#define BD_ASSERT_MSG(cond, file, line, msg)                                                           \
    do                                                                                                 \
    {                                                                                                  \
        if (!(cond))                                                                                   \
        {                                                                                              \
            bdLogMessage m;                                                                            \
            FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, "dw/err"), "", msg);                      \
        }                                                                                              \
    } while (g_85dea4)

void *__cdecl bdAlignedOffsetMalloc(__w64 const unsigned int size, __w64 const unsigned int align, __w64 const unsigned int offset)
{
    if (align & (align - 1))
    {
        BD_ASSERT_MSG(false, ".\\bdMemory\\bdAlignedOffsetMemory.cpp", 0x15, "bdAlignedOffsetMalloc, alignment must a power of 2.");
        return 0;
    }
    const size_t extra = align + offset + sizeof(void *);
    void *mem = malloc(size + extra);
    if (!mem)
        return 0;
    const size_t aligned = ((size_t)mem + extra) & ~(align - 1);
    void *result = (void *)(aligned - offset);
    ((void **)result)[-1] = mem;
    if (aligned & (align - 1))
    BD_ASSERT_MSG(((size_t)result & (align - 1)) == 0, ".\\bdMemory\\bdAlignedOffsetMemory.cpp", 0x2b,
                  "bdAlignedOffsetMalloc, incorrect alignment.");
    return result;
}

void *keep_dw_s7_am = (void *)&bdAlignedOffsetMalloc;

void *FUN_525ec0(void *p, const size_t oldSize, const size_t newSize, const size_t align, const size_t offset)
{
    void *q = bdAlignedOffsetMalloc(newSize, align, offset);
    memcpy(q, p, newSize < oldSize ? newSize : oldSize);
    free(((void **)p)[-1]);
    return q;
}

void *keep_dw_s7_2 = (void *)&FUN_525ec0;

// ---------------------------------------------------------------- bdArray<bdReference<T>>::copyArray

struct bdRefArray_531b00
{
    void FUN_531b00(bdReference<bdReferencable> *dst, const bdReference<bdReferencable> *src, const unsigned int n);
};

void bdRefArray_531b00::FUN_531b00(bdReference<bdReferencable> *dst, const bdReference<bdReferencable> *src,
                                    const unsigned int n)
{
    for (unsigned int i = 0; i < n; ++i)
        dst[i] = src[i];
}

void (bdRefArray_531b00::*keep_dw_s7_3)(bdReference<bdReferencable> *, const bdReference<bdReferencable> *,
                                        const unsigned int) = &bdRefArray_531b00::FUN_531b00;

// ---------------------------------------------------------------- chunk deserialise with a local offset

struct bdChunk_564280
{
    int m_vtable;
    int m_refCount;
    int m_type;
    int m_c;
    unsigned int m_flags;

    bool FUN_564cc0(const unsigned char *data, const unsigned int size, unsigned int &offset);
    bool FUN_564280(const unsigned char *data, const unsigned int size, unsigned int &offset);
};

bool bdChunk_564280::FUN_564280(const unsigned char *data, const unsigned int size, unsigned int &offset)
{
    unsigned int read = 0;
    bool ok = FUN_564cc0(data, size, read);
    offset += read;
    const unsigned char flags = data[offset++];
    m_flags = flags;
    offset += 2;
    return ok;
}

bool (bdChunk_564280::*keep_dw_s7_4)(const unsigned char *, const unsigned int, unsigned int &) = &bdChunk_564280::FUN_564280;

// ---------------------------------------------------------------- bdString::operator==

class bdString
{
public:
    char *m_buffer;

    bool FUN_523d00(const bdString &other) const;
};

bool bdString::FUN_523d00(const bdString &other) const
{
    return strcmp(m_buffer, other.m_buffer) == 0;
}

bool (bdString::*keep_dw_s7_5)(const bdString &) const = &bdString::FUN_523d00;

// ---------------------------------------------------------------- hash map lookups

struct bdStringHasher_5254e0
{
    unsigned int FUN_5254a0(const bdString &key) const;
};

struct bdStringNode_5254e0
{
    int m_value;
    bdString m_key;
    bdStringNode_5254e0 *m_next;
};

struct bdStringMap_5254e0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdStringNode_5254e0 **m_buckets;
    bdStringHasher_5254e0 m_hasher;

    bdStringNode_5254e0 *FUN_5254e0(const bdString &key) const;
};

bdStringNode_5254e0 *bdStringMap_5254e0::FUN_5254e0(const bdString &key) const
{
    if (!m_size)
        return 0;
    const unsigned int hash = m_hasher.FUN_5254a0(key);
    bdStringNode_5254e0 *node = m_buckets[hash & (m_capacity - 1)];
    while (node)
    {
        if (key.FUN_523d00(node->m_key))
            return node;
        node = node->m_next;
    }
    return 0;
}

struct bdAddrHandleKey_531bb0
{
    int m_a;
    int m_b;

    bool FUN_5343c0(const bdAddrHandleKey_531bb0 &other) const;
};

struct bdAddrHandleHasher_531bb0
{
    unsigned int FUN_534440(const bdAddrHandleKey_531bb0 &key) const;
};

struct bdAddrHandleNode_531bb0
{
    int m_value;
    bdAddrHandleKey_531bb0 m_key;
    bdAddrHandleNode_531bb0 *m_next;
};

struct bdAddrHandleMap_531bb0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdAddrHandleNode_531bb0 **m_buckets;
    bdAddrHandleHasher_531bb0 m_hasher;

    bdAddrHandleNode_531bb0 *FUN_531bb0(const bdAddrHandleKey_531bb0 &key) const;
};

bdAddrHandleNode_531bb0 *bdAddrHandleMap_531bb0::FUN_531bb0(const bdAddrHandleKey_531bb0 &key) const
{
    if (!m_size)
        return 0;
    const unsigned int hash = m_hasher.FUN_534440(key);
    bdAddrHandleNode_531bb0 *node = m_buckets[hash & (m_capacity - 1)];
    while (node)
    {
        if (key.FUN_5343c0(node->m_key))
            return node;
        node = node->m_next;
    }
    return 0;
}

struct bdAddr_5678c0
{
    unsigned int m_address;
    unsigned short m_port;

    unsigned int FUN_525050() const;
    bool FUN_524f00(const bdAddr_5678c0 &other) const;
};

struct bdAddrNode_5678c0
{
    int m_value;
    bdAddr_5678c0 m_key;
    bdAddrNode_5678c0 *m_next;
};

struct bdAddrMap_5678c0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdAddrNode_5678c0 **m_buckets;

    bdAddrNode_5678c0 *FUN_5678c0(const bdAddr_5678c0 &key) const;
};

bdAddrNode_5678c0 *bdAddrMap_5678c0::FUN_5678c0(const bdAddr_5678c0 &key) const
{
    if (!m_size)
        return 0;
    const unsigned int hash = key.FUN_525050();
    bdAddrNode_5678c0 *node = m_buckets[hash & (m_capacity - 1)];
    while (node)
    {
        if (key.FUN_524f00(node->m_key))
            return node;
        node = node->m_next;
    }
    return 0;
}

inline unsigned int bdHashBytes4(const unsigned char *p)
{
    return ((p[0] * 31 + p[1]) * 31 + p[2]) * 31 + p[3];
}

struct bdNode12_56d9d0
{
    int m_value[3];
    unsigned int m_key;
    bdNode12_56d9d0 *m_next;
};

struct bdMap12_56d9d0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode12_56d9d0 **m_buckets;

    bdNode12_56d9d0 *FUN_56d9d0(const unsigned int &key) const;
};

bdNode12_56d9d0 *bdMap12_56d9d0::FUN_56d9d0(const unsigned int &key) const
{
    if (m_size)
    {
        const unsigned char *p = (const unsigned char *)&key;
        unsigned int hash = 0;
        for (unsigned int i = 0; i < 4; ++i)
            hash = hash * 31 + p[i];
        const unsigned int index = hash & (m_capacity - 1);
        for (bdNode12_56d9d0 *node = m_buckets[index]; node; node = node->m_next)
        {
            if (key == node->m_key)
                return node;
        }
    }
    return 0;
}

struct bdNode64_56dd20
{
    int m_value[16];
    unsigned int m_key;
    bdNode64_56dd20 *m_next;
};

struct bdMap64_56dd20
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode64_56dd20 **m_buckets;

    bdNode64_56dd20 *FUN_56dd20(const unsigned int &key) const;
};

bdNode64_56dd20 *bdMap64_56dd20::FUN_56dd20(const unsigned int &key) const
{
    if (m_size)
    {
        const unsigned char *p = (const unsigned char *)&key;
        unsigned int hash = 0;
        for (unsigned int i = 0; i < 4; ++i)
            hash = hash * 31 + p[i];
        const unsigned int index = hash & (m_capacity - 1);
        for (bdNode64_56dd20 *node = m_buckets[index]; node; node = node->m_next)
        {
            if (key == node->m_key)
                return node;
        }
    }
    return 0;
}

bdStringNode_5254e0 *(bdStringMap_5254e0::*keep_dw_s7_6)(const bdString &) const = &bdStringMap_5254e0::FUN_5254e0;
bdAddrHandleNode_531bb0 *(bdAddrHandleMap_531bb0::*keep_dw_s7_7)(const bdAddrHandleKey_531bb0 &) const =
    &bdAddrHandleMap_531bb0::FUN_531bb0;
bdAddrNode_5678c0 *(bdAddrMap_5678c0::*keep_dw_s7_8)(const bdAddr_5678c0 &) const = &bdAddrMap_5678c0::FUN_5678c0;
bdNode12_56d9d0 *(bdMap12_56d9d0::*keep_dw_s7_9)(const unsigned int &) const = &bdMap12_56d9d0::FUN_56d9d0;
bdNode64_56dd20 *(bdMap64_56dd20::*keep_dw_s7_10)(const unsigned int &) const = &bdMap64_56dd20::FUN_56dd20;

// ---------------------------------------------------------------- hash map clear

struct bdNode_5257e0
{
    int m_value;
    int m_key;
    bdNode_5257e0 *m_next;

    void FUN_525490();
    void FUN_55cab0();
};

struct bdMap_5257e0
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode_5257e0 **m_buckets;

    void FUN_5257e0();
    void FUN_55d8b0();
};

void bdMap_5257e0::FUN_5257e0()
{
    for (unsigned int i = 0; i < m_capacity; ++i)
    {
        bdNode_5257e0 *node = m_buckets[i];
        while (node)
        {
            bdNode_5257e0 *current = node;
            node = node->m_next;
            current->FUN_525490();
            bdMemory::operator delete(current);
        }
        m_buckets[i] = 0;
    }
    m_size = 0;
}

void bdMap_5257e0::FUN_55d8b0()
{
    for (unsigned int i = 0; i < m_capacity; ++i)
    {
        bdNode_5257e0 *node = m_buckets[i];
        while (node)
        {
            bdNode_5257e0 *current = node;
            node = node->m_next;
            current->FUN_55cab0();
            bdMemory::operator delete(current);
        }
        m_buckets[i] = 0;
    }
    m_size = 0;
}

void (bdMap_5257e0::*keep_dw_s7_11)() = &bdMap_5257e0::FUN_5257e0;
void (bdMap_5257e0::*keep_dw_s7_12)() = &bdMap_5257e0::FUN_55d8b0;

// ---------------------------------------------------------------- address / DTLS packet (de)serialisation

struct bdInetAddr_524fa0
{
    unsigned int m_addr;

    bool FUN_524e50(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

struct bdAddr_524fa0
{
    bdInetAddr_524fa0 m_address;
    unsigned short m_port;

    bool FUN_524fa0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

bool bdAddr_524fa0::FUN_524fa0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (m_address.FUN_524e50(buffer, size, offset, newOffset) && removeBasicTypeV7(m_port, buffer, size, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

bool (bdAddr_524fa0::*keep_dw_s7_13)(const void *, const unsigned int, const unsigned int, unsigned int &) = &bdAddr_524fa0::FUN_524fa0;

struct bdDTLSPacket_56f990
{
    int m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    char pada[2];
    unsigned char m_c[0x8c];

    bool FUN_56f660(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_56f720(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    bool FUN_56f990(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    bool FUN_56fb50(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_56fbb0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    bool FUN_56fa10(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_56fa70(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
};

bool bdDTLSPacket_56f990::FUN_56f990(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (FUN_56f720(buffer, size, offset, newOffset) && removeBasicTypeV7(*(unsigned short *)m_c, buffer, size, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

bool bdDTLSPacket_56f990::FUN_56fb50(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (FUN_56f660(buffer, size, offset, newOffset) && FUN_525ad0(buffer, size, newOffset, newOffset, m_c, 8))
        return true;
    newOffset = offset;
    return false;
}

bool bdDTLSPacket_56f990::FUN_56fbb0(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (FUN_56f720(buffer, size, offset, newOffset) && FUN_525b30(buffer, size, newOffset, newOffset, m_c, 8))
        return true;
    newOffset = offset;
    return false;
}

bool bdDTLSPacket_56f990::FUN_56fa10(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (FUN_56f660(buffer, size, offset, newOffset) && FUN_525ad0(buffer, size, newOffset, newOffset, m_c, 0x8c))
        return true;
    newOffset = offset;
    return false;
}

bool bdDTLSPacket_56f990::FUN_56fa70(const void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    if (FUN_56f720(buffer, size, offset, newOffset) && FUN_525b30(buffer, size, newOffset, newOffset, m_c, 0x8c))
        return true;
    newOffset = offset;
    return false;
}

bool (bdDTLSPacket_56f990::*keep_dw_s7_14)(const void *, const unsigned int, const unsigned int, unsigned int &) = &bdDTLSPacket_56f990::FUN_56f990;
bool (bdDTLSPacket_56f990::*keep_dw_s7_15)(void *, const unsigned int, const unsigned int, unsigned int &) const = &bdDTLSPacket_56f990::FUN_56fb50;
bool (bdDTLSPacket_56f990::*keep_dw_s7_16)(const void *, const unsigned int, const unsigned int, unsigned int &) = &bdDTLSPacket_56f990::FUN_56fbb0;
bool (bdDTLSPacket_56f990::*keep_dw_s7_17)(void *, const unsigned int, const unsigned int, unsigned int &) const = &bdDTLSPacket_56f990::FUN_56fa10;
bool (bdDTLSPacket_56f990::*keep_dw_s7_18)(const void *, const unsigned int, const unsigned int, unsigned int &) = &bdDTLSPacket_56f990::FUN_56fa70;

// ---------------------------------------------------------------- bdGetHostByName::start

struct bdStopwatch_534360
{
    int m_data[4];

    void FUN_565af0();
};

struct bdThread_534360
{
    bool FUN_565c50(const void *arg, const unsigned int size);
};

struct bdGetHostByName_534360
{
    char pad0[8];
    bdStopwatch_534360 m_timer;
    int m_status;
    bdThread_534360 *m_thread;
    float m_timeout;

    bool FUN_534360(const char *host, const float timeout);
};

bool bdGetHostByName_534360::FUN_534360(const char *host, const float timeout)
{
    m_timeout = timeout;
    bool ok = false;
    if (m_status != 1)
    {
        m_status = 1;
        m_timer.FUN_565af0();
        ok = m_thread->FUN_565c50(host, strlen(host) + 1);
        if (!ok)
            m_status = 2;
    }
    return ok;
}

bool (bdGetHostByName_534360::*keep_dw_s7_19)(const char *, const float) = &bdGetHostByName_534360::FUN_534360;
