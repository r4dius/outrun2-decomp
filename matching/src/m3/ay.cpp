// Game functions from 0x4b99e0 upwards (fifty-first batch).
#include "matching.h"

struct Cfg_m3ay_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3ay_4035f0
{
    int FUN_442ec0();
    int FUN_564c90();
    Cfg_m3ay_535ef0 *FUN_535ef0();
};
Game_m3ay_4035f0 *FUN_4035f0();
extern int g_659930_count;
extern int g_659934;
extern int g_7d68d8;
extern char g_84aa00;
void FUN_454180(int, int);
void FUN_454140(int, bool);

struct Screen_4c6b40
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

    int next;
    char pad8[0xa90 - 8];
    int fa90;
    char pada94[0x1d80 - 0xa94];
    int f1d80;
    char pad1d84[0x21f8 - 0x1d84];
    int f21f8;
    char pad21fc;
    char b21fd;

    void FUN_4c6860();
    int FUN_4c6b40(int);
};

int Screen_4c6b40::FUN_4c6b40(int key)
{
    if (b21fd && g_7d68d8 != 0x17)
    {
        b21fd = 0;
        FUN_4c6860();
    }
    switch (key)
    {
    case 0:
        if (g_659930_count > 0)
        {
            g_659934 = f1d80;
            if (FUN_4035f0()->FUN_442ec0() == 8)
                FUN_454180(0, 0);
            else
                FUN_454180(1, 0);
            g_7d68d8 = 0x16;
            next = 0xd;
            break;
        }
        if (!g_84aa00)
        {
            f21f8 = 2;
            break;
        }
        fa90 = 2;
        v10();
        break;
    case 1:
        fa90 = 2;
        v10();
        break;
    case 2:
        v7();
        break;
    case 4:
        v6();
        break;
    case 7:
    case 9:
        g_7d68d8 = 0x17;
        b21fd = 1;
    {
        Game_m3ay_4035f0 *g = FUN_4035f0();
        FUN_454140(g->FUN_564c90(), g_84aa00 == 0);
    }
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c6b40, FUN_4c6b40, (int))


struct Label_m3ay_51bc30
{
    void FUN_51bc30();
    void FUN_51b7b0(const char *, int, int);
    void FUN_51bdb0(int);
};

struct Panel_m3ay_51c440
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, short, int, int, int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};
extern char g_6255d5[];
extern char g_5cabe0[];
extern char g_5caa68[];
extern char g_5ca8a8[];
extern char g_5ca6e8[];
extern char g_84b0f9;
extern char g_85b324;
extern char g_7d68bc;
void FUN_48ee80(char *, const char *);

struct Menu_4d2440
{
    char pad0[0x38];
    Label_m3ay_51bc30 label;
    char pad39[0xec - 0x39];
    int fec;
    char padf0[0x514 - 0xf0];
    char simple;
    char pad515[7];
    Panel_m3ay_51c440 panel;
    char pad51d[0x26639 - 0x51d];
    unsigned char page;
    char pad2663a[0x273c0 - 0x2663a];
    int sel;
    char b273c4;
    char pad273c5[3];
    char name[0x40];

    void FUN_4d1aa0(int, int);
    void FUN_4d2440(int);
};

// NONMATCHING: byte temporaries use different registers (al/cl/dl) in three places
void Menu_4d2440::FUN_4d2440(int toggle)
{
    int i;
    int v;
    b273c4 = 0;
    FUN_48ee80(name, g_6255d5);
    v = fec;
    label.FUN_51bc30();
    if (toggle == 1)
    {
        g_84b0f9 = simple = !simple;
    }
    const char *t;
    if (FUN_4035f0()->FUN_535ef0()->laps)
    {
        if (simple)
            t = g_5cabe0;
        else
            t = g_5caa68;
    }
    else
        t = simple ? g_5ca8a8 : g_5ca6e8;
    label.FUN_51b7b0(t, 0, 0x1e);
    label.FUN_51bdb0(v);
    sel = 0;
    panel.FUN_51c600();
    panel.FUN_51c440(1, 0);
    page = 0;
    if (g_7d68bc)
    {
        FUN_4d1aa0(0, 5);
        return;
    }
    g_85b324 = simple != 0;
    short kind = (char)fec;
    for (i = 0; i < 10; i++)
        panel.FUN_51e140(7, i, 1, 4, 1, 2, 0, kind, i, 0, 0, -1);
    panel.FUN_51f280(page, sel, 0);
}
KEEP_METHOD(void, Menu_4d2440, FUN_4d2440, (int))
