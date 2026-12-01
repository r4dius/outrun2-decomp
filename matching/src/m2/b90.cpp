#include "matching.h"
#include <math.h>
#include <string.h>

struct Vec3_cam
{
    float x, y, z;
};

struct Mat_cam
{
    float m[16];
};

struct Cam_cam
{
    Vec3_cam pos;
    Vec3_cam prev;
    Vec3_cam ang;
    Vec3_cam prev_ang;
    Vec3_cam v30;
    char pad3c[0x40 - 0x3c];
    Mat_cam m40;
    float f80;
    float f84;
    float f88;
    float f8c;
    float f90;
    int f94;
    int f98;
    int f9c;
    float fa0;
    float fa4;
    float fa8;
    float fac;
    float fb0;
    float fb4;
    float fb8;
    float fbc;
    float fc0;
    float fc4;
    float fc8;
    float fcc;
    float fd0;
    Vec3_cam vd4;
    Vec3_cam ve0;
    Vec3_cam vec;
    Vec3_cam vf8;
    Vec3_cam v104;
    Vec3_cam v110;
    Vec3_cam v11c;
    Vec3_cam v128;
    float f134;
    char pad138[0x140 - 0x138];
    Mat_cam m140;
    Mat_cam m180;
    Mat_cam m1c0;
    Mat_cam m200;
    Mat_cam m240;
    Mat_cam m280;
    Mat_cam m2c0;
    short hist[30];
    short w33c;
    short w33e;
    short w340;
    short w342;
    short w344;
    short w346;
    short w348;
    signed char b34a;
    signed char b34b;
    int f34c;
    int f350;
    int f354;
    float f358;
    float f35c;
    signed char b360;
    char pad361[0x364 - 0x361];
    float f364;
    short w368;
    char pad36a[0x36c - 0x36a];
    Vec3_cam v36c;
    int f378;
    int f37c;
    float f380;
    Vec3_cam v384;
    Vec3_cam v390;
    Vec3_cam v39c;
    Vec3_cam v3a8;
};

struct Preset_cam
{
    Vec3_cam v0;
    Vec3_cam vc;
    float f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    float f2c;
    int f30;
};

struct Car_cam
{
    int f0;
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_cam pos;
    char pad20[0x2c - 0x20];
    short w2c;
    short w2e;
    short w30;
    char pad32[0x5c - 0x32];
    int f5c;
    char pad60[0xb0 - 0x60];
    Mat_cam mb0;
    char padf0[0x162 - 0xf0];
    short w162;
    char pad164[0x1c4 - 0x164];
    float f1c4;
    char pad1c8[0x1fc - 0x1c8];
    short w1fc;
    short w1fe;
    unsigned short w200;
    char pad202[0x2c8 - 0x202];
    float f2c8;
    char pad2cc[0x2d8 - 0x2cc];
    float f2d8;
    float f2dc;
    float f2e0;
    float f2e4;
    float f2e8;
    float f2ec;
    char pad2f0[0xd8c - 0x2f0];
    short wd8c;
};

struct Cfg_813750
{
    char pad0[0x18];
    float yaw;
    float lo;
    float hi;
};

void FUN_409ef0();
void FUN_409f30();
void FUN_40a170(void *);
void FUN_40a0d0(void *);
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_cam *out, const Vec3_cam *v);
void FUN_40a010();
float __fastcall FUN_4493a0(int);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);

// NONMATCHING: the EXE passes v in cx; our build keeps it on the stack (0.69)
void FUN_4833e0(Cam_cam *c, short v)
{
    c->b34b = c->b34a;
    c->v110 = c->ve0;
    short old = c->w33c;
    c->v11c = c->vec;
    c->f134 = c->v128.z;
    c->f350 = c->f34c;
    c->fa8 = c->fa4;
    c->fcc = c->fc4;
    c->fd0 = c->fc8;
    c->f35c = c->f358;
    c->w33c = v;
    if (old > 0)
        c->w368++;
    else
        c->w368 = 0;
}

void FUN_4834a0(Car_cam *car, Cam_cam *c, Preset_cam *p)
{
    FUN_409ef0();
    if (p->f30)
        FUN_40a170(&c->m200);
    else
        FUN_40a170(&c->m240);
    FUN_40a0d0(&c->m2c0);
    c->f34c = p->f30;
    c->ve0 = p->v0;
    c->vec = p->vc;
    FUN_40a7d0(&c->vf8, &c->ve0);
    FUN_40a7d0(&c->v104, &c->vec);
    FUN_40a010();
    c->v128.z = p->f20;
    if (p->f30)
    {
        if (c->b34a >= 0 && c->b34a <= 1)
        {
            unsigned short a = car->w200;
            c->v128.z += FUN_4493a0((short)(a - (short)a / 4)) * 9.58738019e-05f + car->f2ec;
        }
    }
    else if ((c->b34a >= 2 && c->b34a <= 0x15) || c->b34a == 0x1b || c->b34a == 0x1c || c->b34a == 0x1d)
        c->v128.z += FUN_4493a0((short)car->w200) * 9.58738019e-05f;
    c->fac = c->fa4 = p->f24;
    c->fc4 = p->f18;
    c->fc8 = p->f1c;
    c->f358 = p->f28;
    c->f364 = 0.0f;
}

extern Cfg_813750 g_813750[];
extern float g_5a91bc;
extern float g_6281c4;
extern float g_628254;
float FUN_449390(float x);
float FUN_449360(float x);
float FUN_449370(float x);

void FUN_483ce0(Preset_cam *t, Car_cam *car, Cam_cam *c)
{
    int sum = 0;
    for (int i = 29; i > 0; i--)
    {
        c->hist[i] = c->hist[i - 1];
        sum += c->hist[i];
    }
    c->hist[0] = car->w1fc;
    sum += c->hist[0];
    if (c->b34a < 2 || c->b34a > 0x15)
        return;
    Cfg_813750 *k = &g_813750[(c->b34a - 2) * 30 + car->course];
    float yaw = k->yaw * (FUN_4493a0((int)(sum * g_5a91bc)) * g_628254);
    if (yaw >= k->lo * g_6281c4)
        yaw = k->lo * g_6281c4;
    if (k->hi * g_6281c4 >= yaw)
        yaw = k->hi * g_6281c4;
    float d = FUN_449390(t->vc.z - t->v0.z);
    Vec3_cam v;
    v.x = t->v0.x;
    v.y = FUN_449360(yaw) * d + t->v0.y;
    v.z = FUN_449370(yaw) * d;
    t->v0 = v;
}

extern float g_5ba954;
extern float g_62811c;
extern float g_5ba950;
extern float g_5b43a4;
extern float g_5a460c;
float FUN_4494d0(float a, float b, float t);

float FUN_483110(Cam_cam *c, Car_cam *car)
{
    short a = car->w1fe;
    switch (c->b34a)
    {
    case 0:
        a -= (int)(FUN_449390(FUN_449360(FUN_4493a0(car->w162) * g_628254)) * (short)(car->w2e - a) * g_62811c);
        break;
    case 1:
        a -= (int)(FUN_449390(FUN_449360(FUN_4493a0(car->w162) * g_628254)) * (short)(car->w2e - a) * g_5ba954);
        break;
    }
    float r;
    if (c->w346 > 0)
    {
        float t = 1.0f - (float)c->w346 / c->w348;
        r = FUN_4494d0(FUN_4493a0(car->wd8c) * g_628254, FUN_4493a0(car->w2e) * g_628254, t);
    }
    else if (car->f1c4 > g_5ba950)
        r = FUN_4493a0(a) * g_628254;
    else if (car->f1c4 > g_5b43a4)
    {
        float t = 1.0f - (car->f1c4 - g_5b43a4) * g_5a460c;
        if (0.0f > t)
            t = 0.0f;
        else if (t > 1.0f)
            t = 1.0f;
        r = FUN_4494d0(FUN_4493a0(a) * g_628254, FUN_4493a0(car->w2e) * g_628254, t);
    }
    else
        r = FUN_4493a0(car->w2e) * g_628254;
    return r;
}

extern Preset_cam g_818fe8[];
void FUN_40a020();
void FUN_40a2d0(const Vec3_cam *v);

void FUN_484810(Car_cam *car, Cam_cam *c)
{
    Preset_cam *pr = &g_818fe8[c->b34a];
    FUN_409ef0();
    FUN_40a020();
    FUN_40a410(FUN_4493a0(car->w2e) * g_628254);
    FUN_40a3e0(FUN_4493a0(car->w2c) * g_628254);
    Vec3_cam v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = pr->f2c;
    FUN_40a7d0(&v, &v);
    FUN_40a020();
    FUN_40a2d0(&car->pos);
    FUN_40a410(FUN_4493a0(car->w2e) * g_628254);
    FUN_40a3e0(FUN_4493a0(car->w2c) * g_628254);
    if (c->b34a <= 0x15)
        FUN_40a440(FUN_4493a0(car->w30) * g_628254);
    FUN_40a0d0(&c->m280);
    FUN_40a020();
    FUN_40a2d0(&v);
    FUN_40a2d0(&car->pos);
    FUN_40a410(FUN_483110(c, car));
    FUN_40a3e0(FUN_4493a0(car->w2c) * g_628254);
    if (c->b34a <= 0x15)
        FUN_40a440(FUN_4493a0(car->w30) * g_628254);
    if (car->f2c8 > 0.0f)
    {
        FUN_40a2d0((Vec3_cam *)&car->f2d8);
        FUN_40a440(car->f2ec);
        FUN_40a410(car->f2e8);
        FUN_40a3e0(car->f2e4);
    }
    FUN_40a0d0(&c->m200);
    FUN_40a020();
    FUN_40a2d0(&v);
    FUN_40a2d0(&car->pos);
    FUN_40a410(FUN_483110(c, car));
    FUN_40a3e0(FUN_4493a0(car->w2c) * g_628254);
    FUN_40a440(FUN_4493a0((short)car->w200) * g_628254);
    FUN_40a0d0(&c->m240);
    FUN_40a010();
}

struct Spot_818bb0
{
    Vec3_cam v0;
    Vec3_cam vc;
    char pad18[0x24 - 0x18];
};

extern Spot_818bb0 g_818bb0[];
extern Spot_818bb0 g_813750_s[];
float FUN_40ef00(Vec3_cam *v);
void FUN_40eff0(Vec3_cam *out, const Vec3_cam *a, const Vec3_cam *b);

// NONMATCHING: orthonormal blend of the two camera matrices; float scheduling not reproduced
void FUN_483600(Car_cam *car, Preset_cam *p, float k, Cam_cam *c)
{
    float u = 1.0f - k;
    __declspec(align(16)) Mat_cam a = c->f350 ? c->m200 : c->m240;
    __declspec(align(16)) Mat_cam b = p->f30 ? c->m200 : c->m240;
    for (int r = 0; r < 3; r++)
    {
        for (int j = 0; j < 3; j++)
            a.m[r * 4 + j] = (b.m[r * 4 + j] - a.m[r * 4 + j]) * u + a.m[r * 4 + j];
    }
    Vec3_cam x;
    x.x = a.m[8];
    x.y = a.m[9];
    x.z = a.m[10];
    FUN_40ef00(&x);
    float d = a.m[1] * x.y + a.m[0] * x.x + a.m[2] * x.z;
    a.m[8] = x.x;
    a.m[9] = x.y;
    a.m[10] = x.z;
    Vec3_cam y;
    y.x = 0.0f - (d * x.x - a.m[0]);
    y.y = 0.0f - (d * x.y - a.m[1]);
    y.z = 0.0f - (d * x.z - a.m[2]);
    FUN_40ef00(&y);
    a.m[0] = y.x;
    a.m[1] = y.y;
    a.m[2] = y.z;
    Vec3_cam z;
    FUN_40eff0(&z, &x, &y);
    FUN_40ef00(&z);
    a.m[4] = z.x;
    a.m[5] = z.y;
    a.m[6] = z.z;
    a.m[12] = b.m[12] * u + a.m[12] * k;
    a.m[13] = b.m[13] * u + a.m[13] * k;
    a.m[14] = b.m[14] * u + a.m[14] * k;
    FUN_409f90(&a);
    FUN_40a0d0(&c->m2c0);
    Vec3_cam v0 = p->v0;
    Vec3_cam vc = p->vc;
    c->ve0.x = c->v110.x * k + v0.x * u;
    c->ve0.y = c->v110.y * k + v0.y * u;
    c->ve0.z = c->v110.z * k + v0.z * u;
    c->vec.x = c->v11c.x * k + vc.x * u;
    c->vec.y = c->v11c.y * k + vc.y * u;
    c->vec.z = c->v11c.z * k + vc.z * u;
    FUN_40a7d0(&c->vf8, &c->ve0);
    FUN_40a7d0(&c->v104, &c->vec);
    FUN_40a010();
    float f20 = p->f20;
    if (p->f30)
    {
        if (c->b34a >= 0 && c->b34a <= 1)
        {
            unsigned short w = car->w200;
            c->v128.z += FUN_4493a0((short)(w - (short)w / 4)) * 9.58738019e-05f + car->f2ec;
        }
    }
    else if ((c->b34a >= 2 && c->b34a <= 0x15) || c->b34a == 0x1b || c->b34a == 0x1c || c->b34a == 0x1d)
        f20 += FUN_4493a0((short)car->w200) * 9.58738019e-05f;
    c->v128.z = c->f134 * k + f20 * u;
    c->fac = c->fa4 = c->fa8 * k + p->f24 * u;
    c->fc4 = c->fcc * k + p->f18 * u;
    c->fc8 = c->fd0 * k + p->f1c * u;
    c->f358 = c->f35c * k + p->f28 * u;
}

void FUN_43eb60(int, Vec3_cam *, int *, int, int *);

void FUN_485590(Cam_cam *c, Preset_cam *p, int n, Car_cam *car)
{
    Vec3_cam v0 = p->v0;
    Vec3_cam vc = p->vc;
    if (c->b34a == 1)
    {
        p->v0 = g_818bb0[car->course].v0;
        p->vc = g_818bb0[car->course].v0;
        p->vc.z -= 1.0f;
    }
    else if (c->b34a >= 2 && c->b34a <= 0x15)
    {
        p->v0 = g_813750_s[(c->b34a - 2) * 30 + car->course].v0;
        p->vc = g_813750_s[(c->b34a - 2) * 30 + car->course].vc;
    }
    else if (c->b34a == 0x1b || c->b34a == 0x1c)
        p->vc.y += car->f2dc;
    p->v0.z -= p->f2c;
    FUN_483ce0(p, car, c);
    if (c->w33c)
    {
        float k = !n ? 1.0f : (float)c->w33c / n;
        c->f364 = k;
        FUN_483600(car, p, k, c);
        c->w33c--;
    }
    else
        FUN_4834a0(car, c, p);
    Vec3_cam v = c->vf8;
    FUN_43eb60(0x100, &v, 0, 0, 0);
    float y = v.y + 0.75f;
    if (y >= c->vf8.y)
        c->vf8.y = y;
    p->v0 = v0;
    p->vc = vc;
}

struct Cam_482e80;
void FUN_482e80(Cam_482e80 *cam);
extern Cam_cam *g_79f574;
extern Car_cam *g_799d18_ccam;
void FUN_49a650(...);
void FUN_484df0(Cam_cam *c);
void FUN_484bd0(Cam_cam *c);

// NONMATCHING: matches once FUN_4833e0 takes v in cx
void FUN_4857c0()
{
    Cam_cam *c = g_79f574;
    if (c->b34a >= 2)
        return;
    FUN_4833e0(c, 0);
    c->b34a = 0x1a;
    FUN_49a650(0x16a, 1);
    FUN_49a650(0x16b, 1);
    FUN_485590(c, &g_818fe8[c->b34a], 0x1e, g_799d18_ccam);
    FUN_484df0(c);
    FUN_484bd0(c);
}

KEEP_FUNCTION(FUN_4857c0)

extern signed char g_7c24b8;
void FUN_483c10(Cam_cam *c);
short FUN_49b2d0();

// NONMATCHING: matches once FUN_4833e0 takes v in cx
void FUN_485250(Cam_cam *c)
{
    Car_cam *car = g_799d18_ccam;
    c->vd4 = car->pos;
    FUN_484810(car, c);
    FUN_483c10(c);
    c->f34c = 1;
    FUN_409f90(&c->m280);
    FUN_40a7d0(&c->vf8, &c->ve0);
    FUN_40a7d0(&c->v104, &c->vec);
    FUN_40a010();
    FUN_484df0(c);
    FUN_484bd0(c);
    if (FUN_49b2d0() == 0x12b)
        c->b34a = g_7c24b8;
    else if (FUN_49b2d0() == 0xb5)
        FUN_4833e0(c, 0);
}

// NONMATCHING: matches once FUN_4833e0 takes v in cx
void FUN_485300(Cam_cam *c)
{
    c->vd4.x = 0.0f;
    c->vd4.y = 0.0f;
    c->vd4.z = 0.0f;
    FUN_409f30();
    FUN_40a0d0(&c->m280);
    FUN_40a0d0(&c->m200);
    FUN_40a0d0(&c->m240);
    FUN_40a010();
    FUN_483c10(c);
    c->f34c = 1;
    FUN_409f90(&c->m280);
    FUN_40a7d0(&c->vf8, &c->ve0);
    FUN_40a7d0(&c->v104, &c->vec);
    FUN_40a010();
    FUN_484df0(c);
    FUN_484bd0(c);
    if (FUN_49b2d0() == 0x167)
        c->b34a = g_7c24b8;
    else if (FUN_49b2d0() == 0xb5)
        FUN_4833e0(c, 0);
}

void FUN_4853d0(Cam_cam *c)
{
    Car_cam *car = g_799d18_ccam;
    c->vd4 = car->pos;
    FUN_484810(car, c);
    FUN_483c10(c);
    c->f34c = 1;
    FUN_409f90(&c->m280);
    FUN_40a7d0(&c->vf8, &c->ve0);
    FUN_40a7d0(&c->v104, &c->vec);
    FUN_40a010();
    c->vd4 = c->vf8;
    FUN_484df0(c);
    FUN_484bd0(c);
}

// NONMATCHING: matches once FUN_4833e0 takes v in cx
void FUN_485830(Cam_cam *c)
{
    Car_cam *car = g_799d18_ccam;
    c->vd4 = car->pos;
    FUN_484810(car, c);
    if (c->b34a < 0x1a || c->b34a > 0x1d)
    {
        FUN_4833e0(c, 0x1e);
        c->b34a = 0x1a;
        FUN_49a650(0x16a, 1);
        FUN_49a650(0x16b, 1);
    }
    FUN_485590(c, &g_818fe8[c->b34a], 0x1e, car);
    FUN_484df0(c);
    FUN_484bd0(c);
}

int FUN_4536f0(int);
char FUN_43f9f0();

// NONMATCHING: matches once FUN_4833e0 takes v in cx
void FUN_484a40(Cam_cam *c)
{
    if (c->w340 && c->b360 != 0xe)
    {
        if (c->w340 == c->w342)
        {
            signed char prev = c->b34b;
            FUN_4833e0(c, 0x1e);
            if (c->b34a == 0x1d)
                c->b34b = prev;
            if (c->b360 == 1)
            {
                c->w340--;
                c->b34a = 0x1c;
            }
            else
            {
                c->w340--;
                c->b34a = 0x1b;
            }
        }
        else if (c->w340 == 1)
        {
            signed char prev = c->b34b;
            FUN_4833e0(c, 0x1e);
            FUN_49a650(0x16a, 1);
            FUN_49a650(0x16b, 1);
            if (c->w344)
            {
                c->w340--;
                c->b34b = prev;
                c->b34a = 0x1d;
            }
            else
            {
                c->b34a = prev;
                c->w340--;
            }
        }
        else
            c->w340--;
    }
    else if (c->w344)
    {
        if (c->w344 == 1)
        {
            signed char prev = c->b34b;
            FUN_4833e0(c, 0x1e);
            FUN_49a650(0x16a, 0);
            FUN_49a650(0x16b, 0);
            c->b34a = prev;
        }
        c->w344--;
    }
    else if (FUN_4536f0(0x40000) && !FUN_43f9f0())
    {
        FUN_4833e0(c, 0x1e);
        if (c->b34a > 0)
            c->b34a--;
        else
            c->b34a = 2;
    }
    if (c->w346 > 0)
        c->w346--;
}

struct Obj_7f9460
{
    int FUN_55a930();
};

extern Obj_7f9460 g_7f9460;
void FUN_4832f0(Car_cam *car, Cam_cam *c);
int FUN_487310();
float FUN_46c480();
int FUN_580f40();
void FUN_40ef10(Vec3_cam *a, const Vec3_cam *b);
void FUN_40f050(Vec3_cam *out, const Vec3_cam *v, float s);
void FUN_40efa0(Vec3_cam *out, const Vec3_cam *a, const Vec3_cam *b);

// NONMATCHING: in the vertical shake term the EXE reloads h into xmm0 and builds the product in xmm1; 3052 swaps the two registers (0.96)
void FUN_4858d0(Cam_cam *c)
{
    Car_cam *car = g_799d18_ccam;
    c->vd4 = car->pos;
    FUN_484810(car, c);
    if (!c->w340)
        FUN_4832f0(car, c);
    if (!FUN_487310())
        FUN_484a40(c);
    FUN_485590(c, &g_818fe8[c->b34a], 0x1e, car);
    if (g_7f9460.FUN_55a930())
    {
        if (c->f354)
        {
            c->f37c = 0;
            c->f378 = 0;
        }
        else
        {
            float s = FUN_46c480();
            if (s > 0.0f)
            {
                Vec3_cam d;
                FUN_40efa0(&d, &c->vf8, &c->v104);
                FUN_40f050(&d, &d, s * 0.2f);
                FUN_40ef10(&c->vf8, &d);
                float m = s * 0.25f;
                if (m > 0.3f)
                    m = 0.3f;
                c->vf8.y -= m;
            }
            if (c->f378)
            {
                float sign = 1.0f;
                if (FUN_580f40() & 1)
                    sign = -1.0f;
                int n = c->f37c;
                c->v36c.x = (FUN_580f40() % n - n / 2) * (c->f380 * 0.5f);
                float h = c->f37c * 0.5f;
                float r = (FUN_580f40() & 0x7fff) * 3.0517578e-05f;
                float y = r * h * sign;
                y += h;
                c->v36c.y = y * (c->f380 * 2.0f);
                n = c->f37c;
                c->v36c.z = (FUN_580f40() % n - n / 2) * (c->f380 * 0.5f);
                FUN_40ef10(&c->vf8, &c->v36c);
                if (--c->f37c <= 0)
                {
                    c->f37c = 0;
                    c->f378 = 0;
                }
            }
        }
    }
    FUN_484df0(c);
    FUN_484bd0(c);
}

extern int g_78026c;
struct Preset_5ba970
{
    Vec3_cam ang;
    float fov;
    Vec3_cam pos;
};
extern const Preset_5ba970 g_5ba970;
extern int g_819634;
extern Vec3_cam g_5ba918[];
extern Vec3_cam g_5ba930[];
extern float g_5ba948[];
extern int g_780258;
void *FUN_407930();
char FUN_43f9c0();
void FUN_484220(Cam_cam *c);
// NONMATCHING: the EXE spills |ly| * 0.3 and computes b.z with SSE before the 0.2 term; 3052 keeps it on the x87 stack (0.94)
void FUN_483ed0(Cam_cam *c);
void FUN_485470(Cam_cam *c);
int FUN_49eed0();
int FUN_4872e0();

struct Shot_4b6f40
{
    int f0;
    int type;
    Vec3_cam from;
    Vec3_cam to;
    float spread;
    float zoom0;
    float zoom1;
    float range;
    signed char mode;
    char pad31[3];
    Vec3_cam follow;
    float fov;
};

extern float g_81907c;
Shot_4b6f40 *FUN_4b6f40();
void *FUN_44bea0();
void *FUN_44bec0();
float FUN_449380(float);


struct Pad_407930
{
    int f0;
    unsigned int buttons;
    char pad8[0xb0 - 8];
    short lx;
    short ly;
    char padb4[0xbe - 0xb4];
    short rx;
    short ry;
};

void FUN_40ef70(Vec3_cam *a, const Vec3_cam *b);
void FUN_40a310(const Vec3_cam *v);
void FUN_409df0(int);
void FUN_409e00(int);
void FUN_40a920(float l, float r, float b, float t, float zn, float zf);
void FUN_40a240();

void FUN_4844b0(Cam_cam *c)
{
    Pad_407930 *pad = (Pad_407930 *)FUN_407930();
    c->prev = c->pos;
    c->prev_ang = c->ang;
    float lx = pad->lx * 3.051851e-05f;
    float ly = pad->ly * 3.051851e-05f;
    float rx = pad->rx * 3.051851e-05f;
    float ry = -pad->ry * 3.051851e-05f;
    if (lx > 0.4f || (-0.4f) > lx)
        c->ang.y -= lx * 0.01f;
    if (ly > 0.4f || (-0.4f) > ly)
        c->ang.x += ly * 0.01f;
    float ary = (float)fabs(ry) * 0.3f;
    float arx = (float)fabs(rx) * 0.2f;
    Vec3_cam m;
    m.x = c->m40.m[1] * 0.3f;
    m.y = c->m40.m[5] * 0.3f;
    m.z = c->m40.m[9] * 0.3f;
    Vec3_cam a;
    a.x = arx * c->m40.m[0];
    a.y = arx * c->m40.m[4];
    a.z = arx * c->m40.m[8];
    Vec3_cam b;
    b.x = ary * c->m40.m[2];
    b.y = ary * c->m40.m[6];
    b.z = c->m40.m[10] * ary;
    if (rx > 0.4f)
        FUN_40ef10(&c->pos, &a);
    else if ((-0.4f) > rx)
        FUN_40ef70(&c->pos, &a);
    if (pad->buttons & 0x800)
        FUN_40f050(&b, &b, 5.0f);
    if (ry > 0.4f)
        FUN_40ef10(&c->pos, &b);
    else if ((-0.4f) > ry)
        FUN_40ef70(&c->pos, &b);
    if (pad->buttons & 0x2000)
        FUN_40ef10(&c->pos, &m);
    else if (pad->buttons & 0x1000)
        FUN_40ef70(&c->pos, &m);
    if (pad->buttons & 0x200)
        c->pos = c->vf8;
    FUN_409f30();
    FUN_40a3e0(0.0f - c->ang.x);
    FUN_40a410(0.0f - c->ang.y);
    FUN_40a310(&c->pos);
    FUN_40a0d0(&c->m40);
    FUN_409df0(0);
    FUN_409e00(0);
    float h = (float)tan(c->fa0 * 0.5f) * c->fbc;
    float w = c->fb8 * h;
    FUN_40a920(0.0f - w, w, -h, h, c->fbc, c->fc0);
    __declspec(align(16)) Mat_cam proj;
    FUN_40a0d0(&proj);
    FUN_40a010();
    c->vd4 = c->pos;
    c->m140 = c->m40;
    c->vf8 = c->pos;
    FUN_409f90(&c->m140);
    FUN_40a240();
    FUN_40a0d0(&c->m1c0);
    FUN_40a010();
}

void FUN_40a900(const Vec3_cam *eye, const Vec3_cam *at, const Vec3_cam *up);
void FUN_483cb0(Cam_cam *c);

// NONMATCHING: the EXE spills |ly| * 0.3 and computes b.z with SSE before the 0.2 term; 3052 keeps it on the x87 stack (0.94)
void FUN_483ed0(Cam_cam *c)
{
    Pad_407930 *pad = (Pad_407930 *)FUN_407930();
    Car_cam *car = g_799d18_ccam;
    if (pad->buttons & 0x200)
    {
        c->f98 = 0;
        c->f9c = 0;
        return;
    }
    if (pad->buttons & 0x4000)
    {
        c->f9c = 0;
        c->f98 = 1;
        return;
    }
    if (!car)
        return;
    c->prev = c->pos;
    c->prev_ang = c->ang;
    float lx = pad->lx * 3.051851e-05f;
    float ly = pad->ly * 3.051851e-05f;
    float ry = -pad->ry * 3.051851e-05f;
    Vec3_cam m;
    m.x = c->m40.m[1] * 0.3f;
    m.y = c->m40.m[5] * 0.3f;
    m.z = c->m40.m[9] * 0.3f;
    float ary = (float)fabs(ly) * 0.3f;
    Vec3_cam b;
    b.z = c->m40.m[10] * ary;
    float arx = (float)fabs(lx) * 0.2f;
    Vec3_cam a;
    a.x = arx * c->m40.m[0];
    a.y = arx * c->m40.m[4];
    a.z = arx * c->m40.m[8];
    b.x = ary * c->m40.m[2];
    b.y = ary * c->m40.m[6];
    if (lx > 0.4f)
        FUN_40ef10(&c->v30, &a);
    else if ((-0.4f) > lx)
        FUN_40ef70(&c->v30, &a);
    if (ly > 0.4f)
        FUN_40ef10(&c->v30, &m);
    else if ((-0.4f) > ly)
        FUN_40ef70(&c->v30, &m);
    if (ry > 0.4f)
        FUN_40ef10(&c->v30, &b);
    else if ((-0.4f) > ry)
        FUN_40ef70(&c->v30, &b);
    Vec3_cam up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    c->pos.x = c->v30.x + car->pos.x;
    c->pos.y = car->pos.y + c->v30.y;
    c->pos.z = car->pos.z + c->v30.z;
    FUN_409f30();
    FUN_40a900(&c->pos, &car->pos, &up);
    FUN_40a0d0(&c->m40);
    FUN_409df0(0);
    FUN_409e00(0);
    float h = (float)tan(c->fa0 * 0.5f) * c->fbc;
    float w = c->fb8 * h;
    FUN_40a920(0.0f - w, w, -h, h, c->fbc, c->fc0);
    __declspec(align(16)) Mat_cam proj;
    FUN_40a0d0(&proj);
    FUN_40a010();
    c->vd4 = c->pos;
    c->m140 = c->m40;
    c->vf8 = c->pos;
    FUN_483cb0(c);
}

struct Track_7d3188
{
    int id;
};
extern Track_7d3188 *g_7d3188;
struct Car_513240;
Vec3_cam FUN_513240(int id, Car_513240 *car);
void FUN_4b8e20();
float FUN_40eeb0(Vec3_cam *v);
float FUN_40efd0(const Vec3_cam *a, const Vec3_cam *b);

void FUN_484220(Cam_cam *c)
{
    Car_cam *car = g_799d18_ccam;
    Pad_407930 *pad = (Pad_407930 *)FUN_407930();
    c->prev = c->pos;
    if (pad->buttons & 0x200)
    {
        c->f98 = 0;
        c->f9c = 0;
        return;
    }
    if (!car)
        return;
    if (pad->buttons & 0x800)
    {
        c->f9c = 1;
        c->pos = car->pos;
        c->v30.x = 2.0f;
        c->v30.y = 2.0f;
        c->v30.z = 2.0f;
        c->f98 = 0;
        return;
    }
    FUN_4b8e20();
    car->flags &= ~0x40;
    Vec3_cam eye = FUN_513240(g_7d3188->id, (Car_513240 *)car);
    Vec3_cam up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    FUN_409f90(FUN_44bea0());
    FUN_40a7d0(&eye, &eye);
    FUN_40a010();
    FUN_409f30();
    c->vd4 = eye;
    Vec3_cam d;
    d.x = car->pos.x - eye.x;
    d.y = car->pos.y - eye.y;
    d.z = car->pos.z - eye.z;
    FUN_40eeb0(&d);
    float dot = FUN_40efd0(&up, &d);
    if (dot < 1.0000001f && dot > 0.9999999f)
    {
        up.x = 0.0f;
        up.y = 0.0f;
        up.z = 1.0f;
    }
    FUN_40a900(&eye, &car->pos, &up);
    FUN_40a0d0(&c->m40);
    FUN_409df0(0);
    FUN_409e00(0);
    float h = (float)tan(c->fa0 * 0.5f) * c->fbc;
    float w = c->fb8 * h;
    FUN_40a920(0.0f - w, w, -h, h, c->fbc, c->fc0);
    __declspec(align(16)) Mat_cam proj;
    FUN_40a0d0(&proj);
    FUN_40a010();
    c->vd4 = c->pos;
    c->m140 = c->m40;
    FUN_483cb0(c);
}

// NONMATCHING: the EXE adds v104.y before half in the y jitter and evaluates &s->to before &q in the second FUN_40a7d0 call (0.96)
void FUN_485b40(Cam_cam *c)
{
    Car_cam *car = g_799d18_ccam;
    Shot_4b6f40 *s = FUN_4b6f40();
    if (!s)
    {
        c->b34a = 2;
        c->vd4 = car->pos;
        FUN_409f30();
        FUN_40a410(FUN_4493a0(car->w2e) * g_628254);
        FUN_40a3e0(FUN_4493a0(car->w2c) * g_628254);
        Vec3_cam v;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = g_81907c;
        FUN_40a7d0(&v, &v);
        FUN_40a020();
        FUN_40a2d0(&v);
        FUN_40a2d0(&car->pos);
        FUN_40a410(FUN_4493a0(car->w1fe) * g_628254);
        FUN_40a3e0(FUN_4493a0(car->w1fc) * g_628254);
        FUN_40a440(FUN_4493a0((short)car->w200) * g_628254);
        FUN_40a0d0(&c->m240);
        FUN_40a0d0(&c->m200);
        FUN_40a010();
        if (!c->w340)
            FUN_4832f0(car, c);
        FUN_485590(c, &g_818fe8[2], 0x1e, car);
        FUN_484df0(c);
        FUN_484bd0(c);
        return;
    }
    if (s->fov > 0.0f)
        c->fbc = s->fov;
    else
        c->fbc = 0.1f;
    switch (s->type)
    {
    case 1:
    {
        c->vd4 = car->pos;
        FUN_484810(car, c);
        if (!c->w340)
            FUN_4832f0(car, c);
        FUN_484a40(c);
        signed char m = s->mode - 1;
        c->b34a = m;
        FUN_485590(c, &g_818fe8[m], 0x1e, car);
        break;
    }
    case 0:
    {
        float z0 = s->zoom0 * g_6281c4;
        float z1 = s->zoom1 * g_6281c4;
        float range = s->range;
        float spread = s->spread;
        Vec3_cam *from = &s->from;
        float half = spread * 0.5f;
        if (!car->f5c)
            FUN_409f90(FUN_44bea0());
        else
            FUN_409f90(FUN_44bec0());
        Vec3_cam p;
        FUN_40a7d0(&p, from);
        FUN_40a010();
        FUN_409f90(&car->mb0);
        Vec3_cam q;
        FUN_40a7d0(&q, &s->to);
        FUN_40a010();
        c->v104.x = q.x;
        c->v104.y = q.y;
        c->v104.z = q.z;
        if (spread > 0.0f)
        {
            c->v104.x = (FUN_580f40() & 0x7fff) * 3.0517578e-05f * spread + c->v104.x + half;
            c->v104.y = (FUN_580f40() & 0x7fff) * 3.0517578e-05f * spread + c->v104.y + half;
            c->v104.z = (FUN_580f40() & 0x7fff) * 3.0517578e-05f * spread + c->v104.z + half;
        }
        Vec3_cam d;
        d.x = c->v104.x - p.x;
        d.y = c->v104.y - p.y;
        d.z = c->v104.z - p.z;
        float len = FUN_449380(d.z * d.z + d.y * d.y + d.x * d.x);
        float zoom;
        if (range > len)
            zoom = (1.0f - len / range) * (z1 - z0) + z0;
        else
            zoom = z0;
        c->fac = c->fa4 = zoom;
        Vec3_cam f;
        f.x = s->follow.x * d.x + p.x;
        f.y = s->follow.y * d.y + p.y;
        f.z = s->follow.z * d.z + p.z;
        c->vf8 = f;
        break;
    }
    }
    FUN_484df0(c);
    FUN_484bd0(c);
}

void FUN_485fe0(Cam_cam *c)
{
    c->v3a8 = c->vd4;
    FUN_407930();
    if (FUN_43f9c0() && !c->f94)
    {
        FUN_484bd0(c);
        return;
    }
    FUN_482e80((struct Cam_482e80 *)c);
    if (c->f94)
    {
        FUN_484bd0(c);
        FUN_4844b0(c);
        return;
    }
    if (c->f98)
    {
        FUN_484220(c);
        return;
    }
    if (c->f9c)
    {
        FUN_483ed0(c);
        return;
    }
    switch (g_78026c)
    {
    case 10:
        c->vf8 = g_5ba970.pos;
        c->v128 = g_5ba970.ang;
        c->fac = c->fa4 = c->fa0 = g_5ba970.fov;
        FUN_484bd0(c);
        break;
    case 32:
    case 36:
    {
        int i = g_819634;
        c->vf8 = g_5ba918[i];
        c->v128 = g_5ba930[i];
        c->fac = c->fa4 = c->fa0 = g_5ba948[i];
        FUN_484bd0(c);
        break;
    }
    case 3:
    {
        int r = FUN_49eed0();
        if (r == 2)
            FUN_485b40(c);
        else if (r > 2 && r <= 4 && FUN_4872e0())
            FUN_485470(c);
        else
            FUN_485b40(c);
        break;
    }
    case 13:
    case 14:
    case 16:
    case 17:
    case 18:
        if (FUN_49b2d0() > 0xb4)
        {
            if (g_780258 == 3 || g_780258 == 4)
                FUN_485300(c);
            else
                FUN_485250(c);
        }
        else
            FUN_4858d0(c);
        break;
    case 20:
    case 21:
    case 22:
        FUN_485830(c);
        break;
    case 19:
    case 27:
    case 34:
    case 35:
        FUN_4853d0(c);
        break;
    case 24:
        FUN_485470(c);
        break;
    }
}

KEEP_FUNCTION(FUN_485fe0)

extern Cam_cam *g_79f574;
float FUN_4493e0();
float FUN_40f140(Vec3_cam *a, Vec3_cam *b);
void FUN_40f480(Vec3_cam *out, Vec3_cam *a, Vec3_cam *b, float t);
void FUN_40f180(Vec3_cam *out, Vec3_cam *a, float ta, Vec3_cam *b, float tb);
void FUN_40a310(Vec3_cam *v);
void FUN_409df0(int);
void FUN_409e00(int);
void FUN_40a980(float, float, float, float, float, float);
void FUN_40a240();

void FUN_482f20()
{
    Cam_cam *c = g_79f574;
    float t = FUN_4493e0();
    if (FUN_40f140(&c->vf8, &c->v390) > 10.0f || FUN_40f140(&c->v104, &c->v39c) > 10.0f)
    {
        c->v384 = c->v128;
        c->v3a8 = c->vd4;
        c->v390 = c->vf8;
        c->v39c = c->v104;
    }
    Vec3_cam ang;
    Vec3_cam pos;
    FUN_40f480(&ang, &c->v384, &c->v128, t);
    FUN_40f180(&pos, &c->vf8, t, &c->v390, 1.0f - t);
    FUN_409f30();
    FUN_40a440(0.0f - ang.z);
    FUN_40a3e0(0.0f - ang.x);
    FUN_40a410(0.0f - ang.y);
    FUN_40a310(&pos);
    c->m180 = c->m140;
    FUN_40a0d0(&c->m140);
    FUN_409df0(0);
    FUN_409e00(0);
    FUN_40a010();
    c->v384 = c->v128;
    c->v390 = c->vf8;
    c->v39c = c->v104;
}

void FUN_485470(Cam_cam *c)
{
    c->vf8 = c->ve0;
    c->v104 = c->vec;
    c->vd4 = c->ve0;
    c->f34c = 1;
    FUN_484df0(c);
    FUN_409ef0();
    FUN_483c10(c);
    FUN_40a980(c->fa0, c->fb8, c->fbc, c->fc0, c->fc4, c->fc8);
    FUN_409df0(1);
    FUN_409e00(1);
    FUN_40a010();
    FUN_482f20();
    FUN_409f90(&c->m140);
    FUN_40a240();
    FUN_40a0d0(&c->m1c0);
    FUN_40a010();
    c->fb4 = 240.0f / (float)tan(c->fa0 * 0.5f);
    c->fb0 = 320.0f / (float)tan(c->fa4 * 0.5f);
}

extern Preset_cam g_5b4a30[];
extern char g_5ba4e0[];
extern char g_5b5080[];
extern float g_740c8c;
extern float g_740c90;
void FUN_40a060(Mat_cam *m);
void FUN_449a60(void *dst, const void *src, unsigned int n);

// NONMATCHING: camera reset, constant scheduling and preset copies differ (0.75)
void FUN_484ee0(Cam_cam *c)
{
    c->f80 = 1.1235f;
    c->f84 = 0.5f;
    c->f88 = 3.2e+03f;
    c->pos.x = 0.0f;
    c->pos.y = 0.0f;
    c->pos.z = 0.0f;
    c->ang.x = 0.0f;
    c->ang.y = 0.0f;
    c->ang.z = 0.0f;
    c->f8c = 0.0f;
    c->f90 = 0.0f;
    c->f94 = 0;
    FUN_40a060(&c->m40);
    c->fb8 = g_740c8c / g_740c90;
    c->fbc = 0.1f;
    c->fc0 = 5000.0f;
    c->b34b = 30;
    c->b34a = 30;
    if (!FUN_4872e0() || !FUN_487310())
    {
        c->fac = c->fa4 = c->fa8 = 0.87266463f;
        FUN_483c10(c);
        Preset_cam *p = &g_5b4a30[c->b34a];
        c->v110 = p->v0;
        c->ve0 = p->v0;
        c->v11c = p->vc;
        c->vec = p->vc;
    }
    c->v390 = c->vf8;
    c->v3a8 = c->vd4;
    c->v39c = c->v104;
    Preset_cam *p = &g_5b4a30[c->b34a];
    c->v384.x = 0.0f;
    c->v384.y = 0.0f;
    c->v384.z = 0.0f;
    c->fcc = p->f18;
    c->fd0 = p->f1c;
    c->fc4 = p->f18;
    c->fc8 = p->f1c;
    c->f35c = c->f358 = p->f28;
    c->w33c = 0;
    c->w368 = 0;
    c->w33e = 0;
    c->w340 = 0;
    c->w342 = 0;
    c->w344 = 0;
    c->w346 = 0;
    c->w348 = 0;
    c->f34c = p->f30;
    FUN_409f30();
    FUN_40a0d0(&c->m140);
    FUN_40a0d0(&c->m180);
    FUN_40a0d0(&c->m1c0);
    FUN_40a0d0(&c->m200);
    FUN_40a0d0(&c->m240);
    FUN_40a0d0(&c->m280);
    FUN_40a0d0(&c->m2c0);
    FUN_40a010();
    FUN_449a60(g_818fe8, g_5b4a30, 0x64c);
    FUN_449a60(g_818bb0, g_5ba4e0, 0x438);
    FUN_449a60(g_813750, g_5b5080, 0x5460);
    memset(c->hist, 0, sizeof(c->hist));
    c->v36c.z = 0.0f;
    c->v36c.y = 0.0f;
    c->v36c.x = 0.0f;
    c->f354 = 0;
    c->f378 = 0;
    c->f37c = 0;
    c->f380 = 1.0f;
    FUN_484bd0(c);
}
KEEP_FUNCTION(FUN_484ee0)
