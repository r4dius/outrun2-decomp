// Game functions from 0x482f20 upwards (nineteenth batch).
#include "matching.h"
#include <math.h>
#include <string.h>

struct Vec3_4a8ea0
{
    float x;
    float y;
    float z;
};

struct Shape_4a8ea0
{
    int type;
    Vec3_4a8ea0 v[26];
};
void FUN_409f30();
void FUN_40a410(float);
void FUN_40a7d0(Vec3_4a8ea0 *, Vec3_4a8ea0 *);
void FUN_40a010();

// NONMATCHING: functions.csv entry also holds the next function (split requested in move_m5.txt)
void FUN_4a8ea0(Shape_4a8ea0 *s, float r)
{
    s->type = 0x1a;
    s->v[0].x = r;
    s->v[0].y = 0.0f;
    s->v[0].z = 0.0f;
    s->v[1].y = 0.0f;
    s->v[1].z = 0.0f;
    s->v[1].x = -r;
    s->v[2].x = 0.0f;
    s->v[2].y = 0.0f;
    s->v[2].z = r;
    s->v[3].x = 0.0f;
    s->v[3].y = 0.0f;
    s->v[3].z = -r;
    s->v[4].x = 0.0f;
    s->v[4].y = r;
    s->v[4].z = 0.0f;
    s->v[5].x = 0.0f;
    s->v[5].y = -r;
    s->v[5].z = 0.0f;
    int i;
    for (i = 0; i < 4; i++)
    {
        float a = i * 1.5707964f + 0.7853982f;
        s->v[6 + i].y = 0.0f;
        s->v[6 + i].x = cosf(a) * r;
        s->v[6 + i].z = sinf(a) * r;
    }
    for (i = 0; i < 4; i++)
    {
        float a = i * 1.5707964f + 0.7853982f;
        s->v[10 + i].x = 0.0f;
        s->v[10 + i].y = sinf(a) * r;
        s->v[10 + i].z = cosf(a) * r;
    }
    for (i = 0; i < 4; i++)
    {
        float a = i * 1.5707964f + 0.7853982f;
        s->v[14 + i].z = 0.0f;
        s->v[14 + i].x = cosf(a) * r;
        s->v[14 + i].y = sinf(a) * r;
    }
    Vec3_4a8ea0 *p = &s->v[18];
    int n;
    for (n = 8; n; n--)
    {
        FUN_409f30();
        FUN_40a410(0.7853982f);
        FUN_40a7d0(p, p - 8);
        FUN_40a010();
        p++;
    }
}
KEEP_FUNCTION(FUN_4a8ea0)

void *FUN_440a60(int, int);

void FUN_4a9010()
{
    memset(FUN_440a60(0x410, 1), 0, 0x410);
}
KEEP_FUNCTION(FUN_4a9010)
