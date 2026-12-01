// flags: /O2 /Ob1 /GL /Gy
// DemonWare constructors: remote task results (a type byte, then zeroed fields and a name buffer).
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
    __declspec(dllexport) D_52f080(const unsigned char type);
    virtual ~D_52f080();
    static void operator delete(void *p);

    unsigned char m_type;
    char pad9[7];
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
};

D_52f080::D_52f080(const unsigned char type) : m_type(type), m_10(0), m_14(0), m_18(0), m_1c(0)
{
}

#define BD_TASK_RESULT(name, type)                                                                     \
    struct name : D_52f080                                                                             \
    {                                                                                                  \
        __declspec(dllexport) name();                                                                  \
        virtual ~name();                                                                               \
        static void operator delete(void *p);                                                          \
                                                                                                       \
        int m_20;                                                                                      \
        int m_24;                                                                                      \
        int m_28;                                                                                      \
        int m_2c;                                                                                      \
        char m_30[64];                                                                                 \
    };                                                                                                 \
                                                                                                       \
    name::name() : D_52f080(type), m_28(0), m_2c(0)                                                    \
    {                                                                                                  \
        memset(m_30, 0, sizeof(m_30));                                                                 \
    }

BD_TASK_RESULT(T_528540, 1)
BD_TASK_RESULT(T_528600, 2)
BD_TASK_RESULT(T_5286c0, 3)
BD_TASK_RESULT(T_528780, 4)
BD_TASK_RESULT(C_528870, 6)
BD_TASK_RESULT(T_528a10, 7)
BD_TASK_RESULT(T_528b30, 9)
BD_TASK_RESULT(T_528bf0, 10)
BD_TASK_RESULT(T_528cb0, 11)
BD_TASK_RESULT(T_528d70, 12)

struct C_52f400 : D_52f080
{
    __declspec(dllexport) C_52f400();
    virtual ~C_52f400();
    static void operator delete(void *p);

    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    char m_30[64];
    char pad70[8];
    int m_78;
};

C_52f400::C_52f400() : D_52f080(8), m_28(0), m_2c(0)
{
    memset(m_30, 0, sizeof(m_30));
    m_78 = 0;
}

#define BD_TASK_RESULT2(name, type)                                                                    \
    struct name : D_52f080                                                                             \
    {                                                                                                  \
        __declspec(dllexport) name();                                                                  \
        virtual ~name();                                                                               \
        static void operator delete(void *p);                                                          \
                                                                                                       \
        int m_20;                                                                                      \
        int m_24;                                                                                      \
        int m_28;                                                                                      \
        int m_2c;                                                                                      \
        char m_30[64];                                                                                 \
        int m_70;                                                                                      \
        int m_74;                                                                                      \
        char m_78[64];                                                                                 \
        int m_b8;                                                                                      \
        int m_bc;                                                                                      \
    };                                                                                                 \
                                                                                                       \
    name::name() : D_52f080(type), m_28(0), m_2c(0), m_70(0), m_74(0), m_b8(0), m_bc(0)                \
    {                                                                                                  \
        memset(m_30, 0, sizeof(m_30));                                                                 \
        memset(m_78, 0, sizeof(m_78));                                                                 \
    }

BD_TASK_RESULT2(T_528e50, 0xd)
BD_TASK_RESULT2(T_528f30, 0xe)
BD_TASK_RESULT2(T_529010, 0xf)
BD_TASK_RESULT2(T_5290f0, 0x10)
BD_TASK_RESULT2(T_5291d0, 0x11)
BD_TASK_RESULT2(T_5293a0, 0x12)
BD_TASK_RESULT2(T_5294e0, 0x14)
BD_TASK_RESULT2(T_5295c0, 0x15)
BD_TASK_RESULT2(T_5296a0, 0x18)
BD_TASK_RESULT2(T_529780, 0x19)
BD_TASK_RESULT2(T_529860, 0x1a)
BD_TASK_RESULT2(T_529940, 0x1b)
BD_TASK_RESULT2(T_529a20, 0x1c)
BD_TASK_RESULT2(T_529d70, 0x16)
BD_TASK_RESULT2(T_52a050, 0x17)
