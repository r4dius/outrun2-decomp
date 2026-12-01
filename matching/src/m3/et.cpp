// Game functions of the m3 share (batch et).
#include "matching.h"

struct Setup_m3et
{
    short w0[7];
    short first[7];
    short second[7];
    short rest[14];
};

struct Player_m3et
{
    int id;
    int side;
    char pad8[8];
    Setup_m3et setup;
    char pad56[0x5c - 0x56];
    int list;
    char pad60[4];
    short w64;
    short w66;
    char pad68[8];
    int base;
    int peak;
    int now;
    float rate;
    int span;
    int limit;
};

struct Car_m3et
{
    char pad0[8];
    int state;
    char padc[0x18];
    int grade;
    float score;
    char pad2c[8];
    int points;
    char pad38[8];
    int f40;
    char pad44[8];
    int f4c;
    int f50;
    int f54;
    Player_m3et *player;
};

struct Speedo_m3et
{
    char pad0[0x5c];
    char f5c[0x2ce];
    unsigned char count;
};

struct Entry_5212a0;

struct Race_m3et
{
    void FUN_521350(int, int);
    void FUN_4fc460(int);
    char pad0[0x80];
    Car_m3et *car;
    char pad84[0x19c - 0x84];
    int f19c;
    char pad1a0[0x758c - 0x1a0];
    int lost;
    int gained;
    char pad7594[0x7658 - 0x7594];
    int f7658;
    char pad765c[4];
    Speedo_m3et *speedo;
};

extern float g_6addc4;

Setup_m3et *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3et *);
void FUN_5212a0(int, char);
void FUN_424940(unsigned int);

struct Hook_512980
{
    char pad0[4];
    Race_m3et *race;
    int id;
    int cooldown;

    void FUN_521930();
    void FUN_512980();
};

// NONMATCHING: we keep 0 in esi for the whole function (the state 5 'f19c = 0' store tips the zero-register choice); the EXE pushes esi late and uses immediates
void Hook_512980::FUN_512980()
{
    FUN_521930();
    Race_m3et *r = race;
    if (!r)
        return;
    Car_m3et *car = r->car;
    if (!car)
        return;
    Player_m3et *p = car->player;
    if (!p)
        return;
    Speedo_m3et *sp = r->speedo;
    if (!sp || p->id != id)
        return;
    if (car->state == 1)
    {
        if (p->w64 != -1)
        {
            p->setup = *FUN_4f0030(sp->f5c, 0);
            int i;
            for (i = 0; i < 7; i++)
            {
                if (p->side == 1)
                {
                    if (p->w64 == -1)
                        p->setup.first[i] = 0xa0;
                    else
                        p->setup.first[i] = p->w64;
                }
                else
                {
                    if (p->w64 == -1)
                        p->setup.first[i] = 0xa5;
                    else
                        p->setup.first[i] = p->w64;
                }
                p->setup.second[i] = p->setup.first[i];
            }
            FUN_4ef870(&p->setup);
            race->f19c = 1;
            if (p->w66 == -1)
                race->FUN_4fc460(0x14);
            else
                race->FUN_4fc460(p->w66);
        }
        if (p->list)
            FUN_5212a0(p->list, 1);
        race->f7658 = 1;
    }
    else if (car->state == 3)
    {
        sp->count = 0;
        int v = race->speedo->count;
        p->base = v;
        p->now = v;
        p->peak = v;
        p->rate = g_6addc4 / (float)p->span;
        cooldown = 0;
    }
    if (car->state == 4)
    {
        int v = race->speedo->count;
        int old = p->peak;
        int d;
        p->now = v;
        if (v > old)
        {
            d = v - old;
            p->peak = v;
            if (p->side == 1 && !cooldown)
            {
                FUN_424940(0xd8);
                cooldown = 600;
            }
        }
        else if (v < old)
        {
            d = v - old;
            p->peak = v;
        }
        else
            d = 0;
        if (cooldown > 0)
            cooldown--;
        if (d > 0)
        {
            if (p->now - p->base <= p->limit)
                car->score += (float)d * p->rate;
            race->gained = 1;
            race->FUN_521350(p->id, -1);
        }
        else if (d < 0)
        {
            if (p->now - p->base >= 0)
                car->score += (float)d * p->rate;
            race->lost = 1;
        }
    }
    else if (car->state == 5)
    {
        race->f19c = 0;
        FUN_4ef870(0);
        if (car->grade == 6)
        {
            int bonus = 0;
            if (!car->f4c && !car->f54)
                bonus = 25;
            if (!car->f50 && !car->f40)
                bonus += 25;
            int diff = p->now - p->base;
            if (diff >= p->limit)
                car->points += bonus + 20;
            else
                car->points += bonus + (int)((float)(diff - p->span) / (float)(p->limit - p->span) * 20.0f);
        }
    }
}
KEEP_METHOD(void, Hook_512980, FUN_512980, ())
