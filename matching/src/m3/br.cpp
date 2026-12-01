// Game functions from 0x4b99e0 upwards (seventieth batch).
#include "matching.h"
#include <math.h>

struct Lap_m3br
{
    int start;
    int end;
    float startFrac;
    float endFrac;
    int flag;
    int pad14;
};
extern Lap_m3br g_854d20[];

struct Car_m3br
{
    char pad0[0x64];
    short lap;
    char pad66[0x270 - 0x66];
    float f270;
    float f274;
};

struct Race_m3br
{
    char pad0[0x7660];
    Car_m3br *car;
};

struct Ev_m3br
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
};
int FUN_4536c0(int);
float FUN_4a6cf0(Car_m3br *);

struct Hook_509340
{
    int f0;
    Race_m3br *race;
    char pad8[4];
    int count;
    int done;
    char pad14[4];
    int timing;

    void FUN_508b00();
    void FUN_509340(Ev_m3br *);
};

void Hook_509340::FUN_509340(Ev_m3br *e)
{
    if (e->kind == 4)
    {
        Car_m3br *car = race->car;
        switch (timing)
        {
        case 1:
            if (!FUN_4536c0(0x10))
            {
                timing = 0;
                float t = FUN_4a6cf0(car) - e->w0;
                g_854d20[count].end = (int)t;
                g_854d20[count].endFrac = t - g_854d20[count].end;
                count++;
            }
            break;
        case 0:
            if (FUN_4536c0(0x10))
            {
                timing = 1;
                float t = FUN_4a6cf0(car) - e->w0;
                g_854d20[count].start = (int)t;
                g_854d20[count].startFrac = t - g_854d20[count].start;
                g_854d20[count].flag = 0;
            }
            break;
        }
        return;
    }
    if (e->kind >= 7 && !done)
    {
        if (timing == 1)
        {
            Car_m3br *car = race->car;
            int lap = car->lap - e->w0;
            timing = 0;
            g_854d20[count].end = lap;
            g_854d20[count].endFrac = fabsf(car->f274) / (car->f270 - car->f274);
            count++;
        }
        FUN_508b00();
        done = 1;
    }
}
KEEP_METHOD(void, Hook_509340, FUN_509340, (Ev_m3br *))
