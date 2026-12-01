// Game functions of the m3 share (batch fl).
#include "matching.h"
#include <stdlib.h>

struct Vec3_m3fl
{
    float x, y, z;
};

struct Item_m3fl
{
    int dist;
    int f4;
    int f8;
    int type;
    int idx;
    char pad14[8];
    int state;
    char pad20[0xc];
};
extern Item_m3fl g_85b35c[];
extern int g_85b350;

struct Obj_m3fl
{
    char pad0[0x40];
    Vec3_m3fl pos;
    char pad4c[0x10];
    int kind;
    char pad60[0x14];
    float spin;
    char pad78[4];
    int hit;
    int hitState;
    float f84;
    char pad88[0x1c];
    Vec3_m3fl rest;
    Vec3_m3fl vel;
    int active;
    int falling;
    char padc4[0xc];
    int done;
    int timer;
};

struct Slot_m3fl
{
    Obj_m3fl *obj;
    char pad4[0x38];
};
extern Slot_m3fl g_799b38[];
extern unsigned char g_79fb48[];
extern int g_5e5af8[];
extern int g_5e5aec[];
extern int g_5e5ae0[];
extern int g_5e5ad4[];
extern Vec3_m3fl g_82e84c;
extern Vec3_m3fl g_82e840;
extern Vec3_m3fl g_82e8b0;
extern Vec3_m3fl g_82e8bc;

struct Data_m3fl
{
    char pad0[0x74];
    float bonus;
};

struct Ev_m3fl
{
    char pad0[0x2c];
    float score;
    char pad30[0x28];
    Data_m3fl *data;
};

struct Speedo_m3fl
{
    char pad0[0x20];
    Vec3_m3fl vel;
    char pad2c[0x14c];
    float minSpeed;
    char pad17c[0x48];
    float speed;
    char pad1c8[0x128];
    unsigned char flags;
};

struct Race_m3fl
{
    float FUN_4fb280(int, int, Vec3_m3fl *, int);
    void FUN_4ffec0(Ev_m3fl *);
    char pad0[0x758c];
    int lost;
    char pad7590[0x7660 - 0x7590];
    Speedo_m3fl *speedo;
};

void FUN_40ef10(Vec3_m3fl *, const Vec3_m3fl *);
void FUN_40f050(Vec3_m3fl *, const Vec3_m3fl *, float);
void FUN_46c490(int, float);
void FUN_4a2270(Speedo_m3fl *, int, int, int, float);
void FUN_424940(unsigned int);

struct Hook_50aff0
{
    char pad0[4];
    Race_m3fl *race;

    void FUN_521ae0(Ev_m3fl *);
    void FUN_50aff0(Ev_m3fl *e);
};

// NONMATCHING: we keep the constant 1 in ebx and spill e; the EXE keeps e in ebp and this in ebx and uses immediates
void Hook_50aff0::FUN_50aff0(Ev_m3fl *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b35c[i].idx < 0)
            continue;
        if (g_85b35c[i].state == 1 && (g_79fb48[g_85b35c[i].idx] & 3) != 2)
        {
            g_85b35c[i].idx = -2;
            continue;
        }
        if (g_85b35c[i].type != 9)
            continue;
        Obj_m3fl *o = g_799b38[g_85b35c[i].idx].obj;
        if (o->kind != 0x3d)
            continue;
        if (!g_85b35c[i].state)
        {
            if ((g_79fb48[g_85b35c[i].idx] & 3) == 2)
            {
                o->falling = 1;
                g_85b35c[i].state = 1;
                FUN_424940(g_5e5af8[rand() % 3]);
            }
        }
        else if (o->falling && o->active && o->pos.y > o->rest.y)
        {
            FUN_40ef10(&o->pos, &o->vel);
            if (o->rest.y >= o->pos.y)
            {
                o->pos = o->rest;
                o->pos.y += 0.05f;
                o->active = 0;
                o->spin = 0.0f;
                FUN_46c490(10, 0.55f);
                o->f84 = race->FUN_4fb280(g_85b35c[i].dist, 0, &o->vel, 1);
                FUN_424940(g_5e5aec[rand() % 3]);
            }
        }
        if (!o->done && o->hit && o->hitState == 8)
        {
            Speedo_m3fl *sp = race->speedo;
            o->done = 1;
            o->timer = 0x78;
            e->score += e->data->bonus;
            if (!(sp->flags & 2))
            {
                race->FUN_4ffec0(e);
                race->lost = 1;
                FUN_4a2270(sp, 7, 0, 0, 1.2f);
                FUN_40f050(&g_82e84c, &g_82e84c, 0.9f);
                FUN_40f050(&g_82e840, &g_82e840, 0.9f);
                FUN_40f050(&g_82e8b0, &g_82e8b0, 0.9f);
                FUN_40f050(&g_82e8bc, &g_82e8bc, 0.9f);
                sp->speed *= 0.9f;
                sp->minSpeed *= 0.9f;
                sp->vel.x *= 0.9f;
                sp->vel.y *= 0.9f;
                sp->vel.z *= 0.9f;
                FUN_424940(g_5e5ae0[rand() % 3]);
                FUN_424940(g_5e5ad4[rand() % 3]);
            }
            else
            {
                race->FUN_4ffec0(e);
                race->lost = 1;
            }
        }
    }
    FUN_521ae0(e);
}
