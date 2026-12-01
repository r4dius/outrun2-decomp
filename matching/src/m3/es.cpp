// Game functions of the m3 share (batch es).
#include "matching.h"
#include <stdlib.h>

struct Player_m3es
{
    int id;
    char pad4[0x6c];
    int ticks;
    int timer;
    int boosting;
    int heat;
};

struct Car_m3es
{
    short start;
    short end;
    char pad4[4];
    int state;
    char padc[0x18];
    int grade;
    float score;
    float bonus;
    char pad30[4];
    int points;
    char pad38[0x20];
    Player_m3es *player;
    float a;
    float b;
};

struct Speedo_m3es
{
    char pad0[0x1f8];
    float limit;
};

struct Race_m3es
{
    void FUN_521350(int, int);
    float FUN_4ff610(float, float);
    void FUN_4fe6c0(int, int, float, int, int);
    void FUN_4fe8e0(int);
    char pad0[0x80];
    Car_m3es *car;
    char pad84[0x7660 - 0x84];
    Speedo_m3es *speedo;
    char pad7664[0x2c];
    float now;
    float last;
};

extern float g_6addc4;

void FUN_45bd30(int, int, int);
void FUN_487d90(int, int);
void FUN_487dd0(int);

struct Hook_512f80
{
    char pad0[4];
    Race_m3es *race;
    int id;

    void FUN_521930();
    void FUN_512f80();
};

void Hook_512f80::FUN_512f80()
{
    FUN_521930();
    Race_m3es *r = race;
    if (!r)
        return;
    Car_m3es *car = r->car;
    if (!car)
        return;
    Player_m3es *p = car->player;
    if (!p)
        return;
    Speedo_m3es *sp = r->speedo;
    if (!sp || p->id != id)
        return;
    float dt = race->now - race->last;
    if (car->state == 1)
    {
        int heat = p->heat;
        if ((float)heat > sp->limit)
            r->FUN_4fe6c0(heat, 0, 0.25f, 1, 3);
        else
            r->FUN_4fe6c0(heat, 0, 0.25f, 1, 4);
    }
    else if (car->state == 2 || car->state == 3)
    {
        if ((float)p->heat > sp->limit)
            r->FUN_4fe8e0(3);
        else
            r->FUN_4fe8e0(4);
    }
    else if (car->state == 4)
    {
        if ((float)p->heat > sp->limit)
        {
            if (p->boosting)
            {
                r->FUN_4fe8e0(3);
                p->boosting = 0;
                p->timer = 0;
                FUN_487dd0(1);
            }
            if (p->timer - 60 == 0)
                FUN_45bd30(0xf1, 0x3c, 10);
            p->timer++;
        }
        else if (!p->boosting)
        {
            r->FUN_4fe8e0(4);
            p->boosting = 1;
            FUN_45bd30(0xf0, 0x3c, 0xb);
            switch (car->grade)
            {
            case 0:
            case 1:
                FUN_487d90(1, 0);
                break;
            case 2:
            case 3:
                FUN_487d90(1, 5);
                break;
            case 4:
                FUN_487d90(1, 3);
                break;
            default:
                FUN_487d90(1, 4);
                break;
            }
        }
        if (p->boosting)
        {
            car->score += g_6addc4 / ((float)(car->end - car->start) * 0.99f) * dt;
            if (++p->ticks % 111 == 0)
                race->FUN_521350(p->id, rand() % 5);
        }
    }
    else if (car->state == 5 && car->grade == 6)
    {
        float t = (car->score - car->bonus - g_6addc4) / (g_6addc4 * 1.0101009607315063f - g_6addc4);
        if (t > 1.0f)
            t = 1.0f;
        car->points += (int)(r->FUN_4ff610(car->a, car->b) * 40.0f) - (int)(t * -30.0f);
    }
}
KEEP_METHOD(void, Hook_512f80, FUN_512f80, ())
