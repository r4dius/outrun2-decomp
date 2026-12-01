// Game functions of the m3 share (hundred-and-twenty-second batch).
#include "matching.h"

struct Info_m3dr
{
    int id;
    char pad4[0x6c];
    float total;
    int started;
    int mode;
    int lap;
};

struct Ent_m3dr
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
    Info_m3dr *info;
    int f5c;
    int f60;
};

struct Car_m3dr
{
    char pad0[0x1c4];
    float speed;
};

struct Obj_m3dr
{
    char pad0[0x80];
    Ent_m3dr *ent;
    char pad84[0x39fc - 0x84];
    int f39fc;
    int f3a00;
    int f3a04;
    char pad3a08[0x7660 - 0x3a08];
    Car_m3dr *car;
    char pad7664[0x7690 - 0x7664];
    float f7690;
    float f7694;

    float FUN_4ff610(int, int);
    int FUN_4fae90();
    void FUN_521350(int, int);
    void setLap(int lap, int count)
    {
        f3a00 = lap;
        f3a04 = count;
    }
};
extern float g_6addc4;
void FUN_424940(int);

struct Zone_m3dr;
struct Pair_m3dr;

struct Race_5056b0
{
    int FUN_5056b0(Zone_m3dr *z, Pair_m3dr *table, int count, int *out);
};

struct Hook_5124f0
{
    int f0;
    Obj_m3dr *obj;
    int id;
    unsigned int ticks;

    void FUN_521930();
    void FUN_5124f0();
};

// NONMATCHING: lap timer add: EXE loads the total then reloads dt and adds; ours copies dt (movaps) and adds the total from memory
void Hook_5124f0::FUN_5124f0()
{
    Ent_m3dr *e;
    Info_m3dr *info;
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
    k = e->kind;
    dt = obj->f7690 - obj->f7694;
    if (k == 4)
    {
        int ok = 1;
        if (info->mode == 1 && !obj->FUN_4fae90())
            ok = 0;
        if (((Race_5056b0 *)obj)->FUN_5056b0((Zone_m3dr *)e, 0, 0, 0) && ok)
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
            unsigned int speed = (unsigned int)(obj->car->speed * 132.84302f);
            unsigned int n = ++ticks;
            if ((speed > 0xf0 && n % 100 == 0) || (speed > 0xc8 && n % 140 == 0) || (speed > 0x96 && n % 180 == 0))
                obj->FUN_521350(info->id, n % 5);
        }
    }
    else if (k == 5 && e->f24 == 6)
    {
        float r = (e->f28 - e->f2c - g_6addc4) / (g_6addc4 * 1.1111112f - g_6addc4);
        if (r > 1.0f)
            r = 1.0f;
        e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 40.0f) - (int)(r * -30.0f);
    }
}
KEEP_METHOD(void, Hook_5124f0, FUN_5124f0, ())
