// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Copies the rotation part of a matrix into the shader constant buffer.

extern float *g_89b564;

void FUN_40a190(float *m)
{
    float *d = g_89b564;
    *d++ = *m++;
    *d++ = *m++;
    *d++ = *m++;
    *d++ = 0;
    m++;
    *d++ = *m++;
    *d++ = *m++;
    *d++ = *m++;
    *d++ = 0;
    m++;
    *d++ = *m++;
    *d++ = *m++;
    *d++ = *m++;
    *d = 0;
}
KEEP_FUNCTION(FUN_40a190)
