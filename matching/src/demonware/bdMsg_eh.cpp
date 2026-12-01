// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare task result that owns a buffer of the requested size (shared with the game's
// identical message class).
#include "matching.h"
#include <string.h>

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct T_52f960
{
    T_52f960();
    virtual ~T_52f960();
    static void operator delete(void *p);

    int m_refCount;
    char pad8[0xa8 - 8];
    unsigned int m_size;
};

struct Msg_4375d0 : T_52f960
{
    Msg_4375d0(int size);
    virtual ~Msg_4375d0();

    int m_ac;
    void *m_buffer;
    bool m_ownsBuffer;
};

Msg_4375d0::Msg_4375d0(int size)
{
    m_buffer = 0;
    m_size = size;
    if (size)
    {
        m_buffer = bdMemory::operator new(size);
        m_ownsBuffer = true;
    }
}

// ---------------------------------------------------------------- message with two cleared address blocks

struct C_5272b0
{
    C_5272b0();
    virtual ~C_5272b0();
    static void operator delete(void *p);
};

struct Addr_5240c0
{
    int m_0;
    int m_4;

    Addr_5240c0();

    void clear()
    {
        m_0 = 0;
        m_4 = 0;
    }
};

struct Addr_524120
{
    int m_0;
    int m_4;
    int m_8;
    int m_c;

    Addr_524120();

    void clear()
    {
        m_0 = 0;
        m_4 = 0;
        m_8 = 0;
        m_c = 0;
    }
};

struct Msg_m3gge : C_5272b0
{
    Msg_m3gge();
    virtual ~Msg_m3gge();

    Addr_5240c0 m_4;
    Addr_524120 m_c;
};

Msg_m3gge::Msg_m3gge()
{
    memset(&m_4, 0, sizeof(m_4));
    memset(&m_c, 0, sizeof(m_c));
}

// ---------------------------------------------------------------- message holding a fresh common address

struct Base_5eb7b8
{
    Base_5eb7b8();
    virtual ~Base_5eb7b8();
    static void operator delete(void *p);
};

struct C_524810
{
    C_524810();
    virtual ~C_524810();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    int m_refCount;
    char pad8[0x28 - 8];
};

template <class T>
class bdRefPtr
{
public:
    T *m_ptr;

    bdRefPtr() : m_ptr(0)
    {
    }
    ~bdRefPtr();
    bdRefPtr &operator=(T *p)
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

struct C_5eb5d0 : Base_5eb7b8
{
    C_5eb5d0();
    virtual ~C_5eb5d0();

    Addr_5240c0 m_4;
    Addr_524120 m_c;
    bdRefPtr<C_524810> m_addr;
    bool m_20;
    bool m_21;
    bool m_22;
    bool m_23;
};

C_5eb5d0::C_5eb5d0() : m_20(false), m_21(false), m_22(false), m_23(false)
{
    m_addr = new C_524810;
}
