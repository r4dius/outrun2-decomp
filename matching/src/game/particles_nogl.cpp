// flags: /O2 /Ob1 /Gy
// Particle slot table, compiled without whole program optimisation.
#include "matching.h"

struct ParticleEntry
{
    int a0;
    int pad[6];
    int a1c;
    char rest[0x7c - 0x20];
};
extern ParticleEntry g_95e030[][64];

int FUN_428880(int index)
{
    if (index < 0)
        return 0;
    int lo = index % 64;
    return g_95e030[(index - lo) / 64][lo].a1c;
}

int FUN_428900(int index)
{
    if (index < 0)
        return 0;
    int lo = index % 64;
    return g_95e030[(index - lo) / 64][lo].a0;
}

KEEP_FUNCTION(FUN_428880)
KEEP_FUNCTION(FUN_428900)

struct ParticleFull
{
    int a0;
    int a4;
    float f8;
    int ac;
    int pad10[3];
    int a1c;
    int a20;
    int a24;
    int a28;
    char rest[0x7c - 0x2c];
};
extern ParticleFull g_95e02c[][64];

void FUN_428730(int index, int v)
{
    if (index >= 0)
    {
        int lo = index % 64;
        g_95e02c[(index - lo) / 64][lo].a0 = v;
    }
}

void FUN_428770(int index, int v)
{
    if (index >= 0)
    {
        int lo = index % 64;
        g_95e02c[(index - lo) / 64][lo].ac = v;
    }
}

void FUN_428800(int index, int v)
{
    if (index >= 0)
    {
        int lo = index % 64;
        g_95e02c[(index - lo) / 64][lo].a1c = v;
    }
}

void FUN_4288c0(int index, int v)
{
    if (index >= 0)
    {
        int lo = index % 64;
        g_95e02c[(index - lo) / 64][lo].f8 = (float)v;
    }
}

void FUN_428940(int index, int v)
{
    if (index >= 0)
    {
        int lo = index % 64;
        g_95e02c[(index - lo) / 64][lo].a28 = v;
    }
}

float FUN_428840(int index)
{
    if (index < 0)
        return 0.0f;
    int lo = index % 64;
    return g_95e02c[(index - lo) / 64][lo].f8;
}

struct ParticleSlot
{
    int used;
    char rest[0x78];
};
extern ParticleSlot g_95e028[][64];
extern int g_956558[];
extern int g_956500[];

void FUN_4285a0(int index)
{
    if (index >= 0)
    {
        int lo = index % 64;
        int hi = (index - lo) / 64;
        g_95e028[hi][lo].used = 0;
        if (g_956558[hi] > 0)
            g_956558[hi]--;
        g_956500[hi] = lo;
    }
}
KEEP_FUNCTION(FUN_4285a0)
