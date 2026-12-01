// Game functions from 0x4b99e0 upwards (forty-sixth batch).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Spr_m3at_51db70
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad[0xa0];
};

struct Tile_m3at_51db70
{
    int id;
    int a;
    int b;
};

extern Tile_m3at_51db70 g_5e70f8[];
extern const float g_59dccc;

struct Item_m3at_51db70
{
    int row;
    int visible;
    float alpha;
    char padc[0x30 - 0xc];
    int f30;
    int big;
    char pad38[0x3c - 0x38];
    int kind;
    int t40;
    int t44;
    int t48;
    int t4c;
    int t50;
    int t54;
    int t58;
    int t5c;
    char pad60[0xe0c - 0x60];
    Spr_m3at_51db70 spr[10];

    void FUN_51c160();
    void FUN_51c220();
    void FUN_51db70(float);
};

void Item_m3at_51db70::FUN_51db70(float a)
{
    alpha = a;
    spr[0].FUN_4659f0();
    if ((kind == 3 || kind == 5 || kind == 0 || kind == 6 || kind == 7) && t40 <= 0x71)
        spr[2].FUN_4659f0();
    spr[3].FUN_4659f0();
    spr[5].FUN_4659f0();
    if (kind != 3 && kind != 5)
    {
        spr[4].FUN_4659f0();
        spr[6].FUN_4659f0();
        spr[7].FUN_4659f0();
        spr[8].FUN_4659f0();
        spr[9].FUN_4659f0();
    }
    if (visible)
    {
        spr[0].FUN_465250();
        spr[2].FUN_465250();
        spr[3].FUN_465250();
        spr[4].FUN_465250();
        spr[5].FUN_465250();
        spr[6].FUN_465250();
        spr[7].FUN_465250();
        spr[8].FUN_465250();
        spr[9].FUN_465250();
        if (!big)
            spr[0].FUN_465860(0x440023, 0xa, 0xa, 4, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
        else
            spr[0].FUN_465860(0x440023, 0xb, 0xb, 4, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
        spr[0].FUN_465970();
        spr[2].FUN_465860(g_5e70f8[t40].id, g_5e70f8[t40].a, g_5e70f8[t40].b, 8, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
        if (!((kind == 3 || kind == 5 || kind == 0 || kind == 6 || kind == 7) && t40 > 0x71))
            spr[2].FUN_465970();
        if (kind == 2)
        {
            spr[3].FUN_465860(g_5e70f8[t44].id, g_5e70f8[t44].a, g_5e70f8[t44].b, 8, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
            spr[3].FUN_465970();
        }
        spr[5].FUN_465860(g_5e70f8[t4c].id, g_5e70f8[t4c].a, g_5e70f8[t4c].b, 8, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
        spr[5].FUN_465970();
        if (kind != 3 && kind != 5)
        {
            spr[4].FUN_465860(g_5e70f8[t48].id, g_5e70f8[t48].a, g_5e70f8[t48].b, 8, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
            spr[4].FUN_465970();
            spr[6].FUN_465860(g_5e70f8[t50].id, g_5e70f8[t50].a, g_5e70f8[t50].b, 9, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
            spr[6].FUN_465970();
            spr[7].FUN_465860(g_5e70f8[t54].id, g_5e70f8[t54].a, g_5e70f8[t54].b, 9, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
            spr[7].FUN_465970();
            if (kind != 4)
            {
                spr[8].FUN_465860(g_5e70f8[t58].id, g_5e70f8[t58].a, g_5e70f8[t58].b, 9, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
                spr[8].FUN_465970();
            }
            if (kind == 4 || kind == 1 || kind == 2 || kind == 6 || kind == 7 || kind == 0)
            {
                spr[9].FUN_465860(g_5e70f8[t5c].id, g_5e70f8[t5c].a, g_5e70f8[t5c].b, 9, 0, 99.0f, (float)row * g_59dccc - 1e+02f, 1.0f, 1.0f, 1.0f, 0);
                spr[9].FUN_465970();
            }
        }
    }
    if (f30)
        FUN_51c220();
    FUN_51c160();
}
KEEP_METHOD(void, Item_m3at_51db70, FUN_51db70, (float))

struct Sprite_m3at_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Panel_51ec80
{
    int count;
    char pad4[0x130a4 - 4];
    Item_m3at_51db70 items[15];
    char pad[0x2611c - 0x130a4 - 15 * 0x144c];
    signed char style;
    char pad2611d[3];
    Sprite_m3at_465860 icon;
    char pad26121[7];
    int f26128;
    char pad2612c[0x26668 - 0x2612c];
    float f26668;
    char big;

    void FUN_51ec80();
};

// NONMATCHING: esi/edi swapped between this and the loop counter/icon
void Panel_51ec80::FUN_51ec80()
{
    for (int i = 0; i < count; i++)
        items[i].FUN_51db70(f26668);
    if (f26128 == -1)
        return;
    icon.FUN_465250();
    switch (style)
    {
    case 2:
        if (big)
            icon.FUN_465860(0x44002d, 0xc, 0xc, 8, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        else
            icon.FUN_465860(0x440029, 0xc, 0xc, 8, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        break;
    case 1:
        if (big)
            icon.FUN_465860(0x44002d, 0xb, 0xb, 8, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        else
            icon.FUN_465860(0x440029, 0xb, 0xb, 8, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        break;
    case 0:
        if (big)
            icon.FUN_465860(0x44002d, 0xa, 0xa, 8, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        else
            icon.FUN_465860(0x440029, 0xa, 0xa, 8, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        break;
    }
}
KEEP_METHOD(void, Panel_51ec80, FUN_51ec80, ())

struct Mgr_m3at_7c23e0
{
    int f0;
};
extern Mgr_m3at_7c23e0 g_7c23e0;
extern int g_84b7f0;
int FUN_4e81d0(int, Mgr_m3at_7c23e0 *);

int FUN_4e8b20()
{
    int r = 0;
    int sum = 0;
    unsigned i;
    int avg;
    for (i = 0xe; i < 0x19; i++)
    {
        if (FUN_4e81d0(i, &g_7c23e0) != 7)
            sum += FUN_4e81d0(i, &g_7c23e0) + 1;
    }
    avg = sum / 11 - 1;
    if (avg >= 0 && avg != 7 && avg >= 4)
        r = 12;
    else
    {
        sum = 0;
        for (i = 5; i < 0xe; i++)
        {
            if (FUN_4e81d0(i, &g_7c23e0) != 7)
                sum += FUN_4e81d0(i, &g_7c23e0) + 1;
        }
        avg = sum / 9 - 1;
        if (avg >= 0 && avg != 7 && avg >= 4)
            r = 8;
        else
        {
            sum = 0;
            for (i = 0; i < 5; i++)
            {
                if (FUN_4e81d0(i, &g_7c23e0) != 7)
                    sum += FUN_4e81d0(i, &g_7c23e0) + 1;
            }
            avg = sum / 5 - 1;
            if (avg >= 0 && avg != 7 && avg >= 4)
                r = 4;
        }
    }
    if (g_84b7f0 <= 3)
        r += g_84b7f0;
    return r;
}
KEEP_FUNCTION(FUN_4e8b20)

struct Rec_m3at
{
    int f0;
    int laps;
    int count;
    int diff;
    char pad10[0x6c - 0x10];
    unsigned int bonus;
    int f70;
};

extern int g_5c6fe0[];
extern char g_5c2130[];
extern char g_5c18c4[];
extern char g_5b4a28[];
void FUN_429530(int, float, float, int, int);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cc00(int, int);
void FUN_42cce0(const char *);
void FUN_4bc990(int, int, int, const char *);

struct Race_4fdf90
{
    char pad0[0x100];
    int order[27];
    char pad16c[0x3a14 - 0x16c];
    Rec_m3at recs[8];
    char pad[0x760c - 0x3a14 - 8 * 0x74];
    float shown;
    int current;

    void FUN_4fdf90();
};

void Race_4fdf90::FUN_4fdf90()
{
    char text[0xc];
    char value[0xc];
    if (shown > 0.0f)
    {
        int v = recs[order[current]].diff;
        int x = 0x163;
        FUN_429530(g_5c6fe0[current], 0.0f, 0.0f, 2, 1);
        if (v < 0)
        {
            int px;
            v = -v;
            sprintf(text, g_5c2130, v);
            if (v >= 1000)
            {
                px = 0x154;
                x = 0x173;
            }
            else
                px = 0x184 - strlen(text) * 16;
            FUN_42ca60(3);
            FUN_42cc60(1.0f, 1.0f);
            FUN_42ccb0(1);
            FUN_42cc00(px, 0xc2);
            FUN_42cce0(g_5c18c4);
        }
        sprintf(value, g_5b4a28, v);
        FUN_4bc990(10, x, 0xd2, value);
        if (recs[order[current]].bonus > 0)
            FUN_429530(0x2b0016, 40.0f, -10.0f, 2, 1);
    }
}
KEEP_METHOD(void, Race_4fdf90, FUN_4fdf90, ())
