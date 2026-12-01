// Game functions of the m3 share (ninety-fifth batch).
#include "matching.h"

struct Info_m3cq
{
    int id;
    char pad4[0x6c];
    float total;
    int started;
    int mode;
    int lap;
};

struct Ent_m3cq
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
    char padc[0x18];
    int f24;
    float f28;
    float f2c;
    char pad30[4];
    int f34;
    char pad38[0x20];
    Info_m3cq *info;
    int f5c;
    int f60;
};

struct Car_m3cq
{
    char pad0[0x1058];
    int f1058;
};

struct Obj_m3cq
{
    char pad0[0x80];
    Ent_m3cq *ent;
    char pad84[0x39fc - 0x84];
    int f39fc;
    int f3a00;
    int f3a04;
    char pad3a08[0x7660 - 0x3a08];
    Car_m3cq *car;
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

struct Hook_5094c0
{
    virtual void v0();
    virtual void v1();
    Obj_m3cq *obj;
    int id;
    int fc;

    void FUN_521930();
    void FUN_508fa0(int);
    void FUN_509010(Ent_m3cq *);
    void FUN_509340(Ent_m3cq *);
    void FUN_5094c0();
};

// NONMATCHING: lap timer add: EXE adds the stored total into the dt register (addss xmm0,[mem]), ours reloads the total into xmm1 first
void Hook_5094c0::FUN_5094c0()
{
    Ent_m3cq *e;
    Info_m3cq *info;
    Car_m3cq *car;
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
    car = obj->car;
    if (info->mode == 1)
        FUN_509340(e);
    k = e->kind;
    if (k == 1)
    {
        v1();
        if (!info->mode)
        {
            FUN_508fa0(info->lap);
            obj->setLap(info->lap, fc);
        }
    }
    else if (k == 4)
    {
        if (!info->started)
        {
            info->total = 0.0f;
            info->started = 1;
        }
        info->total = dt + info->total;
        if (!info->mode)
            FUN_509010(e);
    }
    else if (k == 5)
    {
        car->f1058 = 0;
        FUN_424940(0x81bc);
        obj->f39fc = 0;
        if (e->f24 == 6)
        {
            dt = (e->f28 - e->f2c - g_6addc4) / (g_6addc4 * 1.1111112f - g_6addc4);
            if (dt > 1.0f)
                dt = 1.0f;
            e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 40.0f) - (int)(dt * -30.0f);
        }
    }
}
KEEP_METHOD(void, Hook_5094c0, FUN_5094c0, ())
