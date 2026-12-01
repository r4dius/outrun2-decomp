// Mission hook for the push-the-traffic event (FUN_5099c0, FUN_5096c0) and the on-segment test FUN_505510.
#include "matching.h"
#include <math.h>

struct Vec3_m3h2
{
    float x, y, z;
};

struct Setup_m3h2
{
    char pad0[0xe];
    short grip[7];
    short base[7];
    char pad2a[0x46 - 0x2a];
};

struct Info_m3h2
{
    int id;
    char pad4[0xc];
    Setup_m3h2 setup;
    char pad56[0x64 - 0x56];
    short w64;
    short w66;
    char pad68[0x70 - 0x68];
    float f70;
};

struct Ent_m3h2
{
    short w0;
    short w2;
    char pad4[8 - 4];
    int kind;
    char padc[0x24 - 0xc];
    int f24;
    float f28;
    float f2c;
    char pad30[0x34 - 0x30];
    int f34;
    char pad38[0x4c - 0x38];
    int f4c;
    int f50;
    int f54;
    Info_m3h2 *info;
    int f5c;
    int f60;
};

struct Car_m3h2
{
    char pad0[0x14];
    Vec3_m3h2 pos;
    char pad20[0x5c - 0x20];
    char key[8];
    unsigned short w64;
    char pad66[0x1f8 - 0x66];
    float speed;
    char pad1fc[0xb64 - 0x1fc];
    short wb64;
    char padb66[0xc5c - 0xb66];
    unsigned int fc5c;
    char padc60[0xd14 - 0xc60];
    int fd14;
    int fd18;
};

struct Obj_m3h2
{
    char pad0[0x80];
    Ent_m3h2 *ent;
    char pad84[0x19c - 0x84];
    int f19c;
    char pad1a0[0x758c - 0x1a0];
    int f758c;
    char pad7590[0x7644 - 0x7590];
    int f7644;
    char pad7648[0x7658 - 0x7648];
    int f7658;
    int f765c;
    Car_m3h2 *car;
    int f7664;
    char pad7668[0x7690 - 0x7668];
    float f7690;
    float f7694;

    void FUN_4fc460(int);
    float FUN_4ff610(int, int);
    int FUN_505510(float lo, float hi);
    void FUN_521350(int, int);
};

struct __declspec(align(16)) Probe_m3h2
{
    char pad0[0x40];
    Vec3_m3h2 pos;
    char pad4c[0x64 - 0x4c];
    void *shape;
    char pad68[0x78 - 0x68];
    int kind;
    char pad7c[0x90 - 0x7c];
    float radius;
    char pad94[0xb0 - 0x94];
};

struct Slot_m3h2
{
    Car_m3h2 *car;
    char pad4[0x3c - 4];
};

struct Track_m3h2
{
    char pad0[0x14];
    int *course;
};

extern Track_m3h2 *g_7d3188;
extern Slot_m3h2 g_799b38[];
extern unsigned char g_79fb48[];
extern char g_570024[];
extern short g_856940;
extern short g_856944;
extern int g_5e5a64[];
extern float g_6addc4;

int FUN_44f0f0(int, unsigned short);
void *FUN_44bed0(int);
void FUN_409f90(void *);
void FUN_40a840(Vec3_m3h2 *, Vec3_m3h2 *);
void FUN_40a010();
int FUN_479a70(Vec3_m3h2 *, void *, int, int);
int FUN_44ddc0_s(int, unsigned short);
void FUN_43d920(int *, int *, void *, int);
void FUN_43d1d0(int, int, Vec3_m3h2 *, Vec3_m3h2 *, Vec3_m3h2 *, Vec3_m3h2 *);
void FUN_40efa0(Vec3_m3h2 *out, const Vec3_m3h2 *a, const Vec3_m3h2 *b);
void FUN_40f050(Vec3_m3h2 *out, const Vec3_m3h2 *v, float s);
void FUN_40ef10(Vec3_m3h2 *a, const Vec3_m3h2 *b);
int FUN_4aa370(Probe_m3h2 *);
void FUN_424940(unsigned int);
void FUN_487dd0(int);
void FUN_487d60(int, int);
int FUN_580f40();
void FUN_4a8e70(Vec3_m3h2 *, float, float, float);
Setup_m3h2 *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3h2 *);
void FUN_45bd30(int, int, int);

// NONMATCHING: written, not compared in detail yet
int Obj_m3h2::FUN_505510(float lo, float hi)
{
    int seg = -1;
    int a, b;
    Vec3_m3h2 d, p, q, r;
    if (FUN_44f0f0(*g_7d3188->course, car->w64))
    {
        FUN_409f90(FUN_44bed0(0));
        FUN_40a840(&p, &car->pos);
        FUN_40a010();
        if (!FUN_479a70(&p, car->key, 0, 3))
            seg = FUN_44ddc0_s(*g_7d3188->course, car->w64);
    }
    FUN_43d920(&a, &b, car->key, seg);
    FUN_43d1d0(a, 0, &d, &d, &d, &q);
    FUN_43d1d0(b, 0, &d, &d, &r, &d);
    FUN_40efa0(&d, &r, &q);
    Car_m3h2 *c = car;
    float t = ((c->pos.z - q.z) * d.z + (c->pos.y - q.y) * d.y + (c->pos.x - q.x) * d.x) / (d.z * d.z + d.y * d.y + d.x * d.x);
    if (t > lo && hi > t)
        return 1;
    return 0;
}
KEEP_METHOD(int, Obj_m3h2, FUN_505510, (float, float))

struct Hook_5099c0
{
    virtual void v0();
    virtual void v1();
    Obj_m3h2 *obj;
    int id;
    int timer;
    float angle;
    unsigned int ticks;
    Car_m3h2 *target;

    void FUN_521930();
    void FUN_5096c0(Ent_m3h2 *e);
    void FUN_5099c0();
};

void Hook_5099c0::FUN_5096c0(Ent_m3h2 *e)
{
    int hit = 0;
    for (int i = 1; i < 0x18; i++)
    {
        int s = i + 8;
        if ((g_79fb48[s] & 3) != 2)
            continue;
        Car_m3h2 *t = g_799b38[s].car;
        if (t->fd14 != 4)
            continue;
        t->fd18++;
        if (target && target != t)
            continue;
        Probe_m3h2 q;
        q.pos = t->pos;
        q.radius = 2.25f;
        q.kind = 0;
        q.shape = g_570024;
        if ((t->fc5c & 1) || !FUN_4aa370(&q))
            continue;
        if (!target)
        {
            FUN_424940(0x23f);
            ticks = 0;
        }
        hit = 1;
        target = t;
        FUN_487dd0(1);
        FUN_487d60(1, 0x60048);
        i = 0x18;
    }
    if (!hit && timer <= 0)
    {
        if (obj->car->fd18 > 0)
            obj->car->fd18--;
        timer = 0;
        return;
    }
    Car_m3h2 *me = obj->car;
    Vec3_m3h2 d;
    if (!timer)
    {
        me->fd18++;
        FUN_40efa0(&d, &target->pos, &me->pos);
        FUN_40f050(&d, &d, 0.4f);
        FUN_40ef10(&me->pos, &d);
        if (me->fd18 > 30)
        {
            timer = 50;
            angle = ((float)(FUN_580f40() & 0x7fff) * 3.0517578e-05f) * 6.2831855f;
        }
        return;
    }
    if (timer <= 20)
    {
        FUN_4a8e70(&d, (float)(cos(angle) * 0.4f), 0.0f, (float)(sin(angle) * 0.4f));
        FUN_40ef10(&me->pos, &d);
        if (timer <= 15 && me->fd18 > 0)
        {
            me->fd18 -= 2;
            if (me->fd18 < 0)
                me->fd18 = 0;
        }
    }
    else
    {
        FUN_40efa0(&d, &target->pos, &me->pos);
        FUN_40f050(&d, &d, 0.4f);
        FUN_40ef10(&me->pos, &d);
        if (timer % 10 == 0)
        {
            e->f2c += 3.0f;
            obj->f758c = 1;
        }
    }
    if (--timer <= 0)
    {
        target->fc5c |= 1;
        target->wb64 = 0x3c;
        target->fc5c &= ~0x40000;
        target = 0;
    }
}

KEEP_METHOD(void, Hook_5099c0, FUN_5096c0, (Ent_m3h2 *))

// NONMATCHING: written, not compared in detail yet
void Hook_5099c0::FUN_5099c0()
{
    FUN_521930();
    Obj_m3h2 *o = obj;
    if (!o)
        return;
    Ent_m3h2 *e = o->ent;
    if (!e)
        return;
    Info_m3h2 *info = e->info;
    if (!info || !o->car || info->id != id)
        return;
    float dt = o->f7690 - o->f7694;
    if (e->kind == 1)
    {
        v1();
        info = e->info;
        info->setup = *FUN_4f0030(obj->car->key, 0);
        for (int i = 0; i < 7; i++)
        {
            if (info->w64 == -1)
                info->setup.grip[i] = 180;
            else
                info->setup.grip[i] = info->w64;
            info->setup.base[i] = info->setup.grip[i];
        }
        FUN_4ef870(&info->setup);
        obj->f7644 = 1;
        obj->f19c = 1;
        if (info->w66 == -1)
            obj->FUN_4fc460(10);
        else
            obj->FUN_4fc460(info->w66);
        obj->f7658 = 1;
        obj->f765c = 1;
        return;
    }
    if (e->kind == 2)
    {
        FUN_5096c0(e);
        return;
    }
    if (e->kind == 3)
    {
        FUN_424940(0x9d8);
        return;
    }
    if (e->kind == 4)
    {
        info->f70 += dt;
        float rate = g_6addc4 / ((float)(e->w2 - e->w0) * 0.85f);
        if (obj->car->speed > 1e+02f && obj->FUN_505510(0.0f, 1.0f) && !target)
        {
            e->f28 += rate * dt;
            if (++ticks % 180 == 0)
            {
                short n = g_856944 + 1;
                g_856944 = n;
                if (n % 6)
                    obj->FUN_521350(info->id, n % 5);
                else
                {
                    g_856940 = (short)(g_856940 + 1) % 2;
                    FUN_45bd30(g_5e5a64[g_856940], 0x3c, 9);
                }
            }
        }
        if (obj->f7664)
            obj->f758c = 1;
        FUN_5096c0(e);
        return;
    }
    if (e->kind == 5)
    {
        obj->f7658 = 0;
        obj->f765c = 0;
        obj->f19c = 0;
        FUN_4ef870(0);
        if (e->f24 == 6)
        {
            int bonus = 0;
            if (!e->f50 && !e->f4c && !e->f54)
                bonus = 30;
            bonus += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 4e+01f);
            e->f34 += bonus;
        }
        if (obj->car->fd18 > 0)
            obj->car->fd18 = 0;
        timer = 0;
        FUN_424940(0x81d8);
    }
}
KEEP_METHOD(void, Hook_5099c0, FUN_5099c0, ())
