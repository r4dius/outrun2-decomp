// Game functions of the m3 share (seventy-ninth batch).
#include "matching.h"

struct Vec3_m3ca
{
    float x, y, z;
};

int FUN_43eb60(int mask, Vec3_m3ca *pos, int *hit, int, int *flags);

int FUN_518e10(Vec3_m3ca *p, int *outHit, int *outWall, int *outFlags)
{
    Vec3_m3ca v;
    int hit;
    int flags;
    int r;
    v = *p;
    r = FUN_43eb60(0x400, &v, &hit, 0, &flags);
    if (flags & 1)
    {
        v = *p;
        v.x += 0.001f;
        r = FUN_43eb60(0x400, &v, &hit, 0, &flags);
        if (flags & 1)
        {
            v = *p;
            v.z += 0.001f;
            r = FUN_43eb60(0x400, &v, &hit, 0, &flags);
            if (flags & 1)
            {
                v = *p;
                v.x += 0.001f;
                v.z += 0.001f;
                r = FUN_43eb60(0x400, &v, &hit, 0, &flags);
            }
        }
    }
    p->y = v.y;
    if (outHit)
        *outHit = hit;
    if (outFlags)
        *outFlags = flags;
    if (outWall && (flags & 0xf00002))
        *outWall = hit;
    return r;
}
KEEP_FUNCTION(FUN_518e10)
