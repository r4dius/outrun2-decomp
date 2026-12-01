// flags: /O2 /Ob1 /Gy
// DemonWare helpers of 90-100 bytes without a funcsig (address / DTLS serialisation, chunk and
// bit buffer reads, memory chain insertion, queues and maps of references), named by address.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);

template <class T>
inline bool appendBasicType(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                            const T value)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

// ---------------------------------------------------------------- bdAddr::serialize / DTLS fields

struct bdInetAddr_524f40
{
    unsigned int m_addr;

    bool FUN_524e20(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

struct bdAddr_524f40
{
    bdInetAddr_524f40 m_address;
    unsigned short m_port;

    bool FUN_524f40(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

bool bdAddr_524f40::FUN_524f40(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    bool ok = m_address.FUN_524e20(buffer, size, offset, newOffset) &&
              appendBasicType<unsigned short>(buffer, size, newOffset, newOffset, m_port);
    if (!ok)
        newOffset = offset;
    return ok;
}

struct bdDTLSPacket_56f930
{
    int m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    char pada[2];
    unsigned short m_c;

    bool FUN_56f660(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_56f930(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

bool bdDTLSPacket_56f930::FUN_56f930(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    bool ok = FUN_56f660(buffer, size, offset, newOffset) && appendBasicType<unsigned short>(buffer, size, newOffset, newOffset, m_c);
    if (!ok)
        newOffset = offset;
    return ok;
}

struct bdDTLSPacket_56f800
{
    int m_vtable;
    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
    char pada[2];
    unsigned char m_c;

    bool FUN_56f660(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    bool FUN_56f800(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

bool bdDTLSPacket_56f800::FUN_56f800(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (FUN_56f660(buffer, size, offset, newOffset) && appendBasicType<unsigned char>(buffer, size, newOffset, newOffset, m_c))
        return true;
    newOffset = offset;
    return false;
}

bool (bdAddr_524f40::*keep_dw_s9_0)(void *, const unsigned int, const unsigned int, unsigned int &) const = &bdAddr_524f40::FUN_524f40;
bool (bdDTLSPacket_56f930::*keep_dw_s9_1)(void *, const unsigned int, const unsigned int, unsigned int &) const = &bdDTLSPacket_56f930::FUN_56f930;
bool (bdDTLSPacket_56f800::*keep_dw_s9_2)(void *, const unsigned int, const unsigned int, unsigned int &) const = &bdDTLSPacket_56f800::FUN_56f800;

// ---------------------------------------------------------------- chunk deserialise with a flags byte and a value

struct bdChunk_5635b0
{
    int m_vtable;
    int m_refCount;
    int m_type;
    int m_c;
    unsigned int m_10;
    unsigned int m_flags;

    bool FUN_564cc0(const unsigned char *data, const unsigned int size, unsigned int &offset);
    bool FUN_5635b0(const unsigned char *data, const unsigned int size, unsigned int &offset);
};

bool bdChunk_5635b0::FUN_5635b0(const unsigned char *data, const unsigned int size, unsigned int &offset)
{
    bool ok = false;
    if (size > 4)
    {
        unsigned int read = 0;
        ok = FUN_564cc0(data, size, read);
        offset += read;
        const unsigned char flags = data[offset++];
        m_flags = flags;
        offset += 2;
        m_10 = *(const unsigned int *)&data[offset];
        offset += 4;
    }
    return ok;
}

bool (bdChunk_5635b0::*keep_dw_s9_3)(const unsigned char *, const unsigned int, unsigned int &) = &bdChunk_5635b0::FUN_5635b0;

// ---------------------------------------------------------------- bdBitBuffer blobs

class bdBitBuffer
{
public:
    unsigned char *m_data;
    char pad4[0x10 - 4];
    unsigned int m_10;
    char pad14[4];
    unsigned int m_numBits;
    unsigned int m_readPosition;
    char pad20;
    bool m_typeCheck;

    bool FUN_523580(const int type);
    bool FUN_523300(void *bits, const unsigned int numBits);
    void FUN_5236e0(const void *bits, const unsigned int numBits);

    bool readUInt32(unsigned int &v)
    {
        if (FUN_523580(8) && FUN_523300(&v, 32))
            return true;
        return false;
    }

    bool FUN_527310(void *data, unsigned int &length);
    bool FUN_5239f0(bdBitBuffer &other);
};

bool bdBitBuffer::FUN_527310(void *data, unsigned int &length)
{
    bool ok = false;
    if (FUN_523580(0x13) && readUInt32(length))
        ok = FUN_523300(data, length * 8);
    return ok;
}

bool bdBitBuffer::FUN_5239f0(bdBitBuffer &other)
{
    if (m_typeCheck != other.m_typeCheck)
        return false;
    const unsigned int position = other.m_readPosition;
    other.m_readPosition = 1;
    unsigned char *bits = (unsigned char *)bdMemory::operator new(other.m_10);
    other.FUN_523300(bits, other.m_numBits - 1);
    FUN_5236e0(bits, other.m_numBits - 1);
    bdMemory::operator delete(bits);
    other.m_readPosition = position;
    return true;
}

bool (bdBitBuffer::*keep_dw_s9_4)(void *, unsigned int &) = &bdBitBuffer::FUN_527310;
bool (bdBitBuffer::*keep_dw_s9_5)(bdBitBuffer &) = &bdBitBuffer::FUN_5239f0;

// ---------------------------------------------------------------- bdMallocMemory chain

struct bdMemoryChainElement
{
    unsigned short m_magic;
    unsigned int m_size;
    bool m_aligned;
    bdMemoryChainElement *m_prev;
    bdMemoryChainElement *m_next;
};

extern bdMemoryChainElement *g_85debc;
extern unsigned int g_85dec0;
extern unsigned int g_85dec4;

void *FUN_525cf0(bdMemoryChainElement *e, const unsigned int size, const bool aligned)
{
    if (e)
    {
        e->m_magic = 0xbdbd;
        e->m_size = size;
        e->m_aligned = aligned;
        e->m_next = g_85debc;
        e->m_prev = 0;
        if (g_85debc)
            g_85debc->m_prev = e;
        g_85debc = e;
        g_85dec0 += size;
        g_85dec4++;
        return e + 1;
    }
    return 0;
}

void *keep_dw_s9_6 = (void *)&FUN_525cf0;

// ---------------------------------------------------------------- references in queues and maps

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

struct bdChunkList_564c00
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    bdReference<bdReferencable> &FUN_5644b0();
    void FUN_562a60(void *&pos);
};

struct bdChunkQueue_564c00
{
    int m_0;
    bdChunkList_564c00 m_list;

    bool FUN_564c00(bdReference<bdReferencable> &chunk);
};

bool bdChunkQueue_564c00::FUN_564c00(bdReference<bdReferencable> &chunk)
{
    if (!m_list.m_size)
        return false;
    chunk = m_list.FUN_5644b0();
    void *pos = m_list.m_head;
    m_list.FUN_562a60(pos);
    return true;
}

bool (bdChunkQueue_564c00::*keep_dw_s9_7)(bdReference<bdReferencable> &) = &bdChunkQueue_564c00::FUN_564c00;

struct bdCommonAddr_566d30
{
    int FUN_524370() const;
};

struct bdCommonAddrRef_566d30
{
    bdCommonAddr_566d30 *m_ptr;
};

struct bdNode_566d30
{
    int m_value;
    bdCommonAddrRef_566d30 m_key;
    bdNode_566d30 *m_next;
};

struct bdMap_566d30
{
    unsigned int m_size;
    unsigned int m_capacity;
    int m_8;
    int m_c;
    bdNode_566d30 **m_buckets;

    bdNode_566d30 *FUN_566d30(const bdCommonAddrRef_566d30 &key) const;
};

bdNode_566d30 *bdMap_566d30::FUN_566d30(const bdCommonAddrRef_566d30 &key) const
{
    if (!m_size)
        return 0;
    bdNode_566d30 *node = m_buckets[key.m_ptr->FUN_524370() & (m_capacity - 1)];
    while (node)
    {
        if (node->m_key.m_ptr->FUN_524370() == key.m_ptr->FUN_524370())
            return node;
        node = node->m_next;
    }
    return 0;
}

bdNode_566d30 *(bdMap_566d30::*keep_dw_s9_8)(const bdCommonAddrRef_566d30 &) const = &bdMap_566d30::FUN_566d30;

// ---------------------------------------------------------------- LibTomMath / LibTomCrypt

void FUN_536d60(const char *v, const char *s, int d); // crypt_argchk

typedef unsigned long mp_digit;

struct mp_int
{
    int used;
    int alloc;
    int sign;
    mp_digit *dp;
};

int FUN_574930(mp_int *a); // mp_count_bits

int FUN_574f40(mp_int *a)
{
    int ix, iy, iw;
    mp_digit iz;
    if (a->used == 0)
        return 0;
    else if (a->used == 1)
        return 1;
    else if (a->used > 1)
    {
        iy = FUN_574930(a);
        iz = 1;
        iw = 1;
        for (ix = 28; ix < iy; ix++)
        {
            if ((a->dp[iw] & iz) == 0)
                return 0;
            iz <<= 1;
            if (iz > (mp_digit)0xfffffff)
            {
                ++iw;
                iz = 1;
            }
        }
    }
    return 1;
}

int FUN_574d00(mp_int *n, mp_digit *rho)
{
    mp_digit x, b;
    b = n->dp[0];
    if ((b & 1) == 0)
        return -3;
    x = (((b + 2) & 4) << 1) + b;
    x *= 2 - b * x;
    x *= 2 - b * x;
    x *= 2 - b * x;
    *rho = (unsigned long)(((unsigned long)1 << 28) - x) & 0xfffffff;
    return 0;
}

extern const char s_sha224DoneExpr[] = "md != NULL";
extern const char s_sha224DoneExpr2[] = "out != NULL";
extern const char s_sha224DoneFile2[] = "z:\\or2plus\\net\\dw\\win32\\external\\libtomcrypt-1.04\\src\\hashes\\sha2\\sha224.c";

struct hash_state_57f0f0
{
    int m_data[1];
};

int FUN_57ee30(hash_state_57f0f0 *md, unsigned char *out); // sha256_done

int FUN_57f0f0(hash_state_57f0f0 *md, unsigned char *out)
{
    unsigned char buf[32];
    int err;
    if (md == 0)
        FUN_536d60(s_sha224DoneExpr, "z:\\or2plus\\net\\dw\\win32\\external\\libtomcrypt-1.04\\src\\hashes\\sha2\\sha224.c", 0x4a);
    if (out == 0)
        FUN_536d60(s_sha224DoneExpr2, s_sha224DoneFile2, 0x4b);
    err = FUN_57ee30(md, buf);
    memcpy(out, buf, 28);
    return err;
}

void *keep_dw_s9_9 = (void *)&FUN_574f40;
void *keep_dw_s9_10 = (void *)&FUN_574d00;
void *keep_dw_s9_11 = (void *)&FUN_57f0f0;
