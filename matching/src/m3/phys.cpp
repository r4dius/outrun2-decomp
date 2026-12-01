// Car physics step (FUN_502c90) and its helpers; LTCG gives the helpers register conventions.
#include "matching.h"
#include <stdlib.h>

struct Gear_m3ph
{
    float ratio;
    char pad4[0x4c - 4];
};

struct Tune_m3ph
{
    float mass;
    char pad4[0x130 - 4];
    float f130;
    char pad134[0x17c - 0x134];
    float f17c;
    char pad180[0xb48 - 0x180];
    float fb48;
    char padb4c[0xb94 - 0xb4c];
    float fb94;
    char padb98[0xc78 - 0xb98];
    float fc78;
    char padc7c[0xcc4 - 0xc7c];
    float fcc4;
    char padcc8[0xd10 - 0xcc8];
    float fd10;
    char padd14[0xd5c - 0xd14];
    float fd5c;
    char padd60[0xda8 - 0xd60];
    float fda8;
    char paddac[0xdf4 - 0xdac];
    float fdf4;
    char paddf8[0xe40 - 0xdf8];
    float fe40;
    char pade44[0xe8c - 0xe44];
    float fe8c;
    char pade90[0xed8 - 0xe90];
    float fed8;
    char padedc[0xf24 - 0xedc];
    float ff24;
    char padf28[0xf70 - 0xf28];
    float ff70;
    char padf74[0xfbc - 0xf74];
    float ffbc;
    char padfc0[0x10a0 - 0xfc0];
    unsigned int top_gear;
    char pad10a4[0x10ec - 0x10a4];
    float f10ec;
    char pad10f0[0x1138 - 0x10f0];
    Gear_m3ph gears[7];
    float f134c;
    char pad1350_[0x1514 - 0x1350];
    float f1514;
    char pad1518[0x1560 - 0x1518];
    float f1560;
    char pad1564[0x15ac - 0x1564];
    float f15ac;
    char pad15b0[0x15f8 - 0x15b0];
    float f15f8;
    char pad15fc[0x1644 - 0x15fc];
    float f1644;
    char pad1648[0x1690 - 0x1648];
    float f1690;
    char pad1694[0x16dc - 0x1694];
    float f16dc;
    char pad16e0[0x1728 - 0x16e0];
    float f1728;
    char pad172c[0x1774 - 0x172c];
    float f1774;
    char pad1778[0x17c0 - 0x1778];
    float f17c0;
    char pad17c4[0x180c - 0x17c4];
    float f180c;
    char pad1810[0x1858 - 0x1810];
    float f1858;
    char pad185c[0x18a4 - 0x185c];
    float f18a4;
    char pad18a8[0x18f0 - 0x18a8];
    float f18f0;
    char pad18f4[0x193c - 0x18f4];
    float f193c;
};

struct Vec3_m3ph
{
    float x, y, z;
};

struct Wheel_m3ph
{
    char pad0[4];
    float f4;
    char pad8[4];
    float fc;
    char pad10[0x14 - 0x10];
    unsigned int surface;
    char pad18[0x2c - 0x18];
    float f2c;
    short w30;
    short w32;
    float f34;
    float f38;
    char pad3c[0x40 - 0x3c];
    Vec3_m3ph v40;
    Vec3_m3ph v4c;
    Vec3_m3ph v58;
    Vec3_m3ph v64;
    Vec3_m3ph v70;
    char pad7c[0x94 - 0x7c];
    Vec3_m3ph v94;
    char pada0[0xac - 0xa0];
    float fac;
    float fb0;
    float fb4;
    float fb8;
    float fbc;
    float fc0;
    float fc4;
    float fc8;
    char padcc[0xd0 - 0xcc];
    float fd0;
    float fd4;
    float fd8;
    float fdc;
    float fe0;
    float fe4;
    float fe8;
    short wec;
    short wee;
    short wf0;
};

struct Tyre_m3ph
{
    short spin;
    short angle;
    char pad4[8 - 4];
    float f8;
    char padc[0x80 - 0xc];
    float f80;
    char pad84[0x94 - 0x84];
    float f94;
    char pad98[0x9c - 0x98];
    float f9c;
    char pada0[4];
    float fa4;
    float fa8;
    float fac;
    char padb0[0xb4 - 0xb0];
    float fb4;
    char padb8[0xbc - 0xb8];
    short wbc;
    short wbe;
    char padc0[0xc4 - 0xc0];
    Vec3_m3ph vc4;
    char padd0[0xf4 - 0xd0];
};

struct Ctx_m3ph
{
    char pad0[0x10];
    float m10[16];
    char pad50[0x1e0 - 0x50];
    float m1e0[16];
    char pad220[0x248 - 0x220];
    Wheel_m3ph *wheels[4];
    char pad258[0x288 - 0x258];
    Tyre_m3ph tyre[4];
};

struct Car_m3ph
{
    char pad0[4];
    int flags;
    char pad8[0x11 - 8];
    signed char b11;
    char pad12;
    unsigned char b13;
    char pad14[0x32 - 0x14];
    short steer;
    int f34;
    int f38;
    int f3c;
    char pad40[0x48 - 0x40];
    unsigned int f48;
    short w4c;
    short w4e;
    char pad50[0x168 - 0x50];
    short w168;
    unsigned short w16a;
    char pad16c[0x1f4 - 0x16c];
    unsigned int f1f4;
    char pad1f8[0x202 - 0x1f8];
    short w202;
    char pad204[0x208 - 0x204];
    unsigned int gear;
    int f20c;
    unsigned int f210;
    float f214;
    float f218;
    float f21c;
    float f220;
    char pad224[0x228 - 0x224];
    float f228;
    float f22c;
    char pad230[0x248 - 0x230];
    unsigned int f248;
    char pad24c[0x282 - 0x24c];
    unsigned char b282;
    unsigned char b283;
    char pad284[0x296 - 0x284];
    signed char shift;
    signed char clutch;
    char pad298[0x29c - 0x298];
    int f29c;
    float f2a0;
    float f2a4;
    char pad2a8[0x2b4 - 0x2a8];
    Tune_m3ph *tune;
    char pad2b8[0x2f8 - 0x2b8];
    float f2f8;
    char pad2fc[0xd36 - 0x2fc];
    signed char bd36;
    char padd37;
    int fd38;
    char padd3c[0xd90 - 0xd3c];
    int fd90;
    int fd94;
    int fd98;
    int fd9c;
    char padda0[0xdb4 - 0xda0];
    float fdb4;
    char paddb8[0xdc0 - 0xdb8];
    float fdc0;
    char paddc4[0xdf8 - 0xdc4];
    int fdf8;
    char paddfc[0xe6c - 0xdfc];
    float fe6c;
    char pade70[0xe84 - 0xe70];
    int fe84;
};

extern float g_6ae4e4;
extern float g_6ae4e8;
extern float g_6ae4ec;
extern float g_6ae4f0;
extern float g_6ae4f4;
extern float g_6ae4f8;

float __fastcall FUN_4493a0(int);
float FUN_449370(float);
float FUN_449390(float);
char FUN_43f9f0();
unsigned int FUN_4536f0(unsigned int);
void FUN_502420(Car_m3ph *);
void FUN_40a170(float *);
void FUN_40a220(float *);
void FUN_517730(Ctx_m3ph *, Vec3_m3ph *, Vec3_m3ph *);
void FUN_40f280(Vec3_m3ph *out, const Vec3_m3ph *a, const Vec3_m3ph *b);
float FUN_40eeb0(Vec3_m3ph *v);
void FUN_40eff0(Vec3_m3ph *out, const Vec3_m3ph *a, const Vec3_m3ph *b);
void FUN_40ef00(Vec3_m3ph *v);
void FUN_40a8a0(Vec3_m3ph *out, Vec3_m3ph *v);
void FUN_40f050(Vec3_m3ph *out, const Vec3_m3ph *v, float s);
float FUN_449330(float, float);
short __stdcall FUN_4493b0(float);
float FUN_449380(float);
float FUN_449350(float);
void FUN_500580(Car_m3ph *, Ctx_m3ph *);
void FUN_40a020();
void FUN_40a550(Vec3_m3ph *axis, float angle);
void FUN_40a820(Vec3_m3ph *out, const Vec3_m3ph *v);
float FUN_520960(int);
struct Curve_m3ph
{
    float scale;
    float gain;
    float points[1];
};

int FUN_520990_s(int);
float FUN_449360(float);
struct Game_m3ph
{
    int FUN_55a930();
};

extern Game_m3ph g_7f9460;
float FUN_46c450(int, int);
void FUN_518420(Ctx_m3ph *);
void FUN_518360(Car_m3ph *, Ctx_m3ph *);
void FUN_502270(Car_m3ph *, Ctx_m3ph *);

float FUN_449330_o(float, float);
void FUN_500230(Ctx_m3ph *x)
{
    FUN_40a170(x->m10);
    FUN_40a220(x->m1e0);
    Vec3_m3ph up = x->tyre[3].vc4;
    Wheel_m3ph **wp = x->wheels;
    for (int i = 4; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        Vec3_m3ph p, n, side, loc;
        w->v70 = up;
        p.x = w->f4;
        p.y = w->f2c;
        p.z = w->fc;
        FUN_517730(x, &p, &n);
        FUN_40f280(&n, &n, &up);
        float len = FUN_40eeb0(&n);
        if (0.0001f > len)
            n = w->v40;
        FUN_40eff0(&side, &up, &n);
        FUN_40ef00(&side);
        w->fd4 = len;
        w->v58 = n;
        w->v64 = side;
        FUN_40a8a0(&loc, &w->v58);
        w->wec = FUN_4493b0(FUN_449330_o(0.0f - loc.x, 0.0f - loc.z) * 10430.378f);
    }
}

// NONMATCHING: 0.72: the EXE tests f1f4 a second time after the target sum (ours hoists it) and zero-extends w16a in edx
void FUN_5003c0(Car_m3ph *c, Ctx_m3ph *x)
{
    float b = c->tune->f130;
    short lock = FUN_4493b0(FUN_449350(b / (FUN_449380(c->tune->f193c * c->tune->f193c - b * b) - c->tune->f17c * 0.5f)) * 10430.378f);
    short in = c->w202;
    float inv = 1.0f / (float)lock;
    float lo = c->tune->f18a4 * inv * 32768.0f;
    float hi = c->tune->f18f0 * inv * 32768.0f;
    float q = (-1.0f) / (hi - lo + lo);
    short steer = (short)(int)(q * (float)in * c->tune->f18a4);
    c->steer = steer;
    if (c->f1f4 <= 20)
        return;
    int target = (x->tyre[3].wbc + x->tyre[2].wbc) / 2 + c->w16a * 8;
    if (!c->f1f4)
        return;
    short tgt = (short)target;
    if (tgt < -0x2000)
        tgt = -0x2000;
    else if (tgt > 0x2000)
        tgt = 0x2000;
    if (steer * tgt > 0)
    {
        short mag = in;
        if (mag < 0)
            mag = -mag;
        if (mag > 0x7000)
            mag = 0x7000;
        int d = mag * (tgt - steer) / 0x7000;
        if (tgt * d > 0)
        {
            c->steer = steer + d;
            return;
        }
        if (c->bd36 > 0)
            c->steer = c->w16a + steer;
        return;
    }
    if (c->bd36 > 0)
        c->steer = c->w16a + steer;
}

void FUN_500700(Car_m3ph *c, Ctx_m3ph *x)
{
    x->tyre[0].angle = FUN_4493b0(x->tyre[0].f9c * 10430.378f) + c->steer;
    x->tyre[1].angle = FUN_4493b0(x->tyre[1].f9c * 10430.378f) + c->steer;
    x->tyre[2].angle = FUN_4493b0(x->tyre[2].f9c * 10430.378f);
    x->tyre[3].angle = FUN_4493b0(x->tyre[3].f9c * 10430.378f);
    x->wheels[0]->wee = x->wheels[0]->wec - x->wheels[0]->w32;
    x->wheels[1]->wee = x->wheels[1]->wec - x->wheels[1]->w32;
    x->wheels[2]->wee = x->wheels[2]->wec - x->wheels[2]->w32;
    x->wheels[3]->wee = x->wheels[3]->wec - x->wheels[3]->w32;
    short ox = c->w4c;
    short oz = c->w4e;
    c->w4c = (x->tyre[1].wbe + x->tyre[0].wbe) / 2;
    c->w4e = (x->tyre[3].wbe + x->tyre[2].wbe) / 2;
    c->w168 = c->w4c - ox;
    c->w16a = c->w4e - oz;
    Vec3_m3ph v, a, n, z;
    z.x = 0.0f;
    z.y = 0.0f;
    z.z = (-1.0f);
    float *m = x->m10;
    Wheel_m3ph **wp = x->wheels;
    for (int i = 4; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        a = w->v70;
        FUN_40a020();
        FUN_40a550(&a, FUN_4493a0(w->w32) * 9.58738e-05f);
        FUN_40a220(m);
        FUN_40a820(&v, &z);
        FUN_40f280(&v, &v, &a);
        FUN_40ef00(&v);
        FUN_40eff0(&n, &a, &v);
        FUN_40ef00(&n);
        w->v40 = v;
        w->v4c = n;
    }
}

// NONMATCHING: 0.92: the EXE steps the clutch value with add -4 and its case table targets differ
void FUN_500950(Ctx_m3ph *x, Car_m3ph *c)
{
    if (c->flags & 8)
    {
        c->f3c = 0;
        c->shift = 0;
        c->f22c = 0.0f;
        c->f228 = 0.0f;
        c->clutch = 1;
        return;
    }
    if (c->f2f8 > 0.0f)
    {
        c->f3c = 0;
        c->clutch = 1;
    }
    else
    {
        unsigned int load = c->f1f4;
        if ((load > 0 && abs(c->w4e) <= 0x7000) || (c->f38 <= 0x32 && c->f48 >= 0x1194))
        {
            if (c->shift == 4)
            {
                int v = c->f3c;
                if (1.0f > (x->tyre[3].fb4 + x->tyre[2].fb4) * 0.5f)
                    v -= 4;
                else
                    v += 4;
                c->f3c = v;
                if (v < 0)
                {
                    c->f3c = 0;
                    c->clutch = 4;
                }
                else
                {
                    if (c->f3c > 0xff)
                        c->f3c = 0xff;
                    c->clutch = 4;
                }
            }
            else if (c->shift == 1)
            {
                c->f3c = 0;
                c->clutch = 2;
            }
            else if (c->shift == 3)
            {
                c->f3c = 0;
                c->clutch = 3;
            }
            else
            {
                switch (c->clutch)
                {
                case 2:
                case 3:
                    c->f3c += 0x20;
                    break;
                case 4:
                    c->f3c += 0x10;
                    break;
                case 1:
                    if (c->f210 < c->f48)
                        c->f3c += 0x10;
                    else
                        c->f3c++;
                    if (c->f3c > 0xff)
                        c->clutch = 0;
                    break;
                default:
                    c->f3c += 10;
                    break;
                }
                if (c->f3c > 0xff)
                    c->f3c = 0xff;
            }
        }
        else
        {
            if (load < 0xff)
                c->f3c = load;
            else
                c->f3c = 0xff;
            c->clutch = 1;
        }
    }
    float g = (float)c->f3c * 0.003921569f;
    c->f22c = g;
    c->f228 = c->tune->f1774 * g;
}

float FUN_501fb0(float v, Car_m3ph *c)
{
    float s;
    if (0.0f > v)
        s = 0.0f;
    else if (v > c->tune->f1644)
        s = c->tune->f1644;
    else
        s = v;
    float k = ((s * 0.4559453f + 143.23946f) * s + 9.7e+04f) * 0.10204081f;
    Curve_m3ph *cv;
    if (c->fe84)
        cv = (Curve_m3ph *)FUN_520990_s(0);
    else
        cv = (Curve_m3ph *)FUN_520990_s(c->b13);
    Tune_m3ph *t = c->tune;
    return (((t->f1560 * t->f1560) * t->f15ac) * t->f1514 * 0.7853982f) * (cv->gain * k) * 0.07957747f;
}

// NONMATCHING: 3052 evaluates the second product of the throttle blend first; the EXE keeps a dead curve pointer increment
void FUN_502a00(Car_m3ph *c)
{
    float sp = c->f21c;
    if (0.0f > sp)
        sp = 0.0f;
    else if (sp > c->tune->f1690)
        sp = c->tune->f1690;
    float drag = FUN_501fb0(sp, c);
    Curve_m3ph *cv;
    if (c->fe84)
        cv = (Curve_m3ph *)FUN_520990_s(0);
    else
        cv = (Curve_m3ph *)FUN_520990_s(c->b13);
    int idx = (int)(cv->scale * sp);
    float tq = (c->tune->f1728 * cv->gain) * cv->points[idx] + drag;
    int th = c->f34;
    float thf = (float)th * 0.003921569f;
    float s1 = FUN_449360(FUN_4493a0((th << 14) / 255) * 9.58738e-05f);
    float x;
    if (!c->gear)
        x = s1;
    else
        x = ((thf * thf) * c->f22c) + ((1.0f - c->f22c) * s1);
    float prev = c->f2a0;
    if (x > prev)
    {
        c->f34 = (int)(FUN_449380((prev + x) * 0.5f) * 255.0f);
        x = prev;
    }
    tq = x * tq;
    float rate;
    if (c->f3c < 0x80)
        rate = 0.8f;
    else if (c->gear == c->tune->top_gear)
        rate = 0.2f;
    else
        rate = 0.4f;
    Tune_m3ph *t = c->tune;
    float lim = t->f1644;
    if (c->gear == t->top_gear)
        lim = (c->fe6c * 0.065f + 1.0f) * lim;
    float r;
    if (sp >= lim)
    {
        if (c->gear == t->top_gear && c->b11 >= 15)
            rate *= 0.5f;
        r = prev - rate;
    }
    else
        r = rate + prev;
    if (0.0f > r)
        r = 0.0f;
    else if (r > 1.0f)
        r = 1.0f;
    c->f2a0 = r;
    if (t->f15f8 >= sp)
        c->f220 = FUN_501fb0(t->f15f8, c) * 2.0f;
    else
        c->f220 = 0.0f;
    c->f214 = c->f220 + tq - drag;
}

void FUN_500b30(Ctx_m3ph *x, Car_m3ph *c)
{
    Wheel_m3ph **wp = x->wheels;
    for (int i = 4; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        float v;
        switch (w->surface)
        {
        case 4:
        case 8:
        case 0x10:
        case 0x8000:
            if (g_7f9460.FUN_55a930())
                v = FUN_46c450(c->fd38, w->surface);
            else
                v = 0.7f;
            break;
        case 1:
            if (g_7f9460.FUN_55a930())
                v = FUN_46c450(c->fd38, w->surface);
            else
                v = 0.0f;
            break;
        case 2:
        case 0x100:
        case 0x400:
        case 0x100000:
        case 0x200000:
        case 0x400000:
        case 0x800000:
            if (g_7f9460.FUN_55a930())
                v = FUN_46c450(c->fd38, w->surface);
            else
                v = 1.0f;
            break;
        default:
            if (g_7f9460.FUN_55a930())
                v = FUN_46c450(c->fd38, w->surface);
            else
                v = 1.0f;
            break;
        }
        w->fe8 = v;
    }
    FUN_518420(x);
}

static __forceinline void Grip_m3ph(Car_m3ph *c, Wheel_m3ph *w, int rear)
{
    float r = w->f34 / w->f38;
    Tune_m3ph *t = c->tune;
    float top = rear ? t->fe8c : t->fe40;
    float g = top - (top - (rear ? t->ff24 : t->fed8)) * (r * r);
    if (0.0f > g)
        g = 0.0f;
    if (g > top)
        g = top;
    float m = w->fe8 * g;
    w->fc0 = ((c->flags & 0x100000) ? w->f38 : w->f34) * m;
    if (c->b283 > 0)
        w->fc0 = 0.0f;
}

void FUN_500c60(Car_m3ph *c, Ctx_m3ph *x)
{
    Grip_m3ph(c, x->wheels[0], 0);
    Grip_m3ph(c, x->wheels[1], 0);
    Grip_m3ph(c, x->wheels[2], 1);
    Grip_m3ph(c, x->wheels[3], 1);
    FUN_518360(c, x);
}

static __forceinline void Damp_m3ph(Car_m3ph *c, Wheel_m3ph *w, int rear)
{
    float k = rear ? c->tune->ffbc : c->tune->ff70;
    if (c->f1f4 < 20 && c->fd90 > 0)
        k *= 0.01f;
    float v = 1.0f / k + w->fd0;
    if (0.0f > v)
        v = 0.0f;
    w->fc8 = v;
}

void FUN_500ea0(Car_m3ph *c, Ctx_m3ph *x)
{
    Damp_m3ph(c, x->wheels[0], 0);
    Damp_m3ph(c, x->wheels[1], 0);
    Damp_m3ph(c, x->wheels[2], 1);
    Damp_m3ph(c, x->wheels[3], 1);
}

// NONMATCHING: register roles of load/angle differ and the EXE keeps an extra stack copy of the load for the x87 divide
void FUN_5019c0(Ctx_m3ph *x)
{
    Wheel_m3ph **wp = x->wheels;
    for (int i = 4; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        short d = w->w32 - w->wec;
        if (d > 0x4000)
            d = -0x8000 - d;
        else if (d < -0x4000)
            d = -0x8000 - d;
        float load = w->fd4 * w->f38 * 6.1386914f;
        float a = (float)d * 9.58738e-05f;
        if (0.0001f > load)
            w->fac = 0.0f;
        else
        {
            float r = (a - w->fc8 * a / (1.0f / load + w->fc8)) * load;
            w->fac = r;
            float q = load / FUN_449390(r);
            if (1.0f > q)
                w->fac = q * w->fac;
        }
    }
}

extern float g_62812c;
// NONMATCHING: the EXE builds the signed spring force in the zero register (xmm2) and stores it after the first x87 multiply
void FUN_500ff0(Car_m3ph *c, Ctx_m3ph *x)
{
    Wheel_m3ph **wp = x->wheels;
    for (int i = 2; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        float a = c->tune->fc78;
        float b = w->fd8;
        float cc = ((c->tune->fb48 * c->tune->fb48) * w->f38) * 0.10197162f;
        float p = w->fd4 / c->tune->fb48 * FUN_449370(FUN_4493a0(w->wee) * 9.58738e-05f);
        float inv = 1.0f / (cc + a);
        float v = (p * cc + b * a) * inv;
        float f = 0.0f;
        float fc = w->fc4;
        if (v >= f)
            f = fc;
        else
            f -= fc;
        double t = inv;
        w->fc4 = f;
        double tf = t * f;
        float lim = (float)(tf * g_62812c);
        float d;
        if (FUN_449390(lim) < FUN_449390(v))
            d = v - lim;
        else
            d = 0.0f;
        w->fdc = d;
        w->fb0 = ((d - p) / c->tune->fb48 * cc) * 60.2f;
    }
}

// NONMATCHING: rear differential: float register allocation and evaluation order differ (EXE uses xmm0-xmm7 with stack copies of both denominators)
void FUN_501240(Car_m3ph *c, Ctx_m3ph *x)
{
    Tyre_m3ph *l = &x->tyre[2];
    Tyre_m3ph *r = &x->tyre[3];
    float ratio = c->tune->f16dc;
    float spd = c->f21c;
    float inertia = c->tune->fcc4;
    float wl = l->fa8;
    float wr = r->fa8;
    float b2 = c->tune->fb94 * c->tune->fb94;
    float kl = l->f8 * b2 * 0.10197162f;
    float kr = r->f8 * b2 * 0.10197162f;
    float pl = l->fa4 / c->tune->fb94 * FUN_449370(FUN_4493a0(l->wbe) * 9.58738e-05f);
    float pr = r->fa4 / c->tune->fb94 * FUN_449370(FUN_4493a0(r->wbe) * 9.58738e-05f);
    spd = c->f214 / wr * 0.016611295f + ratio;
    float g, gg;
    if (c->gear > 0)
    {
        g = c->tune->gears[c->gear].ratio * c->tune->f134c * c->tune->f10ec;
        gg = g * g * wr;
        spd = spd / g;
    }
    else
    {
        g = 0.0f;
        gg = 0.0f;
    }
    float dl = kl + inertia;
    float dr = kr + inertia;
    float invl = 1.0f / dl;
    float vl = (pl * kl + wl * inertia) * invl;
    float invr = 1.0f / dr;
    float vr = (pr * kr + wr * inertia) * invr;
    float fl = l->f94;
    if (!(vl >= 0.0f))
        fl = 0.0f - fl;
    float fr = r->f94;
    if (!(vr >= 0.0f))
        fr = 0.0f - fr;
    double tl = invl;
    float limr = invr * fr * 0.016611295f;
    l->f94 = fl;
    r->f94 = fr;
    double tf = tl * fl;
    float liml = (float)(tf * g_62812c);
    float el;
    if (FUN_449390(liml) < FUN_449390(vl))
        el = vl - liml;
    else
        el = 0.0f;
    float er;
    if (FUN_449390(limr) < FUN_449390(vr))
        er = vr - limr;
    else
        er = 0.0f;
    float diff = spd - (er * dr + el * dl) / (dr + dl);
    float lim;
    if (gg != 0.0f)
        lim = c->f228 * g / gg * 0.016611295f;
    else
        lim = 0.0f;
    if (diff > lim)
        diff = lim;
    else if (0.0f - lim > diff)
        diff = 0.0f - lim;
    float share = (c->f2a4 + 1.0f) * gg * 0.5f;
    float rest = gg - share;
    float ol = ((diff + el) * share + dl * el) / (share + dl);
    float orr = ((diff + er) * rest + dr * er) / (rest + dr);
    l->fac = ol;
    r->fac = orr;
    l->f80 = (ol - pl) / c->tune->fb94 * kl * 60.2f;
    r->f80 = (orr - pr) / c->tune->fb94 * kr * 60.2f;
}

// NONMATCHING: friction circle: x87/SSE evaluation order and register roles not reproduced yet
void FUN_5026f0(Ctx_m3ph *x, Car_m3ph *c)
{
    Wheel_m3ph **wp = x->wheels;
    for (int i = 0; i < 4; i++, wp++)
    {
        Wheel_m3ph *w = *wp;
        float load = w->fd4;
        float mu = *(float *)((char *)c->tune + 0xb48 + (i >> 1) * 0x4c) * w->fdc;
        float co = FUN_449370(FUN_4493a0(w->wee) * 9.58738e-05f) * load - mu;
        w->wf0 = FUN_4493b0(FUN_449330(FUN_449360(FUN_4493a0(w->wee) * 9.58738e-05f) * load, co) * 10430.378f);
        float fx = w->fb0;
        float cap = w->fc0;
        float fy = w->fac;
        float mag2 = fx * fx + fy * fy;
        float mag = FUN_449380(mag2);
        float one = 1.0f;
        float lim;
        if (c->gear > 1)
        {
            if (cap != 0.0f)
            {
                float r = mag / cap;
                if (r > 0.25f && 4.0f > r)
                {
                    float y = one - (r - 0.25f) * 0.26666668f;
                    lim = ((one - y * y * y) * 0.75f + 0.25f) * cap;
                }
                else
                    lim = one * cap;
            }
            else
                lim = cap;
        }
        else
            lim = cap;
        float k = (mag > lim) ? lim / mag : one;
        w->fe4 = k;
        if (w->fb0 >= 0.0f)
            w->fb0 = k * fx;
        else
        {
            float q = one - k;
            w->fb0 = (one - q * q * q) * fx;
        }
        cap = w->fc0;
        float m2 = (c->f38 > 0xfa) ? FUN_449380(mag2) : FUN_449390(fy);
        float l2;
        if (cap != 0.0f)
        {
            float r = m2 / cap;
            float f;
            if (r > 0.25f && 4.0f > r)
            {
                float y = 1.0f - (r - 0.25f) * 0.26666668f;
                f = (1.0f - y * y * y) * 0.75f + 0.25f;
            }
            else
                f = 1.0f;
            l2 = f * cap;
        }
        else
            l2 = cap;
        float k2 = (m2 > l2) ? l2 / m2 : 1.0f;
        w->fac = k2 * fy;
    }
}

void FUN_501ad0(Ctx_m3ph *x)
{
    Wheel_m3ph **wp = x->wheels;
    for (int i = 4; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        float co = FUN_449370(FUN_4493a0(w->wee) * 9.58738e-05f);
        float si = FUN_449360(FUN_4493a0(w->wee) * 9.58738e-05f);
        float fz = w->fb0;
        float fx = w->fac;
        w->fb8 = fx * si + fz * co;
        w->fb4 = fx * co - fz * si;
    }
}

// NONMATCHING: constant register assignment and the load order inside the loop differ
void FUN_501190(Ctx_m3ph *x, Car_m3ph *c)
{
    float one = 1.0f;
    float k = 0.016611295f;
    float zero = 0.0f;
    float scale = (-173.26208f);
    Wheel_m3ph **wp = x->wheels;
    for (int i = 2; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        Tune_m3ph *t = c->tune;
        float inv = one / t->fc78;
        float a = w->fd8 - t->fb48 * w->fb0 * inv * k;
        float v = a - w->fc4 * inv * k;
        if (a * v <= zero)
            v = zero;
        w->fd8 = v;
        w->w30 += (short)(int)(v * scale);
    }
}

// NONMATCHING: drivetrain integration: float register allocation and product order not reproduced
void FUN_501680(Car_m3ph *c, Ctx_m3ph *x)
{
    float ratio = c->tune->f16dc;
    float k = 0.016611295f;
    float wl = x->tyre[2].fa8;
    float wr = x->tyre[3].fa8;
    float one = 1.0f;
    float gg = 0.0f;
    float spd = c->f214 / ratio * k + c->f21c;
    float sp2 = spd;
    float g, torque;
    if (c->gear > 0)
    {
        g = c->tune->gears[c->gear].ratio * c->tune->f134c * c->tune->f10ec;
        gg = g * g * ratio;
        torque = c->f228 * g;
        sp2 = spd / g;
    }
    else
    {
        g = one;
        torque = gg;
    }
    float invi = one / c->tune->fcc4;
    wl = wl - x->tyre[2].f80 * invi * c->tune->fb94 * k - x->tyre[2].f94 * invi * k;
    wr = wr - x->tyre[3].f80 * invi * c->tune->fb94 * k - x->tyre[3].f94 * invi * k;
    float i2 = c->tune->fcc4 * 2.0f;
    float inv2 = one / i2;
    float avg = (wr + wl) * c->tune->fcc4 * inv2;
    float den = i2 + gg;
    float w = (avg * i2 + sp2 * gg) / den;
    float lim;
    if (torque != 0.0f)
        lim = torque / gg * k;
    else
        lim = 0.0f;
    float d = w - sp2;
    if (d > lim)
        d = lim;
    else if (0.0f - lim > d)
        d = 0.0f - lim;
    float ws = d + sp2;
    float delta = (w * den - ws * gg) * inv2 - avg;
    float nl = delta + wl;
    x->tyre[2].fa8 = nl;
    x->tyre[2].spin += (short)(int)(nl * (-173.26208f));
    float nr = delta + wr;
    x->tyre[3].fa8 = nr;
    x->tyre[3].spin += (short)(int)(nr * (-173.26208f));
    float target;
    if (c->gear > 0)
    {
        gg = gg / (g * g);
        target = g * ws;
    }
    else
        target = c->f21c;
    float dv = (target - spd) / c->tune->f16dc * gg;
    float ns = spd + dv;
    if (0.0f > ns)
        ns = 0.0f;
    else if (ns > c->tune->f1690)
        ns = c->tune->f1690;
    unsigned int prev = c->f48;
    c->f21c = ns;
    c->f218 = c->tune->f16dc * dv * 60.2f;
    c->f210 = prev;
    double rpm = ns;
    c->f48 = (unsigned int)(rpm * 9.549296f);
    int diff = c->f48 - c->f20c;
    int step;
    if (c->tune->f1644 > ns)
        step = diff / 8;
    else
        step = diff / 4;
    int lag = diff - step;
    if (lag < -1500)
        lag = -1500;
    else if (lag > 1500)
        lag = 1500;
    c->f20c = c->f20c - lag + diff;
}

static __forceinline void Roll_m3ph(Car_m3ph *c, Wheel_m3ph *w, int rear)
{
    Tune_m3ph *t = c->tune;
    float a = rear ? t->fdf4 : t->fda8;
    float b = rear ? t->fd5c : t->fd10;
    float one = 1.0f;
    unsigned int gear = c->gear;
    float v = w->fb0;
    b *= w->f34;
    float inv = one / a;
    float drag = v * v * inv + b;
    if (gear == 1)
    {
        t = c->tune;
        float q = t->gears[gear + 1].ratio / t->gears[gear].ratio * v;
        float e = q - (q * q * inv + b);
        if (e > v - drag)
            drag = v - e;
    }
    float f = 0.0f - drag;
    w->fbc = f;
    float m = c->fdc0;
    if (m > one)
        w->fbc = f / (m * m);
}

// NONMATCHING: rolling resistance per wheel: unrolled copies keep 1 in ebx and the zero in xmm7, not reproduced yet
void FUN_501c90(Car_m3ph *c, Ctx_m3ph *x)
{
    for (int i = 0; i < 4; i++)
        Roll_m3ph(c, x->wheels[i], i >= 2);
}

// NONMATCHING: slip ratio: stack slot reuse around the two FUN_449390 calls not reproduced yet
void FUN_501ba0(Ctx_m3ph *x, Car_m3ph *c)
{
    Wheel_m3ph **wp = x->wheels;
    for (int i = 0; i < 4; i++, wp++)
    {
        Wheel_m3ph *w = *wp;
        float vx = w->fd4 / *(float *)((char *)c->tune + 0xb48 + (i >> 1) * 0x4c);
        float vy = w->fd8;
        float a = FUN_449370(FUN_4493a0(w->wee) * 9.58738e-05f) * vx;
        float fv = FUN_449390(vy);
        float fa = FUN_449390(a);
        if (fa > fv)
            w->fe0 = (fa - fv) / fa;
        else if (fv > fa)
            w->fe0 = (fa - fv) / fv;
        else
            w->fe0 = 0.0f;
    }
}
KEEP_FUNCTION(FUN_501ba0)

// NONMATCHING: aerodynamic drag share per wheel: x87 square of the unsigned speed and the branch layout not reproduced yet
void FUN_502120(Ctx_m3ph *x, Car_m3ph *c)
{
    float drag = 0.0f;
    if (!c->b283)
    {
        float sp = (float)c->f1f4;
        drag = -(sp * sp * g_6ae4e4);
    }
    float k;
    if (c->fdf8)
    {
        if (c->b282 > 0)
            k = g_6ae4f0;
        else
            k = g_6ae4ec;
    }
    else
        k = g_6ae4e8;
    float base = drag - k * drag * c->fdb4;
    Wheel_m3ph **wp = x->wheels;
    for (int i = 4; i; i--, wp++)
    {
        Wheel_m3ph *w = *wp;
        float f;
        if (c->f248 & 0x801c)
            f = FUN_449390(FUN_449370(FUN_4493a0(w->wee) * 9.58738e-05f)) * g_6ae4f4 * base;
        else if (w->surface & 0x801c)
            f = FUN_449390(FUN_449370(FUN_4493a0(w->wee) * 9.58738e-05f)) * g_6ae4f8 * base;
        else
            f = 0.0f;
        FUN_40f050(&w->v94, &w->v58, f);
    }
}

float FUN_502070(unsigned int gear, Ctx_m3ph *x, Car_m3ph *c)
{
    float res;
    if (gear)
    {
        float a = FUN_449370(FUN_4493a0(x->tyre[3].wbe) * 9.58738e-05f) * x->tyre[3].fa4;
        float r = FUN_449390(FUN_449370(FUN_4493a0(x->tyre[2].wbe) * 9.58738e-05f) * x->tyre[2].fa4 + a) * 0.5f;
        Tune_m3ph *t = c->tune;
        res = (t->gears[gear].ratio * t->f134c * t->f10ec) / t->fb94 * r;
    }
    else
        res = c->f21c;
    return res;
}

void FUN_5024c0(Car_m3ph *c, Ctx_m3ph *x)
{
    if (c->fe84)
        FUN_502420(c);
    if (FUN_43f9f0())
        return;
    if (FUN_4536f0(0x80))
    {
        c->fe84 = 0;
        if (c->gear < c->tune->top_gear)
        {
            c->gear++;
            c->shift = 1;
        }
        return;
    }
    if (!FUN_4536f0(0x40))
        return;
    c->fe84 = 0;
    if (c->gear <= 1)
        return;
    c->gear--;
    if (FUN_502070(c->gear, x, c) >= c->tune->f1644 && c->f38 < 0x80 && c->f34 > 0x10)
    {
        if (c->bd36 < 12)
        {
            c->fd94 = 180;
            c->fd98 = 60;
        }
        c->fd9c = 60;
        c->bd36 = 0x50;
        c->shift = 0;
    }
    else
        c->shift = 3;
}

void FUN_5025c0(Car_m3ph *c, Ctx_m3ph *x)
{
    float sp = FUN_502070(c->gear, x, c);
    switch (c->shift)
    {
    case 1:
        if (!c->f3c && (!c->f1f4 || !c->f29c || c->tune->f15f8 > c->f21c))
            c->shift = 2;
        {
            int v = c->f29c - 0x40;
            if (v < 0)
                v = 0;
            c->f34 = v;
            c->f29c = v;
        }
        return;
    case 2:
        if (c->f3c < 0xff)
        {
            c->f34 = 0;
            c->f29c = 0;
        }
        else
            c->shift = 0;
        if (c->tune->f15f8 > c->f21c || !c->f1f4)
            c->shift = 0;
        return;
    case 3:
        if (sp > c->f21c)
        {
            c->f34 = 0xed;
            if (c->f21c >= c->tune->f1644)
                c->shift = 4;
            return;
        }
        c->shift = 0;
        return;
    case 4:
        c->f34 = 0xed;
        if (c->tune->f1644 > sp)
            c->shift = 0;
        return;
    default:
        c->f29c = c->f34;
        return;
    }
}

// NONMATCHING: every helper convention matches; only the 0.5 constant is loaded early into its own register
void FUN_502c90(Car_m3ph *c, Ctx_m3ph *x)
{
    FUN_500230(x);
    FUN_5003c0(c, x);
    FUN_500580(c, x);
    FUN_500700(c, x);
    switch (c->b13)
    {
    case 1:
        FUN_5024c0(c, x);
        break;
    default:
        FUN_502420(c);
        break;
    }
    FUN_5025c0(c, x);
    float bias = FUN_520960(c->f38);
    Tune_m3ph *t = c->tune;
    float fr = 1.0f / (t->f180c + 1.0f);
    float rr = 1.0f / (t->f1858 + 1.0f);
    float l = (rr - fr) * bias + fr;
    float m = t->f17c0 * t->mass;
    float rear = (((t->fb94 * m) * l) * bias) * 0.5f;
    float front = ((((1.0f - l) * t->fb48) * m) * bias) * 0.5f;
    x->tyre[0].f94 = front;
    x->tyre[1].f94 = front;
    x->tyre[2].f94 = rear;
    x->tyre[3].f94 = rear;
    FUN_500950(x, c);
    FUN_502a00(c);
    FUN_500b30(x, c);
    FUN_500c60(c, x);
    FUN_500ea0(c, x);
    FUN_5019c0(x);
    FUN_500ff0(c, x);
    FUN_501240(c, x);
    FUN_5026f0(x, c);
    FUN_501ad0(x);
    FUN_501190(x, c);
    FUN_501680(c, x);
    FUN_501c90(c, x);
    FUN_501ba0(x, c);
    FUN_502120(x, c);
    FUN_502270(c, x);
}
KEEP_FUNCTION(FUN_502c90)
