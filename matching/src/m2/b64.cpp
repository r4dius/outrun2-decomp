#include "matching.h"
#include <stdlib.h>

struct Vec3_45efb0
{
    float x, y, z;
};

struct Seg_45efb0
{
    Vec3_45efb0 a;
    Vec3_45efb0 b;
};

struct Gate_45efb0
{
    int t0;
    int t1;
    Seg_45efb0 seg;
    char pad20[0x38 - 0x20];
};

struct Pool_45efb0
{
    Gate_45efb0 gates[10];
};

struct Car_45efb0
{
    char pad0[0x11];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_45efb0 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    char pad32[0x64 - 0x32];
    short line;
    char pad66[0x2e8 - 0x66];
    float yaw;
    int f2ec;
    int f2f0;
    int idle;
    char pad2f8[0x338 - 0x2f8];
    char box[0xb6c - 0x338];
    char overtaken;
    char padb6d[0xc5c - 0xb6d];
    unsigned int fc5c;
};

struct Bonus_45e2f0;

extern Car_45efb0 *g_799d18_g;
extern Bonus_45e2f0 g_5b0174;
extern short g_7f23d0;
extern short g_7f23d2;
extern int g_7f23d8;
extern int g_7f24e8;
extern int g_7f8afc;
Pool_45efb0 *FUN_46eef0();
int FUN_45e2f0(Bonus_45e2f0 *b);
void FUN_409f30();
float __fastcall FUN_4493a0(int);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a310(const Vec3_45efb0 *v);
void FUN_40a7d0(Vec3_45efb0 *, const Vec3_45efb0 *);
int FUN_4f6bd0(Seg_45efb0 *, char *);
void FUN_46ee60(unsigned char);
void FUN_487d60(int i, int value);
void FUN_424940(int id);
void FUN_40a010();

// NONMATCHING: car and pool pointers take swapped registers (edi/ebp)
void FUN_45efb0()
{
    Car_45efb0 *car;
    Pool_45efb0 *pool = FUN_46eef0();
    car = g_799d18_g;
    FUN_45e2f0(&g_5b0174);
    FUN_409f30();
    FUN_40a410(0.0f - car->yaw);
    FUN_40a440(-(FUN_4493a0(car->rz) * 9.58738019e-05f));
    FUN_40a3e0(-(FUN_4493a0(car->rx) * 9.58738019e-05f));
    FUN_40a410(-(FUN_4493a0(car->ry) * 9.58738019e-05f));
    FUN_40a310(&car->pos);
    for (unsigned char i = 0; i < 10; i++)
    {
        Gate_45efb0 *g = &pool->gates[i];
        if (g->t0 == 0x19a || g->t1 == 0x19a)
            continue;
        Seg_45efb0 seg;
        FUN_40a7d0(&seg.a, &g->seg.a);
        FUN_40a7d0(&seg.b, &g->seg.b);
        if (!FUN_4f6bd0(&seg, car->box))
            continue;
        FUN_46ee60(i);
        if (car->course == 9)
            FUN_487d60(1, 0x6003d);
        else if (rand() * 3.05185094e-05f >= 0.5f)
            FUN_487d60(1, 0x6003e);
        else
            FUN_487d60(1, 0x6003f);
        g_7f23d2++;
        if (g_7f23d2 > g_7f23d0)
        {
            FUN_424940(0x52);
            g_7f23d8 = 0xc3500;
        }
        else
            g_7f23d8 = (int)((float)g_7f23d2 / (float)g_7f23d0 * 800000.0f);
    }
    FUN_40a010();
    g_7f8afc = g_7f23d8 - g_7f24e8;
}

KEEP_FUNCTION(FUN_45efb0)

struct Ring_45f180
{
    int type;
    char pad4[0x28 - 4];
    Vec3_45efb0 pts[2];
    char pad40[0x4c - 0x40];
    int alive[2];
    char pad54[0x5c - 0x54];
};

struct Field_45f180
{
    Ring_45f180 rings[0x20];
};

extern short g_7f1cb8;
extern short g_7f1cba;
extern int g_7f1cc0;
Field_45f180 *FUN_46ef00();
void FUN_40efa0(Vec3_45efb0 *, const Vec3_45efb0 *, const Vec3_45efb0 *);

// NONMATCHING: final ratio compare uses swapped registers and branch sense
void FUN_45f180()
{
    Field_45f180 *field = FUN_46ef00();
    Car_45efb0 *car = g_799d18_g;
    int quiet = 0;
    switch (car->course)
    {
    case 2:
    case 3:
    case 5:
    case 8:
    case 9:
    case 12:
    case 15:
    case 17:
    case 18:
    case 24:
        quiet = 1;
        break;
    }
    FUN_45e2f0(&g_5b0174);
    Ring_45f180 *r = field->rings;
    for (int n = 0x20; n; n--, r++)
    {
        if (r->type == 0x19a)
            continue;
        for (int j = 0; j < 2; j++)
        {
            if (!r->alive[j])
                continue;
            Vec3_45efb0 d;
            FUN_40efa0(&d, &r->pts[j], &car->pos);
            if (!(d.x * d.x + d.z * d.z <= 16.0f))
                continue;
            r->alive[j] = 0;
            if (!quiet)
                FUN_487d60(1, 0x260003);
            if (++g_7f1cba > g_7f1cb8)
                FUN_424940(0x52);
        }
    }
    int v;
    if (g_7f1cb8 < g_7f1cba)
        v = 0xc3500;
    else
        v = (int)((float)g_7f1cba / (float)g_7f1cb8 * 800000.0f);
    g_7f1cc0 = v;
    g_7f8afc = v - g_7f24e8;
}

KEEP_FUNCTION(FUN_45f180)

extern Bonus_45e2f0 g_5b01a8;
extern Bonus_45e2f0 g_5b0190;
extern int g_7f2428;
extern int g_7f2988;
extern short g_7f1c50;
extern int g_7f1c4c;
extern int g_7f8b38;
extern int g_7f8b30;
extern int g_7f23dc;
int FUN_4f2b10();
int FUN_4f2b00();
void FUN_45bd30(int, int, int);

void FUN_45f3d0()
{
    Car_45efb0 *car = g_799d18_g;
    int pos = FUN_4f2b10() + FUN_4f2b00();
    FUN_45e2f0(g_7f2428 == 0x16 ? &g_5b01a8 : &g_5b0190);
    int s = (int)((float)(pos - g_7f2988) / (float)g_7f1c50 * 800000.0f);
    g_7f1c4c = s;
    g_7f8afc = s - g_7f24e8;
    if (g_7f8b38 != pos)
    {
        g_7f8b38 = pos;
        if (g_7f2428 == 0x16)
            FUN_424940(0xd8);
        FUN_424940(0x50);
        g_7f8b30 = 10;
        switch (g_7f23dc % 5)
        {
        case 0:
            FUN_45bd30(0xc6, 0x3c, 0);
            break;
        case 1:
            FUN_45bd30(0xc7, 0x3c, 0);
            break;
        case 2:
            FUN_45bd30(0xc8, 0x3c, 0);
            break;
        case 3:
            FUN_45bd30(0xc9, 0x3c, 0);
            break;
        case 4:
            FUN_45bd30(0xca, 0x3c, 0);
            break;
        }
        if (car->course == 9)
            FUN_487d60(1, 0x6003d);
        else if (rand() * 3.05185094e-05f >= 0.5f)
            FUN_487d60(1, 0x6003e);
        else if (g_7f2428 == 0x16)
            FUN_487d60(1, 0x6003d);
        else
            FUN_487d60(1, 0x6003f);
    }
    g_7f23dc++;
}

KEEP_FUNCTION(FUN_45f3d0)

extern Bonus_45e2f0 g_5b01c0;
extern short g_7f23bc;
extern short g_7f23be;
extern int g_7f23c0;
void FUN_487d90(int, int);
void FUN_487dd0(int);

// NONMATCHING: 3052 does the short subtraction with 32-bit loads
void FUN_45f540()
{
    Car_45efb0 *car = g_799d18_g;
    short base = g_7f23bc;
    int s = (int)((float)(car->line - base) / (float)(short)(g_7f23be - base) * 800000.0f);
    if (!FUN_45e2f0(&g_5b01c0))
    {
        FUN_487d90(1, 0);
        FUN_487dd0(1);
    }
    else
        FUN_45bd30(0x14f, 0x3c, 6);
    int best = g_7f23c0;
    if (s > best)
    {
        best = s;
        g_7f23c0 = best;
    }
    g_7f8afc = best - g_7f24e8;
}

KEEP_FUNCTION(FUN_45f540)

struct Slot_4626e0
{
    Car_45efb0 *car;
    char pad4[0x3c - 4];
};

extern Bonus_45e2f0 g_5b02ec;
extern Slot_4626e0 g_799d54[];
extern unsigned char g_79fb50[];
extern int g_7f1988;
extern short g_7f198c;
extern short g_7f198e;
extern int g_5b02e0[];
int FUN_44fe40();
int FUN_487df0(int i);

int FUN_44fe40_o();
// NONMATCHING: register allocation (slot/passed in ebx/ebp swapped, timer in eax)
void FUN_4626e0()
{
    Car_45efb0 *me = g_799d18_g;
    int quiet = 0;
    switch (me->course)
    {
    case 2:
    case 3:
    case 5:
    case 8:
    case 9:
    case 12:
    case 15:
    case 17:
    case 18:
    case 24:
        quiet = 1;
        break;
    }
    int passed = 0;
    FUN_45e2f0(&g_5b02ec);
    int timer = g_7f1988;
    int warned = 0;
    int behind = 0;
    Slot_4626e0 *slot = g_799d54;
    for (int i = 1; i < 0x18; i++, slot++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        if (!(slot->car->fc5c & 0x80000))
            continue;
        if (slot->car->line - me->line == 7)
        {
            if (timer >= 0x3c)
            {
                FUN_424940(g_5b02e0[FUN_44fe40_o() % 3]);
                timer = 0;
                g_7f1988 = 0;
            }
            warned = 1;
        }
        if (slot->car->overtaken && !slot->car->idle)
        {
            g_7f198c++;
            g_7f8afc = -g_7f24e8 - (int)((float)g_7f198c / (float)g_7f198e * -800000.0f);
            passed = 1;
        }
        else if (slot->car->line < me->line)
            behind = 1;
    }
    g_7f1988 = timer + 1;
    if (passed && !quiet)
    {
        FUN_487d60(1, 0x260007);
        return;
    }
    if (warned && FUN_487df0(1) && !quiet)
    {
        FUN_487d60(1, 0x60025);
        return;
    }
    if (behind && FUN_487df0(1))
        FUN_487d60(1, 0x250003);
}

KEEP_FUNCTION(FUN_4626e0)
