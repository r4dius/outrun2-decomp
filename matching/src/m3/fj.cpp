// Game functions of the m3 share (batch fj).
#include "matching.h"

struct Vec3_m3fj
{
    float x, y, z;
};

struct Axle_m3fj
{
    float height;
    char pad4[0x48];
};

struct Spec_m3fj
{
    char pad0[0xb48];
    Axle_m3fj axles[2];
};

struct Wheel_m3fj
{
    char pad0[4];
    float x;
    char pad8[4];
    float z;
    int hit;
    int flags;
    char pad18[0x10];
    float y;
    char pad2c[0x10];
    float ground;
};

struct Surface_m3fj
{
    Vec3_m3fj normal;
    Vec3_m3fj raised;
    Vec3_m3fj pos;
};

struct Body_m3fj
{
    char pad0[0x248];
    Wheel_m3fj *wheels[4];
    char pad258[0x628 - 0x258];
    Surface_m3fj surface;
};

struct Car_m3fj
{
    char pad0[0x5c];
    int seg;
    char pad60[4];
    short w64;
    char pad66[0x1c0 - 0x66];
    int lane;
    char pad1c4[0x230 - 0x1c4];
    int hit;
    char pad234[0x14];
    int flags;
    char pad24c[0x10];
    short w25c;
    char pad25e[0x294 - 0x25e];
    short w294;
    char pad296[0x2b4 - 0x296];
    Spec_m3fj *spec;
};

extern short *g_780228[];

void FUN_40a250(Vec3_m3fj *);
int FUN_518e10(Vec3_m3fj *, int *, int *, int *);
short FUN_43d440(unsigned int, int);
int FUN_43d920(int *, int *, int *, unsigned int);
short FUN_43d340(unsigned int, int);
void FUN_40a7d0(Vec3_m3fj *, const Vec3_m3fj *);
void FUN_40efa0(Vec3_m3fj *, const Vec3_m3fj *, const Vec3_m3fj *);
void FUN_40eff0(Vec3_m3fj *, const Vec3_m3fj *, const Vec3_m3fj *);
void FUN_40ef00(Vec3_m3fj *);

// NONMATCHING: stack layout: the EXE frame is 0x90 (one slot fewer), the wheel copy pointer shares the lane slot; code otherwise follows
void FUN_519500(Car_m3fj *car, Body_m3fj *body)
{
    Vec3_m3fj pos;
    Vec3_m3fj p;
    Vec3_m3fj w[4];
    Vec3_m3fj u;
    Vec3_m3fj v;
    Vec3_m3fj n;
    int lo;
    int hi;
    Surface_m3fj *s = &body->surface;
    FUN_40a250(&pos);
    p = pos;
    int seg = car->seg;
    int hit = car->hit;
    int lane = car->lane;
    int flags = car->flags;
    int r = FUN_518e10(&p, &hit, &lane, &flags);
    if (flags != 1)
    {
        pos = p;
        car->hit = hit;
        car->lane = lane;
        car->flags = flags;
        car->seg = r;
    }
    car->w64 = car->hit == -1 ? (short)0 : g_780228[car->seg][car->hit];
    if (car->lane == car->hit)
        car->w25c = FUN_43d440(car->seg, car->lane);
    else
    {
        if (car->seg != seg)
            car->lane = 0;
        int mid;
        if (FUN_43d920(&lo, &hi, &car->seg, car->lane) > 0)
            mid = (lo + hi) / 2;
        else
            mid = car->lane;
        short a = FUN_43d440(car->seg, car->hit);
        short b = FUN_43d440(car->seg, mid);
        car->w25c = (b & ~0xc00) | (a & 0xc00);
        if ((a & 0xc00) == (b & 0xc00))
            car->lane = mid;
    }
    s->pos = pos;
    unsigned int i;
    Vec3_m3fj *d = w;
    for (i = 0; i < 4; i++, d++)
    {
        Wheel_m3fj *wh = body->wheels[i];
        Vec3_m3fj t;
        t.x = wh->x;
        t.y = wh->y - car->spec->axles[i >> 1].height;
        t.z = wh->z;
        FUN_40a7d0(&t, &t);
        FUN_518e10(&t, &wh->hit, 0, &wh->flags);
        wh->ground = t.y;
        *d = t;
    }
    FUN_40efa0(&u, &w[0], &w[3]);
    FUN_40efa0(&v, &w[1], &w[2]);
    FUN_40eff0(&n, &v, &u);
    FUN_40ef00(&n);
    s->normal = n;
    s->raised.x = n.x * 0.01f + pos.x;
    s->raised.y = n.y * 0.01f + pos.y;
    s->raised.z = n.z * 0.01f + pos.z;
    car->w294 = FUN_43d340(car->lane, car->seg);
}
