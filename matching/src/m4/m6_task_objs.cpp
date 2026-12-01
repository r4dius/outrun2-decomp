// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Task objects built by static initializers.
#include "matching.h"
#include <new>

struct B_48f910
{
    B_48f910();
    virtual ~B_48f910()
    {
    }

    int f4;
    int f8;
    int fc;
    int f10;
};

struct Counted_438d80
{
    virtual ~Counted_438d80();
    int refs;
};

template <class T>
struct Ref_438d80
{
    T *p;

    Ref_438d80()
    {
        p = 0;
    }
    ~Ref_438d80()
    {
        T *q = p;
        if (q && --q->refs == 0)
        {
            delete p;
            p = 0;
        }
    }
};

struct C_438d80 : B_48f910
{
    char pad14[0x48 - 0x14];
    Ref_438d80<Counted_438d80> ref;
    int f4c;
    int f50;
    char b54;

    C_438d80();
};

C_438d80::C_438d80()
{
    f50 = 0;
    b54 = 0;
}

extern char g_98ab70_raw[];

void matching_init_98ab70()
{
    new (g_98ab70_raw) C_438d80;
}

void matching_fini_98ab70()
{
    ((C_438d80 *)g_98ab70_raw)->C_438d80::~C_438d80();
}

struct D_437e50 : B_48f910
{
};

extern char g_988db4_raw[];

void matching_init_988db4_m6()
{
    new (g_988db4_raw) D_437e50;
}

void matching_fini_988db4()
{
    ((D_437e50 *)g_988db4_raw)->D_437e50::~D_437e50();
}

struct Counted_4380a0
{
    virtual ~Counted_4380a0();
    int refs;

    int release()
    {
        return --refs;
    }
};

template <class T>
struct Ref_4380a0
{
    T *p;

    Ref_4380a0()
    {
        p = 0;
    }
    ~Ref_4380a0()
    {
        if (p && p->release() == 0)
        {
            delete p;
            p = 0;
        }
    }
};

// Second base at +0x14, destroyed out of line.
struct Base_4380a0
{
    Base_4380a0()
    {
    }
    virtual ~Base_4380a0();

    char pad4[0x14];
};

struct C_4380a0 : B_48f910, Base_4380a0
{
    Ref_4380a0<Counted_4380a0> ref;
    int f30;
    char pad34[0x58 - 0x34];
    int f58;
    char pad5c[0x6a - 0x5c];
    char b6a;

    C_4380a0();
    static void operator delete(void *p);
};

C_4380a0::C_4380a0()
{
    b6a = 0;
    f30 = 0;
    f58 = -1;
}

extern char g_98ab00_raw[];

void matching_init_4380a0()
{
    new (g_98ab00_raw) C_4380a0;
}

void matching_fini_4380a0()
{
    ((C_4380a0 *)g_98ab00_raw)->C_4380a0::~C_4380a0();
}

struct C_437e60 : B_48f910
{
    int f14;
    int f18;

    C_437e60();
    void FUN_437e70();
    void FUN_48f900();
};

C_437e60::C_437e60()
{
}

void C_437e60::FUN_437e70()
{
    FUN_48f900();
    f18 = 0;
}
KEEP_METHOD(void, C_437e60, FUN_437e70, ())

extern char g_98aae0_raw[];

void matching_init_98aae0()
{
    new (g_98aae0_raw) C_437e60;
}
