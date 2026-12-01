// Network options screen.
#include "matching.h"
#include <string.h>

struct Style_4936b0
{
    char text[0x400];
    int f400;
    int f404;
    int f408;
    int f40c;
    int f410;
    int f414;
    int f418;
    char b41c;
    char pad41d[3];
    unsigned int f420;
    float f424;
    float f428;
    float f42c;
    float f430;
    int f434;

    Style_4936b0();
};

struct Win_4936b0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();

    bool FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    float FUN_48cae0();
    void FUN_48cac0(int);
};

struct Text_4936b0
{
    virtual void v0();
    virtual void v1();

    void FUN_48f2d0(Style_4936b0 *s);
    void FUN_48e530(float, float);
};

struct List_4936b0
{
    int index;
    int count;

    void FUN_48d970(int a, char b, int c, int d, char e, int f, Style_4936b0 *g, char h);
    void FUN_48e260(int, float);
    void FUN_48e280(float, float);
    void FUN_48e250(float);
    void FUN_48e2a0(int);
    void FUN_48db30(const char *);
    void FUN_48dd20(int);
    void FUN_48dd50(int);
    int FUN_48e200();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
    void FUN_4f1ce0(int);
};

struct Item_4936b0
{
    int FUN_4461d0();
    int FUN_4461c0();
    void FUN_446190();
    void FUN_446150();
    char pad[0x14];
};

struct Game_4936b0
{
    int FUN_564c90();
    void FUN_440f70(int, int, int);
};

struct Pad_4936b0
{
    void FUN_48f950();
};

extern float g_65e71c;
extern float g_65e720;
extern float g_65e724;
extern float g_65e728;
extern const char g_6255d5[];
extern int g_65e6c4;
extern int g_7d68d8;
extern int g_8360d8[];
extern int g_836100[];
extern Pad_4936b0 g_659930_s;
const char *FUN_465eb0_s(int);
void FUN_48ee80_s(Text_4936b0 *t, const char *fmt, ...);
void FUN_4c50e0_s(int);
Game_4936b0 *FUN_4035f0_4936b0();
void FUN_454140_s(int, int);

struct Scr_4936b0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x34 - 4];
    List_4936b0 list;
    char pad3c[0x4f - 0x3c];
    char f4f;
    char pad50[0x49c - 0x50];
    int f49c;
    char pad4a0[0x54c - 0x4a0];
    Text_4936b0 t54c;
    char pad550[0x9d8 - 0x550];
    Item_4936b0 items[0x10];
    char padad8[0x1018 - 0xad8];
    char f1018;
    char pad1019[3];
    Win_4936b0 win;
    char pad1020[0x22cc - 0x1020];
    char f22cc;
    char f22cd;
    char pad22ce[2];
    int f22d0;

    void FUN_4931e0();
    void FUN_4931a0();
    void FUN_4935a0();
    void FUN_493640();
    bool FUN_4936b0();
    int FUN_493920();
};

// NONMATCHING: screen setup, first pass
bool Scr_4936b0::FUN_4936b0()
{
    f22cd = 0;
    win.FUN_48d0c0(FUN_465eb0_s(0x3a3), g_6255d5, 0, g_65e71c, g_65e720, g_65e724, g_65e728, 8, 0);
    Style_4936b0 st;
    memset(st.text, 0, sizeof(st.text));
    st.f400 = 9;
    st.f404 = 0xd;
    st.f420 = 0xff3f474a;
    st.f42c = -122.0f;
    st.f430 = -8.0f;
    list.FUN_48d970(g_65e6c4, 1, 2, 1, 0, 0x60, &st, 1);
    f4f = 0;
    list.FUN_48e260(0, win.FUN_48cae0() - 240.0f + 17.0f);
    list.FUN_48e280(-122.0f, -8.0f);
    list.FUN_48e250(17.0f);
    f49c = 0xc;
    list.FUN_48e2a0(9);
    for (int i = 0; i < 10; i++)
    {
        const char *s = 0;
        switch (i)
        {
        case 0:
            s = FUN_465eb0_s(0xe3);
            break;
        case 1:
            s = FUN_465eb0_s(0xe7);
            break;
        case 2:
            s = FUN_465eb0_s(0x103);
            break;
        case 3:
            s = FUN_465eb0_s(0x111);
            break;
        case 4:
            s = FUN_465eb0_s(0x119);
            break;
        case 5:
            s = FUN_465eb0_s(0x120);
            break;
        case 6:
            s = FUN_465eb0_s(0x18d);
            break;
        case 7:
            s = FUN_465eb0_s(0x186);
            break;
        case 8:
            s = FUN_465eb0_s(0x192);
            break;
        case 9:
            s = FUN_465eb0_s(0x19a);
            break;
        }
        list.FUN_48db30(s);
    }
    list.FUN_48dd20(3);
    FUN_4931e0();
    win.FUN_48cac0((int)((list.FUN_48e200() + 1) * 17.0f));
    float y = win.FUN_48cae0() - 240.0f + 187.0f;
    t54c.v1();
    t54c.FUN_48f2d0(&st);
    FUN_48ee80_s(&t54c, FUN_465eb0_s(0x1a3));
    t54c.FUN_48e530(200.0f, y);
    FUN_4c50e0_s(5);
    FUN_4035f0_4936b0()->FUN_440f70(1, 0x1e, 7);
    f1018 = 1;
    return true;
}
KEEP_METHOD(bool, Scr_4936b0, FUN_4936b0, ())

// NONMATCHING: screen update, first pass
int Scr_4936b0::FUN_493920()
{
    if (f22cd)
    {
        if (f22d0 != 4)
            return f22d0;
        g_7d68d8 = 0x16;
        FUN_454140_s(FUN_4035f0_4936b0()->FUN_564c90(), 0);
        return 0;
    }
    win.v2();
    if (items[4].FUN_4461d0() == 0x11a)
        list.FUN_48dd20(5);
    else
        list.FUN_48dd50(5);
    if (items[6].FUN_4461d0() == 0x18f || items[6].FUN_4461d0() == 0x18e)
        list.FUN_48dd20(7);
    else
        list.FUN_48dd50(7);
    win.FUN_48cac0((int)((list.FUN_48e200() + 1) * 17.0f));
    switch (v5(1))
    {
    case 0:
        if (f22cc)
        {
            Item_4936b0 *it = items;
            for (int *p = g_8360d8; p < g_836100; p++, it++)
                *p = it->FUN_4461c0();
            g_659930_s.FUN_48f950();
            f22d0 = 4;
            FUN_4931a0();
            return 0;
        }
        f4f = 1;
        f22cc = 1;
        f22d0 = 0;
        return 0;
    case 1:
        f22d0 = 2;
        FUN_4931a0();
        return 0;
    case 2:
        if (list.index > 0 && !f22cc)
        {
            f4f = 0;
            list.FUN_48dc10(1);
            f22cc = 0;
            return 0;
        }
        if (!f22cc)
        {
            f4f = 1;
            f22cc = 1;
            return 0;
        }
        f4f = 0;
        list.FUN_4f1ce0(list.count - 1);
        f22cc = 0;
        return 0;
    case 3:
        if (list.index == list.count - 1 && !f22cc)
        {
            f4f = 1;
            f22cc = 1;
            return 0;
        }
        if (f22cc)
        {
            f4f = 0;
            list.FUN_4f1ce0(0);
            f22cc = 0;
            return 0;
        }
        list.FUN_48dc60(1);
        f4f = 0;
        return 0;
    case 4:
        if (f22cc)
            return 0;
        items[list.index].FUN_446190();
        break;
    case 5:
        if (f22cc)
            return 0;
        items[list.index].FUN_446150();
        break;
    default:
        return 0;
    }
    int k = list.index;
    f1018 = 1;
    if (k == 4)
        FUN_4935a0();
    else if (k == 6)
        FUN_493640();
    return 0;
}
KEEP_METHOD(int, Scr_4936b0, FUN_493920, ())

struct Rec_476710
{
    int f0;
    int time;
    char pad8[0x14 - 8];
    int score;
    const char *name;
};

bool FUN_495b00_s();
unsigned char FUN_456d60_s();
unsigned char FUN_45a0b0_s(int);
void FUN_42ccb0_s(int);
void FUN_42ca60_s(int);
void FUN_42cc60_s(float, float);
void FUN_42cca0_s(int);
void FUN_42cc00_s(int, int);
void FUN_42cdd0_s(const char *fmt, ...);
const char *FUN_457a20_s(int);
unsigned int FUN_456d90_s(int);
int FUN_456da0_s(int);
int FUN_42c370_s(const char *);
void FUN_4b9200_s(const char *text, int x, int y, int w);
Rec_476710 *FUN_476710_s(int id);
int FUN_495b20_s();
int sprintf(char *, const char *, ...);

// NONMATCHING: time column of the results table, first pass
void FUN_497560(int id, int color, int tx, int ty, int x, int y)
{
    char a[16];
    char b[16];
    char c[16];
    if (FUN_495b00_s())
    {
        int i;
        for (i = 0; i < FUN_456d60_s(); i++)
        {
            if (FUN_45a0b0_s(i) == id)
                break;
        }
        if (i == FUN_456d60_s())
            return;
        FUN_42ccb0_s(0);
        FUN_42ca60_s(9);
        FUN_42cc60_s(1.0f, 1.0f);
        FUN_42cca0_s(color);
        FUN_42cc00_s(tx, ty);
        FUN_42cdd0_s(FUN_457a20_s(i));
        unsigned int t = FUN_456d90_s(i);
        FUN_42ca60_s(3);
        if (!t)
            return;
        if (FUN_456da0_s(i))
        {
            unsigned short sec = (unsigned short)(t / 60);
            int frames = t % 60;
            unsigned short min = sec / 60;
            sprintf(a, "%2d", min);
            FUN_4b9200_s(a, x - 0x80, y, 0x10);
            FUN_4b9200_s("'", x - 0x63, y, 6);
            sprintf(b, "%02d", (unsigned short)(sec - min * 60));
            FUN_4b9200_s(b, x - 0x5a, y, 0x10);
            FUN_4b9200_s("\"", x - 0x3a, y, 0xa);
            sprintf(c, "%03d", (unsigned short)(frames * 1000 / 60));
            FUN_4b9200_s(c, x - 0x30, y, 0x10);
            return;
        }
        FUN_42cc00_s(x - FUN_42c370_s(FUN_465eb0_s(0x438)), y);
        FUN_42cdd0_s(FUN_465eb0_s(0x438));
        return;
    }
    Rec_476710 *r = FUN_476710_s(id);
    if (!r)
        return;
    const char *name = r->name;
    int sec = r->time / 60;
    int frames = r->time % 60;
    unsigned short ms = (unsigned short)(frames * 1000 / 60);
    unsigned short min = (unsigned short)sec / 60;
    sec -= min * 60;
    int score = r->score;
    FUN_42ccb0_s(0);
    FUN_42cc60_s(1.0f, 1.0f);
    FUN_42cca0_s(color);
    FUN_42cc00_s(tx, ty);
    FUN_42ca60_s(9);
    FUN_42cdd0_s(name ? name : "PLAYER");
    FUN_42ca60_s(3);
    int mode = FUN_495b20_s();
    if (mode)
    {
        if (mode > 1 && mode <= 3)
        {
            sprintf(a, "%08d", score);
            FUN_42ca60_s(3);
            FUN_4b9200_s(a, x - 0x80, y, 0x10);
        }
        return;
    }
    sprintf(a, "%2d", min);
    FUN_4b9200_s(a, x - 0x80, y, 0x10);
    FUN_4b9200_s("'", x - 0x63, y, 6);
    sprintf(b, "%02d", (unsigned short)sec);
    FUN_4b9200_s(b, x - 0x5a, y, 0x10);
    FUN_4b9200_s("\"", x - 0x3a, y, 0xa);
    sprintf(c, "%03d", ms);
    FUN_4b9200_s(c, x - 0x30, y, 0x10);
}

struct Car_4979e0
{
    char pad0[0x102c];
    float progress;
};

extern int g_8366e8;
extern int g_780258;
extern int g_67ef68;
extern int g_67ef64;
extern int g_67ef60;
extern int g_836658[];
extern int g_5c2144[];
extern int g_67ee58[];
extern Car_4979e0 *g_799d18_c4979e0;
int FUN_4ef710_s();
int FUN_4506a0_s(int);
void FUN_429530_s(int id, float x, float y, int font, int prio);
void FUN_47ee70_s(int *out);
void FUN_42d280_s(int id, int x, int y, int flags, float scale, int color);
void FUN_42d200_s(int id, int x, int y, float w, int a, int b, int color);
void FUN_424940_s(int);
int FUN_428320_s(int id, int pool, int f10);
int FUN_4b0100_s(int);
void FUN_497330_s(int x, int y, int color, int time);
int FUN_450560_s(int);
int *FUN_44c8d0_s(int);
void FUN_4393a6_s(char *out, float x, float y, int z);
void FUN_4287b0_s(int h, char *v);
void FUN_4285a0_s(int h);
int FUN_43fa00_s();

// NONMATCHING: scrolling results list, first pass
bool FUN_4979e0()
{
    char pct[0x20];
    char buf[0x40];
    int flags[0x10];
    float dx = 0.0f;
    if (g_780258 == 1)
        dx = -20.0f;
    Car_4979e0 *car = g_799d18_c4979e0;
    int last = g_8366e8 / g_67ef68;
    int n = 0;
    while (n < FUN_4ef710_s() && FUN_4506a0_s(n))
        n++;
    if (last > n)
        last = n;
    int first = last - g_67ef64 + 1;
    if (first < 0)
        first = 0;
    float frac = (float)(g_8366e8 % g_67ef68) * (100.0f / (float)g_67ef68);
    int end = (n + 1) * g_67ef68;
    int y = 0;
    for (int i = first; i < g_67ef64 + first; i++, y += 0x26)
    {
        float fy = (float)y + dx;
        FUN_429530_s(0x2c0013, 0.0f, fy, 0, 0);
        FUN_429530_s(g_5c2144[i], 0.0f, fy, 0, 0);
    }
    if (first <= last)
    {
        int row = 0;
        for (int i = first; i <= last; i++, row += 0x26)
        {
            int fresh = 0;
            if (g_780258 == 0)
            {
                FUN_47ee70_s(flags);
                if (!flags[i])
                    fresh = 1;
            }
            int span = FUN_4506a0_s(i) ? g_67ef68 : (int)(g_67ef68 * car->progress);
            int at = g_67ef68 * i;
            if (at <= g_8366e8 && g_8366e8 < at + span)
            {
                float fy = (float)row + dx;
                int iy = (int)(fy + 195.0f);
                FUN_42d280_s(0x30002, 0x158, iy, 0, 0.0f, -1);
                FUN_42d200_s(0x30003, 0x15a, (int)(fy + 199.0f), frac, 0, 0, -1);
                int p = (int)frac;
                FUN_42ccb0_s(0);
                FUN_42ca60_s(3);
                FUN_42cc60_s(1.0f, 1.0f);
                if (p != 100)
                {
                    sprintf(pct, "%02d%%", p);
                    FUN_4b9200_s(pct, 0x1d6, iy, 0x14);
                }
                else
                {
                    sprintf(pct, "100%%");
                    FUN_4b9200_s(pct, 0x1d6, iy, 0x14);
                }
                if (g_67ef60 == -1)
                {
                    g_67ef60 = i;
                    FUN_424940_s(0x8ad);
                }
            }
            else if (at + span <= g_8366e8)
            {
                if (g_67ef60 == i)
                {
                    g_67ef60 = -1;
                    FUN_424940_s(0x80ad);
                }
                if (g_836658[i] < 0 && fresh && FUN_4506a0_s(i))
                {
                    g_836658[i] = FUN_428320_s(0x2c00bd, 0, 1);
                    FUN_424940_s(0xaf);
                }
                if (FUN_4506a0_s(i))
                {
                    if (g_780258 == 9)
                        FUN_429530_s(0x2c00fc, 68.0f, (float)row - 35.0f, 9, FUN_4b0100_s(i));
                    else
                        FUN_497330_s(0x152, (int)((float)row + dx + 195.0f), fresh ? 0xff00ff00 : -1, i);
                }
                else
                {
                    float fy = (float)row + dx;
                    int iy = (int)(fy + 195.0f);
                    FUN_42d280_s(0x30002, 0x158, iy, 0, 0.0f, -1);
                    FUN_42d200_s(0x30003, 0x15a, (int)(fy + 199.0f), car->progress * 100.0f, 0, 0, -1);
                    int p = (int)(car->progress * 100.0f);
                    FUN_42ccb0_s(0);
                    FUN_42ca60_s(3);
                    FUN_42cc60_s(1.0f, 1.0f);
                    if (p != 100)
                        sprintf(pct, "%02d%%", p);
                    else
                        sprintf(pct, "100%%");
                    FUN_4b9200_s(pct, 0x1d6, iy, 0x14);
                }
            }
            int *e = FUN_44c8d0_s(FUN_450560_s(i));
            if (e)
            {
                FUN_429530_s(g_67ee58[*e], 267.0f, (float)row + dx + 206.0f, 0, 0);
                if (g_836658[i] >= 0)
                {
                    FUN_4393a6_s(buf, 492.0f, (float)row + 150.0f, 0);
                    FUN_4287b0_s(g_836658[i], buf);
                }
            }
        }
    }
    for (int k = 0; k < 0xf; k++)
    {
        if (g_836658[k] >= 0 && (k < first || k > last))
        {
            FUN_4285a0_s(g_836658[k]);
            g_836658[k] = -1;
        }
    }
    g_8366e8 += FUN_43fa00_s();
    return g_8366e8 > end;
}
KEEP_FUNCTION(FUN_4979e0)

struct Car_499020
{
    char pad0[0x68];
    int key;
};

struct Spot_5c21a0
{
    int x;
    int y;
};

extern int g_836650;
extern unsigned short g_836698;
extern unsigned short g_836630;
extern unsigned short g_836714;
extern char g_67ef6d;
extern char g_836712;
extern unsigned short g_8366a8;
extern unsigned short g_8366ec;
extern unsigned short g_836634;
extern unsigned short g_8366e4;
extern int *g_83669c_r;
extern unsigned short g_5c1e30[];
extern unsigned short g_5c1e20[];
extern int g_5c2180[];
extern int g_5c1e40[];
extern unsigned short g_67ee2c[];
extern int g_5e0d94[];
extern Spot_5c21a0 g_5c21a0[];
extern const char g_5c21e0[];
extern Car_499020 *g_799d18_c499020;
void FUN_4393a6_t(char *out, int a, int b, int c);
bool FUN_4957f0_s();
void FUN_4b8e20_s();
void FUN_449ac0_s(unsigned short *, unsigned short *, unsigned short *, unsigned short *, int);
int FUN_49a190_s();
void FUN_43f900_s(int);
bool FUN_465f70_s(int);
int FUN_428460_s(int, int, int, int, int);
int FUN_428880_s(int);
void FUN_497430_s(int, int, int);
int FUN_44c940_s(int);
unsigned short FUN_45bf30_s(int);
int FUN_45b830_s();
int FUN_45b840_s();
void FUN_46c420_s();
int FUN_46c440_s(int, int);
void FUN_45bd30_s(int);
int FUN_496510_s();
int FUN_496440_s();
int FUN_451180_s(int);
bool FUN_48b350_s();

// NONMATCHING: the EXE keeps 0 in ebx for all the zero pushes and stores; 3052 uses immediates (0.80)
void FUN_499020()
{
    unsigned short v = (unsigned short)g_780258;
    if (g_836650 < 0)
    {
        char pos[0x10];
        if (v == 6)
        {
            switch (FUN_495b20_s())
            {
            case 1:
                g_836650 = FUN_428320_s(0x2b0054, 0, 1);
                FUN_424940_s(0x1f0);
                break;
            case 6:
                g_836650 = FUN_428320_s(0x2b004e, 0, 1);
                FUN_424940_s(0x216);
                break;
            default:
                g_836650 = FUN_428320_s(0x2c0012, 0, 1);
                FUN_424940_s(0x1e3);
                break;
            }
        }
        else
        {
            g_836650 = FUN_428320_s(0x2c0012, 0, 1);
            if (g_780258 == 4)
                FUN_424940_s(0x1e3);
            else
                FUN_424940_s(0x155);
        }
        FUN_4393a6_t(pos, 0, 0, 0);
        FUN_4287b0_s(g_836650, pos);
        if (FUN_4957f0_s())
            FUN_4b8e20_s();
        else
        {
            switch (v)
            {
            case 0:
            case 1:
            case 2:
            case 7:
            case 8:
            case 9:
                FUN_4b8e20_s();
                break;
            }
        }
        FUN_449ac0_s(&g_8366a8, &g_8366ec, &g_836634, &g_8366e4, FUN_451180_s(0));
        g_836698 = 0;
        g_67ef6d = 1;
    }
    if (FUN_49a190_s())
    {
        if (v != 2 && v != 5)
            FUN_43f900_s(0xf0);
        else
            FUN_43f900_s(0x258);
        return;
    }
    if (v != 0xffff)
    switch (v)
    {
    case 0:
    case 1:
    case 7:
    case 8:
    case 9:
        if (v == 7 && FUN_48b350_s())
        {
            switch (g_836698)
            {
            case 0:
                if (FUN_465f70_s(2))
                {
                    unsigned short h = (unsigned short)FUN_428460_s(0x2b0061, 0, 1, 0, 0x46);
                    g_836698++;
                    g_836714 = h;
                }
                else
                {
                    FUN_43f900_s(0);
                    return;
                }
            case 1:
                if (FUN_428880_s(g_836714) == 1)
                {
                    FUN_43f900_s(0xb4);
                    return;
                }
                g_836698++;
                return;
            case 2:
                if (FUN_49a190_s())
                {
                    FUN_43f900_s(0xb4);
                    return;
                }
                if (g_67ef6d)
                {
                    g_67ef6d = 0;
                    FUN_424940_s(0xb0);
                }
                FUN_497430_s(0xcd, 0xf5, -1);
                return;
            case 3:
                FUN_4285a0_s(g_836714);
                g_836698++;
                return;
            }
            return;
        }
        if (g_836698)
            break;
        if (FUN_4979e0() && g_836630 > 0x12b)
        {
            FUN_4285a0_s(g_836650);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        }
        FUN_43f900_s(0xb4);
        break;
    case 2:
        switch (g_836698)
        {
        case 0:
            if (g_836630 < 0x12b)
                break;
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        case 1:
        {
            int k = FUN_44c940_s(g_799d18_c499020->key);
            FUN_4285a0_s(g_836650);
            g_836650 = FUN_428320_s(g_83669c_r[FUN_45bf30_s(k - 1)], 8, 1);
            FUN_424940_s(0xa8);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        }
        case 2:
            if (g_836630 < 0x158)
                break;
            FUN_424940_s(g_5c1e30[FUN_45bf30_s(FUN_44c940_s(g_799d18_c499020->key) - 1)]);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        case 3:
        {
            char buf[0x40];
            int k = FUN_44c940_s(g_799d18_c499020->key);
            sprintf(buf, g_5c21e0, FUN_45b830_s() / FUN_45b840_s());
            FUN_42ca60_s(3);
            FUN_42cc60_s(1.0f, 1.0f);
            FUN_42ccb0_s(9);
            unsigned short i = FUN_45bf30_s(k - 1);
            FUN_4b9200_s(buf, g_5c21a0[i].x, g_5c21a0[i].y, 0x14);
            g_836630 += FUN_43fa00_s();
            return;
        }
        }
        break;
    case 5:
        switch (g_836698)
        {
        case 1:
            if (g_836630 < 0xb4)
                break;
            FUN_45bd30_s(g_5e0d94[FUN_46c440_s(0x3c, 0xf)]);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        case 0:
            if (g_836630 < 0x77)
                break;
            FUN_4285a0_s(g_836650);
            FUN_46c420_s();
            FUN_424940_s(0xa8);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        }
        break;
    case 6:
        switch (g_836698)
        {
        case 1:
        {
            if (g_836630 < 0xb4)
                break;
            int s = 0;
            if (FUN_495b20_s() == 1)
                s = FUN_496510_s() + 1;
            FUN_424940_s(g_5c1e20[s]);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        }
        case 0:
        {
            if (g_836630 < 0x77)
                break;
            FUN_4285a0_s(g_836650);
            int s = 0;
            if (FUN_495b20_s() == 1)
                s = FUN_496510_s() + 1;
            g_836650 = FUN_428320_s(g_5c2180[s], 8, 5);
            FUN_424940_s(0xa8);
            g_836698++;
            g_836630 += FUN_43fa00_s();
            return;
        }
        }
        break;
    case 4:
        switch (g_836698)
        {
        case 0:
            g_836698++;
            g_836712 = 1;
        case 1:
        {
            int n = FUN_496440_s();
            if (n > 6)
                n = 6;
            FUN_429530_s(0x2c00fb, 0.0f, 0.0f, 0, n - 1);
            for (int i = 0; i < n; i++)
                FUN_497560(i, 0x80, g_5c1e40[i], -1, 0x22b, g_5c1e40[i] - 9);
            int r = FUN_496510_s();
            if (g_836630 > 0x3c && r && g_836712 == 1)
            {
                g_836712 = 0;
                FUN_424940_s(g_67ee2c[r]);
            }
            if (g_836630 >= 0x294)
            {
                g_836698++;
                FUN_4285a0_s(g_836650);
            }
            break;
        }
        default:
            g_836630 += FUN_43fa00_s();
            return;
        }
        break;
    }
    g_836630 += FUN_43fa00_s();
}
KEEP_FUNCTION(FUN_499020)

struct Gfx_49dd40
{
    int FUN_55a930();
};

struct Pad_49dd40
{
    void FUN_4edce0(int);
};

extern int g_8367a8;
extern int g_78024c;
bool FUN_43f860_s();
unsigned char FUN_48b140_s();
extern int g_8369c0;
extern int g_836ce4;
extern short g_83dad0;
extern short g_8367bc;
extern Gfx_49dd40 g_7f9460_s;
extern Pad_49dd40 g_659930_p;
char FUN_44da00_s(int, int);
void FUN_42deb0_s(int, int);
void FUN_429920_s(int, int);
int FUN_42df90_s();
int FUN_4299a0_s();
void FUN_440110_s(int, int);
void FUN_499cc0_s();
void FUN_46c2c0_s(int);
void FUN_448ad0_s(int, int);
void FUN_427db0_s();
int FUN_448960_s(int);
int FUN_46c2f0_s();
int FUN_46c240_s();
int FUN_46c4d0_s();
int FUN_49ba80_s();
void FUN_4401d0_s(int);
int FUN_46c380_s(int *);
void FUN_4f03a0_s(int *, int);
void FUN_459210_s();
void FUN_4f5360_s();
char FUN_4f53b0_s();
char FUN_4f53a0_s();
int FUN_4557f0_s();
void FUN_4f5150_s();
void FUN_440380_s();
void FUN_440870_s();
void FUN_440880_s();
char FUN_4962a0_s();
void FUN_4f0d10_s(int);
char FUN_4962d0_s();
char FUN_4999a0_s(int);
char FUN_48b310_s();
char FUN_495490_s();
void FUN_4518a0_s();
void FUN_4871a0_s(int);
int FUN_44c2d0_s();
int FUN_45a920_s();
void FUN_4999f0_s();
void FUN_428600_s();
void FUN_42dfb0_s(int);
void FUN_4299c0_s(int);
int FUN_43fa90_s();
void FUN_43f8c0_s(int);
char FUN_43f9c0_s();
void FUN_44fce0_s(int);
int FUN_43f980_s();

// NONMATCHING: race loading state machine, first pass
void FUN_49dd40()
{
    int cars[0x22];
    int prev[4];
    switch (g_8367a8)
    {
    case 0:
        if (g_780258 == 1 || g_780258 == 2 || g_780258 == 0)
        {
            char ok = 1;
            if (g_78024c == 0)
                ok = FUN_44da00_s(0, 1);
            else if (g_78024c == 1)
                ok = FUN_44da00_s(1, 1);
            else if (g_78024c == 2)
                ok = FUN_44da00_s(5, 1);
            else if (g_78024c == 3)
                ok = FUN_44da00_s(6, 1);
            if (!ok)
                break;
        }
        g_8367a8 = 1;
    case 1:
        if (FUN_43f860_s())
        {
            if (g_8369c0)
            {
                FUN_42deb0_s(0x49, 2);
                FUN_429920_s(0x49, 2);
            }
        }
        else if (g_8369c0)
        {
            FUN_42deb0_s(0x49, 2);
            FUN_429920_s(0x49, 2);
        }
        else
        {
            FUN_42deb0_s(0x2f, 2);
            FUN_429920_s(0x2f, 2);
        }
        g_8367a8 = 2;
    case 2:
        if (!FUN_42df90_s() || !FUN_4299a0_s())
            break;
        g_836ce4 = 0;
        FUN_440110_s(0x185, 0xf);
        FUN_499cc0_s();
        g_83dad0 = 0;
        g_8367a8 = 3;
        goto done;
    case 3:
        if ((FUN_456d60_s() > 1 || g_780258 == 4) && g_83dad0++ == 0x78)
            break;
        g_8367a8 = 4;
        if (g_7f9460_s.FUN_55a930())
        {
            FUN_46c2c0_s(0);
            FUN_448ad0_s(0x1ee, 7);
        }
        break;
    case 4:
        FUN_427db0_s();
        g_8367a8 = 5;
    case 5:
        if (g_7f9460_s.FUN_55a930() && !FUN_448960_s(0x1ee))
            break;
        if (g_7f9460_s.FUN_55a930() && !FUN_46c2f0_s())
            break;
        if (g_7f9460_s.FUN_55a930() && !FUN_46c240_s())
            break;
        if (g_7f9460_s.FUN_55a930() && !FUN_46c4d0_s())
            break;
        if (!FUN_49ba80_s())
            break;
        FUN_4401d0_s(0x17f);
        if (g_780258 == 5)
        {
            if (FUN_46c380_s(prev))
                break;
            FUN_4f03a0_s(prev, 0);
        }
        if (g_8369c0)
        {
            FUN_459210_s();
            FUN_4f5360_s();
        }
        g_8367a8 = 0x3b;
        goto done;
    case 0x3b:
        if (g_8369c0 && !FUN_4f53b0_s() && !FUN_4f53a0_s())
            break;
        if (!FUN_4557f0_s())
            break;
        if (g_8369c0)
            FUN_4f5150_s();
        g_8367a8 = 0x3c;
    case 0x3c:
    {
        FUN_440380_s();
        if (g_780258 == 0)
            FUN_440870_s();
        else if (g_780258 == 7 || FUN_4962a0_s())
            FUN_440880_s();
        FUN_4f0d10_s(0);
        FUN_4f0d10_s(1);
        FUN_440110_s(0x167, 0x32);
        FUN_440110_s(0x181, 0xd);
        FUN_440110_s(0x186, 0x43);
        FUN_440110_s(0x187, 0x14);
        FUN_440110_s(0x18d, 0x1b);
        FUN_440110_s(0x184, 0xe);
        FUN_440110_s(0x17f, 0x17);
        FUN_440110_s(0x183, 0x34);
        FUN_440110_s(0x16a, 0x37);
        if (FUN_4962d0_s() || !(FUN_4999a0_s(g_780258) || FUN_4957f0_s() || FUN_48b310_s() || FUN_495490_s()))
            FUN_440110_s(0x16b, 0x39);
        if (g_780258 == 3 || g_780258 == 4)
            FUN_440110_s(0x18a, 0x3c);
        FUN_440110_s(0x16c, 0x3b);
        if (g_7f9460_s.FUN_55a930())
            FUN_440110_s(0x190, 0x1f);
        FUN_4518a0_s();
        unsigned char n = FUN_456d60_s();
        int set[0x22] = { 0, 10, 10, 10, 11, 12, 14, 11, 13, 14, 13, 12, 11, 11, 11, 12, 11, 11, 11, 11, 12, 14, 11, 13, 14, 13, 12, 11, 11, 11, 12, 11, 11, 11 };
        int pick;
        if (n >= 1 && n != 1)
        {
            if (n > 4)
                n = 4;
            pick = set[n];
        }
        else
        {
            pick = set[5 + FUN_48b140_s()];
            if (pick == 12 || pick == 13)
            {
                int k = FUN_44c2d0_s();
                if (k && k != 0xf)
                    pick = 11;
            }
        }
        FUN_4871a0_s(pick);
        g_8367a8 = 0x40;
        goto done;
    }
    case 0x40:
        if (!FUN_45a920_s())
            break;
        g_8367a8 = 0x41;
        FUN_4999f0_s();
        FUN_428600_s();
        FUN_42dfb0_s(0x15);
        FUN_42dfb0_s(0x2f);
        FUN_4299c0_s(0x2f);
        FUN_42dfb0_s(0x49);
        FUN_4299c0_s(0x49);
    default:
        if (FUN_43fa90_s())
        {
            FUN_43f8c0_s(0x10);
            if (g_780258 == 3 || g_780258 == 4)
                g_659930_p.FUN_4edce0(1);
            g_8367bc = 0xb4;
        }
        if (!FUN_43f9c0_s())
            g_8367bc--;
        break;
    }
    if (g_8367a8 == 0x41)
        FUN_44fce0_s(0);
done:
    if (FUN_43f980_s())
        FUN_43f8c0_s(0x1d);
}
KEEP_FUNCTION(FUN_49dd40)

struct Spring_497220
{
    float pos;
    float scale;
    float vel;
    int phase;
};

struct Ghost_7f2564
{
    int total;
    char pad4[0x20];
    char laps;
    char pad25[0x1f];
};

extern int g_836694;
extern char g_67ef6c;
extern char g_67ee3a;
extern unsigned short g_836710;
extern Spring_497220 g_8366c4;
extern Spring_497220 g_8366d4;
extern int g_83664c;
extern int g_5c2184[];
extern int g_5c2208[];
extern int g_5c21e8[];
extern Ghost_7f2564 g_7f2564[5];
extern int g_799d18_c498670;
int FUN_495830_s();
int FUN_45bf30_c498670(int);
void FUN_4393a6_c498670(char *out, int x, float y, int z);
int FUN_43f910_s();
void FUN_4b8e30_s(int);
int FUN_4bea50_s();
void FUN_4294c0_s(int id, float *w, float *h);
void FUN_46c220_s();
void FUN_4b9c80_s(int);
int FUN_456d70_s();
void FUN_4973c0(int x, int y, int color);
void FUN_497220(Spring_497220 *s, float t, float a0, float a1, float a2, float a3, float a4, float k, float rest);
void FUN_4974e0(int x, int y, int color, int value);

// NONMATCHING: 3052 keeps 1 in ebx instead of 0, and FUN_497560/FUN_497220 get stack arguments where the EXE passes registers (0.84)
void FUN_498670()
{
    unsigned short v = (unsigned short)g_780258;
    if (g_836694 < 0 && g_67ee3a)
    {
        char pos[0x10];
        if (v == 6)
        {
            int m = FUN_495b20_s();
            if (m == 6)
            {
                g_836694 = FUN_428320_s(FUN_495830_s(), 0, 1);
                goto placed;
            }
            if (m == 1 && !FUN_496510_s())
            {
                g_836694 = FUN_428320_s(FUN_495830_s(), 0, 1);
                FUN_424940_s(0x1f0);
                goto placed;
            }
        }
        else if (v == 5 && !FUN_4957f0_s())
            goto placed;
        g_836694 = FUN_428460_s(0x2c000f, 2, 1, 0, 0x5a);
        FUN_4393a6_c498670(pos, 0, -130.0f, 0);
        FUN_4287b0_s(g_836694, pos);
    placed:
        switch (v)
        {
        case 0:
        case 2:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            FUN_4b8e20_s();
            break;
        }
        FUN_449ac0_s(&g_8366a8, &g_8366ec, &g_836634, &g_8366e4, FUN_451180_s(0));
        FUN_451180_s(0);
        g_836698 = 0;
        g_67ef6c = 1;
        FUN_424940_s(0xa0);
        g_67ee3a = 0;
    }
    switch (v)
    {
    case 0:
    case 1:
    case 7:
    case 8:
    case 9:
        if (v == 7 && FUN_48b350_s())
        {
            switch (g_836698)
            {
            case 0:
                if (FUN_465f70_s(2))
                {
                    unsigned short h = (unsigned short)FUN_428460_s(0x2b0061, 0, 1, 0, 0x46);
                    g_836698++;
                    g_836710 = h;
                }
                else
                {
                    FUN_43f900_s(0);
                    return;
                }
            case 1:
                if (FUN_428880_s(g_836710) == 1)
                {
                    FUN_43f900_s(0xb4);
                    return;
                }
                g_836698++;
                return;
            case 2:
                if (FUN_49a190_s())
                {
                    FUN_43f900_s(0xb4);
                    return;
                }
                if (g_67ef6c)
                {
                    g_67ef6c = 0;
                    FUN_424940_s(0xb0);
                }
                FUN_497430_s(0xcd, 0xf5, -1);
                if (FUN_43f910_s() >= 10)
                    return;
                g_836698++;
                return;
            case 3:
                FUN_4285a0_s(g_836710);
                g_836698++;
                return;
            }
            return;
        }
        if (g_836698)
            break;
        if (v == 1 || v == 9)
        {
            if (FUN_43f910_s() > 0x3fc)
                return;
            FUN_4b8e30_s(0);
        }
        if ((v == 0 || v == 7 || v == 8) && FUN_4bea50_s())
            return;
        if (FUN_49a190_s() || !FUN_4979e0())
        {
            FUN_43f900_s(0xb4);
            return;
        }
        if (g_67ef6c)
        {
            g_67ef6c = 0;
            FUN_424940_s(0xb0);
        }
        if (v == 1 || v == 9)
        {
            int car = g_799d18_c498670;
            float dx = 0.0f;
            if (v == 1)
                dx = -20.0f;
            FUN_429530_s(0x2c00b4, 0.0f, dx, 0, 0);
            FUN_4973c0(0x152, (int)(dx + 385.0f), -1);
            FUN_497220(&g_8366c4, 408.0f, 0.7f, 358.0f, 1.02f, 0.7f, 1.0f, 0.7f, 358.0f);
            FUN_4974e0((int)g_8366c4.pos, (int)(dx + 428.0f), 0xffffff00, car);
        }
        if (v == 0 || v == 7 || v == 8)
        {
            FUN_429530_s(0x2c00b5, 0.0f, 0.0f, 0, 0);
            FUN_497220(&g_8366d4, 388.0f, 0.7f, 338.0f, 1.02f, 0.7f, 1.0f, 0.7f, 338.0f);
            FUN_4973c0((int)g_8366d4.pos, 0x181, 0xffffff00);
        }
        break;
    case 2:
        switch (g_836698)
        {
        case 0:
        {
            FUN_429530_s(0x2c006c, 0.0f, 0.0f, 9, 0);
            int end = 0x1e;
            for (int k = 0; k < 5; k++, end += 0x1e)
            {
                Ghost_7f2564 *g = &g_7f2564[k];
                int t = g_836630;
                int top = g_5c2208[k];
                if (t >= end - 0x1e && t <= end)
                {
                    float h = 0.0f;
                    float w = 0.0f;
                    FUN_4294c0_s(g_5c21e8[(int)((unsigned)t >> 1) % 8], &w, &h);
                    FUN_429530_s(g_5c21e8[(int)((unsigned)g_836630 >> 1) % 8], w + 80.0f, (float)top - 240.0f + h, 9, 0);
                }
                else if (t >= end)
                {
                    int i = 0;
                    if (g->laps)
                        i = g->total / g->laps;
                    float h = 0.0f;
                    float w = 0.0f;
                    FUN_4294c0_s(g_5c21e8[i], &w, &h);
                    FUN_429530_s(g_5c21e8[i], w + 80.0f, (float)top - 240.0f + h, 9, 0);
                }
            }
            if (g_836630 >= 300)
                g_836698++;
            break;
        }
        case 1:
            FUN_4285a0_s(g_836694);
            for (int k = 0; k < 5; k++)
                FUN_4285a0_s(g_836658[k]);
            {
                int id = g_83669c_r[FUN_45bf30_c498670(4)];
                g_83664c = FUN_428320_s(id, 8, 5);
            }
            FUN_424940_s(0xa8);
            g_836698++;
            break;
        case 2:
            if (g_836630 < 0x158)
                break;
            g_836698++;
            FUN_424940_s(g_5c1e30[FUN_45bf30_c498670(4)]);
            g_836630 += FUN_43fa00_s();
            return;
        case 3:
        {
            char buf[0x40];
            int a = FUN_45b830_s();
            sprintf(buf, g_5c21e0, a / FUN_45b840_s());
            FUN_42ca60_s(3);
            FUN_42cc60_s(1.0f, 1.0f);
            FUN_42ccb0_s(9);
            int i = FUN_45bf30_c498670(4);
            FUN_4b9200_s(buf, g_5c21a0[i].x, g_5c21a0[i].y, 0x14);
            g_836630 += FUN_43fa00_s();
            return;
        }
        }
        break;
    case 5:
        FUN_46c220_s();
        break;
    case 4:
        FUN_4b9c80_s(0);
        switch (g_836698)
        {
        case 0:
            if (FUN_456d70_s() == 1)
                g_836698++;
            g_836630 = 0;
        case 1:
        {
            int n = FUN_496440_s();
            if (n > 6)
                n = 6;
            FUN_429530_s(0x2c00fb, 0.0f, 0.0f, 0, n - 1);
            for (int i = 0; i < n; i++)
                FUN_497560(i, 0x80, g_5c1e40[i], -1, 0x22b, g_5c1e40[i] - 9);
            int r = FUN_496510_s();
            if (r && g_67ef6c == 1)
            {
                g_67ef6c = 0;
                FUN_424940_s(g_67ee2c[r]);
            }
            break;
        }
        }
        break;
    case 6:
        switch (g_836698)
        {
        case 0:
        {
            int m = FUN_495b20_s();
            int n = FUN_496440_s();
            if (n > 6)
                n = 6;
            if (m != 6 && m != 1)
            {
                FUN_429530_s(0x2c00fb, 0.0f, 0.0f, 0, n - 1);
                for (int i = 0; i < n; i++)
                    FUN_497560(i, 0x80, g_5c1e40[i], -1, 0x22b, g_5c1e40[i] - 9);
            }
            if (g_67ef6c == 1 && m != 3 && m != 2 && m != 6)
            {
                g_67ef6c = 0;
                int r = FUN_496510_s();
                int c = FUN_496440_s();
                if (c <= 6 && !r)
                    r = 7 - c;
                FUN_424940_s(g_67ee2c[r]);
            }
            if (g_836630 >= 0xb4)
                g_836698++;
            break;
        }
        case 1:
            FUN_4285a0_s(g_836694);
            g_836694 = FUN_428320_s(g_5c2184[FUN_496510_s()], 8, 5);
            FUN_424940_s(0xa8);
            g_836698++;
            break;
        case 2:
            if (g_836630 < 0xf0)
                break;
            FUN_424940_s(g_5c1e20[FUN_496510_s() + 1]);
            g_836698++;
            break;
        case 3:
            if (g_836630 < 0x168)
                break;
            FUN_4285a0_s(g_836694);
            FUN_43f900_s(0x3c);
            g_836698++;
            break;
        }
        break;
    }
    g_836630 += FUN_43fa00_s();
}
KEEP_FUNCTION(FUN_498670)

void FUN_499cc0()
{
    int id;
    if (FUN_43f860_s())
        return;
    FUN_48b140_s();
    int m = g_78024c;
    switch (g_780258)
    {
    case 0:
    case 1:
    case 2:
    case 6:
    case 7:
    case 8:
    case 9:
        if (m == 0)
            id = 0x2f0002;
        else if (m == 1)
            id = 0x2f0003;
        else if (m == 2)
            id = 0x2f0000;
        else if (m == 3)
            id = 0x2f0001;
        FUN_428460_s(id, 2, 0, 0, 0x77);
        break;
    }
}
KEEP_FUNCTION(FUN_499cc0)
