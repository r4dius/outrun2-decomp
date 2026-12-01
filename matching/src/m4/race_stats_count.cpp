#include "matching.h"
#include <stdlib.h>
// Coast 2 Coast mission statistics: per-frame counters of the player's
// driving (drifts, near misses, collisions, airtime).

struct Car_44ede0
{
    char pad0[0x4];
    unsigned int flags;
    char pad8[0x8];
    unsigned char grid;
    char pad11[0x3d];
    short s4e;
    char pad50[0xc];
    int track;
    char pad60[0x4];
    short seg;
    char pad66[0x2];
    int key;
    char pad6c[0xf6];
    short s162;
    char pad164[0x28];
    short s18c;
    char pad18e[0x66];
    unsigned int speedUnits;
    float f1f8;
    char pad1fc[0x48];
    unsigned int f244;
    char pad248[0x4];
    unsigned int f24c;
    unsigned int f250;
    unsigned int f254;
    unsigned int f258;
    char pad25c[0x10];
    float f26c;
    char pad270[0x38];
    unsigned int f2a8;
    char pad2ac[0x44];
    unsigned int f2f0;
    char pad2f4[0x860];
    float fb54;
    char padb58[0x310];
    float fe68;
    char pade6c[0x1a0];
    unsigned char b100c;
    char pad100d[0xe];
    unsigned char b101b;
};

struct Slot_44ede0
{
    Car_44ede0 *car;
    char pad4[0x38];
};

struct Target_44ede0
{
    char pad0[0x2c];
    int a;
    int b;
};

struct Info_44ede0
{
    char pad0[0x7c];
    short w7c;
};

struct Obj_44ede0
{
    char pad0[0x14];
    Info_44ede0 *info;
};

extern Slot_44ede0 g_799d18[];
extern int g_78026c;
extern int g_780258;
extern char g_7d33d0;
extern Target_44ede0 *g_7d3188;
extern int g_7d3074;
extern int g_7d3078;
extern int g_7d307c;
extern int g_7d3080;
extern int g_7d3084;
extern int g_7d3088;
extern int g_7d308c;
extern int g_7d3090;
extern int g_7d3094;
extern int g_7d3098;
extern int g_7d309c;
extern int g_7d30a4;
extern const float g_636bbc;

unsigned int FUN_450130();
void FUN_44ba00();
int FUN_4556f0();
unsigned char FUN_455bd0(int i);
int FUN_44c940(int key);
Obj_44ede0 *FUN_44c8d0(int key);
float FUN_449390(float x);

void FUN_44ede0()
{
    Car_44ede0 *car = g_799d18[0].car;
    unsigned int yaw = abs(car->s4e);
    int sliding;
    if (car->speedUnits >= 100 && yaw > 0x1800 && yaw < 0x4000)
        sliding = 1;
    else
        sliding = 0;
    if (FUN_450130())
        FUN_44ba00();
    if (g_78026c != 16)
        return;
    if (car->flags & 8)
        return;
    if (!FUN_4556f0())
    {
        car->b101b = car->b100c;
        car->b100c = FUN_455bd0(car->grid);
    }
    if (g_780258 == 3 || g_780258 == 4)
    {
        FUN_44c940(car->key);
        if (!g_7d33d0)
        {
            if (g_7d3188->a == -1 && g_7d3188->b == -1)
                g_7d33d0 = 1;
            else
            {
                if (g_7d3074 || g_7d3078)
                    car->b100c |= 1;
                if ((car->f244 & 0x9c) || g_7d3080 || g_7d307c)
                    car->b100c |= 2;
            }
        }
    }
    if (car->track)
        return;
    Obj_44ede0 *o = FUN_44c8d0(car->key);
    short v = o ? o->info->w7c : 0;
    g_7d3094 = v;
    if (car->key == 0 && car->seg < 0xa0)
        g_7d3094 -= 0xa0;
    else
    {
        if (g_7d308c > car->f1f8)
            g_7d308c = (int)car->f1f8;
        if (FUN_449390(car->fb54) < g_636bbc && car->seg > car->s18c)
            g_7d3098++;
        if (!sliding && (car->f244 & 0x9c) && car->seg > car->s18c)
            g_7d3088++;
    }
    g_7d309c = car->seg - car->s18c;
    if ((car->flags & 0x80000) || (car->f2f0 & 1))
    {
        switch ((car->f2f0 >> 2) & 0x1f)
        {
        case 1:
            g_7d3074++;
            break;
        case 2:
        case 5:
        case 6:
        case 12:
        case 13:
            g_7d3078++;
            break;
        }
    }
    if (((unsigned char *)&car->flags)[2] & 1)
        g_7d3080++;
    if (car->flags & 0x20000)
        g_7d307c++;
    if (car->flags & 0x400000)
        g_7d3084++;
    if (FUN_449390(car->fb54) < g_636bbc && !(car->flags & 0x80000) &&
        ((car->f24c | car->f250 | car->f254 | car->f258) & 0x2003b00) && !(car->f2a8 & 0x10f407c))
    {
        if ((car->fb54 > 0.0f && car->f26c > 0.0f) || (0.0f > car->fb54 && 0.0f > car->f26c))
            g_7d3090++;
    }
    if (car->fe68 > 0.18f && abs(car->s162) < 1500)
        g_7d30a4++;
}
KEEP_FUNCTION(FUN_44ede0)
