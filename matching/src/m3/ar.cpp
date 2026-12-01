// Game functions from 0x4b99e0 upwards (forty-fourth batch).
#include "matching.h"
#include <stdlib.h>

struct Setup_m3ar
{
    short w0[7];
    short first[7];
    short second[7];
    short rest[14];
};

struct Data_m3ar
{
    char pad0[8];
    signed char b8;
    char pad9[7];
    Setup_m3ar setup;
    char pad56[0x5c - 0x56];
    int list;
    char pad60[4];
    short w64;
    short w66;
    char pad68[0x78 - 0x68];
    unsigned short w78;
    short w7a;
};

struct Ev_m3ar
{
    char pad0[0x58];
    Data_m3ar *data;
};

struct Car_m3ar
{
    char pad0[0x5c];
    char f5c[4];
};

struct Race_m3ar
{
    char pad0[0x19c];
    int f19c;
    char pad1a0[0x7644 - 0x1a0];
    int f7644;
    char pad7648[0x7660 - 0x7648];
    Car_m3ar *car;

    void FUN_4fc460(int);
};
Setup_m3ar *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3ar *);


struct Mode_50e870
{
    char pad0[4];
    Race_m3ar *race;
    char pad8[0x8a4 - 8];
    int slots[7];
    char pick;
    char b8c1;
    char pad8c2[6];
    unsigned char count;

    void FUN_50da00(int, int);
    void FUN_50e870(Ev_m3ar *);
};

void Mode_50e870::FUN_50e870(Ev_m3ar *e)
{
    Data_m3ar *d = e->data;
    int i;
    int r = rand() % count;
    d->w78 = d->b8;
    d->w7a = 0;
    b8c1 = 0;
    pick = r;
    for (i = 0; i < count; i++)
        slots[i] = -1;
    if (d->list)
        FUN_50da00(d->list, d->w78 + 3);
    d->setup = *FUN_4f0030(race->car->f5c, 0);
    for (i = 0; i < 7; i++)
    {
        if (d->w64 == -1)
            d->setup.first[i] = 0x104;
        else
            d->setup.first[i] = d->w64;
        d->setup.second[i] = d->setup.first[i];
    }
    FUN_4ef870(&d->setup);
    race->f19c = 1;
    if (d->w66 == -1)
        race->FUN_4fc460(0x14);
    else
        race->FUN_4fc460(d->w66);
    race->f7644 = 1;
}
KEEP_METHOD(void, Mode_50e870, FUN_50e870, (Ev_m3ar *))
