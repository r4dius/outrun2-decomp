// Game functions of the m3 share (eightieth batch).
#include "matching.h"

struct Vec3_m3cb
{
    float x, y, z;
};

struct Wheel_m3cb
{
    float height;
    char pad4[0x48];
};

struct Car_m3cb
{
    char pad0[0x2b4];
    Wheel_m3cb *wheels;
};

struct Point_m3cb
{
    int f0;
    Vec3_m3cb pos;
};

struct Body_m3cb
{
    char pad0[0x40];
    Vec3_m3cb pos;
    char pad4c[0x248 - 0x4c];
    Point_m3cb *points[4];
    char pad258[0x628 - 0x258];
    Vec3_m3cb up;
    char pad634[0x640 - 0x634];
    Vec3_m3cb normal;
};

void FUN_40a7d0(Vec3_m3cb *out, const Vec3_m3cb *v);
void FUN_40ef70(Vec3_m3cb *v, const Vec3_m3cb *n);
float FUN_40efd0(const Vec3_m3cb *a, const Vec3_m3cb *b);
void FUN_40a270(const Vec3_m3cb *v);

void FUN_519170(Car_m3cb *car, Body_m3cb *body)
{
    Vec3_m3cb up = body->up;
    Vec3_m3cb normal = body->normal;
    float best = 0.0f;
    Vec3_m3cb v;
    for (unsigned int i = 0; i < 4; i++)
    {
        Point_m3cb *src = body->points[i];
        v = src->pos;
        v.y -= car->wheels[(i >> 1) + 0x26].height + car->wheels[(i >> 1) + 0x10].height;
        FUN_40a7d0(&v, &v);
        FUN_40ef70(&v, &normal);
        float d = -FUN_40efd0(&v, &up);
        if (0.0f > d)
            d = 0.0f;
        if (d > best)
            best = d;
    }
    Vec3_m3cb p = body->pos;
    p.x += up.x * best;
    p.y += up.y * best;
    p.z += up.z * best;
    body->pos = p;
    FUN_40a270(&p);
}
KEEP_FUNCTION(FUN_519170)
