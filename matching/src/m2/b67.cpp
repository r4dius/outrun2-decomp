#include "matching.h"

struct Vec3_449640
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_449640
{
    float m[16];
};

void FUN_40a0d0(void *);
float FUN_40eeb0(void *v);
float FUN_449330(float y, float x);
float FUN_449370(float x);
float FUN_449390(float x);

// NONMATCHING: the two degenerate branches share their last atan2 call here (EXE keeps them apart, out in edi)
void FUN_449640(Vec3_449640 *out, Mat_449640 *m)
{
    Mat_449640 tmp;
    if (!m)
    {
        FUN_40a0d0(&tmp);
        m = &tmp;
    }
    FUN_40eeb0(&m->m[0]);
    FUN_40eeb0(&m->m[4]);
    FUN_40eeb0(&m->m[8]);
    if (FUN_449390(m->m[5]) > 0.0001f)
    {
        float c = FUN_449330(m->m[1], m->m[5]);
        out->z = c;
        out->x = FUN_449330(0.0f - m->m[9], m->m[5] / FUN_449370(c));
        if (1.5707964f >= FUN_449390(out->x))
            out->y = FUN_449330(m->m[8], m->m[10]);
        else
            out->y = FUN_449330(0.0f - m->m[8], 0.0f - m->m[10]);
    }
    else if (FUN_449390(m->m[1]) > 0.0001f)
    {
        out->z = 1.5707964f;
        out->x = FUN_449330(0.0f - m->m[9], m->m[1]);
        out->y = FUN_449330(0.0f - m->m[4], m->m[6]);
    }
    else
    {
        out->z = 0.0f;
        out->x = m->m[9] > 0.0f ? (-1.5707964f) : 1.5707964f;
        out->y = FUN_449330(0.0f - m->m[2], m->m[0]);
    }
}

KEEP_FUNCTION(FUN_449640)
