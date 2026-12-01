#include "matching.h"

struct Car_495520
{
    char pad[0x1c4];
    float speed;
    char pad1c8[0xd36 - 0x1c8];
    signed char boost;
};

extern int g_836174;
extern char g_836164[];
extern int g_78026c;
extern Car_495520 *g_799d18_c495520;
extern int g_836154[];
extern int g_8361b8;
extern int g_836178[];
char FUN_48b550(char *, int, int);
int FUN_450240();
void FUN_450650(int *, int *);
bool FUN_4960a0(Car_495520 *);

void FUN_495520()
{
    int sector;
    int lap;
    if (FUN_48b550(g_836164, g_836174, 0) && 0x10 == g_78026c && !FUN_450240())
    {
        Car_495520 *c = g_799d18_c495520;
        if (c->boost > 0 && c->speed * 216.72f > 10.0f)
        {
            FUN_450650(&sector, &lap);
            if (lap == 3)
            {
                sector++;
                lap = 0;
            }
            int add = 1;
            if (FUN_4960a0(c))
                add = 2;
            g_8361b8 += add;
            g_836154[lap] += add;
            g_836178[sector] += add;
        }
    }
}

KEEP_FUNCTION(FUN_495520)

extern int g_83db2c;
extern int g_83db04;
int FUN_42df70(int);
void FUN_43f900(int);
void FUN_440110(int, int);
int FUN_453310();
int FUN_4bfb20();
void FUN_43f8c0(int);
void FUN_4249f0(int);
void FUN_4b72f0(int);
int FUN_4552f0();
int FUN_458c10();
int FUN_43fa90();

// NONMATCHING: 3052 keeps 0 in esi for the state resets; the EXE stores immediates (0.88)
void FUN_49f1e0()
{
    switch (g_83db2c)
    {
    case 0:
        if (FUN_42df70(0x13))
        {
            FUN_43f900(0xb4);
            FUN_440110(3, 0x31);
            g_83db2c = 2;
        }
        break;
    case 2:
        if (FUN_453310())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            g_83db2c = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            g_83db2c = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_4552f0())
        {
            FUN_43f8c0(1);
            g_83db2c = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_458c10())
        {
            g_83db04 = 2;
            FUN_43f900(0xb4);
            return;
        }
        if (FUN_43fa90())
        {
            FUN_43f8c0(g_83db04);
            g_83db2c = 0;
        }
        break;
    }
}

KEEP_FUNCTION(FUN_49f1e0)

struct Rect_48f2d0
{
    int x0, y0, x1, y1;
};

struct Style_48f2d0
{
    char text[0x400];
    int font;
    int align;
    int timer;
    Rect_48f2d0 box;
    char wrap;
    char pad41d[3];
    int color;
    int scale_x;
    int scale_y;
    int shadow_x;
    int shadow_y;
    int shadow;
};

void FUN_48ee80(void *, const char *, ...);

struct Text_48f2d0
{
    char pad[0x4d];
    char boxed;
    char text[0x450 - 0x4e];
    int font;
    int align;
    int length;
    int timer;
    Rect_48f2d0 box;
    char wrap;
    char pad471[3];
    int color;
    int scale_x;
    int scale_y;
    int shadow;

    void FUN_48e510(int, int);
    void FUN_48f2d0(Style_48f2d0 *s);
};

void Text_48f2d0::FUN_48f2d0(Style_48f2d0 *s)
{
    FUN_48ee80(this, s->text);
    timer = s->timer;
    Rect_48f2d0 r = s->box;
    box = r;
    if (box.x1 - box.x0 > 0 && box.y1 - box.y0 > 0)
        boxed = 1;
    font = s->font;
    color = s->color;
    align = s->align;
    int sx = s->scale_x;
    int sy = s->scale_y;
    // the repeated scale_y stores make 3052 order these copies like the EXE
    scale_y = sy;
    scale_x = sx;
    scale_y = sy;
    scale_y = sy;
    wrap = s->wrap;
    FUN_48e510(s->shadow_x, s->shadow_y);
    shadow = s->shadow;
}

KEEP_METHOD(void, Text_48f2d0, FUN_48f2d0, (Style_48f2d0 *))

struct Item_7d68ac
{
    unsigned short id;
};

struct List_7d68ac
{
    char pad[0x18];
    Item_7d68ac *items[1];

    void FUN_453eb0(int, int);
};

struct Ctrl_988f40
{
    void FUN_434bc0(int, int);
    void FUN_434cd0();
    void FUN_434c10(int, int);
    void FUN_434c60(int);
};

struct Src_491fe0
{
    char pad[0x10];
    int a;
    int b;
    int c;
    int d;
};

extern List_7d68ac *g_7d68ac;
extern int g_659940;
extern Ctrl_988f40 g_988f40;

struct Menu_491fe0
{
    Src_491fe0 *first;
    int pad;
    Src_491fe0 *second;

    void FUN_491fe0(int which, int);
};

// NONMATCHING: the EXE reuses ecx for the member loads; 3052 keeps this in ecx.
void Menu_491fe0::FUN_491fe0(int which, int)
{
    switch (which)
    {
    case 0:
        if (g_7d68ac)
            g_7d68ac->FUN_453eb0(g_7d68ac->items[g_659940]->id, 0);
        break;
    case 1:
        g_988f40.FUN_434bc0(second->c, second->d);
        break;
    case 2:
        g_988f40.FUN_434cd0();
        break;
    case 4:
        g_988f40.FUN_434c10(first->a, first->b);
        break;
    case 8:
        g_988f40.FUN_434c60(1);
        break;
    case 9:
        g_988f40.FUN_434c60(0);
        break;
    case 10:
        g_988f40.FUN_434c60(2);
        break;
    }
}

KEEP_METHOD(void, Menu_491fe0, FUN_491fe0, (int, int))

struct Vec3_4a5b90
{
    float x, y, z;
};

struct Car_4a5b90
{
    char pad[0x10];
    unsigned char slot;
    char pad11[3];
    Vec3_4a5b90 pos;
    char pad20[0x5c - 0x20];
    int segment;
    char pad60[0xdd8 - 0x60];
    float fdd8;
    float fddc;
    char padde0[0x1054 - 0xde0];
    int index;
};

extern int g_780258;
extern Vec3_4a5b90 g_5c2560[];
extern Vec3_4a5b90 g_5c2530[];
extern Vec3_4a5b90 g_5c24d0[];
void FUN_4a5830();
void FUN_4f6e40(Car_4a5b90 *);
unsigned char FUN_456d60();
unsigned char FUN_45a2b0(int);
void FUN_43f730(Vec3_4a5b90 *, int *, int);

// NONMATCHING: FUN_4a5830 takes the car in esi (custom convention); needs it defined first.
void FUN_4a5b90(Car_4a5b90 *c)
{
    FUN_4a5830();
    FUN_4f6e40(c);
    c->fddc = c->fdd8 = 1.5f;
    if (g_780258 == 4)
    {
        Vec3_4a5b90 *dst = &c->pos;
        Vec3_4a5b90 *src;
        if (FUN_456d60() > 4)
            src = &g_5c2560[FUN_45a2b0(c->index) - FUN_456d60()];
        else
            src = &g_5c2530[FUN_45a2b0(c->index)];
        *dst = *src;
        FUN_43f730(dst, &c->segment, c->segment);
    }
    else
        c->pos = g_5c24d0[FUN_45a2b0(c->slot)];
}

KEEP_FUNCTION(FUN_4a5b90)
