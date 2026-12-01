// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x482f20 upwards (twenty-seventh batch).
#include "matching.h"

struct Txt_4e1060
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    void FUN_48e530(float, float);
};

struct Fx_4e1060
{
    void FUN_4659f0();
};

struct Scr_4e1060
{
    char pad0[0x3c];
    int f3c;
    char pad40[4];
    int f44;
    char pad48[0x1324 - 0x48];
    float f1324;
    float f1328;
    Txt_4e1060 t132c;
    char pad1330[0x17b8 - 0x1330];
    Txt_4e1060 t17b8;
    char pad17bc[0x1c44 - 0x17bc];
    Txt_4e1060 t1c44;
    char pad1c48[0x20d0 - 0x1c48];
    Txt_4e1060 t20d0;
    char pad20d4[0x255c - 0x20d4];
    Txt_4e1060 t255c;
    char pad2560[0x29e8 - 0x2560];
    Txt_4e1060 t29e8;
    char pad29ec[0x3300 - 0x29ec];
    Fx_4e1060 fx3300;
    char pad3301[0x33a0 - 0x3301];
    Fx_4e1060 fx33a0;
    char pad33a1[0x3440 - 0x33a1];
    Fx_4e1060 fx3440;

    void FUN_4e1060();
};

// NONMATCHING: register assignment of the text pointers (EXE reuses edi for four of them)
void Scr_4e1060::FUN_4e1060()
{
    f1324 = 80.0f;
    f1328 = 60.0f;
    if (f44 == f3c)
        t17b8.FUN_48e530(359.0f, 209.0f);
    else
        t17b8.FUN_48e530(354.0f, 209.0f);
    t20d0.FUN_48e530(f1324 + 279.0f, f1328 + 195.0f);
    t132c.FUN_48e530(f1324 + 122.0f, f1328 + 107.0f);
    t132c.v3();
    t17b8.v3();
    t1c44.FUN_48e530(f1324 + 279.0f, f1328 + 172.0f);
    t1c44.v3();
    t20d0.v3();
    t255c.FUN_48e530(f1324 + 279.0f, f1328 + 218.0f);
    t255c.v3();
    t29e8.FUN_48e530(f1324 + 130.0f, f1328 + 251.0f);
    t29e8.v3();
    fx3300.FUN_4659f0();
    fx3440.FUN_4659f0();
    fx33a0.FUN_4659f0();
}
KEEP_METHOD(void, Scr_4e1060, FUN_4e1060, ())

struct Game_m5i
{
    char pad0[0x214];
    int f214;

    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5i *FUN_4035f0_m5i();

struct Net_830d48
{
    void FUN_492520(int, int);
    void FUN_4920e0(int);
};
extern Net_830d48 g_830d48;

struct Hdr_7d68ac
{
    int FUN_454800(void *, void *, int, int);
};
extern Hdr_7d68ac *g_7d68ac;
extern Hdr_7d68ac g_98a650;
extern char g_835900[];
extern char g_835770[];

struct Pair_5cdce0
{
    float a;
    float b;
};
extern Pair_5cdce0 g_5cdce0[3];

struct Item_4e3bc0
{
    char pad0[0x3c];

    void FUN_51bf50(int, int, int, float, float, int);
};

struct Rec_4e3bc0
{
    char pad0[0x9e4];

    void FUN_4e3870();
};

struct Win_4e3bc0
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(int);
};

struct Anim_4e3bc0
{
    void FUN_48cb00(float, float, float);
};

int FUN_465eb0(int);
extern char g_6255d5[];
extern float g_699308;
extern float g_69930c;
extern float g_699310;
extern float g_699314;
extern float g_699318;

struct Scr_4e3bc0
{
    char pad0[0x34];
    int f34;
    int f38;
    int f3c;
    Item_4e3bc0 items[4];
    Win_4e3bc0 win;
    char pad134[0x13e0 - 0x134];
    Rec_4e3bc0 recs[3];
    char f318c;
    char pad318d[0x31c8 - 0x318d];
    char f31c8;
    char pad31c9[0x4480 - 0x31c9];
    char f4480;
    char f4481;
    char f4482;
    char pad4483[5];
    int f4488;

    bool FUN_4e3bc0();
};

bool Scr_4e3bc0::FUN_4e3bc0()
{
    f318c = 0;
    f4480 = 0;
    f4482 = 0;
    f4481 = 0;
    f34 = 0;
    f3c = 0;
    f4488 = 0;
    if (!g_7d68ac)
        g_7d68ac = &g_98a650;
    g_830d48.FUN_492520(0, 1);
    g_830d48.FUN_4920e0(1);
    f38 = g_7d68ac->FUN_454800(g_835900, g_835770, 4, 0);
    int i;
    for (i = 0; i < 3; i++)
        items[i].FUN_51bf50(0x2c01bd, 9, 0, g_5cdce0[i].a, g_5cdce0[i].b, -1);
    items[3].FUN_51bf50(0x2c0014, 9, 0, 80.0f, 132.0f, -1);
    Rec_4e3bc0 *r = recs;
    int n;
    for (n = 3; n; n--)
    {
        r->FUN_4e3870();
        r++;
    }
    FUN_4035f0_m5i()->FUN_440f70(1, 0x1e, 7);
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x39c), g_6255d5, 4, g_699308, g_699310, g_699314, g_699318, 8, 0);
    win.FUN_48cbc0(FUN_465eb0(0x299));
    ((Anim_4e3bc0 *)&win)->FUN_48cb00(g_69930c, g_699310, 0.15f);
    f31c8 = 0;
    FUN_4035f0_m5i()->FUN_442f20(0, 0);
    FUN_4035f0_m5i()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    FUN_4035f0_m5i()->f214 = 2;
    return true;
}
KEEP_METHOD(bool, Scr_4e3bc0, FUN_4e3bc0, ())
