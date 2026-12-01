#include "matching.h"
#include <stdlib.h>
#include "d3d9_min.h"

struct Rank_4780d0
{
    int team;
    int lap;
    short pos;
    short pad;
    int key;
};

struct Car_4780d0
{
    char pad0[0x10];
    char slot;
    char pad11[0x5c - 0x11];
    Rank_4780d0 rank;
    char pad6c[0xb64 - 0x6c];
    short timer;
    char padb66[0xb6c - 0xb66];
    char hit;
    char padb6d[0xc5c - 0xb6d];
    int flags;
    char padc60[0xdc8 - 0xc60];
    unsigned char group;
    char state;
};

struct Entry_799d18
{
    Car_4780d0 *car;
    char pad[0x38];
};

extern int g_680ad4;
extern unsigned char g_79fb50[];
extern Entry_799d18 g_799d18_e4780d0[24];
int FUN_4551c0(int);
int FUN_455c10();
int FUN_44ff10();
char FUN_455b00(int);
void FUN_4401d0(int);
int FUN_46f990(Rank_4780d0 *, Rank_4780d0 *);
unsigned short FUN_43d470(int);

__forceinline int Near_4780d0(Car_4780d0 *car, Car_4780d0 *p, int &d)
{
    d = FUN_46f990(&car->rank, &p->rank);
    int lap = FUN_43d470(p->rank.team);
    if (d < -2 || d > 60)
        return 0;
    if (p->rank.team == 0 || p->rank.pos <= 60 || p->rank.pos >= lap - 50)
        return 1;
    if (p->rank.key != car->rank.key)
        return 0;
    if (p->rank.lap == 100 && car->rank.lap == 100)
        return 1;
    if (p->rank.lap == 101 && car->rank.lap == 101)
        return 1;
    return 0;
}

// NONMATCHING: register allocation and induction variables of the car loop differ
void FUN_4780d0()
{
    Car_4780d0 *players[6];
    int i;
    Car_4780d0 **pp = players;
    Entry_799d18 *e = g_799d18_e4780d0;
    for (i = 0; i < g_680ad4; i++, pp++)
    {
        if ((g_79fb50[i] & 3) != 2)
            *pp = 0;
        else
            *pp = e->car;
        e++;
    }
    for (i = g_680ad4; i < 24; i++)
    {
        if (!(g_79fb50[i] & 3))
            continue;
        Car_4780d0 *car = g_799d18_e4780d0[i].car;
        if (!FUN_4551c0(i - g_680ad4))
        {
            car->flags &= ~1;
            car->state = 7;
            FUN_4401d0(i + 8);
            continue;
        }
        if (car->group != (unsigned char)FUN_455c10() - 1)
            continue;
        if (car->hit && car->timer <= 0)
        {
            car->flags |= 1;
            continue;
        }
        int d;
        if (!FUN_44ff10() && Near_4780d0(car, players[0], d))
            continue;
        int k;
        for (k = 1; k < g_680ad4; k++)
        {
            Car_4780d0 *p = players[k];
            if (p && Near_4780d0(car, p, d) && abs(d) < 0x7fffffff)
                goto found;
        }
        car->flags |= 1;
        continue;
    found:
        char slot = players[k]->slot;
        if (slot == -1)
        {
            car->flags |= 1;
            continue;
        }
        car->state = FUN_455b00((unsigned char)slot);
    }
}

KEEP_FUNCTION(FUN_4780d0)

struct Quad_64fe24
{
    int count;
    void *verts;
    void *texture;
    int padc;
    int pad10;
};

extern IDirect3DDevice9 *g_89bd60_device;
extern Quad_64fe24 g_64fe24[3];
int FUN_40ecb0();
void FUN_409f30();
void FUN_409df0(int);
void FUN_409e00(int);
void FUN_40a010();

void FUN_486450()
{
    FUN_40ecb0();
    for (int i = 0; i < 4; i++)
    {
        g_89bd60_device->SetTextureStageState(i, 1, 1);
        g_89bd60_device->SetTextureStageState(i, 2, 0);
        g_89bd60_device->SetTextureStageState(i, 3, 2);
        g_89bd60_device->SetTextureStageState(i, 4, 1);
        g_89bd60_device->SetTextureStageState(i, 5, 0);
        g_89bd60_device->SetTextureStageState(i, 6, 2);
        g_89bd60_device->SetSamplerState(i, 5, 2);
        g_89bd60_device->SetSamplerState(i, 6, 2);
        g_89bd60_device->SetSamplerState(i, 7, 0);
        g_89bd60_device->SetSamplerState(i, 1, 3);
        g_89bd60_device->SetSamplerState(i, 2, 3);
        g_89bd60_device->SetTextureStageState(i, 11, i);
        g_89bd60_device->SetTextureStageState(i, 24, 0);
    }
    g_89bd60_device->SetTextureStageState(0, 1, 4);
    g_89bd60_device->SetTextureStageState(0, 4, 4);
    g_89bd60_device->SetPixelShader(0);
    g_89bd60_device->SetFVF(0x142);
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetRenderState(0x16, 1);
    g_89bd60_device->SetRenderState(0x1d, 0);
    g_89bd60_device->SetRenderState(0x18, 0);
    g_89bd60_device->SetRenderState(0x1b, 1);
    g_89bd60_device->SetRenderState(0x13, 5);
    g_89bd60_device->SetRenderState(0x14, 6);
    g_89bd60_device->SetRenderState(0x89, 0);
    g_89bd60_device->SetRenderState(7, 1);
    g_89bd60_device->SetRenderState(0xe, 0);
    FUN_409f30();
    FUN_409df0(6);
    FUN_409e00(6);
    Quad_64fe24 *q = g_64fe24;
    int n = 3;
    do
    {
        g_89bd60_device->SetTexture(0, q->texture);
        g_89bd60_device->DrawPrimitiveUP(4, q->count * 2, q->verts, 0x18);
        q++;
    } while (--n);
    FUN_40a010();
}

struct Save_83db70
{
    int magic;
    int stamp;
    char pad8[0x28 - 8];
    char course;
    char pad29[0x31 - 0x29];
    char mode;
    char pad32[0xfd4 - 0x32];
};

extern Save_83db70 g_83db70_s49f510;
extern Save_83db70 g_83eb44;
extern int g_841f90;
extern int g_841b40;
void FUN_47f1e0(int);
int FUN_4b7100();
char FUN_4b7110();
char FUN_4b7120();
char FUN_4b7130();
unsigned char FUN_49eee0();
void FUN_480bc0(Save_83db70 *, int, char, char, char);
void FUN_449a60(void *, const void *, unsigned int);

#define NEWER_49f510() \
    if (g_83eb44.magic == 0x544f4851 && g_83db70_s49f510.stamp > g_83eb44.stamp) \
        FUN_449a60(&g_83db70_s49f510, &g_83eb44, 0xfd4);

// NONMATCHING: 3052 keeps the mode pointer in ebp for the whole function
void FUN_49f510(char *course, char *mode)
{
    FUN_47f1e0(0);
    if (FUN_4b7100())
    {
        FUN_480bc0(&g_83db70_s49f510, FUN_4b7110(), FUN_4b7120(), FUN_4b7130(), 0);
        FUN_480bc0(&g_83eb44, FUN_4b7110(), FUN_4b7120(), FUN_4b7130(), 1);
        NEWER_49f510()
    }
    else
    {
        FUN_480bc0(&g_83db70_s49f510, FUN_49eee0(), 1, 1, 0);
        FUN_480bc0(&g_83eb44, FUN_49eee0(), 1, 1, 1);
        NEWER_49f510()
        char c;
        for (c = 0; c <= 1; c++)
        {
            FUN_480bc0(&g_83eb44, FUN_49eee0(), 1, 0, c);
            NEWER_49f510()
        }
        for (c = 0; c <= 1; c++)
        {
            FUN_480bc0(&g_83eb44, FUN_49eee0(), 0, 1, c);
            NEWER_49f510()
        }
        for (c = 0; c <= 1; c++)
        {
            FUN_480bc0(&g_83eb44, FUN_49eee0(), 0, 0, c);
            NEWER_49f510()
        }
    }
    int ok = g_83db70_s49f510.magic == 0x544f4851;
    g_841f90 = 0;
    g_841b40 = 0;
    if (ok)
    {
        *course = g_83db70_s49f510.course;
        *mode = g_83db70_s49f510.mode;
    }
    else
    {
        *course = 0;
        *mode = 1;
    }
}
KEEP_FUNCTION(FUN_49f510)

struct Game_49c9c0
{
    void FUN_443ea0();
};

struct Car_49c9c0
{
    int pad0;
    unsigned int flags;
};

struct Cell_5c2370
{
    unsigned char course;
    char pad[3];
};

struct State_8369c8
{
    void (*fn)();
    int a;
    int b;
};

extern int g_780258;
extern int g_78024c;
extern int g_635f34;
extern Car_49c9c0 *g_799d18_c49c9c0;
extern Cell_5c2370 g_5c2370[][5];
extern int g_5c23d4[];
extern int g_5c23e8[];
extern char g_836ce1;
extern State_8369c8 *g_8369b4;
extern int g_8369b8;
extern int g_8369bc;
extern State_8369c8 g_8369c8[];
Game_49c9c0 *FUN_4035f0_m2f();
void FUN_43f900(int);
void FUN_427630();
void FUN_49a130();
double FUN_4505f0(int);
void FUN_452dd0(unsigned short, unsigned short);
void FUN_452e60(unsigned short, unsigned short, unsigned int);
int FUN_451180(int);
int FUN_450320();
void FUN_49a650(int, int, int);
void FUN_499bb0();
int FUN_448990(int);
bool FUN_44b7b0(int);
int FUN_450380(int);
int FUN_495b20();
char FUN_495820();
void FUN_440a10(int, int);
void FUN_4871a0(unsigned char);
char FUN_43f860();
int FUN_4493c0();
void FUN_4249f0(int);
void FUN_401000(int, int, int);
unsigned int FUN_47f110(int);
int FUN_44dc50(int);

// NONMATCHING: variant/stage register allocation differs
void FUN_49c9c0()
{
    int variant = g_780258;
    FUN_4035f0_m2f()->FUN_443ea0();
    FUN_43f900(1200);
    FUN_427630();
    FUN_49a130();
    int v = g_780258;
    int course = g_78024c;
    for (int i = 0; i < 5; i++)
        FUN_4505f0(i);
    FUN_452dd0(v, course);
    FUN_452e60(v, course, FUN_451180(0));
    FUN_49a650(v, course, FUN_450320());
    FUN_499bb0();
    FUN_448990(14);
    int stage;
    if (FUN_44b7b0(0))
        stage = FUN_450380(8) - 10;
    else
        stage = 0;
    if (variant == 6)
    {
        if ((FUN_495b20() == variant || FUN_495b20() == 1) && FUN_495820())
        {
            FUN_440a10(8, 0x18);
            FUN_440a10(0x186, 1);
            FUN_440a10(0x187, 1);
            FUN_440a10(0x20, 0xfa);
            FUN_440a10(0x11a, 0x1a);
            if ((g_799d18_c49c9c0[0].flags & 0x80000000) == 0x80000000)
                FUN_440a10(0x16a, 0x15);
            goto done;
        }
    }
    else if (variant != 5 && variant != 4 && g_635f34 == 0x42 && variant != 7)
    {
        FUN_4871a0(g_5c2370[g_78024c][stage].course);
        goto music;
    }
    FUN_4871a0(3);
music:
    if (variant != 3 && variant != 4 && variant != 6 && !FUN_43f860() && !FUN_4493c0())
        FUN_4249f0(0x16b);
    switch (variant)
    {
    case 0:
        if (FUN_47f110(1) > (unsigned int)FUN_451180(0))
            FUN_401000(0, 0x41, 0);
        else
            FUN_401000(0, 0x3d, 0);
        break;
    case 1:
        FUN_401000(0, g_5c23d4[stage], 0);
        break;
    case 2:
        FUN_401000(0, g_5c23e8[stage], 0);
        FUN_43f900(600);
        break;
    case 3:
    case 4:
        FUN_43f900(0x294);
        g_836ce1 = 0;
        break;
    case 5:
        FUN_43f900(600);
        break;
    }
done:
    int k = FUN_44dc50(FUN_450380(8));
    g_8369b8 = 0;
    g_8369bc = 0;
    g_8369b4 = 0;
    g_8369b4 = &g_8369c8[k];
    if (g_8369b4->fn)
        g_8369b4->fn();
}

KEEP_FUNCTION(FUN_49c9c0)

struct Spot_5c5b80
{
    int x;
    int y;
    char pad[0x10];
};

extern int g_8427fc;
extern int g_842714;
extern int g_8422b8;
extern int g_8422b0;
extern int g_8422b4;
extern int g_8422a8;
extern int g_842700;
extern int g_842704;
extern int g_8427f8;
extern int g_8423b0;
extern int g_842804;
extern char g_7c23e0[];
extern Spot_5c5b80 g_5c5b80[];
extern float g_5c5c08[];
int FUN_428880(int);
void FUN_4b0cc0();
float FUN_428840(int);
void FUN_4285a0(int);
int FUN_428460_i(int, int, int, int, int);
int FUN_4b1010();
void FUN_4b0d80();
void FUN_4b3a50();
void FUN_480d00(char *);

// NONMATCHING: the EXE places the not-ready block after case 4
void FUN_4b42c0()
{
    float t;
    switch (g_8427fc)
    {
    case 0:
        if (FUN_428880(g_842714) != 3)
            return;
        g_8427fc++;
    case 1:
        FUN_4b0cc0();
        g_8427fc++;
    case 2:
        t = FUN_428840(g_8422b8);
        if (FUN_428880(g_8422b8) != 3)
            goto not_ready;
        FUN_4285a0(g_8422b8);
        g_8422b8 = FUN_428460_i(g_842700, 4, 0, g_5c5b80[g_842704].x, g_5c5b80[g_842704].y);
        FUN_4285a0(g_8422b0);
        g_8422b0 = FUN_428460_i(0x360007, 6, 0, 0x33, 0x34);
        g_8427fc++;
        g_8423b0 = 1;
    case 3:
        if (!FUN_4b1010())
            return;
        FUN_4285a0(g_8422a8);
        FUN_4285a0(g_8422b8);
        g_8422b8 = FUN_428460_i(g_842700, 4, 1, g_5c5b80[g_842704].x, g_5c5b80[g_842704].y);
        FUN_4285a0(g_8422b4);
        g_8422b4 = FUN_428460_i(g_8427f8, 11, 1, 0x96, 0xb3);
        g_8427fc++;
    case 4:
        if (FUN_428880(g_8422b8) != 3)
            return;
        g_8427fc++;
        g_8423b0 = 0;
        return;
    not_ready:
        if (t == g_5c5c08[g_842704])
        {
            FUN_4b0d80();
            return;
        }
        if (g_8422b4 < 0)
            return;
        if (FUN_428880(g_8422b4) != 3)
            return;
        FUN_4285a0(g_8422b4);
        g_8422b4 = FUN_428460_i(g_8427f8, 11, 0, 0x1f, 0x96);
        return;
    case 5:
        FUN_4b3a50();
        g_8427fc++;
        if (g_780258 == 0)
            FUN_480d00(g_7c23e0);
    case 6:
        if (FUN_428880(g_8422b8) != 3)
            return;
        FUN_4285a0(g_8422b8);
        g_8427fc++;
        g_8422b8 = -1;
        return;
    case 7:
        g_842804 = 1;
        return;
    }
}

KEEP_FUNCTION(FUN_4b42c0)
