// flags: /O2 /Ob1 /Gy
// DemonWare DTLS packet constructors (their base constructor keeps every register, so they are
// compiled outside link-time code generation like the original library).
#include "matching.h"
#include <string.h>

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

struct T_60d2e4 : H_56f580
{
    T_60d2e4();
    T_60d2e4(const unsigned short vtag, const int value);
    virtual ~T_60d2e4();
    static void operator delete(void *p);

    int m_c;
};

T_60d2e4::T_60d2e4()
{
}

T_60d2e4::T_60d2e4(const unsigned short vtag, const int value) : H_56f580(5, vtag, 0), m_c(value)
{
}

struct T_60d2ec : H_56f580
{
    T_60d2ec();
    T_60d2ec(const unsigned short error);
    virtual ~T_60d2ec();
    static void operator delete(void *p);

    unsigned short m_c;
};

T_60d2ec::T_60d2ec()
{
}

T_60d2ec::T_60d2ec(const unsigned short error) : H_56f580(1, 0, 0), m_c(error)
{
}

struct Cookie_60d2f4
{
    int m_data[0x23];
};

struct T_60d2f4 : H_56f580
{
    T_60d2f4();
    T_60d2f4(const unsigned short vtag, const Cookie_60d2f4 &cookie);
    virtual ~T_60d2f4();
    static void operator delete(void *p);

    Cookie_60d2f4 m_cookie;
};

T_60d2f4::T_60d2f4()
{
}

T_60d2f4::T_60d2f4(const unsigned short vtag, const Cookie_60d2f4 &cookie) : H_56f580(4, vtag, 0), m_cookie(cookie)
{
}

struct T_60d2fc : H_56f580
{
    T_60d2fc();
    T_60d2fc(const unsigned short vtag, const unsigned short counter);
    virtual ~T_60d2fc();
    static void operator delete(void *p);
};

T_60d2fc::T_60d2fc()
{
}

T_60d2fc::T_60d2fc(const unsigned short vtag, const unsigned short counter) : H_56f580(6, vtag, counter)
{
}

struct A_524e80
{
    A_524e80();
    A_524e80(const A_524e80 &other);
    ~A_524e80();

    unsigned int m_address;
    unsigned short m_port;
};

struct T_56bed0 : H_56f580
{
    T_56bed0();
    T_56bed0(const T_56bed0 &other);
    T_56bed0(const unsigned short vtag, const unsigned short a, const unsigned short b, const unsigned short c,
             const unsigned short d, const unsigned short e, const unsigned int tag, const A_524e80 &addr);
    virtual ~T_56bed0();
    static void operator delete(void *p);

    unsigned int m_c;
    unsigned int m_10;
    unsigned short m_14;
    unsigned short m_16;
    unsigned short m_18;
    unsigned short m_1a;
    unsigned short m_1c;
    A_524e80 m_addr;
};

T_56bed0::T_56bed0()
{
}

T_56bed0::T_56bed0(const T_56bed0 &other)
    : H_56f580(other), m_c(other.m_c), m_10(other.m_10), m_14(other.m_14), m_16(other.m_16), m_18(other.m_18),
      m_1a(other.m_1a), m_1c(other.m_1c), m_addr(other.m_addr)
{
}

T_56bed0::T_56bed0(const unsigned short vtag, const unsigned short a, const unsigned short b, const unsigned short c,
                   const unsigned short d, const unsigned short e, const unsigned int tag, const A_524e80 &addr)
    : H_56f580(2, vtag, 0), m_c(tag), m_14(a), m_16(b), m_18(c), m_1a(d), m_1c(e), m_addr(addr)
{
}

struct Key_570a30
{
    unsigned char m_data[0x19];
};

struct Secret_570a30
{
    unsigned char m_data[8];

    Secret_570a30()
    {
    }
    Secret_570a30(const Secret_570a30 &other)
    {
        memcpy(m_data, other.m_data, sizeof(m_data));
    }
};

struct Cookie_570a30
{
    unsigned char m_data[0x8c];
};

struct T_570a10 : H_56f580
{
    T_570a10();
    T_570a10(const unsigned short vtag, const T_56bed0 &init, const Key_570a30 &key, const Secret_570a30 &secret,
             const Cookie_570a30 &cookie);
    virtual ~T_570a10();
    static void operator delete(void *p);

    T_56bed0 m_init;
    Key_570a30 m_34;
    Secret_570a30 m_4d;
    Cookie_570a30 m_55;
};

T_570a10::T_570a10()
{
}

T_570a10::T_570a10(const unsigned short vtag, const T_56bed0 &init, const Key_570a30 &key, const Secret_570a30 &secret,
                   const Cookie_570a30 &cookie)
    : H_56f580(3, vtag, 0), m_init(init), m_34(key), m_4d(secret), m_55(cookie)
{
}
