// Game functions of the m3 share (batch eq).
#include "matching.h"

struct Player_m3eq
{
    int id;
    char pad4[0x6c];
    int ticks;
    int boosting;
};

struct Car_m3eq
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
    Player_m3eq *player;
    float a;
    float b;
};

struct Speedo_m3eq
{
    char pad0[0x1c4];
    float speed;
};

struct Race_m3eq
{
    int FUN_4fae90();
    void FUN_521350(int, int);
    float FUN_4ff610(float, float);
    char pad0[0x80];
    Car_m3eq *car;
    char pad84[0x7660 - 0x84];
    Speedo_m3eq *speedo;
    char pad7664[0x2c];
    float now;
    float last;
};

extern float g_6addc4;

void FUN_45bd30(int, int, int);
void FUN_487d90(int, int);
void FUN_487dd0(int);

struct Hook_512cc0
{
    char pad0[4];
    Race_m3eq *race;
    int id;

    void FUN_521930();
    void FUN_512cc0();
};

void Hook_512cc0::FUN_512cc0()
{
    FUN_521930();
    Race_m3eq *r = race;
    if (!r)
        return;
    Car_m3eq *car = r->car;
    if (!car || !r->speedo)
        return;
    Player_m3eq *p = car->player;
    if (!p || p->id != id)
        return;
    float dt = race->now - race->last;
    if (car->state == 3)
        return;
    if (car->state == 4)
    {
        if (r->FUN_4fae90())
        {
            if (!p->boosting)
            {
                p->boosting = 1;
                FUN_45bd30(0xc6, 0x3c, 0);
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
        }
        else if (p->boosting)
        {
            p->boosting = 0;
            FUN_487dd0(1);
        }
        float rate = g_6addc4 / ((float)(car->end - car->start) * 0.9f);
        if (p->boosting)
        {
            unsigned int kmh = (unsigned int)(race->speedo->speed * 132.843017578125f);
            int n = ++p->ticks;
            if ((kmh > 240 && n % 100 == 0) || (kmh > 200 && n % 140 == 0) || (kmh > 150 && n % 180 == 0))
                race->FUN_521350(p->id, n % 5);
            car->score += rate * dt;
        }
    }
    else if (car->state == 5 && car->grade == 6)
    {
        float t = (car->score - car->bonus - g_6addc4) / (g_6addc4 * 1.1764705181121826f - g_6addc4);
        if (t > 1.0f)
            t = 1.0f;
        car->points += (int)(r->FUN_4ff610(car->a, car->b) * 40.0f) - (int)(t * -30.0f);
    }
}
KEEP_METHOD(void, Hook_512cc0, FUN_512cc0, ())
