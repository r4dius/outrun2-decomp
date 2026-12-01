// Game functions of the m3 share (hundred-and-twenty-fourth batch).
#include "matching.h"

struct Vec3_m3ca
{
    float x, y, z;
};

struct Car_m3dt
{
    char pad0[0x5c];
    int ground;
    char pad60[4];
    short lap;
    char pad66[0x1c0 - 0x66];
    int node;
    char pad1c4[0x230 - 0x1c4];
    int hit;
    char pad234[0x25c - 0x234];
    short w25c;
    char pad25e[0x294 - 0x25e];
    short w294;
};

struct Body_m3dt
{
    char pad0[0x40];
    Vec3_m3ca pos;
    char pad4c[0x628 - 0x4c];
    Vec3_m3ca normal;
    Vec3_m3ca probe;
    Vec3_m3ca ground;
};

int FUN_518e10(Vec3_m3ca *p, int *outHit, int *outWall, int *outFlags);
void FUN_40ef00(Vec3_m3ca *);
short FUN_43d340(int, int);

// NONMATCHING: scheduling: EXE computes the three probe components before storing them and pushes one zero argument later
void FUN_519300(Car_m3dt *car, Body_m3dt *b)
{
    Vec3_m3ca v = b->pos;
    Vec3_m3ca n;
    float h0;
    float h1;
    v.x = b->pos.x;
    v.y = b->pos.y;
    v.z = b->pos.z;
    car->ground = FUN_518e10(&v, &car->hit, &car->node, 0);
    car->w25c = 0;
    car->lap = 0;
    b->ground.x = v.x;
    b->ground.y = v.y;
    b->ground.z = v.z;
    h0 = v.y * 0.5f;
    v.x = b->pos.x + 0.5f;
    v.y = b->pos.y;
    v.z = b->pos.z;
    FUN_518e10(&v, 0, 0, 0);
    h1 = v.y * 0.5f;
    v.x = b->pos.x;
    v.y = b->pos.y;
    v.z = b->pos.z + 0.5f;
    FUN_518e10(&v, 0, 0, 0);
    n.x = h0 - h1;
    n.y = 0.25f;
    n.z = h0 - v.y * 0.5f;
    FUN_40ef00(&n);
    b->normal.x = n.x;
    b->normal.y = n.y;
    b->normal.z = n.z;
    b->probe.x = n.x * 0.01f + b->ground.x;
    b->probe.y = n.y * 0.01f + b->ground.x;
    b->probe.z = n.z * 0.01f + b->ground.x;
    car->w294 = FUN_43d340(car->node, car->ground);
}
KEEP_FUNCTION(FUN_519300)
