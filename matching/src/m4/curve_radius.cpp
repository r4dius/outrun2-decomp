#include "matching.h"
// Turning radius through three points on the ground plane.

struct Vec3_46f040
{
    float x;
    float y;
    float z;
};

float FUN_449380(float x);
float FUN_449390(float x);
extern const float g_599434;
extern const float g_5b4368;
extern const float g_5b436c;

float FUN_46f040(const Vec3_46f040 *a, const Vec3_46f040 *b, const Vec3_46f040 *c)
{
    float ux = c->x - a->x;
    float uz = c->z - a->z;
    float vx = a->x - b->x;
    float vz = a->z - b->z;
    float wx = c->x - b->x;
    float wz = c->z - b->z;
    float cross = wx * vz - wz * vx;
    float s = cross / (FUN_449380(vz * vz + vx * vx) * FUN_449380(wz * wz + wx * wx));
    if (FUN_449390(s) < g_599434)
    {
        if (s > 0.0f)
            return g_5b436c;
        return g_5b4368;
    }
    return FUN_449380(uz * uz + ux * ux) / s * 0.5f;
}
KEEP_FUNCTION(FUN_46f040)

float FUN_46f190(const Vec3_46f040 *a, const Vec3_46f040 *b, const Vec3_46f040 *c)
{
    float ux = c->x - a->x;
    float uz = c->z - a->z;
    float vx = a->x - b->x;
    float vz = a->z - b->z;
    float wx = c->x - b->x;
    float wz = c->z - b->z;
    float cross = wx * vz - wz * vx;
    float s = cross / (FUN_449380(vz * vz + vx * vx) * FUN_449380(wz * wz + wx * wx));
    if (FUN_449390(s) < g_599434)
        return g_5b436c;
    float r = FUN_449380(uz * uz + ux * ux) / s * 0.5f;
    if (FUN_449390(r) > g_5b436c)
        r = g_5b436c;
    return r;
}
KEEP_FUNCTION(FUN_46f190)

struct Key_479830
{
    int f0;
    int f4;
    int f8;
    int fc;
};

struct Pos_479830
{
    int f0;
    int f4;
    Vec3_46f040 pos;
    char pad14[0x50];
};

struct Car_479830
{
    char pad0[0x5c];
    Key_479830 key;
    char pad6c[0x158];
    float speed;
    char pad1c8[0x68];
    int lane;
    char pad234[0x920];
    float radius0;
    char padb58[0x5c];
    float radius;
    float bend0;
    float bend;
    char padbc0[0x74];
    char cooldown;
};

extern const float g_5b436c;
extern float g_6282b8;

short FUN_43d470(int i);
float FUN_46f2f0(float v);
Pos_479830 *FUN_43e570_s(Pos_479830 *out, Key_479830 *key, int lane);
int FUN_46fe70_s(Key_479830 *key, unsigned short step);

void FUN_479830(Car_479830 *c)
{
    if (c->cooldown > 0)
    {
        c->cooldown--;
        return;
    }
    if (c->cooldown == 1)
        return;
    short pos = *(short *)&c->key.f8;
    if (pos + 3 > (unsigned short)FUN_43d470(c->key.f0))
    {
        c->radius = g_5b436c;
        return;
    }
    unsigned short step = (unsigned short)(long)(c->speed * (double)g_6282b8);
    if (c->key.f0 == 1 && (pos < 10 || pos > 0xaa))
    {
        c->radius = g_5b436c;
        return;
    }
    if (step < 1)
        return;
    if (step == 1)
    {
        float r = c->radius0;
        c->radius = r;
        float b = FUN_46f2f0(r);
        c->bend0 = b;
        c->bend = b;
        return;
    }
    Key_479830 key = c->key;
    Pos_479830 tmp;
    if (!FUN_43e570_s(&tmp, &key, c->lane))
        return;
    Vec3_46f040 a = tmp.pos;
    if (!FUN_46fe70_s(&key, step))
        return;
    if (!FUN_43e570_s(&tmp, &key, c->lane))
        return;
    Vec3_46f040 b = tmp.pos;
    if (!FUN_46fe70_s(&key, step))
        return;
    if (!FUN_43e570_s(&tmp, &key, c->lane))
        return;
    Vec3_46f040 d = tmp.pos;
    c->radius = FUN_46f190(&a, &b, &d);
    c->bend0 = FUN_46f2f0(c->radius0);
    c->bend = FUN_46f2f0(c->radius);
    c->cooldown = 8;
}
KEEP_FUNCTION(FUN_479830)
