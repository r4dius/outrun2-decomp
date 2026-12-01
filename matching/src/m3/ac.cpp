// Game functions from 0x4b99e0 upwards (twenty-ninth batch).
#include "matching.h"
#include <string.h>

struct Net_m3ac_7d68ac
{
    char pad0[5];
    char b5;
    char pad6;
    char b7;
};
extern Net_m3ac_7d68ac *g_7d68ac;
Net_m3ac_7d68ac **g_7d68ac_addr_ac = &g_7d68ac;
extern int g_780258;
extern int g_84b208;
extern int g_692b28;
extern int g_692c10;
extern int g_692c20;
extern int g_692c24;
extern int g_692c48;
extern char g_6255d5[];
const char *FUN_465eb0(int);

struct Text_m3ac_48d0c0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};

struct Screen_4d6530
{
    char pad0[0x9ac];
    int f9ac;
    char pad9b0[0x9bc - 0x9b0];
    Text_m3ac_48d0c0 text;

    bool FUN_4d6530();
};

bool Screen_4d6530::FUN_4d6530()
{
    f9ac++;
    g_84b208 = 0;
    if (g_780258 != 0 && g_780258 != 7)
    {
        const char *s;
        if (g_7d68ac && g_7d68ac->b5 && g_7d68ac->b7)
            s = FUN_465eb0(0x3a8);
        else
            s = FUN_465eb0(0x3a7);
        text.FUN_48d0c0(g_6255d5, s, 3, (float)g_692c20, (float)g_692c10, (float)g_692c24, (float)g_692c48, g_692b28, 0);
    }
    else
        text.FUN_48d0c0(g_6255d5, FUN_465eb0(0x3d2), 3, (float)g_692c20, (float)g_692c10, (float)g_692c24, (float)g_692c48, g_692b28, 0);
    return true;
}
KEEP_METHOD(bool, Screen_4d6530, FUN_4d6530, ())

struct Menu_m3ac_51be30
{
    void FUN_51be30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct Game_m3ac_4035f0
{
    void FUN_440e00(int);
};
Game_m3ac_4035f0 *FUN_4035f0();
void FUN_454100(int);
void FUN_454140(int, int);
extern char g_84aa00;
extern int g_68c81c;
extern int g_7d68d8;
extern char g_830c10_pair[];

struct Screen_4c5df0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int f4;
    char pad8[0x34 - 8];
    Menu_m3ac_51be30 menu;
    char pad35[0xe8 - 0x35];
    int fe8;

    int FUN_4c5df0();
};

// NONMATCHING: inner switch: EXE keeps a dead dec eax for case 2 merged with default
int Screen_4c5df0::FUN_4c5df0()
{
    menu.FUN_51be30();
    g_84aa00 = 0;
    switch (v5(1))
    {
    case 0:
        FUN_4035f0()->FUN_440e00(1);
        strcpy(g_830c10_pair, g_830c10_pair + 0x10);
        switch (fe8)
        {
        case 0:
            g_68c81c = 0;
            g_7d68d8 = 0x16;
            FUN_454140(1, 1);
            return 0;
        case 1:
            g_68c81c = 1;
            g_84aa00 = 1;
            f4 = 0x1a;
            return 4;
        case 2:
            g_68c81c = 2;
            g_7d68d8 = 0x16;
            FUN_454100(1);
            return 0;
        default:
            g_68c81c = 2;
            g_7d68d8 = 0x16;
            FUN_454100(1);
            return 0;
        }
    case 1:
        return 2;
    case 3:
        menu.FUN_51bba0();
        return 0;
    case 5:
        menu.FUN_51bb10();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c5df0, FUN_4c5df0, ())
