// Game functions of the m3 share (batch fv).
#include "matching.h"

struct Pen_m3fv
{
    float crash;
    float bump;
    float wall;
    float air;
    float grass;
    float sand;
};

struct Player_m3fv
{
    char pad0[0xc];
    Pen_m3fv *pen;
};

struct Car_m3fv
{
    char pad0[8];
    int state;
    char padc[0x20];
    float penalty;
    char pad30[8];
    int hits;
    char pad3c[4];
    int walls;
    int bumps;
    int crashes;
    int offroad;
    int sands;
    int airs;
    Player_m3fv *player;
};

struct Surf_m3fv
{
    unsigned int v[4];
};

struct Speedo_m3fv
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x1bc];
    float speed;
    char pad1c8[0x84];
    Surf_m3fv surf;
    char pad25c[0x94];
    unsigned int crashKind;
    char pad2f4[0xae0];
    int other;
};

struct Slot_m3fv
{
    Speedo_m3fv *obj;
    char pad4[0x38];
};
extern Slot_m3fv g_799b38[];

struct Group_m3fv
{
    char pad0[0xc];
    int score;
    char pad10[0x64];
};

void FUN_45bcc0();
void FUN_45bd30(int, int, int);

struct Race_4fb390
{
    char pad0[0x100];
    int sel[0x1b];
    int lap;
    char pad170[0x14];
    float dt;
    char pad188[0x3a14 - 0x188];
    Group_m3fv groups[0x42];
    int f57fc;
    char pad5800[0x7660 - 0x5800];
    Speedo_m3fv *speedo;

    int FUN_4ff5a0();
    int FUN_4fb390(Car_m3fv *car);
};

// NONMATCHING: register choice: the EXE keeps 'on' in edx and the flags in ecx (re-read later), and adds the penalty as pen + total; ours swaps
int Race_4fb390::FUN_4fb390(Car_m3fv *car)
{
    int on = 1;
    if (!car || car->state < 3 || car->state > 5)
        on = 0;
    Pen_m3fv *pen = 0;
    if (on && car->player)
        pen = car->player->pen;
    Speedo_m3fv *sp = speedo;
    int r = 0;
    if (sp)
    {
        unsigned int flags = sp->flags;
        if ((flags & 0x80000) || (sp->crashKind & 1))
        {
            switch ((sp->crashKind >> 2) & 0x1f)
            {
            case 1:
            case 2:
            case 5:
            case 6:
            case 12:
            case 13:
            case 14:
                if (on)
                {
                    FUN_45bcc0();
                    if ((sp->crashKind & 0x7c) == 4)
                        FUN_45bd30(0x14d, 0x3c, 5);
                    else
                        FUN_45bd30(0x14e, 0x3c, 5);
                    car->penalty = pen->crash + car->penalty;
                    car->hits++;
                    car->crashes++;
                    FUN_4ff5a0();
                    if (f57fc > (int)pen->crash)
                        groups[sel[lap]].score -= (int)pen->crash;
                    else
                        groups[sel[lap]].score = 0;
                }
                else
                {
                    FUN_4ff5a0();
                    if (f57fc > 50)
                        groups[sel[lap]].score -= 50;
                    else
                        groups[sel[lap]].score = 0;
                    FUN_45bd30(0x150, 0x3c, 5);
                }
                r = 1;
                break;
            case 3:
            case 4:
            case 7:
            {
                int t = sp->other;
                if (t != 0x19a && ((sp->flags & 0x4000000) || sp->speed > g_799b38[t].obj->speed))
                {
                    if (on)
                    {
                        car->penalty = pen->bump + car->penalty;
                        FUN_45bcc0();
                        FUN_45bd30(0x149, 0x3c, 5);
                        car->bumps++;
                        car->hits++;
                        FUN_4ff5a0();
                        if (f57fc > (int)pen->bump)
                            groups[sel[lap]].score -= (int)pen->bump;
                        else
                            groups[sel[lap]].score = 0;
                    }
                    else
                    {
                        FUN_4ff5a0();
                        if (f57fc > 20)
                            groups[sel[lap]].score -= 20;
                        else
                            groups[sel[lap]].score = 0;
                        FUN_45bd30(0x14c, 0x3c, 5);
                    }
                }
                r = 1;
                break;
            }
            }
        }
        else if (flags & 0x4000000)
        {
            if (on)
            {
                car->walls++;
                car->penalty = pen->wall + car->penalty;
                car->hits++;
                FUN_4ff5a0();
                if (f57fc > (int)pen->wall)
                    groups[sel[lap]].score -= (int)pen->wall;
                else
                    groups[sel[lap]].score = 0;
            }
            else
            {
                FUN_4ff5a0();
                if (f57fc > 10)
                    groups[sel[lap]].score -= 10;
                else
                    groups[sel[lap]].score = 0;
            }
            r = 1;
        }
        else if (flags & 0x500000)
        {
            if (on)
            {
                car->penalty += dt * pen->sand;
                car->sands++;
            }
            r = 1;
        }
        if (on)
        {
            Surf_m3fv s = sp->surf;
            if (!(s.v[0] & 0x2f03f82))
            {
                car->penalty += dt * pen->grass;
                car->offroad++;
                r = 1;
            }
            if (!(s.v[1] & 0x2f03f82))
            {
                car->penalty += dt * pen->grass;
                car->offroad++;
                r = 1;
            }
            if (!(s.v[2] & 0x2f03f82))
            {
                car->penalty += dt * pen->grass;
                car->offroad++;
                r = 1;
            }
            if (!(s.v[3] & 0x2f03f82))
            {
                car->penalty += dt * pen->grass;
                car->offroad++;
                r = 1;
            }
            if (sp->flags & 0x20000)
            {
                car->penalty += dt * pen->air;
                car->airs++;
                r = 1;
            }
            if (car->penalty > 100.0f)
                car->penalty = 100.0f;
        }
    }
    return r;
}
KEEP_METHOD(int, Race_4fb390, FUN_4fb390, (Car_m3fv *))
