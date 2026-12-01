// Game functions of the m3 share (batch fo).
#include "matching.h"
#include <stdlib.h>

struct Player_m3fo
{
    int id;
    char pad4[0x58];
    int list;
    char pad60[0x10];
    float total;
    int active;
    char pad78[4];
    float scale;
};

struct Car_m3fo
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
    Player_m3fo *player;
    float a;
    float b;
};

struct Speedo_m3fo
{
    char pad0[0x162];
    short steer;
    char pad164[0x60];
    float speed;
    char pad1c8[0xca0];
    float grip;
    char pade6c[8];
    int target;
};

struct Obj_m3fo
{
    int f0;
    unsigned int flags;
};

struct Slot_m3fo
{
    Obj_m3fo *obj;
    char pad4[0x38];
};

struct Race_m3fo
{
    void FUN_521350(int, int);
    float FUN_4ff610(float, float);
    char pad0[0x80];
    Car_m3fo *car;
    char pad84[0x7644 - 0x84];
    int f7644;
    int target;
    char pad764c[0xc];
    int f7658;
    char pad765c[4];
    Speedo_m3fo *speedo;
    char pad7664[0x2c];
    float now;
    float last;
};

extern float g_6addc4;
extern unsigned short g_8572bc;
extern unsigned short g_5e5fb4[];
extern unsigned char g_79fb48[];
extern Slot_m3fo g_799b38[];

void FUN_5212a0(unsigned int, char);
void FUN_45bd30(unsigned int, int, int);
void FUN_4ef870(unsigned int);

struct Hook_510630
{
    char pad0[4];
    Race_m3fo *race;
    int id;
    unsigned int ticks;

    void FUN_521930();
    void FUN_510630();
};

// NONMATCHING: only the timer add differs: the EXE copies dt (movaps) and adds the stored total from memory; ours loads the total and adds dt
void Hook_510630::FUN_510630()
{
    FUN_521930();
    Race_m3fo *r = race;
    if (!r)
        return;
    Car_m3fo *car = r->car;
    if (!car)
        return;
    Player_m3fo *p = car->player;
    if (!p)
        return;
    Speedo_m3fo *sp = r->speedo;
    if (!sp || p->id != id)
        return;
    float scale = p->scale * 0.01f;
    float dt = r->now - r->last;
    if (car->state == 1)
    {
        r->f7644 = 1;
        race->target = 0x19a;
        race->f7658 = 1;
        if (p->list)
            FUN_5212a0(p->list, 1);
        race->f7658 = 1;
        ticks = 0;
    }
    else if (car->state == 4)
    {
        int old = r->target;
        if (sp->grip > 0.18f && sp->steer > -1500 && sp->steer < 1500)
        {
            if (!p->active)
            {
                p->total = 0.0f;
                p->active = 1;
            }
        }
        else if (p->active)
        {
            p->total = 0.0f;
            p->active = 0;
            race->target = 0x19a;
        }
        p->total += dt;
        float rate = g_6addc4 / ((float)(car->end - car->start) * scale);
        ticks++;
        if (p->active)
        {
            car->score += rate * dt;
            race->target = race->speedo->target;
            unsigned int kmh = (unsigned int)(race->speedo->speed * 132.843017578125f);
            if ((kmh > 240 && ticks % 120 == 0) || (kmh > 200 && ticks % 180 == 0) || (kmh > 150 && ticks % 220 == 0))
            {
                ticks = 0;
                if (rand() % 4)
                    race->FUN_521350(id, -1);
                else
                {
                    g_8572bc++;
                    FUN_45bd30(g_5e5fb4[g_8572bc % 2], 0x3c, 9);
                }
            }
        }
        int cur = race->target;
        if (old != 0x19a && old != cur && (g_79fb48[old] & 3))
            g_799b38[old].obj->flags &= ~0x08000000;
        if (cur != 0x19a && (g_79fb48[cur] & 3))
        {
            Obj_m3fo *o = g_799b38[cur].obj;
            o->flags = (o->flags & ~0x20000000) | 0x58000000;
        }
    }
    else if (car->state == 5)
    {
        r->f7658 = 0;
        int cur = race->target;
        if (cur != 0x19a && (g_79fb48[cur] & 3))
            g_799b38[cur].obj->flags &= ~0x08000000;
        race->f7658 = 0;
        FUN_4ef870(0);
        race->target = 0x19a;
        if (car->grade == 6)
        {
            float t = (car->score - car->bonus - g_6addc4) / (g_6addc4 / scale - g_6addc4);
            if (t > 1.0f)
                t = 1.0f;
            car->points += (int)(race->FUN_4ff610(car->a, car->b) * 40.0f) - (int)(t * -30.0f);
        }
    }
}
KEEP_METHOD(void, Hook_510630, FUN_510630, ())
