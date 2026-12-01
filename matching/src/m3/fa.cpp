// Game functions of the m3 share (batch ez).
#include "matching.h"
#include <stdlib.h>

struct Player_m3ez
{
    int id;
    int kind;
};

struct Car_m3ez
{
    char pad0[8];
    int state;
    char padc[0x4c];
    Player_m3ez *player;
};

struct Race_m3ez
{
    char pad0[0x80];
    Car_m3ez *car;
    char pad84[0x19c - 0x84];
    int f19c;
    char pad1a0[0x7660 - 0x1a0];
    void *speedo;
};

extern unsigned int g_8572b0;
extern unsigned int g_8572ac;
extern unsigned int g_8572a8;
extern int g_5e5da4[];
extern int g_5e5db0[];
extern int g_5e5dbc[];

void FUN_45bd30(int, int, int);
void FUN_45bcc0();
void FUN_4ef870(int);

struct Hook_50e9f0
{
    virtual void v0();
    virtual void v1();

    Race_m3ez *race;
    int id;
    char padc[0x1204 - 0xc];
    int ticks;

    void FUN_521930();
    void FUN_50e140(Car_m3ez *);
    void FUN_50c5c0(Car_m3ez *);
    void FUN_50c800(Car_m3ez *);
    void FUN_50cac0(Car_m3ez *);
    void FUN_50cd40(Car_m3ez *);
    void FUN_50e560(Car_m3ez *);
    void FUN_50d150(Car_m3ez *);
    void FUN_50e870(Car_m3ez *);
    void FUN_50c720(Car_m3ez *);
    void FUN_50c9b0(Car_m3ez *);
    void FUN_50cc20(Car_m3ez *);
    void FUN_50cf90(Car_m3ez *);
    void FUN_50d070(Car_m3ez *);
    void FUN_50d1c0(Car_m3ez *);
    void FUN_50d4b0(Car_m3ez *);
    void FUN_50e9f0();
};

void Hook_50e9f0::FUN_50e9f0()
{
    FUN_521930();
    Race_m3ez *r = race;
    if (!r)
        return;
    Car_m3ez *car = r->car;
    if (!car || !car->player || !r->speedo || car->player->id != id)
        return;
    int st = car->state;
    if (st == 1)
    {
        v1();
        FUN_50e140(car);
        switch (car->player->kind)
        {
        case 0:
            FUN_50c5c0(car);
            break;
        case 1:
            FUN_50c800(car);
            break;
        case 2:
            FUN_50cac0(car);
            break;
        case 3:
            FUN_50cd40(car);
            break;
        case 4:
            FUN_50e560(car);
            break;
        case 5:
            FUN_50d150(car);
            break;
        case 6:
            FUN_50e870(car);
            break;
        }
    }
    else if (st >= 4 && st < 7)
    {
        if (!(g_8572b0 & 1))
        {
            g_8572b0 |= 1;
            g_8572ac = rand();
        }
        if (!(g_8572b0 & 2))
        {
            g_8572b0 |= 2;
            g_8572a8 = rand();
        }
        int play = ++g_8572a8 % 600 == 0;
        switch (car->player->kind)
        {
        case 0:
            FUN_50c720(car);
            if (play)
                FUN_45bd30(g_5e5dbc[++g_8572ac & 1], 0x3c, 0);
            break;
        case 1:
            FUN_50c9b0(car);
            if (play)
                FUN_45bd30(g_5e5dbc[++g_8572ac & 1], 0x3c, 0);
            break;
        case 2:
            FUN_50cc20(car);
            if (play)
                FUN_45bd30(g_5e5db0[++g_8572ac % 3], 0x3c, 0);
            break;
        case 3:
            FUN_50cf90(car);
            if (play)
                FUN_45bd30(g_5e5da4[++g_8572ac % 3], 0x3c, 0);
            break;
        case 4:
            FUN_50d070(car);
            if (play)
                FUN_45bd30(g_5e5da4[++g_8572ac % 3], 0x3c, 0);
            break;
        case 5:
            FUN_50d1c0(car);
            if (play)
                FUN_45bd30(g_5e5da4[++g_8572ac % 3], 0x3c, 0);
            break;
        case 6:
            FUN_50d4b0(car);
            if (play)
                FUN_45bd30(g_5e5da4[++g_8572ac % 3], 0x3c, 0);
            break;
        }
    }
    else if (st == 5)
        FUN_45bcc0();
    else if (st == 7)
    {
        r->f19c = 0;
        FUN_4ef870(0);
    }
    if (car->state >= 2 && car->state < 7)
    {
        if (++ticks > 30)
            ticks = 0;
    }
}
KEEP_METHOD(void, Hook_50e9f0, FUN_50e9f0, ())
