// Game functions from 0x4b99e0 upwards (twenty-sixth batch).
#include "matching.h"
#include <string.h>
#include <stdio.h>

struct Obj_m3z_65f0c0
{
    void FUN_4940d0();
    void FUN_493c10(int, int);
    void FUN_493de0(int, int, int, int);
    void FUN_493e50();
    void FUN_493dd0();
};
extern Obj_m3z_65f0c0 g_65f0c0;

struct Obj_m3z_659930
{
    int FUN_48f990(int, int, int, int, int, unsigned char);
};
extern Obj_m3z_659930 g_659930;

struct Cfg_m3z_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3z_4035f0
{
    Cfg_m3z_535ef0 *FUN_535ef0();
};
Game_m3z_4035f0 *FUN_4035f0();
extern int g_7d68d8;

struct Lobby_4d1aa0
{
    char pad0[0xec];
    int track;
    char padf0[0x514 - 0xf0];
    unsigned char mirror;
    char pad515[0x26639 - 0x515];
    char page;
    char pad2663a[0x273c4 - 0x2663a];
    char b273c4;

    void FUN_4d1aa0(int, int);
};

// NONMATCHING: argument loads scheduled differently around the two FUN_535ef0 calls.
void Lobby_4d1aa0::FUN_4d1aa0(int a, int b)
{
    int h;
    Cfg_m3z_535ef0 *c1;
    g_65f0c0.FUN_4940d0();
    c1 = FUN_4035f0()->FUN_535ef0();
    h = g_659930.FUN_48f990(FUN_4035f0()->FUN_535ef0()->mode, 0, 0, c1->laps, track, mirror);
    g_65f0c0.FUN_493c10(1, h);
    if (page == 0)
        g_65f0c0.FUN_493de0(h, 1, a + 1, b);
    else if (page == 5)
        g_65f0c0.FUN_493de0(h, 4, a + 1, b);
    else if (page == 4)
        g_65f0c0.FUN_493de0(h, 2, a + 1, b);
    else if (page == 6)
        g_65f0c0.FUN_493de0(h, 3, a + 1, b);
    b273c4 = 1;
    g_7d68d8 = 0x1c;
    g_65f0c0.FUN_493e50();
}
KEEP_METHOD(void, Lobby_4d1aa0, FUN_4d1aa0, (int, int))

struct Text_m3z_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cef0(int, int);
};
const char *FUN_465eb0(int);
extern unsigned int g_7d68cc;
extern short g_7d68ce;
extern float g_6a1794;
extern float g_6a1798;
extern float g_6a179c;
extern float g_6a17a0;

struct Screen_4ebd50
{
    char pad0[0x960];
    Text_m3z_48d0c0 text;
    char pad964[0x1c05 - 0x964];
    char b1c05;

    void FUN_48d6d0();
    bool FUN_4ebd50();
};

// NONMATCHING: the EXE loads the float globals after the sprintf in the first branch.
bool Screen_4ebd50::FUN_4ebd50()
{
    char buf[0x400];
    unsigned int v;
    FUN_48d6d0();
    text.v1();
    b1c05 = 1;
    v = g_7d68cc;
    if (v & 0xffff0000)
    {
        sprintf(buf, FUN_465eb0(v & 0xffff), g_7d68ce);
        text.FUN_48d0c0(FUN_465eb0(0x26a), buf, 1, g_6a1794, g_6a1798, g_6a179c, g_6a17a0, 0x11, 0);
    }
    else
        text.FUN_48d0c0(FUN_465eb0(0x26a), FUN_465eb0(v), 1, g_6a1794, g_6a1798, g_6a179c, g_6a17a0, 0x11, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    return true;
}
KEEP_METHOD(bool, Screen_4ebd50, FUN_4ebd50, ())

struct Panel_m3z_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, short, int, int, int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};
extern char g_6255d5[];
extern char g_672df8;
extern char g_85b324;
void FUN_48ee80(char *, const char *);

struct Lobby_4d2590
{
    char pad0[0x34];
    char b34;
    char pad35[0xec - 0x35];
    char track;
    char padxed[0x514 - 0xed];
    char mirror;
    char pad515[0x51c - 0x515];
    Panel_m3z_51c600 panel;
    char pad51d[0x26639 - 0x51d];
    unsigned char page;
    char pad2663a[0x273c0 - 0x2663a];
    int f273c0;
    char b273c4;
    char pad273c5[3];
    char name[0x40];

    void FUN_4d1aa0(int, int);
    void FUN_4d2590();
};

// NONMATCHING: the EXE loads the track byte before widening it (movsx bx,al).
void Lobby_4d2590::FUN_4d2590()
{
    unsigned char p;
    int i;
    b273c4 = 0;
    FUN_48ee80(name, g_6255d5);
    f273c0 = 0;
    b34 = 0;
    g_65f0c0.FUN_493dd0();
    panel.FUN_51c600();
    panel.FUN_51c440(1, 0);
    p = page;
    if (p == 0 || p == 4 || p == 6 || p == 5)
    {
        if (p == 6)
            g_672df8 = 1;
        FUN_4d1aa0(0, 5);
        return;
    }
    if (p == 1 || p == 2 || p == 3)
    {
        short t;
        g_85b324 = mirror != 0;
        t = track;
        for (i = 0; i < 10; i++)
            panel.FUN_51e140(7, i, 1, 4, 1, 2, 0, t, i, 0, 0, -1);
        panel.FUN_51f280(page, (unsigned char)f273c0, 0);
    }
}
KEEP_METHOD(void, Lobby_4d2590, FUN_4d2590, ())

struct Iface_m3z
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct List_m3z_4eda60
{
    void FUN_4eda60();
};

struct Sprite_m3z_465250
{
    void FUN_465250();
    char data[0xa0];
};

struct Group_4e1ac0
{
    Sprite_m3z_465250 s[4];
};

struct Slot_4e1ac0
{
    int f0;
    int f4;
    int f8;
};
extern int g_7b17f8;
extern unsigned char g_7c27d4;
extern signed char g_698af9;
void FUN_448520(int);

struct Screen_4e1ac0
{
    char pad0[0x35];
    char b35;
    char pad36[2];
    int f38;
    int f3c;
    char pad40[8];
    int f48;
    int f4c;
    char pad50[4];
    signed char b54;
    char pad55[0x1b8 - 0x55];
    Sprite_m3z_465250 s1b8;
    Sprite_m3z_465250 s258;
    Sprite_m3z_465250 s2f8;
    Sprite_m3z_465250 s398;
    Sprite_m3z_465250 s438;

    Slot_4e1ac0 *slots()
    {
        return (Slot_4e1ac0 *)((char *)this + 0x9c94);
    }
    Iface_m3z *iface()
    {
        return (Iface_m3z *)((char *)this + 0x9d54);
    }
    List_m3z_4eda60 *list()
    {
        return (List_m3z_4eda60 *)((char *)this + 0xb004);
    }
    void FUN_4e1ac0();
};

void Screen_4e1ac0::FUN_4e1ac0()
{
    Sprite_m3z_465250 *p;
    int n;
    iface()->v4();
    list()->FUN_4eda60();
    b35 = 0;
    f38 = 0;
    f4c = 0;
    f3c = -1;
    f48 = g_7b17f8;
    if (f48 != -1 && !(g_7c27d4 & 1))
    {
        g_698af9 = b54;
        FUN_448520(slots()[g_698af9].f0);
    }
    s1b8.FUN_465250();
    s258.FUN_465250();
    s2f8.FUN_465250();
    s398.FUN_465250();
    s438.FUN_465250();
    p = (Sprite_m3z_465250 *)((char *)this + 0x55fc);
    for (n = 3; n; n--)
    {
        (p - 1)->FUN_465250();
        p->FUN_465250();
        (p + 1)->FUN_465250();
        (p + 2)->FUN_465250();
        p = (Sprite_m3z_465250 *)((char *)p + 0x225c);
    }
    g_698af9 = -1;
}
KEEP_METHOD(void, Screen_4e1ac0, FUN_4e1ac0, ())

struct Name_m3z_468750
{
    void FUN_468d70(int);
    void FUN_468750(char *, int);
};
extern char g_84b3a0[];

struct Setup_4e6720
{
    char pad0[0xd1c];
    char dirty;
    char padd1d[0x1fd0 - 0xd1d];
    char name[0x13];
    char editing;
    Name_m3z_468750 edit;

    void FUN_4e6720(int);
};

void Setup_4e6720::FUN_4e6720(int k)
{
    switch (k)
    {
    case 2:
        editing = 0;
        edit.FUN_468d70(0);
        strncpy(name, g_84b3a0, 0x10);
        dirty = 1;
        return;
    case 1:
        editing = 0;
        edit.FUN_468d70(0);
        strncpy(g_84b3a0, name, 0x10);
        dirty = 1;
        return;
    case 0:
    case 3:
    case 4:
    case 5:
        if (editing)
        {
            char len = (char)strlen(name);
            edit.FUN_468750(name, 0x10);
            if (strlen(name) != len)
                dirty = 1;
        }
        return;
    }
}
KEEP_METHOD(void, Setup_4e6720, FUN_4e6720, (int))
