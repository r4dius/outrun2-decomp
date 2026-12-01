#include "matching.h"

struct GhostFrame_4668f0
{
    float x, y, z;
    short rx, ry, rz;
    short gear;
    float f14, f18, f1c, f20;
    short f24, f26, f28, f2a;
    short f2c, f2e;
};

void FUN_466720(GhostFrame_4668f0 *prev, GhostFrame_4668f0 *out, GhostFrame_4668f0 *d)
{
    out->gear = prev->gear + d->gear;
    out->x = prev->x + d->x;
    out->y = prev->y + d->y;
    out->z = prev->z + d->z;
    out->rx = d->rx;
    out->ry = d->ry;
    out->rz = d->rz;
    out->f2c = prev->f2c + d->f2c;
    out->f2e = prev->f2e + d->f2e;
    out->f14 = d->f14;
    out->f1c = d->f1c;
    out->f24 = d->f24;
    out->f26 = d->f26;
    out->f28 = d->f28;
    out->f2a = out->f2e;
    out->f18 = 0.0f;
    out->f20 = 0.0f;
}

void FUN_466030(GhostFrame_4668f0 *prev, GhostFrame_4668f0 *out, GhostFrame_4668f0 *cur)
{
    out->gear = cur->gear - prev->gear;
    out->f2c = cur->f2c - prev->f2c;
    out->f2e = cur->f2e - prev->f2e;
    out->x = cur->x - prev->x;
    if (out->x > 63.0f)
        out->x = 63.0f;
    else if (-63.0f > out->x)
        out->x = -63.0f;
    out->y = cur->y - prev->y;
    if (out->y > 31.0f)
        out->y = 31.0f;
    else if (-31.0f > out->y)
        out->y = -31.0f;
    out->z = cur->z - prev->z;
    if (out->z > 63.0f)
        out->z = 63.0f;
    else if (-63.0f > out->z)
        out->z = -63.0f;
    out->rx = cur->rx;
    out->ry = cur->ry;
    out->rz = cur->rz;
    out->f14 = cur->f14;
    out->f1c = cur->f1c;
    out->f24 = cur->f24;
    out->f26 = cur->f26;
    out->f28 = cur->f28;
}

struct Vec3_466e50
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_466e50
{
    float m[16];
};

struct Car_466e50
{
    char pad0[4];
    unsigned int flags4;
    char pad8[0x11 - 8];
    char course;
    char gear;
    char pad13;
    Vec3_466e50 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    short w32;
    char pad34[0x40 - 0x34];
    short w40;
    short pad42;
    short w44;
    char pad46[0x5c - 0x46];
    int f5c;
    char pad60[0x260 - 0x60];
    short w260;
    short w262;
    char pad264[0x2c8 - 0x264];
    float f2c8;
    char pad2cc[0x2d8 - 0x2cc];
    Vec3_466e50 vel;
    float f2e4;
    float f2e8;
    float f2ec;
    char pad2f0[0xb68 - 0x2f0];
    float fb68;
    char padb6c[0xc5c - 0xb6c];
    unsigned int flagsc5c;
};

struct Save_7f9228
{
    int magic;
    char pad4[0xf8 - 4];
    unsigned int count;
    char padfc[0x11b - 0xfc];
    char course;
    char gear;
    char pad11d[0x120 - 0x11d];
    unsigned char data[1];
};

extern int g_7f8ef4;
extern int g_7f8ef8;
extern unsigned char *g_7f91f0;
extern unsigned char *g_7f8d84;
extern GhostFrame_4668f0 g_7f92c8;
extern Mat_466e50 g_7f9300;
extern Car_466e50 *g_799d18_h;
extern Save_7f9228 *g_7f9228;
extern int g_7f91f4;
extern int g_78026c;
extern int g_780258;
extern unsigned char g_7f9220;
extern char g_64bfec;
extern int g_7f92b8;
bool FUN_48b310();
bool FUN_48b350();
void *FUN_44bea0();
void FUN_409ef0();
void FUN_40a0a0();
float __fastcall FUN_4493a0(int);
short __stdcall FUN_4493b0(float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(void *);
void FUN_40a010();
void FUN_409f90(void *);
void FUN_40a240();
void FUN_40a7d0(Vec3_466e50 *, const Vec3_466e50 *);
void FUN_40a220(void *);
void FUN_449640(Vec3_466e50 *out, Mat_466e50 *m);

struct GhostKey_466a20
{
    unsigned int moving : 1;
    unsigned int gear : 14;
    int f2c : 8;
    int f2e : 8;
    unsigned int spare : 1;
    float x, y, z;
    unsigned char rx, ry, rz;
    char pad13;
    short f14;
    short f1c;
    unsigned char f24, f26;
    signed char f28;
};

struct GhostDelta_4667d0
{
    unsigned int moving : 1;
    unsigned int gear : 3;
    int f2c : 3;
    int y : 9;
    unsigned int ry : 8;
    unsigned int rz : 8;
    int z : 12;
    int x : 12;
    unsigned int rx : 8;
    short f14;
    short f1c;
    unsigned char f24, f26;
    signed char f28;
};


void FUN_466a20(GhostKey_466a20 *out, GhostFrame_4668f0 *f)
{
    out->gear = (unsigned short)f->gear;
    out->x = f->x;
    out->y = f->y;
    out->z = f->z;
    out->rx = ((unsigned char *)&f->rx)[1];
    out->ry = ((unsigned char *)&f->ry)[1];
    out->rz = ((unsigned char *)&f->rz)[1];
    float k = 4096.0f;
    out->f2c = f->f2c >> 8;
    out->f2e = f->f2e >> 8;
    out->f14 = (short)(int)(f->f14 * k);
    out->f1c = (short)(int)(f->f1c * k);
    out->f24 = ((unsigned char *)&f->f24)[1];
    out->f26 = ((unsigned char *)&f->f26)[1];
    out->f28 = (signed char)(f->f28 >> 8);
    if (out->f1c || out->f14 || out->f24 || out->f26 || out->f28)
        out->moving = 1;
    else
        out->moving = 0;
}

void FUN_466af0(GhostFrame_4668f0 *out, GhostKey_466a20 *in)
{
    out->gear = in->gear;
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
    out->rx = in->rx << 8;
    out->ry = in->ry << 8;
    out->rz = in->rz << 8;
    out->f2c = in->f2c << 8;
    out->f2e = in->f2e << 8;
    if (in->moving)
    {
        float k = 0.00024414062f;
        out->f14 = in->f14 * k;
        out->f1c = in->f1c * k;
        out->f24 = in->f24 << 8;
        out->f26 = in->f26 << 8;
        out->f28 = in->f28 << 8;
    }
    else
    {
        out->f24 = 0;
        out->f26 = 0;
        out->f28 = 0;
        out->f14 = 0.0f;
        out->f1c = 0.0f;
    }
    out->f2a = out->f2e;
    out->f18 = 0.0f;
    out->f20 = 0.0f;
}

void FUN_4667d0(GhostDelta_4667d0 *out, GhostFrame_4668f0 *d)
{
    if (d->gear < 0)
        out->gear = 7;
    else if ((unsigned short)d->gear > 6)
        out->gear = 6;
    else
        out->gear = (unsigned short)d->gear;
    float k = 32.0f;
    out->x = (int)(d->x * k);
    out->y = (int)(d->y * 8.0f);
    out->z = (int)(d->z * k);
    out->rx = ((unsigned char *)&d->rx)[1];
    out->ry = ((unsigned char *)&d->ry)[1];
    out->rz = ((unsigned char *)&d->rz)[1];
    float s = 4096.0f;
    out->f2c = d->f2c >> 12;
    out->f14 = (short)(int)(d->f14 * s);
    out->f1c = (short)(int)(d->f1c * s);
    out->f24 = ((unsigned char *)&d->f24)[1];
    out->f26 = ((unsigned char *)&d->f26)[1];
    out->f28 = (signed char)(d->f28 >> 8);
    if (out->f1c || out->f14 || out->f24 || out->f26 || out->f28)
        out->moving = 1;
    else
        out->moving = 0;
}
void FUN_4668f0(GhostFrame_4668f0 *out, const unsigned char *in);
char FUN_4962a0();
short FUN_49b2d0();

// NONMATCHING: our build reuses eax (&delta) after the codec calls where the EXE reloads it (0.98)
void FUN_466e50(Car_466e50 *car)
{
    GhostFrame_4668f0 cur;
    Vec3_466e50 ang;
    Vec3_466e50 v;
    GhostFrame_4668f0 delta;
    Mat_466e50 m;
    if ((unsigned int)g_7f8ef4 >= 0xf61)
    {
        g_7f8ef8 = 1;
        return;
    }
    if ((unsigned int)(g_7f91f0 - g_7f8d84 + 0x1c) > 0x938c)
    {
        g_7f8ef8 = 1;
        return;
    }
    *(Vec3_466e50 *)&cur.x = car->pos;
    cur.ry = car->ry;
    cur.rx = car->rx;
    cur.rz = car->rz;
    cur.gear = car->w260;
    cur.f14 = car->f2c8;
    *(Vec3_466e50 *)&cur.f18 = car->vel;
    cur.f24 = FUN_4493b0(car->f2e4 * 10430.378f);
    cur.f26 = FUN_4493b0(car->f2e8 * 10430.378f);
    cur.f28 = FUN_4493b0(car->f2ec * 10430.378f);
    cur.f2a = car->w40;
    cur.f2c = car->w32;
    cur.f2e = car->w44;
    if (FUN_48b350())
    {
        if (!g_799d18_h->f5c)
            g_7f9300 = *(Mat_466e50 *)FUN_44bea0();
        FUN_409ef0();
        FUN_40a0a0();
        FUN_40a410(FUN_4493a0(cur.ry) * 9.58738019e-05f);
        FUN_40a3e0(FUN_4493a0(cur.rx) * 9.58738019e-05f);
        FUN_40a440(FUN_4493a0(cur.rz) * 9.58738019e-05f);
        FUN_40a0d0(&m);
        FUN_40a010();
        FUN_409f90(&g_7f9300);
        FUN_40a240();
        FUN_40a7d0(&v, (Vec3_466e50 *)&cur.x);
        FUN_40a220(&m);
        FUN_40a0d0(&m);
        FUN_449640(&ang, &m);
        cur.rx = FUN_4493b0(ang.x * 10430.378f);
        cur.ry = FUN_4493b0(ang.y * 10430.378f);
        cur.rz = FUN_4493b0(ang.z * 10430.378f);
        FUN_40a010();
        cur.x = v.x;
        cur.y = v.y;
        cur.z = v.z;
    }
    unsigned char *p;
    if (!g_7f8ef4)
    {
        p = g_7f91f0;
        FUN_466a20((GhostKey_466a20 *)p, &cur);
        FUN_466af0(&cur, (GhostKey_466a20 *)p);
    }
    else
    {
        FUN_466030(&g_7f92c8, &delta, &cur);
        p = g_7f91f0;
        FUN_4667d0((GhostDelta_4667d0 *)p, &delta);
        FUN_4668f0(&delta, p);
        FUN_466720(&g_7f92c8, &cur, &delta);
    }
    g_7f92c8 = cur;
    if (*p & 1)
    {
        if (g_7f8ef4)
            p += 0x10;
        else
            p += 0x1c;
    }
    else if (g_7f8ef4)
        p += 8;
    else
        p += 0x14;
    g_7f91f0 = p;
    g_7f8ef4++;
}

void FUN_467190()
{
    if (g_7f91f4)
        return;
    Car_466e50 *car = g_799d18_h;
    if (!FUN_48b310() || !FUN_48b350())
        FUN_466e50(car);
    g_7f91f4 = 1;
}

KEEP_FUNCTION(FUN_467190)

void FUN_4671d0(Car_466e50 *car)
{
    if (g_78026c != 0x10 && g_78026c != 0x12)
        return;
    if (g_780258 != 7 && !FUN_4962a0())
        return;
    if (FUN_49b2d0() > 0x3c)
    {
        Save_7f9228 *s = g_7f9228;
        g_7f91f0 = s->data;
        g_7f8d84 = s->data;
        s->course = car->course;
        char gear = car->gear;
        g_7f8ef4 = 0;
        s->gear = gear;
        return;
    }
    g_64bfec = 1;
    if (g_7f9220 & 0xf)
        return;
    FUN_466e50(car);
    g_7f92b8 = FUN_48b350() != 0;
}

KEEP_FUNCTION(FUN_4671d0)

float FUN_449380(float);

void FUN_4661f0(Car_466e50 *car, Vec3_466e50 *old)
{
    float dx = car->pos.x - old->x;
    float dy = car->pos.y - old->y;
    float dz = car->pos.z - old->z;
    short d = (short)(FUN_449380(dz * dz + dy * dy + dx * dx) * 14336.0f);
    car->w40 += d;
    car->w44 += d;
}

// NONMATCHING: EXE subtracts the zero-extended values in 32 bits and walks the first source (0.44)
void FUN_467800(short *out, const short *a, const short *b, float t)
{
    for (int i = 0; i < 3; i++)
    {
        int d = (unsigned short)b[i] - (unsigned short)a[i];
        out[i] = (int)((short)d * t) + (unsigned short)a[i];
    }
}

struct Spline_7f8d88
{
    char pad0[0x14];
    int count;
    char pad18[0x28 - 0x18];
};

struct GhostCurves_7f8d88
{
    Spline_7f8d88 c[3];
};

struct Curve_454fc0;

extern char *g_7f9224;
extern unsigned int g_7f91e4[];
extern GhostFrame_4668f0 g_7f9390[];
extern GhostCurves_7f8d88 g_7f8d88[];
extern Mat_466e50 g_7f9350;
extern unsigned char g_7f9340;
extern unsigned int g_7f9220_u;
char *FUN_4661c0(char *p, int count);
extern float g_62806c;
void FUN_4f6290(Spline_7f8d88 *s, float v, int n);
float FUN_454fc0(Curve_454fc0 *p, int x);

// NONMATCHING: Bezier blend scheduling and global reloads differ, stack slots differ (0.60)
int FUN_467e30(Car_466e50 *car, int idx)
{
    if (g_78026c != 0x10 && g_78026c != 0x12)
        return 1;
    if (g_780258 != 0 && g_780258 != 7 && !FUN_4962a0())
        return 0;
    if (idx >= 3)
        return 0;
    if (FUN_49b2d0() > 0x3c)
    {
        g_7f91e4[idx] = 0;
        Save_7f9228 *s = (Save_7f9228 *)(g_7f9224 + idx * 0x9cac);
        car->course = s->course;
        car->gear = s->gear;
        car->w260 = 1;
        car->w262 = 1;
        car->flagsc5c &= ~0x2000;
        car->fb68 = 0.0f;
        return 1;
    }
    car->flagsc5c |= 0x2000;
    Save_7f9228 *s = (Save_7f9228 *)(g_7f9224 + idx * 0x9cac);
    g_64bfec = 1;
    if (s->magic != 0x544f484e)
        return 0;
    if (!s->count)
        return 0;
    unsigned int n = g_7f91e4[idx];
    if (n >= 0xf61 || n >= s->count)
        return 1;
    float t;
    short w[3];
    unsigned int sub;
    Vec3_466e50 old;
    GhostFrame_4668f0 a;
    GhostFrame_4668f0 b;
    sub = g_7f9220_u & 0xf;
    if (sub)
    {
        t = sub * 0.0625f;
        char *p = FUN_4661c0((char *)s->data, n);
        if (n)
        {
            FUN_4668f0(&a, (unsigned char *)p);
            FUN_466720(&g_7f9390[idx], &b, &a);
        }
        else
            FUN_466af0(&b, (GhostKey_466a20 *)p);
        a = g_7f9390[idx];
        old = car->pos;
        if (sub == 1)
        {
            FUN_4f6290(&g_7f8d88[idx].c[0], b.x, g_7f9220_u + 0xf);
            FUN_4f6290(&g_7f8d88[idx].c[1], b.y, g_7f9220_u + 0xf);
            FUN_4f6290(&g_7f8d88[idx].c[2], b.z, g_7f9220_u + 0xf);
        }
        if (g_7f8d88[idx].c[0].count > 3)
        {
            car->pos.x = FUN_454fc0((Curve_454fc0 *)&g_7f8d88[idx].c[0], g_7f9220_u);
            car->pos.y = FUN_454fc0((Curve_454fc0 *)&g_7f8d88[idx].c[1], g_7f9220_u);
            car->pos.z = FUN_454fc0((Curve_454fc0 *)&g_7f8d88[idx].c[2], g_7f9220_u);
        }
        else
        {
            float my = (a.y + b.y) * 0.5f;
            float mz = (a.z + b.z) * 0.5f;
            float u = g_62806c - t;
            car->pos.x = ((a.x + b.x) * 0.5f * t * 2.0f + u * a.x) * u + b.x * t * t;
            car->pos.y = (my * t * 2.0f + u * a.y) * u + b.y * t * t;
            car->pos.z = (mz * t * 2.0f + u * a.z) * u + b.z * t * t;
        }
        FUN_467800(&car->rx, &a.rx, &b.rx, t);
        float u = g_62806c - t;
        car->w262 = car->w260;
        car->w260 = (short)((double)(unsigned short)a.gear * u + (double)(unsigned short)b.gear * t);
        car->f2c8 = u * a.f14 + b.f14 * t;
        if (car->f2c8 < 0.1f)
            car->f2c8 = 0.0f;
        car->vel.x = (u * a.f18 + (b.f18 + a.f18) * 0.5f * t * 2.0f) * u + b.f18 * t * t;
        car->vel.y = (u * a.f1c + (b.f1c + a.f1c) * 0.5f * t * 2.0f) * u + b.f1c * t * t;
        car->vel.z = (u * a.f20 + (b.f20 + a.f20) * 0.5f * t * 2.0f) * u + b.f20 * t * t;
        FUN_467800(w, &a.f24, &b.f24, t);
        car->f2e4 = FUN_4493a0((short)w[0]) * 9.58738019e-05f;
        car->f2e8 = FUN_4493a0((short)w[1]) * 9.58738019e-05f;
        car->f2ec = FUN_4493a0((short)w[2]) * 9.58738019e-05f;
        FUN_467800(w, &a.f2a, &b.f2a, t);
        car->w32 = w[1];
        FUN_4661f0(car, &old);
    }
    else
    {
        char *p = FUN_4661c0((char *)s->data, n);
        if (n)
        {
            FUN_4668f0(&b, (unsigned char *)p);
            FUN_466720(&g_7f9390[idx], &a, &b);
        }
        else
            FUN_466af0(&a, (GhostKey_466a20 *)p);
        g_7f9390[idx] = a;
        old = car->pos;
        if (!g_7f9220_u)
        {
            FUN_4f6290(&g_7f8d88[idx].c[0], a.x, g_7f9220_u);
            FUN_4f6290(&g_7f8d88[idx].c[1], a.y, g_7f9220_u);
            FUN_4f6290(&g_7f8d88[idx].c[2], a.z, g_7f9220_u);
        }
        car->pos.x = a.x;
        car->pos.y = a.y;
        car->pos.z = a.z;
        car->rx = a.rx;
        car->ry = a.ry;
        car->rz = a.rz;
        car->w260 = a.gear;
        car->f2c8 = a.f14;
        car->vel.x = a.f18;
        car->vel.y = a.f1c;
        car->vel.z = a.f20;
        car->f2e4 = FUN_4493a0(a.f24) * 9.58738019e-05f;
        car->f2e8 = FUN_4493a0(a.f26) * 9.58738019e-05f;
        car->f2ec = FUN_4493a0(a.f28) * 9.58738019e-05f;
        car->w32 = a.f2c;
        FUN_4661f0(car, &old);
        g_7f91e4[idx]++;
    }
    if (car->f2c8 > 0.0f)
        car->flags4 |= 0x80000000;
    else
        car->flags4 &= 0x7fffffff;
    if (FUN_48b350())
    {
        if (!g_799d18_h->f5c)
        {
            g_7f9350 = *(Mat_466e50 *)FUN_44bea0();
            g_7f9340 = 1;
        }
        Mat_466e50 m;
        Vec3_466e50 v;
        Vec3_466e50 ang;
        FUN_409ef0();
        FUN_40a0a0();
        FUN_40a410(FUN_4493a0(car->ry) * 9.58738019e-05f);
        FUN_40a3e0(FUN_4493a0(car->rx) * 9.58738019e-05f);
        FUN_40a440(FUN_4493a0(car->rz) * 9.58738019e-05f);
        FUN_40a0d0(&m);
        FUN_40a010();
        FUN_409f90(&g_7f9350);
        FUN_40a7d0(&v, &car->pos);
        FUN_40a220(&m);
        FUN_40a0d0(&m);
        FUN_449640(&ang, &m);
        car->rx = FUN_4493b0(ang.x * 10430.378f);
        car->ry = FUN_4493b0(ang.y * 10430.378f);
        car->rz = FUN_4493b0(ang.z * 10430.378f);
        FUN_40a010();
        car->pos.x = v.x;
        car->pos.y = v.y;
        car->pos.z = v.z;
    }
    return 1;
}

KEEP_FUNCTION(FUN_467e30)
