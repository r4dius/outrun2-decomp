#include "matching.h"

struct Vec3_m3gh
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_m3gh
{
    float m[16];
};

struct Car_m3gh;

struct Hit_m3gh
{
    Car_m3gh *other;
    int on;
    int type;
    float frac;
    Vec3_m3gh n;
    Vec3_m3gh pt;
    Vec3_m3gh w;
};

struct HitList_m3gh
{
    int count;
    Hit_m3gh hits[4];
};

struct Box_m3gh
{
    float x0;
    float f4;
    float z0;
    float x1;
    float f10;
    float z1;
    float half;
};

struct Part_m3gh
{
    Box_m3gh box;
    Vec3_m3gh a;
    Vec3_m3gh b;
    HitList_m3gh hl[2];
    int contact[4];
};

struct Car_m3gh
{
    int id;
    unsigned int flags;
    char pad8[9];
    char model;
    char pad12[2];
    Vec3_m3gh pos0;
    char pad20[0x2c - 0x20];
    short ang0x;
    short ang0y;
    short ang0z;
    char pad32[0x16c - 0x32];
    Vec3_m3gh pos1;
    char pad178[4];
    short ang1x;
    short ang1y;
    short ang1z;
    char pad182[0x2dc - 0x182];
    float track;
    char pad2e0[8];
    float yaw;
    char pad2ec[0x335 - 0x2ec];
    unsigned char nparts;
    char pad336[2];
    Part_m3gh parts[2];
    Part_m3gh saved[2];
    int ae8;
    char padaec[0xc2c - 0xaec];
    short yaw0;
    short yaw1;
    char padc30[0xc90 - 0xc30];
    Mat_m3gh mat0;
    Mat_m3gh mat1;
    char padd10[0xd24 - 0xd10];
    float speed;
    char padd28[0xdd4 - 0xd28];
    int dd4;
};

struct Slot_m3gh
{
    Car_m3gh *obj;
    char pad4[0x38];
};

struct Model_m3gh
{
    char pad0[0x18];
    float radius;
};

extern Slot_m3gh g_799b38[32];
extern unsigned char g_79fb48[32];

void FUN_409ef0();
void FUN_40a010();
void FUN_40a020();
void FUN_40a170(const Mat_m3gh *m);
void FUN_40a0d0(Mat_m3gh *dst);
void FUN_40a220(const Mat_m3gh *m);
void FUN_40a240();
void FUN_40a2d0(const Vec3_m3gh *v);
void FUN_40a310(const Vec3_m3gh *v);
void FUN_40a3e0(float angle);
void FUN_40a410(float angle);
void FUN_40a440(float angle);
void FUN_40a7d0(Vec3_m3gh *out, const Vec3_m3gh *v);
void FUN_40a820(Vec3_m3gh *out, const Vec3_m3gh *v);
float FUN_40f140(const Vec3_m3gh *, const Vec3_m3gh *);
float FUN_449380(float x);
float FUN_449390(float x);
float __fastcall FUN_4493a0(int v);
Model_m3gh *FUN_4866c0(int);

struct Cand_m3gh
{
    int type;
    int pad;
    float frac;
    Vec3_m3gh pt;
    float dist;
};

// NONMATCHING: fourth edge test keeps t in xmm1 (EXE xmm0); last candidate copy uses a different addressing
void FUN_4f86c0(const Vec3_m3gh *p0, Hit_m3gh *h, const Vec3_m3gh *p1, const Vec3_m3gh *n, int open, int clamp, const Box_m3gh *box)
{
    Cand_m3gh c[4];
    Vec3_m3gh pt;
    float d;
    float t;
    float v;
    int side;
    c[0].type = -1;
    c[1].type = -1;
    c[2].type = -1;
    c[3].type = -1;

    side = p0->x >= p1->x;
    v = box->x0;
    d = p1->x - p0->x;
    if (!(1e-08f > FUN_449390(d)))
    {
        t = (v - p0->x) / d;
        if (side ? ((open || t >= 0.0f) && 1.0f >= t) : (open ? t >= 0.0f : (t >= 0.0f && 1.0f >= t)))
        {
            if (!(n->x >= 0.0f))
            {
                pt.x = box->x0;
                pt.y = 0.0f;
                pt.z = (1.0f - t) * p0->z + p1->z * t;
                d = FUN_40f140(p0, &pt);
                v = pt.z;
                if (clamp)
                {
                    if (box->z1 > v)
                        pt.z = v = box->z1;
                    if (v > box->z0)
                        pt.z = v = box->z0;
                }
                else if (box->z1 > v || v > box->z0)
                    goto edge1;
                c[0].type = 0;
                c[0].frac = (box->z0 - v) / (box->z0 - box->z1);
                c[0].pt = pt;
                c[0].dist = d;
            }
        }
    }
edge1:
    side = p1->x >= p0->x;
    v = box->x1;
    d = p1->x - p0->x;
    if (!(1e-08f > FUN_449390(d)))
    {
        t = (v - p0->x) / d;
        if (side ? ((open || t >= 0.0f) && 1.0f >= t) : (open ? t >= 0.0f : (t >= 0.0f && 1.0f >= t)))
        {
            if (!(0.0f >= n->x))
            {
                pt.x = box->x1;
                pt.y = 0.0f;
                pt.z = (1.0f - t) * p0->z + p1->z * t;
                d = FUN_40f140(p0, &pt);
                v = pt.z;
                if (clamp)
                {
                    if (box->z1 > v)
                        pt.z = v = box->z1;
                    if (v > box->z0)
                        pt.z = v = box->z0;
                }
                else if (box->z1 > v || v > box->z0)
                    goto edge2;
                c[1].type = 2;
                c[1].frac = (box->z0 - v) / (box->z0 - box->z1);
                c[1].pt = pt;
                c[1].dist = d;
            }
        }
    }
edge2:
    side = p0->z >= p1->z;
    v = box->z0;
    d = p1->z - p0->z;
    if (!(1e-08f > FUN_449390(d)))
    {
        t = (v - p0->z) / d;
        if (side ? ((open || t >= 0.0f) && 1.0f >= t) : (open ? t >= 0.0f : (t >= 0.0f && 1.0f >= t)))
        {
            if (!(n->z >= 0.0f))
            {
                pt.x = (1.0f - t) * p0->x + p1->x * t;
                pt.y = 0.0f;
                pt.z = box->z0;
                d = FUN_40f140(p0, &pt);
                v = pt.x;
                if (clamp)
                {
                    if (box->x1 > v)
                        pt.x = v = box->x1;
                    if (v > box->x0)
                        pt.x = v = box->x0;
                }
                else if (box->x1 > v || v > box->x0)
                    goto edge3;
                c[2].type = 3;
                c[2].frac = (box->x0 - v) / (box->x0 - box->x1);
                c[2].pt = pt;
                c[2].dist = d;
            }
        }
    }
edge3:
    side = p1->z >= p0->z;
    v = box->z1;
    d = p1->z - p0->z;
    if (!(1e-08f > FUN_449390(d)))
    {
        t = (v - p0->z) / d;
        if (side ? (open ? 1.0f >= t : (t >= 0.0f && 1.0f >= t)) : (open ? t >= 0.0f : (t >= 0.0f && 1.0f >= t)))
        {
            if (!(0.0f >= n->z))
            {
                pt.x = (1.0f - t) * p0->x + p1->x * t;
                pt.y = 0.0f;
                pt.z = box->z1;
                d = FUN_40f140(p0, &pt);
                v = pt.x;
                if (clamp)
                {
                    if (box->x1 > v)
                        pt.x = v = box->x1;
                    if (v > box->x0)
                        pt.x = v = box->x0;
                }
                else if (box->x1 > v || v > box->x0)
                    goto pick;
                c[3].type = 1;
                c[3].frac = (box->x0 - v) / (box->x0 - box->x1);
                c[3].pt = pt;
                c[3].dist = d;
            }
        }
    }
pick:
    float best = 3.4028235e+38f;
    h->type = -1;
    for (int i = 0; i < 4; i++)
    {
        if (c[i].type != -1 && best > c[i].dist)
        {
            h->type = c[i].type;
            h->pt = c[i].pt;
            best = c[i].dist;
            h->frac = c[i].frac;
        }
    }
}

// NONMATCHING: hit->w copy: EXE copies through lea ecx,[ebx+0x28], ours with direct offsets
int FUN_4f8e70(const Box_m3gh *pa, HitList_m3gh *out, const Box_m3gh *pb, const Mat_m3gh *m0, const Mat_m3gh *m1)
{
    int found = 0;
    Hit_m3gh *h = out->hits;
    for (int k = 0; k < 4; k++, h++)
    {
        int q = k & 3;
        Vec3_m3gh t[4];
        t[1].x = q < 2 ? pb->x0 : pb->x1;
        t[1].z = (q == 0 || q == 3) ? pb->z0 : pb->z1;
        t[1].y = 0.0f;
        t[0].x = q < 2 ? 1.0f : -1.0f;
        t[0].y = (k & 7) < 4 ? 1.0f : -1.0f;
        t[0].z = (q != 0 && q != 3) ? -1.0f : 1.0f;
        FUN_40a170(m0);
        FUN_40a7d0(&t[2], &t[1]);
        FUN_40a170(m1);
        FUN_40a7d0(&t[3], &t[1]);
        FUN_40a820(&t[0], &t[0]);
        if (t[3].x > pa->x0 || pa->x1 > t[3].x || t[3].z > pa->z0 || pa->z1 > t[3].z)
            FUN_4f86c0(&t[2], h, &t[3], &t[0], 0, 0, pa);
        else
            FUN_4f86c0(&t[2], h, &t[3], &t[0], 1, 1, pa);
        if (h->type != -1)
        {
            h->w = t[3];
            h->on = 1;
            found = 1;
        }
        else
            h->on = 0;
    }
    return found;
}

extern const float g_628254;

static __forceinline float Ang_m3gh(int a)
{
    return FUN_4493a0(a) * g_628254;
}

void FUN_40a240_o();
// NONMATCHING: car A/B arrive in esi/edi in our build (EXE edi/ebx, set by the m8 callers 4f9450/4f9ea0 too)
int FUN_4f9000(Car_m3gh *a, Car_m3gh *b, HitList_m3gh *out, int ia, int ib)
{
    Mat_m3gh m[2];
    FUN_40a020();
    if (ia == 1)
    {
        FUN_40a170(&a->mat1);
        FUN_40a240_o();
    }
    FUN_40a410(0.0f - a->yaw);
    FUN_40a440(-Ang_m3gh(a->ang1z));
    FUN_40a3e0(-Ang_m3gh(a->ang1x));
    FUN_40a410(-Ang_m3gh(a->ang1y + a->yaw1));
    FUN_40a310(&a->pos1);
    FUN_40a2d0(&b->pos1);
    FUN_40a410(Ang_m3gh(b->ang1y + b->yaw1));
    FUN_40a3e0(Ang_m3gh(b->ang1x));
    FUN_40a440(Ang_m3gh(b->ang1z));
    FUN_40a410(b->yaw);
    if (ib == 1)
        FUN_40a220(&b->mat1);
    FUN_40a0d0(&m[0]);
    FUN_40a020();
    if (ia == 1)
    {
        FUN_40a170(&a->mat0);
        FUN_40a240_o();
    }
    FUN_40a410(0.0f - a->yaw);
    FUN_40a440(-Ang_m3gh(a->ang0z));
    FUN_40a3e0(-Ang_m3gh(a->ang0x));
    FUN_40a410(-Ang_m3gh(a->ang0y + a->yaw0));
    FUN_40a310(&a->pos0);
    FUN_40a2d0(&b->pos0);
    FUN_40a410(Ang_m3gh(b->ang0y + b->yaw0));
    FUN_40a3e0(Ang_m3gh(b->ang0x));
    FUN_40a440(Ang_m3gh(b->ang0z));
    FUN_40a410(b->yaw);
    if (ib == 1)
        FUN_40a220(&b->mat0);
    FUN_40a0d0(&m[1]);
    int r = FUN_4f8e70(&a->parts[ia].box, out, &b->parts[ib].box, &m[0], &m[1]);
    for (int k = 0; k < 4; k++)
    {
        Hit_m3gh *h = &out->hits[k];
        if (!h->on)
            continue;
        out->count = 1;
        FUN_40a020();
        FUN_40a2d0(&a->pos0);
        FUN_40a410(Ang_m3gh(a->ang0y + a->yaw0));
        FUN_40a3e0(Ang_m3gh(a->ang0x));
        FUN_40a440(Ang_m3gh(a->ang0z));
        FUN_40a410(a->yaw);
        if (ia == 1)
            FUN_40a220(&a->mat0);
        FUN_40a7d0(&h->pt, &h->pt);
        FUN_40a7d0(&h->w, &h->w);
        switch (h->type)
        {
        case 0:
            h->n.x = 0.0f;
            h->n.y = 0.0f;
            h->n.z = -1.0f;
            break;
        case 1:
            h->n.x = -1.0f;
            h->n.y = 0.0f;
            h->n.z = 0.0f;
            break;
        case 2:
            h->n.x = 0.0f;
            h->n.y = 0.0f;
            h->n.z = 1.0f;
            break;
        case 3:
            h->n.x = 1.0f;
            h->n.y = 0.0f;
            h->n.z = 0.0f;
            break;
        default:
            h->n.x = 0.0f;
            h->n.y = 0.0f;
            h->n.z = 0.0f;
            break;
        }
        FUN_40a820(&h->n, &h->n);
        h->other = b;
        b->parts[ib].contact[k] = 1;
    }
    return r;
}

static __forceinline void ResetList_m3gh(HitList_m3gh *l)
{
    l->count = 0;
    for (int k = 0; k < 4; k++)
    {
        l->hits[k].on = 0;
        l->hits[k].type = -1;
        l->hits[k].other = 0;
    }
}

// NONMATCHING: loop induction variables (EXE keeps slot index in memory and indexes flags), part pointer bias and register allocation differ
void FUN_4fa890()
{
    int i;
    Slot_m3gh *s;
    for (i = 8, s = &g_799b38[8]; s < &g_799b38[32]; s++, i++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3gh *c = s->obj;
        c->ae8 = 0x19a;
        c->dd4 = 0x19a;
        c->flags &= 0xfba6ffff;
        for (int j = 0; j < c->nparts; j++)
        {
            Part_m3gh *p = &c->parts[j];
            ResetList_m3gh(&p->hl[0]);
            ResetList_m3gh(&p->hl[1]);
            p->contact[0] = 0;
            p->contact[1] = 0;
            p->contact[2] = 0;
            p->contact[3] = 0;
            c->saved[j].box = p->box;
            Vec3_m3gh *pa = &p->a;
            c->saved[j].a = *pa;
            Vec3_m3gh *pb = &p->b;
            c->saved[j].b = *pb;
            if (c->speed > 1.1920929e-07f)
            {
                p->box.z0 += c->speed;
                p->box.z1 += c->speed;
                float h = (p->box.z0 - p->box.z1) * 0.5f;
                float t = p->box.half * p->box.half - h * h;
                pa->x = p->box.x0 - FUN_449380(FUN_449390(t));
                pb->x = p->box.x1 + FUN_449380(FUN_449390(t));
            }
        }
    }
    for (i = 8, s = &g_799b38[8]; s < &g_799b38[32]; s++, i++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3gh *a = s->obj;
        FUN_409ef0();
        float ra = FUN_4866c0(a->model)->radius + FUN_449390(a->speed);
        int j = i + 1;
        if (j < 32)
        {
            for (Slot_m3gh *t = s + 1; t < &g_799b38[32]; t++, j++)
            {
            if ((g_79fb48[j] & 3) != 2)
                continue;
            Car_m3gh *b = t->obj;
            float rb = FUN_4866c0(b->model)->radius + FUN_449390(b->speed);
            if (FUN_40f140(&b->pos0, &a->pos0) >= rb + ra)
                continue;
            for (int pa = 0; pa < a->nparts; pa++)
            {
                if (b->track - ra * 0.5f > a->parts[pa].box.f4)
                    continue;
                HitList_m3gh la;
                ResetList_m3gh(&la);
                for (int pb = 0; pb < b->nparts; pb++)
                {
                    int found = 0;
                    if (a->track - rb * 0.5f > b->parts[pb].box.f4)
                        continue;
                    HitList_m3gh lb;
                    ResetList_m3gh(&lb);
                    if (FUN_4f9000(b, a, &lb, pb, pa))
                    {
                        b->parts[pb].hl[pa] = lb;
                        found = 1;
                    }
                    if (FUN_4f9000(a, b, &la, pa, pb))
                    {
                        a->parts[pa].hl[pb] = la;
                        a->ae8 = b->id;
                    }
                    else if (found == 1)
                        a->ae8 = b->id;
                }
            }
            }
        }
        FUN_40a010();
    }
    for (i = 8, s = &g_799b38[8]; s < &g_799b38[32]; s++, i++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_m3gh *c = s->obj;
        for (int j = 0; j < c->nparts; j++)
        {
            c->parts[j].box = c->saved[j].box;
            c->parts[j].a = c->saved[j].a;
            c->parts[j].b = c->saved[j].b;
        }
    }
}

KEEP_FUNCTION(FUN_4fa890)
