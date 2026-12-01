// Game functions from 0x4b99e0 upwards (seventeenth batch).
#include "matching.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

struct Sprite_m3q_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Screen_4eaeb0
{
    char pad0[0x3c];
    Sprite_m3q_465860 s3c;
    Sprite_m3q_465860 sdc;
    Sprite_m3q_465860 s17c;
    Sprite_m3q_465860 s21c;
    Sprite_m3q_465860 a[4];
    Sprite_m3q_465860 b[4];
    Sprite_m3q_465860 c[4];
    Sprite_m3q_465860 d[15];
    Sprite_m3q_465860 e[15];
    Sprite_m3q_465860 s1cfc;
    Sprite_m3q_465860 s1d9c;
    Sprite_m3q_465860 s1e3c;
    Sprite_m3q_465860 s1edc;

    void FUN_4eaeb0();
};

void Screen_4eaeb0::FUN_4eaeb0()
{
    Sprite_m3q_465860 *p;
    int n;
    s3c.FUN_465250();
    sdc.FUN_465250();
    p = b;
    for (n = 4; n; n--)
    {
        (p - 4)->FUN_465250();
        p->FUN_465250();
        (p + 4)->FUN_465250();
        p++;
    }
    p = e;
    for (n = 15; n; n--)
    {
        (p - 15)->FUN_465250();
        p->FUN_465250();
        p++;
    }
    s17c.FUN_465250();
    s21c.FUN_465250();
    s1cfc.FUN_465250();
    s1d9c.FUN_465250();
    s1e3c.FUN_465250();
    s1edc.FUN_465250();
}
KEEP_METHOD(void, Screen_4eaeb0, FUN_4eaeb0, ())

struct Key_513590
{
    float t;
    float v[3];
};

struct Track_513590
{
    short f0;
    short count;
    int f4;
    int f8;
    Key_513590 *prev;
    Key_513590 *cur;
};

void FUN_513590(Track_513590 *tr, float t)
{
    Key_513590 *prev;
    Key_513590 *cur;
    int n = tr->count;
    if (!n)
    {
        tr->prev = 0;
        tr->cur = 0;
        return;
    }
    prev = tr->prev;
    cur = tr->cur;
    n--;
    while (n > 0)
    {
        if (cur->t >= t)
            break;
        prev = cur;
        cur++;
        n--;
    }
    if (n == 0 && t > cur->t)
        prev = cur;
    tr->prev = prev;
    tr->cur = cur;
}
KEEP_FUNCTION(FUN_513590)

struct Screen_4dd8d0
{
    char pad0[0x38];
    int state;
    char pad3c[0x10];
    Sprite_m3q_465860 s4c;
    Sprite_m3q_465860 sec;
    Sprite_m3q_465860 s18c;
    Sprite_m3q_465860 s22c;
    char pad2cc[0x4ac - 0x2cc];
    Sprite_m3q_465860 s4ac;
    Sprite_m3q_465860 s54c;

    void FUN_4dd8d0();
};

void Screen_4dd8d0::FUN_4dd8d0()
{
    s4c.FUN_465250();
    s18c.FUN_465250();
    sec.FUN_465250();
    s22c.FUN_465250();
    s4ac.FUN_465250();
    s54c.FUN_465250();
    s4ac.FUN_465860(0x440073, 0x33, 0, 5, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    s4ac.FUN_465970();
    s54c.FUN_465860(0x440081, 0x33, 0, 5, 1, -8.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    s54c.FUN_465970();
    state = 6;
}
KEEP_METHOD(void, Screen_4dd8d0, FUN_4dd8d0, ())

extern int g_8449c4;
extern int g_8449cc;
extern int g_84a214;
extern int g_84a220[5];
extern int g_84492c[5];
extern int g_8449bc;
extern int g_8449c0;
extern int g_844958;
extern int g_84a2ac;
int FUN_428460(int, int, int, int, int);
void FUN_4c2430();
void FUN_48b1d0(int);

// NONMATCHING: the EXE zeroes the two tables with separate zero registers after FUN_4c2430.
void FUN_4c2610()
{
    int i;
    g_8449c4 = FUN_428460(0x2e0028, 7, 1, 0, 0x3b);
    g_8449cc = FUN_428460(0x2e0027, 4, 1, 0, 0x3b);
    g_84a214 = 0xc;
    FUN_4c2430();
    for (i = 0; i < 5; i++)
    {
        g_84a220[i] = 0;
        g_84492c[i] = 0;
    }
    g_8449bc = -1;
    g_8449c0 = -1;
    g_844958 = 1;
    ((char *)g_84a220)[0] = 1;
    ((char *)g_84a220)[1] = 1;
    FUN_48b1d0(-1);
    g_84a2ac = 1;
}
KEEP_FUNCTION(FUN_4c2610)

struct Session_98a650
{
    void FUN_435d60();
};

struct Lobby_98ab70
{
    void FUN_4390b0(int, char *, char *, int);
};
extern Session_98a650 g_98a650;
extern Lobby_98ab70 g_98ab70;
extern char g_84b21c;
extern int g_63aa6c;
extern int g_7d68d8;
void FUN_4540a0(char *, char *);

struct Login_4dfc30
{
    char pad0[0x1b48];
    char name[0x10];
    char pass[0x10];

    int FUN_4dfc30();
};

int Login_4dfc30::FUN_4dfc30()
{
    if (g_84b21c)
    {
        if (g_63aa6c == 0)
            g_7d68d8 = 6;
        else if (g_63aa6c == 1)
            g_7d68d8 = 7;
        else if (g_63aa6c == 2)
            g_7d68d8 = 8;
        FUN_4540a0(name, pass);
        return 0;
    }
    if (strlen(name) >= 6 && strlen(pass) >= 4)
    {
        g_98a650.FUN_435d60();
        g_7d68d8 = 5;
        g_98ab70.FUN_4390b0(1, name, pass, 0);
    }
    return 0;
}
KEEP_METHOD(int, Login_4dfc30, FUN_4dfc30, ())

struct Buf_m3q_84b3c0
{
    int used;
    void *data;
    int state;
    int pad;
};
extern Buf_m3q_84b3c0 g_84b3c0[4];
extern Buf_m3q_84b3c0 g_84b400[60];
extern void *g_84b7e0[];
extern const char *g_69dc10[];
extern const char *g_69dc20[];
extern int g_64ef38[];
extern char g_5a4310[];
int FUN_4f12a0(const char *, Buf_m3q_84b3c0 *, int, int);
void *FUN_4f1a90(const char *, Buf_m3q_84b3c0 *);

bool FUN_4e8620()
{
    char name[0x50];
    unsigned int i;
    for (i = 0; i < 4; i++)
    {
        if (g_84b3c0[i].state < 3)
        {
            if (!FUN_4f12a0(g_69dc10[i], &g_84b3c0[i], 1, 1))
                return false;
            g_84b7e0[i] = FUN_4f1a90(g_69dc20[i], &g_84b3c0[i]);
        }
    }
    for (i = 0; i < 60; i++)
    {
        sprintf(name, g_5a4310, g_64ef38[i]);
        if (g_84b400[i].state < 3 && !FUN_4f12a0(name, &g_84b400[i], 1, 1))
            return false;
    }
    return true;
}
KEEP_FUNCTION(FUN_4e8620)

struct Hdr_520620
{
    short w0;
    short w2;
    int f4;
    int f8;
};

struct Snd_520620
{
    char pad0[8];
    int f8;
    char padc[4];
    short w10;
    char pad12[2];
    short w14;
    char pad16[2];
    char *base;
    char *data;
    char pad20[0x44 - 0x20];
};
int FUN_522db0(Snd_520620 *);
void FUN_440d10(int);
void FUN_440d50(int);
void FUN_440d30();
void FUN_440d70();
void FUN_522dd0(Snd_520620 *, char *, char *, char *);

int FUN_520620(Snd_520620 *s, int id, Hdr_520620 *h, char *base)
{
    int extra;
    memset(s, 0, sizeof(*s));
    s->w14 = h->w0;
    s->w10 = h->w2;
    s->base = h->f8 + base;
    s->f8 = id;
    extra = FUN_522db0(s);
    FUN_440d10(0);
    FUN_440d50(0);
    s->data = (char *)malloc((s->w10 * 0xd4 + extra) * 4);
    FUN_440d30();
    FUN_440d70();
    if (!s->data)
        return 0;
    memset(s->data, 0, s->w10 * 0x350);
    FUN_522dd0(s, s->data, base, s->data + s->w10 * 0x350);
    return 1;
}
KEEP_FUNCTION(FUN_520620)

struct List_m3q_4ed360
{
    void FUN_4ed360(int);
    void FUN_4ed390(int);
};
extern int g_95aec4;

struct Screen_4d7080
{
    char pad0[0x1c6c];
    List_m3q_4ed360 list;
    char pad1c6d[0x1d6c - 0x1c6d];
    int stage;

    void FUN_4d7080();
};

void Screen_4d7080::FUN_4d7080()
{
    if (stage == g_95aec4 - 1)
    {
        list.FUN_4ed360(1);
        list.FUN_4ed360(2);
        list.FUN_4ed360(3);
        list.FUN_4ed360(4);
        list.FUN_4ed360(5);
        list.FUN_4ed360(6);
        list.FUN_4ed390(7);
        list.FUN_4ed390(8);
        list.FUN_4ed360(0xd);
        return;
    }
    list.FUN_4ed390(1);
    list.FUN_4ed390(2);
    list.FUN_4ed390(3);
    list.FUN_4ed390(4);
    list.FUN_4ed390(5);
    list.FUN_4ed390(6);
    list.FUN_4ed360(7);
    list.FUN_4ed360(8);
    list.FUN_4ed390(0xd);
}
KEEP_METHOD(void, Screen_4d7080, FUN_4d7080, ())

struct Iface_4de860
{
    virtual void v0();
    virtual void v1();
    virtual int v2();
};

struct Net_m3q_7d68ac
{
    virtual void v0();
    virtual void v1(int);
    char b4;
    char active;
};
extern Net_m3q_7d68ac *g_7d68ac;
Net_m3q_7d68ac **g_7d68ac_addr_q = &g_7d68ac;
extern char g_830c00;

struct Game_m3q_4035f0
{
    void FUN_444b20(int, int, int);
    bool FUN_441260();
};
Game_m3q_4035f0 *FUN_4035f0();
void FUN_454220(int);
void FUN_4409c0();
void FUN_440a10(int, int);

struct Screen_4de860
{
    char pad0[0x34];
    int step;
    Iface_4de860 iface;
    char pad3c[0x12e8 - 0x3c];
    char b12e8;

    int FUN_4de860();
};

int Screen_4de860::FUN_4de860()
{
    int r = iface.v2();
    switch (step)
    {
    case 0:
        switch (r)
        {
        case 1:
            step = 1;
        }
        return 0;
    case 1:
        FUN_4035f0()->FUN_444b20(0, 1, 0);
        FUN_454220(1);
        g_7d68d8 = 0x14;
        if (g_7d68ac && g_7d68ac->active)
            g_7d68ac->v1(0);
        if (b12e8)
        {
            FUN_4409c0();
            FUN_440a10(8, 0x18);
            b12e8 = 0;
        }
        step++;
        return 0;
    case 2:
        if (g_830c00 || FUN_4035f0()->FUN_441260())
        {
            step++;
            return 0;
        }
        step++;
        return 2;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4de860, FUN_4de860, ())

struct Rec_7dbde4
{
    int f0;
    char pad4[0x30];
    int f34;
    int f38;
    int f3c;
    char pad40[8];
    int f48;
    int f4c;
    char pad50[4];
    int f54;
    char pad58[0x90 - 0x58];
};
extern Rec_7dbde4 g_7dbde4[];

struct Menu_4c6700
{
    char pad0[0x34];
    char dirty;
    char pad35[0x4ac - 0x35];
    int v0;
    int v1;
    int v2;
    int v3;
    int v4;
    int v5;
    int v6;
    char pad4c8[0x1d80 - 0x4c8];
    int car;

    void FUN_4c6700();
};

void Menu_4c6700::FUN_4c6700()
{
    char changed = 0;
    if (v0 != g_7dbde4[car].f38)
    {
        v0 = g_7dbde4[car].f38;
        changed = 1;
    }
    if (v1 != g_7dbde4[car].f3c)
    {
        v1 = g_7dbde4[car].f3c;
        changed = 1;
    }
    if (v2 != g_7dbde4[car].f48)
    {
        v2 = g_7dbde4[car].f48;
        changed = 1;
    }
    if (v3 != g_7dbde4[car].f4c)
    {
        v3 = g_7dbde4[car].f4c;
        changed = 1;
    }
    if (v4 != g_7dbde4[car].f54)
    {
        v4 = g_7dbde4[car].f54;
        changed = 1;
    }
    if (v5 != g_7dbde4[car].f0)
    {
        v5 = g_7dbde4[car].f0;
        changed = 1;
    }
    if (v6 != g_7dbde4[car].f34 + 2)
    {
        v6 = g_7dbde4[car].f34 + 2;
        changed = 1;
    }
    dirty = changed;
}
KEEP_METHOD(void, Menu_4c6700, FUN_4c6700, ())

struct Text_m3q_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cef0(int, int);
};

struct Obj_m3q_659930
{
    int FUN_56ee70();
};
extern Obj_m3q_659930 g_659930;
const char *FUN_465eb0(int);
extern char g_626468[];
extern float g_6a036c;
extern float g_6a0370;
extern float g_6a0374;
extern float g_6a0378;
void FUN_440930();

struct Screen_4eb5e0
{
    char pad0[0x960];
    Text_m3q_48d0c0 text;
    char pad964[0x1c05 - 0x964];
    char b1c05;

    void FUN_48d6d0();
    bool FUN_4eb5e0();
};

bool Screen_4eb5e0::FUN_4eb5e0()
{
    char buf[0x100];
    FUN_48d6d0();
    b1c05 = 1;
    sprintf(buf, g_626468, FUN_465eb0(0x279));
    text.v1();
    text.FUN_48d0c0(FUN_465eb0(0x26a), buf, 1, g_6a036c, g_6a0370, g_6a0374, g_6a0378, 0x11, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    if (g_659930.FUN_56ee70() == 1)
        FUN_440930();
    return true;
}
KEEP_METHOD(bool, Screen_4eb5e0, FUN_4eb5e0, ())

struct Panel_51c380
{
    char pad0[4];
    int shown;
    char pad8[0xe0c - 8];
    Sprite_m3q_465860 bar;
    char padeac[0xf4c - 0xeac];
    Sprite_m3q_465860 items[8];

    void FUN_51c380(int);
};

void Panel_51c380::FUN_51c380(int n)
{
    bar.FUN_465860(0x440023, 0, 10, 4, 3, 99.0f, (float)n * 36.0f - 100.0f, 1.0f, 1.0f, 1.0f, 0);
    bar.FUN_465970();
    items[2].FUN_465250();
    items[0].FUN_465250();
    items[1].FUN_465250();
    items[3].FUN_465250();
    items[4].FUN_465250();
    items[5].FUN_465250();
    items[6].FUN_465250();
    items[7].FUN_465250();
    shown = 1;
}
KEEP_METHOD(void, Panel_51c380, FUN_51c380, (int))
