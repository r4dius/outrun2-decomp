// Game functions from 0x4b99e0 upwards (sixth batch).
#include "matching.h"
#include <string.h>
#include <stdlib.h>

struct Item_84b7e0
{
    char pad0[0x1c];
    int value;
    char pad20[0x58];
};

struct Table_84b7e0
{
    Item_84b7e0 items[15];
};
extern Table_84b7e0 *g_84b7e0[];
int FUN_4e9fd0(int, int, int);

int FUN_4e8230(int index, int arg)
{
    int sum = 0;
    int i;
    if (g_84b7e0[index])
    {
        for (i = 0; i < 15; i++)
            sum += FUN_4e9fd0(i, g_84b7e0[index]->items[i].value, arg);
        i = sum / 41 - 1;
        if (i >= 0)
            return i;
    }
    return 7;
}
KEEP_FUNCTION(FUN_4e8230)

extern unsigned char g_7c27d4;
extern int g_7c24b4;
extern int g_7c24b0;
extern char g_7c24cd;

inline void setOptionInt(int *dst, float v)
{
    g_7c27d4 |= 2;
    *dst = (int)v;
}

inline void setOptionByte(char *dst, char v)
{
    g_7c27d4 |= 2;
    *dst = v;
}

struct Slider_446420
{
    int FUN_446420();
    char data[0xc0];
};

struct Toggle_446080
{
    char FUN_446080();
};

struct Options_4d7ab0
{
    char pad0[0x7fc];
    Slider_446420 music;
    Slider_446420 effects;
    Toggle_446080 vibration;

    void FUN_4d7ab0();
};

// NONMATCHING: the EXE sets the option flag with load/or/store for the second slider too.
void Options_4d7ab0::FUN_4d7ab0()
{
    setOptionInt(&g_7c24b4, (float)music.FUN_446420());
    setOptionInt(&g_7c24b0, (float)effects.FUN_446420());
    setOptionByte(&g_7c24cd, vibration.FUN_446080());
}
KEEP_METHOD(void, Options_4d7ab0, FUN_4d7ab0, ())

struct Grid_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
    void FUN_51f280(int, int, int);
};

struct Menu_4ce340
{
    char pad0[0xec];
    int extended;
    char padf0[0x298 - 0xf0];
    Grid_51e140 grid;

    void FUN_4ce340();
};

void Menu_4ce340::FUN_4ce340()
{
    int rows = extended ? 15 : 6;
    int kind = (extended != 0) + 1;
    int i;
    for (i = 0; i < rows; i++)
        grid.FUN_51e140(kind, i, 0, 0, 0, 0, 1, i, 0, 1, 1, rows);
    grid.FUN_51f280(0, 0, 1);
}
KEEP_METHOD(void, Menu_4ce340, FUN_4ce340, ())

struct Stream_m3f_491860
{
    void FUN_491860(void *, int);
};
void FUN_4578d0(int, int, int, int, int);

void FUN_4f59f0(Stream_m3f_491860 *s, unsigned short *value)
{
    unsigned short a;
    unsigned short b;
    int c;
    int d;
    s->FUN_491860(&a, 2);
    s->FUN_491860(&b, 2);
    s->FUN_491860(&c, 4);
    s->FUN_491860(&d, 4);
    FUN_4578d0(a, b, c, *value, d);
}
KEEP_FUNCTION(FUN_4f59f0)

struct Src_5219b0
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
};

struct Event_85b358
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    char pad[0x2c - 0x1c];
};
extern Event_85b358 g_85b358[250];
extern int g_85b350;

struct Events_5219b0
{
    void FUN_5219b0(Src_5219b0 *, int);
};

// NONMATCHING: register allocation (the EXE keeps the count in edx and adds to memory).
void Events_5219b0::FUN_5219b0(Src_5219b0 *s, int add)
{
    int n = g_85b350;
    if (n >= 250)
        return;
    g_85b358[n].f10 = s->f10;
    g_85b358[n].f18 = s->f18;
    g_85b358[n].f14 = -1;
    g_85b358[n].f4 = s->f4;
    if (s->f8)
        g_85b358[n].f4 += add;
    g_85b358[n].f0 = s->f0;
    g_85b358[n].fc = 0;
    g_85b350 = n + 1;
}

struct Vec3_516fa0
{
    float x;
    float y;
    float z;
};

struct Body_516fa0
{
    char pad0[0x10];
    Vec3_516fa0 f10;
    char pad1c[0x68 - 0x1c];
    Vec3_516fa0 f68;
    Vec3_516fa0 f74;
};
void FUN_40ef10(Vec3_516fa0 *, const Vec3_516fa0 *);
void FUN_409f90(Vec3_516fa0 *);
void FUN_40a840(Vec3_516fa0 *, float);
void FUN_40a8a0(Vec3_516fa0 *, float);
void FUN_40eff0(Vec3_516fa0 *, const Vec3_516fa0 *, const Vec3_516fa0 *);
void FUN_40a010();

void FUN_516fa0(Body_516fa0 *b, const Vec3_516fa0 *v, float pitch, float yaw)
{
    Vec3_516fa0 rx;
    Vec3_516fa0 ry;
    Vec3_516fa0 r;
    FUN_40ef10(&b->f74, v);
    FUN_409f90(&b->f10);
    FUN_40a840(&ry, yaw);
    FUN_40a8a0(&rx, pitch);
    FUN_40eff0(&r, &ry, &rx);
    FUN_40ef10(&b->f68, &r);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_516fa0)

struct Net_m3f_7d68ac
{
    char pad[8];
    char b8;
};
extern Net_m3f_7d68ac *g_7d68ac;
Net_m3f_7d68ac **g_7d68ac_addr_f = &g_7d68ac;
extern signed char g_65a7a6;
extern int g_7d68a4;
extern int g_7d68a8;
extern int g_850b00;
extern float g_7c24e8;
extern float g_62806c;

struct Obj_659930
{
    void FUN_4edce0(int);
};
extern Obj_659930 g_659930;
void FUN_490290();
void FUN_456cb0();
void FUN_4f5320();
void FUN_49b450(int);
void FUN_4f5150();

void FUN_4f5270()
{
    if (!g_7d68ac)
        return;
    FUN_490290();
    FUN_456cb0();
    FUN_4f5320();
    g_7d68a8 = g_7d68a4;
    g_850b00 = g_65a7a6;
    g_659930.FUN_4edce0(4);
    FUN_49b450(1);
    FUN_4f5150();
    g_7c24e8 += 1.0f;
    g_7d68ac->b8 = 1;
}
KEEP_FUNCTION(FUN_4f5270)

extern float g_628244;

float __stdcall FUN_4ff610(float a, float b)
{
    float r = 0.0f;
    float d = a - b;
    if (10.0f > d)
        r = 1.0f;
    else if (30.0f > d)
    {
        r = (30.0f - d) * 0.05f;
        if (r > 1.0f)
            r = 1.0f;
    }
    return r;
}
KEEP_FUNCTION(FUN_4ff610)

struct Text_48ca40
{
    float FUN_48cae0();
    float FUN_48cad0(float);
};
void FUN_48ca40(Text_48ca40 *, const char *);
const char *FUN_465eb0(int);
extern char g_830d70;
extern char g_6255d5[];

struct Bar_4ed8a0
{
    void FUN_4ed8a0(float);
    void FUN_4ed3e0();
};

struct Screen_4e36f0
{
    char pad0[0x3194];
    Text_48ca40 title;
    char pad3195[0x4444 - 0x3195];
    Bar_4ed8a0 bar;

    void FUN_4e36f0();
};

void Screen_4e36f0::FUN_4e36f0()
{
    if (g_830d70)
    {
        FUN_48ca40(&title, FUN_465eb0(0x26f));
        return;
    }
    FUN_48ca40(&title, g_6255d5);
    bar.FUN_4ed8a0(title.FUN_48cad0(title.FUN_48cae0() + 6.0f));
    bar.FUN_4ed3e0();
}
KEEP_METHOD(void, Screen_4e36f0, FUN_4e36f0, ())

struct Field_4ecfb0
{
    int f0;
    int f4;
    int f8;
    int fc;
    char b10;
    char b11;
    char b12;
    char b13;
    char b14;
    char b15;
    char pad16[2];
    float f18;
    float f1c;
    float f20;
    float f24;
    int f28;
    int f2c;
    char b30;
    char pad31[3];
    int f34;
    int f38;

    void FUN_4ecfb0(int, float, char, char, int);
};

// NONMATCHING: argument loads scheduled in another order (edx/eax).
void Field_4ecfb0::FUN_4ecfb0(int a, float b, char c, char d, int e)
{
    fc = a;
    b11 = c;
    f18 = b;
    b30 = d;
    f1c = 16.0f;
    f4 = 0;
    f0 = -1;
    b10 = 1;
    b14 = 0;
    b15 = 0;
    b12 = 0;
    b13 = 0;
    f20 = 0.0f;
    f24 = 0.0f;
    f28 = 0xc;
    f2c = 0;
    f34 = 0;
    f38 = e;
    f8 = 0;
}
KEEP_METHOD(void, Field_4ecfb0, FUN_4ecfb0, (int, float, char, char, int))

struct Seg_508fa0
{
    int x0;
    int y0;
    float x1;
    float y1;
    int f10;
    int f14;
};

struct Path_508fa0
{
    char pad0[0xc];
    int count;
    int f10;
    float length;

    void FUN_508fa0(Seg_508fa0 *);
};

void Path_508fa0::FUN_508fa0(Seg_508fa0 *s)
{
    count = 0;
    length = 0.0f;
    while (s[count].x0 != -1)
    {
        s[count].f14 = 0;
        length += ((float)s[count].y0 + s[count].y1) - ((float)s[count].x0 + s[count].x1);
        count++;
    }
}
KEEP_METHOD(void, Path_508fa0, FUN_508fa0, (Seg_508fa0 *))

struct Node_5206e0
{
    char pad[0x330];
    int active;
    char pad334[0x350 - 0x334];
};

struct Pool_5206e0
{
    char pad0[0x10];
    short count;
    char pad12[0xa];
    Node_5206e0 *nodes;
    char pad20[0x44 - 0x20];
};
void FUN_440d10(int);
void FUN_440d30();

int FUN_5206e0(Pool_5206e0 *p)
{
    int i;
    Node_5206e0 *n = p->nodes;
    if (n)
    {
        for (i = 0; i < p->count; i++, n++)
        {
            if (n->active)
                n->active = 0;
        }
    }
    if (p->nodes)
    {
        FUN_440d10(0);
        free(p->nodes);
        FUN_440d30();
        p->nodes = 0;
    }
    memset(p, 0, sizeof(*p));
    return 1;
}
KEEP_FUNCTION(FUN_5206e0)

extern char g_7d68bc;

struct Screen_4db610
{
    char pad[0x26161];
    signed char page;

    void FUN_4db3a0(int);
    void FUN_4db610();
};

void Screen_4db610::FUN_4db610()
{
    if (!g_7d68bc)
        return;
    switch (page)
    {
    case 0:
        FUN_4db3a0(0);
        break;
    case 1:
        FUN_4db3a0(2);
        break;
    case 2:
        FUN_4db3a0(1);
        break;
    case 4:
        FUN_4db3a0(3);
        break;
    case 5:
        FUN_4db3a0(4);
        break;
    case 6:
        FUN_4db3a0(5);
        break;
    case 3:
        FUN_4db3a0(6);
        break;
    }
}
KEEP_METHOD(void, Screen_4db610, FUN_4db610, ())

struct Lobby_830d48
{
    void FUN_492520(int, int);
    void FUN_4920e0(int);
};
extern Lobby_830d48 g_830d48;
extern char g_835770[];
extern char g_835900[];

struct Net2_m3f_7d68ac
{
    int FUN_454800(char *, char *, int, int);
};
int FUN_43fa00();

struct Screen_4e3460
{
    char pad0[0x38];
    int session;
    char pad3c[0x4488 - 0x3c];
    int timer;

    void FUN_4e3460();
};

void Screen_4e3460::FUN_4e3460()
{
    if (g_7d68ac)
    {
        timer += FUN_43fa00();
        if (timer > 0x1e)
        {
            g_830d48.FUN_492520(0, 1);
            g_830d48.FUN_4920e0(1);
            session = ((Net2_m3f_7d68ac *)g_7d68ac)->FUN_454800(g_835900, g_835770, 4, 0);
            timer = 0;
        }
        return;
    }
    session = 0;
}
KEEP_METHOD(void, Screen_4e3460, FUN_4e3460, ())
