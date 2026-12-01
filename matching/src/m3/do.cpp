// Game functions of the m3 share (hundred-and-nineteenth batch).
#include "matching.h"

struct Car_4b9770;

struct Vec3_m3do
{
    float x, y, z;
};

struct Car_m3do
{
    char pad0[4];
    unsigned int lo : 16;
    unsigned int b16 : 1;
    unsigned int mid : 9;
    unsigned int b26 : 1;
    unsigned int hi : 5;
    char pad8[4];
    unsigned int passed : 1;
    unsigned int b1 : 1;
    unsigned int b2 : 2;
    unsigned int kind : 4;
    unsigned int rest : 24;
    char pad10[4];
    Vec3_m3do pos;
    Vec3_m3do vel;
    char pad2c[0x260 - 0x2c];
    unsigned short lap;
    unsigned short sector;
    char pad264[0x324 - 0x264];
    int type;
    char pad328[0xb72 - 0x328];
    short wb72;
    char padb74[0xc5c - 0xb74];
    unsigned int state;
    char padc60[0xdd4 - 0xc60];
    int target;
};

struct Slot_m3do
{
    Car_m3do *car;
    char pad4[0x38];
};

extern unsigned char g_79fb50[];
extern unsigned char g_79fb48[];
extern Car_m3do *g_799d18;
extern Slot_m3do g_799b38[];
extern int g_680ad4;
extern int g_84df0c;
void FUN_40efa0(Vec3_m3do *, Vec3_m3do *, Vec3_m3do *);
void FUN_40ef00(Vec3_m3do *);
float FUN_40efd0(Vec3_m3do *, Vec3_m3do *);
void FUN_4b9770(int *player, Car_4b9770 *car, int amount, int type);

void FUN_4f2660()
{
    if ((g_79fb50[0] & 3) != 2)
        return;
    Car_m3do *p = g_799d18;
    p->passed = 0;
    p->b1 = 0;
    for (short i = 0; i < g_680ad4; i++)
    {
        int k = i + 8;
        if ((g_79fb48[k] & 3) != 2)
            continue;
        Car_m3do *c = g_799b38[k].car;
        unsigned int st = c->state;
        if (st & 0x40)
            continue;
        if (p->b26 && p->b16 && p->target == k)
            c->state = st | 0x800000;
        else if (!p->b26 && p->b16 && p->target == k)
            c->state = st | 0x400000;
        int ok = 1;
        if (p->lap - c->lap < -2)
            continue;
        Vec3_m3do dir;
        Vec3_m3do vel;
        FUN_40efa0(&dir, &c->pos, &p->pos);
        vel.x = p->vel.x;
        vel.y = p->vel.y;
        vel.z = p->vel.z;
        FUN_40ef00(&dir);
        FUN_40ef00(&vel);
        if (c->type == 5)
        {
            if (p->sector - c->sector >= 2 || p->lap - c->lap < 2)
                ok = 0;
        }
        if (FUN_40efd0(&dir, &vel) > 0.0f)
            continue;
        if (!ok)
            continue;
        p->passed = 1;
        p->kind = c->type;
        g_84df0c++;
        c->state |= 0x40;
        if (!(c->state & 0x800000))
        {
            if (c->state & 0x400000)
                FUN_4b9770((int *)p, (Car_4b9770 *)c, 0x186a, 3);
            else if (c->wb72 > 0)
                FUN_4b9770((int *)p, (Car_4b9770 *)c, 0x61a8, 3);
            else
                FUN_4b9770((int *)p, (Car_4b9770 *)c, 0x30d4, 3);
        }
    }
}
KEEP_FUNCTION(FUN_4f2660)
