// Game functions from 0x4b99e0 upwards (fifteenth batch).
#include "matching.h"
#include <string.h>
#include <stdio.h>

struct Text_m3o_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cef0(int, int);
};
const char *FUN_465eb0(int);
extern char g_6255d5[];
extern int g_830bf4;
extern float g_6961f4;
extern float g_6961f8;
extern float g_6961fc;
extern float g_696200;
void FUN_440930();

struct Screen_4de7b0
{
    char pad0[0x34];
    int f34;
    Text_m3o_48d0c0 text;
    char pad3c[0x12e8 - 0x3c];
    char b12e8;

    bool FUN_4de7b0();
};

bool Screen_4de7b0::FUN_4de7b0()
{
    const char *s;
    switch (g_830bf4)
    {
    case 8:
        s = FUN_465eb0(0x240);
        break;
    case 6:
    case 7:
        s = FUN_465eb0(0x23e);
        break;
    default:
        s = FUN_465eb0(0x242);
        break;
    }
    text.v1();
    text.FUN_48d0c0(g_6255d5, s, 1, g_6961f4, g_6961f8, g_6961fc, g_696200, 0xe, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    f34 = 0;
    FUN_440930();
    b12e8 = 1;
    return true;
}
KEEP_METHOD(bool, Screen_4de7b0, FUN_4de7b0, ())

struct Info_5112c0
{
    int id;
    char pad4[0x6c];
    float f70;
};

struct Ent_5112c0
{
    char pad0[8];
    int kind;
    char padc[0x4c];
    Info_5112c0 *info;
};

struct Obj_5112c0
{
    char pad0[0x80];
    Ent_5112c0 *ent;
    char pad84[0x7660 - 0x84];
    int car;
    char pad7664[0x7690 - 0x7664];
    float f7690;
    float f7694;
};
extern int g_85b350;

struct Hook_5112c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(Ent_5112c0 *);
    Obj_5112c0 *obj;
    int id;
    int fc;
    int f10;

    void FUN_521930();
    void FUN_510f70(Ent_5112c0 *);
    void FUN_510fc0(Ent_5112c0 *);
    void FUN_5112c0();
};

// NONMATCHING: eax/ecx swapped for the object and info pointers.
void Hook_5112c0::FUN_5112c0()
{
    Ent_5112c0 *e;
    int k;
    FUN_521930();
    if (!obj)
        return;
    e = obj->ent;
    if (!e)
        return;
    if (!e->info)
        return;
    if (!obj->car)
        return;
    if (e->info->id != id)
        return;
    k = e->kind;
    if (k == 1)
    {
        g_85b350 = 0;
        fc = 0;
        FUN_510f70(e);
        FUN_510fc0(e);
    }
    else if (k == 2 || k == 3)
        v8(e);
    if (e->kind == 4)
    {
        e->info->f70 += obj->f7690 - obj->f7694;
        f10++;
        v8(e);
    }
}
KEEP_METHOD(void, Hook_5112c0, FUN_5112c0, ())

extern int g_688b38;
extern int g_844908;
extern int g_780258;
int FUN_44fe40();
int FUN_450240();
int FUN_456d50();
void FUN_424940(int);

// NONMATCHING: our build keeps the value in edx across FUN_450240 (callee /GL in our tree, move requested).
void FUN_4b9cd0()
{
    int v = FUN_44fe40();
    int mask;
    int value;
    if (v < 0)
        v = 0;
    if (FUN_450240())
        return;
    if (v > 600)
        goto out;
    if (v <= 240)
    {
        mask = 3;
        value = 2;
    }
    else if (v <= 420)
    {
        mask = 7;
        value = 5;
    }
    else
    {
        mask = 15;
        value = 12;
    }
    g_688b38 = value;
    g_844908 = v & mask;
    if (g_844908 != value)
        return;
    if (g_780258 < 3 || g_780258 > 4 || !FUN_456d50())
    {
        FUN_424940(0x518d);
        return;
    }
    FUN_424940(0xf7);
    return;
out:
    g_688b38 = 999;
}
KEEP_FUNCTION(FUN_4b9cd0)

struct Sprite_m3o_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Game_m3o_4035f0
{
    char pad[0x218];
    int mode;

    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m3o_4035f0 *FUN_4035f0();

struct Screen_4c6a90
{
    int f0;
    int state;
    char pad8[0x30];
    Sprite_m3o_465860 sprite;
    char padd8[0xa8c - 0xd8];
    char busy;
    char pada8d[0x21f8 - 0xa8d];
    int f21f8;
    char b21fc;
    char b21fd;

    void FUN_4c6860();
    void FUN_4ee2e0();
    bool FUN_4c6a90();
};

bool Screen_4c6a90::FUN_4c6a90()
{
    busy = 0;
    b21fd = 0;
    b21fc = 0;
    state = 0x53;
    f21f8 = 0;
    sprite.FUN_465250();
    sprite.FUN_465860(0x440001, 0, 0x17, 0, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    FUN_4c6860();
    FUN_4ee2e0();
    FUN_4035f0()->FUN_442f20(1, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, 0x8000, 0x297, 0x20, 0x2b0, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Screen_4c6a90, FUN_4c6a90, ())

struct Player_m3o
{
    char pad[8];
    int state;
};

struct Net_m3o_7d68ac
{
    char pad0[0x14];
    int count;
    Player_m3o *players[0x10];
    Player_m3o *self;
};
extern Net_m3o_7d68ac *g_7d68ac;
Net_m3o_7d68ac **g_7d68ac_addr_o = &g_7d68ac;
extern int g_68dc70;
void FUN_4f50d0();

// NONMATCHING: the EXE uses a jump table for the player state switch.
int FUN_4c74c0()
{
    char busy = 0;
    char ready = 0;
    int i;
    if (g_7d68ac[0].count < 2)
    {
        g_68dc70 = 0x1f6;
        return 0;
    }
    for (i = 0; i < g_7d68ac[0].count; i++)
    {
        Player_m3o *p = g_7d68ac[0].players[i];
        if (p == g_7d68ac[0].self)
            continue;
        switch (p->state)
        {
        case 1:
            break;
        case 2:
            ready = 1;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            busy = 1;
            break;
        }
    }
    if (busy)
    {
        g_68dc70 = 500;
        return 0;
    }
    if (ready)
    {
        g_68dc70 = 501;
        return 0;
    }
    FUN_4f50d0();
    return 1;
}
KEEP_FUNCTION(FUN_4c74c0)

struct Obj_m3o_65f0c0
{
    void FUN_493dd0();
};
extern Obj_m3o_65f0c0 g_65f0c0;
void FUN_48ee80(char *, const char *);

struct Panel_m3o_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};

struct Screen_4cc540
{
    char pad0[0x34];
    int f34;
    char pad38[0xec - 0x38];
    int fec;
    char padf0[0x330 - 0xf0];
    char b330;
    char pad331[0x33c - 0x331];
    Panel_m3o_51c600 panel;
    char pad33d[0x26459 - 0x33d];
    unsigned char page;
    char pad2645a[0x271e0 - 0x2645a];
    char b271e0;
    char pad271e1[3];
    char name[0x40];
    char pad27224[0x27f98 - 0x27224];
    int f27f98;

    void FUN_4cc170(int, int, int);
    void FUN_4cc410();
    void FUN_4cc540();
};

void Screen_4cc540::FUN_4cc540()
{
    unsigned char p;
    b271e0 = 0;
    FUN_48ee80(name, g_6255d5);
    f34 = 0;
    b330 = 0;
    g_65f0c0.FUN_493dd0();
    panel.FUN_51c600();
    if (f27f98 == 5)
        panel.FUN_51c440(5, 0);
    else
        panel.FUN_51c440(6, 0);
    p = page;
    if (p == 0)
    {
        FUN_4cc170(fec, 0, 5);
        return;
    }
    if (p == 1 || p == 2 || p == 3)
    {
        FUN_4cc410();
        panel.FUN_51f280(page, (unsigned char)f34, 0);
    }
}
KEEP_METHOD(void, Screen_4cc540, FUN_4cc540, ())

struct Sprite_m3o_465250
{
    void FUN_465250();
    char data[0xa0];
};

struct Screen_4e9bb0
{
    char pad0[0x3c];
    Sprite_m3o_465250 s3c;
    Sprite_m3o_465250 sdc;
    Sprite_m3o_465250 s17c;
    Sprite_m3o_465250 s21c;
    Sprite_m3o_465250 a[5];
    Sprite_m3o_465250 b[5];
    Sprite_m3o_465250 c[5];
    Sprite_m3o_465250 d[40];
    Sprite_m3o_465250 e[40];
    Sprite_m3o_465250 s3e1c;
    Sprite_m3o_465250 s3ebc;
    Sprite_m3o_465250 s3f5c;

    void FUN_4e9bb0();
};

void Screen_4e9bb0::FUN_4e9bb0()
{
    Sprite_m3o_465250 *p;
    int n;
    s3c.FUN_465250();
    sdc.FUN_465250();
    p = b;
    for (n = 5; n; n--)
    {
        (p - 5)->FUN_465250();
        p->FUN_465250();
        (p + 5)->FUN_465250();
        p++;
    }
    p = e;
    for (n = 40; n; n--)
    {
        (p - 40)->FUN_465250();
        p->FUN_465250();
        p++;
    }
    s17c.FUN_465250();
    s21c.FUN_465250();
    s3e1c.FUN_465250();
    s3ebc.FUN_465250();
    s3f5c.FUN_465250();
}
KEEP_METHOD(void, Screen_4e9bb0, FUN_4e9bb0, ())

struct Blob_m3o
{
    char **data;
};

struct Save_m3o_84d978
{
    int f0;
    int f4;
    int f8;
    int fc;
};
extern Save_m3o_84d978 g_84d978[63];
extern int g_84dd68[0x3f];
extern Blob_m3o *g_84de68;
extern Blob_m3o *g_84de6c;
extern char **g_84d974;
extern char **g_84d970;
extern char g_5da304[];
extern char g_5da2e8[];
int FUN_4f1f90(const char *, Blob_m3o **);
void FUN_4f1f30(char **);

// NONMATCHING: register choice in the record loops.
void FUN_4f2470()
{
    int i;
    memset(g_84dd68, 0, sizeof(g_84dd68));
    for (i = 0; i < 63; i++)
    {
        g_84d978[i].f0 = 0;
        g_84d978[i].f4 = 2;
        g_84d978[i].f8 = 0;
        g_84d978[i].fc = 4;
    }
    FUN_4f1f90(g_5da304, &g_84de68);
    g_84d974 = g_84de68->data;
    FUN_4f1f90(g_5da2e8, &g_84de6c);
    g_84d970 = g_84de6c->data;
    FUN_4f1f30(g_84d970);
    for (i = 0; i < 63; i++)
    {
        char *dot = strrchr(g_84d970[i * 4], '.');
        if (dot)
            dot[1] = 's';
    }
}
KEEP_FUNCTION(FUN_4f2470)

struct Mgr_m3o_7c23e0
{
    bool FUN_4474e0(int);
};
extern Mgr_m3o_7c23e0 g_7c23e0;

struct Entry_m3o_4d4630
{
    int value;
    char pad[0x18];
};

struct Screen_4d4630
{
    char pad0[0x3c];
    Entry_m3o_4d4630 entries[0x10];
    char pad[0x380 - 0x3c - 0x10 * 0x1c];
    int index;
    char pad384[0xb38 - 0x384];
    int unlocked;
    Sprite_m3o_465860 sprite;
    char padbdc[4];
    int offset;

    void FUN_4d4630();
};

void Screen_4d4630::FUN_4d4630()
{
    int v;
    sprite.FUN_465250();
    v = 0;
    if (offset != 0xcf)
    {
        if (offset < 0)
            v = entries[index].value;
        else
            v = index + offset;
    }
    if (g_7c23e0.FUN_4474e0(v))
    {
        sprite.FUN_465860(0x440033, 0x23, 0x14, 0, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        unlocked = 1;
    }
    else
    {
        sprite.FUN_465860(0x440033, 0xf, 0, 0, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        unlocked = 0;
    }
    if (offset != 0xcf)
        sprite.FUN_465970();
}
KEEP_METHOD(void, Screen_4d4630, FUN_4d4630, ())

struct Iface_4d5d00
{
    virtual void v0();
    virtual void v1();
};

struct Part_m3o_48e440
{
    void FUN_48e440();
};
extern int g_692b28;
extern int g_692b2c;
extern int g_692b30;
extern char g_84b200;

struct Options_4d5d00
{
    char pad0[0x34];
    Part_m3o_48e440 part;
    char pad35[0x9ac - 0x35];
    int f9ac;
    int f9b0;
    int f9b4;
    char b9b8;
    char pad9b9[3];
    Iface_4d5d00 iface;

    bool FUN_4d5d00();
};

bool Options_4d5d00::FUN_4d5d00()
{
    f9ac = 0;
    f9b4 = 0;
    part.FUN_48e440();
    f9b0 = 0;
    b9b8 = 0;
    if (FUN_4035f0()->mode == 2)
    {
        g_692b28 = 8;
        g_692b2c = 9;
        g_692b30 = 10;
    }
    else
    {
        g_692b28 = 14;
        g_692b2c = 15;
        g_692b30 = 16;
    }
    iface.v1();
    if (FUN_4035f0()->mode == 3 && g_780258 != 4)
    {
        FUN_440930();
        g_84b200 = 1;
    }
    return true;
}
KEEP_METHOD(bool, Options_4d5d00, FUN_4d5d00, ())

extern char g_626468[];
extern float g_6a0a24;
extern float g_6a0a28;
extern float g_6a0a2c;
extern float g_6a0a30;

struct Screen_4eb910
{
    char pad0[0x960];
    Text_m3o_48d0c0 text;
    char pad964[0x1c05 - 0x964];
    char b1c05;

    void FUN_48d6d0();
    bool FUN_4eb910();
};

bool Screen_4eb910::FUN_4eb910()
{
    char buf[0x100];
    FUN_48d6d0();
    text.v1();
    b1c05 = 1;
    sprintf(buf, g_626468, FUN_465eb0(0x422));
    text.FUN_48d0c0(FUN_465eb0(0x26a), buf, 1, g_6a0a24, g_6a0a28, g_6a0a2c, g_6a0a30, 0x11, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    return true;
}
KEEP_METHOD(bool, Screen_4eb910, FUN_4eb910, ())

struct Mover_51bd00
{
    char pad0[0xbc];
    float x;
    float y;
    float fc4;
    float tx;
    float ty;
    float fd0;
    float dx;
    float dy;
    float fdc;
    char pade0[0x104 - 0xe0];
    int active;

    void FUN_51bd00(float, float, float);
};

// NONMATCHING: xmm register assignment of the parameters.
void Mover_51bd00::FUN_51bd00(float nx, float ny, float t)
{
    float inv;
    active = 1;
    fdc = 0.0f;
    fd0 = 0.0f;
    ty = ny;
    tx = nx;
    if (t == 0.0f)
    {
        x = nx;
        y = ny;
        fc4 = 0.0f;
        dx = 0.0f;
        dy = 0.0f;
        return;
    }
    inv = 1.0f / t;
    dx = (nx - x) * inv;
    dy = (ny - y) * inv;
}
KEEP_METHOD(void, Mover_51bd00, FUN_51bd00, (float, float, float))
