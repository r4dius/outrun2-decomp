// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Lazily created network singletons registered for shutdown.
#include "matching.h"

void *FUN_5231d0(unsigned int size);
void FUN_523200(void *p);

struct Calls_438c60
{
    void (**data)();
    int cap;
    int count;

    void FUN_567c10(int n);
    void push(void (*fn)())
    {
        if (count == cap)
            FUN_567c10(1);
        data[count] = fn;
        count++;
    }
};

struct Shutdown_438c60
{
    int f0;
    Calls_438c60 calls;
    char closed;

    void add(void (*fn)())
    {
        if (!closed)
            calls.push(fn);
    }
};

Shutdown_438c60 *FUN_438c60();

inline void add_shutdown(Shutdown_438c60 *s, void (*fn)())
{
    s->add(fn);
}

struct Svc_45ac10
{
    Svc_45ac10();
    static void *operator new(unsigned int size)
    {
        return FUN_5231d0(size);
    }
    static void operator delete(void *p)
    {
        FUN_523200(p);
    }

    char pad[0xc4];
};

extern Svc_45ac10 *g_85ded0;
void FUN_4586f0();

// NONMATCHING: the EXE keeps the shutdown callback in edi across FUN_438c60; ours folds the constant into the store
Svc_45ac10 *FUN_45ac10()
{
    if (!g_85ded0)
    {
        g_85ded0 = new Svc_45ac10;
        add_shutdown(FUN_438c60(), FUN_4586f0);
    }
    return g_85ded0;
}
KEEP_FUNCTION(FUN_45ac10)

struct Svc_438bc0
{
    Svc_438bc0();
    static void *operator new(unsigned int size)
    {
        return FUN_5231d0(size);
    }
    static void operator delete(void *p)
    {
        FUN_523200(p);
    }

    char pad[0x34];
};

extern Svc_438bc0 *g_85dec8;
void FUN_438cd0();

// NONMATCHING: the EXE keeps the shutdown callback in edi across FUN_438c60; ours folds the constant into the store
Svc_438bc0 *FUN_438bc0()
{
    if (!g_85dec8)
    {
        g_85dec8 = new Svc_438bc0;
        add_shutdown(FUN_438c60(), FUN_438cd0);
    }
    return g_85dec8;
}
KEEP_FUNCTION(FUN_438bc0)
