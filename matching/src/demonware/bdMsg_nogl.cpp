// flags: /O2 /Ob1 /Gy
// DemonWare small message objects: the (kind, id) message header and a zeroed three-field object,
// both built on out-of-line base constructors.
#include "matching.h"

struct Base_5eb7b8
{
    Base_5eb7b8();
    virtual ~Base_5eb7b8();
    static void operator delete(void *p);
};

struct Msg_433760 : Base_5eb7b8
{
    Msg_433760(int kind, int id);

    int m_kind;
    int m_id;
};

Msg_433760::Msg_433760(int kind, int id) : m_kind(kind), m_id(id)
{
}

struct C_5272b0
{
    C_5272b0();
    virtual ~C_5272b0();
    static void operator delete(void *p);
};

struct Arr_527f60
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    Arr_527f60() : m_data(0), m_capacity(0), m_size(0)
    {
    }
};

struct C_527f60 : C_5272b0
{
    C_527f60();

    Arr_527f60 m_array;
};

C_527f60::C_527f60()
{
}

struct B_527b20 : Base_5eb7b8
{
    B_527b20();
    virtual ~B_527b20();

    int m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
};

B_527b20::B_527b20() : m_8(0), m_c(0), m_10(0), m_14(0), m_18(0), m_1c(0)
{
}

struct C_527b20 : Base_5eb7b8
{
    C_527b20(const void *data, int size);
    virtual ~C_527b20();

    int m_4;
    int m_8;
    int m_c;
    const void *m_data;
    int m_size;
    int m_18;
    int m_1c;
};

C_527b20::C_527b20(const void *data, int size) : m_8(0), m_c(0), m_data(data), m_size(size), m_18(0), m_1c(0)
{
}

struct C_526e50
{
    C_526e50();
    virtual ~C_526e50();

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
};

C_526e50::C_526e50()
{
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    m_2c = 0;
    m_30 = 0;
}

struct Z_565b80
{
    int m_0;
    int m_4;
    int m_8;
    int m_c;

    Z_565b80();
};

Z_565b80::Z_565b80() : m_0(0), m_4(0), m_8(0), m_c(0)
{
}
