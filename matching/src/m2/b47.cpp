#include "matching.h"
#include <math.h>

struct Vec3_44a480
{
    float x, y, z;
};

void FUN_44a480(const Vec3_44a480 *dir, float *pitch, float *yaw)
{
    Vec3_44a480 v = *dir;
    if (1.1920929e-07f > fabs(v.x) && 1.1920929e-07f > fabs(v.z))
        v.z = 1.1920929e-07f;
    float h = (float)sqrt(v.z * v.z + v.x * v.x);
    if (1.1920929e-07f > h)
        h = 1.1920929e-07f;
    *yaw = (float)atan2(-v.x, -v.z);
    *pitch = (float)atan2(v.y, h);
}

KEEP_FUNCTION(FUN_44a480)
