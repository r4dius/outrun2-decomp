// Computer car steering towards the road ahead (FUN_5184b0).
#include "matching.h"
#include <stdlib.h>

struct Vec3_m3as
{
    float x, y, z;
};

struct Key_m3as
{
    int k0;
    int k1;
    int seg;
    int k3;
};

struct Res_m3as
{
    Vec3_m3as v0;
    float fc;
    char pad10[0x18 - 0x10];
    float yaw;
    char pad1c[0x20 - 0x1c];
    Vec3_m3as pos;
    char pad2c[0x64 - 0x2c];
};

struct Tune_m3as
{
    char pad0[0x20f4];
    float turn;
    char pad20f8[0x2140 - 0x20f8];
    float gripIn;
    char pad2144[0x218c - 0x2144];
    float gripOut;
    char pad2190[0x21d8 - 0x2190];
    float k21d8;
    char pad21dc[0x2224 - 0x21dc];
    float k2224;
    char pad2228[0x2270 - 0x2228];
    float k2270;
};

struct Car_m3as
{
    char pad0[0x4e];
    short steer;
    char pad50[0x5c - 0x50];
    Key_m3as key;
    char pad6c[0x160 - 0x6c];
    short yaw;
    char pad162[0x1c0 - 0x162];
    int lane;
    char pad1c4[0x264 - 0x1c4];
    float lo;
    float hi;
    float mid;
    float f270;
    float f274;
    char pad278[0x2b4 - 0x278];
    Tune_m3as *tune;
    char pad2b8[0xd36 - 0x2b8];
    signed char aggr;
    char padd37[0xd46 - 0xd37];
    short wheel;
    char padd48[0xd4a - 0xd48];
    short turn;
    short heading;
    short target;
    char padd50[0xd58 - 0xd50];
    float blend;
    Vec3_m3as aim;
};

struct Body_m3as
{
    char pad0[0xc0];
    Vec3_m3as fwd;
    char padcc[0x14c - 0xcc];
    Vec3_m3as vel;
    char pad158[0x628 - 0x158];
    Vec3_m3as up;
};

extern const float g_62806c;
extern const float g_628254;
extern const float g_599428;

void FUN_43e3b0(Res_m3as *out, Key_m3as *k, int lane);
void FUN_46fe70(Key_m3as *k, int n);
int FUN_44be50(int seg);
float FUN_40f0e0(const Vec3_m3as *v);
float FUN_449390(float v);
float FUN_449330(float y, float x);
short __stdcall FUN_4493b0(float v);
float __fastcall FUN_4493a0(int v);
float FUN_449360(float v);
float FUN_449370(float v);
void FUN_40f180(Vec3_m3as *out, const Vec3_m3as *a, float ta, const Vec3_m3as *b, float tb);
void FUN_40f280(Vec3_m3as *out, const Vec3_m3as *a, const Vec3_m3as *b);
float FUN_40eeb0(Vec3_m3as *v);
void FUN_40f050(Vec3_m3as *out, const Vec3_m3as *v, float s);
void FUN_40ef10(Vec3_m3as *a, const Vec3_m3as *b);
void FUN_40eff0(Vec3_m3as *out, const Vec3_m3as *a, const Vec3_m3as *b);
void FUN_40efa0(Vec3_m3as *out, const Vec3_m3as *a, const Vec3_m3as *b);

static float Wrap_m3as(float a)
{
    if ((-3.1415927f) > a)
        a += 6.2831855f;
    else if (a > 3.1415927f)
        a -= 6.2831855f;
    return a;
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_5184b0(Car_m3as *c, Body_m3as *b)
{
    Res_m3as r0, r1, r2, r3, r4;
    float speed = FUN_40f0e0(&b->vel);
    Key_m3as k = c->key;
    FUN_43e3b0(&r0, &k, c->lane);
    FUN_46fe70(&k, 1);
    if (FUN_44be50(k.seg))
        FUN_43e3b0(&r1, &k, c->lane);
    else
        r1 = r0;
    FUN_46fe70(&k, 1);
    if (FUN_44be50(k.seg))
        FUN_43e3b0(&r2, &k, c->lane);
    else
        r2 = r1;
    FUN_46fe70(&k, 0xe);
    if (FUN_44be50(k.seg))
        FUN_43e3b0(&r3, &k, c->lane);
    else
        r3 = r2;
    FUN_46fe70(&k, 1);
    if (FUN_44be50(k.seg))
        FUN_43e3b0(&r4, &k, c->lane);
    else
        r4 = r3;
    float t;
    if (0.0001f > FUN_449390(c->f274 - c->f270))
        t = 0.0f;
    else
        t = c->f274 / (c->f274 - c->f270);
    float d01 = Wrap_m3as(r1.yaw - r0.yaw);
    float d02 = Wrap_m3as(r3.yaw - r0.yaw);
    float d12 = Wrap_m3as(r3.yaw - r1.yaw);
    float yaw;
    if (FUN_449390(d02) >= FUN_449390(d01))
        yaw = d01 * d12 + r0.yaw;
    else if (FUN_449390(d02) >= FUN_449390(d01) + FUN_449390(d01))
        yaw = d01 * d12 + r0.yaw;
    else
        yaw = r1.yaw;
    c->heading = FUN_4493b0(yaw * 10430.378f);
    short dy = c->yaw - c->heading;
    int ady = abs(dy);
    float s = g_62806c - t;
    FUN_40f180(&c->aim, &r1.pos, t, &r0.pos, s);
    Vec3_m3as side, fa, fb;
    side.x = -FUN_449360(FUN_4493a0(c->heading) * g_628254);
    side.y = 0.0f;
    side.z = -FUN_449370(FUN_4493a0(c->heading) * g_628254);
    FUN_40f280(&side, &side, &b->up);
    FUN_40eeb0(&side);
    FUN_40f180(&fa, &r2.pos, s, &r0.pos, t);
    FUN_40f180(&fb, &r4.pos, s, &r3.pos, t);
    c->target = FUN_4493b0(FUN_449330(0.0f - (fb.x - fa.x), 0.0f - (fb.z - fa.z)) * 10430.378f);
    Vec3_m3as dir, aim;
    if (ady < 0x4000)
    {
        if (!(c->lo != c->hi))
        {
            FUN_40f050(&dir, &b->fwd, 0.016611295f);
            FUN_40ef10(&dir, &b->vel);
            FUN_40eeb0(&dir);
            FUN_40eff0(&aim, &side, &dir);
            float sn = FUN_449360(FUN_4493a0(c->wheel) * g_628254);
            float lat = sn * sn * c->tune->turn;
            float k2 = FUN_449390(sn);
            float g;
            if (0.0f > speed * k2)
                g = c->tune->gripIn;
            else
                g = c->tune->gripOut;
            g *= sn;
            if (c->aggr <= 0)
                g = lat;
            FUN_40efa0(&dir, &aim, &side);
            FUN_40f050(&dir, &dir, g);
            FUN_40ef10(&side, &dir);
            FUN_40eeb0(&side);
            FUN_40f050(&side, &side, speed);
            FUN_40efa0(&dir, &c->aim, &side);
            FUN_40f280(&dir, &dir, &b->up);
            FUN_40f050(&b->fwd, &dir, 60.2f);
        }
        if (c->lo != c->hi)
        {
            int dh = c->target - c->heading;
            int adh = abs(dh);
            FUN_40f050(&dir, &b->fwd, 0.016611295f);
            FUN_40ef10(&dir, &b->vel);
            FUN_40eeb0(&dir);
            FUN_40eff0(&aim, &side, &dir);
            if (adh > 0x100 && ((aim.x > 0.0f && dh < 0 && c->steer < 0) || (0.0f > aim.x && dh > 0 && c->steer > 0)))
                goto done;
            float f = 0.0f;
            if (0.0f > c->mid && aim.x > 0.0f)
            {
                float w = c->mid - c->hi;
                if (0.0f - w > 0.0001f)
                    f = c->mid / w;
            }
            else if (c->mid > 0.0f && 0.0f > aim.x)
            {
                float w = c->mid - c->lo;
                if (w > 0.0001f)
                    f = c->mid / w;
            }
            int lim = c->steer * 2;
            int wh = c->wheel;
            if (lim > 0 ? wh > lim : wh < lim)
                wh = lim;
            float sn = FUN_449390(FUN_449360(FUN_4493a0(wh) * g_628254));
            float ag = (float)c->aggr * 0.083333336f;
            if (0.0f > ag)
                ag = 0.0f;
            else if (ag > g_62806c)
                ag = g_62806c;
            float k1 = c->tune->k21d8 * f;
            float v = c->tune->k2270 * ag * (c->tune->k2224 * sn) * k1;
            if (0.0f > v)
                v = 0.0f;
            else if (v > g_62806c)
                v = g_62806c;
            if (k1 > g_62806c && c->aggr > 0)
            {
                v -= c->blend;
                if (g_599428 > v)
                    v = g_599428;
                else if (v > g_62806c)
                    v = g_62806c;
                v += c->blend;
            }
            c->blend = v;
            FUN_40efa0(&dir, &aim, &side);
            FUN_40f050(&dir, &dir, c->blend);
            FUN_40ef10(&side, &dir);
            FUN_40eeb0(&side);
            FUN_40f050(&side, &side, speed);
            FUN_40efa0(&dir, &c->aim, &side);
            FUN_40f280(&dir, &dir, &b->up);
            FUN_40f050(&b->fwd, &dir, 60.2f);
        }
    }
done:
    int e = (short)(c->target - c->heading) * -5;
    if (e < -0x3fff)
        e = -0x3fff;
    else if (e > 0x3fff)
        e = 0x3fff;
    int st = (e - c->turn) / 10;
    if (st < -0x100)
        st = -0x100;
    else if (st > 0x100)
        st = 0x100;
    c->turn += (short)st;
}
KEEP_FUNCTION(FUN_5184b0)
