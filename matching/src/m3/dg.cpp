// Game functions of the m3 share (hundred-and-eleventh batch).
#include "matching.h"
#include <stdlib.h>
#include <math.h>

struct Setup_m3ar
{
    short w0[7];
    short first[7];
    short second[7];
    short rest[14];
};

struct Info_m3dg
{
    int id;
    char pad4[0xc];
    Setup_m3ar setup;
    char pad56[0x64 - 0x56];
    short laps;
    short count;
    char pad68[8];
    int hits;
    int low;
    int high;
};

struct Ent_m3dg
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
    char padc[0x18];
    int f24;
    char pad28[0xc];
    int f34;
    char pad38[0x18];
    int f50;
    char pad54[4];
    Info_m3dg *info;
};

struct Car_m3dg
{
    char pad0[0x5c];
    char f5c[4];
};

struct Obj_m3dg
{
    char pad0[0x80];
    Ent_m3dg *ent;
    char pad84[0x19c - 0x84];
    int f19c;
    int f1a0;
    char pad1a4[0x7644 - 0x1a4];
    int f7644;
    char pad7648[0x7654 - 0x7648];
    int f7654;
    int f7658;
    char pad765c[4];
    Car_m3dg *car;

    void FUN_4fc460(int);
};

Setup_m3ar *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3ar *);

struct Vec3p_m3dg
{
    float x, y, z;
};

struct Pair_m3dg
{
    int a;
    int b;
    Vec3p_m3dg pa;
    Vec3p_m3dg pb;
    Vec3p_m3dg dir;
    float dist;
    float fade;
    char team;
    char size;
    char side;
    char pad37;
};

struct Hook_50ab80
{
    virtual void v0();
    virtual void v1();
    Obj_m3dg *obj;
    int id;
    Pair_m3dg pairs[20];
    float spin;
    float wobble;

    void FUN_521930();
    void FUN_509d80(int, int);
    void FUN_509fa0(Ent_m3dg *);
    void FUN_50a190(Ent_m3dg *);
    void FUN_50ab80();
};

// NONMATCHING: bonus block: EXE compares hits with info->low in memory and reloads it; ours keeps low in a register
void Hook_50ab80::FUN_50ab80()
{
    Ent_m3dg *e;
    FUN_521930();
    Obj_m3dg *o = obj;
    if (!o)
        return;
    e = o->ent;
    if (!e)
        return;
    if (!e->info)
        return;
    if (!o->car)
        return;
    if (e->info->id != id)
        return;
    int k = e->kind;
    if (k == 1)
    {
        v1();
        Info_m3dg *info = e->info;
        info->hits = 0;
        info->setup = *FUN_4f0030(obj->car->f5c, 0);
        for (int j = 0; j < 7; j++)
        {
            if (info->laps == -1)
                info->setup.first[j] = 0x104;
            else
                info->setup.first[j] = info->laps;
            info->setup.second[j] = info->setup.first[j];
        }
        FUN_4ef870(&info->setup);
        obj->f19c = 1;
        if (info->count == -1)
            obj->FUN_4fc460(0);
        else
            obj->FUN_4fc460(info->count);
        obj->f7644 = 1;
        obj->f1a0 = 1;
        obj->f7654 = 1;
        obj->f7658 = 1;
    }
    else if (k == 2)
        FUN_50a190(e);
    else if (k == 4)
    {
        FUN_509fa0(e);
        FUN_50a190(e);
    }
    else if (k == 5)
    {
        o->f19c = 0;
        obj->f1a0 = 0;
        obj->f7654 = 0;
        obj->f7658 = 0;
        for (int i = 0; i < 20; i++)
            FUN_509d80(i, 0);
        FUN_4ef870(0);
        if (e->f24 == 6)
        {
            int bonus = 0;
            if (!e->f50)
                bonus = 40;
            Info_m3dg *info = e->info;
            if (info->hits > info->low)
            {
                float r = (float)(info->hits - info->low) / (float)(info->high - info->low);
                if (r > 1.0f)
                    r = 1.0f;
                bonus += (int)(r * 30.0f);
                if (info->hits > info->high)
                    bonus += (int)((float)(info->hits - info->high) * 5.0f);
            }
            e->f34 += bonus;
        }
    }
}
KEEP_METHOD(void, Hook_50ab80, FUN_50ab80, ())


struct Racer_m3dg
{
    int id;
    unsigned int f4;
    char pad8[0x14 - 8];
    Vec3p_m3dg pos;
    char pad20[0x64 - 0x20];
    short seg;
    signed char lane;
    char pad67;
    int track;
    char pad6c[0x314 - 0x6c];
    Racer_m3dg *next;
    char pad318[0x320 - 0x318];
    int team;
    char pad324[0xb64 - 0x324];
    short wb64;
    char padb66[0xc5c - 0xb66];
    unsigned int flags;
};

struct Slot_m3dg
{
    Racer_m3dg *car;
    char pad4[0x3c - 4];
};

extern Racer_m3dg *g_799d18;
extern Slot_m3dg g_799b38[];
extern unsigned char g_79fb48[];
extern float g_802af0[];
extern char g_5e5a98[];
extern const float g_6b2034;
extern const float g_59943c;
extern const float g_62806c;
extern const float g_62813c;
extern const float g_628254;

int FUN_44dc50(int);
int FUN_44f0f0(int, unsigned short);
void FUN_40efa0(Vec3p_m3dg *out, const Vec3p_m3dg *a, const Vec3p_m3dg *b);
void FUN_449800(Vec3p_m3dg *out, const Vec3p_m3dg *v);
char FUN_46d110(float);
char FUN_46d180(Ent_m3dg *e, Vec3p_m3dg *v);
float FUN_46d220(Pair_m3dg *p);
short __stdcall FUN_4493b0(float);
float __fastcall FUN_4493a0(int);
float FUN_449470(float);

// NONMATCHING: written from the EXE flow, not compared in detail yet
void Hook_50ab80::FUN_50a190(Ent_m3dg *e)
{
    Racer_m3dg *me = g_799d18;
    char budget = 20;
    for (int i = 0; i < 20; i++)
    {
        Pair_m3dg *p = &pairs[i];
        if (p->a == 0x19a && p->b == 0x19a)
            continue;
        Racer_m3dg *ca = (g_79fb48[p->a] & 3) == 2 ? g_799b38[p->a].car : 0;
        Racer_m3dg *cb = (g_79fb48[p->b] & 3) == 2 ? g_799b38[p->b].car : 0;
        if (!ca)
        {
            if (cb)
                cb->flags = (cb->flags & ~0x8000) | 0x10000;
            p->a = 0x19a;
            p->b = 0x19a;
            continue;
        }
        if (!cb)
        {
            ca->flags = (ca->flags & ~0x8000) | 0x10000;
            p->a = 0x19a;
            p->b = 0x19a;
            continue;
        }
        int split = 0;
        if (FUN_44f0f0(FUN_44dc50(ca->track), ca->seg) && ((ca->lane > 1 && cb->lane <= 1) || (ca->lane <= 1 && cb->lane > 1)))
            split = 1;
        float dist = g_802af0[ca->id * 24 + cb->id];
        if (dist > g_6b2034 || split == 1 || (ca->f4 & 0x80000000) || (cb->f4 & 0x80000000))
        {
            FUN_509d80(i, 1);
            continue;
        }
        p->pa = ca->pos;
        p->pa.y += g_62806c;
        p->pb = cb->pos;
        p->pb.y += g_62806c;
        Vec3p_m3dg d;
        FUN_40efa0(&d, &ca->pos, &cb->pos);
        FUN_449800(&p->dir, &d);
        p->dist = dist;
        p->size = FUN_46d110(dist);
        p->side = FUN_46d180(e, &p->dir);
        float f = FUN_46d220(p);
        if (fabs(f - p->fade) > g_62813c)
        {
            if (f > p->fade)
                p->fade += g_62813c;
            else
                p->fade -= g_62813c;
        }
        else
            p->fade = f;
        budget--;
    }
    short lo = e->w0;
    short hi = e->w2;
    for (Racer_m3dg *c = me->next; budget && c; c = c->next)
    {
        if (!(2.5e+02f > g_802af0[me->id * 24 + c->id]))
            continue;
        short s = c->seg;
        if (s < lo || s > hi || (c->flags & 0x18000) || (c->flags & 1) || c->wb64)
            continue;
        float best = g_59943c;
        int bi = 0x19a;
        for (int j = 9; j < 32; j++)
        {
            if (c->id == j)
                continue;
            if ((g_79fb48[j] & 3) != 2)
                continue;
            Racer_m3dg *o = g_799b38[j].car;
            if (o->flags & 1)
                continue;
            if (o->wb64 > 0)
                continue;
            float dd = g_802af0[c->id * 24 + j];
            int ds = o->seg - s;
            if (abs(ds) > 5)
                continue;
            if (dd >= best)
                continue;
            if (o->seg < lo || o->seg > hi)
                continue;
            if (o->flags & 0x18000)
                continue;
            bi = j;
            best = dd;
        }
        if (bi == 0x19a)
            continue;
        Racer_m3dg *o = g_799b38[bi].car;
        o->flags |= 0x8000;
        c->flags |= 0x8000;
        int k;
        for (k = 0; k < 20; k++)
        {
            if (pairs[k].a == 0x19a && pairs[k].b == 0x19a)
                break;
        }
        if (k >= 20)
            continue;
        Pair_m3dg *p = &pairs[k];
        p->a = c->id;
        p->b = o->id;
        p->pa = c->pos;
        p->pa.y += g_62806c;
        p->pb = o->pos;
        p->pb.y += g_62806c;
        Vec3p_m3dg d;
        FUN_40efa0(&d, &c->pos, &o->pos);
        FUN_449800(&p->dir, &d);
        p->dist = best;
        p->size = FUN_46d110(best);
        p->team = g_5e5a98[o->team + c->team * 4];
        p->side = FUN_46d180(e, &p->dir);
        p->fade = FUN_46d220(p);
        budget--;
    }
    spin += (float)FUN_4493b0(545.066711f);
    float a = FUN_4493a0((int)spin) * g_628254 * 0.33333f + wobble;
    wobble = a;
    wobble = FUN_449470(a);
}
KEEP_METHOD(void, Hook_50ab80, FUN_50a190, (Ent_m3dg *))
