// Game functions from 0x4b99e0 upwards (thirty-seventh batch).
#include "matching.h"

struct Item_m3ak_85b368
{
    int type;
    int idx;
    int f8;
    int fc;
    int ready;
    char pad14[0x2c - 0x14];
};
extern Item_m3ak_85b368 g_85b368[];
extern int g_85b350;

struct Obj_m3ak
{
    char pad0[0x40];
    char f40[0x1c];
    int kind;
    char pad60[0x7c - 0x60];
    int active;
    int state;
    char pad84[0x3f0 - 0x84];
    int f3f0;
    char pad3f4[4];
    int hit;
    int hitState;
    int done;
};

struct Slot_m3ak_799b38
{
    Obj_m3ak *obj;
    char pad4[0x38];
};
extern Slot_m3ak_799b38 g_799b38[];
extern unsigned char g_79fb48[];
extern float g_6addc4;
void FUN_43f370(void *);
void FUN_424940(int);

struct Data_m3ak
{
    int id;
    char pad4[0x70];
    int mode;
};

struct Ev_m3ak
{
    char pad0[0x28];
    float score;
    char pad2c[0x58 - 0x2c];
    Data_m3ak *data;
};

struct Count_m3ak
{
    short count;
    char pad2[0x1e];
};

struct Race_m3ak
{
    int FUN_4fae90();
    void FUN_521350(int, int);
    char pad0[0x7590];
    int f7590;
};

struct Hook_508590
{
    char pad0[0x2c];
    Count_m3ak counts[0xf9];
    char pad[0x1f54 - 0x2c - 0xf9 * 0x20];
    int laps;

    void FUN_521ae0(Ev_m3ak *);
    void FUN_508590(Ev_m3ak *);
};

void Hook_508590::FUN_508590(Ev_m3ak *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].idx >= 0 && g_85b368[i].type == 0xa)
        {
            Obj_m3ak *o = g_799b38[g_85b368[i].idx].obj;
            if (!g_85b368[i].ready)
            {
                if ((g_79fb48[g_85b368[i].idx] & 3) == 2)
                    g_85b368[i].ready = 1;
            }
            else
            {
                if (!o->done)
                    counts[i].count++;
                if (o->hit && o->hitState == 8)
                {
                    FUN_43f370(o->f40);
                    o->done = 1;
                    o->f3f0 = 0x348;
                    e->score += g_6addc4 / (0.8f * (float)laps);
                    FUN_424940(0x1c6);
                    g_85b368[i].idx = -2;
                }
            }
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_508590, FUN_508590, (Ev_m3ak *))

struct Hook_511ee0
{
    char pad0[4];
    Race_m3ak *race;
    char pad8[0xc];
    float bonus;
    int big;
    int small;
    int timer;

    void FUN_521ae0(Ev_m3ak *);
    void FUN_511ee0(Ev_m3ak *);
};

void Hook_511ee0::FUN_511ee0(Ev_m3ak *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].idx >= 0)
        {
            Obj_m3ak *o = g_799b38[g_85b368[i].idx].obj;
            if (o->active && o->state == 8)
            {
                Data_m3ak *d = e->data;
                if (d->mode != 1 || race->FUN_4fae90())
                {
                    switch (o->kind)
                    {
                    case 0x39:
                        e->score += bonus;
                        small++;
                        race->f7590 = 1;
                        if (timer > 0xb4)
                        {
                            timer = 0;
                            race->FUN_521350(d->id, -1);
                        }
                        break;
                    case 0xa:
                        e->score += bonus;
                        big++;
                        race->f7590 = 1;
                        race->FUN_521350(d->id, -1);
                        break;
                    }
                }
                g_85b368[i].idx = -2;
            }
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_511ee0, FUN_511ee0, (Ev_m3ak *))
