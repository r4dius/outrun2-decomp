// Car versus wall collision (FUN_504e70, FUN_5041b0) and its helpers; LTCG gives the helpers register conventions.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

struct Vec3_m3co
{
    float x, y, z;
};

struct Range_m3co
{
    short lo;
    short hi;
};

struct Hit_m3co
{
    int tri;
    int f4;
    int flags;
    int poly;
};

struct List_m3co
{
    int count;
    Vec3_m3co pts[32];
};

struct Ctx_m3co
{
    char pad0[0x10];
    float m10[12];
    Vec3_m3co pos;
    float w4c;
    char pad50[0x5c - 0x50];
    Vec3_m3co vel;
    char pad68[0x244 - 0x68];
    unsigned int flags;
    char pad248[0x628 - 0x248];
    Vec3_m3co up;
    char pad634[0x64c - 0x634];
    Vec3_m3co tri[3];
    unsigned int hits;
    char pad674[0x68c - 0x674];
    List_m3co list;
};

struct Car_m3co
{
    int kind;
    unsigned int flags;
    unsigned int f8;
    char padc[0x14 - 0xc];
    Vec3_m3co pos;
    Vec3_m3co vel;
    char pad2c[0x2e - 0x2c];
    short yaw;
    char pad30[0x5c - 0x30];
    int f5c;
    char pad60[0x64 - 0x60];
    short dist;
    char pad66[2];
    int course;
    char pad6c[0x160 - 0x6c];
    short heading;
    char pad162[0x1c4 - 0x162];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    unsigned int kmh;
    char pad1f8[0x264 - 0x1f8];
    float f264;
    float f268;
    float f26c;
    char pad270[0x281 - 0x270];
    unsigned char side;
    unsigned char damage;
    unsigned char b283;
    unsigned char stun;
    char pad285;
    short target;
    short w288;
    char pad28a[2];
    float f28c;
    int f290;
    char pad294[0x2a8 - 0x294];
    unsigned int ground;
    char pad2ac[0x2c8 - 0x2ac];
    float f2c8;
    char pad2cc[0x2e8 - 0x2cc];
    float f2e8;
    char pad2ec[0x2f8 - 0x2ec];
    float f2f8;
    char pad2fc[0x338 - 0x2fc];
    Vec3_m3co rear;
    Vec3_m3co front;
    char pad350[0xd23 - 0x350];
    signed char cooldown;
    float fd24;
    char padd28[0xd4c - 0xd28];
    short wd4c;
    short wd4e;
    char padd50[0xdb4 - 0xd50];
    float fdb4;
    char paddb8[0xdbc - 0xdb8];
    float fdbc;
    char paddc0[0xdf8 - 0xdc0];
    int fdf8;
    char paddfc[0xe64 - 0xdfc];
    float fe64;
};

extern Ctx_m3co g_850ba0;
extern Range_m3co g_5e0f20[][16];
extern Range_m3co g_5e1fa0[][16];
extern unsigned int g_5e0f00[8];
extern int *g_5e0ee0[];
extern int g_5e0df0[];
extern unsigned char g_5e0de0[];
extern unsigned char *g_780170[];
extern int g_780258;
extern int g_78024c;
extern int g_80fb14;
extern const float g_62806c;
extern const float g_619a34;
extern float g_7162c4;
extern const float g_6282cc;

float __fastcall FUN_4493a0(int);
short __stdcall FUN_4493b0(float);
float FUN_449330(float, float);
float FUN_449340(float);
float FUN_449380(float);
float FUN_449390(float);
int FUN_44dc50_s(int);
int FUN_44c940_s(int);
void FUN_4a47f0_s(Car_m3co *, int);
void FUN_4a6ea0(Car_m3co *, int, int, int);
unsigned short FUN_43d470_s(int);
void FUN_49a650_s(int, int, short, int, float);
void FUN_424940(unsigned int);
void FUN_409ef0();
void FUN_409f30();
void FUN_40a010();
void FUN_40a020();
void FUN_40a2d0(Vec3_m3co *);
void FUN_40a410(float);
void FUN_40a170(float *);
void FUN_40a190(float *);
void FUN_40a220(float *);
void FUN_40a100(float *);
float *FUN_40a0d0(float *);
void FUN_40a7d0(Vec3_m3co *out, const Vec3_m3co *v);
void FUN_40a8a0(Vec3_m3co *out, const Vec3_m3co *v);
float FUN_40efd0(const Vec3_m3co *a, const Vec3_m3co *b);
void FUN_40efa0(Vec3_m3co *out, const Vec3_m3co *a, const Vec3_m3co *b);
void FUN_40eff0(Vec3_m3co *out, const Vec3_m3co *a, const Vec3_m3co *b);
void FUN_40f280(Vec3_m3co *out, const Vec3_m3co *a, const Vec3_m3co *b);
void FUN_40f080(Vec3_m3co *out, const Vec3_m3co *v, float len);
float FUN_40f0e0(const Vec3_m3co *v);
float FUN_40f110(const Vec3_m3co *v);
void FUN_43d1d0(int, int, Vec3_m3co *, Vec3_m3co *, Vec3_m3co *, Vec3_m3co *);
void FUN_487790(float, float, float, float, float *, float *);
void FUN_502e20(float, float, Vec3_m3co *, Vec3_m3co *, Vec3_m3co *, Vec3_m3co *);
int FUN_43eb60_s(int, Vec3_m3co *, int *, int, int *);
int FUN_43f110(int, int, Vec3_m3co *, int *, int, int *);
void FUN_449640(Vec3_m3co *out, float *m);
void FUN_40f050(Vec3_m3co *out, const Vec3_m3co *v, float s);
int FUN_451350(int);

int FUN_5036c0(Car_m3co *c, unsigned short v)
{
    int idx = FUN_44dc50_s(c->course);
    int r = 0;
    if (!c->f5c)
    {
        int i = 0;
        for (Range_m3co *p = g_5e0f20[idx]; i < 16; i++, p++)
        {
            if (p->lo < 0)
                break;
            if (v >= p->lo && v <= p->hi)
            {
                r = 1;
                break;
            }
        }
    }
    return r;
}

int FUN_503720(Car_m3co *c, unsigned short v)
{
    int idx = FUN_44dc50_s(c->course);
    int r = 0;
    if (!c->f5c)
    {
        int i = 0;
        for (Range_m3co *p = g_5e1fa0[idx]; i < 16; i++, p++)
        {
            if (p->lo < 0)
                break;
            if (v >= p->lo && v <= p->hi)
            {
                r = 1;
                break;
            }
        }
    }
    return r;
}

// NONMATCHING: collision cluster helper, register convention or float order not reproduced yet
void FUN_503380(short v, Car_m3co *c)
{
    short q = -(v / 4);
    short h = (short)(c->wd4e - c->wd4c) / 2;
    short adj;
    c->f290 = 1;
    if ((h + q) * q >= 0)
        adj = h;
    else
        adj = -(q / 2);
    c->target = c->heading + adj + q - v;
}
KEEP_FUNCTION(FUN_503380)

void FUN_5033f0(Car_m3co *c, short d)
{
    float v = c->fdbc * c->speed * 3e+01f;
    c->f290 = 2;
    if (v > FUN_449390(c->f26c))
    {
        c->target = FUN_4493b0(FUN_449330(c->f26c, FUN_449380(v * v - c->f26c * c->f26c)) * 10430.378f) + c->wd4c;
    }
    else
    {
        c->f290 = 0;
        c->target = c->heading - d * 5 / 4;
        c->damage = 0;
    }
}

// NONMATCHING: 0.996: ours hands d to FUN_503380 in edi, the EXE copies it to eax first
void FUN_503a20(Car_m3co *c, Vec3_m3co *n, Ctx_m3co *x)
{
    c->f8 = (c->f8 & ~0x40) | 0x100;
    FUN_4a47f0_s(c, 1);
    short a = FUN_4493b0(FUN_449330(0.0f - n->z, n->x) * 10430.378f);
    if (abs((short)(a - c->wd4c)) >= 0x4000)
        a -= 0x8000;
    short d = c->heading - a;
    if (FUN_5036c0(c, c->dist))
    {
        float k = g_62806c - (g_62806c - c->fdb4) * 0.25f;
        Vec3_m3co *v = &x->vel;
        FUN_40f050(v, v, k);
        c->speed *= k;
    }
    if (c->stun <= 0)
    {
        int dmg = (int)((g_62806c - c->fdb4) * 24.0f);
        if (c->damage < (unsigned char)dmg)
            c->damage = dmg;
    }
    if (!c->fdf8)
    {
        if (c->kmh >= 100 && c->stun <= 0 && (!c->f5c || FUN_451350(FUN_44c940_s(c->course)) != 2))
            FUN_503380(d, c);
        else
        {
            c->f290 = 0;
            c->target = c->heading - d * 5 / 4;
        }
    }
    else
        FUN_5033f0(c, d);
    c->w288 = c->target - c->yaw;
    c->f28c = c->speed;
    c->b283 = 0x1e;
    c->stun = 0x24;
    if (c->cooldown <= 0)
    {
        c->cooldown = 0x3c;
        FUN_424940(0x4b);
    }
}

// NONMATCHING: collision cluster helper, register convention or float order not reproduced yet
void FUN_502f80(Vec3_m3co *n, List_m3co *lst, Ctx_m3co *x, unsigned int *flags, float *depth)
{
    Vec3_m3co nrm = *n;
    float deep = 0.0f;
    unsigned int fl = 0;
    int cnt;
    if (lst->count < 1)
        cnt = 1;
    else if (lst->count > 32)
        cnt = 32;
    else
        cnt = lst->count;
    Vec3_m3co *pt = lst->pts;
    for (int i = 0; i < cnt; i++, pt++)
    {
        Vec3_m3co p, e1, e2;
        FUN_40a7d0(&p, pt);
        FUN_40efa0(&e1, &p, &n[1]);
        FUN_40efa0(&e2, &p, &n[2]);
        float d1 = FUN_40efd0(&e1, n);
        float d2 = FUN_40efd0(&e2, n);
        if (g_619a34 > d1)
            fl |= 0x80000000u >> i;
        if (deep > d2)
            deep = d2;
    }
    float m = FUN_449390(deep);
    Vec3_m3co *pos = &x->pos;
    Vec3_m3co o = *pos;
    pos->x = nrm.x * m + o.x;
    pos->y = nrm.y * m + o.y;
    pos->z = nrm.z * m + o.z;
    *depth = m;
    *flags = fl;
}

struct Weight_m3co
{
    int idx;
    float w;
};

// NONMATCHING: 0.49: ours receives the list in esi (the EXE moves it from eax) and keeps the counters in other registers
int FUN_5030f0(List_m3co *lst, Ctx_m3co *x, Vec3_m3co *dir, unsigned int mask, Vec3_m3co *out)
{
    Vec3_m3co d;
    Weight_m3co ws[12];
    FUN_409ef0();
    FUN_40a190(x->m10);
    FUN_40a8a0(&d, dir);
    int n = 0;
    float sum = 0.0f;
    int cnt;
    if (lst->count < 1)
        cnt = 1;
    else if (lst->count > 32)
        cnt = 32;
    else
        cnt = lst->count;
    Vec3_m3co *pt = lst->pts;
    for (int i = 0; i < cnt; i++, pt++)
    {
        if ((int)(mask << i) < 0)
        {
            float w = FUN_40efd0(&d, pt);
            if (g_619a34 > w)
            {
                ws[n].idx = i;
                ws[n].w = w;
                sum += w;
                n++;
            }
        }
    }
    if (!n)
    {
        out->x = 0.0f;
        out->z = 0.0f;
        out->y = 0.0f;
        FUN_40a010();
        return 0;
    }
    float ax = 0.0f;
    float ay = 0.0f;
    float az = 0.0f;
    for (int k = 0; k < n; k++)
    {
        Vec3_m3co *p = &lst->pts[ws[k].idx];
        ax += p->x * ws[k].w;
        ay += p->y * ws[k].w;
        az += p->z * ws[k].w;
    }
    float inv = g_62806c / sum;
    out->x = inv * ax;
    out->z = inv * az;
    out->y = inv * ay;
    FUN_40a010();
    return 1;
}

float FUN_5034c0(Vec3_m3co *v, Vec3_m3co *b)
{
    Vec3_m3co n;
    float len2 = FUN_40f110(v);
    if (len2 > g_619a34)
    {
        float inv = g_62806c / FUN_449380(len2);
        n.x = (float)(inv * v->x);
        n.y = (float)(inv * v->y);
        n.z = (float)(inv * v->z);
    }
    else
    {
        float *m = FUN_40a0d0(0);
        n.x = m[8];
        n.y = m[9];
        n.z = m[10];
    }
    float d = FUN_40efd0(&n, b);
    return 1.5707964f - FUN_449340(FUN_449390(d));
}

// NONMATCHING: 0.83: ours cross-jumps the whole case 1/6 call into the case 2/5/12/13 copy; the EXE shares only the stack cleanup
void FUN_5035e0(Car_m3co *c, int kind)
{
    if (c->cooldown > 0 || c->kind != 8)
        return;
    int lane = c->f5c;
    short course = (short)c->course;
    float dist = (float)c->dist;
    unsigned short len = FUN_43d470_s(lane);
    float pct = (dist / (float)len) * g_6282cc;
    int ev = g_780258;
    int lap = g_78024c;
    int first = lane == 0;
    switch (kind)
    {
    case 1:
    case 6:
        FUN_49a650_s(ev, lap, course, first, pct);
        break;
    case 2:
    case 5:
    case 12:
    case 13:
        FUN_49a650_s(ev, lap, course, first, pct);
        break;
    }
    FUN_49a650_s(ev, lap, course, first, pct);
}

void FUN_503570(Car_m3co *c, Ctx_m3co *x, Hit_m3co *hits, int kind)
{
    unsigned int fl = 0;
    unsigned int k = 0;
    int n = x->list.count;
    if (c->cooldown > 0)
        return;
    c->cooldown = 0x3c;
    for (; n > 0; n--, hits++)
        fl |= hits->flags;
    for (unsigned int j = 0; j < 8; j++)
    {
        if (g_5e0f00[j] & fl)
        {
            k = j;
            break;
        }
    }
    int snd = g_5e0ee0[k][kind];
    if (snd)
        FUN_424940(snd);
}

// NONMATCHING: 0.95: the sound id for FUN_424940 goes through ecx in ours, eax in the EXE
int FUN_5038d0(Car_m3co *c, Ctx_m3co *x, float force, Hit_m3co *hits)
{
    if (c->f2c8 > 0.0f || c->f2f8 > 0.0f || c->fdf8)
        return 0;
    FUN_4a47f0_s(c, 2);
    unsigned int lo, hi;
    if (FUN_5036c0(c, c->dist))
    {
        lo = 0xb4 - (int)(c->fdb4 * (-1.7e+02f));
        hi = 0x15e - (int)(c->fdb4 * (-1.3e+02f));
    }
    else
    {
        unsigned int a = (unsigned int)(c->fe64 * 216.72f);
        lo = a - (int)(c->fdb4 * (-2e+01f)) - 0x46;
        hi = a - (int)(c->fdb4 * (-33.0f)) - 0x14;
    }
    if (c->kmh <= lo)
        return 0;
    int kind;
    if (c->kmh > hi)
        kind = 1;
    else if (force >= 0.17453294f)
        kind = 5;
    else
        kind = 2;
    FUN_4a6ea0(c, kind, (x->hits & 0xa0000000) != 0, 1);
    FUN_5035e0(c, kind);
    FUN_424940(g_5e0df0[kind]);
    FUN_503570(c, x, hits, kind);
    return 1;
}

// NONMATCHING: collision cluster helper, register convention or float order not reproduced yet
void FUN_503bf0(Ctx_m3co *x, Car_m3co *c, float s)
{
    FUN_4a47f0_s(c, 0);
    int a = FUN_5036c0(c, c->dist);
    int b = FUN_503720(c, c->dist);
    x->flags |= 8;
    x->flags = (x->flags & ~0x10) | ((a || b) ? 0x10 : 0);
    unsigned char lo, hi;
    if (a && b)
    {
        lo = (unsigned char)(c->kmh >> 7);
        hi = (unsigned char)(c->kmh >> 3);
    }
    else if (!a && !b)
    {
        lo = (unsigned char)(c->kmh >> 8);
        hi = (unsigned char)(c->kmh >> 7);
    }
    else
    {
        lo = (unsigned char)(c->kmh >> 7);
        hi = (unsigned char)(c->kmh >> 6);
    }
    int top = hi;
    if (!(c->ground & 0x10f0020))
        top = lo;
    int dmg = top - (int)((float)(top - lo) * c->fdb4);
    if (c->fdf8)
        dmg /= 3;
    if (c->damage < dmg)
        c->damage = dmg;
    int ang = (int)(s * ((c->side & 1) ? 2608.0f : (-2608.0f)));
    FUN_40a020();
    FUN_40a410(FUN_4493a0((short)ang) * 9.58738e-05f);
    FUN_40a220(x->m10);
    FUN_40a100(x->m10);
    Vec3_m3co v = x->vel;
    float len = FUN_40f0e0(&v);
    Vec3_m3co t, cr;
    FUN_40f280(&t, &v, &x->tri[0]);
    FUN_40f080(&t, &t, len);
    FUN_40eff0(&cr, &v, &t);
    if (c->side < 2 ? 0.0f > cr.y : cr.y > 0.0f)
        x->vel = t;
}

// NONMATCHING: 0.87: register roles differ (the EXE keeps the context in esi and reloads the car from the stack)
void FUN_5041b0(Car_m3co *car, Ctx_m3co *x, Hit_m3co *hits)
{
    unsigned int fl = 0;
    unsigned int first = 0;
    int saved = 0;
    float best = 0.0f;
    Vec3_m3co keep[3];
    Vec3_m3co *tri = x->tri;
    int n = x->list.count;
    Hit_m3co *h = hits;
    for (; n > 0; n--, h++)
    {
        if (!(h->flags & 0x10f4060))
            continue;
        int a = h->tri;
        int b = h->poly;
        Vec3_m3co pa, pb, pc, pd;
        FUN_43d1d0(a, b, &pa, &pb, &pc, &pd);
        char kind = g_780170[b][a] & 0xf;
        if (pd.x == pc.x && pd.z == pc.z && (g_5e0de0[kind] & 0xf) == 2)
        {
            int sel = g_5e0de0[kind] >> 4;
            if (sel == 4)
            {
                pb = pa;
                pa = pd;
            }
            else if (sel == 8)
            {
                pb = pd;
                pa = pc;
            }
            else if (sel == 12)
            {
                pa = pb;
                pb = pc;
            }
            FUN_487790(pb.x, pb.z, pa.x, pa.z, &pa.z, &pa.x);
            pa.y = 0.0f;
            pa.z = 0.0f - pa.z;
            pd.x = pa.x * 0.01f + pb.x;
            pd.y = pb.y;
            pd.z = pa.z * 0.01f + pb.z;
        }
        else if ((kind & 8) && (kind & 2) && pd.x == pc.x && pd.z == pc.z)
        {
            if (kind & 1)
            {
                FUN_487790(pa.x, pa.z, pb.x, pb.z, &pa.z, &pb.z);
                pa.y = 0.0f;
                pa.z = 0.0f - pa.z;
                pd.x = pa.x * 0.01f + pc.x;
                pd.y = pc.y;
                pd.z = pa.z * 0.01f + pc.z;
                pb = pc;
            }
            else
            {
                FUN_487790(pb.x, pb.z, pa.x, pa.z, &pa.z, &pa.x);
                pa.y = 0.0f;
                pa.z = 0.0f - pa.z;
                pd.x = pa.x * 0.01f + pb.x;
                pd.y = pb.y;
                pd.z = pa.z * 0.01f + pb.z;
            }
        }
        else
            FUN_502e20(x->pos.x, x->pos.z, &pb, &pa, &pd, &pc);
        tri[2] = pb;
        tri[0] = pa;
        tri[1] = pd;
        FUN_40a170(x->m10);
        if ((car->flags & 0x80000000) == 0x80000000)
            FUN_40a410(car->f2e8);
        unsigned int hf;
        float depth;
        FUN_502f80(tri, &x->list, x, &hf, &depth);
        if (depth > best)
            best = depth;
        fl |= hf;
        if (hf)
            x->flags |= 0x20;
        if (!saved)
        {
            keep[0].x = tri[0].x;
            keep[0].y = tri[0].y;
            keep[0].z = tri[0].z;
            keep[1].x = tri[1].x;
            keep[1].y = tri[1].y;
            keep[1].z = tri[1].z;
            keep[2].x = tri[2].x;
            keep[2].y = tri[2].y;
            keep[2].z = tri[2].z;
            first = hf;
            saved = 1;
        }
    }
    x->hits = fl;
    tri[0].x = keep[0].x;
    tri[0].y = keep[0].y;
    tri[0].z = keep[0].z;
    tri[1].x = keep[1].x;
    tri[1].y = keep[1].y;
    tri[1].z = keep[1].z;
    tri[2].x = keep[2].x;
    tri[2].y = keep[2].y;
    tri[2].z = keep[2].z;
    Vec3_m3co nrm;
    if (!FUN_5030f0(&x->list, x, tri, first, &nrm))
        return;
    if (nrm.x > 0.0f)
    {
        if (nrm.z > 0.0f)
            car->side = 2;
        else
            car->side = 3;
    }
    else if (nrm.z > 0.0f)
        car->side = 1;
    else
        car->side = 0;
    nrm.x = tri[0].z;
    nrm.y = tri[0].y;
    nrm.z = 0.0f - tri[0].x;
    FUN_40eff0(tri, &nrm, &x->up);
    if (car->kmh > 0 && (car->flags & 1) && !(car->flags & 2) && (car->ground & 0x10f0020))
    {
        float ang = FUN_5034c0(&x->vel, tri);
        float lim;
        short d = car->wd4e - car->wd4c;
        if (car->kmh < 50 || (x->flags & 8) || car->damage > 0)
            lim = 0.43633232f;
        else
        {
            lim = 0.08726647f;
            if (abs(d) > 0x400 && 0.0f > (float)d * car->f26c)
                lim = 0.17453294f;
        }
        float lim2;
        if (!FUN_44c940_s(car->course))
            lim2 = 0.7853982f;
        else
        {
            lim2 = 0.43633232f;
            if (!(0.34906587f >= FUN_4493a0(abs((short)(car->wd4e - car->wd4c))) * 9.58738e-05f))
                lim2 = 0.31415927f;
        }
        if (ang >= lim)
        {
            FUN_503a20(car, tri, x);
            if (ang >= lim2)
                FUN_5038d0(car, x, ang, hits);
            return;
        }
        if (ang >= lim2 && FUN_5038d0(car, x, ang, hits))
        {
            FUN_503a20(car, tri, x);
            return;
        }
    }
    FUN_503bf0(x, car, best);
}

// NONMATCHING: collision cluster, not reproduced yet
void FUN_504e70(Car_m3co *car)
{
    Vec3_m3co rot;
    Hit_m3co hits[4];
    Vec3_m3co world[4];
    if (!car->f5c && !(1.5f > car->f268) && !(car->f264 > (-1.5f)))
        return;
    memset(&g_850ba0, 0, 0x900);
    List_m3co *l = &g_850ba0.list;
    l->count = 4;
    l->pts[1] = car->front;
    l->pts[0] = car->front;
    l->pts[1].x = 0.0f - l->pts[1].x;
    l->pts[3] = car->rear;
    l->pts[2] = car->rear;
    l->pts[2].x = 0.0f - l->pts[2].x;
    l->pts[3].y = 0.0f;
    l->pts[2].y = 0.0f;
    if (car->fd24 > 1.1920929e-07f)
    {
        l->pts[0].z += car->fd24;
        l->pts[1].z += car->fd24;
        l->pts[2].z += car->fd24;
        l->pts[3].z += car->fd24;
    }
    FUN_409f30();
    FUN_40a2d0(&car->pos);
    FUN_40a410(FUN_4493a0(car->yaw) * 9.58738e-05f);
    if (car->f2c8 > g_619a34)
        FUN_40a410(car->f2e8);
    unsigned int fl = 0;
    int i;
    for (i = 0; i < 4; i++)
    {
        FUN_40a7d0(&world[i], &l->pts[i]);
        int r;
        if (g_80fb14 && (car->flags & 0x20) && car->f5c == 1 && car->dist >= 0x29 && car->dist <= 0x38)
            r = FUN_43f110(1, 0, &world[i], &hits[i].tri, 0, (int *)&hits[i].flags);
        else
            r = FUN_43eb60_s(0, &world[i], &hits[i].tri, 0, (int *)&hits[i].flags);
        hits[i].poly = r;
        if (hits[i].flags == 1)
            break;
        fl |= hits[i].flags;
    }
    car->ground = fl;
    FUN_40a0d0(g_850ba0.m10);
    FUN_40a010();
    if (i < 4 || !(fl & 0x10f4060))
        return;
    float inv = g_62806c / g_7162c4;
    g_850ba0.vel.x = car->vel.x * inv;
    g_850ba0.vel.y = car->vel.y * inv;
    g_850ba0.vel.z = car->vel.z * inv;
    FUN_5041b0(car, &g_850ba0, hits);
    car->flags |= 0x20000;
    car->pos = g_850ba0.pos;
    FUN_449640(&rot, g_850ba0.m10);
    car->heading = car->yaw = FUN_4493b0((rot.y - car->f2e8) * 10430.378f);
}
KEEP_FUNCTION(FUN_504e70)
