// Game functions from 0x4b99e0 upwards (sixteenth batch).
#include "matching.h"

struct Wheel_m3p_48d970
{
    void FUN_48d970(void *, int, int, int, int, int, int, int);
    void FUN_48e250(float);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
};

struct Bar_m3p_446710
{
    void FUN_446710(int, int, int, int, int);
};
extern char g_5cae00[];

struct Screen_4d4fb0
{
    char pad0[0x37c];
    int count;
    Wheel_m3p_48d970 wheel;
    char pad381[0x9d8 - 0x381];
    Bar_m3p_446710 bar;
    char pad9d9[0xbe0 - 0x9d9];
    int offset;

    void FUN_4d3de0(int);
    void FUN_4d4430();
    bool FUN_4d4fb0();
    bool FUN_4d55e0();
};

bool Screen_4d4fb0::FUN_4d4fb0()
{
    int i;
    offset = 0x8a;
    wheel.FUN_48d970(g_5cae00, 1, 2, 1, 1, 7, 0, 0);
    wheel.FUN_48e250(19.0f);
    wheel.FUN_48e260(-180.0f, -50.0f);
    wheel.FUN_48e2a0(1);
    for (i = 0xb7; i <= 0xd8; i++)
        wheel.FUN_48e390(i);
    bar.FUN_446710(0x440060, 0x21, 10, 9, 1);
    FUN_4d3de0(0x16);
    count++;
    FUN_4d4430();
    return true;
}
KEEP_METHOD(bool, Screen_4d4fb0, FUN_4d4fb0, ())

bool Screen_4d4fb0::FUN_4d55e0()
{
    int i;
    offset = 0xc1;
    wheel.FUN_48d970(g_5cae00, 1, 2, 1, 1, 7, 0, 0);
    wheel.FUN_48e250(19.0f);
    wheel.FUN_48e260(-180.0f, -50.0f);
    wheel.FUN_48e2a0(1);
    for (i = 0xee; i <= 0xfb; i++)
        wheel.FUN_48e390(i);
    bar.FUN_446710(0x4400a4, 0xd, 10, 9, 1);
    FUN_4d3de0(0x19);
    count++;
    FUN_4d4430();
    return true;
}
KEEP_METHOD(bool, Screen_4d4fb0, FUN_4d55e0, ())

struct Box_4f02d0
{
    float x;
    float y;
    float z;
    float r;
};

struct Cam_4f02d0
{
    char pad0[0xb4];
    int view;
    int fb8;
    float zmin;
    float zmax;
};
float FUN_449e70(int, Box_4f02d0 *, Box_4f02d0 *);

// NONMATCHING: the EXE loads the radius first in the left bound test (0.96)
int FUN_4f02d0(Cam_4f02d0 *c, Box_4f02d0 *a, Box_4f02d0 *b)
{
    FUN_449e70(c->view, a, b);
    int vis = 0;
    if (!(c->zmin > a->r - b->z || 0.0f - b->z - a->r > c->zmax || b->r + b->x < -320.0f || b->x - b->r > 320.0f || -240.0f > b->y + b->r || b->y - b->r > 240.0f))
        vis = 1;
    return vis;
}
KEEP_FUNCTION(FUN_4f02d0)

struct Panel_m3p_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
    void FUN_51f280(int, int, int);
};

struct Slot_65f0c0
{
    int value;
    char pad4[0x10];
    int f14;
    char pad18[0x28];
};
extern Slot_65f0c0 g_65f0c0[5];
extern int g_672e00;
extern char g_672df8;
const char *FUN_465eb0(int);
void FUN_48ee80(char *, const char *, ...);

struct Screen_4db270
{
    char pad0[0x38];
    int f38;
    char pad3c[8];
    Panel_m3p_51e140 panel;
    char pad45[0x26161 - 0x45];
    char page;
    char pad26162[0x26204 - 0x26162];
    char title[0x40];

    void FUN_4db270();
};

void Screen_4db270::FUN_4db270()
{
    int i;
    for (i = 0; i < 5; i++)
    {
        if (page == 5)
            g_65f0c0[i].value = f38 + i + 1;
        panel.FUN_51e140(5, i, 0, 0, 0, 0, 1, i, 0, 1, 0, -1);
    }
    panel.FUN_51f280(0, 0, 1);
    const char *fmt = FUN_465eb0(0x343);
    FUN_48ee80(title, fmt, g_672e00);
    if (g_672df8)
    {
        g_672df8 = 0;
        if (g_65f0c0[0].f14 != -1)
            f38 = g_65f0c0[0].value - 1;
        else
            f38 = 0;
    }
}
KEEP_METHOD(void, Screen_4db270, FUN_4db270, ())

extern float g_6addac[7];

struct Lap_4ffe10
{
    char pad0[0x24];
    int rank;
    float f28;
    float f2c;
    char pad30[0x40 - 0x30];
    int f40;
    int f44;
    int f48;
};

struct Race_4ffe10
{
    int FUN_4ffe10(Lap_4ffe10 *);
};

int Race_4ffe10::FUN_4ffe10(Lap_4ffe10 *r)
{
    float d = r->f28 - r->f2c;
    int i;
    int max;
    for (i = 0; i < 7; i++)
    {
        if (d >= g_6addac[i])
            r->rank = i;
    }
    max = 6;
    if (r->f40)
        max = 4;
    if (r->f44)
        max -= 3;
    if (r->f48)
        max -= 4;
    if (r->rank > max)
        r->rank = max;
    if (r->rank < 0)
        r->rank = 0;
    return r->rank;
}
KEEP_METHOD(int, Race_4ffe10, FUN_4ffe10, (Lap_4ffe10 *))

struct Sprite_m3p_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Icon_5cd8f0
{
    int a;
    int b;
    int c;
};
extern Icon_5cd8f0 g_5cd8f0[];
void FUN_4249f0(int);

struct Screen_4dd990
{
    char pad0[0x22c];
    Sprite_m3p_465860 mark;
    char pad2cc[0x4ac - 0x2cc];
    Sprite_m3p_465860 icon;

    void FUN_4dd990(int);
};

void Screen_4dd990::FUN_4dd990(int k)
{
    icon.FUN_465250();
    icon.FUN_465860(g_5cd8f0[k].a, g_5cd8f0[k].b, g_5cd8f0[k].c, 5, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon.FUN_465970();
    if (k == 8)
    {
        mark.FUN_465250();
        mark.FUN_465860(0x440076, 2, 2, 4, 0, -84.0f, 110.0f, 1.0f, 1.0f, 1.0f, 0);
        mark.FUN_465970();
    }
    FUN_4249f0(1);
}
KEEP_METHOD(void, Screen_4dd990, FUN_4dd990, (int))
