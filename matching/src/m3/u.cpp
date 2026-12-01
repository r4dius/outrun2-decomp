// Game functions from 0x4b99e0 upwards (twenty-first batch).
#include "matching.h"
#include <string.h>

struct Panel_m3u_51c310
{
    int f0;
    int visible;
    int f8;
    float x;
    float y;
    float fz;
    float x2;
    float y2;
    float f20;
    float f24;
    float f28;
    float f2c;
    int f30;
    char pad34[0x144c - 0x34];

    void FUN_51c310();
};

struct Board_51cb70
{
    int count;
    char pad4[0x130a4 - 4];
    Panel_m3u_51c310 panels[10];
    char pad[0x2666c - 0x130a4 - 10 * 0x144c];
    char wide;

    void FUN_51cb70(int, int);
};

void Board_51cb70::FUN_51cb70(int first, int scroll)
{
    int shown = (wide != 0) + 5;
    int i;
    float dy;
    Panel_m3u_51c310 *p;
    for (i = 0; i < count; i++)
    {
        p = &panels[i];
        dy = (float)scroll * 36.0f;
        p->x = 99.0f;
        p->y = p->y - dy;
        p->fz = 0.0f;
        p->x2 = 99.0f;
        p->y2 = p->y;
        p->f20 = 0.0f;
        p->f24 = 0.0f;
        p->f28 = 0.0f;
        p->f2c = 0.0f;
        p->f30 = 1;
        if (i >= first && i < shown + first)
            p->visible = 1;
        else
        {
            p->visible = 0;
            p->FUN_51c310();
        }
    }
}
KEEP_METHOD(void, Board_51cb70, FUN_51cb70, (int, int))

struct Iface_m3u
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
};

struct List_m3u_4ed250
{
    void FUN_4ed250();
    void FUN_4ed2a0();
};
extern char g_7d68ca;
extern int g_7d68d8;
extern int g_659948;
extern int g_63aa6c;
void FUN_454b00(int, int);

struct Screen_4e0970 : Iface_m3u
{
    int state;
    char pad8[0x2c];
    List_m3u_4ed250 list;
    char pad35[0x143c - 0x35];
    char online;
    char pad143d[3];
    int step;

    int FUN_4e0970();
};

#pragma warning(disable : 4715)
int Screen_4e0970::FUN_4e0970()
{
    if (online)
    {
        if (step == 0)
            return 0;
        if (step == 1)
        {
            if (g_7d68ca && g_7d68d8 != 3 && g_7d68d8 != 4)
            {
                int h = g_659948;
                if (h != -1)
                {
                    if (g_63aa6c == 0)
                        g_7d68d8 = 6;
                    else if (g_63aa6c == 1)
                        g_7d68d8 = 7;
                    else if (g_63aa6c == 2)
                        g_7d68d8 = 8;
                    FUN_454b00(h, 0);
                }
                else
                {
                    state = 0x16;
                    return 4;
                }
            }
            return 2;
        }
    }
    else
    {
        switch (v5(1))
        {
        case 2:
            list.FUN_4ed250();
            return 0;
        case 4:
            list.FUN_4ed2a0();
            return 0;
        }
        return 0;
    }
}
#pragma warning(default : 4715)
KEEP_METHOD(int, Screen_4e0970, FUN_4e0970, ())

struct Label_m3u_4edaf0
{
    void FUN_4edaf0(const char *, int, int, int, int);
    char data[0x8c];
};

struct Cfg_m3u_535ef0
{
    char pad[0x208];
    unsigned int flags;
};

struct Game_m3u_4035f0
{
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_440df0(int);
    Cfg_m3u_535ef0 *FUN_535ef0();
};
Game_m3u_4035f0 *FUN_4035f0();
extern char g_6255d5[];

struct Screen_4c76a0
{
    int f0;
    int state;
    char pad8[0x570 - 8];
    char b570;
    char pad571[0xa8c - 0x571];
    char busy;
    char pada8d[0x173c - 0xa8d];
    Label_m3u_4edaf0 rows[6];
    int f1a84;
    char pad1a88[0x31c4 - 0x1a88];
    char b31c4;
    char b31c5;

    void FUN_4c70f0();
    bool FUN_4c76a0();
};

bool Screen_4c76a0::FUN_4c76a0()
{
    Label_m3u_4edaf0 *row;
    int n;
    unsigned int *flags;
    b570 = 0;
    busy = 0;
    b31c4 = 0;
    f1a84 = 0;
    row = rows;
    for (n = 6; n; n--)
    {
        row->FUN_4edaf0(g_6255d5, 0, 0, 0x98, -1);
        row++;
    }
    state = 0x53;
    FUN_4c70f0();
    FUN_4035f0()->FUN_442f20(1, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, 0x8000, 0x297, -1, -1, 8, 0x296);
    FUN_4035f0()->FUN_440df0(1);
    flags = &FUN_4035f0()->FUN_535ef0()->flags;
    *flags = (*flags & ~0x18) | 4;
    b31c5 = 0;
    return true;
}
KEEP_METHOD(bool, Screen_4c76a0, FUN_4c76a0, ())

struct Wheel_m3u_48dda0
{
    int value;

    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Bar_m3u_4467a0
{
    void FUN_4467a0();
    void FUN_446930();
    void FUN_4468a0();
};

struct Sprite_m3u_4652e0
{
    int FUN_4652e0();
    char data[0xa0];
};

struct Sprite2_m3u_465860
{
    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Icon_m3u_5cae00
{
    int a;
    int b;
    int c;
};
extern Icon_m3u_5cae00 g_5cae00[];

struct Entry_m3u_4d4200
{
    int value;
    char pad[0x18];
};

struct Screen_4d5690 : Iface_m3u
{
    char pad4[0x3c - 4];
    Entry_m3u_4d4200 entries[0x10];
    char pad[0x37c - 0x3c - 0x10 * 0x1c];
    int count;
    Wheel_m3u_48dda0 wheel;
    char pad384[0x938 - 0x384];
    Sprite2_m3u_465860 sprite;
    Bar_m3u_4467a0 bar;
    char pad9d9[0xbdc - 0x9d9];
    char bbdc;
    char padbdd[3];
    int offset;

    void FUN_4d3e80(int);
    void FUN_4d46e0(int, int);
    int FUN_4d5690();
};

struct Menu_m3u_4d4200
{
    int FUN_4d4200(int i);
};


void Screen_4d5690::FUN_4d3e80(int k)
{
    sprite.FUN_465250();
    sprite.FUN_465860(g_5cae00[k].a, g_5cae00[k].b, g_5cae00[k].c, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
}
KEEP_METHOD(void, Screen_4d5690, FUN_4d3e80, (int))

// NONMATCHING: needs the real FUN_4d4200 (game_b.cpp) with all its callers 4d4e70/4d5210/4d54e0 defined, otherwise LTCG specialises it.
int Screen_4d5690::FUN_4d5690()
{
    wheel.FUN_48dda0();
    bar.FUN_4467a0();
    if (sprite.FUN_4652e0())
        FUN_4d3e80(0x1a);
    switch (v5(0))
    {
    case 0:
        FUN_4d46e0(((Menu_m3u_4d4200 *)this)->FUN_4d4200(offset), 0x10);
        return 0;
    case 1:
        count++;
        return 0;
    case 2:
        wheel.FUN_48dc10(0);
        bar.FUN_446930();
        bbdc = 1;
        return 0;
    case 4:
        wheel.FUN_48dc60(0);
        bar.FUN_4468a0();
        bbdc = 1;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4d5690, FUN_4d5690, ())

struct Blk28_4d5b40
{
    int v[7];
};

struct Blk64_4d5b40
{
    int v[16];
};

struct Mat_4d5b40
{
    float m11, m12, m13, m14;
    float m21, m22, m23, m24;
    float m31, m32, m33, m34;
    float m41, m42, m43, m44;
};

struct Quad_4d5b40
{
    int a;
    int b;
    int c;
    int d;
};

struct Cam_4d5b40
{
    char set;
    char pad1[3];
    Quad_4d5b40 q;
    Blk28_4d5b40 e;
    Blk64_4d5b40 f;
    Mat_4d5b40 g;

    void FUN_4d5b40(Quad_4d5b40, const Blk28_4d5b40 *, const Blk64_4d5b40 *, const Mat_4d5b40 *);
};

void Cam_4d5b40::FUN_4d5b40(Quad_4d5b40 pq, const Blk28_4d5b40 *pe, const Blk64_4d5b40 *pf, const Mat_4d5b40 *pg)
{
    q = pq;
    e = *pe;
    f = *pf;
    g.m11 = pg->m11;
    g.m12 = pg->m12;
    g.m13 = pg->m13;
    g.m14 = pg->m14;
    g.m21 = pg->m21;
    g.m22 = pg->m22;
    g.m23 = pg->m23;
    g.m24 = pg->m24;
    g.m31 = pg->m31;
    g.m32 = pg->m32;
    g.m33 = pg->m33;
    g.m34 = pg->m34;
    g.m41 = pg->m41;
    g.m42 = pg->m42;
    g.m43 = pg->m43;
    g.m44 = pg->m44;
    set = 1;
}
KEEP_METHOD(void, Cam_4d5b40, FUN_4d5b40,
            (Quad_4d5b40, const Blk28_4d5b40 *, const Blk64_4d5b40 *, const Mat_4d5b40 *))

struct Sprite_m3u_465860
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};
extern int g_7c2400;
extern int g_7c23fc;
extern int g_7c23f8;
extern char g_7c23e0_name[];

struct Entry_4dd7c0
{
    char pad0[0x38];
    int f38;
    int pad3c;
    int f40;
    int f44;
    int f48;
    char pad4c[0x4ac - 0x4c];
    Sprite_m3u_465860 a;
    Sprite_m3u_465860 b;
    char pad5ec[0x1184 - 0x5ec];
    char b1184;
    char b1185;
    char name[0x12];
    int f1198;
    int f119c;

    bool FUN_4dd7c0();
};

bool Entry_4dd7c0::FUN_4dd7c0()
{
    a.FUN_465860(0x440073, 0, 0x33, 5, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    a.FUN_465970();
    b.FUN_465860(0x440081, 0, 0x33, 4, 1, -8.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    b.FUN_465970();
    f38 = 0;
    f40 = g_7c2400;
    f44 = g_7c23fc;
    f48 = g_7c23f8;
    f1198 = f44;
    f119c = f48;
    strncpy(name, g_7c23e0_name, 0x10);
    b1184 = 0;
    b1185 = 0;
    return true;
}
KEEP_METHOD(bool, Entry_4dd7c0, FUN_4dd7c0, ())


struct Car_4fc390
{
    char pad[0x764c];
    float grip;

    float FUN_4fc390(int, unsigned int);
};

float Car_4fc390::FUN_4fc390(int, unsigned int kind)
{
    float r;
    switch (kind)
    {
    case 1:
        r = 0.0f;
        break;
    case 2:
    case 0x100:
    case 0x400:
    case 0x100000:
    case 0x200000:
    case 0x400000:
    case 0x800000:
        r = grip;
        break;
    case 4:
    case 8:
    case 0x10:
    case 0x8000:
        if (grip > 0.95f)
            r = 0.7f;
        else
            r = 1.5f;
        break;
    default:
        r = 1.0f;
        break;
    }
    return r;
}
KEEP_METHOD(float, Car_4fc390, FUN_4fc390, (int, unsigned int))
