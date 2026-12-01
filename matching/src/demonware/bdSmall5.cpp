// flags: /O2 /Ob1 /Gy
// DemonWare helpers of 50-60 bytes without a funcsig (byte packer, connection statistics, chunk
// serialisation, references, string hash), named by address.
#include "matching.h"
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

    ~bdReference()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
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

// ---------------------------------------------------------------- bdBytePacker::skipBytes

bool FUN_525a60(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                const unsigned int bytes)
{
    newOffset = offset;
    if (offset >= bufferSize)
    {
        do
        {
        } while (g_85dea4);
        return false;
    }
    if (bufferSize - offset < bytes)
        return false;
    newOffset = offset + bytes;
    return true;
}

void *keep_dw_s5_0 = (void *)&FUN_525a60;

// ---------------------------------------------------------------- bdUnicastConnection statistics

struct bdConnectionStats_55e320
{
    char pad0[0x14];
    unsigned int m_avgSent;
    unsigned int m_avgReceived;
    unsigned int m_maxSent;
    unsigned int m_minSent;
    unsigned int m_maxReceived;
    unsigned int m_minReceived;

    void FUN_55e320(const unsigned int v);
    void FUN_55e360(const unsigned int v);
};

void bdConnectionStats_55e320::FUN_55e320(const unsigned int v)
{
    m_maxSent = m_maxSent > v ? m_maxSent : v;
    m_minSent = m_minSent < v ? m_minSent : v;
    if (m_avgSent == 0)
        m_avgSent = v;
    else
        m_avgSent = (m_avgSent + v) / 2;
}

void bdConnectionStats_55e320::FUN_55e360(const unsigned int v)
{
    m_maxReceived = m_maxReceived > v ? m_maxReceived : v;
    m_minReceived = m_minReceived < v ? m_minReceived : v;
    if (m_avgReceived == 0)
        m_avgReceived = v;
    else
        m_avgReceived = (m_avgReceived + v) / 2;
}

void (bdConnectionStats_55e320::*keep_dw_s5_1)(const unsigned int) = &bdConnectionStats_55e320::FUN_55e320;
void (bdConnectionStats_55e320::*keep_dw_s5_2)(const unsigned int) = &bdConnectionStats_55e320::FUN_55e360;

struct bdConnectionStats_55e430
{
    int m_0;
    int m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    int m_30;
    int m_34;
    float m_38;
    int m_3c;

    bdConnectionStats_55e430 *FUN_55e430();
};

bdConnectionStats_55e430 *bdConnectionStats_55e430::FUN_55e430()
{
    m_0 = 0;
    m_4 = 0;
    m_c = 0;
    m_8 = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
    m_2c = 0;
    m_30 = 0;
    m_1c = 0;
    m_24 = 0;
    m_20 = -1;
    m_28 = -1;
    m_34 = 0;
    m_38 = -1.0f;
    m_3c = 0;
    return this;
}

bdConnectionStats_55e430 *(bdConnectionStats_55e430::*keep_dw_s5_3)() = &bdConnectionStats_55e430::FUN_55e430;

// ---------------------------------------------------------------- bdUnicastConnection teardown

struct bdUnicastConnection_55f1a0
{
    char pad0[0xc0];
    int m_state;

    void FUN_55ee30(const int reason);
    void FUN_55eee0();
    void FUN_55f1a0();
};

void bdUnicastConnection_55f1a0::FUN_55f1a0()
{
    if (m_state != 0)
    {
        if (m_state < 3)
        {
            FUN_55ee30(0);
            m_state = 0;
        }
        else if (m_state == 3)
        {
            FUN_55eee0();
            m_state = 0;
        }
    }
}

void (bdUnicastConnection_55f1a0::*keep_dw_s5_4)() = &bdUnicastConnection_55f1a0::FUN_55f1a0;

// ---------------------------------------------------------------- sequence number reset

class bdSequenceNumber
{
public:
    bdSequenceNumber(const int value);

    int m_value;
};

struct bdDataChunkQueue_562d60
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void FUN_562bb0();
};

struct bdReliableReceiveWindow_562d60
{
    int m_vtable;
    bdSequenceNumber m_seq;
    bdDataChunkQueue_562d60 m_queue;

    void FUN_562d60();
};

void bdReliableReceiveWindow_562d60::FUN_562d60()
{
    m_seq = bdSequenceNumber(-1);
    while (m_queue.m_size)
        m_queue.FUN_562bb0();
}

void (bdReliableReceiveWindow_562d60::*keep_dw_s5_5)() = &bdReliableReceiveWindow_562d60::FUN_562d60;

// ---------------------------------------------------------------- chunk with a flags byte

struct bdChunk_5643b0
{
    int m_vtable;
    int m_refCount;
    int m_type;
    int m_c;
    unsigned char m_flags;

    unsigned int FUN_564d40(unsigned char *data, const unsigned int size) const;
    bool FUN_564cc0(const unsigned char *data, const unsigned int size, unsigned int &offset);
    unsigned int FUN_5643b0(unsigned char *data, const unsigned int size) const;
    bool FUN_564320(const unsigned char *data, const unsigned int size, unsigned int &offset);
};

unsigned int bdChunk_5643b0::FUN_5643b0(unsigned char *data, const unsigned int size) const
{
    unsigned int offset = FUN_564d40(data, size);
    data[offset] = m_flags;
    offset++;
    unsigned int length = 0;
    memcpy(&data[offset], &length, 2);
    return offset + 2;
}

bool bdChunk_5643b0::FUN_564320(const unsigned char *data, const unsigned int size, unsigned int &offset)
{
    bool ok = FUN_564cc0(data, size, offset);
    m_flags = data[offset++];
    offset += 2;
    return ok;
}

unsigned int (bdChunk_5643b0::*keep_dw_s5_6)(unsigned char *, const unsigned int) const = &bdChunk_5643b0::FUN_5643b0;
bool (bdChunk_5643b0::*keep_dw_s5_7)(const unsigned char *, const unsigned int, unsigned int &) = &bdChunk_5643b0::FUN_564320;

// ---------------------------------------------------------------- send budget

struct bdBudget_56f190
{
    int m_bytes;
    bool m_used;

    void FUN_56f190(const unsigned int bytes);
};

void bdBudget_56f190::FUN_56f190(const unsigned int bytes)
{
    if (m_bytes / bytes < 2 && (m_bytes <= 0 || m_used))
        m_bytes += bytes;
    m_used = false;
}

void (bdBudget_56f190::*keep_dw_s5_8)(const unsigned int) = &bdBudget_56f190::FUN_56f190;

// ---------------------------------------------------------------- reference assignment

struct bdRefHolder_55a990
{
    char pad0[0xc];
    bdReference<bdReferencable> m_c;

    void FUN_55a990(const bdReference<bdReferencable> &ref);
};

void bdRefHolder_55a990::FUN_55a990(const bdReference<bdReferencable> &ref)
{
    m_c = ref;
}

struct bdRef_561790
{
    bdReferencable *m_ptr;

    bdRef_561790 &FUN_561790(const bdRef_561790 &other);
};

bdRef_561790 &bdRef_561790::FUN_561790(const bdRef_561790 &other)
{
    if (&other != this)
    {
        bdReferencable *p = m_ptr;
        if (p && --p->m_refCount == 0)
            delete m_ptr;
        m_ptr = other.m_ptr;
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    return *this;
}

void (bdRefHolder_55a990::*keep_dw_s5_9)(const bdReference<bdReferencable> &) = &bdRefHolder_55a990::FUN_55a990;
bdRef_561790 &(bdRef_561790::*keep_dw_s5_10)(const bdRef_561790 &) = &bdRef_561790::FUN_561790;

// ---------------------------------------------------------------- bdHashingClass::getHash(const bdString &)

class bdString
{
public:
    char *m_buffer;

    unsigned int FUN_523d50() const;
    const char *FUN_48c360() const;
};

struct bdHashingClass_5254a0
{
    unsigned int FUN_5254a0(const bdString &s) const;
};

unsigned int bdHashingClass_5254a0::FUN_5254a0(const bdString &s) const
{
    unsigned int hash = 0;
    unsigned int i = 0;
    const unsigned int length = s.FUN_523d50();
    const char *str = s.FUN_48c360();
    for (; i < length; i++)
        hash = hash * 31 + str[i];
    return hash;
}

unsigned int (bdHashingClass_5254a0::*keep_dw_s5_11)(const bdString &) const = &bdHashingClass_5254a0::FUN_5254a0;

// ---------------------------------------------------------------- remote task completion

struct bdRemoteTask_52c5f0
{
    char pad0[0x10];
    int m_status;
    char pad14[0x4c - 0x14];
    int m_errorCode;

    void FUN_52c5f0(bdReference<bdReferencable> reply);
};

void bdRemoteTask_52c5f0::FUN_52c5f0(bdReference<bdReferencable> reply)
{
    if (m_status == 2 || m_status == 1)
    {
        m_status = 0;
        m_errorCode = 0x6d;
    }
}

void (bdRemoteTask_52c5f0::*keep_dw_s5_12)(bdReference<bdReferencable>) = &bdRemoteTask_52c5f0::FUN_52c5f0;

// ---------------------------------------------------------------- 64-bit field into a bit buffer

class bdBitBuffer
{
public:
    void FUN_523cd0(const int type);
    void FUN_5236e0(const void *bits, const unsigned int numBits);

    void writeUInt64(const unsigned __int64 v)
    {
        FUN_523cd0(10);
        FUN_5236e0(&v, 64);
    }
};

struct bdUInt64Field_527be0
{
    char pad0[0x10];
    unsigned __int64 m_value;

    void FUN_527be0(bdBitBuffer &buffer) const;
};

void bdUInt64Field_527be0::FUN_527be0(bdBitBuffer &buffer) const
{
    buffer.writeUInt64(m_value);
}

void (bdUInt64Field_527be0::*keep_dw_s5_13)(bdBitBuffer &) const = &bdUInt64Field_527be0::FUN_527be0;

// ---------------------------------------------------------------- chunk header serialisation

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);

template <class T>
inline bool appendBasicType535e60(void *buffer, const unsigned int bufferSize, const unsigned int offset,
                                  unsigned int &newOffset, const T value)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

struct bdChunkHeader_535e60
{
    unsigned char m_type;
    char pad1;
    unsigned short m_length;

    bdChunkHeader_535e60();

    bool FUN_535e60(void *buffer, const unsigned int bufferSize, const unsigned int offset,
                    unsigned int &newOffset) const;
};

bool bdChunkHeader_535e60::FUN_535e60(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    const bool ok = appendBasicType535e60(buffer, bufferSize, offset, newOffset, m_type) &&
                    FUN_525a60(buffer, bufferSize, newOffset, newOffset, 1) &&
                    appendBasicType535e60(buffer, bufferSize, newOffset, newOffset, m_length);
    if (!ok)
        newOffset = offset;
    return ok;
}

bdChunkHeader_535e60::bdChunkHeader_535e60() : m_type(0x1e), m_length(1)
{
}

// ---------------------------------------------------------------- cookie serialisation

template <class T>
__forceinline bool appendBasicTypeV(const T value, void *buffer, const unsigned int bufferSize, const unsigned int offset,
                                    unsigned int &newOffset)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) ? true : false;
}

struct bdCookie_570ae0
{
    unsigned char m_type;
    char pad1[7];
    __int64 m_secret;
    unsigned int m_10;
    unsigned int m_14;

    bool FUN_570ae0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;
};

bool bdCookie_570ae0::FUN_570ae0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (appendBasicTypeV(m_type, buffer, bufferSize, offset, newOffset) &&
        appendBasicTypeV(m_secret, buffer, bufferSize, newOffset, newOffset) &&
        appendBasicTypeV(m_10, buffer, bufferSize, newOffset, newOffset) &&
        appendBasicTypeV(m_14, buffer, bufferSize, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

// ---------------------------------------------------------------- init chunk deserialisation

unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

template <class T>
inline bool getBasicType56f440(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                               unsigned int &newOffset, T &value)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

template <class T>
__forceinline bool removeBasicTypeV(T &value, const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                                    unsigned int &newOffset)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) ? true : false;
}

struct bdAddr_56f440
{
    bool FUN_524fa0(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset);
    int m_0;
    int m_4;
};

struct C_56f440
{
    unsigned char m_type;
    char pad1;
    unsigned short m_length;
    unsigned char m_4[10];
    char padE[2];
    unsigned int m_10;
    bdAddr_56f440 m_a;
    bdAddr_56f440 m_b;

    bool FUN_56f440(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset);
};

bool C_56f440::FUN_56f440(const void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset)
{
    newOffset = offset;
    const bool ok = getBasicType56f440(buffer, bufferSize, offset, newOffset, m_type) &&
                    getBasicType56f440(buffer, bufferSize, newOffset, newOffset, m_length);
    if (m_length >= 2 && ok && FUN_525b30(buffer, bufferSize, newOffset, newOffset, m_4, sizeof(m_4)) &&
        getBasicType56f440(buffer, bufferSize, newOffset, newOffset, m_10) &&
        m_a.FUN_524fa0(buffer, bufferSize, newOffset, newOffset) && m_b.FUN_524fa0(buffer, bufferSize, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

// ---------------------------------------------------------------- bdNATTraversalPacket::serialize

struct bdAddr_56f370
{
    bool FUN_524f40(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;
    int m_0;
    int m_4;
};

class bdNATTraversalPacket
{
public:
    unsigned char m_type;
    char pad1;
    unsigned short m_version;
    unsigned char m_4[10];
    char padE[2];
    unsigned int m_10;
    bdAddr_56f370 m_a;
    bdAddr_56f370 m_b;

    bool serialize(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;
};

bool bdNATTraversalPacket::serialize(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (appendBasicTypeV(m_type, buffer, bufferSize, offset, newOffset) &&
        appendBasicTypeV(m_version, buffer, bufferSize, newOffset, newOffset) &&
        FUN_525ad0(buffer, bufferSize, newOffset, newOffset, m_4, sizeof(m_4)) &&
        appendBasicTypeV(m_10, buffer, bufferSize, newOffset, newOffset) &&
        m_a.FUN_524f40(buffer, bufferSize, newOffset, newOffset) && m_b.FUN_524f40(buffer, bufferSize, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

// ---------------------------------------------------------------- NAT type discovery packet

struct C_535ba0
{
    unsigned char m_type;
    char pad1;
    unsigned short m_version;
    int m_test;

    C_535ba0(const int test);
    bool FUN_535bc0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const;
};

bool C_535ba0::FUN_535bc0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset) const
{
    newOffset = offset;
    if (appendBasicTypeV(m_type, buffer, bufferSize, offset, newOffset) &&
        FUN_525a60(buffer, bufferSize, newOffset, newOffset, 1) &&
        appendBasicTypeV(m_version, buffer, bufferSize, newOffset, newOffset) &&
        appendBasicTypeV((unsigned char)m_test, buffer, bufferSize, newOffset, newOffset) &&
        appendBasicTypeV((unsigned char)0, buffer, bufferSize, newOffset, newOffset) &&
        appendBasicTypeV((unsigned char)0, buffer, bufferSize, newOffset, newOffset) &&
        appendBasicTypeV((unsigned char)0, buffer, bufferSize, newOffset, newOffset))
        return true;
    newOffset = offset;
    return false;
}

C_535ba0::C_535ba0(const int test) : m_type(0x14), m_version(1), m_test(test)
{
}
