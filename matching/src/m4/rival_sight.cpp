#include "matching.h"
// Line-of-sight test from the camera to a car: probes the ground between
// them and reports when the road hides the car.

struct Vec3_4ba0e0
{
    float x;
    float y;
    float z;
};

struct Camera_4ba0e0
{
    char pad0[0xd4];
    Vec3_4ba0e0 eye;
};

struct Car_4ba0e0
{
    char pad0[0x14];
    Vec3_4ba0e0 pos;
};

extern Camera_4ba0e0 *g_79f574;
extern const float g_5afd30;

float FUN_40f140(Vec3_4ba0e0 *a, Vec3_4ba0e0 *b);
void FUN_40efa0(Vec3_4ba0e0 *out, const Vec3_4ba0e0 *a, const Vec3_4ba0e0 *b);
void FUN_40f080(Vec3_4ba0e0 *out, const Vec3_4ba0e0 *v, float s);
void FUN_40ef40(Vec3_4ba0e0 *out, const Vec3_4ba0e0 *a, const Vec3_4ba0e0 *b);
void FUN_40f050(Vec3_4ba0e0 *out, const Vec3_4ba0e0 *v, float s);
void FUN_43eb60_s(int mode, Vec3_4ba0e0 *pos, int *segment, int a, int *hit);

// NONMATCHING: the EXE keeps the zero constant in ebx and lays out the call sequence differently
int FUN_4ba0e0(Car_4ba0e0 *car)
{
    float y0;
    Vec3_4ba0e0 p;
    Vec3_4ba0e0 cam = g_79f574->eye;
    Vec3_4ba0e0 pos = car->pos;
    int hit;
    if (FUN_40f140(&cam, &pos) > g_5afd30)
    {
        Vec3_4ba0e0 dir;
        Vec3_4ba0e0 step;
        FUN_40efa0(&dir, &pos, &cam);
        int i = 0;
        do
        {
            i++;
            FUN_40f080(&step, &dir, i * 2.5f);
            FUN_40ef40(&p, &cam, &step);
            y0 = p.y;
            hit = 0;
            FUN_43eb60_s(0x100, &p, 0, 0, &hit);
            if (!(hit & 0xf00002))
                return 1;
            if (y0 - p.y > 0.0f)
                return 1;
        } while (i < 10);
        return 0;
    }
    FUN_40ef40(&p, &cam, &pos);
    FUN_40f050(&p, &p, 0.5f);
    y0 = p.y + 2.0f;
    hit = 0;
    FUN_43eb60_s(0x100, &p, 0, 0, &hit);
    if (!(hit & 0xf00002))
        return 1;
    if (y0 - p.y > 0.0f)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_4ba0e0)
