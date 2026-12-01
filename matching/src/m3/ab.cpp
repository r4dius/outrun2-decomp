// Game functions from 0x4b99e0 upwards (twenty-eighth batch).
#include "matching.h"
#include <string.h>

struct Desc_m3ab_48d570
{
    Desc_m3ab_48d570();
    char b0;
    char pad1[0x3ff];
    int f400;
    int f404;
    int f408;
    int f40c;
    int f410;
    int f414;
    int f418;
    bool b41c;
    char pad41d[3];
    int color;
    char pad424[0x438 - 0x424];
};

struct Text_m3ab_48f2d0
{
    virtual void v0();
    virtual void v1();
    void FUN_48f2d0(Desc_m3ab_48d570 *);
    char pad4[0x48c - 4];
};

struct Screen_4e4970
{
    Text_m3ab_48f2d0 text;
    Text_m3ab_48f2d0 text2;
    bool b918;
    bool b919;
    bool b91a;
    bool b91b;
    bool b91c;
    bool b91d;
    bool b91e;
    bool b91f;
    bool b920;
    bool b921;
    bool b922;
    char pad923;
    float f924;
    float f928;
    char pad92c[0x9e0 - 0x92c];
    char b9e0;

    void FUN_4e4970();
};

void Screen_4e4970::FUN_4e4970()
{
    Desc_m3ab_48d570 d;
    d.b0 = 0;
    d.f400 = 9;
    d.f404 = 10;
    d.b41c = false;
    d.color = 0xff3f474a;
    memset(&d.f40c, 0, 16);
    text.v1();
    text2.v1();
    text.FUN_48f2d0(&d);
    text2.FUN_48f2d0(&d);
    b918 = false;
    b919 = false;
    b91a = false;
    b91b = false;
    b91c = false;
    b91d = false;
    b91e = false;
    b91f = false;
    b920 = false;
    b921 = false;
    b922 = false;
    f924 = 0.0f;
    f928 = 0.0f;
    b9e0 = 1;
}
KEEP_METHOD(void, Screen_4e4970, FUN_4e4970, ())

extern char g_7d68bc;
extern char g_84b20e;

struct Panel_51f460
{
    char pad0[0x2611d];
    signed char sel;

    void FUN_51f280(unsigned char, unsigned char, int);
    bool FUN_51f460(unsigned char, char, char, char, char);
};

bool Panel_51f460::FUN_51f460(unsigned char a1, char a2, char a3, char a4, char a5)
{
    signed char s;
    signed char max;
    if (a5 == 1)
    {
        s = sel;
        if (s < 10)
        {
            if (g_7d68bc && s == 0)
            {
                sel = g_84b20e ? 4 : 7;
                return false;
            }
            sel = s + 1;
            return false;
        }
        sel = g_7d68bc ? 0 : 7;
        return false;
    }
    if (g_7d68bc)
        max = a3 ? 6 : 3;
    else
        max = 0;
    s = sel;
    if (s < max)
    {
        if (a2 && a4 && s == 0)
            sel = 4;
        else if (g_7d68bc)
        {
            if (s == 0)
                sel = 3;
            else
                sel = s + 1;
        }
    }
    else
        sel = 0;
    if (g_7d68bc)
        return true;
    FUN_51f280(sel, a1, 0);
    return false;
}
KEEP_METHOD(bool, Panel_51f460, FUN_51f460, (unsigned char, char, char, char, char))

struct Rec_4ff030
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int a[5];
    int f28;
    int c[4];
    int b[5];
    int d[7];
    int f6c;
    int f70;
};

struct Race_4ff030
{
    char pad0[0x3a14];
    Rec_4ff030 recs[8];

    void FUN_4ff030(int, int);
};

void Race_4ff030::FUN_4ff030(int idx, int flag)
{
    int i;
    if (flag)
    {
        recs[idx].f4 = 0;
        recs[idx].f8 = -1;
    }
    recs[idx].f0 = 0;
    recs[idx].fc = 0;
    recs[idx].f10 = 0;
    recs[idx].f6c = 0;
    recs[idx].f28 = 0;
    for (i = 0; i < 4; i++)
        recs[idx].c[i] = 7;
    for (i = 0; i < 5; i++)
    {
        recs[idx].a[i] = 0;
        recs[idx].b[i] = 0;
    }
    for (i = 0; i < 7; i++)
        recs[idx].d[i] = 0;
}
KEEP_METHOD(void, Race_4ff030, FUN_4ff030, (int, int))

struct Slot_5207f0
{
    void FUN_5207f0();
    char pad[0x88];
};

struct Table_491890
{
    void FUN_491890();
};

struct Vec3i_m3ab
{
    int x;
    int y;
    int z;
};

struct Race_4f4bd0
{
    short w0;
    short pad2;
    int f4;
    int f8;
    int fc;
    char b10;
    char b11;
    char pad12[2];
    int f14;
    int f18;
    char pad1c[4];
    Slot_5207f0 slots[4];
    char b240;
    char pad241[3];
    Vec3i_m3ab v244;
    char pad250[4];
    int f254;
    int f258;
    short w25c;
    char b25e;
    char pad25f[5];
    int f264;
    int f268;
    char b26c;
    char b26d;
    char b26e;
    char pad26f;
    int f270;
    int f274;
    int f278;
    int f27c;
    int f280;
    int f284;
    int f288;
    int f28c;
    int f290;
    char pad294[4];
    Table_491890 table;
    char pad299[0x7c4 - 0x299];
    int f7c4;
    char pad7c8[0x7e8 - 0x7c8];
    int f7e8;
    char pad7ec[0x854 - 0x7ec];
    int f854;
    int f858;
    char b85c;

    void FUN_4f4bd0();
};

// NONMATCHING: the 0x258 and 0x264 zero groups are stored without lea in the EXE
void Race_4f4bd0::FUN_4f4bd0()
{
    int i;
    w0 = 0;
    f4 = 0;
    f8 = 0;
    f18 = 0;
    f14 = 0;
    for (i = 0; i < 4; i++)
        slots[i].FUN_5207f0();
    memset(&v244, 0, sizeof(v244));
    f254 = 0;
    memset(&f258, 0, 7);
    memset(&f264, 0, 8);
    b26c = 0;
    b26d = 0;
    b26e = 0;
    f270 = -1;
    f274 = 0;
    f278 = 3600;
    f27c = -1;
    f280 = 0;
    f284 = 3600;
    f288 = 3600;
    f28c = 3600;
    f290 = 3600;
    table.FUN_491890();
    f7c4 = 0;
    f7e8 = 0;
    f854 = 0;
    f858 = 0;
    b240 = 0;
    b85c = 0;
    b10 = 0;
    b11 = 0;
    fc = 2;
}
KEEP_METHOD(void, Race_4f4bd0, FUN_4f4bd0, ())
