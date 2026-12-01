// Constructors of global objects built by static initializers.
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

struct C_4305f0 : B_48f910
{
    C_4305f0();
};

C_4305f0::C_4305f0()
{
}

extern char g_988db4_raw[];

void matching_init_988db4()
{
    new (g_988db4_raw) C_4305f0;
}

struct C_4307a0 : B_48f910
{
    C_4307a0();
};

C_4307a0::C_4307a0()
{
}

extern char g_988e78_raw[];

void matching_init_988e78()
{
    new (g_988e78_raw) C_4307a0;
}

struct C_432a90 : B_48f910
{
    int f14;

    C_432a90();
};

C_432a90::C_432a90()
{
    f14 = 0;
}

extern char g_988efc_raw[];

void matching_init_988efc()
{
    new (g_988efc_raw) C_432a90;
}

struct C_430ae0 : B_48f910
{
    int f14;
    char pad18[8];
    unsigned short w20;

    C_430ae0();
};

C_430ae0::C_430ae0()
{
    w20 = 0xa1ef;
    f14 = 0;
}

extern char g_988e8c_raw[];

void matching_init_988e8c()
{
    new (g_988e8c_raw) C_430ae0;
}

struct C_432d00 : B_48f910
{
    int f14;
    int f18;
    int f1c;
    int f20;

    C_432d00();
};

C_432d00::C_432d00()
{
    f14 = 0;
    f18 = 0;
    f1c = 0;
    f20 = 0;
}

extern char g_988f1c_raw[];

void matching_init_988f1c()
{
    new (g_988f1c_raw) C_432d00;
}

struct C_431350 : B_48f910
{
    int f14;
    int f18;
    int f1c;
    int f20;
    char b24;

    C_431350();
};

C_431350::C_431350()
{
    f14 = 0;
    f18 = 0;
    f20 = 0;
    f1c = 0;
    b24 = 0;
}

extern char g_988ed4_raw[];

void matching_init_988ed4()
{
    new (g_988ed4_raw) C_431350;
}

struct C_491ca0 : B_48f910
{
    int f14;
    char pad18[8];

    C_491ca0();
};

struct C_4355d0 : C_491ca0
{
    char b20;
    char pad21[3];
    int f24;

    C_4355d0();
};

C_4355d0::C_4355d0()
{
    f24 = 0;
    b20 = 0;
}

extern char g_98a628_raw[];

void matching_init_98a628()
{
    new (g_98a628_raw) C_4355d0;
}

struct B_4545d0
{
    B_4545d0();
    virtual ~B_4545d0();

    char pad4[0xa8];
};

struct C_435b70 : B_4545d0
{
    int fac;

    C_435b70();
};

C_435b70::C_435b70()
{
    fac = 0;
}

extern char g_98a650_raw[];

void matching_init_98a650()
{
    new (g_98a650_raw) C_435b70;
}

B_4545d0::~B_4545d0()
{
}

struct C_430600 : B_4545d0
{
    C_430600();
};

C_430600::C_430600()
{
}

extern char g_988dc8_raw[];

void matching_init_988dc8()
{
    new (g_988dc8_raw) C_430600;
}
