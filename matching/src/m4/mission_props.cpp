#include "matching.h"
// Coast 2 Coast mission props: loads the prop set of the current mission
// event, drops its objects on the course when the player reaches it and keeps
// them placed relative to the player's car.

struct Vec3_44f190
{
    float x;
    float y;
    float z;
};

struct Matrix_44f190
{
    float m[16];
};

struct Item_44f190
{
    char pad0[0x28];
    unsigned int keepX : 1;
    unsigned int raise : 1;
    unsigned int wrap : 1;
    unsigned int noShadow : 1;
    float drop;
    int placed;
    Vec3_44f190 pos;
};

struct Props_44f190
{
    int model;
    int script;
    int sound;
    int count;
    short startSeg;
    unsigned short message;
    float range;
    void (*update)(int frame);
    void (*release)();
    Item_44f190 *items;
};

struct Car_44f190
{
    char pad0[0x14];
    Vec3_44f190 pos;
    Vec3_44f190 vel;
    char pad2c[0x30];
    int f5c;
    char pad60[0x4];
    short seg;
    char pad66[0x2];
    int key;
    char pad6c[0x118];
    int f184;
    char pad188[0xc34];
    float scale;
};

struct Slot_44f190
{
    Car_44f190 *car;
};

struct Obj_44f190
{
    char pad0[0x74];
    float height;
    char pad78[0x10];
    int visible;
    int flag8c;
    short mirrored;
    char pad92[0xe];
    Matrix_44f190 world;
};

struct ObjSlot_44f190
{
    Obj_44f190 *self;
    char pad4[0x38];
};

struct Mission_44f190
{
    char pad0[0x2c];
    int a;
    int b;
};

extern int g_780258;
extern int g_78026c;
extern Slot_44f190 g_799d18;
extern int g_7d2d80;
extern int g_7d2e80;
extern int g_7d3068;
extern int g_7d34a0;
extern Props_44f190 *g_7d34a4;
extern Props_44f190 *g_7d349c;
extern Props_44f190 g_6369c0[];
extern unsigned char g_79fb48[];
extern ObjSlot_44f190 g_799b30[];
extern char g_7d33d0;
extern Mission_44f190 *g_7d3188;
extern char g_7d3190[];
extern Vec3_44f190 g_7d3490;
extern const float g_636bc0;

int FUN_450380(int v);
void FUN_44ede0();
int FUN_44d410();
void FUN_4401d0(int id);
void FUN_4f0600(int i);
void FUN_4f11b0(int i);
void FUN_448990(int id);
void FUN_448ad0(int id, int v);
int FUN_448960(int id);
int FUN_427700_s(unsigned short id);
int FUN_4f10d0(int start, int idx);
int FUN_4f0430(int file, int slot);
int FUN_4f0910_s(int v);
void FUN_4f0cb0(int id, int kind, Item_44f190 *item);
void FUN_4f0d10(int i);
int FUN_4278c0_s(unsigned short code);
int FUN_44c940(int key);
int FUN_451350(int id);
void FUN_40a060(Matrix_44f190 *m);
void FUN_409f90(const void *m);
void FUN_40a840(Vec3_44f190 *out, const Vec3_44f190 *v);
void FUN_40a8a0(Vec3_44f190 *out, const Vec3_44f190 *v);
void FUN_40a170(const void *m);
float FUN_449390(float x);
void FUN_40a290(float x, float y, float z);
void FUN_40a220(Matrix_44f190 *m);
void FUN_40a0d0(Matrix_44f190 *m);
void FUN_40a010();

static __forceinline void Unload_44f190()
{
    for (int i = g_7d349c->count - 1; i >= 0; i--)
    {
        if (g_79fb48[i + 0x15c] & 3)
            FUN_4401d0(i + 0x15c);
    }
    FUN_4f0600(2);
    FUN_4f11b0(2);
    FUN_448990(g_7d349c->model);
}

// NONMATCHING: 0.85 (needs 7d349c 7d34a4 7d33d0 in globals_unaliased.txt): register choice; the EXE keeps the constant 1 in ebx from the start of the default state and reads the item flag byte with movzx
void FUN_44f190()
{
    FUN_450380(8);
    Car_44f190 *car = g_799d18.car;
    if (g_780258 == 2 || g_780258 == 5)
        return;
    FUN_44ede0();
    switch (g_7d2d80)
    {
    case 1:
        if (g_7d3068 < 0)
        {
            g_7d3068 = FUN_44d410();
            if (g_7d3068 < 0)
            {
                if (car->seg < 0x3c)
                    return;
                g_7d2d80 = 20;
                return;
            }
        }
        g_7d34a4 = &g_6369c0[g_7d3068];
        g_7d2d80 = 2;
        g_7d34a0 = 0;
    case 2:
        if (g_7d2e80 == 20)
            return;
        if (g_7d2e80 < 7)
            return;
        if (g_7d349c)
        {
            Unload_44f190();
            g_7d349c = 0;
        }
        g_7d2d80 = 14;
        FUN_448ad0(g_7d34a4->model, 2);
        return;
    case 14:
        if (!FUN_448960(g_7d34a4->model))
            return;
        if (FUN_427700_s(g_7d34a4->message))
            return;
        if (FUN_4f10d0(g_7d34a4->script, 2))
            return;
        if (FUN_4f0430(g_7d34a4->sound, 2))
            return;
        g_7d2d80 = 15;
    case 15:
        if (car->seg <= g_7d34a4->startSeg)
            return;
        if (g_7d34a4->script == 0)
        {
            int saved = FUN_4f0910_s(2);
            for (int i = 0; i < g_7d34a4->count; i++)
            {
                FUN_4f0cb0(i + 0x15c, 0x4d, &g_7d34a4->items[i]);
                g_7d34a4->items[i].placed = 0;
                g_7d34a4->items[i].pos.x = 0.0f;
                g_7d34a4->items[i].pos.y = 0.0f;
                g_7d34a4->items[i].pos.z = 0.0f;
            }
            FUN_4f0910_s(saved);
        }
        else
            FUN_4f0d10(2);
        g_7d2d80 = 20;
        g_7d349c = g_7d34a4;
        g_7d34a4 = 0;
        return;
    default:
        if (!car->f184 && car->f5c && !g_7d33d0)
        {
            if (g_7d3188->a == -1 && g_7d3188->b == -1)
                g_7d33d0 = 1;
            else
            {
                g_7d3068 = FUN_44d410();
                g_7d2d80 = 1;
                goto place;
            }
        }
        if (car->f184 && !car->f5c)
        {
            if (!g_7d349c)
                return;
            Unload_44f190();
            if (g_78026c == 16)
                g_7d349c->release();
            FUN_4278c0_s(0x300);
            g_7d349c = 0;
            g_7d34a0 = 0;
            g_7d3068 = 0;
            return;
        }
    place:
        if (!g_7d349c)
            return;
        {
            int side = FUN_451350(FUN_44c940(car->key));
            if (side == 2)
                return;
            __declspec(align(16)) Matrix_44f190 m;
            FUN_40a060(&m);
            if (side == 1)
                m.m[0] = -1.0f;
            Vec3_44f190 off;
            Vec3_44f190 step;
            step.x = car->vel.x * car->scale;
            step.y = car->vel.y * car->scale;
            step.z = car->vel.z * car->scale;
            FUN_409f90(g_7d3190);
            FUN_40a840(&g_7d3490, &car->pos);
            FUN_40a8a0(&step, &step);
            for (int i = 0; i < g_7d349c->count; i++)
            {
                if (!(g_79fb48[i + 0x15c] & 3))
                    continue;
                Obj_44f190 *o = g_799b30[i + 0x15c].self;
                FUN_40a170(g_7d3190);
                if (g_7d349c->items[i].placed == 0)
                    g_7d349c->items[i].pos = g_7d3490;
                else
                {
                    Props_44f190 *p = g_7d349c;
                    if (p->range > FUN_449390(step.x) && g_7d349c->items[i].wrap)
                        g_7d349c->items[i].pos.x -= m.m[0] * p->range;
                    else
                        g_7d349c->items[i].pos.x += step.x;
                }
                off.x = 0.0f;
                off.y = 0.0f;
                off.z = 0.0f;
                Item_44f190 *it = &g_7d349c->items[i];
                if (it->keepX)
                    off.x = it->pos.x;
                if (it->raise)
                    off.z = g_636bc0;
                FUN_40a290(off.x, off.y, off.z);
                if (m.m[0] == -1.0f)
                    o->mirrored = 1;
                o->flag8c = g_7d349c->items[i].noShadow;
                FUN_40a220(&m);
                FUN_40a0d0(&o->world);
                o->visible = 1;
                if (g_7d349c->items[i].placed == 0)
                {
                    o->height -= g_7d349c->items[i].drop;
                    g_7d349c->items[i].placed = 1;
                }
            }
            FUN_40a010();
            if (g_78026c == 16)
            {
                int frame = g_7d34a0;
                g_7d349c->update(frame);
            }
            g_7d34a0++;
        }
        return;
    }
}
KEEP_FUNCTION(FUN_44f190)
