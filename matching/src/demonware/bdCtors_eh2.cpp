// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare remote task results holding a security id (constructed, then cleared).
#include "matching.h"
#include <string.h>

struct C_627ff8
{
    C_627ff8() : m_refCount(0)
    {
    }
    virtual ~C_627ff8();
    static void operator delete(void *p);

    int m_refCount;
};

struct D_52f080 : C_627ff8
{
    D_52f080(const unsigned char type);
    virtual ~D_52f080();
    static void operator delete(void *p);

    unsigned char m_type;
    char pad9[7];
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
};

struct Addr_5240c0
{
    Addr_5240c0();

    unsigned int m_0;
    unsigned int m_4;
};

struct Name_52f190
{
    char m_data[64];

    Name_52f190()
    {
        memset(m_data, 0, sizeof(m_data));
    }
};

struct Sec_52f190 : Addr_5240c0
{
    Sec_52f190()
    {
        memset(this, 0, sizeof(*this));
    }
};

struct N_52f190 : D_52f080
{
    N_52f190();
    virtual ~N_52f190();
    static void operator delete(void *p);

    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    Name_52f190 m_30;
    char pad70[8];
    Sec_52f190 m_78;
};

N_52f190::N_52f190() : D_52f080(5), m_28(0), m_2c(0)
{
}

struct N_52f6d0 : D_52f080
{
    N_52f6d0();
    virtual ~N_52f6d0();
    static void operator delete(void *p);

    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    Name_52f190 m_30;
    int m_70;
    int m_74;
    Name_52f190 m_78;
    int m_b8;
    int m_bc;
    Sec_52f190 m_c0;
};

N_52f6d0::N_52f6d0() : D_52f080(0x13), m_28(0), m_2c(0), m_70(0), m_74(0), m_b8(0), m_bc(0)
{
}

// ---------------------------------------------------------------- socket with an address and a stopwatch

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct A_524e80
{
    A_524e80();
    A_524e80(const A_524e80 &other);

    I_524cf0 m_address;
    unsigned short m_port;
};

struct Stopwatch_5357f0
{
    unsigned __int64 m_start;
    unsigned __int64 m_stop;

    Stopwatch_5357f0 *FUN_565b80();

    Stopwatch_5357f0()
    {
        FUN_565b80();
    }
};

struct I_5358d0
{
    virtual void f0();
};

struct T_5358d0 : I_5358d0
{
    T_5358d0(const int socket, const A_524e80 &addr);
    virtual ~T_5358d0();
    static void operator delete(void *p);

    int m_4;
    int m_8;
    A_524e80 m_c;
    A_524e80 m_14;
    bool m_1c;
    bool m_1d;
    Stopwatch_5357f0 m_20;
};

T_5358d0::T_5358d0(const int socket, const A_524e80 &addr) : m_8(socket), m_c(addr), m_1c(false), m_1d(false)
{
}
