// Game functions from 0x4b99e0 upwards (thirty-sixth batch).
#include "matching.h"
#include <stdlib.h>

struct Wheel_m3aj
{
    char pad0[0x34];
    float load;
    float weight;
};

struct Susp_m3aj
{
    float pos;
    float rate;
    char pad8[0xf4 - 8];
};

struct Car_518240
{
    char pad0[0x248];
    Wheel_m3aj *wheels[4];
    char pad258[0x28c - 0x258];
    Susp_m3aj susp[4];
};

struct Phys_518240
{
    char pad0[0x2b4];
    float *mass;
};

// NONMATCHING: operand order of the middle sum (EXE loads 0x380 first)
void FUN_518240(Phys_518240 *p, Car_518240 *c)
{
    float d = c->susp[0].pos + c->susp[3].pos - (c->susp[1].pos + c->susp[2].pos);
    c->susp[0].pos -= c->susp[0].rate / *p->mass * d;
    c->susp[1].pos += c->susp[1].rate / *p->mass * d;
    c->susp[2].pos += c->susp[2].rate / *p->mass * d;
    c->susp[3].pos -= c->susp[3].rate / *p->mass * d;
    if (0.0f > c->wheels[0]->load)
        c->wheels[0]->load = 0.0f;
    if (0.0f > c->wheels[1]->load)
        c->wheels[1]->load = 0.0f;
    if (0.0f > c->wheels[2]->load)
        c->wheels[2]->load = 0.0f;
    if (0.0f > c->wheels[3]->load)
        c->wheels[3]->load = 0.0f;
}
KEEP_FUNCTION(FUN_518240)

// NONMATCHING: EXE loads every term into a register and interleaves the two sums
void FUN_518120(Car_518240 *c)
{
    int i;
    float load = c->wheels[0]->load;
    float weight = c->wheels[0]->weight;
    for (i = 1; i < 4; i++)
    {
        load = c->wheels[i]->load + load;
        weight = c->wheels[i]->weight + weight;
    }
    float inv = 1.0f / weight;
    float excess = load - weight;
    for (i = 0; i < 4; i++)
    {
        c->wheels[i]->load -= c->wheels[i]->weight * inv * excess;
        if (0.0f > c->wheels[i]->load)
            c->wheels[i]->load = 0.0f;
    }
}

struct Car_4f2cd0
{
    char pad0[4];
    union
    {
        unsigned int flags;
        struct
        {
            unsigned int low : 16;
            unsigned int boost : 1;
        } bits;
    };
    char pad8[0x162 - 8];
    short angle;
    char pad164[0x244 - 0x164];
    unsigned int state;
    char pad248[0x2f0 - 0x248];
    unsigned int hit : 1;
    unsigned int spare : 1;
    unsigned int kind : 5;
    char pad2f4[0xe68 - 0x2f4];
    float speed;
};
extern Car_4f2cd0 *g_799d18;
extern int g_78026c;
extern int g_84df1c;
extern int g_84df20;
extern int g_84df24;
extern int g_84df28;
extern int g_84df2c;
extern int g_84df30;
extern int g_84df34;
int FUN_450130();

// NONMATCHING: EXE keeps g_84df34 in ecx for the whole function
void FUN_4f2cd0()
{
    Car_4f2cd0 *c = g_799d18;
    if (g_78026c != 0x10)
        return;
    if (FUN_450130() || (c->flags & 8))
    {
        g_84df1c = 0;
        g_84df20 = 0;
        g_84df24 = 0;
        g_84df28 = 0;
        g_84df2c = 0;
        g_84df30 = 0;
        g_84df34 = 0;
    }
    if (!(c->state & 2))
        g_84df28++;
    if ((c->flags & 0x80000) || c->hit)
    {
        switch (c->kind)
        {
        case 1:
            g_84df1c++;
            break;
        case 2:
        case 5:
        case 6:
        case 12:
        case 13:
            g_84df20++;
            break;
        }
    }
    if (c->bits.boost)
        g_84df2c++;
    if (c->flags & 0x20000)
        g_84df24++;
    if (c->flags & 0x400000)
        g_84df30++;
    if (c->speed > 0.18f && abs(c->angle) < 1500)
        g_84df34++;
}
KEEP_FUNCTION(FUN_4f2cd0)
