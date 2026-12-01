// Game functions of the m3 share (batch el).
#include "matching.h"
#include <math.h>

struct Vec3_m3el
{
    float x, y, z;
};

static inline Vec3_m3el *Scale_m3el(Vec3_m3el *out, const Vec3_m3el *v, float s)
{
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
    return out;
}

static inline Vec3_m3el *Add_m3el(Vec3_m3el *out, const Vec3_m3el *a, const Vec3_m3el *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
    return out;
}

static inline Vec3_m3el *Sub_m3el(Vec3_m3el *out, const Vec3_m3el *a, const Vec3_m3el *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
    return out;
}

struct Body_m3el
{
    char pad[0x10];
    float world[16];
    char pad50[0x30];
    Vec3_m3el dir;
    Vec3_m3el vel;
    char pad98[0x20];
    float lift;
    float grip;
    char padc0[0x1c];
    float height;
};

extern float g_7162c4;

void FUN_409f90(void *);
void FUN_40a010();
void FUN_40a840(Vec3_m3el *, const Vec3_m3el *);
void FUN_40a820(Vec3_m3el *, const Vec3_m3el *);
float FUN_40f0e0(const Vec3_m3el *);
void FUN_40eff0(Vec3_m3el *, const Vec3_m3el *, const Vec3_m3el *);
void FUN_40ef00(Vec3_m3el *);
void FUN_40ef10(Vec3_m3el *, const Vec3_m3el *);
float FUN_40efd0(const Vec3_m3el *, const Vec3_m3el *);

// NONMATCHING: frame is 4 bytes smaller: the EXE keeps the scale and the dot result in a local, we reuse dead argument slots; q loads hoisted above the limit test
Vec3_m3el *FUN_517d90(Body_m3el *b, const Vec3_m3el *up, const Vec3_m3el *pos, Vec3_m3el *out)
{
    Vec3_m3el p;
    Vec3_m3el c;
    Vec3_m3el q;
    float s;
    FUN_409f90(b->world);
    FUN_40a840(&p, pos);
    p.y += b->height;
    float len = FUN_40f0e0(&p);
    float dirLen = FUN_40f0e0(&b->dir);
    if (len < 0.0001f || dirLen < 0.0001f)
    {
        c.x = 0.0f;
        c.y = 0.0f;
        c.z = 0.0f;
    }
    else
    {
        float r = dirLen / len * 0.6f;
        FUN_40eff0(&c, &b->dir, &p);
        FUN_40ef00(&c);
        c.x *= r;
        c.y *= r;
        c.z *= r;
        FUN_40a820(&c, &c);
    }
    FUN_40a010();
    FUN_40ef10(&c, &b->vel);
    float k = 0.6f / g_7162c4;
    c.x *= k;
    c.y *= k;
    c.z *= k;
    s = -FUN_40efd0(up, &c);
    q.x = 0.0f - (up->x * s + c.x);
    q.y = 0.0f - (up->y * s + c.y);
    q.z = 0.0f - (up->z * s + c.z);
    float qLen = FUN_40f0e0(&q);
    float limit = (float)fabs(s) * b->grip;
    if (qLen > limit)
    {
        float t = limit / qLen;
        Scale_m3el(&q, &q, t);
    }
    float f = (b->lift + 1.0f) * s;
    Vec3_m3el t;
    Scale_m3el(&t, up, f);
    return Add_m3el(out, &t, &q);
}
KEEP_FUNCTION(FUN_517d90)
