// Game functions of the m3 share (hundred-and-sixteenth batch).
#include "matching.h"

struct Vec3_m3dl
{
    float x, y, z;
};

struct Item_m3dl_85b368
{
    int type;
    int idx;
    char pad8[0x2c - 8];
};
extern Item_m3dl_85b368 g_85b368[];
extern int g_85b350;

struct Obj_m3dl
{
    char pad0[0x7c];
    int active;
    int state;
    char pad84[0xc];
    float alpha;
};

struct Slot_m3dl_799b38
{
    Obj_m3dl *obj;
    char pad4[0x38];
};
extern Slot_m3dl_799b38 g_799b38[];

struct Car_m3dl
{
    char pad0[0x20];
    float vx;
    float vy;
    float vz;
    char pad2c[0x178 - 0x2c];
    float f178;
    char pad17c[0x1c4 - 0x17c];
    float speed;
    char pad1c8[0x2c8 - 0x1c8];
    float f2c8;
    char pad2cc[0x2f0 - 0x2cc];
    unsigned char flags;
};

struct Data_m3dl
{
    char pad0[0x74];
    float bonus;
};

struct Ev_m3dl
{
    char pad0[0x2c];
    float score;
    char pad30[0x58 - 0x30];
    Data_m3dl *data;
};

struct Race_m3dl
{
    char pad0[0x758c];
    int f758c;
    char pad7590[0x7660 - 0x7590];
    Car_m3dl *car;
};

struct Fade_m3dl
{
    int state;
    short time;
    char pad6[0xe];
};

extern Vec3_m3dl g_82e84c;
extern Vec3_m3dl g_82e840;
extern Vec3_m3dl g_82e8b0;
extern Vec3_m3dl g_82e8bc;
void FUN_4a2270(Car_m3dl *, int, int, int, float);
void FUN_40f050(Vec3_m3dl *, Vec3_m3dl *, float);

struct Hook_511530
{
    char pad0[4];
    Race_m3dl *race;
    char pad8[0xc];
    Fade_m3dl fades[1];

    void FUN_521ae0(Ev_m3dl *);
    void FUN_511530(Ev_m3dl *);
};

// NONMATCHING: EXE tests the skid flag before loading the bonus and adds the score into the bonus register (addss xmm0,[mem]); ours loads the bonus first and the score into xmm1
void Hook_511530::FUN_511530(Ev_m3dl *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].idx >= 0 && g_85b368[i].type == 7)
        {
            Obj_m3dl *o = g_799b38[g_85b368[i].idx].obj;
            if (o->active && o->state == 8)
            {
                Car_m3dl *car = race->car;
                int skid = car->flags & 2;
                float bonus = e->data->bonus;
                if (!skid)
                {
                    e->score = bonus + e->score;
                    race->f758c = 1;
                    FUN_4a2270(car, 0xf, 2, 0, 2.0f);
                    car->f2c8 -= 1.25f;
                    FUN_40f050(&g_82e84c, &g_82e84c, 0.9f);
                    FUN_40f050(&g_82e840, &g_82e840, 0.9f);
                    FUN_40f050(&g_82e8b0, &g_82e8b0, 0.9f);
                    FUN_40f050(&g_82e8bc, &g_82e8bc, 0.9f);
                    car->speed *= 0.9f;
                    car->f178 *= 0.9f;
                    car->vx *= 0.9f;
                    car->vy *= 0.9f;
                    car->vz *= 0.9f;
                }
                else
                {
                    e->score += bonus * 0.2f;
                    race->f758c = 1;
                }
                if (fades[i].state == 0 || fades[i].state == 1)
                {
                    fades[i].state = 2;
                    fades[i].time = 0;
                    o->alpha = 1.0f;
                }
            }
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_511530, FUN_511530, (Ev_m3dl *))
