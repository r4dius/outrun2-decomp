// Game functions of the m3 share (ninety-first batch).
#include "matching.h"

struct Vec3_m3cm
{
    float x, y, z;
};

struct Item_m3cm_85b368
{
    int type;
    int idx;
    float scale;
    int placed;
    char pad10[0x2c - 0x10];
};
extern Item_m3cm_85b368 g_85b368[];
extern int g_85b350;

struct Obj_m3cm
{
    char pad0[0x40];
    Vec3_m3cm pos;
    char pad4c[4];
    float scale;
    char pad54[8];
    int kind;
    char pad60[8];
    float rx;
    float ry;
    float rz;
    char pad74[8];
    int state;
    char pad80[0xb4 - 0x80];
    float fwdX;
    float fwdZ;
    float sideX;
    float sideZ;
};

struct Slot_m3cm_799b38
{
    Obj_m3cm *obj;
    char pad4[0x38];
};
extern Slot_m3cm_799b38 g_799b38[];

void FUN_409f30();
void FUN_40a2d0(const Vec3_m3cm *);
void FUN_40a440(float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a7d0(Vec3_m3cm *out, const Vec3_m3cm *v);
void FUN_40a010();

struct Data_m3cm
{
    int id;
    char pad4[0x70];
    int mode;
};

struct Ev_m3cm
{
    char pad0[0x28];
    float score;
    char pad2c[0x58 - 0x2c];
    Data_m3cm *data;
};

struct Race_m3cm
{
    int FUN_4fae90();
    void FUN_521350(int, int);
    char pad0[0x7590];
    int f7590;
};

struct Hook_511ba0
{
    char pad0[4];
    Race_m3cm *race;
    char pad8[8];
    float bonus;
    int timer;

    void FUN_521ae0(Ev_m3cm *);
    void FUN_511ba0(Ev_m3cm *);
};

void Hook_511ba0::FUN_511ba0(Ev_m3cm *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].idx >= 0)
        {
            Obj_m3cm *o = g_799b38[g_85b368[i].idx].obj;
            if (!g_85b368[i].placed)
            {
                Vec3_m3cm in;
                Vec3_m3cm out;
                float sc = g_85b368[i].scale;
                float s;
                o->scale = sc;
                s = sc * 3.0f;
                FUN_409f30();
                FUN_40a2d0(&o->pos);
                FUN_40a440(o->rz);
                FUN_40a410(o->ry);
                FUN_40a3e0(o->rx);
                in.x = s;
                in.z = 0.0f;
                in.y = 0.0f;
                FUN_40a7d0(&out, &in);
                o->fwdX = out.x;
                o->fwdZ = out.z;
                in.x = 0.0f - s;
                FUN_40a7d0(&out, &in);
                o->sideX = out.x;
                o->sideZ = out.z;
                FUN_40a010();
                g_85b368[i].placed = 1;
            }
            if (o->state == 3)
            {
                Data_m3cm *d = e->data;
                if (d->mode != 1 || race->FUN_4fae90())
                {
                    if (o->kind == 0xb)
                    {
                        e->score += bonus;
                        race->f7590 = 1;
                        if (timer >= 0x78)
                        {
                            timer = 0;
                            race->FUN_521350(d->id, -1);
                        }
                    }
                }
                g_85b368[i].idx = -2;
            }
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_511ba0, FUN_511ba0, (Ev_m3cm *))
