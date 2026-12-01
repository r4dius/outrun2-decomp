// Game functions of the m3 share (batch fu).
#include "matching.h"

struct Sprite_m3fu
{
    void FUN_465250();
    char pad[0xa0];
};

struct Player_m3fu
{
    int kind;
    int sub;
    char pad8[0x54];
    int list;
    int mode;
    char pad64[4];
    int f68;
    int f6c;
};

struct Car_m3fu
{
    short start;
    short end;
    int prev;
    int state;
    char padc[0x18];
    int f24;
    char pad28[0x30];
    Player_m3fu *player;
    float best;
    int last;
    float avg;
    float sum;
    float time;
    int laps;
};

struct Speedo_m3fu
{
    char pad0[0x5c];
    int finished;
    char pad60[4];
    short dist;
    char pad66[0x192];
    float speed;
};

struct Group_m3fu
{
    char pad0[8];
    int count;
    char padc[0x68];
};

void FUN_4ef870(int);
void FUN_521270(int, char);

struct Race_505850
{
    char pad0[0x8c];
    int f8c;
    char pad90[0x70];
    int sel[0x1b];
    int lap;
    char pad170[0x14];
    float dt;
    char pad188[0xc];
    int f194;
    int f198;
    int f19c;
    char pad1a0[0x3a08 - 0x1a0];
    int f3a08;
    float f3a0c;
    float f3a10;
    Group_m3fu groups[0x42];
    char pad57fc[0x6188 - 0x57fc];
    Sprite_m3fu marks[12];
    char pad6908[0x7588 - 0x6908];
    unsigned char ticks;
    char pad7589[0x759c - 0x7589];
    int f759c;
    char pad75a0[0x75ec - 0x75a0];
    int f75ec;
    char pad75f0[0x7630 - 0x75f0];
    int f7630;
    char pad7634[0x10];
    int f7644;
    char pad7648[8];
    int f7650;
    char pad7654[0xc];
    Speedo_m3fu *speedo;
    char pad7664[0xc];
    float f7670;

    void FUN_4fc9a0(Player_m3fu *);
    void FUN_521420(Player_m3fu *);
    void FUN_4fb020();
    void FUN_4fbb80();
    void FUN_4fbfc0(int, int);
    void FUN_4fcd40();
    void FUN_4fe760();
    void FUN_4fc0b0();
    void FUN_4fc240();
    void FUN_5217c0();
    void FUN_4fd690(Car_m3fu *);
    int FUN_4ffe10(Car_m3fu *);
    int FUN_4ff170(Car_m3fu *);
    void FUN_4ffc40(Car_m3fu *);
    void FUN_4fd4e0(int, int);
    void FUN_4fd490();
    void FUN_4fc830(int);
    void FUN_5217e0(int, int);
    void FUN_521890(int);
    void FUN_4fc310();
    void FUN_505850(Car_m3fu *car);
};

// NONMATCHING: only the past-the-end state chain differs: the EXE keeps 'if 4 -> 5 else if 5 -> 6 else 7' as compare/jump blocks; our if/else becomes setne and our switch merges the two 'state = 5' blocks
void Race_505850::FUN_505850(Car_m3fu *car)
{
    Speedo_m3fu *sp = speedo;
    car->prev = car->state;
    if (!car->player)
        return;
    if (sp->finished)
    {
        if (car->state == 1 || car->state == 2)
            car->state = 3;
        else if (car->state == 3)
            car->state = 4;
        else if (car->state == 4)
            car->state = 5;
        else
            if (car->state == 5)
                car->state = 6;
            else
                car->state = 0;
    }
    else if (sp->dist < car->start - 30)
        car->state = 0;
    else if (sp->dist < car->start)
        car->state = (car->state != 0) + 1;
    else if (sp->dist <= car->end)
        car->state = (car->state != 2) + 3;
    else
    {
        switch (car->state)
        {
        case 4:
            car->state = 5;
            break;
        case 5:
            car->state = 6;
            break;
        default:
            car->state = 7;
            break;
        }
    }
    int i;
    switch (car->state)
    {
    case 1:
        f7670 = 0.0f;
        f8c = 0;
        groups[sel[lap]].count++;
        FUN_4fc9a0(car->player);
        FUN_521420(car->player);
        if (car->player->f68)
        {
            FUN_4fb020();
            f7650 = 1;
        }
        FUN_4fbb80();
        if (car->player->mode == 1)
            FUN_4fbfc0(car->player->list, car->start);
        else
            FUN_4fbfc0(car->player->list, 0);
        break;
    case 2:
        FUN_4fcd40();
        FUN_4fe760();
        FUN_4fc0b0();
        if (!f8c)
        {
            if (car->player->kind == 4 && car->player->sub == 1)
                break;
            if (car->player->kind == 0xb && car->player->sub == 2)
                break;
            if (sp->dist > car->start - 5)
            {
                FUN_4fc240();
                f8c = 1;
            }
        }
        break;
    case 3:
        f759c = 3;
        FUN_4fcd40();
        FUN_4fe760();
        car->best = car->avg = speedo->speed;
        car->sum = 0.0f;
        car->time = 0.0f;
        car->laps = 0;
        FUN_4fc0b0();
        if (car->player->kind != 0x10 || car->player->sub != 5)
            FUN_5217c0();
        break;
    case 4:
        car->time += dt;
        car->laps++;
        car->sum += speedo->speed;
        if (car->laps > 0)
            car->avg = car->sum / (float)car->laps;
        FUN_4fd690(car);
        f759c = 4;
        FUN_4fcd40();
        FUN_4fe760();
        FUN_4fc0b0();
        break;
    case 5:
        f7650 = 0;
        f194 = 0;
        f198 = 0;
        car->last = *(int *)&speedo->speed;
        FUN_4ffe10(car);
        FUN_4ff170(car);
        FUN_4fcd40();
        FUN_4fe760();
        f19c = 0;
        FUN_4ef870(0);
        break;
    case 6:
        FUN_4ffc40(car);
        if (car->player->f6c)
            FUN_4fb020();
        f3a08 = 1;
        f3a0c = 0.0f;
        f3a10 = 0.0f;
        f759c = 5;
        FUN_4fcd40();
        f75ec = 4;
        FUN_4fe760();
        for (i = 0; i < 12; i++)
            marks[i].FUN_465250();
        for (i = 0; i < 0x13; i++)
            FUN_4fd4e0(i, 2);
        FUN_4fd490();
        FUN_4fc830(car->f24);
        FUN_5217e0(car->player->kind, car->f24);
        FUN_521890(car->f24);
        if (f7630)
            FUN_521270(f7630, 0);
        FUN_4fc310();
        f7644 = 0;
        break;
    }
    if (car->state >= 2 && car->state < 7)
    {
        if (++ticks > 30)
            ticks = 0;
    }
}
KEEP_METHOD(void, Race_505850, FUN_505850, (Car_m3fu *))
