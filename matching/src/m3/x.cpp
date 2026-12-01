// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x4b99e0 upwards (twenty-fourth batch).
#include "matching.h"
#include <stdio.h>

struct Desc_m3x_48d570
{
    Desc_m3x_48d570();
    char b0;
    char pad1[0x3ff];
    int f400;
    int f404;
    char pad408[0x14];
    char b41c;
    char pad41d[3];
    int color;
    char pad424[0x438 - 0x424];
};

struct Text_m3x_48f2d0
{
    virtual void v0();
    virtual void v1();
    void FUN_48f2d0(Desc_m3x_48d570 *);
    void FUN_48e530(float, float);
};

struct Label_m3x_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
    void FUN_51bdb0(int);
};

struct Obj_m3x_65f0c0
{
    void FUN_4940d0();
};
extern Obj_m3x_65f0c0 g_65f0c0;
extern char g_6255d5[];
extern char g_5ccc00[];
extern char g_84b0f6;
extern signed char g_84b20c;
float FUN_4af500();
void FUN_48ee80(void *, const char *);

struct Screen_4d8ee0
{
    int f0;
    int state;
    char pad8[0x2c];
    Label_m3x_51b7b0 label;
    char pad35[0x14d - 0x35];
    char b14d;
    char pad14e[6];
    char b154;
    char pad155[3];
    Text_m3x_48f2d0 text;
    char pad15c[0x5e4 - 0x15c];
    float start;
    int f5e8;

    bool FUN_4d8ee0();
};

bool Screen_4d8ee0::FUN_4d8ee0()
{
    state = 0x53;
    b14d = 0;
    b154 = 0;
    g_84b0f6 = 0;
    f5e8 = 0;
    start = FUN_4af500();
    Desc_m3x_48d570 d;
    d.f400 = 9;
    d.f404 = 13;
    d.b41c = 0;
    d.color = 0xff3f474a;
    text.v1();
    text.FUN_48f2d0(&d);
    FUN_48ee80(&text, g_6255d5);
    text.FUN_48e530(60.0f, 342.0f);
    label.FUN_51b7b0(g_5ccc00, 0, 6);
    label.FUN_51bdb0(g_84b20c);
    g_65f0c0.FUN_4940d0();
    return true;
}
KEEP_METHOD(bool, Screen_4d8ee0, FUN_4d8ee0, ())

struct Text_m3x_48ca90
{
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0(float);
    void FUN_48cac0(int);
};

struct List_m3x_4ecfb0
{
    void FUN_4ecfb0(char *, float, int, int, int);
    int FUN_4ed9b0(int, int);
    void FUN_4ed8c0(int);
    void FUN_4ed880(float);
    void FUN_4ed8a0(float);
    void FUN_4ed360(int);
    void FUN_4ed8d0();
    int FUN_4ed810();
};
extern char g_6991d8[];

struct Screen_4e3610
{
    char pad0[0x3194];
    Text_m3x_48ca90 text;
    char pad3195[0x4444 - 0x3195];
    List_m3x_4ecfb0 list;

    void FUN_4e3610();
};

// NONMATCHING: the EXE converts the height into eax (ours ecx).
void Screen_4e3610::FUN_4e3610()
{
    float h;
    int ih;
    list.FUN_4ecfb0(g_6991d8, (float)text.FUN_48ca90(), 1, 0, 0);
    list.FUN_4ed9b0(6, 0);
    list.FUN_4ed9b0(10, 0);
    list.FUN_4ed9b0(8, 0);
    list.FUN_4ed8c0(12);
    list.FUN_4ed880(17.0f);
    list.FUN_4ed8a0(text.FUN_48cad0(text.FUN_48cae0() + 6.0f));
    list.FUN_4ed360(1);
    list.FUN_4ed360(2);
    list.FUN_4ed8d0();
    h = (float)(int)(list.FUN_4ed810() * 17.0f);
    if (!(h > 34.0f))
        h = 34.0f;
    ih = (int)h;
    text.FUN_48cac0(ih);
}
KEEP_METHOD(void, Screen_4e3610, FUN_4e3610, ())

struct Text_m3x_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cef0(int, int);
};

struct Obj_m3x_659930
{
    int FUN_56ee70();
};
extern Obj_m3x_659930 g_659930;
const char *FUN_465eb0(int);
extern char g_626468[];
extern int g_98ab08;
extern float g_6a10dc;
extern float g_6a10e0;
extern float g_6a10e4;
extern float g_6a10e8;
void FUN_440930();

struct Screen_4eba10
{
    char pad0[0x960];
    Text_m3x_48d0c0 text;
    char pad964[0x1c05 - 0x964];
    char b1c05;

    void FUN_48d6d0();
    bool FUN_4eba10();
};

// NONMATCHING: the EXE loads the four float globals in another order.
bool Screen_4eba10::FUN_4eba10()
{
    char buf[0x100];
    FUN_48d6d0();
    if (g_98ab08 == 0x3c)
        sprintf(buf, g_626468, FUN_465eb0(0x274));
    else
        sprintf(buf, g_626468, FUN_465eb0(0x275));
    text.v1();
    b1c05 = 1;
    text.FUN_48d0c0(FUN_465eb0(0x26a), buf, 1, g_6a10dc, g_6a10e0, g_6a10e4, g_6a10e8, 0x11, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    if (g_659930.FUN_56ee70() == 1)
        FUN_440930();
    return true;
}
KEEP_METHOD(bool, Screen_4eba10, FUN_4eba10, ())

void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *);

struct Card_4e4a70
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    char pad4[0x918 - 4];
    char hasEntry;
    char locked;
    char pad91a[0x924 - 0x91a];
    float x;
    float y;
    char pad92c[0x9e0 - 0x92c];
    char ready;

    void FUN_48e530(float, float);
    void FUN_4e4a70();
};

void Card_4e4a70::FUN_4e4a70()
{
    if (!ready)
        return;
    FUN_48e530(x + 5.0f, y);
    v3();
    FUN_42ca60(9);
    FUN_42ccb0(10);
    FUN_42cca0(0xff3f474a);
    FUN_42c360(2);
    FUN_42cc00((int)(x + 398.0f), (int)(y + 2.0f));
    if (hasEntry)
    {
        if (locked)
            FUN_42cdd0(FUN_465eb0(0x289));
        else
            FUN_42cdd0(FUN_465eb0(0x47e));
    }
    else
        FUN_42cdd0(FUN_465eb0(0x471));
}
KEEP_METHOD(void, Card_4e4a70, FUN_4e4a70, ())

struct Iface_m3x_4d7b80
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Game_m3x_4035f0
{
    void FUN_440de0(int);
};
Game_m3x_4035f0 *FUN_4035f0();

struct Obj_m3x_7c24f0
{
    void FUN_4eef20(int);
};
extern Obj_m3x_7c24f0 g_7c24f0;

struct Obj2_m3x_659930
{
    void FUN_4edce0(int);
};
extern int g_84b208;
extern int g_7c24ec;
extern unsigned char g_7c27d4;
extern int g_780258;
int FUN_4505d0();
void FUN_450230(int);
bool FUN_43f860();
void FUN_4857c0();
int FUN_456e10();
bool FUN_4964b0();
void FUN_440a10(int, int);

struct Options_4d7b80
{
    char pad0[0x9b0];
    int f9b0;
    char pad9b4[4];
    char b9b8;
    char pad9b9[3];
    Iface_m3x_4d7b80 iface;

    void FUN_4d7b80();
};

// NONMATCHING: the EXE keeps the constant 2 in ebx for the flag and the state store.
void Options_4d7b80::FUN_4d7b80()
{
    iface.v4();
    if (g_84b208 > 0)
    {
        int old = g_7c24ec;
        int v = FUN_4505d0();
        int n;
        v += old;
        g_7c27d4 |= 2;
        g_7c24ec = v;
        FUN_450230(6);
        if (FUN_43f860())
        {
            FUN_4857c0();
            FUN_4035f0()->FUN_440de0(0x22);
        }
        else
            FUN_4035f0()->FUN_440de0(0x1e);
        n = FUN_456e10() - 1;
        if (n > 0 && FUN_4964b0())
        {
            g_7c24f0.FUN_4eef20(n);
            g_7c27d4 |= 2;
        }
        FUN_440a10(8, 0x18);
        if (g_780258 == 3 || g_780258 == 4)
            ((Obj2_m3x_659930 *)&g_659930)->FUN_4edce0(0x10);
        f9b0 = 2;
        b9b8 = 1;
        return;
    }
    b9b8 = 1;
    f9b0 = 2;
}
KEEP_METHOD(void, Options_4d7b80, FUN_4d7b80, ())

struct Vec3_m3x
{
    float x;
    float y;
    float z;
};
extern const char *g_5e62f4;
extern const char *g_5e62f8;
extern const char *g_5e62fc;
extern Vec3_m3x g_5e6300;
extern Vec3_m3x g_5e630c;
extern Vec3_m3x g_5e6318;
extern Vec3_m3x g_5e6324;
extern char g_5e64c0[];
extern char g_5e64ac[];
int FUN_448cd0(const char *);

struct Fx_513750
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    Vec3_m3x a;
    Vec3_m3x b;
    Vec3_m3x c;
    Vec3_m3x d;
    int f50;
    int f54;
    int f58;
    int f5c;

    Fx_513750 *FUN_513750();
};

Fx_513750 *Fx_513750::FUN_513750()
{
    fc = 0x19;
    f10 = f14 = FUN_448cd0(g_5e62f4);
    f18 = FUN_448cd0(g_5e62f8);
    f1c = FUN_448cd0(g_5e62fc);
    a = g_5e6300;
    b = g_5e630c;
    c = g_5e6318;
    d = g_5e6324;
    f50 = 0x27;
    f54 = 0x38;
    f58 = FUN_448cd0(g_5e64c0);
    f5c = FUN_448cd0(g_5e64ac);
    f8 = 0;
    f4 = 0;
    return this;
}
KEEP_METHOD(Fx_513750 *, Fx_513750, FUN_513750, ())

struct Cfg_m3x_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game2_m3x_4035f0
{
    Cfg_m3x_535ef0 *FUN_535ef0();
};
Game2_m3x_4035f0 *FUN_4035f0_x();
extern char g_672df8;

struct Panel_m3x_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};

struct Menu_4ca8c0
{
    char pad0[0x34];
    int f34;
    char pad38[0xec - 0x38];
    int fec;
    char padf0[0x331 - 0xf0];
    char b331;
    char pad332[0x33c - 0x332];
    Panel_m3x_51c600 panel;
    char pad33d[0x26459 - 0x33d];
    unsigned char page;
    char pad2645a[0x271e0 - 0x2645a];
    char b271e0;
    char pad271e1[3];
    char name[0x40];
    char pad27224[0x27f98 - 0x27224];
    int f27f98;

    void FUN_4ca400(int, int, int);
    void FUN_4ca740();
    void FUN_4ca8c0();
};

struct Obj_m3x2_65f0c0
{
    void FUN_493dd0();
};

void Menu_4ca8c0::FUN_4ca8c0()
{
    unsigned char p;
    b271e0 = 0;
    FUN_48ee80(name, g_6255d5);
    f34 = 0;
    b331 = 0;
    ((Obj_m3x2_65f0c0 *)&g_65f0c0)->FUN_493dd0();
    panel.FUN_51c600();
    if (f27f98 == 5)
    {
        if (FUN_4035f0_x()->FUN_535ef0()->mode == 1)
            panel.FUN_51c440(1, 0);
        else
            panel.FUN_51c440(5, 0);
    }
    else
        panel.FUN_51c440(6, 0);
    p = page;
    if (p == 0 || p == 4 || p == 6 || p == 5)
    {
        if (p == 6)
            g_672df8 = 1;
        FUN_4ca400(fec, 0, 5);
        return;
    }
    if (p == 1 || p == 2 || p == 3)
    {
        FUN_4ca740();
        panel.FUN_51f280(page, (unsigned char)f34, 0);
    }
}
KEEP_METHOD(void, Menu_4ca8c0, FUN_4ca8c0, ())
