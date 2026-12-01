// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare chunk constructors that take a counted reference by value.
#include "matching.h"

struct C_627ff8
{
    C_627ff8() : m_refCount(0)
    {
    }
    virtual ~C_627ff8();
    static void operator delete(void *p);

    int m_refCount;
};

template <class T>
class bdRefCopy
{
public:
    T *m_ptr;

    bdRefCopy(const bdRefCopy &other) : m_ptr(other.m_ptr)
    {
        if (m_ptr)
            ++m_ptr->m_refCount;
    }
    ~bdRefCopy()
    {
        T *p = m_ptr;
        if (p && --p->m_refCount == 0)
        {
            delete m_ptr;
            m_ptr = 0;
        }
    }
};

struct RefZ_563830
{
    void *m_ptr;

    RefZ_563830() : m_ptr(0)
    {
    }
};

struct D_564d20 : C_627ff8
{
    D_564d20(const int type);
    virtual ~D_564d20();
    static void operator delete(void *p);

    int m_type;
    int m_c;
};

struct C_563800 : D_564d20
{
    C_563800(const unsigned int tsn, bdRefCopy<C_627ff8> data, const int a, const int b);
    virtual ~C_563800();
    static void operator delete(void *p);

    unsigned int m_10;
    int m_14;
    RefZ_563830 m_18;
    bdRefCopy<C_627ff8> m_1c;
    int m_20;
    int m_24;
};

C_563800::C_563800(const unsigned int tsn, bdRefCopy<C_627ff8> data, const int a, const int b)
    : D_564d20(4), m_10(tsn), m_14(0), m_1c(data), m_20(a), m_24(b)
{
}

// ---------------------------------------------------------------- hand a reference to one or two listeners

struct Listener_569860
{
    virtual void vf0(bdRefCopy<C_627ff8> ref, const int arg);
    virtual void vf1(bdRefCopy<C_627ff8> ref);
};

struct C_569860
{
    int m_0[3];
    Listener_569860 *m_c;
    Listener_569860 *m_10;

    void FUN_569860(bdRefCopy<C_627ff8> ref);
    void FUN_5697d0(bdRefCopy<C_627ff8> ref, const int arg);
};

void C_569860::FUN_5697d0(bdRefCopy<C_627ff8> ref, const int arg)
{
    m_c->vf0(ref, arg);
    if (m_10)
        m_10->vf0(ref, arg);
}

void C_569860::FUN_569860(bdRefCopy<C_627ff8> ref)
{
    m_c->vf1(ref);
    if (m_10)
        m_10->vf1(ref);
}

// ---------------------------------------------------------------- connect result

struct Handler_52c560
{
    virtual void vf0();
    virtual void vf1();
    virtual void vf2(bdRefCopy<C_627ff8> ref, const int flags);
};

struct C_52c560
{
    int m_0;
    Handler_52c560 *m_4;
    int m_8[2];
    int m_status;
    bdRefCopy<C_627ff8> m_14;
    char pad18[0x4c - 0x18];
    int m_error;

    void FUN_52c560(bdRefCopy<C_627ff8> result);
};

void C_52c560::FUN_52c560(bdRefCopy<C_627ff8> result)
{
    if (result.m_ptr)
    {
        m_4->vf2(m_14, 0);
        m_status = 2;
    }
    else
    {
        m_status = 0;
        m_error = 0x6d;
    }
}

// ---------------------------------------------------------------- congestion window update

struct C_561c60
{
    char pad0[0x614];
    int m_614;
    int m_partialBytesAcked;
    int m_ssthresh;
    int m_cwnd;

    void FUN_561c60(bdRefCopy<C_627ff8> chunk, const unsigned int bytesAcked);
};

void C_561c60::FUN_561c60(bdRefCopy<C_627ff8> chunk, const unsigned int bytesAcked)
{
    if (m_614 >= m_cwnd)
    {
        if (m_cwnd <= m_ssthresh)
        {
            if (bytesAcked > 0x530)
                m_cwnd += 0x530;
            else
                m_cwnd += bytesAcked;
        }
        else
        {
            m_partialBytesAcked += bytesAcked;
            if (m_partialBytesAcked >= m_cwnd)
            {
                m_cwnd += 0x530;
                if (m_cwnd < m_partialBytesAcked)
                    m_partialBytesAcked -= m_cwnd;
                else
                    m_partialBytesAcked = 0;
            }
        }
    }
}

// ---------------------------------------------------------------- read two fields from a bit buffer

class bdBitBuffer
{
public:
    virtual ~bdBitBuffer();

    bool FUN_527310(void *data, unsigned int &size);

    int m_refCount;
};

struct C_527400
{
    int m_0;
    unsigned char m_4[8];
    unsigned char m_c[8];

    bool FUN_527400(unsigned int size, bdRefCopy<bdBitBuffer> buffer);
};

bool C_527400::FUN_527400(unsigned int size, bdRefCopy<bdBitBuffer> buffer)
{
    bool ok = true;
    if (size > 0)
        ok = buffer.m_ptr->FUN_527310(m_4, size) && buffer.m_ptr->FUN_527310(m_c, size);
    return ok;
}

// ---------------------------------------------------------------- address handle

struct A_524e80
{
    unsigned int m_address;
    unsigned short m_port;

    A_524e80();
    ~A_524e80();
};

struct Addr_5240c0
{
    unsigned char m_id[8];

    Addr_5240c0();
};

struct Clock_5673e0
{
    static Clock_5673e0 *FUN_5242d0();
    unsigned int FUN_525a30();
};

struct C_5673e0 : C_627ff8
{
    C_5673e0(bdRefCopy<C_627ff8> socket, const Addr_5240c0 &id);
    virtual ~C_5673e0();

    int m_status;
    A_524e80 m_addr;
    bdRefCopy<C_627ff8> m_socket;
    Addr_5240c0 m_id;
    unsigned int m_time;
};

C_5673e0::C_5673e0(bdRefCopy<C_627ff8> socket, const Addr_5240c0 &id) : m_status(1), m_socket(socket)
{
    m_id = id;
    m_time = Clock_5673e0::FUN_5242d0()->FUN_525a30();
}

// ---------------------------------------------------------------- stream pair with two bit buffers

struct C_627ff8r
{
    C_627ff8r() : m_refCount(0)
    {
    }
    virtual ~C_627ff8r();

    int releaseRef()
    {
        return --m_refCount;
    }

    int m_refCount;
};

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

class D_5236c0 : public C_627ff8r
{
public:
    D_5236c0(const unsigned int size, const bool typeChecked);
    D_5236c0(const void *bits, const unsigned int numBits, const bool typeChecked);
    virtual ~D_5236c0();
    static void *operator new(unsigned int size)
    {
        return bdMemory::operator new(size);
    }

    char m_data[0x1c];
};

template <class T>
class bdRefAssignR
{
public:
    T *m_ptr;

    bdRefAssignR() : m_ptr(0)
    {
    }
    ~bdRefAssignR();
    bdRefAssignR &operator=(T *p)
    {
        T *old = m_ptr;
        if (old && old->releaseRef() == 0)
            delete m_ptr;
        m_ptr = p;
        if (m_ptr)
            ++m_ptr->m_refCount;
        return *this;
    }
};

template <class T>
class bdRefAssignD
{
public:
    T *m_ptr;

    bdRefAssignD() : m_ptr(0)
    {
    }
    ~bdRefAssignD();
    bdRefAssignD &operator=(T *p)
    {
        T *old = m_ptr;
        if (old && --old->m_refCount == 0)
            delete m_ptr;
        m_ptr = p;
        if (m_ptr)
            ++m_ptr->m_refCount;
        return *this;
    }
};

struct D_55c970 : C_627ff8r
{
    D_55c970(const bool flag, const bool typeChecked);
    D_55c970(const bool flag, const void *sendData, const unsigned int sendSize, const bool typeChecked,
             const void *recvData, const unsigned int recvSize);
    virtual ~D_55c970();

    bool m_flag;
    bdRefAssignR<D_5236c0> m_c;
    bdRefAssignD<D_5236c0> m_10;
};

D_55c970::D_55c970(const bool flag, const bool typeChecked) : m_flag(flag)
{
    m_c = new D_5236c0(0, typeChecked);
    m_10 = new D_5236c0(0, typeChecked);
}

D_55c970::D_55c970(const bool flag, const void *sendData, const unsigned int sendSize, const bool typeChecked,
                   const void *recvData, const unsigned int recvSize)
    : m_flag(flag)
{
    m_c = new D_5236c0(sendData, sendSize * 8, typeChecked);
    m_10 = new D_5236c0(recvData, recvSize * 8, true);
}
