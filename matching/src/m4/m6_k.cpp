// Race results: drift rank, lap records and bonus counters.
#include "matching.h"
#include <math.h>

struct Car_46d180
{
    char pad0[0x160];
    short heading;
};

struct Target_46d180
{
    int f0;
    float angle;
};

float __fastcall FUN_4493a0(int v);
float FUN_449470(float a);
float FUN_449360(float x);

char FUN_46d180(Car_46d180 *c, Target_46d180 *t)
{
    float d = FUN_449360((float)fabs(FUN_449470(FUN_4493a0(c->heading) * 9.58738019107841e-05f - t->angle)));
    if (0.130526185f >= d)
        return 6;
    if (0.258819044f >= d)
        return 5;
    if (0.382683426f >= d)
        return 4;
    if (0.5f >= d)
        return 3;
    if (0.60876143f >= d)
        return 2;
    if (0.707106769f >= d)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_46d180)

struct Vec3_45d830
{
    float x;
    float y;
    float z;
};

struct Car_45d830
{
    char pad0[0x5c];
    char pos[0x1c4 - 0x5c];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    unsigned int kmh;
    char pad1f8[0xb58 - 0x1f8];
    int fb58;
    char padb5c[0xc5c - 0xb5c];
    unsigned int flags;
};

struct Slot_799b38
{
    Car_45d830 *car;
    char pad[0x38];
};

extern int g_680ad8;
extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Slot_799b38 g_799b38_slots[];
extern int g_7f250c;
void FUN_470240(void *pos, int a, Vec3_45d830 *dir, Vec3_45d830 *side, float *speed);

// NONMATCHING: ours issues the fld/fmul for kmh before storing speed; the EXE stores speed first
void FUN_45d830()
{
    int i;
    for (i = 0; i < g_680ad8; i++)
    {
        int idx = g_680ad4 + i + 8;
        if ((g_79fb48[idx] & 3) == 2)
        {
            Car_45d830 *c = g_799b38_slots[idx].car;
            if (c->flags & 0x40000)
            {
                float speed;
                Vec3_45d830 side;
                Vec3_45d830 dir;
                FUN_470240(c->pos, 0, &dir, &side, &speed);
                c->speed = speed;
                c->kmh = (unsigned int)(speed * 216.72f);
                c->fb58 = 0;
            }
        }
    }
    g_7f250c = 1;
}

struct Bonus_45e2f0;
struct Car_4617a0
{
    char pad0[0x5c];
    int kind;
    char pad60[0x1c];
    int f7c;
    int f80;
};

struct Slot_79a2b8
{
    Car_4617a0 *car;
    char pad[0x38];
};

extern Bonus_45e2f0 g_5b0174_bonus[];
extern Slot_79a2b8 g_79a2b8_slots[276];
extern unsigned char g_79fb68[];
extern signed char g_7f1ca0;
extern signed char g_7f1ca1;
extern signed char g_7f1ca3;
extern int g_7f24e8;
extern int g_7f8afc;
int FUN_45e2f0(Bonus_45e2f0 *b);
void FUN_487d90(int i, int v);
void FUN_487dd0(int i);

// NONMATCHING: register choice in the final score expression (g_7f24e8 in ecx in the EXE)
void FUN_4617a0()
{
    int i;
    FUN_45e2f0(g_5b0174_bonus);
    for (i = 0; i < 276; i++)
    {
        if ((g_79fb68[i] & 3) == 2)
        {
            Car_4617a0 *c = g_79a2b8_slots[i].car;
            if (c->f7c && c->f80 == 8)
            {
                switch (c->kind)
                {
                case 10:
                    g_7f1ca3++;
                    break;
                case 0x39:
                    g_7f1ca1++;
                    break;
                }
                FUN_487d90(1, 4);
                FUN_487dd0(1);
            }
        }
    }
    g_7f8afc = (int)((800000.0f / (float)g_7f1ca0) * (float)(g_7f1ca3 + g_7f1ca1)) - g_7f24e8;
}

struct Times_4f0030
{
    char pad0[0xe];
    short lap[7];
    short best[7];
    char rest[0x1c];
};

struct Car_45f310
{
    char pad0[0x5c];
    char pos[4];
};

extern Car_45f310 *g_799d18_r;
extern short g_7f1c48;
extern short g_7f1c4a;
extern short g_7f1c50;
extern short g_7f1c52;
extern int g_7f2988;
extern int g_7f8b38;
extern int g_7f1978;
extern int g_7f1c3c;
extern int g_7f1c4c;
extern int g_7f2428;
extern Times_4f0030 g_7f23e0_times[1];
int FUN_4f2b10_s();
int FUN_4f2b00_s();
Times_4f0030 *FUN_4f0030(void *src, int i);
void FUN_4ef870(Times_4f0030 *t);

// NONMATCHING: store scheduling of the four short parameters differs
void FUN_45f310(short a, short b, short c, short d)
{
    Car_45f310 *car = g_799d18_r;
    int t = FUN_4f2b10_s();
    t += FUN_4f2b00_s();
    g_7f1c48 = a;
    g_7f1c4a = b;
    g_7f1c50 = c;
    g_7f1c52 = d;
    g_7f2988 = t;
    g_7f8b38 = t;
    g_7f1978 = 0;
    g_7f8afc = 0;
    g_7f1c3c = 0;
    g_7f1c4c = 0;
    if (g_7f2428 == 0x16)
    {
        int i;
        g_7f23e0_times[0] = *FUN_4f0030(car->pos, 0);
        for (i = 0; i < 7; i++)
            g_7f23e0_times[0].lap[i] = 300;
        FUN_4ef870(g_7f23e0_times);
    }
}
KEEP_FUNCTION(FUN_45f310)
