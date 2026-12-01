#include "matching.h"
#include <stdlib.h>

struct Mat16
{
    float m[16];
};

struct ParticleSlot
{
    Mat16 matrix;
    char rest[0x7c - 0x40];
};

extern ParticleSlot g_95e058[][64];

void FUN_4287b0(int index, const Mat16 *m)
{
    if (index >= 0)
    {
        int lo = index % 64;
        g_95e058[(index - lo) / 64][lo].matrix = *m;
    }
}

struct RankEntry
{
    int v[4];
};

struct RankTable
{
    char pad[0x70c];
    RankEntry entries[1][5][10];
};

extern RankTable *g_63960c;

void FUN_452f70(const RankEntry *e, unsigned short a, unsigned short b, unsigned short c)
{
    g_63960c->entries[a][b][c] = *e;
}

void FUN_453120(RankEntry *e, unsigned short a, unsigned short b, unsigned short c)
{
    *e = g_63960c->entries[a][b][c];
}

KEEP_FUNCTION(FUN_4287b0)
KEEP_FUNCTION(FUN_452f70)
KEEP_FUNCTION(FUN_453120)
