// Roadside object versus car collision (FUN_4a9410).
#include "matching.h"
#include <math.h>

struct Vec3_m3ch
{
    float x, y, z;
};

struct Mat_m3ch
{
    float m[16];
};

struct Size_m3ch
{
    Vec3_m3ch ext;
    float mass;
    float f10;
};

struct Car_m3ch
{
    int f0;
    unsigned int f4;
    unsigned int f8;
    char padc[0x14 - 0xc];
    Vec3_m3ch pos;
    Vec3_m3ch vel;
    char pad2c[0x70 - 0x2c];
    Mat_m3ch mat;
    char padb0[0x16c - 0xb0];
    Vec3_m3ch prev;
    char pad178[0x1c4 - 0x178];
    float speed;
    char pad1c8[0x338 - 0x1c8];
    float right;
    float f33c;
    float front;
    float left;
    float f348;
    float back;
    char pad350[0xd28 - 0x350];
    Vec3_m3ch centre;
};

struct Slot_m3ch
{
    Car_m3ch *car;
    char pad4[0x3c - 4];
};

struct Body_m3ch
{
    int hit;
    char pad4[0x40 - 4];
    Vec3_m3ch pos;
    char pad4c[0x5c - 0x4c];
    Vec3_m3ch spin;
    char pad68[0xf0 - 0x68];
    float inertia[16];
};

struct Obj_m3ch
{
    char pad0[0x5c];
    int size;
    char pad60[0x64 - 0x60];
    int model;
    char pad68[0x80 - 0x68];
    Body_m3ch body;
    char padpad[0x3f4 - 0x80 - sizeof(Body_m3ch)];
    int sound;
    char pad3f8[0x3fc - 0x3f8];
    int slot;
};

struct Cfg_m3ch
{
    int FUN_55a930();
};

extern Cfg_m3ch g_7f9460;
extern Size_m3ch g_6817c0[];
extern Slot_m3ch g_799d18[];
extern unsigned char g_79fb50[];
extern int g_78026c;
extern const float g_62806c;
extern const float g_62813c;
extern const float g_5b43a4;
extern const float g_6281f0;

void FUN_409ef0();
void FUN_40a010();
void FUN_40a020();
void FUN_40a0d0(Mat_m3ch *m);
void FUN_40a170(Mat_m3ch *m);
void FUN_40a220(Mat_m3ch *m);
void FUN_40a240();
void FUN_40a2d0(const Vec3_m3ch *v);
void FUN_40a7d0(Vec3_m3ch *out, const Vec3_m3ch *v);
void FUN_40a820(Vec3_m3ch *out, const Vec3_m3ch *v);
void FUN_40efa0(Vec3_m3ch *out, const Vec3_m3ch *a, const Vec3_m3ch *b);
float FUN_40f110(const Vec3_m3ch *v);
void FUN_40f050(Vec3_m3ch *out, const Vec3_m3ch *v, float s);
void FUN_40ef10(Vec3_m3ch *a, const Vec3_m3ch *b);
void FUN_40ef70(Vec3_m3ch *a, const Vec3_m3ch *b);
void FUN_40ef00(Vec3_m3ch *v);
float FUN_40eeb0(Vec3_m3ch *v);
float FUN_40efd0(const Vec3_m3ch *a, const Vec3_m3ch *b);
float FUN_40f0e0(const Vec3_m3ch *v);
float FUN_449390(float v);
void FUN_424940(int);
int FUN_517770(Body_m3ch *b, Vec3_m3ch *n, float *inertia, Vec3_m3ch *p);
int FUN_5178f0(Body_m3ch *b, Vec3_m3ch *n, float *inertia, Vec3_m3ch *p);
int FUN_517a40(Body_m3ch *b, Vec3_m3ch *p, float *inertia, int r, Vec3_m3ch *out);
int FUN_517d90(Body_m3ch *b, Vec3_m3ch *n, Vec3_m3ch *p, Vec3_m3ch *out);
void FUN_516f20(Body_m3ch *b, Vec3_m3ch *imp, Vec3_m3ch *at);
void FUN_516fa0(Body_m3ch *b, Vec3_m3ch *imp, Vec3_m3ch *at, Vec3_m3ch *dir);
void FUN_519bd0(Vec3_m3ch *out, Vec3_m3ch *v, Vec3_m3ch *axis, float s);

// NONMATCHING: written from the EXE flow, not compared in detail yet
int FUN_4a9410(Obj_m3ch *o)
{
    Body_m3ch *b = &o->body;
    int n = 0x18;
    switch (o->model)
    {
    case 0x570021:
    case 0x570023:
    case 0x570024:
    case 0x57002a:
    case 0x57002b:
    case 0x57002c:
    case 0x570031:
    case 0x570039:
    case 0x1ee0001:
        n = 1;
        break;
    }
    Vec3_m3ch ext = g_6817c0[o->size].ext;
    float range = 9.0f;
    float mass = g_6817c0[o->size].mass;
    if (g_7f9460.FUN_55a930() && o->model == 0x570023)
    {
        range = 1e+02f;
        FUN_40f050(&ext, &ext, 2.5f);
        mass *= 2.5f;
    }
    FUN_409ef0();
    int hit = 0;
    Slot_m3ch *slot = g_799d18;
    for (int i = 0; i < n; i++, slot++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        Car_m3ch *c = slot->car;
        Vec3_m3ch cp = c->centre;
        Vec3_m3ch d;
        FUN_40efa0(&d, &b->pos, &cp);
        if (FUN_40f110(&d) > range)
            continue;
        __declspec(align(16)) Mat_m3ch m;
        Vec3_m3ch lp;
        FUN_40a020();
        FUN_40a2d0(&cp);
        FUN_40a220(&c->mat);
        FUN_40a0d0(&m);
        FUN_40a240();
        FUN_40a7d0(&lp, &b->pos);
        float hx = (c->right - c->left) * 0.5f;
        float hz = (c->front - c->back) * 0.5f;
        float ez = ext.z + hz;
        if (0.0f - ez > lp.z || lp.z > ez)
            continue;
        float ex = ext.x + hx;
        if (lp.x > ex || 0.0f - ex > lp.x)
            continue;
        Vec3_m3ch p = lp;
        Vec3_m3ch nv;
        nv.x = 0.0f;
        nv.y = 0.0f;
        nv.z = 0.0f;
        if (fabs(lp.x) / ex * ez > fabs(lp.z))
        {
            if (lp.x > 0.0f)
            {
                p.x = ex;
                nv.x = g_62806c;
            }
            else
            {
                p.x = 0.0f - ex;
                nv.x = (-1.0f);
            }
        }
        else if (lp.z > 0.0f)
        {
            p.z = ez;
            nv.z = g_62806c;
        }
        else
        {
            p.z = 0.0f - ez;
            nv.z = (-1.0f);
        }
        b->hit = 1;
        if (g_78026c == 0x10 && (c->f4 & 1) && !(c->f4 & 2))
        {
            if (o->sound)
                FUN_424940(o->sound);
            c->f8 |= 0x2000;
        }
        FUN_40a170(&m);
        Vec3_m3ch t;
        FUN_40f050(&t, &nv, -0.01f);
        FUN_40ef10(&p, &t);
        FUN_40a820(&nv, &nv);
        FUN_40a7d0(&p, &p);
        FUN_40a7d0(&lp, &lp);
        Vec3_m3ch imp, at, dir;
        if (o->size != 0x11 && o->size != 0x3c)
        {
            if (FUN_517a40(b, &p, b->inertia, FUN_517770(b, &nv, b->inertia, &p), &at))
                FUN_516f20(b, &imp, &at);
        }
        else
        {
            int r = FUN_5178f0(b, &nv, b->inertia, &p);
            FUN_40efa0(&dir, &c->pos, &c->prev);
            FUN_40eeb0(&dir);
            FUN_40f050(&dir, &dir, lp.x);
            FUN_40ef10(&b->pos, &dir);
            FUN_517a40(b, &p, b->inertia, r, &at);
        }
        Vec3_m3ch v = b->pos;
        FUN_40ef70(&v, &cp);
        v.y *= mass;
        FUN_40ef00(&v);
        if (o->size == 0x11)
        {
            Vec3_m3ch w;
            w.x = 0.0f;
            w.y = 0.0f;
            w.z = 0.0f;
            FUN_40efa0(&dir, &c->pos, &c->prev);
            FUN_40ef00(&dir);
            float k = FUN_40efd0(&dir, &v);
            Vec3_m3ch u = dir;
            u.y += g_62813c;
            if (0.75f > k)
            {
                FUN_519bd0(&v, &v, &dir, 0.25f / (g_62806c - k));
                FUN_40ef10(&v, &dir);
                FUN_40ef00(&v);
            }
            Vec3_m3ch sv = c->vel;
            Vec3_m3ch sp;
            sp.x = b->spin.x * g_5b43a4;
            sp.y = b->spin.y * g_5b43a4;
            sp.z = b->spin.z * g_5b43a4;
            FUN_40ef70(&sv, &sp);
            float s;
            if (!(g_6281f0 > FUN_449390(sp.z) && g_6281f0 > FUN_449390(sp.y) && g_6281f0 > FUN_449390(sp.x)))
                s = FUN_40f0e0(&sv) * 7800.0005f;
            else
                s = FUN_40f0e0(&sv) * 1.3e+04f;
            FUN_40f050(&imp, &v, s);
            FUN_516fa0(b, &imp, &at, &w);
        }
        else
        {
            FUN_40f050(&imp, &v, c->speed * 1.3e+04f);
            FUN_516f20(b, &imp, &at);
        }
        hit = 1;
        o->slot = i + 8;
    }
    FUN_40a010();
    return hit;
}
KEEP_FUNCTION(FUN_4a9410)
