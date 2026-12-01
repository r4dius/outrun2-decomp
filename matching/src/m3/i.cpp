// Game functions from 0x4b99e0 upwards (ninth batch).
#include "matching.h"

struct Vec3_516f20
{
    float x;
    float y;
    float z;
};

struct Body_516f20
{
    char pad0[0x10];
    Vec3_516f20 f10;
    char pad1c[0x68 - 0x1c];
    Vec3_516f20 f68;
    Vec3_516f20 f74;
    char pad80[0xdc - 0x80];
    float yaw;
};
void FUN_40ef10_i(Vec3_516f20 *, int);
void FUN_40ef10_v(Vec3_516f20 *, const Vec3_516f20 *);
void FUN_409f90_i(Vec3_516f20 *);
void FUN_40a840_i(Vec3_516f20 *, int);
void FUN_40a8a0_i(Vec3_516f20 *, int);
void FUN_40eff0_i(Vec3_516f20 *, const Vec3_516f20 *, const Vec3_516f20 *);
void FUN_40a010();

void FUN_516f20(Body_516f20 *b, int v, int a)
{
    Vec3_516f20 ry;
    Vec3_516f20 rx;
    Vec3_516f20 r;
    FUN_40ef10_i(&b->f74, v);
    FUN_409f90_i(&b->f10);
    FUN_40a840_i(&ry, a);
    ry.y += b->yaw;
    FUN_40a8a0_i(&rx, v);
    FUN_40eff0_i(&r, &ry, &rx);
    FUN_40ef10_v(&b->f68, &r);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_516f20)

extern char g_85b308[];

char *FUN_51daf0(int v)
{
    int started = 0;
    int div = 1000000;
    char n = 0;
    do
    {
        int d = v % (div * 10) / div;
        if (d || started)
        {
            g_85b308[n] = d + '0';
            n++;
            started = 1;
        }
        div /= 10;
    } while (div != 1);
    g_85b308[n] = v % 10 + '0';
    n++;
    g_85b308[n] = 0;
    return g_85b308;
}
KEEP_FUNCTION(FUN_51daf0)

struct List_m3i_4ed360
{
    void FUN_4ed3e0();
    int FUN_4ed810();
};

struct Text_48ef30
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    void FUN_48ef30(int);
};

struct Text_48cac0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    void FUN_48cac0(int);
};

struct Screen_4e6830
{
    char pad0[0x34];
    List_m3i_4ed360 list;
    char pad35[0x110 - 0x35];
    Text_48ef30 label;
    char pad114[0xd20 - 0x114];
    Text_48cac0 count;
    char padd24[0x1fe1 - 0xd24];
    char alt;
    char pad1fe2[0x26f0 - 0x1fe2];
    char closed;

    void FUN_4e6410();
    void FUN_4e6830();
};

void Screen_4e6830::FUN_4e6830()
{
    if (closed)
        return;
    list.FUN_4ed3e0();
    if (alt)
        label.FUN_48ef30(0xffe9c627);
    else
        label.FUN_48ef30(-1);
    label.v3();
    FUN_4e6410();
    count.FUN_48cac0((int)(list.FUN_4ed810() * 17.0f));
    count.v2();
    count.v3();
}
KEEP_METHOD(void, Screen_4e6830, FUN_4e6830, ())

struct Team2_84d6d8
{
    char pad0[0x28];
    int state;
    int kind;
    int f30;
};
extern Team2_84d6d8 g_84d6d8[10];
extern unsigned char g_79fca4[];

struct Slot_79ecc8
{
    int f0;
    char pad[0x38];
};
extern Slot_79ecc8 g_79ecc8[10];
void FUN_4f07f0(int, Team2_84d6d8 *, int);
void FUN_4a9bd0(int);

// NONMATCHING: the EXE ends the loop on the slot pointer with a signed jump.
void FUN_4f0c30()
{
    int i;
    Team2_84d6d8 *t = g_84d6d8;
    Slot_79ecc8 *s = g_79ecc8;
    for (i = 0; i < 10; i++, t++, s++)
    {
        switch (t->state)
        {
        case 1:
            if ((g_79fca4[i] & 3) == 2)
            {
                FUN_4f07f0(i + 0x15c, t, t->f30);
                if (t->kind == 0x4d)
                    FUN_4a9bd0(s->f0);
                t->state = 2;
            }
            break;
        case 2:
            if ((g_79fca4[i] & 3) != 2)
                t->state = 0;
            break;
        }
    }
}
KEEP_FUNCTION(FUN_4f0c30)

struct Stream_m3i_491860
{
    void FUN_491860(void *, int);
};
void FUN_457790(int, int, int, int, int, int);

void FUN_4f5970(Stream_m3i_491860 *s, unsigned short *value)
{
    unsigned short a;
    unsigned short b;
    unsigned short c;
    int d;
    int e;
    s->FUN_491860(&a, 2);
    s->FUN_491860(&b, 2);
    s->FUN_491860(&c, 2);
    s->FUN_491860(&d, 4);
    s->FUN_491860(&e, 4);
    FUN_457790(a, b, c, d, *value, e);
}
KEEP_FUNCTION(FUN_4f5970)

struct Car_4fc310
{
    char pad0[0xb64];
    short wb64;
    char padb66[0xc5c - 0xb66];
    unsigned int flags;
};

struct Slot_m3i_799b38
{
    Car_4fc310 *car;
    char pad[0x38];
};
extern Slot_m3i_799b38 g_799b38[];
extern unsigned char g_79fb48[];
extern int g_680ad8;
extern int g_680ad4;

struct Race_4fc310
{
    char pad0[0x7630];
    int f7630;
    int f7634;
    int f7638;
    int f763c;
    int f7640;

    void FUN_4fc310();
};

void Race_4fc310::FUN_4fc310()
{
    int i;
    for (i = 0; i < g_680ad8; i++)
    {
        int idx = g_680ad4 + i + 8;
        if ((g_79fb48[idx] & 3) == 2)
        {
            Car_4fc310 *c = g_799b38[idx].car;
            if (c->flags & 0x40000)
            {
                c->wb64 = 0x3c;
                c->flags = (c->flags & ~0x40000) | 1;
            }
        }
    }
    f7630 = 0;
    f7634 = 0;
    f7638 = 0;
    f763c = 0;
    f7640 = 0;
}
KEEP_METHOD(void, Race_4fc310, FUN_4fc310, ())

struct Item_m3i_50e4e0
{
    char pad[0x2c];
};

struct Src_m3i_50e4e0
{
    char pad[0x58];
    struct Def_m3i_50e4e0 *def;
};

struct Def_m3i_50e4e0
{
    char pad[0x70];
    short count1;
    short count2;
};

struct Board_50e4e0
{
    char pad0[0xc];
    Item_m3i_50e4e0 items[0x30];
    char pad[0x8a4 - 0xc - 0x30 * 0x2c];
    Item_m3i_50e4e0 items2[0x30];

    void FUN_50dbe0(Src_m3i_50e4e0 *, Item_m3i_50e4e0 *, int);
    void FUN_50e4e0(Src_m3i_50e4e0 *);
};

// NONMATCHING: register allocation (the EXE keeps the item pointer on the stack).
void Board_50e4e0::FUN_50e4e0(Src_m3i_50e4e0 *src)
{
    Def_m3i_50e4e0 *def = src->def;
    Item_m3i_50e4e0 *p;
    int i;
    p = items;
    for (i = 0; i < def->count1; i++)
    {
        FUN_50dbe0(src, p, 1);
        p++;
    }
    p = items2;
    for (i = 0; i < def->count2; i++)
    {
        FUN_50dbe0(src, p, 1);
        p++;
    }
}

void FUN_43f940(int);

bool FUN_4eead0(int what)
{
    switch (what)
    {
    case 1:
        FUN_43f940(1);
        return true;
    case 2:
        FUN_43f940(2);
        return true;
    case 3:
        FUN_43f940(9);
        return true;
    case 4:
        FUN_43f940(7);
        return true;
    case 5:
        FUN_43f940(8);
        return true;
    case 6:
        FUN_43f940(10);
        return true;
    case 0:
        return true;
    }
    return false;
}
KEEP_FUNCTION(FUN_4eead0)

extern float g_5ced30[24];

struct Gauge2_4eee60
{
    float value;
    int total;
    int level;

    void FUN_4eee60(float, int);
    void FUN_4ef1e0(float);
};

void Gauge2_4eee60::FUN_4eee60(float scale, int add)
{
    float step;
    int i;
    int found;
    total += add;
    if (2100.0f > value)
        step = 32.0f;
    else if (2400.0f > value)
        step = 24.0f;
    else
        step = 16.0f;
    value = step * scale + value;
    if (0.0f > value)
        value = 0.0f;
    found = -1;
    for (i = 0; i < 24; i++)
    {
        if (g_5ced30[i] > value)
        {
            found = i;
            break;
        }
    }
    level = found;
}
KEEP_METHOD(void, Gauge2_4eee60, FUN_4eee60, (float, int))

void Gauge2_4eee60::FUN_4ef1e0(float v)
{
    float step;
    int i;
    int found;
    value = v;
    if (2100.0f > value)
        step = 32.0f;
    else if (2400.0f > value)
        step = 24.0f;
    else
        step = 16.0f;
    value = step * 0.0f + v;
    if (0.0f > value)
        value = 0.0f;
    found = -1;
    for (i = 0; i < 24; i++)
    {
        if (g_5ced30[i] > value)
        {
            found = i;
            break;
        }
    }
    level = found;
}
KEEP_METHOD(void, Gauge2_4eee60, FUN_4ef1e0, (float))

struct Sprite_m3i_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char data[0xa0];
};
void FUN_401030(int);
void FUN_401000(int, int, int);

struct Screen_4c9940
{
    char pad0[0x38];
    int mode;
    char pad3c[0xdc - 0x3c];
    Sprite_m3i_465860 sdc;
    Sprite_m3i_465860 s17c;
    char pad21c[0x2bc - 0x21c];
    Sprite_m3i_465860 s2bc;

    void FUN_4c9940();
};

void Screen_4c9940::FUN_4c9940()
{
    s17c.FUN_465250();
    sdc.FUN_465250();
    s2bc.FUN_465250();
    sdc.FUN_465860(0x440088, 0x19, 0, 4, 1, 0.0f, 0.0f, 1.0f, 1.0f, -2.0f, 0);
    sdc.FUN_465970();
    sdc.FUN_4659f0();
    FUN_401030(0);
    if (mode == 2)
        FUN_401000(0, 0x1e, 1);
}
KEEP_METHOD(void, Screen_4c9940, FUN_4c9940, ())

struct Vec3_514b60
{
    float x;
    float y;
    float z;
};

struct Obj_514b60
{
    int f0;
    int f4;
    int kind;
    int fc;
    Vec3_514b60 pos;
};

struct Lib_514b60
{
    int FUN_4f1ec0(int);
};
extern char g_624bf8[];
extern char g_5e6664[];
extern char g_5e6670[];
int FUN_448cd0(const char *);
void FUN_409f90_b(Vec3_514b60 *);
void FUN_40a220(int);
void FUN_40a2d0(char *);
void FUN_405360(int, int, int, int, int, int);

void FUN_514b60(Obj_514b60 *o, Lib_514b60 *lib)
{
    char *tex = 0;
    int mesh = 0;
    int m;
    switch (o->kind)
    {
    case 9:
        tex = g_624bf8;
        mesh = FUN_448cd0(g_5e6664);
        break;
    case 10:
        tex = g_624bf8;
        mesh = FUN_448cd0(g_5e6670);
        break;
    }
    m = lib->FUN_4f1ec0(0x22);
    if (m && tex && mesh)
    {
        FUN_409f90_b(&o->pos);
        FUN_40a220(m);
        FUN_40a2d0(tex);
        FUN_405360(mesh, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_514b60)

struct Text_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
    void FUN_51be10(int);
};
extern char g_5cd868[];

struct Game_m3i_4035f0
{
    void FUN_440f70(int, int, int);
};
Game_m3i_4035f0 *FUN_4035f0();

struct Screen_4dd250
{
    int f0;
    int f4;
    char pad8[0x2c];
    Text_51b7b0 text;
    char pad35[0x14c - 0x35];
    Sprite_m3i_465860 sprite;
    char b1ec;
    char b1ed;

    bool FUN_4dd250();
};

bool Screen_4dd250::FUN_4dd250()
{
    b1ed = 0;
    b1ec = 0;
    f4 = 4;
    sprite.FUN_465860(0x440045, 0, 0x19, 0xb, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    text.FUN_51b7b0(g_5cd868, 0, 4);
    text.FUN_51be10(0xa);
    FUN_4035f0()->FUN_440f70(1, 0x1e, 7);
    return true;
}
KEEP_METHOD(bool, Screen_4dd250, FUN_4dd250, ())
