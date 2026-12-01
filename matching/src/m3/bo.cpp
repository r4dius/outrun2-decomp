// Game functions from 0x4b99e0 upwards (sixty-seventh batch).
#include "matching.h"

struct Row_m3bo
{
    float v;
    char pad4[0x48];
};

struct Car_m3bo
{
    char pad0[0x202];
    short steer;
    char pad204[0x2b4 - 0x204];
    Row_m3bo *rows;
};

struct Wheel_m3bo
{
    char pad0[0xb0];
    float slip;
    char padb4[0xcc - 0xb4];
    float fcc;
    float fd0;
};

struct Phys_m3bo
{
    char pad0[0x248];
    Wheel_m3bo *wheels[4];
};
float FUN_449390(float);
int FUN_453720(int);

void FUN_500580(Car_m3bo *c, Phys_m3bo *p)
{
    float s = 1.0f;
    int i;
    for (i = 0; i < 4; i++)
    {
        Wheel_m3bo *w = p->wheels[i];
        int h = i >> 1;
        float pos;
        float neg;
        float a;
        w->fcc = c->rows[h + 0x1a].v * s;
        s = 0.0f - s;
        float slip = w->slip;
        pos = slip;
        if (!(slip > 0.0f))
            pos = 0.0f;
        neg = 0.0f;
        if (!(slip > 0.0f))
            neg = slip;
        a = FUN_449390((float)c->steer) * (1.0f / 32512.0f);
        if (0.0f > a)
            a = 0.0f;
        else if (a > 1.0f)
            a = 1.0f;
        float g = 1.0f - (float)FUN_453720(1) * (1.0f / 255.0f);
        w->fd0 = c->rows[h + 0x1c].v + c->rows[h + 0x1e].v * pos - c->rows[h + 0x20].v * neg + c->rows[h + 0x24].v * g + c->rows[h + 0x22].v * a;
    }
}
KEEP_FUNCTION(FUN_500580)
