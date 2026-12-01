// Game functions of the m3 share (hundred-and-seventh batch).
#include "matching.h"

struct Setup_m3ar
{
    short w0[7];
    short first[7];
    short second[7];
    short rest[14];
};

struct Entry_5212a0;

struct Info_m3dc
{
    int id;
    char pad4[0xc];
    Setup_m3ar setup;
    char pad56[0x5c - 0x56];
    Entry_5212a0 *list;
    char pad60[4];
    short laps;
    short count;
    char pad68[8];
    float total;
};

struct Ent_m3dc
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
    char padc[0x18];
    int f24;
    float f28;
    char pad2c[8];
    int f34;
    char pad38[0x14];
    int f4c;
    int f50;
    int f54;
    Info_m3dc *info;
    int f5c;
    int f60;
};

struct Car_m3dc
{
    char pad0[0x5c];
    char f5c[4];
};

struct Obj_m3dc
{
    char pad0[0x80];
    Ent_m3dc *ent;
    char pad84[0x19c - 0x84];
    int f19c;
    char pad1a0[0x758c - 0x1a0];
    int f758c;
    char pad7590[0x7658 - 0x7590];
    int f7658;
    char pad765c[4];
    Car_m3dc *car;
    int f7664;
    char pad7668[0x7690 - 0x7668];
    float f7690;
    float f7694;

    void FUN_4fc460(int);
    float FUN_4ff610(int, int);
};

extern float g_6addc4;
Setup_m3ar *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3ar *);
void FUN_5212a0(Entry_5212a0 *entries, char value);

struct Hook_512760
{
    int f0;
    Obj_m3dc *obj;
    int id;

    void FUN_521930();
    void FUN_512760();
};

// NONMATCHING: obj pointer lands in eax instead of ecx at the top, and VC turns bonus + (int)(x * 40) into a subtract of x * -40 where the EXE adds
void Hook_512760::FUN_512760()
{
    Ent_m3dc *e;
    Info_m3dc *info;
    float dt;
    int k;
    FUN_521930();
    if (!obj)
        return;
    e = obj->ent;
    if (!e)
        return;
    info = e->info;
    if (!info)
        return;
    if (!obj->car)
        return;
    if (info->id != id)
        return;
    dt = obj->f7690 - obj->f7694;
    k = e->kind;
    if (k == 1)
    {
        if (info->list)
            FUN_5212a0(info->list, 1);
        if (info->laps != -1)
        {
            info->setup = *FUN_4f0030(obj->car->f5c, 0);
            for (int j = 0; j < 7; j++)
            {
                if (info->laps == -1)
                    info->setup.first[j] = 0xb4;
                else
                    info->setup.first[j] = info->laps;
                info->setup.second[j] = info->setup.first[j];
            }
            FUN_4ef870(&info->setup);
            obj->f19c = 1;
            if (info->count == -1)
                obj->FUN_4fc460(0x14);
            else
                obj->FUN_4fc460(info->count);
        }
        obj->f7658 = 1;
    }
    else if (k == 4)
    {
        info->total += dt;
        e->f28 += g_6addc4 / ((float)(e->w2 - e->w0) * 0.9f) * dt;
        if (obj->f7664)
            obj->f758c = 1;
    }
    else if (k == 5)
    {
        obj->f7658 = 0;
        obj->f19c = 0;
        FUN_4ef870(0);
        if (e->f24 == 6)
        {
            int bonus = 0;
            if (!e->f50 && !e->f4c && !e->f54)
                bonus = 30;
            e->f34 += bonus + (int)(obj->FUN_4ff610(e->f5c, e->f60) * 40.0f);
        }
    }
}
KEEP_METHOD(void, Hook_512760, FUN_512760, ())
