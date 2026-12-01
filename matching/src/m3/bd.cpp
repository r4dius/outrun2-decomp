// Game functions from 0x4b99e0 upwards (fifty-sixth batch).
#include "matching.h"

struct Vec3_m3bd
{
    float x;
    float y;
    float z;
};
extern float g_62806c;
float FUN_449380(float);

// NONMATCHING: the EXE stores the sqrt result and divides with SSE; ours divides on the x87 stack.
void FUN_502e20(float s, float t, Vec3_m3bd *a, Vec3_m3bd *b, Vec3_m3bd *c, Vec3_m3bd *d)
{
    float cz = c->z + d->z;
    float cx = c->x + d->x;
    float az = a->z + b->z;
    float ax = a->x + b->x;
    float e1 = (cz - az) * s;
    float e2 = (cx - ax) * t;
    if (e2 - e1 + (cz * ax - az * cx) * 0.5f >= 0.0f)
    {
        *d = *b;
        *a = *c;
    }
    b->x = a->x - d->x;
    b->y = a->y - d->y;
    b->z = a->z - d->z;
    float inv = g_62806c / FUN_449380(b->z * b->z + b->x * b->x);
    float z = b->z;
    b->z = b->x * inv;
    b->y = 0.0f;
    b->x = 0.0f - inv * z;
    c->x = b->x * 0.01f + a->x;
    c->y = b->y;
    c->z = b->z * 0.01f + a->z;
}
KEEP_FUNCTION(FUN_502e20)
