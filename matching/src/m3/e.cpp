// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x4b99e0 upwards (fifth batch).
#include "matching.h"

struct Car_4fb020
{
    char pad0[0xb62];
    short wb62;
    short wb64;
    char padb66[0xc5c - 0xb66];
    unsigned int flags;
};

struct Slot_799d54
{
    Car_4fb020 *car;
    char pad[0x38];
};
extern Slot_799d54 g_799b38[32];
extern unsigned char g_79fb48[];
void FUN_4401d0(int);

void FUN_4fb020()
{
    int i;
    for (i = 9; i < 32; i++)
    {
        unsigned char state = g_79fb48[i] & 3;
        if (!state)
            continue;
        if (state == 1)
        {
            FUN_4401d0(i);
            continue;
        }
        Car_4fb020 *car = g_799b38[i].car;
        if (!(car->flags & 1))
        {
            car->wb64 = 0x3c;
            car->flags |= 1;
        }
        car->flags &= ~2;
        car->wb62 = 0;
    }
}
KEEP_FUNCTION(FUN_4fb020)

struct Sprite_m3e_465250
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad[0x98];
    void *target;
    int hasTarget;

    void setTarget(void *p)
    {
        target = p;
        hasTarget = p != 0;
    }
};

struct Panel_51c310
{
    char pad0[0xe0c];
    Sprite_m3e_465250 head;
    char padeac[0xf4c - 0xeac];
    Sprite_m3e_465250 items[8];

    void FUN_51c310();
};

void Panel_51c310::FUN_51c310()
{
    head.FUN_465250();
    items[0].FUN_465250();
    items[1].FUN_465250();
    items[2].FUN_465250();
    items[3].FUN_465250();
    items[4].FUN_465250();
    items[5].FUN_465250();
    items[6].FUN_465250();
    items[7].FUN_465250();
}
KEEP_METHOD(void, Panel_51c310, FUN_51c310, ())

struct Pos_4fe990
{
    float x;
    float y;
};

struct Hud_4fe990
{
    char pad0[0x60e8];
    Sprite_m3e_465250 sprite;
    char pad6188[0x7684 - 0x6188];
    Pos_4fe990 pos;

    void FUN_4fe990();
};

void Hud_4fe990::FUN_4fe990()
{
    sprite.FUN_465250();
    sprite.FUN_465860(0x2b003e, -1, -1, 6, 3, pos.x, pos.y, 1.25f, 1.25f, 1.0f, 0);
    sprite.setTarget(&pos);
    sprite.FUN_465970();
}
KEEP_METHOD(void, Hud_4fe990, FUN_4fe990, ())

struct Sound_85b2f8
{
    int id;
    int a;
    int b;
    int c;
};
extern Sound_85b2f8 g_85b2f8[];

int FUN_51b740(int id, int which);

struct Rec_842aa0
{
    char b0;
    char b1;
    char pad2[6];
    int f8;
    char bc;
    char bd;
    char be;
    char bf;
    char b10;
    char pad11[3];
    int f14;
    int f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    int f2c;
    int f30;
    int f34;
};
extern Rec_842aa0 g_842aa0[6];
extern char g_8447a0;
extern char g_8447ec;
extern char g_844888;

// NONMATCHING: the EXE keeps the record loop (pointer end test, signed jump) instead of unrolling it.
void FUN_4ba850()
{
    int i;
    g_8447a0 = -1;
    g_8447ec = -1;
    g_844888 = -1;
    for (i = 0; i < 6; i++)
    {
        g_842aa0[i].bc = i;
        g_842aa0[i].bd = i;
        g_842aa0[i].f14 = 0;
        g_842aa0[i].b0 = 0;
        g_842aa0[i].b1 = 0;
        g_842aa0[i].f8 = 0;
        g_842aa0[i].be = -1;
        g_842aa0[i].f1c = 0.0f;
        g_842aa0[i].bf = 0;
        g_842aa0[i].b10 = 1;
        g_842aa0[i].f18 = 0;
        g_842aa0[i].f2c = 0;
        g_842aa0[i].f30 = 0;
        g_842aa0[i].f20 = 0.0f;
        g_842aa0[i].f24 = 0.0f;
        g_842aa0[i].f28 = 0.0f;
        g_842aa0[i].f34 = -1;
    }
}
KEEP_FUNCTION(FUN_4ba850)

struct Sprite_m3e2_465250
{
    void FUN_465250();
    char data[0xa0];
};

struct Part_48e440
{
    void FUN_48e440();
};

struct Iface_4c7ab0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Row_4edc80
{
    void FUN_4edc80();
    char data[0x8c];
};

struct Screen_4c7ab0
{
    char pad0[0x38];
    Sprite_m3e2_465250 sprite;
    char padd8[0x574 - 0xd8];
    Part_48e440 part;
    char pad575[0x9ec - 0x575];
    Sprite_m3e2_465250 sprite2;
    char busy;
    char pada8d[3];
    int fa90;
    char pada94[0x173c - 0xa94];
    Row_4edc80 rows[6];
    char pad[0x1a88 - 0x173c - 6 * 0x8c];
    Iface_4c7ab0 iface;

    void FUN_4ee6c0();
    void FUN_4c7360();
    void FUN_4c7ab0();
};

void Screen_4c7ab0::FUN_4c7ab0()
{
    Row_4edc80 *row;
    int n;
    FUN_4ee6c0();
    sprite.FUN_465250();
    part.FUN_48e440();
    sprite2.FUN_465250();
    iface.v4();
    busy = 0;
    fa90 = 0;
    FUN_4c7360();
    row = rows;
    for (n = 6; n; n--)
    {
        row->FUN_4edc80();
        row++;
    }
}
KEEP_METHOD(void, Screen_4c7ab0, FUN_4c7ab0, ())

struct Iface_8606d4
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
};
extern Iface_8606d4 *g_8606d4[];
extern int g_692c98;
int FUN_404020();
void FUN_404030(int);

struct Stage_4d7010
{
    char pad0[0x1c7f];
    char b1c7f;
    char pad1c80[0x1d68 - 0x1c80];
    int f1d68;
    int stage;
    int f1d70;
    int f1d74;
    int f1d78;
    char pad1d7c[4];
    char b1d80;

    void FUN_4d7010(int, char);
};

void Stage_4d7010::FUN_4d7010(int a, char b)
{
    b1d80 = b;
    f1d70 = stage;
    f1d74 = FUN_404020();
    f1d78 = a;
    g_692c98 = 0x25a;
    g_8606d4[stage]->v10();
    FUN_404030(-1);
    b1c7f = 1;
    f1d68 = 1;
}
KEEP_METHOD(void, Stage_4d7010, FUN_4d7010, (int, char))

struct Menu_4def50
{
    char pad[0x34];
    int count;
    int value;

    int FUN_4def50();
};

// NONMATCHING: the EXE keeps compare chains where 3052 uses setne arithmetic.
int Menu_4def50::FUN_4def50()
{
    int n = count;
    int v = value;
    if (!v)
        return 0;
    if (n > 0 && v > 1 && v < n + 2)
        return 1;
    if (n > 0)
    {
        if (n > 8)
        {
            if (v == n + 2)
                return 3;
            if (v == n + 3)
                return 4;
            return 0;
        }
        if (v == n + 2)
            return 2;
        if (v == n + 3)
            return 3;
        if (v == n + 4)
            return 4;
        return 0;
    }
    if (v == 1)
        return 2;
    if (v == 2)
        return 3;
    return 0;
}
KEEP_METHOD(int, Menu_4def50, FUN_4def50, ())
