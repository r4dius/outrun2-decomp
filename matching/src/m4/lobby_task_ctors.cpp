// flags: /O2 /Ob1 /GL /Gy /EHsc
// Lobby task objects built by static initializers.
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

struct C_437320 : B_48f910
{
    char pad14[0xc];
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;

    C_437320();
    void FUN_437380();
};

C_437320::C_437320()
{
    f20 = 0;
    f24 = 0;
    f28 = 0;
    f2c = 0;
    f30 = 0;
    FUN_437380();
}

extern char g_98aaa0_raw[];

void matching_init_98aaa0()
{
    new (g_98aaa0_raw) C_437320;
}

struct C_435f70 : B_48f910
{
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;

    C_435f70();
    void FUN_435ff0();
};

C_435f70::C_435f70()
{
    f18 = 0;
    f1c = 0;
    f20 = 0;
    f24 = 0;
    f28 = 0;
    f2c = 0;
    f30 = 0;
    FUN_435ff0();
}

extern char g_98a708_raw[];

void matching_init_98a708()
{
    new (g_98a708_raw) C_435f70;
}

struct Addr_5240c0
{
    Addr_5240c0();

    char bytes[8];
};

struct Peer_433ad0
{
    int state;
    int pad4;
    int lo;
    int hi;
    char pad10[0x11];
    Addr_5240c0 addr;
    char active;
    char pad2a[6];
};

struct C_433ad0 : B_48f910
{
    int f14;
    Peer_433ad0 peers[20];
    int f3d8;
    int f3dc;
    char pad3e0[8];
    Addr_5240c0 host;
    char pad3f0[0x16b5 - 0x3f0];
    char b16b5;
    char pad16b6[0x16d4 - 0x16b6];
    int f16d4;
    int f16d8;

    C_433ad0();
    void FUN_433b80();
};

C_433ad0::C_433ad0()
{
    for (int i = 0; i < 20; i++)
    {
        peers[i].state = 0;
        peers[i].lo = 0;
        peers[i].hi = 0;
        peers[i].active = 1;
    }
    f16d4 = 0;
    f3d8 = 0;
    f16d8 = 0;
    f3dc = 0;
    b16b5 = 0;
    FUN_433b80();
}

extern char g_988f40_raw[];

void matching_init_988f40()
{
    new (g_988f40_raw) C_433ad0;
}
