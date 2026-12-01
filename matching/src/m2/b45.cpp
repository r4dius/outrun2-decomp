#include "matching.h"
#include <math.h>

struct Vec3_449940
{
    float x, y, z;
};

void FUN_40a7d0(Vec3_449940 *, const Vec3_449940 *);

float FUN_449940(float sx, float sy, const Vec3_449940 *p, Vec3_449940 *out)
{
    Vec3_449940 v;
    FUN_40a7d0(&v, p);
    if (1.1920929e-07f > fabs(v.z))
    {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
        return 0.0f;
    }
    float inv = 1.0f / (0.0f - v.z);
    out->x = v.x * (inv * sx);
    float r = inv * sy;
    out->y = v.y * r;
    out->z = v.z;
    return r;
}

KEEP_FUNCTION(FUN_449940)

