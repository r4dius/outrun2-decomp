// Game functions from 0x4b99e0 upwards (twelfth batch).
#include "matching.h"
#include <stdio.h>

struct Ev_85b358
{
    int f0;
    unsigned short id;
    short pad6;
    int f8;
    int fc;
    int kind;
    char pad14[0x2c - 0x14];
};
extern Ev_85b358 g_85b358[];
extern int g_85b350;

struct Who_7d3188
{
    int f0;
};

struct Net_7d3188
{
    char pad[0xc];
    int fc;
    int f10;
    Who_7d3188 *who;
};
extern Net_7d3188 *g_7d3188;
int FUN_44f0f0(int, unsigned short);

struct Score_5086b0
{
    char pad0[0x1f54];
    int score;

    void FUN_5086b0();
};

void Score_5086b0::FUN_5086b0()
{
    float sum;
    int i;
    score = 0;
    sum = 0.0f;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b358[i].kind == 10)
        {
            if (FUN_44f0f0(g_7d3188->who->f0, g_85b358[i].id))
                sum += 0.5f;
            else
                sum += 1.0f;
        }
    }
    score = (int)sum;
}
KEEP_METHOD(void, Score_5086b0, FUN_5086b0, ())

struct Iface_4d6630
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Game_m3l_4035f0
{
    void FUN_440de0(int);
    void FUN_441300(int);
};
Game_m3l_4035f0 *FUN_4035f0();

struct Obj_m3l_659930
{
    void FUN_4edce0(int);
};
extern Obj_m3l_659930 g_659930;
extern int g_84b208;
extern unsigned char g_7c27d4;
extern int g_7c24ec;
void FUN_450230(int);
int FUN_4505d0();
void FUN_4857c0();
bool FUN_43f860();
void FUN_440a10(int, int);

struct Screen_4d6630
{
    char pad0[0x9b0];
    int f9b0;
    char pad9b4[4];
    char b9b8;
    char pad9b9[3];
    Iface_4d6630 iface;

    void FUN_4d6630();
};

void Screen_4d6630::FUN_4d6630()
{
    iface.v4();
    if (g_84b208 > 0)
    {
        int old;
        int v;
        FUN_450230(7);
        old = g_7c24ec;
        v = FUN_4505d0();
        v += old;
        g_7c27d4 |= 2;
        g_7c24ec = v;
        FUN_4857c0();
        if (FUN_43f860())
            FUN_4035f0()->FUN_440de0(0x22);
        else
            FUN_4035f0()->FUN_440de0(0x1b);
        FUN_440a10(8, 0x18);
        g_659930.FUN_4edce0(8);
    }
    b9b8 = 1;
    f9b0 = 2;
}
KEEP_METHOD(void, Screen_4d6630, FUN_4d6630, ())

struct Who2_7d3188
{
    char pad[0xc];
    unsigned int fc;
};
extern int g_6adde0;
extern int g_6adde4[];
extern int g_6addf4[];

struct Lap_4ff170
{
    char pad0[0x24];
    int f24;
    float f28;
    float f2c;
    int f30;
    int f34;
    char pad38[0x64 - 0x38];
    float f64;
};

struct Race_4ff170
{
    char pad0[0x5810];
    int level;

    int FUN_4ff170(Lap_4ff170 *);
};

int Race_4ff170::FUN_4ff170(Lap_4ff170 *r)
{
    r->f30 = (int)(r->f28 - r->f2c);
    if (r->f30 < 0)
        r->f30 = 0;
    if (r->f30 > g_6adde0)
        r->f30 = g_6adde0;
    if (r->f24 >= 4)
    {
        r->f34 += g_6adde4[level];
        if (g_7d3188)
        {
            int k = ((Who2_7d3188 *)g_7d3188)->fc & 0xff;
            if (k >= 5)
                k = 4;
            r->f34 += g_6addf4[k];
        }
        r->f34 += (int)(r->f64 * 0.2f);
    }
    return r->f34 + r->f30;
}
KEEP_METHOD(int, Race_4ff170, FUN_4ff170, (Lap_4ff170 *))

struct Hdr_520750
{
    unsigned short w0;
    unsigned short w2;
    unsigned short w4;
    short pad6;
    unsigned int f8;
    int fc;
    int f10;
    int f14;
};

struct Snd_520750
{
    char pad0[8];
    int f8;
    char padc[6];
    short w12;
    char pad14[2];
    unsigned short w16;
    char pad18[4];
    int f1c;
    int f20;
    int f24;
    float f28;
    short w2c;
    char pad2e[2];
    float f30;
    short w34;
    char pad36[2];
    int f38;
    int f3c;
    int f40;
};
void FUN_522f70(Snd_520750 *, int, unsigned int);

int FUN_520750(Snd_520750 *s, Hdr_520750 *h, int base)
{
    s->f30 = 0.1f;
    s->w16 = h->w2;
    s->w34 = h->w4;
    s->w12 = h->w4;
    s->w2c = 0x3c;
    s->f20 = 0;
    s->f24 = h->w4 - 1;
    s->f28 = 1.0f;
    s->f8 = h->w0;
    if (s->w16 & 2)
        s->f38 = h->fc + base;
    else
        s->f3c = h->fc + base;
    s->f40 = h->f14 + base;
    FUN_522f70(s, s->f1c, h->f8 >> 1);
    return 1;
}
KEEP_FUNCTION(FUN_520750)

struct Iface_4d7260
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Options_4d7260
{
    char pad0[0x9ac];
    int page;
    char pad9b0[0x9bc - 0x9b0];
    Iface_4d7260 iface;

    void FUN_4d60c0();
    void FUN_4d62a0();
    void FUN_4d6370();
    void FUN_4d6510();
    void FUN_4d6510_b();
    void FUN_4d6a60();
    void FUN_4d7260();
};

void Options_4d7260::FUN_4d7260()
{
    iface.v3();
    switch (page)
    {
    case 1:
    case 19:
        return;
    case 4:
        FUN_4d60c0();
        return;
    case 7:
        FUN_4d62a0();
        return;
    case 10:
        FUN_4d6370();
        return;
    case 13:
        FUN_4d6510();
        return;
    case 16:
        FUN_4d6510_b();
        return;
    case 22:
        FUN_4d6a60();
        return;
    }
}
KEEP_METHOD(void, Options_4d7260, FUN_4d7260, ())

struct Text_m3l_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
};
extern int g_7d68cc;
extern float g_694dec;
extern float g_694df0;
extern float g_694df4;
extern float g_694df8;
extern char g_6255d5[];
const char *FUN_465eb0(int);

struct Screen_4dccc0
{
    int f0;
    int state;
    char pad8[0x30];
    Text_m3l_48d0c0 text;

    bool FUN_4dccc0();
};

bool Screen_4dccc0::FUN_4dccc0()
{
    char buf[0x100];
    state = 6;
    sprintf(buf, FUN_465eb0(g_7d68cc + 0x238));
    text.v1();
    text.FUN_48d0c0(g_6255d5, buf, 1, g_694dec, g_694df0, g_694df4, g_694df8, 0xe, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    FUN_4035f0()->FUN_441300(0x28);
    return true;
}
KEEP_METHOD(bool, Screen_4dccc0, FUN_4dccc0, ())

struct Item_799c28
{
    int id;
    char pad4[6];
    unsigned char ba;
    char padb[0xa];
    unsigned char b15;
    char pad16[7];
    signed char b1d;
    char pad1e;
    char b1f;
};
extern Item_799c28 *g_799c28;
extern int g_7c24bc;

struct Course_689b28
{
    int id;
    char pad[0x1c];
};
extern Course_689b28 g_689b28[];
extern Course_689b28 g_689c68[];
extern Course_689b28 *g_84a240;

struct Track_5c7170
{
    int a;
    int b;
    int c;
};
extern Track_5c7170 g_5c7170[];
extern int g_8449a0;
extern int g_844958;
void FUN_4c2ac0(int, unsigned char);
int FUN_428460(int, int, int, int, int);
void FUN_4493c0();
void FUN_424940(int);

void FUN_4bffc0()
{
    Item_799c28 *it = g_799c28;
    Course_689b28 *c;
    Track_5c7170 *t;
    if (it->b1f)
    {
        it->ba |= 1;
        it->b15++;
        FUN_4c2ac0(it->id, it->b15);
        return;
    }
    if (!g_7c24bc)
        c = &g_689b28[it->b1d];
    else
        c = &g_689c68[it->b1d];
    g_84a240 = c;
    t = &g_5c7170[c->id];
    g_8449a0 = FUN_428460(t->a, 0xc, 1, t->b, t->c);
    FUN_4493c0();
    FUN_424940(0);
    g_844958 = 1;
}
KEEP_FUNCTION(FUN_4bffc0)

struct Rec_4f3870
{
    int a;
    int b;
    int c;
    int d;
};
extern Rec_4f3870 g_84e580[][2][2][5][10];
extern Rec_4f3870 g_84ffc0[][2][2][10];

Rec_4f3870 FUN_4f3870(int mode, int a, int b, int c, int d)
{
    if (mode == 2 || mode == 3)
        return g_84ffc0[mode - 2][a][b][d];
    return g_84e580[mode][a][b][c][d];
}
KEEP_FUNCTION(FUN_4f3870)

struct Car_m3l_799d18
{
    int id;
};
extern Car_m3l_799d18 *g_799d18;
extern char g_8448a6;
int FUN_450380(int);
int FUN_43f960();
int FUN_47ee60();
int FUN_428320(int, int, int);

// NONMATCHING: register choice (the EXE reuses eax for the car id and ecx for the sound).
void FUN_4ba7b0()
{
    int sounds[6];
    int k = FUN_450380(g_799d18->id);
    sounds[0] = 0x2c0025;
    sounds[1] = 0x2c0026;
    sounds[2] = 0x2c0027;
    sounds[3] = 0x2c0028;
    sounds[4] = 0x2c0029;
    sounds[5] = 0x2c0024;
    if (g_8448a6)
        return;
    if (FUN_43f960())
        k = 5;
    else
    {
        k -= 10;
        if (k < 0 || (unsigned int)k >= 6)
            return;
    }
    if (FUN_47ee60())
    {
        FUN_428320(sounds[k], 4, 3);
        FUN_424940(0xdb);
        g_8448a6 = 1;
    }
}
KEEP_FUNCTION(FUN_4ba7b0)

struct Iface_4c6ef0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};

struct List_m3l_4ed250
{
    int current;

    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Net_m3l_7d68ac
{
    char pad[0x14];
    int count;
};
extern Net_m3l_7d68ac *g_7d68ac;
Net_m3l_7d68ac **g_7d68ac_addr_l = &g_7d68ac;
extern int g_68dc70;
void FUN_4f50d0();

struct Menu_4c6ef0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x30];
    List_m3l_4ed250 list;
    char pad38[0x70 - 0x38];
    Iface_4c6ef0 iface;

    int FUN_4c6ef0();
};

int Menu_4c6ef0::FUN_4c6ef0()
{
    iface.v2();
    if (g_7d68ac && g_7d68ac->count < 2)
        return 2;
    switch (v5(1))
    {
    case 0:
        if (list.current == 0 && g_68dc70 != 500)
        {
            FUN_4f50d0();
            return 0;
        }
        return 2;
    case 1:
        return 2;
    case 2:
        if (g_68dc70 != 500)
            list.FUN_4ed250();
        return 0;
    case 4:
        if (g_68dc70 != 500)
            list.FUN_4ed2a0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Menu_4c6ef0, FUN_4c6ef0, ())

struct Sprite_m3l_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Icon_5cae00
{
    int a;
    int b;
    int c;
};
extern Icon_5cae00 g_5cae00[];

struct Panel_4d3de0
{
    char pad0[0x898];
    Sprite_m3l_465860 frame;
    Sprite_m3l_465860 icon;

    void FUN_4d3de0(int);
};

void Panel_4d3de0::FUN_4d3de0(int k)
{
    frame.FUN_465250();
    frame.FUN_465860(0x44009a, 0x1e, 0, 0, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    frame.FUN_465970();
    icon.FUN_465250();
    icon.FUN_465860(g_5cae00[k].a, g_5cae00[k].b, g_5cae00[k].c, 0, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon.FUN_465970();
}
KEEP_METHOD(void, Panel_4d3de0, FUN_4d3de0, (int))
