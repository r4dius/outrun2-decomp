#include "matching.h"
#include <stdlib.h>

struct Sound_8421e0
{
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

extern int g_8421d8;
extern Sound_8421e0 g_8421e0;

void FUN_4b01e0()
{
    switch (g_8421d8)
    {
    case 1:
        g_8421e0.FUN_465860(0x2b0040, -1, -1, 10, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        g_8421e0.FUN_465970();
        break;
    case 2:
        g_8421e0.FUN_465860(0x2b0041, -1, -1, 10, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        g_8421e0.FUN_465970();
        break;
    case 3:
        g_8421e0.FUN_465860(0x2b0042, -1, -1, 10, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        g_8421e0.FUN_465970();
        break;
    }
}

KEEP_FUNCTION(FUN_4b01e0)

void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *, ...);

struct Text_48f3c0
{
    char pad[0x34];
    float x;
    float y;
    char pad3c[0x4c - 0x3c];
    char visible;
    char custom;
    char text[0x450 - 0x4e];
    int font;
    int align;
    int timer;
    int limit;
    char pad460[0x474 - 0x460];
    int color;
    float scale_x;
    float scale_y;
    int shadow;

    void FUN_48f0b0();
    void FUN_48f040();
    void FUN_48f3c0();
};

void Text_48f3c0::FUN_48f3c0()
{
    if (!visible)
        return;
    FUN_42ca60(font);
    FUN_42cc60(scale_x, scale_y);
    FUN_42ccb0(align);
    FUN_42cca0(color);
    FUN_42c360(shadow);
    if (custom)
    {
        FUN_48f0b0();
        return;
    }
    if (timer > 0 && (!limit || timer < limit))
    {
        FUN_42cc00((int)x, (int)y);
        FUN_42cdd0("%s", text);
        return;
    }
    if (timer > limit && limit > 1)
        FUN_48f040();
}

KEEP_METHOD(void, Text_48f3c0, FUN_48f3c0, ())

extern unsigned int g_850b18;

struct Rule_490fd0
{
    int pad;
    char kind;
    char value;
    char pad6[2];
    char b8;
    char b9;
    char pada;
    char bb;

    void FUN_490fd0();
};

void Rule_490fd0::FUN_490fd0()
{
    srand(g_850b18);
    kind = rand() % 4;
    if (kind == 3)
        kind = 0;
    switch (kind)
    {
    case 0:
        value = rand() % 2;
        break;
    case 1:
        value = rand() % 20;
        break;
    case 2:
        value = rand() % 4;
        break;
    }
    b8 = rand() % 2;
    b9 = rand() % 100 >= 50;
    bb = rand() % 100 >= 50;
}

KEEP_METHOD(void, Rule_490fd0, FUN_490fd0, ())

struct Cam_4ab1f0
{
    char pad[0xb0];
    int fb0;
    int fb4;
    char padb8[0x140 - 0xb8];
    char matrix[0x40];
};

struct Obj_4ab1f0
{
    char pad[0x40];
    char pos[0x14];
    unsigned char flags;
    char pad55[0x7c - 0x55];
    int f7c;
    int f80;
    char pad84[0x94 - 0x84];
    int f94;
    int count;
    int pad9c;
    int limit;
};

extern Cam_4ab1f0 *g_79f574;
void FUN_409f90(void *);
float FUN_449940(int, int, void *, float *);
void FUN_40a010();
void FUN_429530(int, float, float, int, int);

void FUN_4ab1f0(Obj_4ab1f0 *o)
{
    float v[3];
    Cam_4ab1f0 *c = g_79f574;
    o->f7c = 2;
    o->f80 = -1;
    if ((o->flags & 1) && o->f94)
    {
        FUN_409f90(c->matrix);
        FUN_449940(c->fb0, c->fb4, o->pos, v);
        FUN_40a010();
        FUN_429530(0x2c0000, v[0], -v[1], 5, o->count);
        if (++o->count >= o->limit)
            o->count = o->limit + 1;
    }
}

KEEP_FUNCTION(FUN_4ab1f0)

extern char g_836ce8;
extern int g_780258;
int FUN_43f8f0();
void FUN_424b40();
void FUN_440a30(int, int);
void FUN_440d90();
void FUN_4249f0(int);
void FUN_417f80();
void FUN_49a650();

void FUN_499d90()
{
    g_836ce8 = 0;
    if (FUN_43f8f0() == 15)
    {
        FUN_424b40();
        FUN_440a30(8, 0x18);
        FUN_440a30(0x18d, 1);
        FUN_440a30(0x186, 1);
        FUN_440a30(0x187, 1);
        FUN_440a30(0x182, 1);
        FUN_440a30(0x20, 0xfa);
        FUN_440a30(0x11a, 0x1a);
        FUN_440a30(0x16a, 0x15);
    }
    else
        FUN_440d90();
    if (g_780258 != 6 && g_780258 != 4)
        FUN_4249f0(0x82);
    if (FUN_43f8f0() != 0x11 && FUN_43f8f0() != 0x12)
    {
        FUN_417f80();
        FUN_49a650();
    }
}

KEEP_FUNCTION(FUN_499d90)

void FUN_440330(int, int);
void FUN_4401d0(int);

void FUN_49ad00()
{
    FUN_440330(8, 0x18);
    FUN_440330(0x16a, 0x15);
    FUN_4401d0(0x18a);
    FUN_4401d0(1);
    FUN_4401d0(0x167);
    FUN_4401d0(0x181);
    FUN_4401d0(0x186);
    FUN_4401d0(0x187);
    FUN_4401d0(0x18d);
    FUN_4401d0(0x184);
    FUN_4401d0(0x185);
    FUN_4401d0(0x17f);
    FUN_4401d0(0x183);
    FUN_4401d0(0x191);
    FUN_4401d0(0x190);
    FUN_4401d0(0x192);
    FUN_4401d0(0x193);
    FUN_4401d0(0x194);
}

KEEP_FUNCTION(FUN_49ad00)

struct Obj_4aa560
{
    char pad[0x5c];
    int kind;
    int f60;
    char pad64[0x74 - 0x64];
    float f74;
    int f78;
    int f7c;
    int f80;
    char pad84[0x90 - 0x84];
    float scale;
    int f94;
    int f98;
    int f9c;
    int fa0;
    int fa4;
};

Obj_4aa560 *FUN_4f0660();
void FUN_40a290(float, float, float);
void FUN_40a360(float, float, float);
void FUN_40a0d0(void *);
void FUN_429780(int, int *, int *);

void FUN_4aa560()
{
    Obj_4aa560 *o = FUN_4f0660();
    FUN_409f90(o);
    FUN_40a290(0.0f, 1.0f, 0.0f);
    FUN_40a360(1.0f, 1.0f, 1.0f);
    FUN_40a0d0(o);
    FUN_40a010();
    o->f80 = -1;
    o->f60 = -1;
    o->f78 = 0xd6;
    o->f7c = 0;
    o->scale = 1.0f;
    if (o->kind == 10)
        o->scale = 3.0f;
    o->fa4 = 0;
    o->f74 = 0.0f;
    o->f94 = 1;
    FUN_429780(0x2c0000, &o->f9c, &o->fa0);
    o->f98 = o->f9c;
}

KEEP_FUNCTION(FUN_4aa560)

extern int g_842840;
extern int g_842860;
extern int g_842830;
extern int g_842820;
extern char g_842875;
extern int g_842878;
extern int g_84285c;
extern int g_84287c;
extern int g_84282c;
extern char g_842850;
extern char g_842874;
extern char g_84286c;
extern char g_842828;
extern int g_842864;
extern int g_842870;
extern char g_842851;
void FUN_40ec60(int);
void FUN_43f940(int);
void FUN_44c0a0(int);
void FUN_49fa60();
void FUN_44c0d0();
void FUN_4efb50(int);
void FUN_49b2a0(int);
int FUN_455c20();
int FUN_428320(int, int, int);

void FUN_4b7380()
{
    int sound;
    FUN_40ec60(-1);
    FUN_43f940(0);
    FUN_44c0a0(0);
    FUN_49fa60();
    FUN_49a650();
    FUN_44c0d0();
    FUN_49a650();
    FUN_4efb50(0);
    FUN_49b2a0(60);
    g_842840 = 0;
    g_842860 = 0;
    g_842830 = 1;
    g_842820 = 0;
    FUN_455c20();
    int h = FUN_428320(sound, 4, 1);
    g_842875 = 0;
    g_842878 = 0;
    g_84285c = 0;
    g_84287c = 0;
    g_84282c = 0;
    g_842850 = 0;
    g_842874 = 0;
    g_84286c = 0;
    g_842828 = 0;
    g_842864 = h;
    g_842870 = 1;
    g_842851 = 3;
}

KEEP_FUNCTION(FUN_4b7380)

struct Vec3_4704a0
{
    float x, y, z;
};

struct Car_4704a0
{
    int id;
    unsigned int flags;
    char pad8[0x14 - 8];
    Vec3_4704a0 pos;
    char pad20[0xb62 - 0x20];
    short wb62;
    short wb64;
    char padb66[0xb6c - 0xb66];
    char bb6c;
    char bb6d;
    char padb6e[0xc5c - 0xb6e];
    unsigned int flags2;
    char padc60[0xc90 - 0xc60];
    char mc90[0x40];
    char mcd0[0x58];
    Vec3_4704a0 start;
    char padd34[0x10d0 - 0xd34];
    int f10d0;
    int f10d4;
    char pad10d8[8];
    float f10e0;
};

void FUN_46f350(Car_4704a0 *);
void FUN_40a060(void *);
void FUN_440bd0(int, int);

void FUN_4704a0(Car_4704a0 *c)
{
    c->f10d0 = -1;
    c->f10e0 = -1.0f;
    c->f10d4 = 0;
    FUN_46f350(c);
    c->flags = (c->flags & ~0x63) | 0x80;
    c->wb62 = g_780258 == 4 ? 0 : 0x3c;
    c->wb64 = 0;
    c->bb6c = 0;
    c->bb6d = 0;
    c->flags2 &= ~0x18001;
    FUN_40a060(c->mc90);
    FUN_40a060(c->mcd0);
    c->start = c->pos;
    FUN_440bd0(c->id, 0x40);
}

KEEP_FUNCTION(FUN_4704a0)

struct Obj_4a8a90
{
    char pad[0x50];
    float scale;
    unsigned int flags;
    char pad58[0x5c - 0x58];
    int type;
    char pad60[4];
    int kind;
};

void FUN_4044a0();
void FUN_4044e0(int);
void FUN_405360(int, int, int, int, int, int);
void FUN_4044c0();

void FUN_4a8a90(Obj_4a8a90 *o)
{
    if (o->type == 0x38 || (!(o->flags & 2) && (o->flags & 1)))
    {
        FUN_409f90(o);
        FUN_4044a0();
        if (o->kind == 0x1ee0001 || o->kind == 0x1ee000d)
        {
            o->scale = 2.0f;
            FUN_40a360(2.0f, 2.0f, 2.0f);
        }
        else if (o->kind == 0x1ee0004)
        {
            o->scale = 0.75f;
            FUN_40a360(0.75f, 0.75f, 0.75f);
        }
        if (o->kind == 0x570021)
            FUN_4044e0(9);
        else
            FUN_4044e0(8);
        FUN_405360(o->kind, 0, 0, 0, -1, 0);
        FUN_4044c0();
        FUN_40a010();
    }
}

KEEP_FUNCTION(FUN_4a8a90)

struct Car_45d2a0
{
    char pad[0x64];
    short progress;
};

struct Obj_45d2a0
{
    char pad[0x40];
    char pos[0x1c];
    int type;
    char pad60[0x3f8 - 0x60];
    int finished;
};

struct Entry_45d2a0
{
    Obj_45d2a0 *obj;
    char pad[0x38];
};

extern Car_45d2a0 *g_799d18_car;
extern char g_7f8a6d;
extern char g_7f8a6e;
extern char g_7f8a6c;
extern short g_7f8a68;
extern short g_7f8a6a;
extern unsigned char g_79fb68[];
extern Entry_45d2a0 g_79a2b8[];
extern int g_7f8afc;
unsigned short FUN_43f370(void *);

void FUN_45d2a0()
{
    Car_45d2a0 *me = g_799d18_car;
    g_7f8a6d = 0;
    Entry_45d2a0 *e = g_79a2b8;
    for (int i = 0; i < 0xfa; e++, i++)
    {
        if ((g_79fb68[i] & 3) == 2)
        {
            Obj_45d2a0 *o = e->obj;
            if (o->type == 5)
            {
                int d = FUN_43f370(o->pos);
                if (d >= g_7f8a68 && d <= g_7f8a6a)
                {
                    if (d < me->progress)
                        g_7f8a6d++;
                    if (o->finished)
                        g_7f8a6e++;
                }
            }
        }
    }
    g_7f8afc = (int)((float)(g_7f8a6d - g_7f8a6e) / (float)g_7f8a6c * 560000.0f);
}

KEEP_FUNCTION(FUN_45d2a0)

extern char g_8367c0;
extern char g_8367c1;
extern char g_8367c2;
extern char g_8367c3;
extern char g_8367c4;
extern char g_8367c5;
extern char g_8367c6;
extern char g_8367c7;
extern char g_8367c8;
extern char g_8367c9;
void FUN_448ad0(int, int);

void FUN_499c00()
{
    FUN_448ad0(0x87, 8);
    g_8367c0 = 1;
    FUN_448ad0(0x83, 8);
    g_8367c1 = 1;
    FUN_448ad0(0x88, 8);
    g_8367c2 = 1;
    FUN_448ad0(0x85, 8);
    g_8367c3 = 1;
    FUN_448ad0(0x82, 8);
    g_8367c4 = 1;
    FUN_448ad0(0x84, 8);
    g_8367c5 = 1;
    FUN_448ad0(0x89, 8);
    g_8367c6 = 1;
    FUN_448ad0(0x81, 8);
    g_8367c7 = 1;
    FUN_448ad0(0x86, 8);
    g_8367c8 = 1;
    FUN_448ad0(0x80, 8);
    g_8367c9 = 1;
}

KEEP_FUNCTION(FUN_499c00)
