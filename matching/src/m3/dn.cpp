// Game functions of the m3 share (hundred-and-eighteenth batch).
#include "matching.h"

struct Elem_522240
{
    float f0;
    int f4;
    int f8;
    int fc;
    int type;
    int idx;
    float f18;
    char pad1c[0x2c - 0x1c];

    Elem_522240();
};

struct Src_5219b0;

struct Event_m3dn
{
    int f0;
    int last;
    int f8;
    int fc;
    int type;
    int idx;
    float f18;
    char pad1c[0x2c - 0x1c];
};
extern Event_m3dn g_85b358[];
extern int g_85b350;

struct Vec3_m3dn
{
    float x, y, z;
};

struct Obj_m3dn
{
    char pad0[0x40];
    Vec3_m3dn pos;
    char pad4c[0x3f0 - 0x4c];
    int f3f0;
    char pad3f4[4];
    int hit;
    int state;
    int done;
};

struct Slot_m3dn_799b38
{
    Obj_m3dn *obj;
    char pad4[0x38];
};
extern Slot_m3dn_799b38 g_799b38[];
extern int g_5e5df0[];

struct Car_m3dn
{
    char pad0[0x64];
    short lap;
};

struct Race_m3dn
{
    char pad0[0x7660];
    Car_m3dn *car;
};

struct Ev_m3dn
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
    char padc[0x1c];
    float score;
};

short FUN_43f370(Vec3_m3dn *);
int FUN_44fe40();
void FUN_424940(int);

struct Hook_50ee60
{
    char pad0[4];
    Race_m3dn *race;
    char pad8[4];
    float rate;
    int started;

    void FUN_521ae0(Ev_m3dn *);
    void FUN_5219b0(Src_5219b0 *, int);
    void FUN_50ee60(Ev_m3dn *);
};

// NONMATCHING: EXE spills this into a stack slot at entry and reuses ebp for the car lap; ours spills the event pointer instead
void Hook_50ee60::FUN_50ee60(Ev_m3dn *e)
{
    Elem_522240 add;
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        Event_m3dn *it = &g_85b358[i];
        if (it->idx >= 0 && it->type == 8)
        {
            Obj_m3dn *o = g_799b38[it->idx].obj;
            if (o->done)
                continue;
            if (!started)
            {
                unsigned short lap = FUN_43f370(&o->pos);
                int car = race->car->lap;
                if (car > lap + 5)
                {
                    int mid = (e->w2 - e->w0) / 2 + e->w0;
                    if (car < mid - 10)
                    {
                        add.f4 = mid;
                        add.type = g_85b358[0].type;
                        add.idx = g_85b358[0].idx;
                        add.f18 = g_85b358[0].f18;
                        add.f8 = 0;
                        add.f0 = 0.5f;
                        add.fc = 0;
                        FUN_5219b0((Src_5219b0 *)&add, 0);
                        started = 1;
                    }
                }
            }
            if (e->kind < 5)
            {
                if (o->state == 8)
                {
                    FUN_424940(g_5e5df0[FUN_44fe40() % 7]);
                    unsigned short lap = FUN_43f370(&o->pos);
                    if (o->hit)
                        e->score += 4.0f;
                    else
                    {
                        e->score += (float)(lap - it->last) * rate;
                        it->last = lap;
                    }
                    continue;
                }
                if (e->kind != 4)
                    continue;
                unsigned short lap = FUN_43f370(&o->pos);
                if (o->done || lap <= e->w2)
                    continue;
                e->score += (float)(lap - it->last) * rate;
                it->last = lap;
            }
            o->done = 1;
            o->f3f0 = 0x348;
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_50ee60, FUN_50ee60, (Ev_m3dn *))
