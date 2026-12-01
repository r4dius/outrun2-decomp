// Game functions of the m3 share (hundred-and-twentieth batch).
#include "matching.h"

struct Info_m3dp
{
    int id;
    char pad4[0x6c];
    float total;
    int started;
    int mode;
    int lap;
};

struct Ent_m3dp
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
    int state;
    char pad10[0x14];
    int f24;
    float f28;
    float f2c;
    char pad30[4];
    int f34;
    char pad38[0x20];
    Info_m3dp *info;
    int f5c;
    int f60;
};

struct Car_m3dp
{
    char pad0[0x1058];
    int f1058;
};

struct Obj_m3dp
{
    char pad0[0x80];
    Ent_m3dp *ent;
    char pad84[0x39fc - 0x84];
    int f39fc;
    int f3a00;
    int f3a04;
    char pad3a08[0x7660 - 0x3a08];
    Car_m3dp *car;
    char pad7664[0x7690 - 0x7664];
    float f7690;
    float f7694;

    float FUN_4ff610(int, int);
    void setLap(int lap, int count)
    {
        f3a00 = lap;
        f3a04 = count;
    }
};
extern float g_6addc4;
void FUN_424940(int);

struct Zone_m3dp;
struct Pair_m3dp;

struct Race_5056b0
{
    int FUN_5056b0(Zone_m3dp *z, Pair_m3dp *table, int count, int *out);
};

struct Hook_50bcb0
{
    virtual void v0();
    virtual void v1();
    Obj_m3dp *obj;
    int id;
    int fc;

    void FUN_521930();
    void FUN_50bad0(int);
    void FUN_50bb30(Ent_m3dp *);
    void FUN_50bcb0();
};

void Hook_50bcb0::FUN_50bcb0()
{
    Ent_m3dp *e;
    Info_m3dp *info;
    float dt;
    int k;
    FUN_521930();
    if (!obj)
        return;
    e = obj->ent;
    if (!e)
        return;
    if (!obj->car)
        return;
    info = e->info;
    if (!info || info->id != id)
        return;
    dt = obj->f7690 - obj->f7694;
    if (info->mode == 1)
        FUN_50bb30(e);
    k = e->kind;
    if (k == 1)
    {
        v1();
        if (!info->mode)
        {
            e->state = 7;
            FUN_50bad0(info->lap);
            obj->f39fc = info->lap;
        }
    }
    else if (k == 4)
    {
        float out = 0.0f;
        if (((Race_5056b0 *)obj)->FUN_5056b0((Zone_m3dp *)e, (Pair_m3dp *)info->lap, fc, (int *)&out))
        {
            if (!info->started)
            {
                info->started = 1;
                info->total = 0.0f;
            }
        }
        else if (info->started)
        {
            info->started = 0;
            info->total = 0.0f;
        }
        info->total += dt;
        if (info->started)
        {
            e->f28 += g_6addc4 / ((float)(e->w2 - e->w0) * 0.9f) * dt;
            e->state = 5;
        }
        else
            e->state = 7;
    }
    else if (k == 5)
    {
        obj->f39fc = 0;
        if (e->f24 == 6)
        {
            float r = (e->f28 - e->f2c - g_6addc4) / (g_6addc4 * 1.1111112f - g_6addc4);
            if (r > 1.0f)
                r = 1.0f;
            e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 40.0f) - (int)(r * -30.0f);
        }
    }
}
KEEP_METHOD(void, Hook_50bcb0, FUN_50bcb0, ())
