// Game functions of the m3 share (car gear and wheel geometry).
#include "matching.h"

struct Vec3_m3he
{
    float x, y, z;
};

struct Car_m3he
{
    char pad0[0x14];
    Vec3_m3he pos;
    char pad20[0x5c - 0x20];
    int f5c;
    int f60;
    unsigned short w64;
    char pad66[2];
    int f68;
    char pad6c[0x1c0 - 0x6c];
    int f1c0;
    char pad1c4[0x264 - 0x1c4];
    float f264;
    float f268;
    float f26c;
    float f270;
    float f274;
    char pad278[4];
    int f27c;
    char pad280[0xc32 - 0x280];
    signed char gear;
    char padc33[0x1064 - 0xc33];
    Vec3_m3he e;
    char pad1070[0x1080 - 0x1070];
    Vec3_m3he a;
    Vec3_m3he b;
    Vec3_m3he c;
    Vec3_m3he d;
};

extern int g_80fb14;

int FUN_4a3f80(Car_m3he *, int);
void FUN_487790(float, float, float, float, float *, float *);
int FUN_44dc50(int);
int FUN_44f0f0(int, unsigned short);
void *FUN_44bed0(int);
void FUN_409f90(void *);
void FUN_40a840(Vec3_m3he *, Vec3_m3he *);
void FUN_40a010();
int FUN_479a70(Vec3_m3he *, int *, int, int);
void FUN_47b890(Car_m3he *);

// NONMATCHING: x87 midpoint scheduling and stack slots differ (EXE computes m1/m2 as soon as each pair is loaded); SSE register order in the side tests
void FUN_4a4010(Car_m3he *car)
{
    if (!FUN_4a3f80(car, car->f1c0))
        return;
    Vec3_m3he v = car->pos;
    Vec3_m3he a = car->a;
    Vec3_m3he b = car->b;
    Vec3_m3he m1, m2;
    m1.x = (float)(((double)b.x + a.x) * 0.5f);
    m1.z = (float)(((double)b.z + a.z) * 0.5f);
    Vec3_m3he c = car->c;
    Vec3_m3he d = car->d;
    m2.x = (float)(((double)c.x + d.x) * 0.5f);
    Vec3_m3he e = car->e;
    m2.z = (float)(((double)c.z + d.z) * 0.5f);
    float n1, n2;
    FUN_487790(m2.x, m2.z, m1.x, m1.z, &n1, &n2);
    float ez = e.z - v.z;
    float ex = e.x - v.x;
    car->f26c = ez * n1 - ex * n2;
    car->f270 = 0.0f - ((b.x - v.x) * n1 + (b.z - v.z) * n2);
    car->f274 = 0.0f - ((d.x - v.x) * n1 + (d.z - v.z) * n2);
    FUN_487790(c.x, c.z, a.x, a.z, &n1, &n2);
    car->f268 = (a.z - v.z) * n1 - (a.x - v.x) * n2;
    FUN_487790(d.x, d.z, b.x, b.z, &n1, &n2);
    car->f264 = (b.z - v.z) * n1 - (b.x - v.x) * n2;
    Vec3_m3he t;
    if (car->f264 > 1.1920929e-07f)
    {
        car->f27c = 2;
        car->gear = 5;
        if (car->f5c == 1 && car->f60 == 100)
            car->gear = 2;
        if (FUN_44f0f0(FUN_44dc50(car->f68), car->w64))
        {
            FUN_409f90(FUN_44bed0(0));
            FUN_40a840(&t, &car->pos);
            FUN_40a010();
            car->gear = FUN_479a70(&t, &car->f5c, 2, 5) ? 2 : 5;
        }
    }
    else if (car->f268 < 1.1920929e-07f)
    {
        car->f27c = 1;
        car->gear = 0;
        if (car->f5c == 1 && car->f60 == 101)
            car->gear = 3;
        if (FUN_44f0f0(FUN_44dc50(car->f68), car->w64))
        {
            FUN_409f90(FUN_44bed0(0));
            FUN_40a840(&t, &car->pos);
            FUN_40a010();
            car->gear = FUN_479a70(&t, &car->f5c, 0, 3) ? 0 : 3;
        }
    }
    else
    {
        car->f27c = 0;
        if (g_80fb14)
            FUN_47b890(car);
        else
        {
            car->gear = (signed char)(int)(car->f268 * 0.25f);
            if (car->f60 == 101)
                car->gear += 3;
        }
    }
    if (car->gear < 0)
        car->gear = 0;
    else if (car->gear > 5)
        car->gear = 5;
}
