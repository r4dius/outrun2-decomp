// Game functions of the m3 share (seventy-fifth batch).
#include "matching.h"

struct Car_m3bw
{
    char pad0[0x64];
    short lap;
};

struct Race_m3bw
{
    char pad0[0x7590];
    int f7590;
    char pad7594[0x7660 - 0x7594];
    Car_m3bw *car;
};

struct Data_m3bw
{
    char pad0[0x72];
    short groups;
    char pad74[2];
    short won;
};

struct Ev_m3bw
{
    char pad0[8];
    int kind;
    char padc[0x1c];
    float score;
    char pad2c[0x58 - 0x2c];
    Data_m3bw *data;
};

struct Group_m3bw
{
    char pad0[0x24];
    unsigned char count;
    char pad25[7];
};

struct Slot_m3bw
{
    int active;
    unsigned char pick;
    char pad5[7];
    unsigned char total;
    char padd;
    short lap;
    char pad10[0x1c];
};
extern float g_6addc4;
void FUN_428320(int, int, int);

struct Mode_50c720
{
    int f0;
    Race_m3bw *race;
    char pad8[4];
    Group_m3bw groups[0x31];
    char pad[0x8bc - 0xc - 0x31 * 0x2c];
    Slot_m3bw slots[0x31];

    int FUN_50bfd0(int, int);
    void FUN_50c720(Ev_m3bw *);
    void FUN_50cf90(Ev_m3bw *);
    void FUN_50d070(Ev_m3bw *);
};

// NONMATCHING: slot pointer biased by +4 in our build
void Mode_50c720::FUN_50c720(Ev_m3bw *e)
{
    if (e->kind != 4)
        return;
    Car_m3bw *car = race->car;
    Data_m3bw *d = e->data;
    int i = 0;
    if (d->groups > 0)
    {
        do
        {
            if (slots[i].active && car->lap >= slots[i].lap)
            {
                if (FUN_50bfd0(slots[i].total / groups[i].count, slots[i].pick))
                {
                    e->score += g_6addc4 * 1.1f / (float)d->groups;
                    race->f7590 = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                slots[i].active = 0;
            }
            i++;
        } while (i < d->groups);
    }
}
KEEP_METHOD(void, Mode_50c720, FUN_50c720, (Ev_m3bw *))

void Mode_50c720::FUN_50cf90(Ev_m3bw *e)
{
    if (e->kind != 4)
        return;
    Car_m3bw *car = race->car;
    Data_m3bw *d = e->data;
    int i = 0;
    if (d->groups > 0)
    {
        Slot_m3bw *sl = slots;
        do
        {
            if (sl->active && car->lap >= sl->lap)
            {
                if (FUN_50bfd0(sl->total, sl->pick))
                {
                    e->score += g_6addc4 * 1.1f / (float)d->groups;
                    race->f7590 = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                sl->active = 0;
            }
            i++;
            sl++;
        } while (i < d->groups);
    }
}
KEEP_METHOD(void, Mode_50c720, FUN_50cf90, (Ev_m3bw *))

void Mode_50c720::FUN_50d070(Ev_m3bw *e)
{
    if (e->kind != 4)
        return;
    Car_m3bw *car = race->car;
    Data_m3bw *d = e->data;
    int i = 0;
    if (d->groups > 0)
    {
        Slot_m3bw *sl = slots;
        do
        {
            if (sl->active && car->lap >= sl->lap)
            {
                if (FUN_50bfd0(sl->total, sl->pick))
                {
                    e->score += g_6addc4 * 1.1f / (float)d->groups;
                    race->f7590 = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                sl->active = 0;
                d->won++;
            }
            i++;
            sl++;
        } while (i < d->groups);
    }
}
KEEP_METHOD(void, Mode_50c720, FUN_50d070, (Ev_m3bw *))
