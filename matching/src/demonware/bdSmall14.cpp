// flags: /O2 /Ob1 /Gy
// DemonWare small constructors and helpers without a funcsig: task result base constructor, thread
// wrapper start, named by address.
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

struct T_52f960 : C_627ff8
{
    T_52f960();
    virtual ~T_52f960();
    static void operator delete(void *p);

    int m_8;
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28[32];
    int m_a8;
};

T_52f960::T_52f960() : m_8(0), m_c(0), m_10(0), m_14(0), m_18(2), m_1c(2), m_20(0), m_24(0), m_a8(0)
{
    memset(m_28, 0, sizeof(m_28));
}

// ---------------------------------------------------------------- thread wrapper

bool FUN_566730(void *start, void *handle, void *&id, int priority, unsigned int stackSize, int flags);
unsigned long __stdcall FUN_565bf0(void *param);

struct ThreadHandle_565c10
{
    void *m_handle;
    void *m_arg;

    ThreadHandle_565c10() : m_handle(0), m_arg(0)
    {
    }
};

struct Thread_565c10
{
    void *m_func;
    ThreadHandle_565c10 m_4;
    Thread_565c10 *m_self;
    void *m_id;
    bool m_running;

    Thread_565c10(void *func, const int priority, const unsigned int stackSize);
};

Thread_565c10::Thread_565c10(void *func, const int priority, const unsigned int stackSize)
{
    m_func = func;
    m_4.m_arg = func;
    m_running = false;
    m_self = this;
    FUN_566730((void *)&FUN_565bf0, &m_4, m_id, priority, stackSize, 0);
}

// ---------------------------------------------------------------- thread start with a copied argument

void *FUN_5231d0(unsigned int size);
bool FUN_566760(void *thread, void *args, const unsigned int argsSize);

struct Runnable_565c50
{
    void FUN_565bc0();
};

struct Thread_565c50
{
    Runnable_565c50 *m_runnable;
    void *m_args;
    unsigned int m_argsSize;
    int m_c;
    void *m_handle;
    bool m_running;

    bool FUN_565c50(const void *args, const unsigned int size);
};

bool Thread_565c50::FUN_565c50(const void *args, const unsigned int size)
{
    if (!m_runnable || m_running)
        return false;
    if (args)
    {
        m_args = FUN_5231d0(size);
        memcpy(m_args, args, size);
    }
    else
        m_args = 0;
    m_running = true;
    m_runnable->FUN_565bc0();
    return FUN_566760(m_handle, &m_args, 0xc);
}
