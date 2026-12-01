// Game functions of the m3 share (batch ep).
#include "matching.h"

struct Vec3_m3ep
{
    float x, y, z;
};

struct Item_m3ep_85b368
{
    int type;
    int idx;
    float value;
    int placed;
    char pad10[0x2c - 0x10];
};
extern Item_m3ep_85b368 g_85b368[];
extern int g_85b350;

struct Obj_m3ep
{
    char pad0[0x40];
    Vec3_m3ep pos;
    char pad4c[4];
    float size;
    char pad54[0x14];
    float rx;
    float ry;
    float rz;
    char pad74[8];
    int state;
    char pad80[0x34];
    float left0;
    float left1;
    float right0;
    float right1;
};

struct Slot_m3ep_799b38
{
    Obj_m3ep *obj;
    char pad4[0x38];
};
extern Slot_m3ep_799b38 g_799b38[];
extern float g_6addc4;

struct Race_m3ep
{
    char pad0[0x7668];
    int flash;
    int flashTime;
    float glow;
    float fade;

    void FUN_521350(int, int);
};

struct Ev_m3ep
{
    char pad0[0x28];
    float score;
};

void FUN_409f30();
void FUN_40a2d0(const Vec3_m3ep *);
void FUN_40a440(float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a7d0(Vec3_m3ep *, const Vec3_m3ep *);
void FUN_40a010();
void FUN_424940(unsigned int);
void FUN_45bd30(int, int, int);

struct Hook_511010
{
    char pad0[4];
    Race_m3ep *race;
    int id;
    int lastFlash;
    int timer;

    void FUN_521ae0(Ev_m3ep *);
    void FUN_511010(Ev_m3ep *);
};

void Hook_511010::FUN_511010(Ev_m3ep *e)
{
    int i;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368[i].idx >= 0 && g_85b368[i].type == 6)
        {
            Obj_m3ep *o = g_799b38[g_85b368[i].idx].obj;
            if (!g_85b368[i].placed)
            {
                Vec3_m3ep in;
                Vec3_m3ep out;
                float v = g_85b368[i].value;
                o->size = v;
                float half = v * 3.0f;
                FUN_409f30();
                FUN_40a2d0(&o->pos);
                FUN_40a440(o->rz);
                FUN_40a410(o->ry);
                FUN_40a3e0(o->rx);
                in.x = half;
                in.y = in.z = 0.0f;
                FUN_40a7d0(&out, &in);
                o->left0 = out.x;
                o->left1 = out.z;
                in.x = 0.0f - half;
                FUN_40a7d0(&out, &in);
                o->right0 = out.x;
                o->right1 = out.z;
                FUN_40a010();
                g_85b368[i].placed = 1;
            }
            if (o->state == 3)
            {
                e->score += g_6addc4 / ((float)g_85b350 * 0.9f);
                race->flash = 1;
                race->flashTime = 20;
                if (1.0f > race->fade)
                    race->fade += 1.0f;
                else
                    race->fade += 0.5f;
                if (0.0f >= race->glow)
                    race->glow = 0.1f;
                FUN_424940(0x17b);
                FUN_424940(0x17d);
                if (race->glow >= 1.0f)
                    FUN_45bd30(0xed, 0x78, 9);
                else if (timer > 0xb4)
                {
                    timer = 0;
                    race->FUN_521350(id, -1);
                }
            }
            if (lastFlash == 1 && !race->flash)
                FUN_424940(0x817d);
            lastFlash = race->flash;
        }
    }
    FUN_521ae0(e);
}
KEEP_METHOD(void, Hook_511010, FUN_511010, (Ev_m3ep *))
