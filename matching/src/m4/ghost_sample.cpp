#include "matching.h"
#include <math.h>
// Ghost car playback: finds the two recorded samples around the given time,
// rebuilds their positions from the course line (with the recorded lateral
// offset) and interpolates position, velocity and heading between them.

struct Vec3_40f480
{
    float x;
    float y;
    float z;
};

struct Spot_470240
{
    int block;
    int f4;
    short line;
    signed char side;
    char padb;
    int fc;
};

struct Obj_458410;
struct Packed_46ffc0;
struct D3DXVECTOR3;
struct Vec3_449800;

struct Out_46ffc0
{
    float x, y, z, w;
    int f10;
};

struct Sample_4593f0
{
    int time;
    float dist;
    float offset;
    Spot_470240 spot;
    short f1c;
    char pad1e[0x2];
};

struct Ghost_4593f0
{
    char pad0[0x638];
    int head;
    Sample_4593f0 samples[15];
};

void *FUN_470210(int kind, int, int b);
void FUN_46ffc0(Packed_46ffc0 *p, Out_46ffc0 *out);
int FUN_46fe70(Spot_470240 *spot, short step);
int FUN_458410(const Obj_458410 *o);
void FUN_456290(int select, D3DXVECTOR3 *value);
int FUN_44bdd0();
int FUN_44be00();
int FUN_450560(int i);
void *FUN_44bea0();
void *FUN_44bec0();
void FUN_409f90(const void *m);
void FUN_40a7d0(Out_46ffc0 *out, const Out_46ffc0 *v);
void FUN_40a010();
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_449800(Vec3_449800 *out, const Vec3_449800 *v);
int FUN_43eb60_s(int mode, Vec3_40f480 *pos, int *segment, int *a, int *hit);
short FUN_401810(int a, int b);

static __forceinline bool Valid_4593f0(const Spot_470240 *s)
{
    int cur;
    if (!s->block)
        cur = FUN_44bdd0();
    else
        cur = FUN_450560(FUN_44be00());
    return s->fc == cur;
}

static __forceinline void Point_4593f0(void *line, const Spot_470240 *s, Out_46ffc0 *out)
{
    FUN_46ffc0((Packed_46ffc0 *)((short *)line + 2 + s->line * 3), out);
}

static __forceinline void ToWorld_4593f0(int select, Out_46ffc0 *v)
{
    if (select == 0)
        FUN_409f90(FUN_44bea0());
    else
        FUN_409f90(FUN_44bec0());
    FUN_40a7d0(v, v);
    FUN_40a010();
}

// NONMATCHING: 0.61: frame is 8 bytes smaller (our build shares the spot copy's slot with the second point) and the x87/SSE scheduling of the length computations differs
int FUN_4593f0(Vec3_40f480 *pos, Vec3_40f480 *vel, Vec3_449800 *dir, Spot_470240 *spotOut, short *f1cOut,
               Ghost_4593f0 *g, int time)
{
    Out_46ffc0 v1;
    Out_46ffc0 v0;
    Spot_470240 spot;
    Vec3_40f480 b;
    Vec3_40f480 a;
    Vec3_40f480 d;
    int ga;
    int hit;
    int segment;
    int prev;
    float len;
    float zz;
    float xx;
    float flat;
    int start = g->head;
    int i = start;
    int n;
    for (n = 0; n < 15; n++)
    {
        if (g->samples[i].time > time)
            break;
        i = (i + 1) % 15;
    }
    if (n == 15)
        i = (start + 14) % n;
    prev = (i + 14) % 15;
    spot = g->samples[prev].spot;
    if (!Valid_4593f0(&spot))
        return 0;
    void *line = FUN_470210(spot.block, 0, spot.side);
    if (*(short *)line != 0x4f53)
        return 0;
    Point_4593f0(line, &spot, &v0);
    ToWorld_4593f0(spot.f4, &v0);
    if (!FUN_46fe70(&spot, 1))
        return 0;
    if (!Valid_4593f0(&spot))
        return 0;
    line = FUN_470210(spot.block, 0, spot.side);
    if (*(short *)line != 0x4f53)
        return 0;
    Point_4593f0(line, &spot, &v1);
    ToWorld_4593f0(spot.f4, &v1);
    d.x = v1.x - v0.x;
    d.y = v1.y - v0.y;
    d.z = v1.z - v0.z;
    zz = d.z * d.z;
    xx = d.x * d.x;
    len = (float)sqrt((double)d.y * d.y + xx + zz);
    flat = (float)sqrt(xx + zz);
    float t = g->samples[prev].dist / len;
    a.x = t * d.x + v0.x;
    a.y = t * d.y + v0.y;
    a.z = t * d.z + v0.z;
    float inv = 1.0f / flat;
    a.x += inv * d.z * g->samples[prev].offset;
    a.z -= inv * d.x * g->samples[prev].offset;
    if (g->samples[prev].spot.line != g->samples[i].spot.line)
    {
        spot = g->samples[i].spot;
        if (!FUN_458410((Obj_458410 *)&spot))
            return 0;
        line = FUN_470210(spot.block, 0, spot.side);
        if (*(short *)line != 0x4f53)
            return 0;
        Point_4593f0(line, &spot, &v0);
        FUN_456290(spot.f4, (D3DXVECTOR3 *)&v0);
        if (!FUN_46fe70(&spot, 1))
            return 0;
        if (!FUN_458410((Obj_458410 *)&spot))
            return 0;
        line = FUN_470210(spot.block, 0, spot.side);
        if (*(short *)line != 0x4f53)
            return 0;
        Point_4593f0(line, &spot, &v1);
        FUN_456290(spot.f4, (D3DXVECTOR3 *)&v1);
        d.x = v1.x - v0.x;
        d.y = v1.y - v0.y;
        d.z = v1.z - v0.z;
        zz = d.z * d.z;
        xx = d.x * d.x;
        len = (float)sqrt((double)d.y * d.y + xx + zz);
        flat = (float)sqrt(xx + zz);
    }
    t = g->samples[i].dist / len;
    b.x = t * d.x + v0.x;
    b.y = t * d.y + v0.y;
    b.z = t * d.z + v0.z;
    inv = 1.0f / flat;
    b.x += g->samples[i].offset * inv * d.z;
    b.z -= g->samples[i].offset * inv * d.x;
    float f = (float)(time - g->samples[prev].time) / (float)(g->samples[i].time - g->samples[prev].time);
    pos->x = (b.x - a.x) * f + a.x;
    pos->y = (b.y - a.y) * f + a.y;
    pos->z = (b.z - a.z) * f + a.z;
    float f0 = (float)(time - g->samples[prev].time - 1) / (float)(g->samples[i].time - g->samples[prev].time);
    float step = f - f0;
    vel->x = (b.x - a.x) * step;
    vel->y = (b.y - a.y) * step;
    vel->z = (b.z - a.z) * step;
    FUN_40efa0(&d, &a, &b);
    FUN_449800(dir, (Vec3_449800 *)&d);
    *spotOut = g->samples[i].spot;
    *f1cOut = g->samples[i].f1c;
    int block = FUN_43eb60_s(0x400, pos, &segment, &ga, &hit);
    if (segment != -1)
    {
        spotOut->block = block;
        spotOut->line = FUN_401810(block, segment);
    }
    return 1;
}
KEEP_FUNCTION(FUN_4593f0)
