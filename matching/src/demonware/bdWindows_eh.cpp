// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare reliable windows and messages fed with counted references: queue a data chunk when its
// sequence number advances, deserialize a message with a trailing field.
#include "matching.h"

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

    bdReference() : m_ptr(0)
    {
    }
    bdReference(const bdReference &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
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
    ~bdReference()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
    T *operator->() const
    {
        return m_ptr;
    }
};

template <class T>
class bdLinkedList
{
public:
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    void insertAfter(void *const pos, const T &data);
};

class bdSequenceNumber
{
public:
    int m_value;

    bdSequenceNumber(const bdSequenceNumber &base, const unsigned int value, const unsigned int bits);
    bool operator>(const bdSequenceNumber &other) const;
};

class bdDataChunk : public bdReferencable
{
public:
    unsigned short FUN_562e00() const;
};

struct bdReceiveWindow_562c20
{
    int m_0;
    bdSequenceNumber m_last;
    bdLinkedList<bdReference<bdDataChunk> > m_chunks;

    bool FUN_562c20(bdReference<bdDataChunk> chunk);
};

bool bdReceiveWindow_562c20::FUN_562c20(bdReference<bdDataChunk> chunk)
{
    bdSequenceNumber seq(m_last, chunk->FUN_562e00(), 0x10);
    if (seq > m_last)
    {
        m_chunks.insertAfter(m_chunks.m_tail, chunk);
        m_last = seq;
    }
    return true;
}

// ---------------------------------------------------------------- message with a trailing field

class bdBitBuffer : public bdReferencable
{
public:
    bool FUN_527310(void *data, unsigned int &size);
};

struct Msg_52f870
{
    char pad0[0xc0];
    unsigned char m_c0[8];

    bool FUN_52f780(bdReference<bdBitBuffer> buffer);
    bool FUN_52f870(bdReference<bdBitBuffer> buffer);
};

bool Msg_52f870::FUN_52f870(bdReference<bdBitBuffer> buffer)
{
    bool ok = FUN_52f780(buffer);
    unsigned int size = 0;
    ok = ok && buffer->FUN_527310(m_c0, size);
    return ok;
}

// ---------------------------------------------------------------- unicast connection reset

class bdUnicastConnection
{
public:
    class bdControlChunkStore;
};

template <class T>
class bdQueue
{
public:
    bdLinkedList<T> m_list;

    T &peek();
    void dequeue();
};

struct Window_562d60
{
    int m_0;

    void FUN_562d60();
};

struct Window_563480
{
    int m_0;

    void FUN_563480();
};

struct Stopwatch_565af0
{
    int m_0;

    void FUN_565af0();
};

struct Clock_5242d0
{
    static Clock_5242d0 *FUN_5242d0();
    unsigned int FUN_525a30();
};

struct bdUnicastConnection_560170
{
    char pad0[0x64];
    int m_64;
    int m_68;
    Window_563480 m_6c;
    char pad70[0x80 - 0x70];
    Window_562d60 m_80;
    char pad84[0x94 - 0x84];
    bdQueue<bdUnicastConnection::bdControlChunkStore> m_controlChunks;
    Stopwatch_565af0 m_a0;
    char padA4[0xb0 - 0xa4];
    Stopwatch_565af0 m_b0;
    char padB4[0xc4 - 0xb4];
    unsigned int m_c4;
    int m_c8;
    char padCC[0xe0 - 0xcc];
    bool m_e0;
    char padE1[0xf8 - 0xe1];
    bool m_f8;
    char padF9[0x110 - 0xf9];
    bool m_110;
    char pad111[0x12c - 0x111];
    int m_12c;
    int m_130;

    void FUN_560170();
};

void bdUnicastConnection_560170::FUN_560170()
{
    m_68 = 0;
    m_64 = 0;
    while (m_controlChunks.m_list.m_size)
        m_controlChunks.dequeue();
    m_80.FUN_562d60();
    m_6c.FUN_563480();
    m_a0.FUN_565af0();
    m_b0.FUN_565af0();
    m_e0 = false;
    m_f8 = false;
    m_110 = false;
    m_c4 = Clock_5242d0::FUN_5242d0()->FUN_525a30();
    m_c8 = 0;
    m_12c = 0;
    m_130 = 0;
}

// ---------------------------------------------------------------- message with an id and a 64-bit field

class bdBitBuffer2 : public bdReferencable
{
public:
    bool FUN_4323a0(void *value);
    bool FUN_52b9f0(void *bits, const unsigned int numBits);
};

struct Msg_5284a0
{
    char pad0[0x28];
    unsigned char m_28[8];
    unsigned char m_30[8];

    bool FUN_52f0a0(bdReference<bdBitBuffer2> buffer);
    bool FUN_5284a0(bdReference<bdBitBuffer2> buffer);
};

bool Msg_5284a0::FUN_5284a0(bdReference<bdBitBuffer2> buffer)
{
    return FUN_52f0a0(buffer) && buffer->FUN_4323a0(m_28) && buffer->FUN_52b9f0(m_30, 0x40);
}

// ---------------------------------------------------------------- lazily created helper

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct X_52aba0 : bdMemory
{
    X_52aba0(void *owner);

    int m_0;
    int m_4;
};

struct C_5269b0
{
    int m_0;
    void *m_4;
    char pad8[0x10 - 8];
    int m_10;
    char pad14[0x24 - 0x14];
    X_52aba0 *m_24;

    void FUN_5269b0(const int value);
};

void C_5269b0::FUN_5269b0(const int value)
{
    if (!m_24)
        m_24 = new X_52aba0(m_4);
    m_10 = value;
}

// ---------------------------------------------------------------- take the next queued data chunk

struct bdSendWindow_562cc0
{
    int m_0[2];
    bdQueue<bdReference<bdDataChunk> > m_chunks;

    bdReference<bdDataChunk> FUN_562cc0();
};

bdReference<bdDataChunk> bdSendWindow_562cc0::FUN_562cc0()
{
    bdReference<bdDataChunk> chunk;
    if (m_chunks.m_list.m_size)
    {
        chunk = m_chunks.peek();
        m_chunks.dequeue();
    }
    return chunk;
}

// ---------------------------------------------------------------- read a byte and a flag

class bdBitBuffer3 : public bdReferencable
{
public:
    bool readDataType(const int type);
    bool FUN_523300(void *bits, const unsigned int numBits);
};

bool FUN_52e7f0(bdReference<bdBitBuffer3> buffer, unsigned int &value, bool &flag)
{
    unsigned char byte;
    const bool ok = buffer->readDataType(3) && buffer->FUN_523300(&byte, 8);
    value = byte;
    flag = false;
    return ok && buffer->readDataType(3) && buffer->FUN_523300(&flag, 8);
}

// ---------------------------------------------------------------- message base fields

class bdBitBuffer4 : public bdReferencable
{
public:
    bool readDataType(const int type);
    bool FUN_523300(void *bits, const unsigned int numBits);

    bool readUInt64(void *value)
    {
        const bool ok = readDataType(10) && FUN_523300(value, 0x40);
        return ok;
    }
    bool readUInt32(void *value)
    {
        const bool ok = readDataType(8) && FUN_523300(value, 0x20);
        return ok;
    }
};

struct Msg_52f0a0
{
    char pad0[0x10];
    unsigned __int64 m_10;
    unsigned __int64 m_18;
    unsigned int m_20;

    bool FUN_52f0a0(bdReference<bdBitBuffer4> buffer);
};

bool Msg_52f0a0::FUN_52f0a0(bdReference<bdBitBuffer4> buffer)
{
    if (!buffer->readUInt64(&m_10))
        return false;
    if (!buffer->readUInt64(&m_18))
        return false;
    return buffer->readUInt32(&m_20);
}
