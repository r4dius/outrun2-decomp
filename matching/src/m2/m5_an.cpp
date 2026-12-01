// Game functions from 0x482f20 upwards (twenty-fourth batch).
#include "matching.h"
#include <math.h>

struct Vec3_40f480
{
    float x;
    float y;
    float z;
};
struct Vec3_m3bd;
struct Vec3_m3el;
struct Body_516f20;
struct Body_m3el;
struct Body_m3fk;

void FUN_40f050(Vec3_40f480 *, const Vec3_40f480 *, float);
float FUN_40f110(const Vec3_40f480 *);
int FUN_43eb60(int, Vec3_40f480 *, int *, int *, int *);
void FUN_43d1d0(int, int, Vec3_40f480 *, Vec3_40f480 *, Vec3_40f480 *, Vec3_40f480 *);
void FUN_502e20(float, float, Vec3_m3bd *, Vec3_m3bd *, Vec3_m3bd *, Vec3_m3bd *);
void FUN_40f3a0(Vec3_40f480 *, Vec3_40f480 *, Vec3_40f480 *, Vec3_40f480 *);
void FUN_516f20(Body_516f20 *, int, int);
Vec3_m3el *FUN_517d90(Body_m3el *, const Vec3_m3el *, const Vec3_m3el *, Vec3_m3el *);
void FUN_5170d0(Body_m3fk *);

struct Trio_4a92e0
{
    Vec3_40f480 a;
    Vec3_40f480 b;
    Vec3_40f480 c;
};

struct Body_4a9250
{
    int f0;
    char pad4[0x40 - 4];
    Vec3_40f480 f40;
    char pad4c[4];
    Vec3_40f480 f50;
    Vec3_40f480 f5c;
    char pad68[0x98 - 0x68];
    float f98;
};

struct Path_4abce0
{
    int n;
    char pad4[0x13c - 4];
    Vec3_40f480 pts[1];
};

int FUN_517770(Body_4a9250 *, Trio_4a92e0 *, Path_4abce0 *, int *);
int FUN_517a40(Body_4a9250 *, Trio_4a92e0 *, Path_4abce0 *, int, Vec3_40f480 *);

void FUN_4a9250(Body_4a9250 *o, unsigned int mask, int bits)
{
    FUN_40f050(&o->f50, &o->f50, 0.99f);
    FUN_40f050(&o->f5c, &o->f5c, 0.998f);
    unsigned int n = 0;
    for (; bits > 0; bits--)
    {
        n += mask & 1;
        mask >>= 1;
    }
    if (n > 2)
    {
        float lim = sqrtf(0.1f);
        if (FUN_40f110(&o->f50) < lim)
        {
            o->f50.x = 0.0f;
            o->f50.y = 0.0f;
            o->f50.z = 0.0f;
            o->f5c.x = 0.0f;
            o->f5c.y = 0.0f;
            o->f5c.z = 0.0f;
            o->f0 = 0;
        }
    }
}


int FUN_4a92e0(Trio_4a92e0 *out, Vec3_40f480 *pos)
{
    int c;
    int a;
    int b;
    Vec3_40f480 v[4];
    int r = FUN_43eb60(0x100, pos, &c, &b, &a);
    if (c == -1)
        return 0;
    FUN_43d1d0(c, r, &v[0], &v[1], &v[2], &v[3]);
    if (a & 0x10f4060)
    {
        FUN_502e20(pos->x, pos->z, (Vec3_m3bd *)&v[1], (Vec3_m3bd *)&v[0], (Vec3_m3bd *)&v[3], (Vec3_m3bd *)&v[2]);
        out->c = v[1];
        out->a = v[0];
        out->b = v[3];
        return 1;
    }
    FUN_40f3a0(&out->a, &v[0], &v[1], &v[2]);
    out->b = *pos;
    pos->y -= 0.01f;
    out->c = *pos;
    return 1;
}

extern float g_6817d0[][5];

struct Car_4abce0
{
    char pad0[0x5c];
    int f5c;
    char pad60[0x80 - 0x60];
    Body_4a9250 body;
    char padbody[0x170 - 0x80 - sizeof(Body_4a9250)];
    Path_4abce0 path;
    char padpath[0x3f0 - 0x170 - sizeof(Path_4abce0)];
    int f3f0;
};

void FUN_4abce0(Car_4abce0 *c)
{
    Vec3_40f480 a;
    Vec3_40f480 f;
    Trio_4a92e0 t;
    int k;
    Body_4a9250 *body = &c->body;
    Path_4abce0 *p = &c->path;
    f.x = 0.0f;
    f.y = g_6817d0[c->f5c][0] * body->f98 * (-9.80665f);
    f.z = 0.0f;
    a = body->f40;
    FUN_516f20((Body_516f20 *)body, (int)&f, (int)&a);
    a = p->pts[c->f3f0 % p->n];
    if (!FUN_4a92e0(&t, &a))
    {
        c->f3f0 = 900;
        return;
    }
    int r = FUN_517770(body, &t, p, &k);
    if (FUN_517a40(body, &t, p, r, &a))
    {
        FUN_517d90((Body_m3el *)body, (Vec3_m3el *)&t, (Vec3_m3el *)&a, (Vec3_m3el *)&f);
        if ((c->f5c == 0xd || c->f5c == 0x17) && f.y > 500.0f)
            f.y = 500.0f;
        FUN_516f20((Body_516f20 *)body, (int)&f, (int)&a);
    }
    FUN_5170d0((Body_m3fk *)body);
    FUN_4a9250(body, r, p->n);
}
KEEP_FUNCTION(FUN_4abce0)
