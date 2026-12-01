#include "matching.h"
#include <math.h>

float *FUN_40a0d0(float *dst);

void FUN_519ce0(float *out, float *m)
{
    if (!m)
        m = FUN_40a0d0(0);
    if (fabs(m[10]) > 1e-08f)
    {
        float a = (float)atan(m[6] * (1.0f / m[10]));
        out[0] = a;
        out[1] = (float)atan2(-m[2], 1.0f / (float)cos(a) * m[10]);
        if (1.5707964f > fabs(out[1]))
            out[2] = (float)atan2(m[1], m[0]);
        else
            out[2] = (float)atan2(-m[1], -m[0]);
    }
    else if (fabs(m[6]) > 1e-08f)
    {
        out[0] = 1.5707964f;
        out[1] = (float)atan2(-m[2], m[6]);
        out[2] = (float)atan2(m[8], -m[9]);
    }
    else
    {
        out[0] = 0.0f;
        out[2] = (float)atan2(-m[4], m[5]);
        out[1] = m[2] > 0.0f ? -1.5707964f : 1.5707964f;
    }
}

KEEP_FUNCTION(FUN_519ce0)

float FUN_519c30(float a)
{
    if (fabs(a) > 62.831856f)
        a = (float)(int)(a * 0.63661975f) * 6.2831855f + a;
    else
    {
        while (-3.1415927f > a)
            a += 6.2831855f;
        while (a > 3.1415927f)
            a -= 6.2831855f;
    }
    if (a >= 3.1415827f || -3.1415827f >= a)
        a = 3.1415927f;
    return a;
}

KEEP_FUNCTION(FUN_519c30)
