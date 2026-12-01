// Game functions from 0x4b99e0 upwards (seventy-first batch).
#include "matching.h"
#include <stdlib.h>

struct Vec3_m3bs
{
    float x;
    float y;
    float z;
};

struct Car_m3bs
{
    char pad0[0x11];
    char model;
    char pad12[2];
    char f14[0x18];
    short pitch;
    short yaw;
    short roll;
    char pad32[0x2e8 - 0x32];
    float heading;
    char pad2ec[0x338 - 0x2ec];
    char box[4];
};

struct Race_m3bs
{
    char pad0[0x7590];
    int f7590;
    char pad7594[0x7660 - 0x7594];
    Car_m3bs *car;
};

struct Item_m3bs
{
    int a;
    int b;
    Vec3_m3bs p0;
    Vec3_m3bs p1;
    char pad24[0x38 - 0x24];
};

struct Data_m3bs
{
    char pad0[0x70];
    int hits;
    int total;
};

struct Ev_m3bs
{
    char pad0[0x28];
    float score;
    char pad2c[0x58 - 0x2c];
    Data_m3bs *data;
};
extern float g_6addc4;
void FUN_409f30();
void FUN_40a010();
void FUN_40a410(float);
void FUN_40a440(float);
void FUN_40a3e0(float);
void FUN_40a310(void *);
void FUN_40a7d0(Vec3_m3bs *, Vec3_m3bs *);
int FUN_4f6bd0(Vec3_m3bs *, void *);
void FUN_487d60(int, int);
float __fastcall FUN_4493a0(int);

struct Hook_509fa0
{
    int f0;
    Race_m3bs *race;
    char pad8[4];
    Item_m3bs items[20];

    void FUN_509d80(int, int);
    void FUN_509fa0(Ev_m3bs *);
};

// NONMATCHING: EXE keeps 0x19a in eax for both compares and swaps this/counter registers
void Hook_509fa0::FUN_509fa0(Ev_m3bs *e)
{
    Car_m3bs *car = race->car;
    int i;
    Vec3_m3bs a;
    Vec3_m3bs b;
    FUN_409f30();
    FUN_40a410(0.0f - car->heading);
    FUN_40a440(-(FUN_4493a0(car->roll) * (3.14159265f / 32768.0f)));
    FUN_40a3e0(-(FUN_4493a0(car->pitch) * (3.14159265f / 32768.0f)));
    FUN_40a410(-(FUN_4493a0(car->yaw) * (3.14159265f / 32768.0f)));
    FUN_40a310(car->f14);
    for (i = 0; i < 20; i++)
    {
        int kind = items[i].a;
        if (kind != 0x19a && items[i].b != 0x19a)
        {
            FUN_40a7d0(&a, &items[i].p0);
            FUN_40a7d0(&b, &items[i].p1);
            if (FUN_4f6bd0(&a, car->box))
            {
                FUN_509d80(i, 1);
                if (car->model == 9)
                    FUN_487d60(1, 0x6003d);
                else if ((float)rand() * (1.0f / 32767.0f) >= 0.5f)
                    FUN_487d60(1, 0x6003e);
                else
                    FUN_487d60(1, 0x6003f);
                Data_m3bs *d = e->data;
                d->hits++;
                e->score += g_6addc4 / (float)d->total;
                race->f7590 = 1;
            }
        }
    }
    FUN_40a010();
}
KEEP_METHOD(void, Hook_509fa0, FUN_509fa0, (Ev_m3bs *))
