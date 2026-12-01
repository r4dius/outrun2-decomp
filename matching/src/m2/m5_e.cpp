// Game functions from 0x482f20 upwards (fifth batch).
#include "matching.h"
#include <math.h>

extern int g_780258;
void FUN_4401d0(int);
void FUN_427630();
void FUN_42dfb0(int);
void FUN_4299c0(int);

void FUN_49aae0()
{
    int v = g_780258;
    FUN_4401d0(0x189);
    if ((short)v)
    {
        FUN_427630();
        FUN_4401d0(0x17f);
        FUN_42dfb0(0x3d);
        FUN_42dfb0(0x12);
        FUN_42dfb0(0x14);
        FUN_42dfb0(0x15);
        FUN_42dfb0(0x36);
        FUN_42dfb0(0x37);
        FUN_42dfb0(0x38);
        FUN_42dfb0(0x39);
        FUN_42dfb0(0x3a);
        FUN_42dfb0(0x3b);
        FUN_4299c0(0x3d);
        FUN_4299c0(0x36);
        FUN_4299c0(0x37);
        FUN_4299c0(0x38);
        FUN_4299c0(0x39);
        FUN_4299c0(0x3a);
        FUN_4299c0(0x3b);
    }
}
KEEP_FUNCTION(FUN_49aae0)

struct Vec3_495340
{
    float x;
    float y;
    float z;
};
extern int g_67d94c;
extern int g_67d950;
void FUN_494b90(Vec3_495340 *, Vec3_495340 *, Vec3_495340 *, Vec3_495340 *, int, Vec3_495340 *, Vec3_495340 *);

void FUN_495340(Vec3_495340 *c, Vec3_495340 *a, Vec3_495340 *b)
{
    FUN_494b90(&a[0], &a[1], &b[0], &b[1], g_67d94c, &c[0], &c[1]);
    FUN_494b90(&a[3], &a[2], &b[3], &b[2], g_67d94c, &c[2], &c[3]);
    FUN_494b90(&a[0], &a[3], &b[0], &b[3], g_67d950, &c[4], &c[5]);
    FUN_494b90(&a[1], &a[2], &b[1], &b[2], g_67d950, &c[6], &c[7]);
}
KEEP_FUNCTION(FUN_495340)

float __fastcall FUN_4493a0(int v);
float FUN_449470(float);
int __stdcall FUN_4493b0(float);
extern float g_628254;

struct Car_4a2ee0
{
    char pad0[4];
    unsigned int f4bit : 1;
    unsigned int f4rest : 31;
    char pad8[4];
    unsigned int fc;
    char pad10[0x162 - 0x10];
    short f162;
    char pad164[0x194 - 0x164];
    short hist[21];
    char pad1be[0xc2c - 0x1be];
    short fc2c;
    char padc2e[0xd34 - 0xc2e];
    short fd34;
    char fd36;
};

void FUN_4a2ee0(Car_4a2ee0 *c)
{
    float sum = 0.0f;
    short *p = &c->hist[20];
    int n;
    for (n = 20; n; n--)
    {
        short v = p[-1];
        *p = v;
        sum += FUN_4493a0(v) * 9.58738019107841e-05f;
        p--;
    }
    short v = c->fc2c + c->f162;
    c->hist[0] = v;
    c->fd34 = FUN_4493b0(FUN_449470((FUN_4493a0(v) * 9.58738019107841e-05f + sum) * 0.0476190485060215f) * 10430.3779296875f);
    if (c->f4bit)
    {
        if (c->fd36 > 0)
            c->fc |= 0x100000;
        else
            c->fc &= ~0x100000;
    }
}
KEEP_FUNCTION(FUN_4a2ee0)

struct Cam_484bd0
{
    char pad0[0xa0];
    float fa0;
    float fa4;
    char pada8[8];
    float fb0;
    float fb4;
    float fb8;
    float fbc;
    float fc0;
    float fc4;
    float fc8;
    char padcc[0x140 - 0xcc];
    char f140[0x80];
    char f1c0[0x40];
};
void FUN_409ef0();
struct Cam_483c10;
void FUN_483c10(Cam_483c10 *);
void FUN_40a980(float, float, float, float, float, float);
void FUN_409df0(int);
void FUN_409e00(int);
void FUN_40a010();
void FUN_482f20();
void FUN_409f90(void *);
void FUN_40a240();
void FUN_40a0d0(void *);

void FUN_484bd0(Cam_484bd0 *c)
{
    FUN_409ef0();
    FUN_483c10((Cam_483c10 *)c);
    FUN_40a980(c->fa0, c->fb8, c->fbc, c->fc0, c->fc4, c->fc8);
    FUN_409df0(1);
    FUN_409e00(1);
    FUN_40a010();
    FUN_482f20();
    FUN_409f90(c->f140);
    FUN_40a240();
    FUN_40a0d0(c->f1c0);
    FUN_40a010();
    c->fb4 = 240.0f / tanf(c->fa0 * 0.5f);
    c->fb0 = 320.0f / tanf(c->fa4 * 0.5f);
}
KEEP_FUNCTION(FUN_484bd0)
