// Game functions of the m3 share (ninetieth batch).
#include "matching.h"

struct Vec3_m3cl
{
    float x, y, z;
};

struct Car_m3cl
{
    char pad0[0x14];
    Vec3_m3cl pos;
    char pad20[0x5c - 0x20];
    int node;
    char pad60[4];
    short lap;
};

struct Zone_m3cl
{
    short first;
    short last;
    char pad4[0xc];
    float lo0;
    float lo1;
    float hi0;
    float hi1;
};

struct Pair_m3cl
{
    int id;
    float at;
};

void FUN_43d920(int *a, int *b, int *node, int);
void FUN_43d1d0(int, int, Vec3_m3cl *, Vec3_m3cl *, Vec3_m3cl *, Vec3_m3cl *);
void FUN_40efa0(Vec3_m3cl *, Vec3_m3cl *, Vec3_m3cl *);

struct Race_5056b0
{
    char pad0[0x7660];
    Car_m3cl *car;

    int FUN_5056b0(Zone_m3cl *z, Pair_m3cl *table, int count, int *out);
};

int Race_5056b0::FUN_5056b0(Zone_m3cl *z, Pair_m3cl *table, int count, int *out)
{
    Car_m3cl *c = car;
    int a;
    int b;
    Vec3_m3cl d;
    Vec3_m3cl p0;
    Vec3_m3cl p1;
    float t;
    float lo;
    float hi;
    if (c->lap < z->first || c->lap >= z->last)
        return 0;
    FUN_43d920(&a, &b, &c->node, -1);
    FUN_43d1d0(a, 0, &d, &d, &d, &p0);
    FUN_43d1d0(b, 0, &d, &d, &p1, &d);
    FUN_40efa0(&d, &p1, &p0);
    t = ((c->pos.x - p0.x) * d.x + (c->pos.y - p0.y) * d.y + (c->pos.z - p0.z) * d.z) / (d.x * d.x + d.y * d.y + d.z * d.z);
    if (!table)
    {
        lo = (z->lo1 - z->lo0) / (float)(z->last - z->first) * (float)(c->lap - z->first) + z->lo0;
        hi = (z->hi1 - z->hi0) / (float)(z->last - z->first) * (float)(c->lap - z->first) + z->hi0;
    }
    else
    {
        int i = c->lap - z->first;
        if (i >= count)
            i = count - 1;
        lo = table[i].at - 0.1f;
        hi = table[i].at + 0.1f;
        if (out)
            *out = table[i].id;
    }
    if (t > lo && hi > t)
        return 1;
    return 0;
}
KEEP_METHOD(int, Race_5056b0, FUN_5056b0, (Zone_m3cl *, Pair_m3cl *, int, int *))
