// flags: /O2 /Ob1 /Gy
// DemonWare DTLS packet header constructors (kept apart from the derived constructors that call them).
#include "matching.h"

struct H_56f580
{
    H_56f580();
    H_56f580(const unsigned char type, const unsigned short vtag, const unsigned short counter);
    virtual ~H_56f580();
    static void operator delete(void *p);

    unsigned char m_type;
    unsigned char m_version;
    unsigned short m_vtag;
    unsigned short m_counter;
};

H_56f580::H_56f580()
{
}

H_56f580::H_56f580(const unsigned char type, const unsigned short vtag, const unsigned short counter)
{
    m_vtag = vtag;
    m_version = 2;
    m_counter = counter;
    m_type = type;
}

// ---------------------------------------------------------------- bdChunk

struct C_627ff8
{
    C_627ff8() : m_refCount(0)
    {
    }
    virtual ~C_627ff8();
    static void operator delete(void *p);

    int m_refCount;
};

struct D_564d20 : C_627ff8
{
    D_564d20(const int type);
    virtual ~D_564d20();
    static void operator delete(void *p);

    int m_type;
    int m_c;
};

D_564d20::D_564d20(const int type) : m_type(type)
{
}
