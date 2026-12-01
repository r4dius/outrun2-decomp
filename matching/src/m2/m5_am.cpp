// Game functions from 0x482f20 upwards (twenty-third batch).
#include "matching.h"
#include <stdio.h>
#include <string.h>

void FUN_4be0b0();
int FUN_44c940(int);
void FUN_42d280(int, int, int, unsigned char, float, int);
int FUN_4297f0(int);
int FUN_495510(int);
void FUN_4ba9d0(int, int, int, const char *, int, float);

struct Pos_5c7080
{
    int x;
    int y;
};
extern Pos_5c7080 g_5c7080[];
extern int g_5c7058[];
extern int g_689214;
extern int g_689218;
extern char g_844895[];
extern char g_5c210c[];

struct Rank_4be270
{
    char pad0[0x68];
    int f68;
};

// NONMATCHING: register choice: the EXE keeps the index in esi and the row pointer in edi, 3052 swaps them
void FUN_4be270(Rank_4be270 *o)
{
    char buf[0x20];
    FUN_4be0b0();
    int start = FUN_44c940(o->f68) - 4;
    if (start < 0)
        start = 0;
    int i;
    for (i = start; i < FUN_44c940(o->f68); i++)
    {
        int k = i - start;
        FUN_42d280(0x2c0042, g_5c7080[k].x, g_5c7080[k].y, 0, 5.0f, -1);
        int r = (i + 1) % 10;
        int d = (i + 1) / 10;
        if (d > 0)
            FUN_42d280(g_5c7058[d], g_5c7080[k].x + g_689218, g_5c7080[k].y, 0, 5.0f, -1);
        FUN_42d280(g_5c7058[r], g_5c7080[k].x + g_689214 + g_689218, g_5c7080[k].y, 0, 5.0f, -1);
        if (g_844895[i + 1])
            FUN_4297f0(0xff00ff00);
        sprintf(buf, g_5c210c, FUN_495510(i));
        FUN_4ba9d0(10, 0x1cc, k * 0x15 + 0x53, buf, 9, 1.0f);
        FUN_4297f0(-1);
    }
    int k = i - start;
    FUN_42d280(0x2c0042, g_5c7080[k].x, g_5c7080[k].y, 0, 5.0f, -1);
    int r = (i + 1) % 10;
    int d = (i + 1) / 10;
    if (d > 0)
        FUN_42d280(g_5c7058[d], g_5c7080[k].x + g_689218, g_5c7080[k].y, 0, 5.0f, -1);
    FUN_42d280(g_5c7058[r], g_5c7080[k].x + g_689214 + g_689218, g_5c7080[k].y, 0, 5.0f, -1);
    sprintf(buf, g_5c210c, FUN_495510(FUN_44c940(o->f68)));
    FUN_4ba9d0(10, 0x1cc, k * 0x15 + 0x53, buf, 9, 1.0f);
}
KEEP_FUNCTION(FUN_4be270)

int FUN_465eb0(int);
void FUN_42c360(int);
int FUN_42c370(const char *);
struct Box_48d0c0
{
    void FUN_48d0c0(int, int, int, float, float, float, float, int, int);
};
struct Obj_48ca90
{
    int FUN_48ca90();
};
struct Obj_48cad0
{
    float FUN_48cad0();
    float FUN_48cae0();
};
struct Obj_48cac0
{
    void FUN_48cac0(int);
};
struct Gauge_48d4e0
{
    void FUN_48d4e0(float, float, float, float);
};
struct Field_4ecfb0
{
    void FUN_4ecfb0(int, float, char, char, int);
};
struct Pos_48e260
{
    void FUN_4ed8a0(float, float);
};
struct Obj_48e250
{
    void FUN_4ed880(float);
    void FUN_4ed890(float);
};
struct Obj_4ed8c0
{
    void FUN_4ed8c0(int);
};
struct Field_4ed160
{
    void FUN_4ed160(int, int);
};
struct List_4ed360
{
    void FUN_4ed360(int);
    int FUN_4ed810();
    void FUN_4ed8d0();
};
extern char g_6255d5[];
extern char g_5cdc20[];
extern float g_698b1c;
extern float g_698b20;
extern float g_698b24;
extern float g_698b28;

struct Ent_4e12b0
{
    char flag;
    char pad1[11];
};

struct Scr_4e12b0
{
    char pad0[0x36];
    char f36;
    char pad37[0x44 - 0x37];
    int f44;
    char pad48[0x1320 - 0x48];
    char f1320;
    char f1321;
    char f1322;
    char pad1323[0x9c9c - 0x1323];
    Ent_4e12b0 ents[1];
    char pad9ca8[0x9d54 - 0x9ca8];
    char box;
    char pad9d55[0xb004 - 0x9d55];
    char field;
    char padb005[0xb017 - 0xb005];
    char fb017;

    void FUN_4e12b0();
};

void Scr_4e12b0::FUN_4e12b0()
{
    f36 = 0;
    ((Box_48d0c0 *)&box)->FUN_48d0c0(FUN_465eb0(0x3a6), (int)g_6255d5, 0, g_698b1c, g_698b20, g_698b24, g_698b28, 4, 0);
    ((Field_4ecfb0 *)&field)->FUN_4ecfb0((int)g_5cdc20, (float)((Obj_48ca90 *)&box)->FUN_48ca90(), 1, 0, 0);
    fb017 = 0;
    ((Pos_48e260 *)&field)->FUN_4ed8a0(((Obj_48cad0 *)&box)->FUN_48cad0(), ((Obj_48cad0 *)&box)->FUN_48cae0());
    ((Obj_48e250 *)&field)->FUN_4ed880(17.0f);
    ((Obj_4ed8c0 *)&field)->FUN_4ed8c0(5);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x233), 0);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x237), 0);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x234), 0);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x2d7), 0);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x2d8), 0);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x2da), 0);
    ((Field_4ed160 *)&field)->FUN_4ed160(FUN_465eb0(0x2d9), 0);
    int w = 0;
    FUN_42c360(0x100);
    if (!f1321)
        ((List_4ed360 *)&field)->FUN_4ed360(4);
    else if (w <= FUN_42c370((const char *)FUN_465eb0(0x2d8)))
        w = FUN_42c370((const char *)FUN_465eb0(0x2d8));
    if (!f1320)
        ((List_4ed360 *)&field)->FUN_4ed360(3);
    else if (w <= FUN_42c370((const char *)FUN_465eb0(0x2d7)))
        w = FUN_42c370((const char *)FUN_465eb0(0x2d7));
    if (!f1322)
        ((List_4ed360 *)&field)->FUN_4ed360(5);
    else if (w <= FUN_42c370((const char *)FUN_465eb0(0x2da)))
        w = FUN_42c370((const char *)FUN_465eb0(0x2da));
    if (!f1322)
        ((List_4ed360 *)&field)->FUN_4ed360(6);
    else if (w <= FUN_42c370((const char *)FUN_465eb0(0x2d9)))
        w = FUN_42c370((const char *)FUN_465eb0(0x2d9));
    if (ents[f44].flag)
    {
        ((List_4ed360 *)&field)->FUN_4ed360(0);
        ((List_4ed360 *)&field)->FUN_4ed360(2);
        ((List_4ed360 *)&field)->FUN_4ed360(1);
    }
    else
    {
        if (w <= FUN_42c370((const char *)FUN_465eb0(0x233)))
            w = FUN_42c370((const char *)FUN_465eb0(0x233));
        if (w <= FUN_42c370((const char *)FUN_465eb0(0x237)))
            w = FUN_42c370((const char *)FUN_465eb0(0x237));
        if (w <= FUN_42c370((const char *)FUN_465eb0(0x234)))
            w = FUN_42c370((const char *)FUN_465eb0(0x234));
    }
    w += 0x32;
    if (w >= 0x276)
        w = 0x276;
    else if (w <= 0x140)
        w = 0x140;
    int h = (int)(((List_4ed360 *)&field)->FUN_4ed810() * 17.0f);
    ((Gauge_48d4e0 *)&box)->FUN_48d4e0((float)(0x140 - w / 2), g_698b20, (float)w, g_698b28);
    ((Obj_48cac0 *)&box)->FUN_48cac0(h);
    ((Pos_48e260 *)&field)->FUN_4ed8a0(((Obj_48cad0 *)&box)->FUN_48cad0(), ((Obj_48cad0 *)&box)->FUN_48cae0() + 6.0f);
    ((Obj_48e250 *)&field)->FUN_4ed890((float)((Obj_48ca90 *)&box)->FUN_48ca90());
    ((List_4ed360 *)&field)->FUN_4ed8d0();
}
KEEP_METHOD(void, Scr_4e12b0, FUN_4e12b0, ())

struct Rules_4c5620
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
};
struct Hud_447000
{
    void FUN_447000(char, char);
};
struct Obj_440df0
{
    void FUN_440df0(int);
};
struct Game_m5h
{
    char pad0[0x51c];
    Hud_447000 hud;

    Rules_4c5620 *FUN_535ef0();
};
Game_m5h *FUN_4035f0_m5h();
char FUN_4165c0();
void FUN_4f3cc0();

struct Anim_51be30
{
    void FUN_51be30();
};
struct Obj_51bc30
{
    bool FUN_51bc30();
};
struct Anim_51bba0
{
    void FUN_51bba0();
};
struct List_51bb10
{
    void FUN_51bb10();
};

struct Item_68b3c4
{
    int value;
    char flag;
    char pad5[3];
};
extern Item_68b3c4 g_68b3c4[];

struct Menu_4c5620
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int f4;
    char pad8[0x34 - 8];
    char list;
    char pad35[0xe8 - 0x35];
    int fe8;
    char padec[0x14c - 0xec];
    char f14c;
    char pad14d[3];
    int f150;

    int FUN_4c5620();
};

int Menu_4c5620::FUN_4c5620()
{
    char flag = 0;
    if (f14c)
        return f150;
    ((Anim_51be30 *)&list)->FUN_51be30();
    switch (v5(1))
    {
    case 0:
        switch (fe8)
        {
        case 0:
            ((Obj_440df0 *)FUN_4035f0_m5h())->FUN_440df0(0);
            FUN_4035f0_m5h()->FUN_535ef0()->b2 = 0;
            break;
        case 1:
            ((Obj_440df0 *)FUN_4035f0_m5h())->FUN_440df0(1);
            FUN_4035f0_m5h()->FUN_535ef0()->b2 = 1;
            break;
        case 2:
            ((Obj_440df0 *)FUN_4035f0_m5h())->FUN_440df0(2);
            FUN_4035f0_m5h()->FUN_535ef0()->b2 = 2;
            FUN_4165c0();
            FUN_4f3cc0();
            flag = 1;
            break;
        case 3:
            FUN_4035f0_m5h()->FUN_535ef0()->b2 = 3;
            FUN_4165c0();
            FUN_4f3cc0();
            break;
        case 4:
            FUN_4035f0_m5h()->FUN_535ef0()->b2 = 4;
            break;
        default:
            ((Obj_440df0 *)FUN_4035f0_m5h())->FUN_440df0(5);
            FUN_4035f0_m5h()->FUN_535ef0()->b2 = 3;
            break;
        }
        f4 = g_68b3c4[fe8].value;
        if (g_68b3c4[fe8].flag)
            f150 = 4;
        else
            f150 = flag ? 5 : 1;
        ((Obj_51bc30 *)&list)->FUN_51bc30();
        f14c = 1;
        return 0;
    case 1:
    {
        Game_m5h *g = FUN_4035f0_m5h();
        g->hud.FUN_447000(0, 1);
    }
        FUN_4035f0_m5h()->FUN_535ef0()->b2 = 0;
        f4 = 0;
        f150 = 3;
        ((Obj_51bc30 *)&list)->FUN_51bc30();
        f14c = 1;
        return 0;
    case 3:
        ((Anim_51bba0 *)&list)->FUN_51bba0();
        return 0;
    case 5:
        ((List_51bb10 *)&list)->FUN_51bb10();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Menu_4c5620, FUN_4c5620, ())


int FUN_4505d0();
char FUN_43f860();
int FUN_4b99d0(const int *);
char FUN_48b140();
int FUN_451180(int);
char FUN_48b180();
char FUN_48b1a0();
int FUN_4b1670();
int FUN_4b1680(int, int);
int FUN_450320();
int FUN_45b820();
void FUN_48b430();
void FUN_4956c0();
void FUN_495a20();
void FUN_467880();
void FUN_467960();
void FUN_47ef10();
void FUN_49cdf0();
void FUN_440a30(int, int);

struct Obj_499960
{
    void FUN_499960(int);
};
extern Obj_499960 g_7c23e0;

struct Hud_7b17f8
{
    void FUN_447750(char, int, int, int, char, char, unsigned char, int);
    void FUN_4478f0(char, int, int, char, char, unsigned char);
    void FUN_447a60(char, int, int, int, char, char, unsigned char, int);
    void FUN_447c10(char, int, int, int, char, char, unsigned char, int);
};
extern Hud_7b17f8 g_7b17f8;

struct Bits_7c27d4
{
    unsigned char b0 : 1;
    unsigned char b1 : 1;
    unsigned char rest : 6;
};
extern Bits_7c27d4 g_7c27d4_bits;
extern int g_7c24ec;
extern const int *g_799d18;
extern int g_78024c;
extern int g_780258;

int FUN_45b820_o();
// NONMATCHING: register allocation: the EXE keeps the mode flag in a stack slot and the three results in ebx, edi and ebp; it also loads g_7c24ec before the call
void FUN_49cfd0()
{
    char g;
    char e;
    char d;
    g_7c24ec += FUN_4505d0();
    g_7c27d4_bits.b1 = 1;
    if (FUN_43f860())
    {
        int a = FUN_4b99d0(g_799d18);
        int b = (unsigned char)FUN_48b140();
        int c = FUN_451180(0);
        d = FUN_48b180() == 1;
        e = FUN_48b1a0() == 1;
        int f = FUN_4b1680(FUN_4b1670(), 4) - 10;
        g = g_78024c == 0 || g_78024c == 2;
        switch (g_780258)
        {
        case 1:
            if (g_78024c != 2 && g_78024c != 3)
            {
                int t = FUN_450320();
                if (g)
                    t += 0x10;
                g_7c23e0.FUN_499960(t);
                g_7b17f8.FUN_447750(g, f, a, c, d, e, b, FUN_450320());
            }
            else
            {
                g_7c23e0.FUN_499960(g ? 0x1e : 0x1f);
                g_7b17f8.FUN_4478f0(g, a, c, d, e, b);
            }
            break;
        case 2:
            g_7b17f8.FUN_447a60(g, f, FUN_45b820_o() / 10000, c, d, e, b, FUN_450320());
            break;
        case 9:
            g_7b17f8.FUN_447c10(g, f, a, c, d, e, b, FUN_450320());
            break;
        case 7:
            FUN_48b430();
            break;
        case 8:
            FUN_4956c0();
            break;
        case 6:
            FUN_495a20();
            break;
        }
    }
    FUN_467880();
    FUN_467960();
    FUN_47ef10();
    if (!FUN_43f860())
        FUN_49cdf0();
    FUN_440a30(0x182, 1);
}
KEEP_FUNCTION(FUN_49cfd0)

struct Style_4e6e60
{
    char f0;
    char pad1[0x400 - 1];
    int f400;
    int f404;
    char pad408[0x420 - 0x408];
    int f420;
    char pad424[0x42c - 0x424];
    float f42c;
    float f430;
    char pad434[0x438 - 0x434];

    void FUN_48d570();
};
struct Text_4e6e60
{
    virtual void v0();
    virtual void v1();

    void FUN_48f2d0(Style_4e6e60 *);
    void FUN_48e530(float, float);
};
struct Text_48ee80;
void FUN_48ee80(Text_48ee80 *, const char *, ...);
struct Rules_4e6e60
{
    char pad0[4];
    int f4;
};
struct Game_440f70
{
    void FUN_440f70(char, int, int);
};
struct Game_m5j
{
    Rules_4e6e60 *FUN_535ef0();
};
Game_m5j *FUN_4035f0_m5j();
struct Tbl_48fea0
{
    bool FUN_48fea0(char *);
};
extern Tbl_48fea0 g_659930;
struct Scr_4e68b0
{
    void FUN_4e68b0();
};
extern char g_84b3a0[0x20];
extern char g_69bcec[];
extern float g_69bd44;
extern float g_69bd48;
extern float g_69bd4c;
extern float g_69bd50;
extern float g_69bd3c;

struct Scr_4e6e60
{
    char pad0[0x34];
    char field;
    char pad35[0x47 - 0x35];
    char f47;
    char pad48[0x110 - 0x48];
    Text_4e6e60 text;
    char pad114[0xd1c - 0x114];
    char fd1c;
    char padd1d[3];
    char box;
    char padd21[0x1fd0 - 0xd21];
    char f1fd0[0x11];
    bool f1fe1;
    bool f1fe2;
    bool f1fe3;
    char pad1fe4[0x26f0 - 0x1fe4];
    bool f26f0;

    bool FUN_4e6e60();
};

bool Scr_4e6e60::FUN_4e6e60()
{
    Style_4e6e60 st;
    f26f0 = false;
    f1fe2 = false;
    f1fe1 = false;
    f1fe3 = false;
    ((Box_48d0c0 *)&box)->FUN_48d0c0(FUN_465eb0(0x2a), (int)g_6255d5, 0, g_69bd44, g_69bd48, g_69bd4c, g_69bd50, 8, 0);
    st.FUN_48d570();
    st.f42c = -135.0f;
    st.f0 = 0;
    st.f400 = 9;
    st.f404 = 0xa;
    st.f420 = 0xff3f474a;
    st.f430 = -8.0f;
    ((Field_4ecfb0 *)&field)->FUN_4ecfb0((int)g_69bcec, (float)((Obj_48ca90 *)&box)->FUN_48ca90(), 1, 0, 0);
    f47 = 0;
    ((Pos_48e260 *)&field)->FUN_4ed8a0(((Obj_48cad0 *)&box)->FUN_48cad0(), ((Obj_48cad0 *)&box)->FUN_48cae0() + 4.0f);
    ((Obj_48e250 *)&field)->FUN_4ed880(17.0f);
    ((Obj_4ed8c0 *)&field)->FUN_4ed8c0(9);
    int i = 0;
    int s = 0;
    for (; i < 12; i++)
    {
        switch (i)
        {
        case 0:
            s = FUN_465eb0(0x2f);
            break;
        case 1:
            s = FUN_465eb0(0x32);
            break;
        case 2:
            s = FUN_465eb0(0x4d);
            break;
        case 3:
            s = FUN_465eb0(0x4e);
            break;
        case 4:
            s = FUN_465eb0(0x54);
            break;
        case 5:
            s = FUN_465eb0(0x5b);
            break;
        case 6:
            s = FUN_465eb0(0x62);
            break;
        case 7:
            s = FUN_465eb0(0x67);
            break;
        case 8:
            s = FUN_465eb0(0xd1);
            break;
        case 9:
            s = FUN_465eb0(0xcb);
            break;
        case 10:
            s = FUN_465eb0(0xd5);
            break;
        case 11:
            s = FUN_465eb0(0xdb);
            break;
        }
        ((Field_4ed160 *)&field)->FUN_4ed160(s, 0);
    }
    ((List_4ed360 *)&field)->FUN_4ed360(5);
    if (!FUN_4035f0_m5j()->FUN_535ef0()->f4)
    {
        ((List_4ed360 *)&field)->FUN_4ed360(0);
        ((List_4ed360 *)&field)->FUN_4ed360(1);
        ((List_4ed360 *)&field)->FUN_4ed360(4);
    }
    ((Scr_4e68b0 *)this)->FUN_4e68b0();
    int len = strlen(g_84b3a0);
    if (len && !g_659930.FUN_48fea0(g_84b3a0))
        memset(g_84b3a0, 0, sizeof(g_84b3a0));
    strncpy(f1fd0, g_84b3a0, 0x10);
    text.v1();
    text.FUN_48f2d0(&st);
    FUN_48ee80((Text_48ee80 *)&text, (const char *)FUN_465eb0(0xe2));
    text.FUN_48e530(g_69bd3c, 352.0f);
    ((Game_440f70 *)FUN_4035f0_m5j())->FUN_440f70(1, 0x1e, 7);
    fd1c = 1;
    return true;
}
KEEP_METHOD(bool, Scr_4e6e60, FUN_4e6e60, ())

struct Info_4c0a10
{
    char pad0[0x19];
    char f19;
    char pad1a[0x4b - 0x1a];
    signed char f4b;
};
void FUN_4c0a10(Info_4c0a10 *p);
void FUN_4bf570(Info_4c0a10 *p);
void FUN_429530(unsigned int, float, float, int, int);
char FUN_456d60();
extern int g_8449e8;
extern int g_84a238;
extern int g_84a21c;
extern int g_844928;
extern int g_844954;
extern int g_5c922c[];

// NONMATCHING: the EXE tail-jumps to FUN_4bf570 (m7, not written yet); against its stub 3052 pushes and calls
void FUN_4c22e0(Info_4c0a10 *p)
{
    if (g_8449e8)
    {
        if (g_84a238)
            FUN_429530(0x2e0050, 0.0f, 0.0f, 10, g_84a21c);
        else
            FUN_429530(0x2e0050, 0.0f, 0.0f, 10, 0);
    }
    if (p->f4b < 1)
        FUN_4c0a10(p);
    else
        FUN_4bf570(p);
}
KEEP_FUNCTION(FUN_4c22e0)

void FUN_4c1e80(Info_4c0a10 *p)
{
    char c = p->f19;
    if ((unsigned char)FUN_456d60() <= 1 && g_844928)
    {
        float t = (float)g_844954;
        FUN_429530(0x2e0000, t * 4.37f + 563.0f, 406.0f - t * 12.0f, 10, 0);
        FUN_429530(g_5c922c[c], 0.0f, 0.0f, 9, 0);
    }
    FUN_4c0a10(p);
}
KEEP_FUNCTION(FUN_4c1e80)
