// flags: /O2 /Ob1 /Gy
#include "matching.h"
// x87 vector helpers.

struct Vec3_40f1f0
{
    float x;
    float y;
    float z;
};

static inline float lengthSq_40f1f0(const Vec3_40f1f0 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

static inline float dot_40f1f0(const Vec3_40f1f0 *a, const Vec3_40f1f0 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// Projection of a onto dir (zero when dir is degenerate).
void FUN_40f1f0(Vec3_40f1f0 *out, const Vec3_40f1f0 *a, const Vec3_40f1f0 *dir)
{
    if (lengthSq_40f1f0(dir) < 0.0001)
    {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return;
    }
    float t = dot_40f1f0(a, dir) / lengthSq_40f1f0(dir);
    out->x = t * dir->x;
    out->y = t * dir->y;
    out->z = t * dir->z;
}
KEEP_FUNCTION(FUN_40f1f0)
