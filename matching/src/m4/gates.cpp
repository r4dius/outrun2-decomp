#include "matching.h"
// Checkpoint gates: crossing tests for the player, traffic gate hits and gate model placement.

struct Vec3_45cca0
{
    float x;
    float y;
    float z;
};

struct Seg_45cca0
{
    float x0;
    float z0;
    float x1;
    float z1;
};

struct Post_45cca0
{
    char pad0[0x40];
    Vec3_45cca0 pos;
    char pad4c[0x3ac];
    int hit;
};

struct Gate_45cca0
{
    Post_45cca0 *a;
    Post_45cca0 *b;
    Seg_45cca0 line;
    char pad18[4];
    float yaw;
    float pitch;
    char pad24[4];
    int state;
};

struct Model_45cca0
{
    char pad0[0x74];
    float alpha;
};

struct Traffic_45cca0
{
    char pad0[0x5c];
    int kind;
    char pad60[0x390];
    int timer;
    char pad3f4[4];
    int active;
    int type;
};

struct Slot_45cca0
{
    Traffic_45cca0 *car;
    char pad4[0x38];
};

struct GateSlot_45cca0
{
    Model_45cca0 *model;
    char pad4[0x38];
};

struct Car_45cca0
{
    char pad0[0x14];
    Vec3_45cca0 pos;
};

extern Car_45cca0 *g_799d18;
extern Vec3_45cca0 g_7f8a84;
extern int g_7f8a74;
extern Gate_45cca0 g_7f1cc8[];
extern char g_7f8a7c;
extern char g_7f8a7d;
extern int g_7f8afc;
extern unsigned char g_79fb68[];
extern Slot_45cca0 g_79a2b8[];
extern unsigned char g_79fc7c[];
extern GateSlot_45cca0 g_79e368[];

int FUN_449d00(const Seg_45cca0 *s, const Seg_45cca0 *t);
void FUN_40f180(Vec3_45cca0 *out, const Vec3_45cca0 *a, float s, const Vec3_45cca0 *b, float t);
void FUN_409f30();
void FUN_40a2d0(const Vec3_45cca0 *v);
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a0d0(void *);
void FUN_40a010();

// NONMATCHING: register choice in the gate loops and the position copy scheduling
void FUN_45cca0()
{
    Car_45cca0 *car = g_799d18;
    Seg_45cca0 move;
    move.x0 = g_7f8a84.x;
    move.z0 = g_7f8a84.z;
    move.x1 = car->pos.x;
    move.z1 = car->pos.z;
    g_7f8a84 = car->pos;
    int i;
    for (i = 0; i < g_7f8a74 / 2; i++)
    {
        if (g_7f1cc8[i].state == 0 && FUN_449d00(&move, &g_7f1cc8[i].line))
        {
            g_7f8a7c++;
            g_7f1cc8[i].state = 0x80000002;
        }
    }
    for (i = 0; i < 276; i++)
    {
        if ((g_79fb68[i] & 3) == 2)
        {
            Traffic_45cca0 *t = g_79a2b8[i].car;
            if ((t->kind == 14 || t->kind == 22) && t->active && t->type == 8)
            {
                g_7f8a7d++;
                t->timer = 0x30c;
            }
        }
    }
    g_7f8afc = (int)((g_7f8a7c - g_7f8a7d * 0.5f) * 56000.0f);
    for (i = 0; i < g_7f8a74 / 2; i++)
    {
        Gate_45cca0 *g = &g_7f1cc8[i];
        if (g->state == 0 && (g->a->hit || g->b->hit))
            g->state = 0x80000001;
        if ((g_79fc7c[i] & 3) == 2)
        {
            Model_45cca0 *m = g_79e368[i].model;
            Vec3_45cca0 p;
            if (g->state == 0)
            {
                FUN_40f180(&p, &g->a->pos, 0.5f, &g->b->pos, 0.5f);
                p.y = p.y + 1.5f;
            }
            else
            {
                p.z = (-99999.9f);
                p.x = (-99999.9f);
                p.y = (-99999.9f);
            }
            FUN_409f30();
            FUN_40a2d0(&p);
            FUN_40a410(g->pitch + 1.5707964f);
            FUN_40a3e0(g->yaw);
            FUN_40a0d0(m);
            FUN_40a010();
            if (g->state & 0x80000000)
                m->alpha = 0.0f;
        }
        if (g->state & 0x80000000)
            g->state ^= 0x80000000;
    }
}
KEEP_FUNCTION(FUN_45cca0)
