// Game functions of the m7 share (second batch).
#include "matching.h"

struct Vec3_m7b
{
    float x, y, z;
};

int __cdecl rand();
void FUN_409f90(void *);
void FUN_40a010();
void FUN_40a020();
void FUN_40a170(void *);
void FUN_409ef0();
void FUN_40a840(Vec3_m7b *, const Vec3_m7b *);
void FUN_40a8a0(Vec3_m7b *, const Vec3_m7b *);
void FUN_40eff0(Vec3_m7b *, const Vec3_m7b *, const Vec3_m7b *);
void FUN_40ef10(Vec3_m7b *, const Vec3_m7b *);
void FUN_45bd30(int, int, int);

// ---------------------------------------------------------------- 517010

struct Body_517010
{
    char pad0[0x10];
    char matrix[0x58];
    Vec3_m7b torque;
    Vec3_m7b force;
};

void FUN_517010(Body_517010 *b, const Vec3_m7b *accel, const Vec3_m7b *at, int flags)
{
    Vec3_m7b f;
    Vec3_m7b r;
    Vec3_m7b p;
    Vec3_m7b t;
    f.x = accel->x * 9.80665f;
    f.y = accel->y * 9.80665f;
    f.z = accel->z * 9.80665f;
    if (flags & 1)
        FUN_40ef10(&b->force, &f);
    if (flags & 2)
    {
        FUN_409f90(b->matrix);
        FUN_40a840(&p, at);
        FUN_40a8a0(&r, &f);
        FUN_40eff0(&t, &p, &r);
        FUN_40ef10(&b->torque, &t);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_517010)

// ---------------------------------------------------------------- 4fc240

struct Spot_4fc240
{
    char pad[4];
};

struct Car_4fc240
{
    char pad0[0x5c];
    Spot_4fc240 spot;
    char pad60[0x1c4 - 0x60];
    float dist;
    char pad1c8[0x1f4 - 0x1c8];
    unsigned int distUnits;
    char pad1f8[0xb58 - 0x1f8];
    int fb58;
    char padb5c[0xc5c - 0xb5c];
    int flags;
};

struct Slot_4fc240
{
    Car_4fc240 *car;
    char pad[0x38];
};

extern int g_680ad4;
extern int g_680ad8;
extern unsigned char g_79fb48[];
extern Slot_4fc240 g_799b38[];

int FUN_470240(Spot_4fc240 *spot, int target, Vec3_m7b *out, Vec3_m7b *dir, float *w);

struct Race_4fc240
{
    char pad[0x7640];
    int ready;

    void FUN_4fc240();
};

// NONMATCHING: 0.96: EXE stores the distance before the x87 fld/fmul of the unit conversion; source order of the two stores and int/unsigned targets give the same build
void Race_4fc240::FUN_4fc240()
{
    for (int i = 0; i < g_680ad8; i++)
    {
        int k = g_680ad4 + i + 8;
        if ((g_79fb48[k] & 3) == 2)
        {
            Car_4fc240 *c = g_799b38[k].car;
            if (c->flags & 0x40000)
            {
                float w;
                Vec3_m7b dir;
                Vec3_m7b out;
                FUN_470240(&c->spot, 0, &out, &dir, &w);
                c->dist = w;
                c->distUnits = (unsigned int)(w * 216.72f);
                c->fb58 = 0;
            }
        }
    }
    ready = 1;
}
KEEP_METHOD(void, Race_4fc240, FUN_4fc240, ())

// ---------------------------------------------------------------- 5134c0

struct Key_5134c0
{
    float time;
    float value;
    float inTan;
    float outTan;
};

// NONMATCHING: 0.56: Hermite blend; SSE products scheduled differently (EXE keeps a->time in a register and copies through movaps)
float FUN_5134c0(Key_5134c0 *a, Key_5134c0 *b, float t)
{
    if (a == b)
        return a->value;
    float t0 = a->time;
    float d = t - t0;
    float inv = 1.0f / (b->time - t0);
    float d2 = d * d;
    float s2 = d2 * (inv * inv);
    float e = s2 * d;
    float three = s2 * 3.0f;
    float d2i = d2 * inv;
    float h11 = e - d2i;
    float two = e * inv * 2.0f;
    return (h11 - d2i + d) * a->outTan + (two - three + 1.0f) * a->value + (three - two) * b->value + h11 * b->inTan;
}
KEEP_FUNCTION(FUN_5134c0)

// ---------------------------------------------------------------- 5072f0

struct Ent_5072f0
{
    int on;
    int done;
    char pad8[0x10];
    int start;
    int end;
};

struct Info_5072f0
{
    char pad[0x70];
    Ent_5072f0 *ents;
    int relative;
};

struct Obj_5072f0
{
    short id;
    char pad[0x56];
    Info_5072f0 *info;
};

struct Clock_5072f0
{
    char pad[0x64];
    short time;
};

struct Race_5072f0
{
    char pad[0x7660];
    Clock_5072f0 *clock;
};

struct Board_5072f0
{
    int f0;
    Race_5072f0 *race;
    char pad8[8];
    int current;
    int count;

    void FUN_5072f0(Obj_5072f0 *o);
};

void Board_5072f0::FUN_5072f0(Obj_5072f0 *o)
{
    Info_5072f0 *info = o->info;
    if (!info->ents)
        return;
    int base = 0;
    if (info->relative)
        base = o->id;
    for (int i = 0; i < count; i++)
    {
        Ent_5072f0 *e = &info->ents[i];
        if (e->done)
            continue;
        if (e->on)
        {
            if (race->clock->time > e->end + base)
            {
                e->on = 0;
                e->done = 1;
                current = -1;
            }
        }
        else if (race->clock->time > e->start + base)
        {
            e->on = 1;
            current = i;
            if (rand() % 2)
                FUN_45bd30(0xf4, 0x3c, 4);
            else
                FUN_45bd30(0xf3, 0x3c, 4);
        }
    }
}
KEEP_METHOD(void, Board_5072f0, FUN_5072f0, (Obj_5072f0 *))

// ---------------------------------------------------------------- 514f60

struct Part_514f60
{
    int key;
    char pad[0x20];
};

struct Shape_514f60
{
    float *FUN_4f1ec0(int key);
};

struct Model_514f60
{
    int count;
    int f4;
    Part_514f60 *parts;
    int ctx;
};

struct Def_514f60
{
    char pad[0x1c];
    Model_514f60 *model;
};

struct Inst_514f60
{
    int slot;
    int f4;
    int def;
};

struct Mesh_514f60
{
    char pad[0x20];

    void FUN_5229a0(Part_514f60 *part, int ctx);
    void FUN_5222b0(int);
};

struct Row_514f60
{
    Mesh_514f60 meshes[16];

    void FUN_522270(void *buf);
};

struct Buf_514f60
{
    char data[0x800];
};

extern Def_514f60 *g_82f388[];
extern Row_514f60 g_85a7b8[];
extern Buf_514f60 g_858710[];
extern int g_7134ec;
extern unsigned int g_85a710;

void FUN_514e80(const int *index);

void FUN_514f60(Inst_514f60 *in, Shape_514f60 *shape)
{
    Model_514f60 *m = g_82f388[in->def]->model;
    if (!m)
        return;
    Part_514f60 *part = m->parts;
    int ctx = m->ctx;
    FUN_514e80(&in->slot);
    g_85a7b8[in->slot].FUN_522270(&g_858710[in->slot]);
    FUN_409ef0();
    for (int i = 0; i < m->count; i++, part++)
    {
        float *mat = shape->FUN_4f1ec0(part->key);
        if (mat)
            FUN_40a170(mat);
        else
            FUN_40a020();
        g_85a7b8[in->slot].meshes[i].FUN_5229a0(part, ctx);
        g_85a7b8[in->slot].meshes[i].FUN_5222b0(g_7134ec);
    }
    FUN_40a010();
    g_85a710 |= 1 << in->slot;
}
KEEP_FUNCTION(FUN_514f60)
