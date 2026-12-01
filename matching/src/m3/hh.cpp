// Game functions of the m3 share (online race hooks).
#include "matching.h"
#include <stdlib.h>

struct Vec3_m3hh
{
    float x, y, z;
};

struct Setup_m3hh
{
    char pad0[0xe];
    short grip[7];
    short base[7];
    char pad2a[0x46 - 0x2a];
};

struct Info_m3hh
{
    int id;
    char pad4[0xc];
    Setup_m3hh setup;
    char pad56[0x64 - 0x56];
    short w64;
    short w66;
    char pad68[0x70 - 0x68];
    short target;
    short done;
};

struct Ent_m3hh
{
    char pad0[8];
    int kind;
    char padc[0x24 - 0xc];
    int f24;
    float f28;
    char pad2c[0x34 - 0x2c];
    int f34;
    char pad38[0x4c - 0x38];
    int f4c;
    char pad50[4];
    int f54;
    Info_m3hh *info;
    int f5c;
    int f60;
};

struct Car_m3hh
{
    char pad0[0x14];
    Vec3_m3hh pos;
    char pad20[0x5c - 0x20];
    char f5c[8];
    short w64;
    char pad66[0xc5c - 0x66];
    int flags;
    char padc60[0xd14 - 0xc60];
    int mode;
    int step;
};

struct Obj_m3hh
{
    char pad0[0x80];
    Ent_m3hh *ent;
    char pad84[0x19c - 0x84];
    int f19c;
    char pad1a0[0x758c - 0x1a0];
    int closer;
    int further;
    char pad7594[0x7644 - 0x7594];
    int f7644;
    char pad7648[0x7660 - 0x7648];
    Car_m3hh *car;

    void FUN_4fc460(int);
    void FUN_4fe6c0(int, int, float, int, int);
    void FUN_4fe900(int);
    float FUN_4ff610(int, int);
};

struct __declspec(align(16)) Probe_m3hh
{
    char pad0[0x40];
    Vec3_m3hh pos;
    char pad4c[0x64 - 0x4c];
    void *shape;
    char pad68[0x78 - 0x68];
    int kind;
    char pad7c[0x90 - 0x7c];
    float radius;
    char pad94[0xb0 - 0x94];
};

struct Slot_m3hh
{
    Car_m3hh *car;
    char pad4[0x3c - 4];
};

extern Slot_m3hh g_799b38[];
extern unsigned char g_79fb48[];
extern char g_570024[];
extern float g_6addc4;

Setup_m3hh *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3hh *);
int FUN_4aa370(Probe_m3hh *);
void FUN_4401d0(int);

struct Hook_50f590
{
    virtual void v0();
    Obj_m3hh *obj;
    int id;

    void FUN_521930();
    void FUN_50f1a0();
    void FUN_50f590();
};

// NONMATCHING: EXE copies the car position into the probe with interleaved load/store and tests the flag after the probe setup (3052 schedules them)
void Hook_50f590::FUN_50f590()
{
    FUN_521930();
    Obj_m3hh *o = obj;
    if (!o)
        return;
    Ent_m3hh *e = o->ent;
    if (!e)
        return;
    Info_m3hh *info = e->info;
    if (!info || !o->car || info->id != id)
        return;
    if (e->kind == 1)
    {
        info->target = 0;
        info->done = 0;
        FUN_50f1a0();
        obj->f7644 = 1;
        info->setup = *FUN_4f0030(obj->car->f5c, 0);
        for (int i = 0; i < 7; i++)
        {
            if (info->w64 == -1)
                info->setup.grip[i] = 100;
            else
                info->setup.grip[i] = info->w64;
            info->setup.base[i] = info->setup.grip[i];
        }
        FUN_4ef870(&info->setup);
        obj->f19c = 1;
        if (info->w66 == -1)
            obj->FUN_4fc460(0);
        else
            obj->FUN_4fc460(info->w66);
        obj->FUN_4fe6c0(info->target, 0, 0.25f, 1, 2);
    }
    else if (e->kind == 3)
        obj->FUN_4fe900(0);
    if (e->kind == 4)
    {
        Slot_m3hh *s = &g_799b38[9];
        for (int i = 9; (int)s < (int)&g_799b38[32]; s++, i++)
        {
            if ((g_79fb48[i] & 3) != 2)
                continue;
            Car_m3hh *c = s->car;
            if (c->mode == 3)
            {
                Probe_m3hh q;
                float r = 3.0f;
                q.pos = c->pos;
                if (abs(c->step) >= 10)
                    r = 4.0f;
                q.radius = r;
                q.kind = 0;
                q.shape = g_570024;
                if (!(c->flags & 1) && FUN_4aa370(&q))
                {
                    short old = info->done;
                    int before = abs(info->target - old);
                    int clamped = 0;
                    if (c->mode == 3)
                    {
                        info->done = old + (short)c->step;
                        if (info->done < 0)
                        {
                            info->done = 0;
                            clamped = 1;
                        }
                    }
                    int after = abs(info->target - info->done);
                    if (after == before && clamped)
                        obj->closer = 1;
                    else if (after < before)
                        obj->further = 1;
                    else if (after > before)
                        obj->closer = 1;
                    int t = info->target;
                    if (after > t)
                        after = t;
                    e->f28 = ((float)t - (float)after) / (float)t * g_6addc4 * 1.15f;
                    FUN_4401d0(i);
                    obj->FUN_4fe900(info->done);
                    continue;
                }
            }
            if (c->w64 < obj->car->w64)
                FUN_4401d0(i);
        }
    }
    else if (e->kind == 5)
    {
        obj->f19c = 0;
        FUN_4ef870(0);
        if (e->f24 == 6)
        {
            int bonus = 0;
            if (!e->f4c && !e->f54)
                bonus = 30;
            bonus += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 4e+01f);
            e->f34 += bonus;
        }
    }
}
KEEP_METHOD(void, Hook_50f590, FUN_50f590, ())

struct Body_m3hh
{
    char pad0[0x260];
    float lift;
    char pad264[0xb48 - 0x264];
    float front;
    char padb4c[0xb94 - 0xb4c];
    float rear;
};

struct Racer_m3hh
{
    char pad0[0x14];
    Vec3_m3hh pos;
    char pad20[0x2c - 0x20];
    short pitch;
    short yaw;
    short roll;
    char pad32[0x70 - 0x32];
    char mat[0x160 - 0x70];
    short heading;
    char pad162[0x2b4 - 0x162];
    Body_m3hh *body;
};

struct Wheel_m3hh
{
    char pad0[8];
    float rest;
    char padc[0x18 - 0xc];
    float len;
    char pad1c[0x28 - 0x1c];
    float drop;
    float ride;
    char pad30[0xf4 - 0x30];
};

struct Model_m3hh
{
    char pad0[0x10];
    Vec3_m3hh side;
    char pad1c[4];
    Vec3_m3hh up;
    char pad2c[4];
    Vec3_m3hh fwd;
    char pad3c[4];
    Vec3_m3hh pos;
    char pad4c[0x5c - 0x4c];
    Vec3_m3hh vel;
    char pad68[0x224 - 0x68];
    float height;
    char pad228[0x248 - 0x228];
    Wheel_m3hh *wheels;
    char pad24c[0x628 - 0x24c];
    Vec3_m3hh normal;
    Vec3_m3hh probe;
    Vec3_m3hh ground;
};

extern const float g_628254;

void FUN_409ef0();
void FUN_40a0a0();
void FUN_40a010();
void FUN_40a100(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
float __fastcall FUN_4493a0(int);
float FUN_449360(float);
float FUN_449370(float);
int FUN_43eb60(int, Vec3_m3hh *, int *, int, int);
void FUN_43d1d0(int, int, Vec3_m3hh *, Vec3_m3hh *, Vec3_m3hh *, Vec3_m3hh *);
void FUN_40eff0(Vec3_m3hh *, Vec3_m3hh *, Vec3_m3hh *);
void FUN_40ef00(Vec3_m3hh *);
void FUN_40f280(Vec3_m3hh *, Vec3_m3hh *, Vec3_m3hh *);

// NONMATCHING: probe = ground + normal * k and the basis/velocity stores are scheduled differently (EXE loads each component then multiplies by the constant register)
void FUN_503dd0(Racer_m3hh *c, Model_m3hh *m)
{
    int tri;
    Vec3_m3hh a, b, d, e;
    FUN_409ef0();
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0(c->yaw) * g_628254);
    FUN_40a3e0(FUN_4493a0(c->pitch) * g_628254);
    FUN_40a440(FUN_4493a0(c->roll) * g_628254);
    FUN_40a100(c->mat);
    FUN_40a100(&m->side);
    int hit = FUN_43eb60(0x400, &c->pos, &tri, 0, 0);
    m->ground = c->pos;
    m->pos = c->pos;
    m->pos.y += c->body->lift;
    FUN_43d1d0(tri, hit, &a, &d, &b, &e);
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    d.x -= b.x;
    d.y -= b.y;
    d.z -= b.z;
    FUN_40eff0(&b, &d, &a);
    FUN_40ef00(&b);
    m->probe.x = b.x * 0.01f + m->ground.x;
    m->probe.y = b.y * 0.01f + m->ground.y;
    m->probe.z = b.z * 0.01f + m->ground.z;
    m->normal = b;
    d = b;
    a.x = FUN_449360(FUN_4493a0(c->heading) * g_628254);
    a.y = 0.0f;
    a.z = FUN_449370(FUN_4493a0(c->heading) * g_628254);
    FUN_40f280(&a, &a, &d);
    FUN_40ef00(&a);
    FUN_40eff0(&b, &d, &a);
    float hgt = m->height;
    m->side.x = b.x;
    m->side.y = b.y;
    m->side.z = b.z;
    m->up.x = d.x;
    m->up.y = d.y;
    m->up.z = d.z;
    m->fwd.x = a.x;
    m->fwd.y = a.y;
    m->fwd.z = a.z;
    m->vel.x = a.x * (-1.3f);
    m->vel.y = a.y * (-1.3f);
    m->vel.z = a.z * (-1.3f);
    Wheel_m3hh *w = m->wheels;
    float front = c->body->front - hgt;
    float rear = c->body->rear - hgt;
    w->drop = front;
    w->len = w->rest - front;
    w->ride = 0.0f - hgt;
    w++;
    w->drop = front;
    w->len = w->rest - front;
    w->ride = 0.0f - hgt;
    w++;
    w->drop = rear;
    w->len = w->rest - rear;
    w->ride = 0.0f - hgt;
    w++;
    w->drop = rear;
    w->len = w->rest - rear;
    w->ride = 0.0f - hgt;
    FUN_40a010();
}
KEEP_FUNCTION(FUN_503dd0)
