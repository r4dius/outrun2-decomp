#include "matching.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

struct Corner_5ba990
{
    int v[6];
};

struct Group_64fe24
{
    int count;
    Corner_5ba990 *data;
    int handle;
    int pad[2];
};

extern Corner_5ba990 g_5ba990;
extern Group_64fe24 g_64fe24[3];
int FUN_406600(int);

// NONMATCHING: 3052 hoists the g_5ba990 loads out of the copy loop; the EXE reloads them.
void FUN_486220()
{
    Group_64fe24 *g = g_64fe24;
    for (int n = 3; n; n--, g++)
    {
        Corner_5ba990 *d = g->data;
        for (int i = 0; i < g->count * 6; i++)
            d[i] = g_5ba990;
    }
    g_64fe24[0].handle = FUN_406600(0x570027);
    g_64fe24[1].handle = FUN_406600(0x570028);
    g_64fe24[2].handle = FUN_406600(0x570029);
}

KEEP_FUNCTION(FUN_486220)

struct Pad_7f9460
{
    int FUN_55a930();
};

extern Pad_7f9460 g_7f9460;
extern int g_780258;
extern short g_8367bc;
extern int g_8367c0[11];
extern int g_836718;
extern int g_83679c;
extern int g_8369ac;
extern int g_8369b0;
extern int g_836798;
extern int g_8367a8;
unsigned char FUN_44c090();
void FUN_46c2d0(int);
void FUN_49fa60();
void FUN_49a650();
void FUN_44c0d0();
void FUN_4efb50(int);
void FUN_43f900(int);
void FUN_401050();
void FUN_440110(int, int);

void FUN_49c780()
{
    if (g_7f9460.FUN_55a930())
        FUN_46c2d0(FUN_44c090());
    FUN_49fa60();
    FUN_49a650();
    FUN_44c0d0();
    FUN_49a650();
    FUN_4efb50(0);
    if (g_780258 == 3 || g_780258 == 4)
    {
        FUN_43f900(0xb4);
        g_8367bc = 0x168;
    }
    else
    {
        FUN_43f900(0x78);
        g_8367bc = 0x12c;
    }
    FUN_401050();
    memset(g_8367c0, 0, sizeof(g_8367c0));
    g_836718 = 5;
    g_83679c = 0;
    g_8369ac = 0;
    g_8369b0 = 0;
    g_836798 = 0;
    g_8367a8 = 5;
    FUN_440110(1, 0x1c);
}

KEEP_FUNCTION(FUN_49c780)

struct Rect_48f1b0
{
    int x0, y0, x1, y1;
};

struct Text_48f1b0
{
    char pad[0x4d];
    char boxed;
    char text[0x450 - 0x4e];
    int font;
    int align;
    int length;
    int timer;
    Rect_48f1b0 box;
    char wrap;
    char pad471[3];
    int color;
    int scale_x;
    int scale_y;
};

void FUN_48f1b0(Text_48f1b0 *t, const char *fmt, int timer, Rect_48f1b0 box, char wrap, int font, int align,
                int color, int scale_x, int scale_y, ...)
{
    va_list args;
    va_start(args, scale_y);
    _vsnprintf(t->text, 0x400, fmt, args);
    int len = strlen(fmt);
    t->timer = timer;
    t->length = len;
    t->box = box;
    if (t->box.x1 - t->box.x0 > 0 && t->box.y1 - t->box.y0 > 0)
        t->boxed = 1;
    t->font = font;
    t->color = color;
    t->align = align;
    t->scale_x = scale_x;
    t->scale_y = scale_y;
    t->wrap = wrap;
}

KEEP_FUNCTION(FUN_48f1b0)

extern int g_842860;
extern int g_842830;
extern int g_842820;
extern int g_687774;
extern int g_687778;
extern int g_842888;
void FUN_428600();
void FUN_49a650(int);
void FUN_4285a0(int);
int FUN_428320(int, int, int);

void FUN_4b7660()
{
    FUN_428600();
    FUN_49a650();
    FUN_49a650(1);
    g_842860 = 0;
    g_842830 = 1;
    g_842820 = 0;
    FUN_4285a0(g_687774);
    g_687774 = -1;
    FUN_4285a0(g_687778);
    g_687778 = -1;
    if (g_687774 < 0)
        g_687774 = FUN_428320(0x330001, 1, 0);
    if (g_687778 >= 0)
    {
        if (g_842888 == 1)
            return;
        FUN_4285a0(g_687778);
        g_687778 = -1;
    }
    g_687778 = FUN_428320(0x330000, 1, 0);
    g_842888 = 1;
}

KEEP_FUNCTION(FUN_4b7660)

struct Flags_48c290
{
    unsigned int low : 6;
    unsigned int night : 1;
    unsigned int high : 25;
};

struct Car_48c290
{
    int pad;
    Flags_48c290 flags;
    char pad8[0x12 - 8];
    char course;
};

extern Car_48c290 *g_799d18_c48c290;
extern int g_68ea10[];
extern int g_8303a0;
extern int g_8303a4;
extern int g_8303a8;
void FUN_4401d0(int);
void FUN_440330(int, int);

struct Menu_48c290
{
    int open;
    int current;
    char course;
    char pad9[0x90 - 9];
    char mode;

    void FUN_48c290(int index, char course, char mode);
};

// NONMATCHING: 3052 orders the two char argument loads and the early-return test differently.
void Menu_48c290::FUN_48c290(int index, char c, char m)
{
    if (index == current)
    {
        if (c == course && m == mode)
            return;
        mode = m;
        course = c;
        Car_48c290 *car = g_799d18_c48c290;
        car->course = c;
        car->flags.night = m == 0;
        return;
    }
    mode = m;
    current = index;
    course = c;
    if (open)
    {
        open = 0;
        FUN_4401d0(0x181);
        FUN_440330(8, 0x18);
    }
    int cur = current;
    int i = cur + 1;
    if (i >= 30)
        i = 0;
    int next = g_68ea10[i];
    i = cur - 1;
    if (i < 0)
        i = 29;
    int now = g_68ea10[cur];
    int prev = g_68ea10[i];
    g_8303a8 = next;
    g_8303a0 = now;
    g_8303a4 = prev;
}

KEEP_METHOD(void, Menu_48c290, FUN_48c290, (int, char, char))

struct Obj_4aacd0
{
    char pad[0x50];
    float f50;
    char pad54[0x60 - 0x54];
    int f60;
    char pad64[0x74 - 0x64];
    float f74;
    int f78;
    int f7c;
    int f80;
    char pad84[0x90 - 0x84];
    float f90;
    int f94;
    int f98;
    int f9c;
    int fa0;
    char pada4[0xbc - 0xa4];
    int fbc;
    int fc0;
    int fc4;
    char padc8[0xd0 - 0xc8];
    int fd0;
};

void FUN_409f90(void *);
void FUN_40a290(float, float, float);
void FUN_40a360(float, float, float);
void FUN_40a0d0(void *);
void FUN_40a010();
void FUN_429780(int, int *, int *);

void FUN_4aacd0(Obj_4aacd0 *o)
{
    FUN_409f90(o);
    FUN_40a290(0.0f, 2.0f, 0.0f);
    FUN_40a360(1.5f, 1.5f, 1.5f);
    FUN_40a0d0(o);
    FUN_40a010();
    o->f80 = -1;
    o->f60 = -1;
    o->f90 = 1.5f;
    o->f78 = 0xd6;
    o->f7c = 0;
    o->f74 = 0.0f;
    o->f94 = 1;
    FUN_429780(0x2c0006, &o->f9c, &o->fa0);
    o->f98 = o->f9c;
    o->fbc = 1;
    o->fc0 = 0;
    o->f50 = 1.0f;
    o->fc4 = 1;
}

KEEP_FUNCTION(FUN_4aacd0)

void FUN_4ab690(Obj_4aacd0 *o)
{
    FUN_409f90(o);
    FUN_40a290(0.0f, 2.0f, 0.0f);
    FUN_40a360(1.5f, 1.5f, 1.5f);
    FUN_40a0d0(o);
    FUN_40a010();
    o->f80 = -1;
    o->f60 = -1;
    o->f90 = 3.5f;
    o->f78 = 0;
    o->f7c = 0;
    o->f74 = 0.0f;
    o->f94 = 1;
    FUN_429780(0x2c0006, &o->f9c, &o->fa0);
    o->f50 = 0.75f;
    o->fc0 = 0;
    o->fd0 = 0;
    o->f98 = o->f9c;
    o->fbc = 1;
    o->fc4 = 1;
    o->f74 = 0.0f;
}

KEEP_FUNCTION(FUN_4ab690)

struct Pair_5c6b7c
{
    signed char a;
    signed char b;
};

extern char g_842828;
extern char g_842850;
extern signed char g_842851;
extern signed char g_842874;
extern signed char g_84286c;
extern Pair_5c6b7c g_5c6b7c[];
unsigned char FUN_49eee0();
void FUN_429530(int, float, float, int, int);

void FUN_4b7030()
{
    if (g_842828)
    {
        int a, b, c, d;
        if (g_842850)
        {
            a = g_842874 + 10;
            b = g_84286c + 0x19;
            c = g_5c6b7c[g_842851].b + 0x1b;
            d = g_5c6b7c[g_842851].a + 0x1d;
        }
        else
        {
            a = FUN_49eee0() + 10;
            b = 0x19;
            c = 0x1c;
            d = 0x1e;
        }
        FUN_429530(0x32000c, 0.0f, 0.0f, 2, 0);
        FUN_429530(0x32000c, 0.0f, 0.0f, 2, a);
        FUN_429530(0x32000c, 0.0f, 0.0f, 2, b);
        FUN_429530(0x32000c, 0.0f, 0.0f, 2, c);
        FUN_429530(0x32000c, 0.0f, 0.0f, 2, d);
    }
}

KEEP_FUNCTION(FUN_4b7030)

extern int g_7f8b28;
extern short g_7f8b2c;
extern int g_5afd40[];
void FUN_4294c0(int, float *, float *);

void FUN_45bdf0()
{
    if (g_7f8b28 > 0)
    {
        int y;
        if (g_7f8b28 > 0x5a)
            y = -0x9c - (int)((1.0f - (g_7f8b28 - 0x5a) * 0.0333333313f) * -384.0f);
        else
            y = 0xe4;
        float h = 0.0f;
        float w = 0.0f;
        FUN_4294c0(g_5afd40[g_7f8b2c], &w, &h);
        FUN_429530(g_5afd40[g_7f8b2c], (float)y - 320.0f + w, h - 147.0f, 9, 0);
    }
}

KEEP_FUNCTION(FUN_45bdf0)

struct Ghost_47f260
{
    int magic;
    char pad[0x24];
    char b28;
    char pad29[8];
    char b31;
};

struct CarFlags_47f260
{
    unsigned int low : 20;
    unsigned int ghost : 2;
    unsigned int high : 10;
};

struct Car_47f260
{
    char pad[0x11];
    char b11;
    char b12;
    char pad13[0xc5c - 0x13];
    CarFlags_47f260 flags;
};

struct Entry_47f260
{
    Car_47f260 *car;
    char pad[0x38];
};

struct Rec_80fb48
{
    char pad[0x90];
    Ghost_47f260 *ghost;
    int f94;
    int pad98;
    int car;
    int fa0;
};

extern Rec_80fb48 g_80fb48[];
extern unsigned char g_79fb48[];
extern Entry_47f260 g_799b38_e47f260[];

// NONMATCHING: 3052 schedules the record address (add vs lea) differently.
void FUN_47f260(int car, int slot, int, Ghost_47f260 *g)
{
    if (g->magic != 0x544f4851)
    {
        int k = slot + 9;
        g_80fb48[slot].ghost = 0;
        Car_47f260 *c = g_799b38_e47f260[k].car;
        if (g_79fb48[k] & 3)
            c->flags.ghost = 0;
        return;
    }
    Car_47f260 *c = g_799b38_e47f260[car].car;
    Rec_80fb48 *r = &g_80fb48[slot];
    r->car = car;
    r->ghost = g;
    r->f94 = 0;
    r->fa0 = 0;
    if (g_79fb48[car] & 3)
    {
        c->flags.ghost = slot % 2 + 1;
        c->b11 = g->b28;
        c->b12 = g->b31;
    }
}

KEEP_FUNCTION(FUN_47f260)

extern int g_7f2434;
extern int g_7f246c;
extern int g_7f2474;
extern int g_7f24ec[8];
extern int g_7f2428;
extern int g_7f2430;
extern int g_7f2470;
extern int g_7f24c8;
extern int g_7f24d0;
extern int g_7f24d4;
extern int g_7f24e8;
extern int g_7f24e4;
extern int g_7f2478;
extern int g_7f2438;
extern int g_7f244c;
extern int g_7f243c;
extern int g_7f2450;
extern int g_7f2440;
extern int g_7f2454;
extern int g_7f2444;
extern int g_7f2458;
extern int g_7f2448;
extern int g_7f245c;
extern int g_7f247c;
extern int g_7f2460;
extern int g_7f2464;
extern int g_7f2468;
extern int g_7f2524;
extern int g_7f2528;

// NONMATCHING: the EXE builds -1 and the memset zero in ecx; 3052 reuses eax.
void FUN_45c010()
{
    g_7f2474 = g_7f246c = g_7f2434 = -1;
    memset(g_7f24ec, 0, sizeof(g_7f24ec));
    g_7f2428 = 3;
    g_7f2430 = 0;
    g_7f2470 = 0;
    g_7f24c8 = 0;
    g_7f24d0 = 0;
    g_7f24d4 = 0;
    g_7f24e8 = 0;
    g_7f24e4 = 0;
    g_7f2478 = 0;
    g_7f2438 = 0;
    g_7f244c = 0;
    g_7f243c = 0;
    g_7f2450 = 0;
    g_7f2440 = 0;
    g_7f2454 = 0;
    g_7f2444 = 0;
    g_7f2458 = 0;
    g_7f2448 = 0;
    g_7f245c = 0;
    g_7f247c = 0;
    g_7f2460 = 0;
    g_7f2464 = 0;
    g_7f2468 = 0;
    g_7f2524 = 0;
    g_7f2528 = 0;
}

KEEP_FUNCTION(FUN_45c010)
