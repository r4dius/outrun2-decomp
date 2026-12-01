// Car versus car collision pass (FUN_4f9450, FUN_4f9ea0) and its responses.
#include "matching.h"
#include <stdlib.h>

struct Vec3_m3ht
{
    float x, y, z;
};

struct Key_m3ht
{
    int k0;
    int k1;
    short seg;
    short pad;
    int k3;
};

struct Hull_m3ht
{
    Vec3_m3ht c0;
    float r0;
    float f10;
    float f14;
    float f18;
    Vec3_m3ht c1;
    Vec3_m3ht c2;
    char pad34[0x1ec - 0x34];
};

struct Contact_m3ht
{
    char data[0xd4];
};

struct Car_m3ht
{
    int id;
    unsigned int f4;
    unsigned int f8;
    char padc[0x10 - 0xc];
    unsigned char place;
    signed char model;
    char pad12[0x14 - 0x12];
    Vec3_m3ht pos;
    Vec3_m3ht vel;
    char pad2c[0x4e - 0x2c];
    short steer;
    char pad50[0x5c - 0x50];
    Key_m3ht key;
    char pad6c[0x1c4 - 0x6c];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    unsigned int kmh;
    char pad1f8[0x26c - 0x1f8];
    float f26c;
    char pad270[0x282 - 0x270];
    unsigned char crash;
    char pad283[0x2c8 - 0x283];
    float f2c8;
    char pad2cc[0x2f0 - 0x2cc];
    unsigned int f2f0;
    char pad2f4[0x2f8 - 0x2f4];
    float f2f8;
    char pad2fc[0x300 - 0x2fc];
    float f300;
    char pad304[0x320 - 0x304];
    int f320;
    int weight;
    char pad328;
    signed char b329;
    char pad32a[0x335 - 0x32a];
    unsigned char nhull;
    char pad336[2];
    Hull_m3ht hulls[4];
    int fae8;
    char padaec[0xb4c - 0xaec];
    short wb4c;
    short wb4e;
    char padb50[0xb58 - 0xb50];
    int fb58;
    int fb5c;
    char padb60[0xb64 - 0xb60];
    short wb64;
    char padb66[0xc5c - 0xb66];
    unsigned int fc5c;
    int fc60;
    char padc64[0xd14 - 0xc64];
    int fd14;
    char padd18[0xd24 - 0xd18];
    float fd24;
    char padd28[0xda0 - 0xd28];
    int fda0;
    signed char bda4;
    char padda5[0xda8 - 0xda5];
    int fda8;
    int fdac;
    char paddb0[0xdb4 - 0xdb0];
    float fdb4;
    char paddb8[0xdd4 - 0xdb8];
    int fdd4;
    char paddd8[0x1030 - 0xdd8];
    short w1030;
};

struct Slot_m3ht
{
    Car_m3ht *car;
    char pad4[0x3c - 4];
};

struct Spec_m3ht
{
    char pad0[0x18];
    float radius;
};

struct Cfg_m3ht
{
    int FUN_55a930();
};

extern Slot_m3ht g_799d18[];
extern Slot_m3ht g_799b38[];
extern unsigned char g_79fb48[];
extern Cfg_m3ht g_7f9460;
extern int g_78026c;
extern int g_780258;
extern int g_78024c;
extern float g_6ac8f0[];
extern float g_6ac8e0[];
extern unsigned int g_6ac898;
extern unsigned int g_6ac89c;
extern unsigned int g_6ac8a0;
extern unsigned int g_6ac8a4;
extern const float g_6281f0;
extern const float g_62806c;
extern const float g_5b43a4;

float FUN_449380(float v);
float FUN_449390(float v);
void FUN_409ef0();
void FUN_40a010();
Spec_m3ht *FUN_4866c0(int model);
float FUN_40f140(const Vec3_m3ht *a, const Vec3_m3ht *b);
float FUN_40f0e0(const Vec3_m3ht *v);
void FUN_40efa0(Vec3_m3ht *out, const Vec3_m3ht *a, const Vec3_m3ht *b);
void FUN_40f1f0(Vec3_m3ht *out, const Vec3_m3ht *a, const Vec3_m3ht *b);
void FUN_40f050(Vec3_m3ht *out, const Vec3_m3ht *v, float s);
void FUN_40ef10(Vec3_m3ht *a, const Vec3_m3ht *b);
void FUN_40ef70(Vec3_m3ht *a, const Vec3_m3ht *b);
int FUN_46f990(Key_m3ht *a, Key_m3ht *b);
void FUN_4f6b90(Contact_m3ht *out, Hull_m3ht *h);
int FUN_4f9000(Contact_m3ht *c, int ha, int hb);
void FUN_4f69f0(Car_m3ht *c);
void FUN_4f65d0(Car_m3ht *a, Car_m3ht *b, int);
int FUN_45c440();
int FUN_46c3c0();
int FUN_4f6ac0(Car_m3ht *c, Vec3_m3ht *out, Vec3_m3ht *n);
void FUN_43eb60(int, Vec3_m3ht *, int, int, int *);
void FUN_4a2650(Car_m3ht *c);
void FUN_4f6fe0(Car_m3ht *a, Car_m3ht *b);
void FUN_4f76e0(Car_m3ht *a, Car_m3ht *b);
void FUN_4f7bf0(Car_m3ht *a, Car_m3ht *b);

static inline bool Alive_m3ht(Car_m3ht *c)
{
    if (c->f8 & 1)
        return false;
    if (c->f4 & 0x40)
        return false;
    if ((-1.3e+02f) > c->f300)
        return false;
    if (c->b329 > 10 || c->wb64 > 0)
        return false;
    if ((c->f4 & 1) && (c->f4 & 2) && (c->f4 & 0x800000))
        return false;
    return c->fd14 != 4 && c->fd14 != 3;
}

void FUN_4f8210(Car_m3ht *a, Car_m3ht *b)
{
    Vec3_m3ht dv, dp, j;
    dv.x = a->vel.x - b->vel.x;
    dv.y = a->vel.y - b->vel.y;
    dv.z = a->vel.z - b->vel.z;
    FUN_40efa0(&dp, &b->pos, &a->pos);
    FUN_40f1f0(&j, &dv, &dp);
    float l = FUN_40f0e0(&j);
    float k;
    if (l > (float)(g_78024c == 1 || g_78024c == 3 ? g_6ac8a4 : g_6ac89c) * g_5b43a4)
        k = 0.2f;
    else
    {
        if (l > (float)(g_78024c == 1 || g_78024c == 3 ? g_6ac8a0 : g_6ac898) * g_5b43a4)
            k = 0.5f;
        else
            k = 0.7f;
    }
    if ((b->f4 & 0x400000) && a->fda0 == b->id)
        return;
    int ia = (a->f4 & 1) ? 0 : (a->weight >= 0 && a->weight <= 2 ? 2 : 1);
    float ma = g_6ac8e0[ia];
    int ib = (b->f4 & 1) ? 0 : (b->weight >= 0 && b->weight <= 2 ? 2 : 1);
    float mb = g_6ac8e0[ib];
    a->vel.x -= j.x * ma * k;
    a->vel.y -= j.y * ma * k;
    a->vel.z -= j.z * ma * k;
    b->vel.x += j.x * mb * k;
    b->vel.y += j.y * mb * k;
    b->vel.z += j.z * mb * k;
    a->f4 |= 0x4000000;
    b->f4 |= 0x4000000;
    a->speed = FUN_449380(a->vel.z * a->vel.z + a->vel.y * a->vel.y + a->vel.x * a->vel.x);
    b->speed = FUN_449380(b->vel.z * b->vel.z + b->vel.y * b->vel.y + b->vel.x * b->vel.x);
}


extern int g_80fb14;
extern float g_6ac8a8[];
extern int g_6ac8c0[];
extern int g_6ac8c8[];
extern int g_6ac8d0[];
extern int g_6ac8d8[];
extern float g_802e10[];

void FUN_46c780(Car_m3ht *c, int kind, float s);
void FUN_40ef00(Vec3_m3ht *v);
void FUN_4f6820(Car_m3ht *c);
void FUN_4f67a0(int kind);
void FUN_4f6640(char *a, char *b, char *c);
int FUN_4f65a0(int kind);
int FUN_4f65b0();
float FUN_4f68f0(Car_m3ht *a, Car_m3ht *b);
void FUN_4f6960(Car_m3ht *a, Car_m3ht *b, float *out, float *dir);
void FUN_4a6ea0(Car_m3ht *c, int kind, int side, int);
int FUN_475f70(Car_m3ht *a, Car_m3ht *b);
void FUN_476260(Car_m3ht *a, Car_m3ht *b);
int FUN_46c3d0();
unsigned short FUN_43d470(int track);
void FUN_49a650(int, int, int, int, float);

static inline int *Ctype_m3ht(Car_m3ht *c, int h, int k)
{
    return (int *)((char *)c + 0x378 + h * 0x1ec + k * 0x34);
}

static inline float Limit_m3ht(int hi)
{
    unsigned int v;
    if (g_78024c == 1 || g_78024c == 3)
        v = hi ? g_6ac8a4 : g_6ac8a0;
    else
        v = hi ? g_6ac89c : g_6ac898;
    return (float)v * g_5b43a4;
}

static inline float Mass_m3ht(Car_m3ht *c)
{
    int i = (c->f4 & 1) ? 0 : (c->weight >= 0 && c->weight <= 2 ? 2 : 1);
    return g_6ac8e0[i];
}

// NONMATCHING: written with its callers (car in eax, other on the stack), loose draft
void FUN_4f76e0(Car_m3ht *a, Car_m3ht *b)
{
    if ((a->f2f0 & 2) && (a->f2f0 & 0x7c) == 0x18)
        a->fc60 = b->id;
    int recent = a->wb4c > 0 && a->fae8 != 0x19a;
    if (a->fb5c != 0x12 && !(a->f2c8 > 0.0001f) && !(a->f2f8 > 0.0001f) && !(b->f4 & 0x80000))
    {
        a->f4 |= 0x400000;
        for (int h = 0; h < a->nhull; h++)
            for (int k = 0; k < 4; k++)
                for (int j = 0; j < b->nhull; j++)
                {
                    int t = Ctype_m3ht(a, h, k)[j * 0x35];
                    if (!t || t == 2 || ((k == 1 || k == 2) && t == 1))
                        return;
                }
        for (int h = 0; h < b->nhull; h++)
            for (int k = 0; k < 4; k++)
                for (int j = 0; j < a->nhull; j++)
                {
                    int t = Ctype_m3ht(b, h, k)[j * 0x35];
                    if (!t || t == 2 || ((k == 1 || k == 2) && t == 1))
                        return;
                }
    }
    a->f4 &= ~0x400000;
    if (a->f4 & 2)
    {
        FUN_4f67a0(0);
        return;
    }
    char c0, c1, c2;
    FUN_4f6640(&c0, &c1, &c2);
    int side = c2 != (char)0xff;
    float l;
    if (b->key.k0 == 1 || (!b->key.k0 && b->key.seg + 0x28 > (int)FUN_43d470(0)))
        l = (float)((g_78024c == 1 || g_78024c == 3 ? g_6ac8a0 : g_6ac898) - 1) * g_5b43a4;
    else
    {
        Vec3_m3ht dv, dp, j;
        dv.x = a->vel.x - b->vel.x;
        dv.y = a->vel.y - b->vel.y;
        dv.z = a->vel.z - b->vel.z;
        FUN_40efa0(&dp, &b->pos, &a->pos);
        FUN_40f1f0(&j, &dv, &dp);
        l = FUN_40f0e0(&j);
    }
    int heavy = a->weight >= 0 && a->weight <= 2;
    if (!(a->f4 & 1))
    {
        FUN_4f67a0(0);
        return;
    }
    int kind, level;
    unsigned char lvl;
    if (l > Limit_m3ht(1))
    {
        kind = g_6ac8d0[heavy];
        lvl = 0x40;
        level = 3;
    }
    else if (l > Limit_m3ht(0))
    {
        if (!(b->f4 & 1) && !(g_802e10[(a->id - 8) * 24] >= 8e+01f))
        {
            kind = g_6ac8d0[heavy];
            lvl = 0x40;
            level = 3;
        }
        else
        {
            kind = g_6ac8c8[heavy];
            lvl = 0x20;
            level = 1;
        }
    }
    else if (a->fb5c == 0x12)
    {
        side = c2 == (char)0xff ? c0 != (char)0xff : c0 == (char)0xff;
        kind = g_6ac8d8[heavy];
        lvl = 0x20;
        level = 1;
    }
    else if ((b->f4 & 1) && (b->f4 & 0x80000))
    {
        unsigned int m = (b->f2f0 >> 2) & 0x1f;
        kind = (m == 3 || m == 6) ? g_6ac8c0[heavy] : g_6ac8c8[heavy];
        lvl = 0x20;
        level = 1;
    }
    else if (recent)
    {
        kind = g_6ac8c0[heavy];
        lvl = 0x20;
        level = 1;
    }
    else
    {
        FUN_4f67a0(0);
        return;
    }
    a->f4 |= 0x80000;
    if (kind != 0xe)
    {
        if ((a->f2c8 > 0.0001f || a->f2f8 > 0.0001f) && !(FUN_4f65a0(kind) > FUN_4f65a0((a->f2f0 >> 2) & 0xffffff1f)))
        {
        }
        else
        {
            FUN_4a6ea0(a, kind, side, 0);
            if (a->crash < lvl)
                a->crash = lvl;
        }
    }
    FUN_4f67a0(level);
}

// NONMATCHING: written with its callers (car in eax, other in edi), loose draft
void FUN_4f7bf0(Car_m3ht *a, Car_m3ht *b)
{
    Vec3_m3ht dv, dp, j, va, vb, n;
    dv.x = a->vel.x - b->vel.x;
    dv.y = a->vel.y - b->vel.y;
    dv.z = a->vel.z - b->vel.z;
    FUN_40efa0(&dp, &b->pos, &a->pos);
    FUN_40f1f0(&j, &dv, &dp);
    float l = FUN_40f0e0(&j);
    int lan = g_78024c == 1 || g_78024c == 3;
    float k;
    if (l > Limit_m3ht(1))
        k = lan ? g_6ac8a8[5] : g_6ac8a8[2];
    else if (l > Limit_m3ht(0))
        k = lan ? g_6ac8a8[4] : g_6ac8a8[1];
    else
        k = lan ? g_6ac8a8[3] : g_6ac8a8[0];
    if ((b->f4 & 0x20) && (a->f4 & 1) && g_80fb14 && g_6281f0 > b->f2c8)
    {
        if (l > 0.45f)
            FUN_46c780(b, 3, 1.0f);
        else if (l > 0.3f)
            FUN_46c780(b, 4, 1.0f);
        else
            FUN_46c780(b, 5, 1.0f);
    }
    float ma = Mass_m3ht(a);
    float mb = Mass_m3ht(b);
    va = a->vel;
    vb = b->vel;
    if (!(a->f4 & 0x400000))
    {
        if (!(Limit_m3ht(0) > l))
        {
            FUN_40efa0(&n, &a->pos, &b->pos);
            FUN_40ef00(&n);
            float s = Limit_m3ht(0) > a->speed ? a->speed : Limit_m3ht(0);
            FUN_40f050(&n, &n, s);
            a->vel.x += n.x;
            a->vel.y += (vb.y - n.y) * mb * ma;
            a->vel.z += n.z;
        }
        else
        {
            a->vel.x += (vb.x - va.x) * ma * k;
            a->vel.y += (vb.y - va.y) * ma * k;
            a->vel.z += (vb.z - va.z) * ma * k;
        }
        a->f4 |= 0x4000000;
    }
    a->speed = FUN_449380(a->vel.z * a->vel.z + a->vel.y * a->vel.y + a->vel.x * a->vel.x);
    FUN_4f6820(a);
    if (!(b->f4 & 0x400000))
    {
        if (!(Limit_m3ht(0) > l))
        {
            FUN_40efa0(&n, &b->pos, &a->pos);
            FUN_40ef00(&n);
            float s = Limit_m3ht(0) > b->speed ? b->speed : Limit_m3ht(0);
            FUN_40f050(&n, &n, s);
            b->vel.x += n.x;
            b->vel.y += (va.y - n.y) * ma * mb;
            b->vel.z += n.z;
        }
        else
        {
            b->vel.x += (va.x - vb.x) * mb * k;
            b->vel.y += (va.y - vb.y) * mb * k;
            b->vel.z += (va.z - vb.z) * mb * k;
        }
        b->f4 |= 0x4000000;
    }
    b->speed = FUN_449380(b->vel.z * b->vel.z + b->vel.y * b->vel.y + b->vel.x * b->vel.x);
    FUN_4f6820(b);
}

// NONMATCHING: written with its callers (car in eax, other on the stack), loose draft
void FUN_4f6fe0(Car_m3ht *a, Car_m3ht *b)
{
    int forced = 0;
    if (a->w1030 > 0)
    {
        forced = 1;
        if (FUN_45c440() != 0x14 && !(g_7f9460.FUN_55a930() && FUN_46c3c0()))
            return;
    }
    int again = a->fda0 == b->id && a->bda4 > 0;
    if (b->fb58 != 0x12 && !(b->f2c8 > 0.0001f) && !(b->f2f8 > 0.0001f))
    {
        a->f4 |= 0x400000;
        a->fda0 = b->id;
        a->bda4 = 0x78;
        if (again)
            return;
        if (!((g_780258 == 2 && FUN_45c440() == 0x14) || (g_7f9460.FUN_55a930() && FUN_46c3c0()) || forced))
        {
            if (*(int *)((char *)a + 0x514) || *(int *)((char *)a + 0x520))
                return;
            for (int k = 0; k < 4; k++)
                for (int j = 0; j < b->nhull; j++)
                {
                    int t = Ctype_m3ht(a, 0, k)[j * 0x35];
                    if (!t || t == 2 || ((k == 1 || k == 2) && t == 1))
                        return;
                }
            for (int h = 0; h < b->nhull; h++)
                for (int k = 0; k < 4; k++)
                {
                    int *t = Ctype_m3ht(b, h, k);
                    if ((!t[0] || t[0] == 2) && !(0.05f > *(float *)(t + 1)))
                        return;
                    if ((k == 1 || k == 2) && t[0] == 1)
                        return;
                }
        }
        if (b->f320 == 1)
        {
            for (int k = 0; k < 4; k++)
            {
                int t = *Ctype_m3ht(b, 0, k);
                if (*((int *)((char *)a - (char *)b) + 0) == 1 || t == 3 || !t || t == 2)
                    return;
            }
        }
    }
    a->f4 &= ~0x400000;
    a->fda0 = 0x19a;
    a->bda4 = 0;
    if (a->f2c8 > 0.0001f || a->f2f8 > 0.0001f)
        return;
    for (int h = 0; h < a->nhull; h++)
        for (int k = 0; k < 4; k++)
            for (int j = 0; j < a->nhull; j++)
                if (Ctype_m3ht(a, h, k)[j * 0x35] == 3)
                    return;
    if (!(b->f4 & 1) || !(b->f4 & 2))
    {
        if (a->fdb4 > 0.5f && !(g_780258 == 2 && FUN_45c440() == 0x14) && !(g_7f9460.FUN_55a930() && FUN_46c3c0()))
        {
        }
        else
        {
            FUN_4f65d0(b, a, 0);
            return;
        }
    }
    if ((g_780258 == 2 && FUN_45c440() == 0x14) || (g_7f9460.FUN_55a930() && FUN_46c3c0()))
    {
        if ((g_7f9460.FUN_55a930() && FUN_46c3c0()) || b->weight < 0 || b->weight > 2)
        {
            b->fc5c |= 1;
            if (g_7f9460.FUN_55a930() && FUN_46c3d0())
            {
                b->wb64 = 0x5a;
                b->speed = a->speed * 1.25f;
            }
            else
            {
                b->wb64 = 0x3c;
                b->speed = a->speed * 2.0f;
            }
            FUN_476260(a, b);
            return;
        }
    }
    if ((a->f4 & 1) && forced)
        return;
    if (b->f2c8 > 0.0001f || b->f2f8 > 0.0001f || b->f2c8 > 0.0f)
    {
        b->fc5c |= 1;
        b->wb64 = 0x3c;
        b->speed = a->speed * 2.0f;
        FUN_476260(a, b);
        return;
    }
    char c0, c1, c2;
    FUN_4f6640(&c0, &c1, &c2);
    int side = c2 != (char)0xff;
    float l, dir;
    FUN_4f6960(a, b, &l, &dir);
    if (0.0f > l)
        l = 0.0f;
    else
        l = FUN_4f68f0(b, a);
    if ((b->f4 & 0x80000) && !((float)(unsigned int)FUN_4f65b0() * g_5b43a4 > l))
        l = (float)(unsigned int)(FUN_4f65b0() + 1) * g_5b43a4;
    char kind;
    if (l > 0.3691399f || (b->f320 != 3 && a->speed >= 0.3691399f))
        kind = 1;
    else
        kind = (b->fb58 == 0x12) + 2;
    unsigned char lvl = 0;
    switch (kind)
    {
    case 0:
        FUN_4a6ea0(a, 1, side, 1);
        lvl = 0x40;
        a->f4 |= 0x80000;
        break;
    case 3:
        side = b->f26c >= 0.0f ? 0 : 1;
    case 1:
        FUN_4a6ea0(a, 7, side, 0);
        a->f4 |= 0x80000;
        break;
    }
    if ((kind == 1 || kind == 2) && l >= 0.13842747f)
    {
        int r = FUN_475f70(a, b);
        if (g_780258 != 3 && g_780258 != 4)
            FUN_476260(a, b);
        a->fda8 = b->id;
        a->fdac = r;
    }
    unsigned char c = (unsigned char)(int)((g_62806c - a->fdb4) * (float)lvl);
    if (a->crash < c)
        a->crash = c;
    FUN_4f65d0(b, a, 3);
    float pos = (float)a->key.seg / (float)FUN_43d470(a->key.k0) * 1e+02f;
    int mode = (unsigned char)c1 - 1;
    if ((unsigned int)mode <= 0xc)
        FUN_49a650(g_780258, g_78024c, lvl, !a->key.k0, pos);
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
int FUN_4f8490(Car_m3ht *a, Car_m3ht *b, Vec3_m3ht *na, Vec3_m3ht *nb, float w)
{
    Vec3_m3ht pa, pb, t, ground;
    int side;
    int ha = FUN_4f6ac0(a, &pa, na);
    int hb = FUN_4f6ac0(b, &pb, nb);
    Vec3_m3ht *p = &pa;
    if (ha)
    {
        if (!hb || FUN_40f0e0(&pa) > FUN_40f0e0(&pb))
            side = 0;
        else
        {
            side = 1;
            FUN_40f050(&pb, &pb, -1.0f);
        }
    }
    else
    {
        if (!hb)
            return 0;
        side = 1;
        FUN_40f050(&pb, &pb, -1.0f);
    }
    if (side)
        p = &pb;
    FUN_40f050(&t, p, g_62806c - w);
    FUN_40ef10(&a->pos, &t);
    FUN_40f1f0(&t, &t, &a->vel);
    FUN_40ef70(&a->vel, &t);
    if (!(a->f4 & 2))
    {
        int hit;
        ground = a->pos;
        FUN_43eb60(0x100, &ground, 0, 0, &hit);
        if (hit != 1)
            a->pos = ground;
    }
    FUN_4a2650(a);
    FUN_40f050(&t, p, w);
    FUN_40ef70(&b->pos, &t);
    FUN_40f1f0(&t, &t, &b->vel);
    FUN_40ef10(&b->vel, &t);
    if (!(b->f4 & 2))
    {
        int hit;
        ground = b->pos;
        FUN_43eb60(0x100, &ground, 0, 0, &hit);
        if (hit != 1)
            b->pos = ground;
    }
    FUN_4a2650(b);
    return side != -1;
}

static __forceinline void Prepare_m3ht()
{
    Slot_m3ht *s = g_799d18;
    for (int i = 8; s < g_799d18 + 24; i++, s++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3ht *c = s->car;
        if (c->f8 & 1)
            continue;
        if (c->fd14 == 4 || c->fd14 == 3)
            continue;
        c->f4 &= 0xfba6ffff;
        c->fae8 = 0x19a;
        c->fdd4 = 0x19a;
        if (c->wb4c > 0)
            c->wb4c--;
        if (c->wb4e > 0)
            c->wb4e--;
        if (c->fc60 != 0x19a && ((g_79fb48[c->fc60] & 3) != 2 || !(0.0001f < g_799b38[c->fc60].car->f2c8)))
            c->fc60 = 0x19a;
        for (int h = 0; h < c->nhull; h++)
        {
            Hull_m3ht *hl = &c->hulls[h];
            if (c->fd24 > g_6281f0)
            {
                hl->c0.y += c->fd24;
                hl->f14 += c->fd24;
                float d = (hl->c0.y - hl->f14) * 0.5f;
                float e = FUN_449380(FUN_449390(hl->f18 * hl->f18 - d * d));
                hl->c1.x = hl->r0 - e;
                hl->c2.x = FUN_449380(FUN_449390(hl->f18 * hl->f18 - d * d)) + hl->f10;
            }
        }
    }
}

static __forceinline void Pairs_m3ht(int full)
{
    Slot_m3ht *s = g_799d18;
    for (int i = 8; s < g_799d18 + 24; i++, s++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3ht *a = s->car;
        if (!Alive_m3ht(a))
            continue;
        FUN_409ef0();
        int hit = 0;
        Car_m3ht *other = 0;
        float ra = FUN_449390(a->fd24) + FUN_4866c0(a->model)->radius;
        Slot_m3ht *t = s + 1;
        for (int j = i + 1; j < 0x20; j++, t++)
        {
            if ((g_79fb48[j] & 3) != 2)
                continue;
            Car_m3ht *b = t->car;
            if (!Alive_m3ht(b))
                continue;
            float rb = FUN_449390(b->fd24) + FUN_4866c0(b->model)->radius;
            if (FUN_40f140(&b->pos, &a->pos) >= ra + rb)
                continue;
            int d = FUN_46f990(&b->key, &a->key);
            if (d >= 0x3c || d <= -3)
                continue;
            float w;
            if (b->f4 & 0x20000)
                w = g_62806c;
            else
                w = b->speed / (a->speed + b->speed);
            float cap = g_6ac8f0[a->weight * 7 + b->weight];
            if (cap >= w)
                w = cap;
            for (int ha = 0; ha < a->nhull; ha++)
            {
                Contact_m3ht ca, cb;
                FUN_4f6b90(&ca, &a->hulls[ha]);
                for (int hb = 0; hb < b->nhull; hb++)
                {
                    int got = 0;
                    FUN_4f6b90(&cb, &b->hulls[hb]);
                    if (FUN_4f9000(&cb, hb, ha))
                        got = 1;
                    if (FUN_4f9000(&ca, hb, ha))
                        got = 1;
                    if (!got)
                        continue;
                    if ((b->f4 & 1) && a->wb4c > 0)
                        a->fae8 = b->id;
                    a->wb4c = 0x3c;
                    if ((a->f4 & 1) && b->wb4c > 0)
                        b->fae8 = a->id;
                    b->wb4c = 0x3c;
                    b->fdd4 = a->id;
                    a->fdd4 = b->id;
                    a->f4 |= 0x100000;
                    if (FUN_4f8490(a, b, (Vec3_m3ht *)&ca, (Vec3_m3ht *)&cb, w))
                    {
                        FUN_4f69f0(b);
                        b->f4 |= 0x10000;
                    }
                    hit = 1;
                    other = b;
                }
            }
        }
        if (hit == 1 && other)
        {
            Car_m3ht *b = other;
            float sa = b->f2c8;
            FUN_4f69f0(b);
            a->f4 |= 0x10000;
            b->fdd4 = a->id;
            a->fdd4 = b->id;
            if (g_78026c == 0x10)
            {
                float sb = a->f2c8;
                if (g_780258 == 4)
                {
                    if (a->place < b->place)
                    {
                        FUN_4f6fe0(a, b);
                        FUN_4f6fe0(b, a);
                    }
                    else
                    {
                        FUN_4f6fe0(b, a);
                        FUN_4f6fe0(a, b);
                    }
                }
                else
                {
                    if (a->id == 8)
                        FUN_4f6fe0(a, b);
                    else
                        FUN_4f76e0(a, b);
                    if (b->id == 8)
                        FUN_4f6fe0(b, a);
                    else
                        FUN_4f76e0(b, a);
                }
                if ((g_780258 != 2 || FUN_45c440() != 0x14) && !(full && g_7f9460.FUN_55a930() && FUN_46c3c0()) && !(g_6281f0 < sb))
                {
                    if ((a->f4 & 1) && (b->f4 & 1) && (b->f4 & 2))
                        FUN_4f8210(a, b);
                    else if (full && (a->w1030 > 0 || ((a->f4 & 1) && sa > 0.0f)))
                        FUN_4f65d0(b, a, 0);
                    else
                        FUN_4f7bf0(a, b);
                }
            }
        }
        FUN_40a010();
    }
}

static __forceinline void Commit_m3ht()
{
    Slot_m3ht *s = g_799d18;
    for (int i = 8; s < g_799d18 + 24; i++, s++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3ht *c = s->car;
        if (c->fd14 == 4 || c->fd14 == 3)
            continue;
        for (int h = 0; h < c->nhull; h++)
        {
            Hull_m3ht *hl = &c->hulls[h];
            Hull_m3ht *src = (Hull_m3ht *)((char *)hl + 0x3d8);
            hl->c0 = src->c0;
            hl->r0 = src->r0;
            hl->f10 = src->f10;
            hl->f14 = src->f14;
            hl->f18 = src->f18;
            hl->c1 = src->c1;
            hl->c2 = src->c2;
        }
    }
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_4f9450()
{
    Car_m3ht *me = g_799d18[0].car;
    int a = abs(me->steer);
    me->fda8 = 0;
    if (me->kmh >= 100 && a > 0x400 && a < 0x4000)
        me->w1030 = 0x3c;
    else if (g_7f9460.FUN_55a930())
        me->w1030 = 0;
    else if (me->w1030 > 0)
        me->w1030--;
    Prepare_m3ht();
    Pairs_m3ht(1);
    Commit_m3ht();
}
KEEP_FUNCTION(FUN_4f9450)

// NONMATCHING: written from the EXE flow (LAN variant of FUN_4f9450), not compared in detail yet
void FUN_4f9ea0()
{
    Prepare_m3ht();
    Pairs_m3ht(0);
    Commit_m3ht();
}
KEEP_FUNCTION(FUN_4f9ea0)
