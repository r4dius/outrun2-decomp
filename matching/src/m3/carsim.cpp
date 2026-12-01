// AI car physics step (FUN_4a8100) and its helpers.
#include "matching.h"
#include <string.h>
#include <stdlib.h>

struct Vec3_m3cv
{
    float x, y, z;
};

struct Mat_m3cv
{
    float m[16];
};

struct Key_m3cv
{
    int k0;
    int k1;
    short seg;
    short pad;
    int k3;
};

struct Tune_m3cv
{
    float mass;
    char pad4[0x130 - 0x4];
    float base;
    char pad134[0x214 - 0x134];
    float f214;
    char pad218[0x4c0 - 0x218];
    float f4c0;
    char pad4c4[0x50c - 0x4c4];
    float f50c;
    char pad510[0x558 - 0x510];
    float f558;
    char pad55c[0x5a4 - 0x55c];
    float f5a4;
    char pad5a8[0xed8 - 0x5a8];
    float fed8;
    char padedc[0xf24 - 0xedc];
    float ff24;
    char padf28[0x10a0 - 0xf28];
    unsigned int top;
    char pad10a4[0x1db0 - 0x10a4];
    float lo0;
    char pad1db4[0x1dfc - 0x1db4];
    float lo1;
    char pad1e00[0x1e48 - 0x1e00];
    float hi0;
    char pad1e4c[0x1e94 - 0x1e4c];
    float hi1;
    char pad1e98[0x1ee0 - 0x1e98];
    float lo2;
    char pad1ee4[0x1f2c - 0x1ee4];
    float lo3;
    char pad1f30[0x1f78 - 0x1f30];
    float hi2;
    char pad1f7c[0x1fc4 - 0x1f7c];
    float hi3;
    char pad1fc8[0x2010 - 0x1fc8];
    float f2010;
    char pad2014[0x205c - 0x2014];
    float f205c;
    char pad2060[0x20a8 - 0x2060];
    float f20a8;
    char pad20ac[0x22bc - 0x20ac];
    float f22bc;
    char pad22c0[0x2308 - 0x22c0];
    float f2308;
    char pad230c[0x2354 - 0x230c];
    float f2354;
    char pad2358[0x23a0 - 0x2358];
    float f23a0;
    char pad23a4[0x23ec - 0x23a4];
    float f23ec;
    char pad23f0[0x2438 - 0x23f0];
    float f2438;
};

struct Wheel_m3cv
{
    unsigned char flags;
    char pad1[0x4 - 0x1];
    float x;
    float y;
    float z;
    int f10;
    int f14;
    char pad18[0x28 - 0x18];
    float f28;
    float f2c;
    short spin;
    char pad32[0x7c - 0x32];
    Vec3_m3cv f7c;
    Vec3_m3cv f88;
    Vec3_m3cv f94;
    Vec3_m3cv fa0;
    char padac[0xf4 - 0xac];
};

struct Body_m3cv
{
    char pad0[0x10];
    Mat_m3cv m10;
    Vec3_m3cv f50;
    Vec3_m3cv vel;
    Vec3_m3cv f68;
    Vec3_m3cv f74;
    char pad80[0xc0 - 0x80];
    Vec3_m3cv force;
    Vec3_m3cv torque;
    char padd8[0x100 - 0xd8];
    Mat_m3cv m100;
    char pad140[0x144 - 0x140];
    float f144;
    char pad148[0x14c - 0x148];
    Vec3_m3cv f14c;
    char pad158[0x1e0 - 0x158];
    Mat_m3cv m1e0;
    Vec3_m3cv f220;
    Vec3_m3cv f22c;
    Vec3_m3cv f238;
    char pad244[0x248 - 0x244];
    Wheel_m3cv *wheels[4];
    Wheel_m3cv w[4];
    Vec3_m3cv up;
    char pad634[0x640 - 0x634];
    Vec3_m3cv f640;
    char pad64c[0x700 - 0x64c];
};

struct Car_m3cv
{
    int id;
    unsigned int f4;
    unsigned int f8;
    char padc[0x11 - 0xc];
    signed char b11;
    char pad12[0x14 - 0x12];
    Vec3_m3cv pos;
    Vec3_m3cv vel;
    short rotX;
    short rotY;
    short rotZ;
    short s32;
    char pad34[0x40 - 0x34];
    short s40;
    short s42;
    short s44;
    short s46;
    char pad48[0x4e - 0x48];
    short steer;
    char pad50[0x5c - 0x50];
    Key_m3cv key;
    char pad6c[0x70 - 0x6c];
    Mat_m3cv f70;
    char padb0[0x134 - 0xb0];
    float h0;
    char pad138[0x140 - 0x138];
    float h1;
    char pad144[0x14c - 0x144];
    float h2;
    char pad150[0x158 - 0x150];
    float h3;
    char pad15c[0x160 - 0x15c];
    short s160;
    char pad162[0x178 - 0x162];
    float f178;
    char pad17c[0x1c0 - 0x17c];
    int lane;
    float speed;
    float f1c8;
    float f1cc;
    char pad1d0[0x1f4 - 0x1d0];
    unsigned int f1f4;
    float f1f8;
    char pad1fc[0x202 - 0x1fc];
    short s202;
    char pad204[0x208 - 0x204];
    unsigned int gear;
    char pad20c[0x234 - 0x20c];
    int wa[4];
    unsigned int f244;
    char pad248[0x24c - 0x248];
    int wb[4];
    char pad25c[0x260 - 0x25c];
    unsigned short w260;
    unsigned short w262;
    float f264;
    float f268;
    float f26c;
    char pad270[0x283 - 0x270];
    unsigned char b283;
    char pad284[0x286 - 0x284];
    short s286;
    short s288;
    char pad28a[0x28c - 0x28a];
    float f28c;
    int f290;
    short s294;
    char pad296[0x2a0 - 0x296];
    float f2a0;
    char pad2a4[0x2ac - 0x2a4];
    float f2ac;
    float f2b0;
    Tune_m3cv *tune;
    char pad2b8[0x2c8 - 0x2b8];
    float f2c8;
    char pad2cc[0x2f0 - 0x2cc];
    unsigned int f2f0;
    char pad2f4[0x2f8 - 0x2f4];
    float f2f8;
    char pad2fc[0xd22 - 0x2fc];
    signed char bd22;
    char padd23[0xd36 - 0xd23];
    signed char aggr;
    char padd37[0xd38 - 0xd37];
    float fd38;
    float fd3c;
    float fd40;
    short wd44;
    short wd46;
    short wd48;
    short wd4a;
    short heading;
    short target;
    unsigned short wd50;
    char padd52[0xd54 - 0xd52];
    float fd54;
    char padd58[0xd5c - 0xd58];
    Vec3_m3cv vd5c;
    short wd68;
    short wd6a;
    Vec3_m3cv vd6c;
    short wd78;
    char padd7a[0xd7c - 0xd7a];
    Key_m3cv kd7c;
    char padd8c[0xd90 - 0xd8c];
    int fd90;
    char padd94[0xda4 - 0xd94];
    signed char bda4;
    char padda5[0xdbc - 0xda5];
    float dt;
    float fdc0;
    float fdc4;
    char paddc8[0xdfc - 0xdc8];
    int fdfc;
    int fe00;
    float fe04;
    char pade08[0xe0c - 0xe08];
    float fe0c;
    char pade10[0xe88 - 0xe10];
    int fe88;
    int fe8c;
    int fe90;
    float fe94;
    float fe98;
    char pade9c[0xea0 - 0xe9c];
};
struct Body_4a69f0;
struct Car_46c6e0;

extern int g_78026c;
extern int g_780258;
extern const float g_628254;
extern const float g_628064;
extern const float g_62806c;
extern const float g_619a34;

float __fastcall FUN_4493a0(int v);
float FUN_449360(float v);
float FUN_449390(float v);
short FUN_49b2d0_s();
void FUN_409ef0();
void FUN_40a010();
void FUN_40a0a0();
void FUN_40a100(Mat_m3cv *m);
void FUN_40a170(Mat_m3cv *m);
void FUN_40a220(Mat_m3cv *m);
void FUN_40a410(float a);
void FUN_40a7d0(Vec3_m3cv *out, const Vec3_m3cv *v);
void FUN_40a820(Vec3_m3cv *out, const Vec3_m3cv *v);
void FUN_40ef00(Vec3_m3cv *v);
float FUN_40eeb0(Vec3_m3cv *v);
void FUN_40ef10(Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_40efa0(Vec3_m3cv *out, const Vec3_m3cv *a, const Vec3_m3cv *b);
float FUN_40efd0(const Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_40f050(Vec3_m3cv *out, const Vec3_m3cv *v, float s);
void FUN_40f080(Vec3_m3cv *out, const Vec3_m3cv *v, float s);
float FUN_40f0e0(const Vec3_m3cv *v);
void FUN_40f1f0(Vec3_m3cv *out, const Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_40f280(Vec3_m3cv *out, const Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_517010(Body_m3cv *b, Vec3_m3cv *at, Vec3_m3cv *v, int mode);
void FUN_517410(void *b, float dt);
void FUN_5184b0(Car_m3cv *c, Body_m3cv *b);
void FUN_4a4010(Car_m3cv *c);
void FUN_4a61f0(Body_m3cv *b, Car_m3cv *c);
struct Body_4a69f0;
struct Car_46c6e0;
void FUN_4a62e0(Body_4a69f0 *b, Car_46c6e0 *c);
void FUN_4a0c70(Car_m3cv *c, Body_m3cv *b);
void FUN_4a2fa0(Car_m3cv *c, Body_m3cv *b);
void FUN_4a3310(Body_m3cv *b, Car_m3cv *c);
void FUN_4a3950(Car_m3cv *c, Body_m3cv *b);
void FUN_519830(Car_m3cv *c, Body_m3cv *b);
void FUN_4a1b70(Car_m3cv *c, Body_m3cv *b);
void FUN_4a1a90(Car_m3cv *c, Body_m3cv *b);
void FUN_4a63c0(Body_4a69f0 *b, Car_46c6e0 *c);
void FUN_4a65c0(Body_4a69f0 *b, Car_46c6e0 *c);
void FUN_4a1140(Body_4a69f0 *b, Car_46c6e0 *c);
void FUN_4a1680(Body_m3cv *b, Car_m3cv *c);
void FUN_458e40(Car_m3cv *c);
struct Car_46c6e0;
void FUN_4a4830(Car_46c6e0 *);
#define FUN_4a4830(a0) FUN_4a4830((Car_46c6e0 *)(a0))
void FUN_4a4900(Car_m3cv *c);
void FUN_4a4ba0(Car_m3cv *c);
void FUN_4a2400(Car_m3cv *c);
void FUN_4a25f0(Car_m3cv *c);
void FUN_4a2650(Car_m3cv *c);
void FUN_4a2d70(Car_m3cv *c);
void FUN_4a2910(Car_m3cv *c);
void FUN_4a3d40(Car_m3cv *c);
void FUN_4a45f0(Car_m3cv *c);
void FUN_46eb40(Car_m3cv *c);
void FUN_4a4710(Car_m3cv *c);
bool FUN_4962a0();
void FUN_47f780(Car_m3cv *c);
void FUN_4671d0(Car_m3cv *c);
void FUN_479670(Car_m3cv *c);

void FUN_4a3c60(Body_m3cv *b, float k)
{
    Vec3_m3cv d, a, t;
    a = b->vel;
    FUN_40f050(&t, &b->force, 0.016611295f);
    FUN_40ef10(&t, &b->f14c);
    FUN_40efa0(&d, &t, &a);
    FUN_40f050(&d, &d, 60.2f);
    FUN_40ef00(&a);
    FUN_40f280(&d, &d, &a);
    float v = FUN_40eeb0(&d) - k;
    float s = v;
    if (g_619a34 > v)
        s = 0.0f;
    FUN_40f050(&d, &d, 0.0f - s);
    FUN_40ef10(&b->force, &d);
}

// NONMATCHING: 0.73: register choice around the two angle scalings and the vector copies
void FUN_4a5470(Car_m3cv *c, Body_m3cv *b)
{
    if (c->fe90 || c->fe88 <= 0 || c->fe8c < 0x1e)
        return;
    int h = c->fe8c / 2;
    float r;
    if (c->fe88 >= h)
        r = 2.0f - (float)c->fe88 / (float)h;
    else
        r = (float)c->fe88 / (float)h;
    float k = r / (c->fe98 * 0.13333334f);
    if (0.0f > k)
        k = 0.0f;
    else if (k > g_62806c)
        k = g_62806c;
    short ref = c->heading;
    int d = (short)(c->target - ref);
    if (abs(d) > 0x400 && (float)d * c->fe94 >= 0.0f)
        ref += d / 2;
    Vec3_m3cv v = b->vel;
    float len = FUN_40f0e0(&v);
    FUN_409ef0();
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0((short)(int)((float)(short)(ref - c->s160) * k)) * g_628254);
    FUN_40a820(&v, &v);
    FUN_40f280(&v, &v, &b->up);
    FUN_40f080(&v, &v, len);
    b->vel = v;
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0((short)(int)((float)(short)(ref - c->rotY) * k)) * g_628254);
    FUN_40a220(&b->m10);
    FUN_40a100(&b->m10);
    FUN_40a010();
}

// NONMATCHING: 0.90: ours keeps &b->vel in esi and swaps the stack slots of the wheel pointer and the gear factor
void FUN_4a0000(Car_m3cv *c, Body_m3cv *b)
{
    unsigned int m;
    if (!(0.0f >= c->f2c8) && (m = (c->f2f0 >> 2) & 0x1f) != 3 && m != 6 && m != 7)
        return;
    FUN_40a170(&b->m10);
    for (unsigned int i = 0; i < 4; i++)
    {
        Wheel_m3cv *w = b->wheels[i];
        if (w->flags & 3)
            continue;
        if (i < 2 && ((b->w[2].flags & 1) || (b->w[3].flags & 1)))
            continue;
        Vec3_m3cv p, f;
        p.x = w->x;
        p.y = w->f2c;
        p.z = w->z;
        FUN_40a7d0(&p, &p);
        FUN_517010(b, &w->f88, &p, 3);
        FUN_517010(b, &w->f7c, &p, 3);
        FUN_517010(b, &w->fa0, &p, 1);
        FUN_517010(b, &w->f94, &p, 1);
        f = w->f7c;
        if (!(FUN_40efd0(&b->vel, &f) > g_619a34))
            continue;
        if ((unsigned int)c->gear > 0)
        {
            float g;
            if (c->gear == c->tune->top && c->b11 >= 0xf && 0.975f > c->f2a0)
                g = c->fdc0;
            else
                g = *(float *)((char *)c->tune + (c->gear + 0x7b) * 0x4c) * c->fdc0;
            g -= g_62806c;
            if (0.0f > g)
                g = 0.0f;
            FUN_40f050(&f, &f, g);
        }
        FUN_40f1f0(&f, &f, &b->vel);
        FUN_517010(b, &p, &f, 1);
    }
}

// NONMATCHING: 0.98: ours keeps the blended steer factor in a stack slot as well as in fd54
void FUN_4a7ec0(Car_m3cv *c, Body_m3cv *b)
{
    float s = FUN_449390(FUN_449360(FUN_4493a0(c->steer) * g_628254));
    float t = 0.0f;
    if ((unsigned int)c->f1f4 > 0)
        t = s;
    float m = (t - c->fd54) * g_628064 + c->fd54;
    c->fd54 = m;
    if (0.0f > m)
        m = 0.0f;
    else if (m > g_62806c)
        m = g_62806c;
    c->fd54 = m;
    FUN_40f050(&b->force, &b->force, m);
    FUN_40f050(&b->torque, &b->torque, c->fd54);
    if (c->aggr <= 0)
    {
        float h = (c->tune->ff24 + c->tune->fed8) * 0.5f;
        FUN_4a3c60(b, (h * c->fdc4 + 2.0f) * 9.80665f);
    }
    FUN_5184b0(c, b);
    b->f74 = b->f22c;
    b->f68 = b->f238;
    FUN_4a0000(c, b);
    unsigned int md;
    if (c->f2c8 > 0.0001f && (md = (c->f2f0 >> 2) & 0x1f) != 3 && md != 6)
    {
        Vec3_m3cv z;
        z.x = 0.0f;
        z.y = 0.0f;
        z.z = 0.0f;
        b->force = z;
        b->torque = z;
    }
    else if (0.6921373f > c->speed)
    {
        float f = (c->speed - 0.23071244f) * 2.1671999f;
        if (0.0f > f)
            f = 0.0f;
        else if (f > g_62806c)
            f = g_62806c;
        FUN_40f050(&b->force, &b->force, f);
        FUN_40f050(&b->torque, &b->torque, f);
    }
    FUN_4a5470(c, b);
    FUN_4a62e0((Body_4a69f0 *)b, (Car_46c6e0 *)c);
    FUN_4a0c70(c, b);
    FUN_517410(b, c->dt);
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_4a8100(Car_m3cv *c, Body_m3cv *pre, Body_m3cv *b)
{
    int m = g_78026c;
    short t = FUN_49b2d0_s();
    if (m == 13 || (m == 16 && t > 60))
    {
        c->f4 |= 8;
        *(int *)pre = 0;
    }
    else
    {
        c->f4 &= ~8;
        *(int *)pre = 1;
    }
    FUN_4a4010(c);
    FUN_4a61f0(pre, c);
    FUN_4a0000(c, pre);
    memcpy((char *)pre + 0xf0, pre, 0xf0);
    FUN_517410((char *)pre + 0xf0, c->dt);
    FUN_4a2fa0(c, b);
    FUN_4a3310(b, c);
    FUN_4a3950(c, b);
    FUN_4a7ec0(c, b);
    b->wheels[0]->f28 = b->wheels[0]->y - c->tune->f558;
    b->wheels[1]->f28 = b->wheels[1]->y - c->tune->f558;
    b->wheels[2]->f28 = b->wheels[2]->y - c->tune->f5a4;
    b->wheels[3]->f28 = b->wheels[3]->y - c->tune->f5a4;
    FUN_519830(c, b);
    FUN_4a1b70(c, b);
    FUN_4a1a90(c, b);
    FUN_4a63c0((Body_4a69f0 *)b, (Car_46c6e0 *)c);
    FUN_4a65c0((Body_4a69f0 *)b, (Car_46c6e0 *)c);
    FUN_4a1140((Body_4a69f0 *)b, (Car_46c6e0 *)c);
    FUN_4a1680(b, c);
    FUN_458e40(c);
    FUN_4a4830(c);
    FUN_4a4900(c);
    FUN_4a4ba0(c);
    FUN_4a2400(c);
    FUN_4a25f0(c);
    FUN_4a2650(c);
    FUN_4a2d70(c);
    FUN_4a2910(c);
    FUN_4a3d40(c);
    FUN_4a45f0(c);
    FUN_46eb40(c);
    FUN_4a4710(c);
    if (g_780258 == 7 || FUN_4962a0())
        FUN_4671d0(c);
    else
        FUN_47f780(c);
    FUN_479670(c);
    if (c->bd22 > 0)
        c->bd22--;
    c->s40 = b->w[0].spin;
    c->s42 = b->w[1].spin;
    c->s44 = b->w[2].spin;
    c->s46 = b->w[3].spin;
    if (c->bda4 > 0)
        c->bda4--;
    if (c->fd90 > 0)
        c->fd90--;
}
KEEP_FUNCTION(FUN_4a8100)

extern float g_841bd0[][30];
extern const float g_628110;
extern const float g_6282c0;
extern const float g_62813c;

float FUN_449330(float y, float x);
float FUN_449370(float v);
float FUN_449380(float v);
short __stdcall FUN_4493b0(float v);
void FUN_409f30();
void FUN_40a020();
void FUN_40a0d0(Mat_m3cv *m);
void FUN_40a550(const Vec3_m3cv *axis, float a);
void FUN_40a8a0(Vec3_m3cv *out, const Vec3_m3cv *v);
void FUN_40eff0(Vec3_m3cv *out, const Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_4a0f90(Mat_m3cv *m, Vec3_m3cv *v);
int FUN_43d920(int *a, int *b, Key_m3cv *k, int lane);
unsigned short FUN_43d470(int track);
unsigned short FUN_43d340(int a, int track);
int FUN_453720(int);

void FUN_4a2d70(Car_m3cv *c)
{
    if (!(c->f4 & 1))
        return;
    int k = c->id - 8;
    c->f1cc = 0.0f;
    for (int i = 29; i > 0; i--)
    {
        g_841bd0[k][i] = g_841bd0[k][i - 1];
        c->f1cc += g_841bd0[k][i];
    }
    g_841bd0[k][0] = c->f1c8 * 1e+03f;
    c->f1cc = (g_841bd0[k][0] + c->f1cc) * 0.033333335f;
}

// NONMATCHING: written with its caller FUN_4a8100 (car in eax), not compared in detail yet
void FUN_4a3d40(Car_m3cv *c)
{
    if (c->b283 > 0)
        c->wd50 = 0;
    unsigned short n = c->wd50;
    short lim = (short)((0x1c0 - n) << 5);
    if (lim < 0x2800)
        lim = 0x2800;
    short h = c->heading;
    int d1 = (short)(c->s160 - h);
    short d2 = c->rotY - h;
    int l = lim;
    if (abs(d1) <= l)
    {
        c->wd50 = 0;
        return;
    }
    c->wd50 = n + 1;
    if (abs(d1) > 0x2000)
    {
        Vec3_m3cv v = c->vel;
        float len = FUN_40eeb0(&v);
        Vec3_m3cv dir;
        dir.x = -FUN_449360(FUN_4493a0(c->heading) * g_628254);
        dir.y = 0.0f;
        dir.z = -FUN_449370(FUN_4493a0(c->heading) * g_628254);
        FUN_40f280(&v, &v, &dir);
        FUN_40f050(&v, &v, len);
        int a = 0x4000 - (0x4000 - l) / 4;
        float s = FUN_449360(FUN_4493a0(a) * g_628254);
        float co = FUN_449370(FUN_4493a0(a) * g_628254);
        FUN_40f050(&dir, &dir, co);
        FUN_40f050(&v, &v, s);
        FUN_40ef10(&v, &dir);
        c->vel = v;
    }
    int e = d2;
    if (abs(e) <= l)
        return;
    int r;
    if (e < -l)
        r = -l;
    else if (d2 > lim)
        r = l;
    else
        r = e;
    FUN_409f30();
    FUN_40a410(FUN_4493a0((short)(r - d2)) * g_628254);
    FUN_40a220(&c->f70);
    FUN_40a100(&c->f70);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4a3d40)



// NONMATCHING: 0.95: ours loads c->f244 before the stack cleanup instead of testing it in memory
void FUN_4a0200(Body_m3cv *b, Car_m3cv *c)
{
    Vec3_m3cv v = b->vel;
    float h = FUN_449380(v.x * v.x + v.z * v.z);
    v.x = -(FUN_449360(FUN_4493a0(c->s286) * g_628254) * h);
    v.z = -(FUN_449370(FUN_4493a0(c->s286) * g_628254) * h);
    b->vel = v;
    if ((c->f244 & 0xf00002) && abs(c->rotY - c->s294) < 0x800)
        return;
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0(c->s288 / 30) * g_628254);
    FUN_40a220(&b->m10);
    FUN_40a100(&b->m10);
}

// NONMATCHING: written with its caller FUN_4a8100 (car in ebx), not compared in detail yet
void FUN_4a4900(Car_m3cv *c)
{
    Key_m3cv k1 = c->key;
    Key_m3cv k2 = c->key;
    k1.seg += 8;
    k2.seg -= 8;
    float g = g_62806c;
    unsigned short end = FUN_43d470(c->key.k0);
    if (k1.seg > (short)end)
        k1.seg = end;
    if (k2.seg < 0)
        k2.seg = 0;
    int a0, b0, a1, b1, a2, b2;
    if (FUN_43d920(&a0, &b0, &c->key, c->lane) > 0 && FUN_43d920(&a1, &b1, &k1, c->lane) > 0 && FUN_43d920(&a2, &b2, &k2, c->lane) > 0)
    {
        unsigned short h0 = FUN_43d340(a0, c->key.k0);
        short d1 = FUN_43d340(a1, c->key.k0) - h0;
        short d2 = FUN_43d340(a2, c->key.k0) - h0;
        short t;
        if (!c->key.k0)
        {
            t = abs(d1) + abs(d2);
        }
        else
        {
            t = d1 - d2;
            if (t < 0)
                t = -t;
        }
        if (t < 0x800)
            t = 0x800;
        else if (t > 0x1e00)
            t = 0x1e00;
        g = g_62806c - (float)(t - 0x800) * 0.00017755682f;
    }
    float d = g - c->fe0c;
    if ((-0.1f) > d)
        d = (-0.1f);
    else if (d > 0.01f)
        d = 0.01f;
    float f = d + c->fe0c;
    c->fe0c = f;
    if (!c->b283 && !(c->f2c8 > 0.0f) && !(c->f2f8 > 0.0f) && c->aggr <= 0 && c->w260 > c->w262 && !(f > 0.9f))
    {
        if (FUN_453720(1) < 0xc0)
            c->fdfc++;
        c->fe00++;
    }
    float q = 0.0f;
    if (c->fe00 >= 10)
        q = (float)c->fdfc / (float)c->fe00;
    q = (q - g_62813c) * 4.9999995f;
    if (0.0f > q)
        q = 0.0f;
    else if (q > g_62806c)
        q = g_62806c;
    c->fe04 = q;
    if (c->fe00 < 1000)
        c->fe04 = (float)c->fe00 * q * 0.001f;
}

// NONMATCHING: written with its caller FUN_4a8100 (car in ecx, body in eax), not compared in detail yet
void FUN_4a3950(Car_m3cv *c, Body_m3cv *b)
{
    if (c->steer < -0x4000 || c->steer > 0x4000 || !((unsigned int)c->f1f4 > 0))
        return;
    FUN_409ef0();
    float sp = FUN_40f0e0(&b->f14c);
    float a = FUN_4493a0(c->wd44 + c->s32) * g_628254;
    float w = FUN_4493a0(c->wd46) * g_628254;
    float sg = g_62806c;
    if (!(a > w))
        sg = (-1.0f);
    float base = sg;
    if (FUN_449390(w) > 1.5707964f)
        base = sg * (-1.0f);
    float off = base * 1.5707964f;
    float s0 = off + a;
    float s1 = off + w;
    float yaw, rate;
    if (s0 != s1)
    {
        float wb = c->tune->base;
        float d = s0 - s1;
        float r0 = FUN_449390(FUN_449360(s1) * wb / FUN_449360(d));
        float x = FUN_449370(s1) * wb;
        float y = FUN_449370(d) * r0 + x;
        float r1 = FUN_449330(FUN_449360(s0) * r0, y);
        float rr = FUN_449390(FUN_449360(s1) * wb / FUN_449360(r1));
        rate = sp / rr;
        yaw = s0 - r1;
        (void)r1;
    }
    else
    {
        yaw = s0 - off;
        rate = 0.0f;
    }
    float dy = (yaw - c->fd40) * g_628110;
    b->torque.x = 0.0f;
    b->torque.y = (0.0f - rate - dy - b->f144) * g_628110;
    b->torque.z = 0.0f;
    c->fd40 = yaw;
    FUN_40a020();
    FUN_40a550(&b->up, yaw);
    FUN_40a220(&b->m100);
    FUN_40a220(&b->m1e0);
    Vec3_m3cv f, g, h;
    f.x = 0.0f;
    f.y = 0.0f;
    f.z = 0.0f - sp;
    FUN_40a820(&f, &f);
    FUN_40efa0(&g, &f, &b->f14c);
    FUN_40f280(&g, &g, &b->up);
    FUN_40f050(&b->force, &g, 60.2f);
    (void)h;
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4a3950)

struct Res_m3cv
{
    Vec3_m3cv v0;
    float fc;
    char pad10[0x18 - 0x10];
    float yaw;
    char pad1c[0x20 - 0x1c];
    Vec3_m3cv pos;
    char pad2c[0x64 - 0x2c];
};

extern const float g_5c3694;

int FUN_44dc50(int);
int FUN_43d4a0(int);
void FUN_43e3b0(Res_m3cv *out, Key_m3cv *k, int lane);
float FUN_40f140(const Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_504900(Car_m3cv *c, Body_m3cv *b, int n);

// NONMATCHING: written with its caller FUN_4a7ec0 (car in esi, body in edi), not compared in detail yet
void FUN_4a0c70(Car_m3cv *c, Body_m3cv *b)
{
    if (c->wd68 <= 0)
        return;
    c->wd68--;
    c->wd50 = 0;
    c->wd44 = 0;
    c->wd46 = 0;
    b->f74.x = 0.0f;
    b->f74.z = 0.0f;
    b->f68.z = 0.0f;
    Vec3_m3cv z;
    z.x = 0.0f;
    z.y = 0.0f;
    z.z = 0.0f;
    if (c->wd68 <= 0)
    {
        b->vel = z;
        b->f50 = z;
        b->force = z;
        b->torque = z;
        FUN_504900(c, b, 1);
        return;
    }
    int t = FUN_44dc50(c->key.k3);
    if ((t == 0x1c || t == 0x12) && !c->key.k0)
    {
        Key_m3cv k = c->kd7c;
        if ((c->f4 & 0x20000) && c->wd68 <= c->wd6a * 3 / 4)
        {
            Res_m3cv r1, r2;
            FUN_43e3b0(&r1, &k, 0);
            FUN_43e3b0(&r2, &k, FUN_43d4a0(r1.v0.x != 0.0f));
            if (FUN_40f140(&r1.pos, &c->pos) >= FUN_40f140(&r2.pos, &c->pos))
            {
                c->wd78 = FUN_4493b0(r1.yaw * g_6282c0);
                c->vd6c = r1.v0;
            }
            else
            {
                c->wd78 = FUN_4493b0(r2.yaw * g_6282c0);
                c->vd6c = r2.v0;
            }
        }
    }
    Vec3_m3cv d;
    FUN_40efa0(&d, &c->vd6c, &c->pos);
    FUN_40f050(&d, &d, g_62806c / (float)c->wd68);
    FUN_40f050(&d, &d, 3624.04f);
    b->force = d;
    unsigned int m = (c->f2f0 >> 2) & 0x1f;
    if (m == 2 || m == 5)
    {
        b->vel.z = 0.0f;
        b->vel.x = 0.0f;
        b->force.y = 0.0f;
    }
    else
        b->vel = z;
    int r = (short)(c->wd78 - c->rotY) / c->wd68;
    b->f50.y = 0.0f;
    b->torque.x = 0.0f;
    b->torque.z = 0.0f;
    b->torque.y = FUN_4493a0((short)r) * g_628254 * g_5c3694;
}
KEEP_FUNCTION(FUN_4a0c70)

extern const float g_62812c;

void FUN_40ef40(Vec3_m3cv *out, const Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_40ef70(Vec3_m3cv *a, const Vec3_m3cv *b);
void FUN_40a2d0(const Vec3_m3cv *v);

static __forceinline void Snap_m3cv(Car_m3cv *c, Vec3_m3cv *d)
{
    Key_m3cv k1 = c->key;
    Key_m3cv k2 = c->key;
    Res_m3cv r1, r2;
    k1.k1 = 100;
    FUN_43e3b0(&r1, &k1, c->lane);
    k2.k1 = 101;
    FUN_43e3b0(&r2, &k2, c->lane);
    if (FUN_40f140(&c->pos, &r2.pos) <= FUN_40f140(&c->pos, &r1.pos))
        FUN_40efa0(d, &r2.pos, &c->pos);
    else
        FUN_40efa0(d, &r1.pos, &c->pos);
}

// NONMATCHING: written with its caller FUN_4a62e0 (car in ecx, body in eax), not compared in detail yet
void FUN_4a08f0(Car_m3cv *c, Body_m3cv *b)
{
    if (*((unsigned char *)c + 6) & 1)
    {
        FUN_4a0200(b, c);
        c->f290 = 0;
        return;
    }
    Vec3_m3cv a, h, d, v, w;
    a.y = 0.0f;
    a.x = -FUN_449360(FUN_4493a0(c->heading) * g_628254);
    a.z = -FUN_449370(FUN_4493a0(c->heading) * g_628254);
    FUN_40f280(&a, &a, &b->up);
    FUN_40ef00(&a);
    h.y = 0.0f;
    h.x = -FUN_449360(FUN_4493a0(c->target) * g_628254);
    h.z = -FUN_449370(FUN_4493a0(c->target) * g_628254);
    FUN_40f280(&h, &h, &b->up);
    FUN_40ef00(&h);
    FUN_40efa0(&d, &c->vd5c, &c->pos);
    if (c->key.k0 && c->key.seg < 0x32)
        Snap_m3cv(c, &d);
    FUN_40f280(&d, &d, &a);
    FUN_40f280(&d, &d, &h);
    float l = FUN_40eeb0(&d);
    if (c->b283 > 1)
        l = l * 1.5f / (float)c->b283;
    FUN_40f050(&d, &d, l);
    float s = 0.0f;
    if (c->f28c > l)
        s = FUN_449380(c->f28c * c->f28c - l * l);
    FUN_40f050(&w, &a, s);
    FUN_40ef40(&v, &d, &w);
    FUN_40f050(&v, &v, 60.2f);
    FUN_40f280(&v, &v, &b->up);
    b->vel = v;
    short e = c->target - c->rotY;
    int q = e / c->b283;
    int r = q + (short)(e - q) / c->b283;
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0((short)r) * g_628254);
    FUN_40a220(&b->m10);
    FUN_40a100(&b->m10);
}

// NONMATCHING: written with its caller FUN_4a62e0 (car in eax), not compared in detail yet
void FUN_4a0320(Car_m3cv *c, Body_m3cv *b)
{
    if (*((unsigned char *)c + 6) & 1)
    {
        FUN_4a0200(b, c);
        c->f290 = 0;
        return;
    }
    unsigned short tg = c->target;
    unsigned short hd = c->heading;
    int dd = (short)(tg - hd);
    if (abs(dd) > 0x400 && 0.0f > (float)dd * c->f26c)
        tg = hd;
    short half = (short)(tg - hd) / 2;
    c->s286 += (short)(tg - half - c->s286) / c->b283;
    Vec3_m3cv v = b->vel;
    float h = FUN_449380(v.z * v.z + v.x * v.x);
    v.x = -(FUN_449360(FUN_4493a0(c->s286) * g_628254) * h);
    v.z = -(FUN_449370(FUN_4493a0(c->s286) * g_628254) * h);
    float len = FUN_40f0e0(&v);
    FUN_40f280(&v, &v, &b->up);
    FUN_40f080(&v, &v, len);
    b->vel = v;
    int t = FUN_44dc50(c->key.k3);
    if ((t == 0x1c || t == 0x12) && !c->key.k0 && (c->f4 & 0x20000) && c->b283 <= 0x16)
        c->f290 = 0;
    else
    {
        Vec3_m3cv a, d, p, q, m, f;
        a.y = 0.0f;
        a.x = -FUN_449360(FUN_4493a0(c->heading) * g_628254);
        a.z = -FUN_449370(FUN_4493a0(c->heading) * g_628254);
        FUN_40f280(&a, &a, &b->up);
        FUN_40ef00(&a);
        FUN_40efa0(&d, &c->vd5c, &c->pos);
        if (c->key.k0 && c->key.seg < 0x32)
            Snap_m3cv(c, &d);
        if (!(1.1920929e-07f > FUN_449390(c->f26c)))
        {
            FUN_40f050(&p, &a, (c->f264 + 2.0f) / c->f26c);
            FUN_40f050(&q, &a, (c->f268 - 2.0f) / c->f26c);
            if (FUN_40f0e0(&p) > FUN_40f0e0(&d))
                d = p;
            if (FUN_40f0e0(&d) > FUN_40f0e0(&q))
                d = q;
        }
        FUN_40f050(&m, &b->vel, g_62812c);
        FUN_40f050(&m, &m, g_62806c - (float)c->b283 * 0.033333335f);
        FUN_40ef70(&d, &m);
        FUN_40f280(&d, &d, &a);
        float l = FUN_40eeb0(&d);
        float k = g_62806c - (g_62806c - FUN_449370((float)(c->b283 - 1) * 0.05235988f)) / (g_62806c - FUN_449370((float)c->b283 * 0.05235988f));
        FUN_40f050(&f, &f, k * l);
        FUN_40f280(&f, &f, &b->up);
        if (!(FUN_40f0e0(&f) > l * g_62812c))
        {
            FUN_40a020();
            FUN_40a2d0(&f);
            FUN_40a220(&b->m10);
            FUN_40a0d0(&b->m10);
        }
    }
    short e = tg - c->rotY;
    int q2 = e / c->b283;
    int r = q2 + (short)(e - q2) / c->b283;
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0((short)r) * g_628254);
    FUN_40a220(&b->m10);
    FUN_40a100(&b->m10);
}

extern const float g_7162c4;

void FUN_40a3e0(float a);
void FUN_40a440(float a);
int FUN_582194();


struct Cfg_m3cv
{
    int FUN_55a930();
};

extern Cfg_m3cv g_7f9460;
extern const float g_5b4398;
extern const float g_5c36f4;
extern const float g_5c36f0;
extern const float g_5c36ec;
extern const float g_5b43c8;
extern const float g_6282c4;
extern const float g_5c36e8;
extern const float g_62833c;
extern const float g_5c36e4;
extern const float g_5c36b4;
extern const float g_5c36e0;
extern const float g_628130;

struct Car_46c6e0;
float FUN_4a3260(Car_46c6e0 *, int);
#define FUN_4a3260(a0, a1) ((float)FUN_4a3260((Car_46c6e0 *)(a0), (int)(a1)))
float FUN_46c470();
float FUN_449350(float v);

// NONMATCHING: written with its caller FUN_4a8100 (car in esi, body in ecx), loose first draft
void FUN_4a3310(Body_m3cv *b, Car_m3cv *c)
{
    float s = c->speed;
    if (g_5b4398 > s)
        s = g_5b4398;
    else if (s > g_5c36f4)
        s = g_5c36f4;
    float k = (s - g_5b4398) * g_5c36f0;
    float g0, g1, h0, h1;
    if (c->aggr >= 0xc)
    {
        g0 = c->tune->lo0;
        g1 = c->tune->hi0;
        h0 = c->tune->lo1;
        h1 = c->tune->hi1;
    }
    else
    {
        g0 = c->tune->lo2;
        g1 = c->tune->hi2;
        h0 = c->tune->lo3;
        h1 = c->tune->hi3;
    }
    float grip = (g1 - g0) * k + g0;
    float side = (h1 - h0) * k + h0;
    int slip = FUN_4493b0(FUN_40efd0(&b->f50, &b->up) * g_62812c * g_6282c0);
    int corr = -(short)(int)(FUN_449370(FUN_4493a0(c->wd46) * g_628254) * c->tune->f2010 * (float)slip);
    FUN_4a3260(c, 1);
    short tw = c->wd4a;
    short wh = c->wd46;
    float f;
    if (tw < 0)
    {
        if (wh >= tw)
            f = wh > 0 ? (float)wh * c->tune->f23a0 * g_5c36ec + c->tune->f2354 : c->tune->f23ec;
        else
            f = (float)(wh - tw) * c->tune->f2308 / (float)(-0x4000 - tw) + c->tune->f22bc;
    }
    else if (wh <= tw)
        f = wh < 0 ? c->tune->f2354 - (float)wh * c->tune->f23a0 * g_5c36ec : c->tune->f23ec;
    else
        f = (float)(wh - tw) * c->tune->f2308 / (float)(0x4000 - tw) + c->tune->f22bc;
    f += c->fd38;
    if (0.0f > f)
        f = 0.0f;
    else if (f > g_62806c)
        f = g_62806c;
    float drive = f * grip * c->tune->mass * g_628064;
    if (g_7f9460.FUN_55a930() && g_5b43c8 > FUN_46c470() && !(c->f2f0 & 2))
    {
        int a = c->steer < 0 ? -c->steer : c->steer;
        if (a - 0x250 > 0)
        {
            float m = (float)a * g_5c36e8;
            if (m > g_6282c4)
                m = g_6282c4;
            else if (g_62833c > m)
                m = g_62833c;
            drive *= m;
        }
    }
    float v = c->speed * g_628110;
    float r = drive / (c->tune->mass * g_5c36e4) / (v * v) * c->tune->base;
    short lim = FUN_4493b0(FUN_449350(r) * g_6282c0);
    int st = (int)((float)lim * side);
    int bnd = -wh;
    if (st < 0 ? -st < bnd : st > bnd)
        st = bnd;
    int nd = c->wd48 + ((int)((float)st / side) - c->wd48 + corr) / 4;
    int cap = (int)c->tune->f205c;
    if (nd < -cap)
        nd = -cap;
    else if (nd > cap)
        nd = cap;
    if ((short)nd + wh < -0x3400)
        nd = -0x3400 - wh;
    if ((short)nd + wh > 0x3400)
        nd = 0x3400 - wh;
    c->wd48 = nd;
    c->wd46 = wh + nd;
    float w = c->tune->mass / (g_62806c / c->tune->f214 + g_62806c);
    float q = FUN_4a3260(c, 0);
    float yr = w * g_5c36b4 / (q * w) * v * v;
    float co = FUN_449370(FUN_4493a0(c->wd46) * g_628254) / c->tune->base;
    short ya = FUN_4493b0(FUN_449350(yr / (co - FUN_449360(FUN_4493a0(c->wd46) * g_628254))) * g_6282c0);
    float bl = 0.0f;
    if ((c->s32 - c->wd46) * c->s32 < 0)
    {
        bl = FUN_449390((float)c->s202) * g_5c36e0;
        if (g_619a34 > bl)
            bl = 0.0f;
        else if (bl > g_62806c)
            bl = g_62806c;
    }
    c->fd3c = (bl - c->fd3c) * g_62813c + c->fd3c;
    int target = c->s32;
    int ex = (int)((g_62806c - c->fd3c) * (float)ya);
    int e2 = target - c->wd46;
    if (abs(ex) > abs(e2))
        ex = e2;
    float mix = (float)abs(c->wd48) * g_628130;
    if (mix > g_62806c)
        mix = g_62806c;
    c->wd44 = (short)(int)((g_62806c - mix) * (float)(-ex) + (float)(c->wd46 - target) * mix);
    if (c->b283)
    {
        c->wd44 = 0;
        c->wd46 = 0;
    }
}
