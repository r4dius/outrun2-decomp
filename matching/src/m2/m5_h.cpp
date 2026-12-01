// Game functions from 0x482f20 upwards (seventh batch).
#include "matching.h"

void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cca0(unsigned int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(int);
int FUN_465eb0(int);

struct Page_4e3930
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    char pad4[0x918 - 4];
    char f918;
    char f919;
    char pad91a[0x924 - 0x91a];
    float f924;
    float f928;
    char pad92c[0x9e0 - 0x92c];
    char f9e0;

    void FUN_48e530(float, float);
    void FUN_4e3930();
};

void Page_4e3930::FUN_4e3930()
{
    if (!f9e0)
        return;
    FUN_48e530(f924 + 5.0f, f928);
    v3();
    FUN_42ca60(9);
    FUN_42ccb0(10);
    FUN_42cca0(0xff3f474a);
    FUN_42c360(2);
    FUN_42cc00((int)(f924 + 398.0f), (int)(f928 + 2.0f));
    if (f918)
    {
        if (f919)
            FUN_42cdd0(FUN_465eb0(0x47e));
        else
            FUN_42cdd0(FUN_465eb0(0x471));
    }
}
KEEP_METHOD(void, Page_4e3930, FUN_4e3930, ())

struct Pair_5cdce0
{
    int a;
    int b;
};
extern Pair_5cdce0 g_5cdce0[];

struct Item_51bf50
{
    char pad0[0x3c];

    void FUN_51bf50(int, int, int, int, int, int);
    void FUN_51bfd0();
};

struct Rec_4e37a0
{
    char pad0[0x91e];
    char f91e;
    char f91f;
    char pad920[2];
    char f922;
    char f923;
    char pad924[0x9e4 - 0x924];
};

struct Page_4e37a0
{
    char pad0[0x34];
    int f34;
    int f38;
    int f3c;
    Item_51bf50 items[3];
    char padf4[0x13e0 - 0xf4];
    Rec_4e37a0 recs[3];

    void FUN_4e37a0();
};

void Page_4e37a0::FUN_4e37a0()
{
    int i;
    for (i = 0; i < f38; i++)
    {
        if (i >= 3)
            break;
        if (i == f34 - f3c)
            items[i].FUN_51bf50(0x2c01bc, 9, 0, g_5cdce0[i].a, g_5cdce0[i].b, -1);
        else if (!recs[i].f922 && !recs[i].f923 && !recs[i].f91e && !recs[i].f91f)
            items[i].FUN_51bf50(0x2c01bd, 9, 0, g_5cdce0[i].a, g_5cdce0[i].b, -1);
        else
            items[i].FUN_51bf50(0x2c0209, 9, 0, g_5cdce0[i].a, g_5cdce0[i].b, -1);
        items[i].FUN_51bfd0();
    }
}
KEEP_METHOD(void, Page_4e37a0, FUN_4e37a0, ())

extern int g_65f0c0_n;
extern int g_65f0d4;
extern int g_672e00;
extern char g_672df8;
void FUN_48ee80(void *, int, int);

struct List_4cfa70
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
    void FUN_51f280(int, int, int);
    void FUN_51edc0();
};

struct Part_4cfb10
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Menu_4cfa70
{
    char pad0[0x3dc];
    List_4cfa70 list;
    char pad3dd[0x2659c - 0x3dd];
    char f2659c[4];
    char pad265a0[0x27280 - 0x265a0];
    int f27280;
    char pad27284[4];
    Part_4cfb10 f27288;
    char pad2728c[0x27714 - 0x2728c];
    Part_4cfb10 f27714;

    void FUN_4cfa70();
    void FUN_4cfb10();
};

void Menu_4cfa70::FUN_4cfa70()
{
    int i;
    for (i = 0; i < 5; i++)
        list.FUN_51e140(6, f27280 + i, 0, 0, 0, 0, 1, i, 0, 1, 0, -1);
    list.FUN_51f280(0, 0, 1);
    int text = FUN_465eb0(0x343);
    FUN_48ee80(f2659c, text, g_672e00);
    if (g_672df8)
    {
        g_672df8 = 0;
        if (g_65f0d4 != -1)
            f27280 = g_65f0c0_n - 1;
        else
            f27280 = 0;
    }
}
KEEP_METHOD(void, Menu_4cfa70, FUN_4cfa70, ())

void Menu_4cfa70::FUN_4cfb10()
{
    list.FUN_51edc0();
    f27288.v3();
    f27714.v3();
}
KEEP_METHOD(void, Menu_4cfa70, FUN_4cfb10, ())

struct Menu_4d1b90
{
    char pad0[0x51c];
    List_4cfa70 list;
    char pad51d[0x26639 - 0x51d];
    char f26639;
    char pad2663a[0x266dc - 0x2663a];
    char f266dc[4];
    char pad266e0[0x273c0 - 0x266e0];
    int f273c0;
    char pad273c4[4];
    Part_4cfb10 f273c8;
    char pad273cc[0x27854 - 0x273cc];
    Part_4cfb10 f27854;

    void FUN_4d1b90();
    void FUN_4d1c50();
};

struct Ent_65f0c0
{
    int f0;
    char pad4[0x3c];
};
extern Ent_65f0c0 g_65f0c0_ents[5];

void Menu_4d1b90::FUN_4d1b90()
{
    int i;
    for (i = 0; i < 5; i++)
    {
        if (f26639 == 5)
            g_65f0c0_ents[i].f0 = f273c0 + i + 1;
        list.FUN_51e140(7, f273c0 + i, 0, 0, 0, 0, 1, i, 0, 1, 0, -1);
    }
    list.FUN_51f280(0, 0, 1);
    int text = FUN_465eb0(0x343);
    FUN_48ee80(f266dc, text, g_672e00);
    if (g_672df8)
    {
        g_672df8 = 0;
        if (g_65f0d4 != -1)
            f273c0 = g_65f0c0_n - 1;
        else
            f273c0 = 0;
    }
}
KEEP_METHOD(void, Menu_4d1b90, FUN_4d1b90, ())

void Menu_4d1b90::FUN_4d1c50()
{
    list.FUN_51edc0();
    f273c8.v3();
    f27854.v3();
}
KEEP_METHOD(void, Menu_4d1b90, FUN_4d1c50, ())
