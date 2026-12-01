// flags: /O2 /Ob1 /Gy
// DemonWare constructors and destructors: connection chunks, packets, socket wrappers.
#include "matching.h"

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
    __declspec(dllexport) D_564d20(const int type);
    virtual ~D_564d20();
    static void operator delete(void *p);

    int m_type;
    int m_c;
};


#define BD_CHUNK1(name, type)                                                                          \
    struct name : D_564d20                                                                             \
    {                                                                                                  \
        __declspec(dllexport) name();                                                                  \
        virtual ~name();                                                                               \
        static void operator delete(void *p);                                                          \
                                                                                                       \
        int m_10;                                                                                      \
    };                                                                                                 \
                                                                                                       \
    name::name() : D_564d20(type), m_10(0)                                                             \
    {                                                                                                  \
    }

BD_CHUNK1(T_564210, 0xe)
BD_CHUNK1(T_564260, 6)
BD_CHUNK1(T_564300, 7)
BD_CHUNK1(T_564390, 9)
BD_CHUNK1(T_564420, 0xa)
BD_CHUNK1(T_564480, 0xb)

struct RefZ_562e10
{
    void *m_ptr;

    RefZ_562e10() : m_ptr(0)
    {
    }
};

struct C_562e10 : D_564d20
{
    __declspec(dllexport) C_562e10();
    virtual ~C_562e10();
    static void operator delete(void *p);

    RefZ_562e10 m_10;
    int m_14;
};

C_562e10::C_562e10() : D_564d20(2)
{
    m_14 = 0;
}

struct C_563800 : D_564d20
{
    __declspec(dllexport) C_563800();
    virtual ~C_563800();
    static void operator delete(void *p);

    int m_10;
    int m_14;
    RefZ_562e10 m_18;
    RefZ_562e10 m_1c;
    int m_20;
};

C_563800::C_563800() : D_564d20(4), m_14(0)
{
    m_20 = 0;
}

struct C_563ed0 : D_564d20
{
    __declspec(dllexport) C_563ed0();
    virtual ~C_563ed0();
    static void operator delete(void *p);

    int m_10;
    RefZ_562e10 m_14;
    RefZ_562e10 m_18;
};

C_563ed0::C_563ed0() : D_564d20(0xd), m_10(0)
{
}

struct Arr_564ed0
{
    void *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    Arr_564ed0() : m_data(0), m_capacity(0), m_size(0)
    {
    }
};

struct C_564ed0 : D_564d20
{
    __declspec(dllexport) C_564ed0();
    __declspec(dllexport) C_564ed0(const int a, const int b);
    virtual ~C_564ed0();
    static void operator delete(void *p);

    int m_10;
    unsigned short m_14;
    Arr_564ed0 m_18;
    int m_24;
};

C_564ed0::C_564ed0() : D_564d20(5), m_10(0), m_14(0)
{
    m_24 = 0;
}

C_564ed0::C_564ed0(const int a, const int b) : D_564d20(5), m_10(b)
{
    m_24 = a;
}

// ---------------------------------------------------------------- bdPacket

struct C_564610
{
    __declspec(dllexport) C_564610();
    __declspec(dllexport) C_564610(const int a, const int b);
    virtual ~C_564610();
    static void operator delete(void *p);

    int m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
};

C_564610::C_564610() : m_4(0), m_8(0), m_c(0), m_14(0), m_18(0), m_1c(0), m_20(0)
{
}

C_564610::C_564610(const int a, const int b)
{
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_14 = 0;
    m_18 = a;
    m_1c = b - 4;
    m_20 = 0;
}

// ---------------------------------------------------------------- chunk queues

class bdSequenceNumber
{
public:
    bdSequenceNumber(const int value);

    int m_value;
};

struct Q_55d1b0
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    Q_55d1b0() : m_head(0), m_tail(0), m_size(0)
    {
    }
    ~Q_55d1b0();
};

struct T_562dd0
{
    __declspec(dllexport) T_562dd0();
    virtual ~T_562dd0();
    static void operator delete(void *p);

    bdSequenceNumber m_4;
    Q_55d1b0 m_8;
};

T_562dd0::T_562dd0() : m_4(-1)
{
}

T_562dd0::~T_562dd0()
{
}

struct T_5634d0
{
    __declspec(dllexport) T_5634d0();
    virtual ~T_5634d0();
    static void operator delete(void *p);

    unsigned short m_4;
    Q_55d1b0 m_8;
};

T_5634d0::T_5634d0() : m_4(0)
{
}

T_5634d0::~T_5634d0()
{
}

// ---------------------------------------------------------------- socket wrappers

bool FUN_5667b0(int *handle);

struct C_5653f0
{
    __declspec(dllexport) C_5653f0();
    virtual ~C_5653f0()
    {
        FUN_5667b0(&m_handle);
    }
    static void operator delete(void *p);

    int m_handle;
};

C_5653f0::C_5653f0() : m_handle(-1)
{
}

struct C_565d30
{
    __declspec(dllexport) C_565d30();
    virtual ~C_565d30()
    {
    }
    static void operator delete(void *p);

    int m_handle;
};

C_565d30::C_565d30() : m_handle(-1)
{
}

struct C_565b90
{
    __declspec(dllexport) C_565b90();
    virtual ~C_565b90()
    {
    }
    static void operator delete(void *p);

    bool m_4;
};

C_565b90::C_565b90() : m_4(false)
{
}

#pragma inline_depth(0)

void matching_dtor_dw_5653f0(C_5653f0 *p)
{
    p->C_5653f0::~C_5653f0();
}

void matching_dtor_dw_565d30(C_565d30 *p)
{
    p->C_565d30::~C_565d30();
}

void matching_dtor_dw_565b90(C_565b90 *p)
{
    p->C_565b90::~C_565b90();
}

#pragma inline_depth()
