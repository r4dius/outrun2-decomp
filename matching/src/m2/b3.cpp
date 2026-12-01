#include "matching.h"
#include <stdio.h>
#include <string.h>

void __stdcall FUN_48ea50(void *);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *);
extern char g_8303e8[16][0x80];

struct Menu_48f040
{
    char pad[0x34];
    float x;
    float y;
    char pad2[0x4e - 0x3c];
    char title[0x484 - 0x4e];
    int line_height;

    void FUN_48f040();
};

// NONMATCHING: this and the line pointer take swapped registers (esi/edi).
void Menu_48f040::FUN_48f040()
{
    int i = 0;
    char *s = g_8303e8[0];
    FUN_48ea50(title);
    for (int n = 16; n; n--, i++, s += 0x80)
    {
        int len = strlen(s);
        if (len)
        {
            FUN_42cc00((int)x, (int)y + line_height * i);
            FUN_42cdd0(s);
        }
    }
}

KEEP_METHOD(void, Menu_48f040, FUN_48f040, ())

struct Map_48f990
{
    int FUN_48f990(int value, char alt);
};

int Map_48f990::FUN_48f990(int value, char alt)
{
    if (alt)
    {
        switch (value)
        {
        case 1:
            return 1;
        case 2:
            return 2;
        case 4:
            return 0;
        }
        return 1;
    }
    switch (value)
    {
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 9;
    case 4:
        return 7;
    case 5:
        return 8;
    }
    return 1;
}

KEEP_METHOD(int, Map_48f990, FUN_48f990, (int, char))

extern int g_836d08;
void FUN_49a650();
extern int g_780258;
extern int g_78024c;
extern int g_8367ac;
void FUN_43f900(int);
void FUN_42deb0(int, int);
void FUN_429920(int, int);
void FUN_401000(int, int, int);
int FUN_47ef30(int);
void FUN_4b72f0(int);

void FUN_49a790()
{
    FUN_43f900(0xb4);
    FUN_42deb0(0x34, 9);
    FUN_429920(0x34, 9);
    g_836d08 = 0;
    FUN_49a650();
    FUN_401000(0, 0x1c, 1);
    int mode = g_780258;
    int course = g_78024c;
    g_8367ac = 0;
    if (!mode)
        g_8367ac = FUN_47ef30(course);
    FUN_4b72f0(1);
}

KEEP_FUNCTION(FUN_49a790)

struct Vec3_4a5b20
{
    float x, y, z;
};

struct Obj_4a5b20
{
    char pad[0x14];
    Vec3_4a5b20 pos;
    char pad2[0x2e - 0x20];
    short id;
    char pad3[0x16c - 0x30];
    Vec3_4a5b20 start;
    char pad4[0x17e - 0x178];
    short old_id;
};

extern Vec3_4a5b20 g_680c04;
extern short g_841fa0;
void FUN_4a2650(Obj_4a5b20 *);
void FUN_4a2910(Obj_4a5b20 *);
void FUN_4a4710(Obj_4a5b20 *);

void FUN_4a5b20(Obj_4a5b20 *o)
{
    o->pos = g_680c04;
    o->start = g_680c04;
    o->old_id = o->id;
    g_841fa0 = (o->id = g_841fa0) + 100;
    FUN_4a2650(o);
    FUN_4a2910(o);
    FUN_4a4710(o);
}

KEEP_FUNCTION(FUN_4a5b20)

extern short g_8446e8;
char FUN_43f9c0();
int FUN_450130();
int FUN_450160();
void FUN_424940(int);

void FUN_4b93e0()
{
    if (g_8446e8 > 0)
    {
        if (!FUN_43f9c0())
            g_8446e8--;
        return;
    }
    if (FUN_450130())
    {
        g_8446e8 = 0xf0;
        if (FUN_450160())
        {
            FUN_424940(0x4d);
            if (g_780258 == 6 || g_780258 == 4)
                FUN_424940(0x1e5);
            else
                FUN_424940(0x16c);
        }
    }
}

KEEP_FUNCTION(FUN_4b93e0)

struct Info_46bb20
{
    int pad[2];
    int sound_a;
    int pad2;
    int sound_b;
};

struct Car_46bb20
{
    char pad[0x11];
    char kind;
    char pad2[0x2b8 - 0x12];
    int a_ref;
    int a;
    int b_ref;
    int b;
};

extern Info_46bb20 *g_5b2f68[];
void FUN_4211d0(int);
void FUN_440cd0(int *);

void FUN_46bb20(Car_46bb20 *c)
{
    Info_46bb20 *info = g_5b2f68[c->kind];
    if (info->sound_a != -1)
    {
        FUN_4211d0(c->a);
        FUN_440cd0(&c->a_ref);
        c->a = 0;
    }
    if (info->sound_b != -1)
    {
        FUN_4211d0(c->b);
        FUN_440cd0(&c->b_ref);
        c->b = 0;
    }
}

KEEP_FUNCTION(FUN_46bb20)

extern int g_78026c;
extern int g_7c2400;
extern int g_6549b0[];
char FUN_43f860();

int FUN_487ee0()
{
    if (g_78026c == 3)
        return 12;
    if (FUN_43f860())
    {
        int order[6];
        order[0] = 0;
        order[1] = 1;
        order[2] = 2;
        order[3] = 4;
        order[4] = 3;
        order[5] = 5;
        return g_6549b0[order[g_7c2400]];
    }
    return 11;
}

KEEP_FUNCTION(FUN_487ee0)

extern int g_7f8b54;
extern int g_7f8b58;
extern int g_7f8b4c;
extern int g_7f8b50;
extern short g_7f8b5c;
extern int g_7f8b60;
extern int g_7f8b64;
extern float g_7f8b6c;
extern float g_7f8b70;
extern short g_7f8bb4;
extern short g_7f8bb6;
extern int g_7f8b68;
void FUN_4285a0(int);

void FUN_45bec0()
{
    FUN_4285a0(g_7f8b54);
    FUN_4285a0(g_7f8b58);
    g_7f8b4c = 0;
    g_7f8b50 = 0;
    g_7f8b54 = -1;
    g_7f8b58 = -1;
    g_7f8b5c = 0;
    g_7f8b60 = 0;
    g_7f8b64 = 0;
    g_7f8b6c = 0.0f;
    g_7f8b70 = 0.0f;
    g_7f8bb4 = 0;
    g_7f8bb6 = 0;
    g_7f8b68 = -1;
}

KEEP_FUNCTION(FUN_45bec0)

void FUN_4249f0(int);

struct Entry_469030
{
    char pad[4];
    int state;
    char pad2[0x5f4 - 8];
    char name[0x6f8 - 0x5f4];
    short min_length;
    char pad3[6];
    int result;

    void FUN_468fb0();
    void FUN_469030(char accept);
};

void Entry_469030::FUN_469030(char accept)
{
    if (accept)
    {
        if ((unsigned int)min_length > strlen(name))
            return;
        state = 0x53;
        result = 1;
        FUN_468fb0();
        FUN_4249f0(0x40);
    }
    else
    {
        state = 0x53;
        result = 2;
        FUN_468fb0();
        FUN_4249f0(0);
    }
}

KEEP_METHOD(void, Entry_469030, FUN_469030, (char))

struct Sub_494410
{
    void FUN_5318a0();
    int FUN_4f1f00();
    void FUN_5308f0();
};

struct Node_435cf0
{
    int pad[2];
    Sub_494410 *sub;

    ~Node_435cf0();
};

extern Node_435cf0 *g_98a6fc;

char FUN_494410()
{
    if (g_98a6fc)
    {
        g_98a6fc->sub->FUN_5318a0();
        while (g_98a6fc->sub->FUN_4f1f00())
            g_98a6fc->sub->FUN_5308f0();
        delete g_98a6fc;
        g_98a6fc = 0;
    }
    return 0;
}

KEEP_FUNCTION(FUN_494410)

extern unsigned short g_8366e4;
extern unsigned short g_836634;
extern unsigned short g_8366ec;
void FUN_42ccb0(int);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42cca0(int);
void FUN_4b9200(char *, int, int, int);

void FUN_4973c0(int x, int y, int color)
{
    char text[32];
    FUN_42ccb0(0);
    FUN_42ca60(3);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42cca0(color);
    sprintf(text, "% 2d'%02d\"%03d", g_8366ec, g_836634, g_8366e4);
    FUN_4b9200(text, x, y, 0x14);
}

KEEP_FUNCTION(FUN_4973c0)

struct Car_45d8e0
{
    char pad[0xb64];
    short timer;
    char pad2[0xc5c - 0xb66];
    unsigned int flags;
};

struct Entry_45d8e0
{
    Car_45d8e0 *car;
    char pad[0x38];
};

extern int g_680ad8;
extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Entry_45d8e0 g_799b38_cars[];
extern int g_7f24b8;
extern int g_7f24bc;

void FUN_45d8e0()
{
    for (int i = 0; i < g_680ad8; i++)
    {
        int k = g_680ad4 + i + 8;
        if ((g_79fb48[k] & 3) == 2)
        {
            Car_45d8e0 *c = g_799b38_cars[k].car;
            if (c->flags & 0x40000)
            {
                c->timer = 0x3c;
                c->flags = (c->flags & ~0x40000) | 1;
            }
        }
    }
    g_7f24b8 = 0;
    g_7f24bc = 0;
}

KEEP_FUNCTION(FUN_45d8e0)

struct Mode_83637c
{
    char pad[0x20];
    int kind;
};

struct Car_496230
{
    char pad[0x76];
    unsigned char color;
};

struct Sound_836450
{
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

extern int g_836394;
extern Mode_83637c *g_83637c;
extern int g_67e710[];
extern Sound_836450 g_836450;

void FUN_496230(Car_496230 *car)
{
    g_836394 = 0xb4;
    if (car && (g_83637c ? g_83637c->kind : 0) == 6)
    {
        int k = car->color;
        if (k < 0 || k >= 6)
            k = 0;
        g_836450.FUN_465860(g_67e710[k], -1, -1, 10, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        g_836450.FUN_465970();
    }
}

KEEP_FUNCTION(FUN_496230)

extern int g_67f638;
extern char g_836d1c[];
extern float g_67ee40;
extern float g_67ee44;
extern float g_67ee48;
void FUN_429530(int, float, float, int, int);

void FUN_497fa0()
{
    if (g_67f638 != -1)
    {
        for (int i = 0; i < 8; i++)
            FUN_429530(0x2b004c, g_67ee40 - 320.0f - i * g_67ee48, g_67ee44 - 240.0f, 5, g_836d1c[i]);
    }
}

KEEP_FUNCTION(FUN_497fa0)

struct Obj_7f8d88
{
    char data[0x28];
};

struct Group_7f8d88
{
    Obj_7f8d88 a, b, c;
};

extern char *g_7f9228;
extern char *g_7f91f0;
extern char *g_7f8d84;
extern int g_7f91e4;
extern int g_7f91e8;
extern unsigned int g_7f8ef8;
extern unsigned int g_7f8ef4;
extern int g_7f91ec;
extern int g_7f9220;
extern char g_7f922c;
extern Group_7f8d88 g_7f8d88[3];
void FUN_4f6250(Obj_7f8d88 *);

// NONMATCHING: 3052 shares one zero register; the EXE uses eax and ecx.
void FUN_466120()
{
    g_7f8d84 = g_7f91f0 = g_7f9228 + 0x120;
    memset(&g_7f91e4, 0, 12);
    g_7f9220 = g_7f8ef4 = g_7f8ef8 = 0;
    g_7f922c = 1;
    for (int i = 0; i < 3; i++)
    {
        FUN_4f6250(&g_7f8d88[i].a);
        FUN_4f6250(&g_7f8d88[i].b);
        FUN_4f6250(&g_7f8d88[i].c);
    }
}

KEEP_FUNCTION(FUN_466120)

extern int g_83daf4;
extern unsigned char g_83db00;
extern unsigned char g_83daf8;
extern unsigned char g_83daeb;
extern char g_83dae9;
extern char g_83db01;
extern char g_83daec;
extern char g_5c2438[];
extern char g_5c2450[];
extern char g_5c2480[];
void FUN_4b6f30(int);

void FUN_49ef70(unsigned char *d)
{
    g_83daf4 = d[0];
    g_83db00 = d[1];
    g_83daf8 = d[2];
    g_83daeb = d[3];
    FUN_4b6f30(d[4]);
    g_83dae9 = g_5c2438[g_83daf8];
    g_83db01 = g_5c2450[g_83db00];
    g_83daec = g_5c2480[g_83daeb];
}

KEEP_FUNCTION(FUN_49ef70)

struct Ghost_466d60
{
    int magic;
    char pad[0x11b - 4];
    char lap;
    char sector;
    char pad2[0x9cac - 0x11d];
};

extern char *g_7f9224;
extern char g_7f8ef0;
extern char g_7f91d0;
extern char g_7f9204;

// NONMATCHING: 3052 indexes the ghost through base+offset and puts the early return first.
int FUN_466d60(char slot, char *lap, char *sector, char *done)
{
    int r = 0;
    Ghost_466d60 *g = &((Ghost_466d60 *)g_7f9224)[slot];
    if (g->magic == 0x544f484e && lap)
    {
        char l, s;
        char d = 0;
        if (g_7f8ef0)
        {
            l = g_7f91d0;
            s = g_7f9204;
        }
        else
        {
            l = g->lap;
            s = g->sector;
        }
        if (l >= 15)
            d = 1;
        *lap = l;
        if (sector)
            *sector = s;
        if (done)
            *done = d;
        r = 1;
    }
    return r;
}

KEEP_FUNCTION(FUN_466d60)

struct Car_46cba0
{
    char pad[4];
    unsigned char flags4;
    char pad2[0xc5c - 5];
    unsigned int flags;
};

struct Entry_46cba0
{
    Car_46cba0 *car;
    char pad[0x38];
};

extern char g_800d28;
extern char g_800d52;
extern Entry_46cba0 g_799b38_list[];

// NONMATCHING: car pointer and flags take swapped registers (ecx/edx).
void FUN_46cba0()
{
    g_800d28 = 0;
    g_800d52 = 0;
    for (int i = g_680ad4; i < 24; i++)
    {
        Car_46cba0 *c = g_799b38_list[i + 8].car;
        if ((c->flags & 0x4000) || ((g_79fb48[i + 8] & 3) == 2 && !(c->flags & 1)))
        {
            if (c->flags4 & 0x20)
                g_800d28++;
            else
                g_800d52++;
        }
    }
}

KEEP_FUNCTION(FUN_46cba0)

extern int g_687774;
extern int g_687778;
extern int g_842888;
int FUN_428320(int, int, int);

void FUN_4b72f0(int mode)
{
    if (g_687774 < 0)
        g_687774 = FUN_428320(0x330001, 1, 0);
    if (g_687778 >= 0)
    {
        if (mode == g_842888)
            return;
        FUN_4285a0(g_687778);
        g_687778 = -1;
    }
    if (mode > 0 && mode <= 2)
        g_687778 = FUN_428320(0x330000, 1, 0);
    g_842888 = mode;
}

KEEP_FUNCTION(FUN_4b72f0)

extern int g_67e6b0;
unsigned char FUN_455ad0();
unsigned char FUN_45a0b0(int);

int FUN_496510()
{
    if (g_780258 == 4)
    {
        switch (FUN_45a0b0(FUN_455ad0()))
        {
    case 0:
        return 6;
    case 1:
        return 5;
    case 2:
        return 4;
    case 3:
        return 3;
    case 4:
        return 2;
    case 5:
        return 1;
    }
        return 0;
    }
    return g_67e6b0;
}

KEEP_FUNCTION(FUN_496510)

int FUN_48ff50(const unsigned char **pp)
{
    int c = *(*pp)++;
    if (c & 0x80)
    {
        int n = 1;
        if (c & 0x40)
        {
            do
                n++;
            while (c & (0x80 >> n));
        }
        c &= (1 << (8 - n)) - 1;
        for (n--; n > 0; n--)
        {
            int b = *(*pp)++;
            if (!(b & 0x80) || (b & 0x40))
            {
                (*pp)--;
                return '?';
            }
            c = (c << 6) | (b & 0x3f);
        }
    }
    return c;
}

KEEP_FUNCTION(FUN_48ff50)

int FUN_428460(int, int, int, int, int);
void FUN_428800(int, int);

struct Sound_465970
{
    int id;
    int pad4;
    int handle;
    int fc;
    int f10;
    int f14;
    int f18;
    char pad[0x24 - 0x1c];
    int muted;
    char pad2[0x3c - 0x28];
    int volume;

    void FUN_4656b0();
    void FUN_465970();
};

void Sound_465970::FUN_465970()
{
    if (!muted)
    {
        int h;
        if (fc != -1 && f10 != -1)
            h = FUN_428460(id, f14, f18, fc, f10);
        else
            h = FUN_428320(id, f14, f18);
        handle = h;
        if (h == -1)
            return;
        FUN_428800(h, volume);
    }
    else
        handle = 0;
    FUN_4656b0();
}

KEEP_METHOD(void, Sound_465970, FUN_465970, ())

struct Obj_4a9030
{
    char pad[0x50];
    float scale;
    unsigned int flags;
    char pad2[8];
    int model;
    int kind;
};

void FUN_409f90(Obj_4a9030 *);
void FUN_40a360(float, float, float);
void FUN_405360(int, int, int, int, int, int);
void FUN_40a010();

void FUN_4a9030(Obj_4a9030 *o)
{
    if (!(o->flags & 2) && (o->flags & 1) && o->model != -1)
    {
        FUN_409f90(o);
        if (o->kind == 0x1ee0001 || o->kind == 0x1ee000d)
        {
            o->scale = 2.0f;
            FUN_40a360(2.0f, 2.0f, 2.0f);
        }
        FUN_405360(o->model, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
}

KEEP_FUNCTION(FUN_4a9030)

struct Font_83039c
{
    char ready;

    void FUN_48bf20();
    char FUN_48bfc0();
    void FUN_48bfe0();
};

extern char g_8303d0;
extern char g_8303d1;
extern char g_8303d2;
extern int g_8303d4;
extern int g_8303d8;
extern int g_8303dc;
extern Font_83039c g_83039c;
void FUN_411940(int, int *, const char *, int, const char *);

void FUN_48c370()
{
    g_8303d0 = 0;
    g_8303d1 = 0;
    g_8303d2 = 0;
    FUN_411940(0xfa000, &g_8303d4, "", 0, "");
    FUN_411940(0xfa000, &g_8303d8, "", 0, "");
    FUN_411940(0xfa000, &g_8303dc, "", 0, "");
    g_83039c.FUN_48bf20();
}

KEEP_FUNCTION(FUN_48c370)

struct Net_7b17f8
{
    void FUN_448230(char, int, void *, bool, bool, int, int);
};

extern int g_836174;
extern int g_8361b8;
extern char g_836178[];
extern Net_7b17f8 g_7b17f8;
char FUN_48b140();
char FUN_48b180();
char FUN_48b1a0();
int FUN_450320();

void FUN_4956c0()
{
    if (g_836174 >= 60)
    {
        int a = FUN_48b140();
        bool b = FUN_48b180() == 1;
        bool c = FUN_48b1a0() == 1;
        char d = g_836174 - 60;
        g_7b17f8.FUN_448230(d, g_8361b8, g_836178, b, c, a, FUN_450320());
    }
}

KEEP_FUNCTION(FUN_4956c0)

struct Game_49e410
{
    void FUN_443c30();
};

Game_49e410 *FUN_4035f0_m2a();
void FUN_440d90();
void FUN_4e86e0();
void FUN_44bff0();
void FUN_4401d0(int);
void FUN_4961b0();
void FUN_4c5110();
void FUN_44fba0(int);

void FUN_49e410()
{
    FUN_440d90();
    FUN_4e86e0();
    FUN_44bff0();
    FUN_4401d0(0x196);
    FUN_4035f0_m2a()->FUN_443c30();
    FUN_4961b0();
    FUN_4c5110();
    g_83039c.ready = 1;
    while (!g_83039c.FUN_48bfc0())
    {
        g_83039c.FUN_48bfe0();
        FUN_44fba0(0);
    }
}

KEEP_FUNCTION(FUN_49e410)

extern int g_8421c0;
extern int g_8421c8;
extern int g_8421cc_n;
extern int g_8421d0_p;
extern int g_686254;
extern int g_8421d4;
extern int g_8421a0;
extern int g_8421a4;
extern int g_8421b0_n;
extern int g_8421b4;
extern int g_8421d8;
extern char g_8421c4;
extern int g_8421a8;
extern int g_8421b8;
void FUN_47da40();
void FUN_4f1860();

void FUN_4b0410()
{
    if (g_8421c0 == 5)
        FUN_47da40();
    g_8421c0 = 0;
    g_8421c8 = 0;
    g_8421cc_n = 0;
    g_8421d0_p = 0;
    g_686254 = -1;
    g_8421d4 = 0;
    FUN_4f1860();
    g_8421a0 = 0;
    g_8421a4 = 0;
    g_8421b0_n = 0;
    g_8421b4 = 0;
    g_8421d8 = 0;
    g_8421c4 = 0;
    g_8421a8 = 1;
    g_8421b8 = 1;
}

KEEP_FUNCTION(FUN_4b0410)

struct Obj_4a7d70
{
    char pad[0x14];
    float v14[3];
    char pad2[0x2c - 0x20];
    short s2c;
    short s2e;
    short s30;
    char pad3[0x16c - 0x32];
    float v16c[4];
    char pad4[0x1c4 - 0x17c];
    float f1c4;
};

struct Entry_4a7d70
{
    Obj_4a7d70 *obj;
    char pad[0x38];
};

extern Entry_4a7d70 g_799b38_objs[];
extern int g_841f70[];
void FUN_4a7c50(Obj_4a7d70 *);

void FUN_4a7d70(int index, int steps)
{
    Obj_4a7d70 *o = g_799b38_objs[index].obj;
    o->v14[0] = 0.0f;
    o->v14[1] = 0.0f;
    o->v14[2] = 0.0f;
    o->v16c[0] = 0.0f;
    o->v16c[1] = 0.0f;
    o->v16c[2] = 0.0f;
    o->v16c[3] = 0.0f;
    o->f1c4 = 0.0f;
    o->s30 = 0;
    o->s2e = 0;
    o->s2c = 0;
    g_841f70[index] = 0;
    steps++;
    do
        FUN_4a7c50(o);
    while (--steps);
}

KEEP_FUNCTION(FUN_4a7d70)

struct Ghost_4666a0
{
    char pad[4];
    int f4;
    char pad2[0xfc - 8];
    int ffc;
    char pad3[0x9cb0 - 0x100];
    int f9cb0;
    char pad4[0x9da8 - 0x9cb4];
    int f9da8;
};

struct Car_4666a0
{
    char pad[0xc5c];
    unsigned int flags;
};

extern char g_64bfec;
extern Car_4666a0 *g_799d54;
short FUN_49b2d0();

// NONMATCHING: 3052 compares the globals against a zero register; the EXE tests each load.
void FUN_4666a0()
{
    if (g_7f9224 && g_64bfec && FUN_49b2d0() <= 60)
    {
        if (g_7f922c)
        {
            g_7f9220 = 0;
            g_7f922c = 0;
        }
        else
            g_7f9220++;
        Ghost_4666a0 *g = (Ghost_4666a0 *)g_7f9224;
        Car_4666a0 *c = g_799d54;
        g_64bfec = 0;
        if (g->f4 == g->f9cb0 && g->ffc == g->f9da8)
            c->flags &= ~0x2000;
    }
}

KEEP_FUNCTION(FUN_4666a0)
