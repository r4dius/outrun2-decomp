#include "matching.h"
#include <stdio.h>
#include <stdlib.h>

struct D3DXMATRIX
{
    float m[16];
};

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);

extern char g_836ce1;
extern float g_7c24e4;
extern int g_780258;
int FUN_456d70();
unsigned char FUN_455ad0();
unsigned char FUN_45a0b0(int);
int FUN_456e10();
int FUN_43fa90();
void FUN_428600();
void FUN_43f8c0(int);
unsigned char FUN_456d60();
void FUN_457940();

void FUN_49d210()
{
    if (!g_836ce1)
    {
        printf("checking rank decided\n");
        if (FUN_456d70())
        {
            if (!FUN_45a0b0(FUN_455ad0()) && FUN_456e10() > 1)
                g_7c24e4 += 1.0f;
            g_836ce1 = 1;
        }
    }
    if (FUN_43fa90())
    {
        if (!g_836ce1 && !FUN_45a0b0(FUN_455ad0()) && FUN_456e10() > 1)
            g_7c24e4 += 1.0f;
        FUN_428600();
        FUN_43f8c0(0x22);
    }
    if (g_780258 == 4 && FUN_456d60() > 1)
        FUN_457940();
}

KEEP_FUNCTION(FUN_49d210)

struct Car_47ed90
{
    char pad[0x11];
    char b11;
    char b12;
    char b13;
};

struct Ghost_47ed90
{
    char pad[0x24];
    short version;
    char pad26[2];
    char b28;
    char b29;
    char b2a;
    char pad2b[4];
    char b2f;
    char b30;
    char b31;
    char pad32;
    char b33;
    char pad34[0xfd4 - 0x34];
};

extern Car_47ed90 *g_799d18_c47ed90;
extern char g_810445;
extern float g_81011c;
extern float g_810118;
extern float g_810114;
extern char g_810121;
extern char g_810123;
extern int g_810110;
extern int g_81010c;
extern Ghost_47ed90 *g_81373c_g47ed90;
extern int g_81043c;
int FUN_450780();
char FUN_48b1a0();

void FUN_47ed90()
{
    Car_47ed90 *c = g_799d18_c47ed90;
    g_810445 = c->b11;
    g_810114 = g_810118 = g_81011c = -99999.992f;
    g_810121 = 0;
    g_810123 = 0;
    g_810110 = 0;
    g_81010c = 1;
    for (int i = 0; i <= FUN_450780(); i++)
    {
        (g_81373c_g47ed90 + i)->b30 = 0;
        (g_81373c_g47ed90 + i)->b28 = c->b11;
        (g_81373c_g47ed90 + i)->version = 0x132;
        (g_81373c_g47ed90 + i)->b33 = 0x10;
        (g_81373c_g47ed90 + i)->b31 = c->b12;
        (g_81373c_g47ed90 + i)->b2a = c->b13;
        (g_81373c_g47ed90 + i)->b29 = FUN_48b1a0();
    }
    g_81373c_g47ed90->b2f = 0;
    g_81043c = 0;
}

KEEP_FUNCTION(FUN_47ed90)

struct Racer_80fb00
{
    char pad[0x20];
    int model;
    char pad24[0x60 - 0x24];
    int active;
    char pad64[0x76 - 0x64];
    unsigned char color;
    char pad77[0xa0 - 0x77];
};

extern int g_80fb28;
extern void *g_80fb20_p;
extern void *g_80fb1c_p;
extern void *g_80fb30_p;
extern Racer_80fb00 *g_80fb00_r;
extern int g_80fb04;
extern int g_80fb14;
extern int g_80fb0c;
char FUN_4957f0();
void FUN_496320();
void FUN_505370(int, int);

void FUN_47d970()
{
    g_80fb28 = 0;
    if (g_80fb20_p)
    {
        free(g_80fb20_p);
        g_80fb20_p = 0;
    }
    if (g_80fb1c_p)
    {
        free(g_80fb1c_p);
        g_80fb1c_p = 0;
    }
    if (g_80fb30_p)
    {
        free(g_80fb30_p);
        g_80fb30_p = 0;
    }
    if (FUN_4957f0())
        FUN_496320();
    if (g_80fb00_r)
    {
        Racer_80fb00 *r = g_80fb00_r;
        for (int i = 0; i < g_80fb04; i++, r++)
        {
            if (r->active)
                FUN_505370(r->color, r->model);
        }
        free(g_80fb00_r);
        g_80fb00_r = 0;
        g_80fb04 = 0;
    }
    g_80fb14 = 0;
    g_80fb0c = 0;
}

KEEP_FUNCTION(FUN_47d970)

struct Lap_7f2548
{
    char pad[0x1c];
    int total;
    char pad20[0x20];
    char count;
    char pad41[3];
};

extern Lap_7f2548 g_7f2548[5];

inline int LapAverage(const Lap_7f2548 *l, int laps, int k)
{
    char c = l->count;
    int t = l->total;
    if (laps >= k)
    {
        if (c <= 0)
            c = 1;
        t /= c;
        if (t > -1)
            return t;
    }
    return 0;
}

// NONMATCHING: the EXE loads each lap total and count before the lap test.
int FUN_45bf30(int laps)
{
    int sum = LapAverage(&g_7f2548[0], laps, 0);
    sum += LapAverage(&g_7f2548[1], laps, 1);
    sum += LapAverage(&g_7f2548[2], laps, 2);
    sum += LapAverage(&g_7f2548[3], laps, 3);
    sum += LapAverage(&g_7f2548[4], laps, 4);
    return sum / 5;
}

KEEP_FUNCTION(FUN_45bf30)

struct Hud_65f0c0
{
    void FUN_494140(int, int, int, int, int, int, int, int, int);
};

struct Game_498590
{
    int FUN_564c90();
};

extern int g_836640[5];
extern int g_78026c;
extern char g_65a7a4;
extern int g_83670c;
extern char g_7d68bc;
extern float g_7c24f0;
extern int g_7c23fc;
extern int g_7d68d8;
extern Hud_65f0c0 g_65f0c0;
int FUN_428880(int);
void FUN_4285a0(int);
char FUN_495b00();
Game_498590 *FUN_4035f0_m2c();
void FUN_498410();
void FUN_4ef410(int);

void FUN_498590(int)
{
    for (int i = 0; i < 5; i++)
    {
        if (g_836640[i] >= 0 && FUN_428880(g_836640[i]) == 3)
        {
            FUN_4285a0(g_836640[i]);
            g_836640[i] = -1;
        }
    }
    if ((g_78026c == 0x13 || g_78026c == 0x15 || g_78026c == 0x16) && FUN_495b00() && !g_65a7a4 &&
        FUN_4035f0_m2c()->FUN_564c90() == 1)
    {
        if (!g_83670c)
        {
            FUN_498410();
            if (g_7d68bc && g_83670c)
            {
                g_7d68d8 = 0x1c;
                g_65f0c0.FUN_494140(0xe7, 0, 0, g_7c23fc, 0, 0, 0, (int)g_7c24f0, -1);
            }
        }
        return;
    }
    FUN_4ef410(0);
}

KEEP_FUNCTION(FUN_498590)

struct Vec3_4abe40
{
    float x, y, z;
};

struct Car_4abe40
{
    char pad[4];
    unsigned char flags;
    char pad5[0x14 - 5];
    Vec3_4abe40 pos;
};

struct Entry_4abe40
{
    Car_4abe40 *car;
    char pad[0x38];
};

struct Obj_4abe40
{
    char pad[0x40];
    Vec3_4abe40 pos;
    char pad4c[0x68 - 0x4c];
    float rx;
    float ry;
    float rz;
    Vec3_4abe40 v74;
};

extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Entry_4abe40 g_799b38_e4abe40[];
float FUN_40f140(Vec3_4abe40 *, Vec3_4abe40 *);
void FUN_409f30();
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a7d0(Vec3_4abe40 *, Vec3_4abe40 *);
void FUN_40a010();
void FUN_49a650();
void FUN_440b90(void (*)());

// NONMATCHING: the EXE sets the index before the loop bound and keeps the entry pointer in ebx.
void FUN_4abe40(Obj_4abe40 *o)
{
    for (int i = 8; i <= g_680ad4 + 8; i++)
    {
        if ((g_79fb48[i] & 3) == 2)
        {
            Car_4abe40 *c = g_799b38_e4abe40[i].car;
            if ((c->flags & 0x21) && FUN_40f140(&o->pos, &c->pos) <= 20.0f)
            {
                o->rx = 0.78539819f;
                FUN_409f30();
                FUN_40a410(o->ry);
                FUN_40a3e0(o->rx);
                FUN_40a440(o->rz);
                o->v74.x = 0.0f;
                o->v74.y = 0.0f;
                o->v74.z = -0.13842747f;
                FUN_40a7d0(&o->v74, &o->v74);
                FUN_40a010();
                FUN_440b90(FUN_49a650);
            }
        }
    }
}

KEEP_FUNCTION(FUN_4abe40)

struct Obj_7f1888
{
    char pad[0x12];
    short w12;
    char b14;
    char b15;
    char b16;
    char b17;
    char b18;
    char pad19[0x29 - 0x19];
    char b29;
    char pad2a[0x4e - 0x2a];
    char b4e;
};

struct Src_7f1884
{
    char pad[0x10];
    short w10;
};

extern int g_7df34c;
extern Obj_7f1888 *g_7f1888;
extern int g_7df1a0;
extern int g_7df1a4;
extern short g_7df198;
extern int g_7df1ac;
extern char g_7df10b;
extern Src_7f1884 *g_7f1884;
extern Src_7f1884 *g_7f1930;
int FUN_453720(int);
void FUN_458a60();

// NONMATCHING: the EXE keeps g_7f1888 and a zero in ebx across the stores; 3052 reloads.
void FUN_45a840()
{
    if (!g_7df34c)
        return;
    Obj_7f1888 *o = g_7f1888;
    o->b14 = 0;
    o->b29 = 0;
    o->b4e = 0;
    g_7df1a0 = 0;
    g_7df1a4 = 0;
    if (FUN_453720(2) > 0x80)
    {
        g_7df198 = 0;
        g_7df1ac = 1;
        g_7f1888->w12 = 0x3c0;
        g_7f1888->b16 = g_7df10b;
        g_7f1888->b15 = g_7df10b;
        g_7f1888->b18 = g_7df10b;
        g_7f1888->b17 = 1;
        g_7f1930 = g_7f1884;
        return;
    }
    if (g_7f1930 == g_7f1884)
    {
        g_7df198 = 0x3c0;
        g_7f1888->w12 = 0x3c0;
        g_7f1888->b16 = g_7df10b;
        g_7df1ac = 0;
    }
    else
    {
        g_7df198 = 0;
        g_7f1888->w12 = g_7f1930->w10;
        g_7df1ac = 0;
    }
    FUN_458a60();
}

KEEP_FUNCTION(FUN_45a840)

struct Car_479420
{
    char pad[0x314];
    Car_479420 *ahead;
    Car_479420 *behind;
};

struct Entry_479420
{
    Car_479420 *car;
    char pad[0x38];
};

extern Entry_479420 g_799b38_e479420[];
int __cdecl FUN_4793c0(const void *, const void *);
int __cdecl FUN_479360(const void *, const void *);

void FUN_479420()
{
    int ids[24];
    int n = 0;
    for (int i = 8; i < 32; i++)
    {
        if ((g_79fb48[i] & 3) == 2)
            ids[n++] = i;
    }
    if (g_780258 == 4)
        qsort(ids, n, sizeof(int), FUN_4793c0);
    else
        qsort(ids, n, sizeof(int), FUN_479360);
    for (int k = 0; k < n; k++)
    {
        Car_479420 *c = g_799b38_e479420[ids[k]].car;
        if (k == 0)
        {
            c->ahead = 0;
            if (n == 1)
                c->behind = 0;
            else
                c->behind = g_799b38_e479420[ids[k + 1]].car;
        }
        else if (k == n - 1)
        {
            c->ahead = g_799b38_e479420[ids[k - 1]].car;
            c->behind = 0;
        }
        else
        {
            c->ahead = g_799b38_e479420[ids[k - 1]].car;
            c->behind = g_799b38_e479420[ids[k + 1]].car;
        }
    }
}

KEEP_FUNCTION(FUN_479420)

struct Car_49adc0
{
    int pad;
    unsigned int flags;
};

struct Pad_659930
{
    void FUN_4edce0(int);
};

extern Car_49adc0 *g_799d18_c49adc0;
extern char g_836ce0;
extern Pad_659930 g_659930;
void FUN_43f900(int);
void FUN_42e020(int, int, int);
void FUN_455710();
char FUN_43f860();
int FUN_450240();
void FUN_427630();
void FUN_440a10(int, int);
void FUN_45aef0();
void FUN_498400();

void FUN_49adc0()
{
    FUN_43f900(0xf0);
    FUN_42e020(0, 0, 0xf0);
    FUN_455710();
    if (!FUN_43f860() && (FUN_450240() == 6 || FUN_450240() == 7))
    {
        Car_49adc0 *c = g_799d18_c49adc0;
        g_836ce0 = 0;
        FUN_427630();
        FUN_428600();
        FUN_440a10(8, 0x18);
        FUN_440a10(0x186, 1);
        FUN_440a10(0x187, 1);
        FUN_440a10(0x20, 0xfa);
        FUN_440a10(0x11a, 0x1a);
        if ((c->flags & 0x80000000) == 0x80000000)
            FUN_440a10(0x16a, 0x15);
        FUN_45aef0();
    }
    if (g_780258 == 3 || g_780258 == 4)
        g_659930.FUN_4edce0(0x10);
    FUN_498400();
}

KEEP_FUNCTION(FUN_49adc0)

extern int g_84288c;
extern int g_8428b0;
extern int g_842898;
extern int g_842894;
extern int g_84289c;
extern int g_8428a0;
extern int g_8428a4;
extern int g_8428a8;
extern int g_8428ac;
extern int g_842890;
extern int g_687e24[];
int FUN_428460(int, int, int, int, int);
int FUN_455c10();
int FUN_455c20();
void FUN_4287b0(int, D3DXMATRIX *);

void FUN_4b88d0()
{
    D3DXMATRIX m;
    g_84288c = FUN_428460(0x2e0046, 2, 0, 0, 0);
    g_8428b0 = FUN_428460(0x2e0054, 3, 0, 0x1e, 0x3b);
    g_842894 = 0;
    if (g_842898 != 0x1f)
        g_842898 = -1;
    g_84289c = 0;
    g_8428a0 = 0;
    g_8428a4 = 0;
    g_8428a8 = 0;
    g_8428ac = 0;
    int course = FUN_455c10() - 1;
    int stage = FUN_455c20();
    int start = course * 60;
    g_842890 = FUN_428460(0x2e004a, 6, 0, start, start + 0x3b);
    D3DXMatrixTranslation(&m, (float)g_687e24[course + stage * 4 - 8], 340.0f, 0.0f);
    FUN_4287b0(g_842890, &m);
}

KEEP_FUNCTION(FUN_4b88d0)
