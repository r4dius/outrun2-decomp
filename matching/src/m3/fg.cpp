// Game functions of the m3 share (batch ff).
#include "matching.h"
#include <math.h>

struct Vec3_m3ff
{
    float x, y, z;
};

struct Item_m3ff
{
    int dist;
    int f4;
    int f8;
    int type;
    int idx;
    char pad14[0x18];
};
extern Item_m3ff g_85b35c[];
extern int g_85b350;

struct Obj_m3ff
{
    char pad0[0x40];
    Vec3_m3ff pos;
    char pad4c[0x20];
    float height;
    char pad70[0x390];
    int taken;
    Vec3_m3ff base;
    char pad410[4];
    float baseHeight;
};

struct Slot_m3ff
{
    Obj_m3ff *obj;
    char pad4[0x38];
};
extern Slot_m3ff g_799b38[];
extern int g_5e58d0[];
extern const float g_5a91bc;

struct Lane_m3ff
{
    char pad0[0x24];
    float width;
    char pad28[4];
};

struct Player_m3ff
{
    int id;
    char pad4[0x70];
    Lane_m3ff *lanes;
};

struct Car_m3ff
{
    char pad0[8];
    int state;
    char padc[0x18];
    int grade;
    char pad28[0xc];
    int points;
    char pad38[0x20];
    Player_m3ff *player;
    float a;
    float b;
};

struct Speedo_m3ff
{
    char pad0[0x64];
    short dist;
};

struct Race_m3ff
{
    float FUN_4fb280(int, int, Vec3_m3ff *, int);
    float FUN_4ff610(float, float);
    char pad0[0x80];
    Car_m3ff *car;
    char pad84[0x7660 - 0x84];
    Speedo_m3ff *speedo;
};

struct Wobble_m3ff
{
    float offset;
    float height;
    float side;
    float speed;
    char pad10[0x10];
};

void FUN_40f050(Vec3_m3ff *, const Vec3_m3ff *, float);
void FUN_40efa0(Vec3_m3ff *, const Vec3_m3ff *, const Vec3_m3ff *);
void FUN_4401d0(int);
int FUN_44fe40();
void FUN_424940(unsigned int);

struct Hook_508770
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(Car_m3ff *);

    Race_m3ff *race;
    int id;
    char padc[0x10];
    Wobble_m3ff wobble[0xf9];
    char pad[0x1f50 - 0x1c - 0xf9 * 0x20];
    int frame;

    void FUN_521930();
    void FUN_5084f0(Car_m3ff *);
    void FUN_50ee20(Car_m3ff *);
    void FUN_5086b0();
    void FUN_508770();
};

void Hook_508770::FUN_508770()
{
    FUN_521930();
    Race_m3ff *r = race;
    if (!r)
        return;
    Car_m3ff *car = r->car;
    if (!car)
        return;
    Player_m3ff *p = car->player;
    if (!p || !r->speedo || p->id != id)
        return;
    if (car->state > 1)
    {
        int i;
        for (i = 0; i < g_85b350; i++)
        {
            if (g_85b35c[i].idx >= 0 && g_85b35c[i].type == 0xa)
            {
                Obj_m3ff *o = g_799b38[g_85b35c[i].idx].obj;
                if (o)
                {
                    Vec3_m3ff dir;
                    Vec3_m3ff off;
                    race->FUN_4fb280(g_85b35c[i].dist, 0, &dir, 1);
                    FUN_40f050(&off, &dir, wobble[i].offset);
                    FUN_40efa0(&o->pos, &o->base, &off);
                    o->pos.y += sin(3.1415927f * (frame * g_5a91bc)) * 1.5f;
                    wobble[i].offset = wobble[i].side + wobble[i].offset;
                    if (wobble[i].offset >= 10.0f)
                    {
                        wobble[i].side = 0.0f - p->lanes[i].width;
                        wobble[i].speed = 0.4f;
                        wobble[i].height += 0.4f;
                    }
                    if (-10.0f >= wobble[i].offset)
                    {
                        wobble[i].side = p->lanes[i].width;
                        wobble[i].speed = -0.4f;
                        wobble[i].height -= 0.4f;
                    }
                    o->height = o->baseHeight + wobble[i].height;
                    if (wobble[i].speed != 0.0f)
                    {
                        wobble[i].height += wobble[i].speed;
                        if (1.6f >= wobble[i].height)
                            wobble[i].speed = 0.0f;
                        if (wobble[i].height >= 4.8f)
                            wobble[i].speed = 0.0f;
                    }
                    if (!o->taken && race->speedo->dist > g_85b35c[i].dist)
                    {
                        FUN_4401d0(g_85b35c[i].idx);
                        g_85b35c[i].idx = -2;
                        FUN_424940(g_5e58d0[FUN_44fe40() % 3]);
                    }
                }
            }
        }
        if (++frame > 30)
            frame = 0;
    }
    if (car->state == 1)
    {
        v1();
        g_85b350 = 0;
        FUN_5084f0(car);
        FUN_50ee20(car);
        FUN_5086b0();
    }
    else if (car->state == 2)
        v8(car);
    else if (car->state == 3)
    {
        v8(car);
        FUN_424940(0x9e1);
    }
    if (car->state == 4)
        v8(car);
    else if (car->state == 5)
    {
        if (car->grade == 6)
            car->points += (int)(race->FUN_4ff610(car->a, car->b) * 70.0f);
        FUN_424940(0x81e1);
    }
}
KEEP_METHOD(void, Hook_508770, FUN_508770, ())
