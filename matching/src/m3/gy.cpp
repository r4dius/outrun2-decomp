#include "matching.h"
#include <stdlib.h>

struct Vec3_m3gy
{
    float x;
    float y;
    float z;
};

struct Flags4_m3gy
{
    unsigned int lo : 16;
    unsigned int b16 : 1;
    unsigned int b17 : 1;
    unsigned int r18 : 5;
    unsigned int b23 : 1;
    unsigned int grip : 2;
    unsigned int r26 : 6;
};

struct Flags8_m3gy
{
    unsigned int b0 : 6;
    unsigned int b6 : 1;
    unsigned int b7 : 1;
    unsigned int b8 : 1;
    unsigned int b9 : 1;
    unsigned int b10 : 1;
    unsigned int b11 : 1;
    unsigned int b12 : 1;
    unsigned int b13 : 1;
    unsigned int rest : 18;
};

struct Key_m3gy
{
    int k0;
    int k1;
    short w64;
    char b66;
    char pad67;
    int k3;
};

struct Tune_m3gy
{
    char pad0[0xb48];
    float fb48;
    char padb4c[0xb94 - 0xb4c];
    float fb94;
    char padb98[0x10a0 - 0xb98];
    unsigned int f10a0;
    char pad10a4[0x1644 - 0x10a4];
    float f1644;
    char pad1648[0x17c0 - 0x1648];
    float f17c0;
    char pad17c4[0x1c34 - 0x17c4];
    float f1c34;
    char pad1c38[0x1c80 - 0x1c38];
    float f1c80;
    char pad1c84[0x1ccc - 0x1c84];
    float f1ccc;
    char pad1cd0[0x1d18 - 0x1cd0];
    float f1d18;
    char pad1d1c[0x1d64 - 0x1d1c];
    float f1d64;
};

struct Wheel_m3gy
{
    short w0;
    short w2;
    char pad4[0xa4 - 0x4];
    float fa4;
    float fa8;
    char padac[0xc4 - 0xac];
    Vec3_m3gy nc4;
    char padd0[0xf4 - 0xd0];
};

struct Mat_m3gy
{
    float m[16];
};

struct __declspec(align(16)) Ctx_m3gy
{
    char pad0[0x10];
    Mat_m3gy m10;
    char pad50[0x5c - 0x50];
    Vec3_m3gy v5c;
    char pad68[0x220 - 0x68];
    Vec3_m3gy v220;
    char pad22c[0x244 - 0x22c];
    unsigned int f244;
    char pad248[0x288 - 0x248];
    Wheel_m3gy wheel[4];
    char pad658[0x900 - 0x658];
};

struct Car_m3gy
{
    char pad0[0x4 - 0x0];
    Flags4_m3gy f4;
    Flags8_m3gy f8;
    unsigned int fc;
    unsigned char b10;
    char pad11[0x13 - 0x11];
    char b13;
    Vec3_m3gy pos;
    Vec3_m3gy vel;
    short w2c;
    short w2e;
    short w30;
    char pad32[0x34 - 0x32];
    int f34;
    int f38;
    int f3c;
    char pad40[0x48 - 0x40];
    int f48;
    char pad4c[0x4e - 0x4c];
    short w4e;
    char pad50[0x5c - 0x50];
    Key_m3gy key;
    char pad6c[0x162 - 0x6c];
    short w162;
    char pad164[0x16a - 0x164];
    short w16a;
    Vec3_m3gy v16c;
    float f178;
    short w17c;
    short w17e;
    short w180;
    char pad182[0x184 - 0x182];
    Key_m3gy k184;
    char pad194[0x1c4 - 0x194];
    float f1c4;
    float f1c8;
    char pad1cc[0x1d0 - 0x1cc];
    float f1d0;
    float f1d4;
    unsigned int f1d8;
    float f1dc;
    float f1e0;
    float f1e4;
    float f1e8;
    float f1ec;
    float f1f0;
    unsigned int f1f4;
    char pad1f8[0x202 - 0x1f8];
    short w202;
    char pad204[0x208 - 0x204];
    unsigned int f208;
    int f20c;
    int f210;
    char pad214[0x21c - 0x214];
    float f21c;
    char pad220[0x244 - 0x220];
    unsigned int f244;
    char pad248[0x264 - 0x248];
    float f264;
    float f268;
    float f26c;
    char pad270[0x282 - 0x270];
    unsigned char b282;
    unsigned char b283;
    char pad284[0x296 - 0x284];
    char b296;
    char pad297[0x2b4 - 0x297];
    Tune_m3gy * tune;
    char pad2b8[0x2c8 - 0x2b8];
    float f2c8;
    char pad2cc[0x2d8 - 0x2cc];
    Vec3_m3gy v2d8;
    Vec3_m3gy v2e4;
    unsigned int f2f0;
    char pad2f4[0x2f8 - 0x2f4];
    float f2f8;
    char pad2fc[0xb72 - 0x2fc];
    short wb72;
    char padb74[0xd14 - 0xb74];
    int fd14;
    char padd18[0xd23 - 0xd18];
    char bd23;
    char padd24[0xd36 - 0xd24];
    char bd36;
    char padd37[0xd38 - 0xd37];
    float fd38;
    char padd3c[0xd46 - 0xd3c];
    short wd46;
    char padd48[0xd4c - 0xd48];
    short wd4c;
    char padd4e[0xd94 - 0xd4e];
    int fd94;
    int fd98;
    int fd9c;
    char padda0[0xdb0 - 0xda0];
    char bdb0;
    char paddb1[0xe10 - 0xdb1];
    float fe10[22];
    float fe68;
    float fe6c;
    unsigned char be70;
    char pade71[0xe74 - 0xe71];
    int fe74;
    int fe78;
    int fe7c;
    int fe80;
    int fe84;
    int fe88;
    int fe8c;
    int fe90;
    float fe94;
    float fe98;
    char pade9c[0x102c - 0xe9c];
    float f102c;
    char pad1030[0x1034 - 0x1030];
    Vec3_m3gy v1034;
    Vec3_m3gy v1040;
};

struct Slot_m3gy
{
    Car_m3gy *car;
    char pad4[0x38];
};

struct Net_m3gy
{
    int FUN_55a930();
};

extern Ctx_m3gy g_82e7f0;
extern Slot_m3gy g_799d18_gy[];
extern unsigned char g_79fb48[];
extern Net_m3gy g_7f9460;
extern int g_780258;
extern float g_7162c4;
extern int g_841fa4;

int FUN_44fe40();
float FUN_40eeb0(Vec3_m3gy *v);
void FUN_40f050(Vec3_m3gy *out, const Vec3_m3gy *v, float s);
void FUN_40ef70(Vec3_m3gy *out, const Vec3_m3gy *v);
void FUN_40f280(Vec3_m3gy *out, const Vec3_m3gy *a, const Vec3_m3gy *b);
float __fastcall FUN_4493a0(int v);
float FUN_449360(float a);
float FUN_449370(float a);
float FUN_449390(float a);
float FUN_40f140(const Vec3_m3gy *a, const Vec3_m3gy *b);
float FUN_40efd0(const Vec3_m3gy *a, const Vec3_m3gy *b);
void FUN_40efa0(Vec3_m3gy *out, const Vec3_m3gy *a, const Vec3_m3gy *b);
void FUN_40ef00(Vec3_m3gy *v);
float FUN_40f0e0(const Vec3_m3gy *v);
void FUN_40eff0(Vec3_m3gy *out, const Vec3_m3gy *a, const Vec3_m3gy *b);
int FUN_453720(int);
int FUN_44c940(int);
float FUN_45d0e0();
unsigned char FUN_43f9f0();
unsigned char FUN_43f9c0();
int FUN_44ff10();
void FUN_43cc20(int);
int FUN_451350(int);
void FUN_409ef0();
void FUN_487740(Car_m3gy *c);
void FUN_40a270(const Vec3_m3gy *v);
void FUN_40a7d0(Vec3_m3gy *out, const Vec3_m3gy *v);
void FUN_40a0d0(void *m);
void FUN_40a010();
void FUN_49fad0(Car_m3gy *c);
void FUN_502c90(Car_m3gy *c, Ctx_m3gy *x);
void FUN_4a8100(Car_m3gy *c, Ctx_m3gy *x);
void FUN_455f50(Car_m3gy *c);
void FUN_4a2130(Car_m3gy *c);
unsigned short FUN_43d470(int);
unsigned char FUN_45a2b0(int);
int FUN_45c440();
void FUN_46c390(Car_m3gy *c, Ctx_m3gy *x);
void FUN_4a2ee0(Car_m3gy *c);
void FUN_457770();

float FUN_449360_o(float a);
// NONMATCHING: stack-slot and register assignment differ (struct copies and spills)
void FUN_49fb70(Car_m3gy *c, Ctx_m3gy *x)
{
    float s;
    int dt = FUN_44fe40();
    if (dt > 60)
        return;
    if (dt <= 10)
        c->w202 = 0;
    if (dt <= 0 || c->f1c4 / (float)dt * 3624.04f > c->tune->f17c0 * 9.80665f)
        c->f38 = 0xff;
    else if (c->f38 < 10)
        c->f38 = 10;
    c->f34 = 0;
    if (dt > 0)
    {
        Vec3_m3gy v = x->v5c;
        s = FUN_40eeb0(&v) / dt;
        s = c->f1c8 * 60.2f + s;
        if (s > 0.0f)
        {
            FUN_40f050(&v, &v, s);
            FUN_40ef70(&x->v5c, &v);
        }
    }
    if (dt > 1)
    {
        Vec3_m3gy d;
        d.x = -FUN_449360(FUN_4493a0(c->wd4c) * 9.5873802e-05f);
        d.y = 0.0f;
        d.z = -FUN_449370(FUN_4493a0(c->wd4c) * 9.5873802e-05f);
        FUN_40f280(&d, &d, &x->wheel[3].nc4);
        FUN_40eeb0(&d);
        Vec3_m3gy w = x->v5c;
        FUN_40f280(&w, &w, &d);
        s = FUN_40eeb0(&w) / dt;
        FUN_40f050(&w, &w, s);
        FUN_40ef70(&x->v5c, &w);
    }
}

// NONMATCHING: stack-slot and register assignment differ (struct copies and spills)
void FUN_4a4d20(Car_m3gy *c)
{
    c->fc &= ~0x40000;
    float best = 0.0f;
    int id = -1;
    int i = 9;
    for (Slot_m3gy *p = &g_799d18_gy[1]; p < &g_799d18_gy[24]; p++, i++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3gy *o = p->car;
        if (o->f4.lo & 0x40)
            continue;
        if (g_7f9460.FUN_55a930() && o->fd14)
            continue;
        Vec3_m3gy *op = &o->pos;
        Vec3_m3gy *mp = &c->pos;
        float dist = FUN_40f140(mp, op);
        float t;
        if (10.0f > dist)
            t = 10.0f;
        else if (dist > 50.0f)
            t = 50.0f;
        else
            t = dist;
        float near_ = 1.0f - (t - 10.0f) * 0.025f;
        float sp = o->f1c4 * 216.72f;
        float fast = 1.0f;
        if (300.0f > sp)
            fast = sp * 0.0033333334f;
        Vec3_m3gy mv;
        Vec3_m3gy ov;
        mv.x = c->vel.x;
        mv.y = c->vel.y;
        mv.z = c->vel.z;
        ov.x = o->vel.x;
        ov.y = o->vel.y;
        ov.z = o->vel.z;
        FUN_40eeb0(&mv);
        FUN_40eeb0(&ov);
        float al = FUN_40efd0(&mv, &ov);
        if (0.0f > al)
            al = 0.0f;
        else if (al > 1.0f)
            al = 1.0f;
        Vec3_m3gy dv;
        FUN_40efa0(&dv, op, mp);
        FUN_40eeb0(&dv);
        float e = FUN_40efd0(&ov, &dv);
        float c1 = FUN_449370(0.087266462f);
        float c2 = FUN_449370(0.34906584f);
        float k = (e - c2) / (c1 - c2);
        if (0.0f > k)
            k = 0.0f;
        else if (k > 1.0f)
            k = 1.0f;
        float s = k * al * fast * near_;
        if (s > best)
        {
            best = s;
            id = i;
            if (s > 0.18f && abs(c->w162) < 1500)
            {
                o->wb72 = 180;
                c->fc |= 0x40000;
                c->fe78++;
            }
        }
        if (o->wb72 > 0)
            o->wb72--;
    }
    c->fe68 = best;
    c->fe74 = id;
    float q = (1.0f - c->f38 * 0.0039215689f) * best * c->f34 * 0.0039215689f;
    float r = FUN_449370(FUN_4493a0(c->wd46) * 9.5873802e-05f) * q;
    unsigned char n = c->be70;
    if ((n + 1) * r * 0.0055555557f > c->fe6c)
    {
        if (n < 180)
            c->be70 = n + 1;
        c->fe6c = c->be70 * r * 0.0055555557f;
        return;
    }
    if (n > 0)
    {
        c->fe6c -= c->fe6c / n;
        c->be70 = n - 1;
    }
    else
    {
        c->be70 = 0;
        c->fe6c = 0.0f;
    }
}

void FUN_4a50f0(Car_m3gy *c)
{
    if (c->b13 != 1)
        return;
    if (c->b282 > 0 || c->b283 > 0 || c->f2c8 > 0.0f || c->f2f8 > 0.0f || c->fe84)
        return;
    int ok = c->f208 < c->tune->f10a0;
    int fast = c->f1c4 > c->fe10[c->f208] ? 1 : 0;
    ok &= c->f3c >= 0xff & fast;
    ok &= FUN_453720(1) >= 0xaf;
    ok &= FUN_453720(2) <= 0;
    if (ok & (c->bd36 <= 0))
        c->fe7c++;
    else if (--c->fe7c > 180)
        c->fe7c = 180;
    if (c->b296 == 1)
        c->fe7c = 0;
    if (c->fe7c >= 480)
    {
        c->fe7c = 0;
        c->fe84 = 1;
    }
    else
    {
        c->fe84 = 0;
        if (c->fe7c >= 180)
        {
            c->fe80 = 1;
            goto clamp;
        }
    }
    c->fe80 = 0;
clamp:
    int t = c->fe7c;
    if (t < 0)
        t = 0;
    else if (t > 480)
        t = 480;
    c->fe7c = t;
}

void FUN_4a5260(Car_m3gy *c, Ctx_m3gy *x)
{
    if (!g_780258)
        return;
    unsigned int mask = ~(FUN_44c940(c->key.k3) ? 0x801c : 0x809c);
    int was = c->fe90;
    if (!(mask & c->f244))
    {
        c->fe90 = 1;
        c->fe94 = c->f26c;
    }
    else
    {
        c->fe90 = 0;
        if (was)
        {
            Vec3_m3gy d;
            Vec3_m3gy e;
            Vec3_m3gy g;
            d.y = 0.0f;
            d.x = -FUN_449360(FUN_4493a0(c->wd4c) * 9.5873802e-05f);
            d.z = -FUN_449370(FUN_4493a0(c->wd4c) * 9.5873802e-05f);
            FUN_40f280(&d, &d, &x->wheel[3].nc4);
            FUN_40ef00(&d);
            FUN_40f280(&e, &x->v5c, &d);
            float f = FUN_40f0e0(&e);
            c->fe98 = 3.4028235e+38f;
            if (!(1.1920929e-07f > FUN_449390(f)))
            {
                FUN_40eff0(&g, &e, &d);
                if (g.y >= 0.0f)
                    c->fe98 = c->f264 / f * -60.2f;
                else
                    c->fe98 = c->f268 / f * 60.2f;
            }
        }
    }
    if (c->fe90)
    {
        if ((c->fe88 += 2) > 120)
            c->fe88 = 120;
        c->fe8c = c->fe88;
    }
    else if (--c->fe88 < 0)
        c->fe88 = 0;
    if (c->b283 > 0 || c->f2c8 > 0.0f || c->f2f8 > 0.0f || c->bd36 > 0)
        c->fe88 = 0;
}

float FUN_449360_o(float a);
// NONMATCHING: stack-slot and register assignment differ (struct copies and spills)
void FUN_4a5650(Car_m3gy *c, Ctx_m3gy *x)
{
    float s = FUN_45d0e0();
    if (0.0f >= s)
        return;
    float v = s * 2.7685492f;
    c->f1c4 = v;
    if (c->f178 > v)
        c->f1c4 = c->f178;
    if (c->f1f4 > 0)
    {
        Vec3_m3gy w;
        w.x = c->vel.x;
        w.y = c->vel.y;
        w.z = c->vel.z;
        FUN_40eeb0(&w);
        FUN_40f050(&w, &w, c->f1c4);
        c->vel.x = w.x;
        c->vel.y = w.y;
        c->vel.z = w.z;
    }
    else
    {
        c->vel.x = -FUN_449360(FUN_4493a0(c->w2e) * 9.5873802e-05f) * c->f1c4;
        c->vel.y = 0.0f;
        c->vel.z = -FUN_449370(FUN_4493a0(c->w2e) * 9.5873802e-05f) * c->f1c4;
    }
    c->f208 = c->tune->f10a0;
    c->f21c = c->tune->f1644;
    double t = c->f21c;
    c->f3c = 0xff;
    int r = (int)(t * 9.549296f);
    c->f20c = r;
    c->f210 = r;
    c->f48 = r;
    float sp = c->f1c4 * 60.2f;
    x->wheel[3].fa4 = sp;
    x->wheel[2].fa4 = sp;
    x->wheel[1].fa4 = sp;
    x->wheel[0].fa4 = sp;
    float sf = c->f1c4 / c->tune->fb48 * 60.2f;
    x->wheel[1].fa8 = sf;
    x->wheel[0].fa8 = sf;
    float sr = c->f1c4 / c->tune->fb94 * 60.2f;
    x->wheel[3].fa8 = sr;
    x->wheel[2].fa8 = sr;
}

// NONMATCHING: stack-slot and register assignment differ (struct copies and spills)
void FUN_4a8330(Car_m3gy *c)
{
    Ctx_m3gy save;
    if (!FUN_43f9f0() && !FUN_43f9c0())
        FUN_44ff10();
    c->f8.b7 = c->f8.b6;
    c->f8.b9 = c->f8.b8;
    c->f8.b11 = c->f4.b17;
    c->f8.b12 = c->f4.b16;
    c->f8.b13 = 0;
    c->f1d8 = c->f208;
    c->f1d4 = c->f1d0;
    c->f1d0 = c->f1c4 - c->f178;
    c->f1e4 = c->f1e0;
    c->f1e0 = c->v2d8.y - c->f1dc;
    c->f1dc = c->v2d8.y;
    c->f1e8 = c->vel.x;
    c->f1ec = c->vel.y;
    c->f1f0 = c->vel.z;
    FUN_43cc20(c->key.k0);
    if (c->f4.b23)
        save = g_82e7f0;
    if (c->bd23 > 0)
        c->bd23--;
    c->v16c = c->pos;
    c->w17e = c->w2e;
    c->w17c = c->w2c;
    c->w180 = c->w30;
    c->k184 = c->key;
    c->v1040 = c->v2d8;
    c->v1034 = c->v2e4;
    c->f2f0 &= ~1;
    c->f4.grip = FUN_451350(FUN_44c940(c->key.k3));
    if (!c->key.k0)
        c->key.k1 = 0;
    else if (c->f4.grip == 0)
        c->key.k1 = 100;
    else
        c->key.k1 = c->f4.grip == 1 ? 101 : -1;
    FUN_409ef0();
    FUN_487740(c);
    FUN_40a270(&c->pos);
    Vec3_m3gy t;
    FUN_40a7d0(&t, &g_82e7f0.v220);
    FUN_40a270(&t);
    FUN_40a0d0(&g_82e7f0.m10);
    float inv = 1.0f / g_7162c4;
    g_82e7f0.v5c.x = inv * c->vel.x;
    g_82e7f0.v5c.y = c->vel.y * inv;
    g_82e7f0.v5c.z = inv * c->vel.z;
    FUN_49fad0(c);
    FUN_49fb70(c, &g_82e7f0);
    FUN_4a4d20(c);
    FUN_4a50f0(c);
    FUN_4a5260(c, &g_82e7f0);
    FUN_502c90(c, &g_82e7f0);
    FUN_4a8100(c, &g_82e7f0);
    FUN_40a010();
    FUN_455f50(c);
    FUN_4a2130(c);
    if (!c->key.k0)
    {
        int n = FUN_43d470(0) + 1;
        g_841fa4 = n;
        c->f102c = (float)c->key.w64 / (float)(n + 0xf2);
    }
    else
    {
        int n = g_841fa4;
        c->f102c = (float)(c->key.w64 + n) / (float)(n + 0xf2);
    }
    c->key.b66 = 0;
    c->bdb0 = FUN_45a2b0(c->b10);
    if (g_780258 == 2 && FUN_45c440() == 0x12)
        FUN_4a5650(c, &g_82e7f0);
    else if (g_7f9460.FUN_55a930())
        FUN_46c390(c, &g_82e7f0);
    FUN_4a2ee0(c);
    if (c->f4.b23)
    {
        g_82e7f0.wheel[0].w2 = save.wheel[0].w2;
        g_82e7f0.wheel[1].w2 = save.wheel[1].w2;
        g_82e7f0.wheel[0].w0 = save.wheel[0].w0;
        g_82e7f0.wheel[1].w0 = save.wheel[1].w0;
        g_82e7f0.wheel[2].w0 = save.wheel[2].w0;
        g_82e7f0.wheel[3].w0 = save.wheel[3].w0;
    }
    if (g_780258 == 4)
        FUN_457770();
}

KEEP_FUNCTION(FUN_4a8330)

int FUN_453750(int);

void FUN_4a2fa0(Car_m3gy *c, Ctx_m3gy *x)
{
    int a1 = FUN_453720(1);
    int a2 = FUN_453720(2);
    int b1 = FUN_453750(1);
    int b2 = FUN_453750(2);
    if (c->bd36 > 0)
        c->bd36--;
    if (a2 > 10 && b2 <= 10 && a1 < 250)
        c->bd36 = 40;
    if (a1 < 250 && b1 >= 250 && a2 > 10)
        c->bd36 = 40;
    if (c->b13 == 1)
    {
        if (c->fd94 > 0)
            c->fd94--;
        if (c->fd98 > 0)
            c->fd98--;
        if (c->fd9c > 0)
            c->fd9c--;
    }
    c->fd38 = 1.0f;
    if (c->f1f4 > 0)
    {
        short st = c->w4e;
        int as = abs(st);
        if (as >= 0x300 && c->bd36 > 0)
        {
            if (as > 0x600)
                c->bd36 = 12;
            int p = c->w16a * st;
            if (p < 0)
                c->fd38 = c->tune->f1c34;
            else if (p > 0)
                c->fd38 = c->tune->f1ccc;
            else
                c->fd38 = c->tune->f1c80;
            float k;
            if (st > 0)
                k = (c->w202 - 0x7f00) * (-1.5378937e-05f);
            else
                k = (c->w202 + 0x7f00) * 1.5378937e-05f;
            if (0.0f > k)
                k = 0.0f;
            else if (k > 1.0f)
                k = 1.0f;
            c->fd38 -= (1.0f - (1.0f - a1 * 0.0039215689f) * k) * (c->tune->f1d64 - c->tune->f1d18) + c->tune->f1d18;
        }
    }
    if (x->f244 & 8)
    {
        float lim = FUN_449390(FUN_449360(FUN_4493a0(c->w4e) * 9.5873802e-05f)) * 0.25f + 0.75f;
        if (lim > c->fd38)
            c->fd38 = lim;
    }
    if (abs(c->w4e) > 0x3800)
    {
        if ((c->w4e > 0 && c->f26c > 0.0f) || (c->w4e < 0 && 0.0f > c->f26c))
            c->fd38 = 1.0f;
    }
    c->fd38 = 0.0f > c->fd38 ? 0.0f : (c->fd38 > 1.0f ? 1.0f : c->fd38);
}


struct Tyre_m3gy
{
    char pad0[8];
    float f8;
    char padc[0x18 - 0xc];
    float comp;
    float prev;
    float speed;
    float force;
    float f28;
};

struct Axle_m3gy
{
    float v;
    char pad4[0x48];
};

struct Susp_m3gy
{
    Axle_m3gy p[0x1a];
};

struct Rig_m3gy
{
    char pad0[0x2b4];
    Susp_m3gy *susp;
};

struct Body_m3gy
{
    char pad0[0x248];
    Tyre_m3gy *wheel[4];
};


float FUN_518110();
float FUN_449380(float);

static __forceinline void Comp_m3gy(Tyre_m3gy *w)
{
    float d = w->f8 - w->f28;
    if (0.0f > d)
        d = 0.0f;
    float old = w->comp;
    w->comp = d;
    w->speed = (d - old) * 60.2f;
    w->prev = old;
}

float FUN_518110_o();
// NONMATCHING: EXE pushes all callee-saved registers up front (no shrink-wrap) and keeps r in the dead first-argument slot
void FUN_4a1b70(Rig_m3gy *c, Body_m3gy *b)
{
    float r = FUN_518110_o() + 1.0f;
    Comp_m3gy(b->wheel[0]);
    Comp_m3gy(b->wheel[1]);
    Comp_m3gy(b->wheel[2]);
    Comp_m3gy(b->wheel[3]);
    Tyre_m3gy **pw = b->wheel;
    for (unsigned int i = 0; i < 4; i++, pw++)
    {
        Tyre_m3gy *w = *pw;
        float comp = w->comp;
        unsigned int ax = i >> 1;
        Tyre_m3gy *o = b->wheel[(i & 2) - (i & 1) + 1];
        float f = 0.0f - (comp - c->susp->p[ax + 0xe].v) * c->susp->p[ax + 0x16].v * r;
        f -= (comp - o->comp) * c->susp->p[ax + 0x18].v * r;
        float bump = comp - c->susp->p[ax + 0x10].v;
        if (0.0f > bump)
            f -= c->susp->p[ax + 0x16].v * bump * r;
        float reb = comp - c->susp->p[ax + 0x12].v;
        if (reb > 0.0f)
            f -= c->susp->p[ax + 0x16].v * reb * r;
        float v = FUN_449390(w->speed);
        float d2 = (v * v * v + 1.0f) * v * 0.5f;
        if (d2 > 1.0f)
            d2 = (FUN_449380(v) + d2) * 0.5f;
        float s = FUN_449390((comp - c->susp->p[ax + 0xe].v) * 6.6666665f);
        float s2;
        if (0.0f > s)
            s2 = 0.0f;
        else if (s > 1.0f)
            s2 = 1.0f;
        else
            s2 = s;
        float dmp = (1.0f - s2 * 0.4f) * 19228.988f * d2;
        float df;
        if (w->speed >= 0.0f)
            df = 0.0f - dmp;
        else
            df = dmp * 0.7368476f;
        w->force = (df + f) * 0.10197162f;
    }
}

