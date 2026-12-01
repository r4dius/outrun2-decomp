// Game functions of the m3 share (ninety-ninth batch).
#include "matching.h"

struct Item_m3cu_85b368
{
    int type;
    int idx;
    char pad8[0x2c - 8];
};
extern Item_m3cu_85b368 g_85b368[];
extern int g_85b350;
extern unsigned int g_8572c0;

struct Obj_m3cu
{
    char pad0[0x3f8];
    int hit;
    int hitState;
};

struct Slot_m3cu_799b38
{
    Obj_m3cu *obj;
    char pad4[0x38];
};
extern Slot_m3cu_799b38 g_799b38[];

struct Data_m3cu
{
    int id;
    char pad4[0x6c];
    int mode;
};

struct Ev_m3cu
{
    char pad0[0x28];
    float score;
    float bonusScore;
    char pad30[0x58 - 0x30];
    Data_m3cu *data;
};

struct Car_m3cu
{
    char pad0[0x1c4];
    float speed;
};

struct Race_m3cu
{
    int FUN_4fae90();
    void FUN_521350(int, int);
    char pad0[0x758c];
    int f758c;
    int f7590;
    char pad7594[0x7660 - 0x7594];
    Car_m3cu *car;
};

struct Hook_5121d0
{
    char pad0[4];
    Race_m3cu *race;
    char pad8[8];
    float bonus;

    void FUN_521ae0(Ev_m3cu *);
    void FUN_5121d0(Ev_m3cu *);
};

// NONMATCHING: EXE re-reads g_8572c0 for each modulo test and keeps the event in ebp; ours caches the counter in a register, rotating all registers
void Hook_5121d0::FUN_5121d0(Ev_m3cu *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].idx >= 0)
        {
            switch (g_85b368[i].type)
            {
            case 1:
            {
                Obj_m3cu *o = g_799b38[g_85b368[i].idx].obj;
                if (o->hit && o->hitState == 8)
                {
                    Data_m3cu *d = e->data;
                    if (d->mode != 1 || race->FUN_4fae90())
                    {
                        e->score += bonus;
                        race->f7590 = 1;
                        unsigned int speed = (unsigned int)(race->car->speed * 132.84302f);
                        if ((speed > 0xf0 && g_8572c0 % 6 == 0) || (speed > 0xc8 && g_8572c0 % 7 == 0) || (speed > 0x96 && !(g_8572c0 & 7)))
                            race->FUN_521350(d->id, g_8572c0 % 5);
                        g_8572c0++;
                    }
                    g_85b368[i].idx = -2;
                }
                break;
            }
            case 0:
            {
                Obj_m3cu *o = g_799b38[g_85b368[i].idx].obj;
                if (o->hit && o->hitState == 8)
                {
                    e->bonusScore += bonus * 3.0f;
                    race->f758c = 1;
                    g_85b368[i].idx = -2;
                }
                break;
            }
            }
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_5121d0, FUN_5121d0, (Ev_m3cu *))
