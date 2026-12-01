// Car colour select screen update (FUN_4c9c20).
#include "matching.h"

struct Tile_m3cc
{
    int id;
    int a;
    int b;
};

struct Sprite_m3cc
{
    void FUN_465250();
    int FUN_4652e0();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char data[0xa0];
};

struct Wheel_m3cc
{
    void FUN_51b7b0(Tile_m3cc *tiles, int, int count);
    void FUN_51bb10();
    void FUN_51bba0();
    void FUN_51bc30();
    void FUN_51bdb0(int sel);
    void FUN_51be30();
};

struct Input_m3cc
{
    char pad0[8];
    unsigned int buttons;
};

struct Mgr_m3cc
{
    bool FUN_4474e0(int bit);
};

extern Mgr_m3cc g_7c23e0;
extern short g_84b0f4;
extern short g_84b0ec[];
extern char g_68f36c[];
extern unsigned char g_68f370[];
extern int g_5c9ab0[];
extern Tile_m3cc g_5c9dc0[];
extern Tile_m3cc g_5c9e30[];
extern Tile_m3cc g_5c9e88[];
extern Tile_m3cc g_5c9b20[];
extern Tile_m3cc g_5c9bf8[];
extern Tile_m3cc g_5c9ca0[];
extern Tile_m3cc g_5c9f18[];

int FUN_4536c0(int);
int FUN_580f40();
void FUN_48b1d0(unsigned char);
void FUN_4249f0(int);
Input_m3cc *FUN_407930();

struct Screen_m3cc
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x34 - 4];
    char busy;
    char intro;
    char pad36[0x38 - 0x36];
    int result;
    Sprite_m3cc s3c;
    Sprite_m3cc sdc;
    Sprite_m3cc s17c;
    Sprite_m3cc s21c;
    Sprite_m3cc s2bc;
    Wheel_m3cc wheel;
    char pad35d[0x410 - 0x35d];
    short sel;

    int FUN_4c9750();
    void FUN_4c9940();
    void FUN_4c99d0();
    void FUN_4c9a30();
    int FUN_4c9c20();
};

// NONMATCHING: written, not compared in detail yet
int Screen_m3cc::FUN_4c9c20()
{
    int was = 0;
    int now = 0;
    int key = v5(0);
    s3c.FUN_4659f0();
    sdc.FUN_4659f0();
    Tile_m3cc *tabs[3];
    tabs[0] = g_5c9dc0;
    tabs[1] = g_5c9e30;
    tabs[2] = g_5c9e88;
    Tile_m3cc *t;
    int c;
    if (intro)
    {
        wheel.FUN_51be30();
        if (!sdc.FUN_4652e0())
            return 0;
        s17c.FUN_465860(0x440087, 0, 0x23, 6, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        s17c.FUN_465970();
        t = &tabs[g_84b0f4][g_84b0ec[g_84b0f4]];
        s3c.FUN_465860(t->id, t->a, t->b, 6, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        s3c.FUN_465970();
        t = &g_5c9f18[g_84b0f4];
        s2bc.FUN_465860(t->id, t->a, t->b, 6, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        s2bc.FUN_465970();
        FUN_4c99d0();
        return 0;
    }
    if (busy)
    {
        wheel.FUN_51be30();
        return result;
    }
    wheel.FUN_51be30();
    if (FUN_4536c0(0x10))
    {
        result = 5;
        busy = 1;
        int k = 0;
        int idx;
        for (;;)
        {
            idx = (FUN_580f40() & 0x1f) * 0x1b / 32;
            if (++k == 100 || idx >= 0x1c)
            {
                idx = 0;
                break;
            }
            if (idx <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[idx]))
                break;
        }
        FUN_48b1d0(g_68f370[idx * 4]);
        FUN_4c9940();
        return 0;
    }
    if (FUN_407930()->buttons & 0x2000)
    {
        s3c.FUN_465250();
        wheel.FUN_51bc30();
        s2bc.FUN_465250();
        c = FUN_4c9750();
        if (c <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[c]))
            was = 1;
        if (++g_84b0f4 >= 3)
            g_84b0f4 = 0;
        c = FUN_4c9750();
        if (c <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[c]))
            now = 1;
        t = &tabs[g_84b0f4][g_84b0ec[g_84b0f4]];
        s3c.FUN_465860(t->id, t->a, t->b, 6, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        s3c.FUN_465970();
        tabs[0] = g_5c9b20;
        tabs[1] = g_5c9bf8;
        tabs[2] = g_5c9ca0;
        wheel.FUN_51b7b0(tabs[g_84b0f4], 0, g_68f36c[g_84b0f4] * 2 - 1);
        wheel.FUN_51bdb0(g_84b0ec[g_84b0f4]);
        t = &g_5c9f18[g_84b0f4];
        s2bc.FUN_465860(t->id, t->a, t->b, 6, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        s2bc.FUN_465970();
        FUN_4c9a30();
        if (now != was)
        {
            if (!now)
            {
                s21c.FUN_465860(0x440047, 5, 5, 6, now, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, now);
                s21c.FUN_465970();
            }
            else
                s21c.FUN_465250();
        }
    }
    switch (key)
    {
    case 0:
        c = FUN_4c9750();
        if (c > 6 && !g_7c23e0.FUN_4474e0(g_5c9ab0[c]))
        {
            FUN_4249f0(3);
            return 0;
        }
        result = 5;
        busy = 1;
        g_84b0ec[g_84b0f4] = sel;
        FUN_48b1d0(g_68f370[c * 4]);
        FUN_4249f0(0x40);
        FUN_4c9940();
        return 0;
    case 1:
        busy = 1;
        result = 2;
        g_84b0ec[g_84b0f4] = sel;
        FUN_4c9940();
        return 0;
    case 3:
        if (g_84b0ec[g_84b0f4] <= 0)
            return 0;
        wheel.FUN_51bba0();
        s3c.FUN_465250();
        c = FUN_4c9750();
        if (c <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[c]))
            was = 1;
        g_84b0ec[g_84b0f4]--;
        break;
    case 5:
        if (g_84b0ec[g_84b0f4] * 2 >= g_68f36c[g_84b0f4] * 2 - 2)
            return 0;
        wheel.FUN_51bb10();
        s3c.FUN_465250();
        c = FUN_4c9750();
        if (c <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[c]))
            was = 1;
        g_84b0ec[g_84b0f4]++;
        break;
    default:
        return 0;
    }
    c = FUN_4c9750();
    if (c <= 6 || g_7c23e0.FUN_4474e0(g_5c9ab0[c]))
        now = 1;
    tabs[0] = g_5c9dc0;
    tabs[1] = g_5c9e30;
    tabs[2] = g_5c9e88;
    t = &tabs[g_84b0f4][g_84b0ec[g_84b0f4]];
    s3c.FUN_465860(t->id, t->a, t->b, 6, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    s3c.FUN_465970();
    FUN_4c9a30();
    if (now != was)
    {
        if (!now)
        {
            s21c.FUN_465860(0x440047, 5, 5, 6, now, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, now);
            s21c.FUN_465970();
        }
        else
            s21c.FUN_465250();
    }
    return 0;
}
KEEP_METHOD(int, Screen_m3cc, FUN_4c9c20, ())
