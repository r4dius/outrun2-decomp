// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare unicast connection constructor: windows, control chunk queue, timers, then a reset.
#include "matching.h"

struct C_55aae0
{
    C_55aae0();
    virtual ~C_55aae0();

    char pad4[0x64 - 4];
};

struct T_5634d0
{
    T_5634d0();
    virtual ~T_5634d0();

    int m_data[4];
};

struct T_562dd0
{
    T_562dd0();
    virtual ~T_562dd0();

    int m_data[4];
};

struct Queue_5602a0
{
    void *m_head;
    void *m_tail;
    unsigned int m_size;

    Queue_5602a0() : m_head(0), m_tail(0), m_size(0)
    {
    }
    ~Queue_5602a0();
};

struct Z_565b80
{
    __int64 m_start;
    __int64 m_elapsed;

    Z_565b80();
};

struct Timer_5602a0
{
    Z_565b80 m_watch;
    bool m_running;
};

struct C_627ff8
{
    virtual ~C_627ff8();

    int m_refCount;
};

template <class T>
class bdRefZ
{
public:
    T *m_ptr;

    bdRefZ() : m_ptr(0)
    {
    }
    ~bdRefZ();
};

struct D_560280 : C_55aae0
{
    D_560280();
    virtual ~D_560280();

    void FUN_560170();

    void *m_64;
    void *m_68;
    T_5634d0 m_6c;
    T_562dd0 m_80;
    Queue_5602a0 m_controlChunks;
    Z_565b80 m_a0;
    Z_565b80 m_b0;
    int m_c0;
    int m_c4;
    int m_c8;
    int m_cc;
    Timer_5602a0 m_d0;
    Timer_5602a0 m_e8;
    Timer_5602a0 m_100;
    Z_565b80 m_118;
    bdRefZ<C_627ff8> m_128;
};

D_560280::D_560280() : m_c0(0)
{
    FUN_560170();
}
