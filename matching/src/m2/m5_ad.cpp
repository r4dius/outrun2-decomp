// Game functions from 0x482f20 upwards (twenty-eighth batch).
#include "matching.h"

extern short g_84b0f4;
extern short g_84b0ec;
extern short g_84b0ee;
extern short g_84b0f0;
extern short g_84b0ec_arr[];
extern signed char g_68f36c;
extern signed char g_68f36d;
extern signed char g_68f36c_tbl[];

// NONMATCHING: load order in the mode 1 sum (the EXE loads the byte count first)
inline int FUN_4c9750()
{
    switch (g_84b0f4)
    {
    default:
        return g_84b0ec;
    case 2:
        return g_68f36c + g_84b0f0 + g_68f36d;
    case 1:
    {
        int r = g_68f36c;
        r += g_84b0ee;
        return r;
    }
    }
}
KEEP_FUNCTION(FUN_4c9750)

struct List_4c9790
{
    void FUN_51b7b0(const void *, int, int);
    void FUN_51bdb0(int);
};

struct Fx_4c9790
{
    void FUN_465860(void *, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Db_7c23e0
{
    bool FUN_4474e0(int);
};
extern Db_7c23e0 g_7c23e0;
extern int g_5c9ab0[];
extern char g_5c9b20[];
extern char g_5c9bf8[];
extern char g_5c9ca0[];
extern char g_440047[];
extern char g_440088[];

struct Game_m5g
{
    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5g *FUN_4035f0_m5g();

struct Scr_4c9790
{
    char pad0[0x34];
    char f34;
    char f35;
    char pad36[2];
    int f38;
    char pad3c[0xdc - 0x3c];
    Fx_4c9790 fxdc;
    char paddd[0x21c - 0xdd];
    Fx_4c9790 fx21c;
    char pad21d[0x35c - 0x21d];
    List_4c9790 list;

    bool FUN_4c9790();
};

// NONMATCHING: inlines FUN_4c9750 (same load order difference)
bool Scr_4c9790::FUN_4c9790()
{
    f34 = 0;
    f35 = 1;
    f38 = 0;
    const void *tbls[3];
    tbls[0] = g_5c9b20;
    tbls[1] = g_5c9bf8;
    tbls[2] = g_5c9ca0;
    int m = g_84b0f4;
    list.FUN_51b7b0(tbls[m], 0, g_68f36c_tbl[m] * 2 - 1);
    list.FUN_51bdb0(g_84b0ec_arr[g_84b0f4]);
    int v = FUN_4c9750();
    if (v > 6 && !g_7c23e0.FUN_4474e0(g_5c9ab0[v]))
    {
        fx21c.FUN_465860(g_440047, 5, 5, 6, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        fx21c.FUN_465970();
    }
    fxdc.FUN_465860(g_440088, 0, 0x19, 5, 1, 0, 0, 1.0f, 1.0f, 2.0f, 0);
    fxdc.FUN_465970();
    FUN_4035f0_m5g()->FUN_442f20(0, 0);
    FUN_4035f0_m5g()->FUN_440ea0(4, 0x295, 0x10, 0x29c, -1, -1, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Scr_4c9790, FUN_4c9790, ())

struct Game_m5i
{
    char pad0[0x214];
    int f214;

    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5i *FUN_4035f0_m5i();

struct Pair_5cdd44
{
    float a;
    float b;
};
extern Pair_5cdd44 g_5cdd44[3];

struct Item_4e4d60
{
    char pad0[0x3c];

    void FUN_51bf50(int, int, int, float, float, int);
};

struct Rec_4e4d60
{
    char pad0[0x9e4];

    void FUN_4e4970();
};

struct Win_4e4d60
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(int);
};

struct Anim_4e4d60
{
    void FUN_48cb00(float, float, float);
};

struct Snd_988f40
{
    void FUN_434b10(int);
};
extern Snd_988f40 g_988f40;
extern char g_7d68bc;
extern int g_7d68d8;
extern char g_8360d4;
int FUN_465eb0(int);
extern char g_6255d5[];
extern float g_699abc;
extern float g_699ac0;
extern float g_699ac4;
extern float g_699ac8;
extern float g_699acc;

struct Scr_4e4d60
{
    char pad0[0x34];
    int f34;
    int f38;
    int f3c;
    Item_4e4d60 items[4];
    Win_4e4d60 win;
    char pad134[0x13e0 - 0x134];
    Rec_4e4d60 recs[3];
    char f318c;
    char pad318d[0x4444 - 0x318d];
    char f4444;
    char pad4445[7];
    char f444c;
    char pad444d[3];
    int f4450;
    char pad4454[0x4494 - 0x4454];
    int f4494;
    char f4498;

    bool FUN_4e4d60();
};

bool Scr_4e4d60::FUN_4e4d60()
{
    f4494 = 0;
    f318c = 0;
    f4498 = 0;
    f4444 = 0;
    f444c = 0;
    f4450 = 0;
    g_8360d4 = 0;
    f34 = 0;
    f3c = 0;
    f38 = 0;
    int i;
    for (i = 0; i < 3; i++)
        items[i].FUN_51bf50(0x2c01bd, 9, 0, g_5cdd44[i].a, g_5cdd44[i].b, -1);
    items[3].FUN_51bf50(0x2c0014, 9, 0, 80.0f, 132.0f, -1);
    Rec_4e4d60 *r = recs;
    int n;
    for (n = 3; n; n--)
    {
        r->FUN_4e4970();
        r++;
    }
    FUN_4035f0_m5i()->FUN_440f70(1, 0x1e, 7);
    g_7d68d8 = 0x19;
    if (g_7d68bc)
    {
        g_8360d4 = 1;
        g_7d68d8 = 0x19;
        g_988f40.FUN_434b10(0);
    }
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x39d), g_6255d5, 4, g_699abc, g_699ac4, g_699ac8, g_699acc, 8, 0);
    win.FUN_48cbc0(FUN_465eb0(0x299));
    ((Anim_4e4d60 *)&win)->FUN_48cb00(g_699ac0, g_699ac4, 0.15f);
    FUN_4035f0_m5i()->FUN_442f20(0, 0);
    FUN_4035f0_m5i()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    FUN_4035f0_m5i()->f214 = 1;
    return true;
}
KEEP_METHOD(bool, Scr_4e4d60, FUN_4e4d60, ())

struct Car_4bcd50
{
    char pad0[0x68];
    int f68;
};
extern Car_4bcd50 *g_799d18_car5;
extern int g_78026c;
extern int g_688b34;
extern char g_5b4a28[];
int FUN_45b850();
int FUN_45b820();
int FUN_45b840();
int FUN_44c940(int);
int FUN_45dfa0(int);
int FUN_45df80();
void FUN_4bb9e0(int, int);
void FUN_429530(int, int, int, int, int);
void FUN_4285a0(int);
int FUN_428320(int, int, int);
int FUN_428880(int);
void __stdcall FUN_4393a6(void *, float, float, float);
void FUN_4287b0(int, void *);
void FUN_424940(int);
int sprintf(char *, const char *, ...);
void FUN_4ba9d0(int, int, int, char *, int, float);

// NONMATCHING: register allocation: the EXE keeps the first count in ebp and spills the quotient
void FUN_4bcd50()
{
    Car_4bcd50 *me = g_799d18_car5;
    int a = FUN_45b850();
    int FUN_45b820_o();
    int FUN_45b840_o();
    int b = FUN_45b820_o();
    int q = b / FUN_45b840_o();
    int mode = g_78026c;
    int i = 0;
    char buf[12];
    float m[16];
    for (; i < FUN_44c940(me->f68); i++)
        FUN_4bb9e0(i, FUN_45dfa0(i));
    FUN_4bb9e0(i, FUN_45df80());
    if (mode != 0x10)
        a = 1;
    int p = q / 37;
    if (p > 99)
        p = 99;
    FUN_429530(0x2c006d, 0, 0, 0, p);
    if (a != -1)
    {
        if (g_688b34 != -1)
        {
            FUN_4285a0(g_688b34);
            g_688b34 = -1;
        }
    }
    else if (g_688b34 == -1)
    {
        g_688b34 = FUN_428320(0x2b000e, 6, 1);
        FUN_4393a6(m, 166.0f, 182.0f, 0.0f);
        FUN_4287b0(g_688b34, m);
        FUN_424940(0xd4);
    }
    else if (FUN_428880(g_688b34) == 3)
    {
        FUN_4285a0(g_688b34);
        g_688b34 = FUN_428320(0x2b000e, 6, 1);
        FUN_4393a6(m, 166.0f, 182.0f, 0.0f);
        FUN_4287b0(g_688b34, m);
        FUN_424940(0xd4);
    }
    sprintf(buf, g_5b4a28, i);
    FUN_4ba9d0(10, 0x206, 0x1b2, buf, 9, 1.0f);
}
KEEP_FUNCTION(FUN_4bcd50)
