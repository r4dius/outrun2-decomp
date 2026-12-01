// flags: /O2 /Ob1 /Gy
// DemonWare helpers of 60-80 bytes without a funcsig (reference getters, connection state,
// arrays, trees, bit buffer strings, task message lookup), named by address.
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
    static void *__cdecl FUN_523210(void *p, unsigned int size);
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

// ---------------------------------------------------------------- reference getters with a result

struct S_566f00
{
    bdReference<bdReferencable> m_0;

    bool FUN_566f00(bdReference<bdReferencable> &out) const;
};

bool S_566f00::FUN_566f00(bdReference<bdReferencable> &out) const
{
    out = m_0;
    return m_0.m_ptr != 0;
}

struct S_563960
{
    char pad0[0x14];
    bdReference<bdReferencable> m_14;
    bdReference<bdReferencable> m_18;

    bool FUN_563960(bdReference<bdReferencable> &out) const;
    bool FUN_564010(bdReference<bdReferencable> &out) const;
};

bool S_563960::FUN_563960(bdReference<bdReferencable> &out) const
{
    if (m_18.m_ptr)
        out = m_18;
    return m_18.m_ptr != 0;
}

bool S_563960::FUN_564010(bdReference<bdReferencable> &out) const
{
    if (m_14.m_ptr)
        out = m_14;
    return m_14.m_ptr != 0;
}

bool (S_566f00::*keep_dw_s6_0)(bdReference<bdReferencable> &) const = &S_566f00::FUN_566f00;
bool (S_563960::*keep_dw_s6_1)(bdReference<bdReferencable> &) const = &S_563960::FUN_563960;
bool (S_563960::*keep_dw_s6_2)(bdReference<bdReferencable> &) const = &S_563960::FUN_564010;

// ---------------------------------------------------------------- bdUnicastConnection::close / connect

struct bdStopwatch_55f160
{
    int m_data[4];

    void FUN_565af0();
};

struct bdSocketLike_55c600
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual int connect(void *addr);
};

struct bdAddrHolder_55c600
{
    void *FUN_56f230();
};

struct bdUnicastConnection_55f160
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void close();

    char pad4[0xc0 - 4];
    int m_state;
    char padc4[0x118 - 0xc4];
    bdStopwatch_55f160 m_shutdownTimer;

    void FUN_55eee0();
    void FUN_55f160();
};

void bdUnicastConnection_55f160::FUN_55f160()
{
    if (m_state > 0)
    {
        if (m_state <= 2)
            close();
        else if (m_state == 3)
        {
            m_state = 4;
            m_shutdownTimer.FUN_565af0();
            FUN_55eee0();
        }
    }
}

struct bdStreamConnection_55c600
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void close();

    bdAddrHolder_55c600 *m_addr;
    char pad8[0x60 - 8];
    int m_state;
    char pad64[0x70 - 0x64];
    bdSocketLike_55c600 m_socket;

    void FUN_55b620(const bool connected);
    bool FUN_55c600();
};

bool bdStreamConnection_55c600::FUN_55c600()
{
    m_state = 1;
    int status = m_socket.connect(m_addr->FUN_56f230());
    if (status == -2)
        return true;
    if (status == 1)
    {
        m_state = 2;
        FUN_55b620(true);
        return true;
    }
    close();
    return false;
}

void (bdUnicastConnection_55f160::*keep_dw_s6_3)() = &bdUnicastConnection_55f160::FUN_55f160;
bool (bdStreamConnection_55c600::*keep_dw_s6_4)() = &bdStreamConnection_55c600::FUN_55c600;

// ---------------------------------------------------------------- bdAddr::toString

int FUN_432360(char *buffer, unsigned int size, const char *format, ...);

struct bdInetAddr_525000
{
    unsigned int m_addr;

    unsigned int FUN_524d70(char *buffer, const unsigned int size) const;
};

struct bdAddr_525000
{
    bdInetAddr_525000 m_address;
    unsigned short m_port;

    unsigned int FUN_525000(char *buffer, const unsigned int size) const;
};

unsigned int bdAddr_525000::FUN_525000(char *buffer, const unsigned int size) const
{
    const unsigned int length = m_address.FUN_524d70(buffer, size);
    const unsigned int remaining = length > size ? 0 : size - length;
    return length + FUN_432360(buffer + length, remaining, ":%u", m_port);
}

unsigned int (bdAddr_525000::*keep_dw_s6_5)(char *, const unsigned int) const = &bdAddr_525000::FUN_525000;

// ---------------------------------------------------------------- red-black tree node release

struct bdRef_5302e0
{
    void *m_ptr;

    void FUN_55e5d0();
};

struct bdTreeNode_5302e0
{
    bdRef_5302e0 m_data;
    bdTreeNode_5302e0 *m_left;
    bdTreeNode_5302e0 *m_right;
};

struct bdTree_5302e0
{
    int m_0;
    bdTreeNode_5302e0 m_nil;
    char pad10[4];
    unsigned int m_size;

    void FUN_5302e0(bdTreeNode_5302e0 *node);
};

void bdTree_5302e0::FUN_5302e0(bdTreeNode_5302e0 *node)
{
    if (node != &m_nil)
    {
        FUN_5302e0(node->m_left);
        FUN_5302e0(node->m_right);
        node->m_data.FUN_55e5d0();
        bdMemory::operator delete(node);
        m_size--;
    }
}

void (bdTree_5302e0::*keep_dw_s6_6)(bdTreeNode_5302e0 *) = &bdTree_5302e0::FUN_5302e0;

// ---------------------------------------------------------------- lobby message lookup

class bdLobbyMessage : public bdReferencable
{
public:
    char pad8[0x18 - 8];
    int m_18;
    int m_1c;
};

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    T &operator[](const unsigned int i);
};

struct bdMessageList_529b00
{
    char pad0[8];
    bdArray<bdReference<bdLobbyMessage> > m_messages;

    bool FUN_529b00(const int a, const int b);
};

bool bdMessageList_529b00::FUN_529b00(const int a, const int b)
{
    for (unsigned int i = 0; i < m_messages.m_size; i++)
    {
        bdLobbyMessage *m = m_messages[i].m_ptr;
        if (m->m_18 == a && m->m_1c == b)
            return false;
    }
    return true;
}

bool (bdMessageList_529b00::*keep_dw_s6_7)(const int, const int) = &bdMessageList_529b00::FUN_529b00;

// ---------------------------------------------------------------- chunk with a flags byte and a value

struct bdChunk_563560
{
    int m_vtable;
    int m_refCount;
    int m_type;
    int m_c;
    unsigned int m_10;
    unsigned char m_flags;

    unsigned int FUN_564d40(unsigned char *data, const unsigned int size) const;
    unsigned int FUN_563560(unsigned char *data, const unsigned int size) const;
};

unsigned int bdChunk_563560::FUN_563560(unsigned char *data, const unsigned int size) const
{
    unsigned int offset = 0;
    if (size >= 0x1d)
    {
        offset = FUN_564d40(data, size);
        data[offset] = m_flags;
        offset++;
        unsigned int length = 0;
        memcpy(&data[offset], &length, 2);
        offset += 2;
        memcpy(&data[offset], &m_10, 4);
        offset += 4;
    }
    return offset;
}

unsigned int (bdChunk_563560::*keep_dw_s6_8)(unsigned char *, const unsigned int) const = &bdChunk_563560::FUN_563560;

// ---------------------------------------------------------------- bdFastArray<T>::decreaseCapacity

struct Elem64_56de50
{
    int m_data[16];
};

struct bdFastArray64_56de50
{
    Elem64_56de50 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_56de50(const unsigned int n);
};

void bdFastArray64_56de50::FUN_56de50(const unsigned int n)
{
    const unsigned int capacity = m_capacity;
    if (capacity > m_size * 4)
    {
        unsigned int dec = n > capacity - m_size ? capacity - m_size : n;
        dec = dec > capacity / 2 ? dec : capacity / 2;
        m_capacity -= dec;
        m_data = (Elem64_56de50 *)bdMemory::FUN_523210(m_data, m_capacity * sizeof(Elem64_56de50));
    }
}

struct bdFastArray4_530090
{
    void **m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    void FUN_530090(const unsigned int n);
};

void bdFastArray4_530090::FUN_530090(const unsigned int n)
{
    const unsigned int capacity = m_capacity;
    if (capacity > m_size * 4)
    {
        unsigned int dec = n > capacity - m_size ? capacity - m_size : n;
        dec = dec > capacity / 2 ? dec : capacity / 2;
        m_capacity -= dec;
        void **data = m_data;
        m_data = (void **)bdMemory::FUN_523210(data, m_capacity * sizeof(void *));
    }
}

void (bdFastArray64_56de50::*keep_dw_s6_9)(const unsigned int) = &bdFastArray64_56de50::FUN_56de50;
void (bdFastArray4_530090::*keep_dw_s6_10)(const unsigned int) = &bdFastArray4_530090::FUN_530090;

// ---------------------------------------------------------------- bdBitBuffer strings and words

class bdBitBuffer
{
public:
    bool FUN_523580(const int type);
    unsigned char FUN_523300(void *bits, const unsigned int numBits);
    void FUN_523cd0(const int type);
    void FUN_5236e0(const void *bits, const unsigned int numBits);

    bool FUN_52b9f0(char *s, const unsigned int maxLength);

    void writeUInt32(const unsigned int v)
    {
        FUN_523cd0(7);
        FUN_5236e0(&v, 32);
    }
};

bool bdBitBuffer::FUN_52b9f0(char *s, const unsigned int maxLength)
{
    bool ok = FUN_523580(0x10);
    if (ok)
    {
        unsigned int i = 0;
        do
        {
            ok = FUN_523300(&s[i], 8) != 0;
            i++;
        } while (ok && s[i - 1] && i < maxLength);
    }
    return ok;
}

struct bdPair_527d70
{
    int m_0;
    unsigned int m_a;
    unsigned int m_b;

    void FUN_527d70(bdBitBuffer &buffer) const;
};

void bdPair_527d70::FUN_527d70(bdBitBuffer &buffer) const
{
    buffer.writeUInt32(m_a);
    buffer.writeUInt32(m_b);
}

bool (bdBitBuffer::*keep_dw_s6_11)(char *, const unsigned int) = &bdBitBuffer::FUN_52b9f0;
void (bdPair_527d70::*keep_dw_s6_12)(bdBitBuffer &) const = &bdPair_527d70::FUN_527d70;

// ---------------------------------------------------------------- reference + flags assignment

struct bdRefFlags_561970
{
    bdReference<bdReferencable> m_ref;
    int m_4;
    unsigned char m_8;
    unsigned char m_9;
    unsigned char m_a;

    bdRefFlags_561970 &FUN_561970(const bdRefFlags_561970 &other);
};

bdRefFlags_561970 &bdRefFlags_561970::FUN_561970(const bdRefFlags_561970 &other)
{
    m_ref = other.m_ref;
    m_4 = other.m_4;
    m_8 = other.m_8;
    m_9 = other.m_9;
    m_a = other.m_a;
    return *this;
}

bdRefFlags_561970 &(bdRefFlags_561970::*keep_dw_s6_13)(const bdRefFlags_561970 &) = &bdRefFlags_561970::FUN_561970;
