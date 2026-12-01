// Game functions that had no source yet: scalar deleting destructors, a mode dispatcher, a sound
// reset and a tag reader entry.
#include "matching.h"

struct D_494240
{
    virtual ~D_494240();
};

void *matching_new_494240()
{
    return new D_494240;
}

struct D_509280
{
    virtual ~D_509280();
};

void *matching_new_509280()
{
    return new D_509280;
}

struct D_437fd0
{
    virtual ~D_437fd0();
    static void operator delete(void *p);
};

void *matching_new_437fd0()
{
    return new D_437fd0;
}

struct Obj_988f20
{
    int f0;
    int pad4[4];
    int f14;
    int f18;
    int f1c;

    void FUN_48f8e0();
};
extern Obj_988f20 g_988f20;
extern int g_7d68ac;

void __fastcall FUN_435ef0(int v)
{
    g_7d68ac = v;
    g_988f20.f14 = 0;
    g_988f20.f1c = 1;
    g_988f20.FUN_48f8e0();
    g_988f20.f0 = 1;
}
KEEP_FUNCTION(FUN_435ef0)

extern int g_780258;
extern int g_844958;
extern int g_84a2d8;
extern int g_84a2dc;
extern int g_689aac[];
extern int g_8449c4;
extern int g_8449cc;
extern int g_84a214;
extern int g_8449bc;
extern int g_8449c0;
char FUN_455ad0();
char FUN_455b00(int index);
int FUN_428460(int, int, int, int, int);
void FUN_4c2430();

void FUN_4c2570()
{
    int id;
    g_844958 = 1;
    g_84a2d8 = 0;
    g_84a2dc = 0;
    if (g_780258 == 3 || g_780258 == 4)
        id = g_689aac[(unsigned char)FUN_455b00((unsigned char)FUN_455ad0())];
    else
        id = 0x2e0019;
    g_8449c4 = FUN_428460(id, 7, 1, 0, 0x59);
    g_8449cc = FUN_428460(0x2e0017, 3, 1, 0, 0x59);
    g_84a214 = 12;
    FUN_4c2430();
    g_8449c0 = g_8449bc = -1;
}
KEEP_FUNCTION(FUN_4c2570)

struct Box_4998c0
{
    void FUN_48c5f0();
};
extern int g_78026c;
extern int g_836d14;
extern Box_4998c0 g_836d30;
void FUN_499a30();
void FUN_49a060();
void FUN_498670();
void FUN_499020();
void FUN_497900();
void FUN_497960();
void FUN_497fa0();

void FUN_4998c0()
{
    switch (g_78026c)
    {
    case 0xd:
        FUN_499a30();
        break;
    case 0x14:
    case 0x15:
        FUN_499020();
        break;
    case 0x13:
    case 0x16:
        FUN_498670();
        break;
    case 0x17:
        FUN_497900();
        break;
    case 0x1b:
        FUN_497960();
        break;
    case 0x12:
        if (g_78026c == 0x12)
            FUN_49a060();
        break;
    case 0x21:
        if (!g_836d14)
            g_836d30.FUN_48c5f0();
        break;
    case 0x22:
        FUN_497fa0();
        break;
    case 0x11:
    case 0x18:
    case 0x19:
    case 0x1a:
    case 0x23:
        return;
    }
}
KEEP_FUNCTION(FUN_4998c0)

struct Reader_m3eh;
struct Tag_m3eh;
void FUN_516b10(Reader_m3eh *s, Tag_m3eh *p);

bool FUN_516cf0(int type, Reader_m3eh *s, Tag_m3eh *p)
{
    if (type != 0x12)
        return false;
    FUN_516b10(s, p);
    return true;
}
KEEP_FUNCTION(FUN_516cf0)

struct B_48f910
{
    B_48f910();
    virtual ~B_48f910();
};

struct C_491ca0 : B_48f910
{
    char pad4[0x10];
    int field;

    C_491ca0();
};

// The object at 988eb4, built by a static initializer (594f50) that calls 430ed0 with this in esi.
struct D_430ed0 : C_491ca0
{
    D_430ed0();
};

D_430ed0::D_430ed0()
{
}

D_430ed0 g_988eb4_d;
