// Game functions of the m3 share (hundred-and-second batch).
#include "matching.h"

struct Vec3_m3cx
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_m3cx
{
    float m[4][4];
};

struct Bit_m3cx
{
    unsigned int v : 1;
};

struct Wheel_m3cx
{
    float height;
    char pad4[0x48];
};

struct Car_m3cx
{
    char pad0[0x2b4];
    Wheel_m3cx *wheels;
};

struct Flags_m3cx
{
    unsigned int air : 1;
    unsigned int rest : 31;
};

struct Point_m3cx
{
    Flags_m3cx flags;
    float x;
    char pad8[4];
    float z;
    char pad10[0x18];
    float y;
    float lift;
    char pad30[0xc];
    float floor;
    char pad40[0x30];
    Vec3_m3cx normal;
};

struct Body_m3cx
{
    char pad0[0x244];
    unsigned int b0 : 1;
    unsigned int noneAir : 1;
    unsigned int allAir : 1;
    unsigned int b3 : 4;
    unsigned int justAir : 1;
    unsigned int rest : 24;
    Point_m3cx *points[4];
    char pad258[0x628 - 0x258];
    Vec3_m3cx up;
};

void FUN_40a0d0(Mat_m3cx *m);
float FUN_40efd0(const Vec3_m3cx *a, const Vec3_m3cx *b);
void FUN_40a7d0(Vec3_m3cx *out, const Vec3_m3cx *v);

void FUN_518fa0(Car_m3cx *car, Body_m3cx *body)
{
    Vec3_m3cx up = body->up;
    Mat_m3cx m;
    Vec3_m3cx n;
    Bit_m3cx all;
    Bit_m3cx any;
    float d;
    FUN_40a0d0(&m);
    n.x = m.m[1][0];
    n.y = m.m[1][1];
    n.z = m.m[1][2];
    d = FUN_40efd0(&up, &n);
    all.v = 1;
    any.v = 0;
    for (int i = 0; i < 4; i++)
    {
        Point_m3cx *p = body->points[i];
        float h = car->wheels[(i >> 1) + 0x26].height;
        Vec3_m3cx v;
        Flags_m3cx f = p->flags;
        v.x = p->x;
        v.y = p->y - h;
        v.z = p->z;
        FUN_40a7d0(&v, &v);
        float floor = p->floor;
        if (floor >= v.y && d >= 0.0f)
        {
            f.air = 0;
            p->y += floor - v.y;
        }
        else
            f.air = 1;
        p->flags = f;
        p->lift = p->y - h;
        any.v |= f.air;
        all.v &= f.air;
        p->normal = up;
    }
    body->justAir = all.v & ~body->allAir;
    body->allAir = all.v;
    body->noneAir = ~any.v;
}
KEEP_FUNCTION(FUN_518fa0)
