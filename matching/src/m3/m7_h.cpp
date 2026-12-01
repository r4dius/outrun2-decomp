// Game functions of the m7 share (eighth batch: menu list rows).
#include "matching.h"
#include <string.h>

const char *FUN_465eb0(int);

struct Sprite_m7h
{
    int f0;

    void FUN_465250();
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Panel_m7h
{
    int f0;
    int on;
    int f8;
    float f38;
    float x;
    float f40;
    float f44;
    float x2;
    float f4c;
    float f50;
    float f54;
    float f58;
    int f5c;
    int f60;

    void FUN_51f0d0(Panel_m7h *src);
    void FUN_51c380(int i);
};

struct Row_m7h
{
    char pad0[0x2c];
    Panel_m7h panel;
    char pad64[0xe38 - 0x64];
    Sprite_m7h s0;
    char pade3c[0xf78 - 0xe3c];
    Sprite_m7h s2;
    char padf7c[0x1018 - 0xf7c];
    Sprite_m7h s3;
    char pad101c[0x10b8 - 0x101c];
    Sprite_m7h s4;
    char pad10bc[0x1158 - 0x10bc];
    Sprite_m7h s5;
    char pad115c[0x11f8 - 0x115c];
    Sprite_m7h s6;
    char pad11fc[0x1298 - 0x11fc];
    Sprite_m7h s7;
    char pad129c[0x1338 - 0x129c];
    Sprite_m7h s8;
    char pad133c[0x13d8 - 0x133c];
    Sprite_m7h s9;
    char pad13dc[0x144c - 0x13dc];
};

struct Item_m7h
{
    char pad[0x8c];

    void FUN_4edaf0(const char *, int, int, int, int);
};

struct Text_m7h
{
    virtual void v0();
    virtual void v1();

    void FUN_48ef40(int);
};

void FUN_48f280(Text_m7h *t, const char *format, int a, int b, ...);

extern const char g_6255d5[];
extern const char g_5e70f8[];

struct List_m7h
{
    int count;
    Row_m7h rows[15];
    Row_m7h rows2[14];
    char pad24cc0[0x26118 - 4 - 29 * 0x144c];
    const char *label;
    char f2611c;
    char pad2611d[3];
    Sprite_m7h sprite;
    char pad26124[0x261c0 - 0x26124];
    Text_m7h text;
    char pad261c4[0x2664c - 0x261c4];
    int kind2;
    int kind;
    char f26654;
    char f26655;
    char f26656;
    char pad26657;
    int f26658;
    int f2665c;
    float f26660;
    float f26664;
    float f26668;
    char f2666c;
    char f2666d;
    char pad2666e[2];
    Item_m7h items[15];

    void FUN_51c440(int k, char flag);
    void FUN_51f280(char mode, char start, char clamp);
};

void List_m7h::FUN_51c440(int k, char flag)
{
    for (int i = 0; i < 15; i++)
    {
        rows[i].panel.f60 = 0;
        rows2[i].panel.f60 = 0;
        items[i].FUN_4edaf0(g_6255d5, 0, 0, 0x90, -1);
    }
    count = 0;
    label = g_5e70f8;
    kind = k;
    f26654 = 0;
    f26655 = 0;
    f26658 = 0;
    f2611c = 0;
    f2666d = 0;
    f26660 = 0.0f;
    f26664 = 0.0f;
    f26668 = 0.0f;
    f2666c = 0;
    kind2 = k;
    text.v1();
    const char *s = FUN_465eb0(0x343);
    FUN_48f280(&text, s, 9, 0xff3f474a);
    text.FUN_48ef40(0xb);
    switch (k)
    {
    case 1:
        f2665c = 5;
        sprite.FUN_465860(0x440029, 0, 0xa, 8, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        sprite.FUN_465970();
        break;
    case 4:
        f2666c = 1;
    case 2:
    default:
        f2665c = 6;
        sprite.FUN_465860(0x44002d, 0, 0xa, 8, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        sprite.FUN_465970();
        break;
    case 3:
    case 5:
        break;
    case 6:
        f2666c = 1;
        break;
    }
    if (kind == 0)
        f26654 = 1;
    if (flag)
        f26656 = 1;
    else
        f26654 = 1;
}
KEEP_METHOD(void, List_m7h, FUN_51c440, (int, char))

// NONMATCHING: 0.90: EXE strength-reduces the row stores from panel+0x10 (x), ours from panel+0xc; Vec3 member grouping does not move it
void List_m7h::FUN_51f280(char mode, char start, char clamp)
{
    int lim = (f2666c != 0) + 5;
    int i;
    for (i = 0; i < count; i++)
    {
        rows2[i].s0.FUN_465250();
        rows2[i].s2.FUN_465250();
        rows2[i].s3.FUN_465250();
        rows2[i].s4.FUN_465250();
        rows2[i].s5.FUN_465250();
        rows2[i].s6.FUN_465250();
        rows2[i].s7.FUN_465250();
        rows2[i].s8.FUN_465250();
        rows2[i].s9.FUN_465250();
    }
    switch (mode)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    case 7:
    case 8:
    case 9:
    case 10:
        for (i = 0; i < count; i++)
            rows2[i].panel.FUN_51f0d0(&rows[i].panel);
        break;
    }
    for (i = 0; i < count; i++)
    {
        float x = (float)i * 36.0f - 100.0f - (float)start * 36.0f;
        rows2[i].panel.on = 0;
        rows2[i].panel.f38 = 99.0f;
        rows2[i].panel.x = x;
        rows2[i].panel.f40 = 0.0f;
        rows2[i].panel.f44 = 99.0f;
        rows2[i].panel.x2 = x;
        rows2[i].panel.f4c = 0.0f;
        rows2[i].panel.f50 = 0.0f;
        rows2[i].panel.f54 = 0.0f;
        rows2[i].panel.f58 = 0.0f;
        rows2[i].panel.f5c = 1;
    }
    int n;
    if (clamp)
    {
        n = count;
        if (n > lim)
            n = lim;
    }
    else
        n = lim;
    int end = start + n;
    for (i = start; i < end; i++)
    {
        rows2[i].panel.on = 1;
        rows2[i].panel.FUN_51c380(i);
    }
}
KEEP_METHOD(void, List_m7h, FUN_51f280, (char, char, char))

// ---------------------------------------------------------------- 4e6c80

struct Game_4e6c80
{
    int FUN_442ef0();
};

Game_4e6c80 *FUN_4035f0();

struct Car_4e6c80
{
    bool FUN_447520(int);
};

struct Entry_4e6c80
{
    int name;
    int id;
};

struct Pick_4e6c80
{
    int FUN_4461c0();
};

struct Menu_4e6c80
{
    void FUN_446120(Entry_4e6c80 *, int, int, int);
    void FUN_4461e0(int);
};

extern Car_4e6c80 g_7c23e0_cars;
extern int g_5e3104[];
extern Entry_4e6c80 g_84b348[];
extern int g_69bfb8[];
extern Entry_4e6c80 g_69bfcc[];
extern int g_84b394;

struct Scr_4e6c80
{
    char pad0[0x63c];
    Pick_4e6c80 pick;
    char pad63d[0x650 - 0x63d];
    Menu_4e6c80 menu;

    void FUN_4e6c80();
};

void Scr_4e6c80::FUN_4e6c80()
{
    Entry_4e6c80 *items;
    int n;
    if (FUN_4035f0()->FUN_442ef0() == 12)
    {
        switch (pick.FUN_4461c0())
        {
        case 0:
        {
            char have[19];
            memset(have, 0, sizeof(have));
            int i;
            for (i = 0; i < 15; i++)
            {
                if (g_7c23e0_cars.FUN_447520(i))
                    have[g_5e3104[i]] = 1;
            }
            char any = 0;
            for (i = 0x10; i < 0x1e; i++)
            {
                if (g_7c23e0_cars.FUN_447520(i))
                {
                    any = 1;
                    break;
                }
            }
            items = g_84b348;
            g_84b348[0].name = g_69bfb8[0];
            g_84b348[0].id = 0;
            n = 1;
            if (have[14])
            {
                g_84b348[1].name = g_69bfb8[1];
                g_84b348[1].id = 1;
                n = 2;
            }
            if (have[15] || have[16])
            {
                g_84b348[n].name = g_69bfb8[2];
                g_84b348[n].id = 2;
                n++;
            }
            if (have[17] || have[18])
            {
                g_84b348[n].name = g_69bfb8[3];
                g_84b348[n].id = 3;
                n++;
            }
            if (any)
            {
                g_84b348[n].name = g_69bfb8[4];
                g_84b348[n].id = 4;
                n++;
            }
            break;
        }
        case 1:
            items = g_69bfcc;
            n = 2;
            break;
        }
        menu.FUN_446120(items, n, 0, 10);
        return;
    }
    switch (pick.FUN_4461c0())
    {
    case 0:
        g_84b348[0].id = g_84b394;
        g_84b348[0].name = g_69bfb8[g_84b394];
        items = g_84b348;
        n = 0;
        break;
    case 1:
        items = g_69bfcc;
        n = 2;
        break;
    }
    menu.FUN_446120(items, n, 0, 10);
    menu.FUN_4461e0(g_84b394);
}
KEEP_METHOD(void, Scr_4e6c80, FUN_4e6c80, ())
