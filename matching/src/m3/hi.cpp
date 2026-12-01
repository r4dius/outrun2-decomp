// Game functions of the m3 share (online race scoring).
#include "matching.h"

struct Car_m3hi
{
    char pad0[4];
    int flags;
    char pad8[0x5c - 8];
    int mode;
    char pad60[0x1f8 - 0x60];
    float speed;
    char pad1fc[0x24c - 0x1fc];
    int in24c;
    int in250;
    int in254;
    int in258;
    char pad25c[4];
    unsigned short dist;
    char pad262[0x2a8 - 0x262];
    int state;
    char pad2ac[0x3f8 - 0x2ac];
    int f3f8;
    int f3fc;
};

struct Slot_m3hi
{
    Car_m3hi *car;
    char pad4[0x3c - 4];
};

extern Slot_m3hi g_79a2b8[];
extern unsigned char g_79fb68[];

struct Race_m3hi
{
    char pad0[0x5818];
    int score;
    short passed;
    short start;
    short gained;
    short last;
    short drift;
    short drift_last;
    char pad5828[0x7660 - 0x5828];
    Car_m3hi *me;

    int FUN_4fae90();
    void FUN_4ff6b0();
};

void Race_m3hi::FUN_4ff6b0()
{
    Car_m3hi *c = me;
    for (int i = 0; i < 276; i++)
    {
        if ((g_79fb68[i] & 3) == 2)
        {
            Car_m3hi *o = g_79a2b8[i].car;
            if (o->mode == 4 && o->f3f8 && o->f3fc == 8)
            {
                int pts;
                passed++;
                if (c->speed >= 290.0f)
                    pts = 10;
                else if (c->speed >= 250.0f)
                    pts = 8;
                else if (c->speed >= 200.0f)
                    pts = 4;
                else
                    pts = 2;
                score += pts;
            }
        }
    }
    if (c->mode != 1)
        return;
    if (start < 0)
        start = c->dist;
    if (FUN_4fae90())
    {
        if (last > 0)
        {
            if (c->dist > last)
            {
                gained += c->dist - last;
                last = c->dist;
            }
        }
        else
            last = c->dist;
    }
    else
        last = -1;
    if (!(c->flags & 0x80000) && ((c->in258 | c->in254 | c->in250 | c->in24c) & 0x3b00) && !(c->state & 0x10f407c))
    {
        if (drift_last > 0)
        {
            if (c->dist > drift_last)
            {
                drift += c->dist - drift_last;
                drift_last = c->dist;
            }
        }
        else
            drift_last = c->dist;
    }
    else
        drift_last = -1;
}
KEEP_METHOD(void, Race_m3hi, FUN_4ff6b0, ())

struct __declspec(align(16)) Mat_m3hi
{
    float m[16];
};

struct Info_m3hi
{
    char pad0[0x10];
    short bones;
};

struct Part_m3hi
{
    unsigned int id;
    int prim;
};

struct Sub_m3hi
{
    short w0;
    short count;
    unsigned short ids[6];
    int prim;
};

struct Mesh_m3hi
{
    short w0;
    short parts_n;
    short subs_n;
    short map_n;
    Part_m3hi *parts;
    Sub_m3hi *subs;
    short *map;
    int f14;
    Mat_m3hi *pal;
};

struct Model_m3hi
{
    Info_m3hi *FUN_4f1ef0();
    Mat_m3hi *FUN_4f1ec0(int);
};

extern int g_712e38;
extern int g_8573d0[];

void FUN_40a0d0(Mat_m3hi *);
void FUN_40a170(Mat_m3hi *);
void FUN_40a220(Mat_m3hi *);
void FUN_40a020();
void FUN_405360(int, int, int, int, int, int);
void FUN_405580(int, int, int, int, Mat_m3hi *, int);

// NONMATCHING: register allocation of the skinned sub-mesh loop: EXE keeps the bone slot in edi and walks the ids with ebx while spilling the output matrix pointer
void FUN_513e90(Model_m3hi *m, Mesh_m3hi *mesh, Mat_m3hi *bones)
{
    Mat_m3hi mat;
    Mat_m3hi tmp[4];
    int slots[256];
    Info_m3hi *info = m->FUN_4f1ef0();
    Mat_m3hi *pal = mesh->pal;
    int flags = g_712e38;
    short lim = info->bones;
    Sub_m3hi *subs = mesh->subs;
    Part_m3hi *parts = mesh->parts;
    int n = mesh->map_n;
    int i;
    for (i = 0; i < n; i++)
    {
        int k = mesh->map[i];
        if (k & 0x8000)
            g_8573d0[k & 0x7fff] = i;
        else
            slots[(short)k] = i;
    }
    if (flags & 1)
    {
        FUN_40a0d0(&mat);
        int cnt = mesh->parts_n;
        if (bones)
        {
            for (; cnt > 0; cnt--, parts++)
            {
                unsigned int id = parts->id;
                int idx = id & 0x7fff;
                if (lim > idx)
                {
                    if (id & 0x8000)
                    {
                        FUN_40a170(&mat);
                        FUN_40a220(&bones[idx]);
                    }
                    else
                    {
                        Mat_m3hi *b = m->FUN_4f1ec0(id);
                        if (b)
                        {
                            FUN_40a170(&mat);
                            FUN_40a220(b);
                        }
                        else
                            FUN_40a020();
                    }
                    FUN_405360(parts->prim, 0, 0, 0, -1, 0);
                }
            }
        }
        else
        {
            for (; cnt > 0; cnt--, parts++)
            {
                unsigned int id = parts->id;
                if (lim > (int)(id & 0x7fff))
                {
                    Mat_m3hi *b;
                    if (!(id & 0x8000) && (b = m->FUN_4f1ec0(id)) != 0)
                    {
                        FUN_40a170(&mat);
                        FUN_40a220(b);
                    }
                    else
                        FUN_40a020();
                    FUN_405360(parts->prim, 0, 0, 0, -1, 0);
                }
            }
        }
        FUN_40a170(&mat);
    }
    if (flags & 2)
    {
        FUN_40a0d0(&mat);
        int cnt = mesh->subs_n;
        if (bones)
        {
            for (Sub_m3hi *s = subs; cnt > 0; cnt--, s++)
            {
                int nb = s->count;
                Mat_m3hi *out = tmp;
                unsigned short *ids = s->ids;
                for (int k = nb; k > 0; k--, ids++, out++)
                {
                    unsigned short id = *ids;
                    if (lim > (short)(id & 0x7fff))
                    {
                        int slot;
                        FUN_40a170(&mat);
                        if (id & 0x8000)
                        {
                            slot = g_8573d0[id & 0x7fff];
                            FUN_40a220(&bones[id & 0x7fff]);
                        }
                        else
                        {
                            slot = slots[(short)id];
                            Mat_m3hi *b = m->FUN_4f1ec0((short)id);
                            if (b)
                                FUN_40a220(b);
                        }
                        FUN_40a220(&pal[slot]);
                        FUN_40a0d0(out);
                    }
                }
                FUN_40a170(&mat);
                FUN_405580(s->prim, 0, 0, -1, tmp, nb);
            }
        }
        else
        {
            for (Sub_m3hi *s = subs; cnt > 0; cnt--, s++)
            {
                int nb = s->count;
                Mat_m3hi *out = tmp;
                unsigned short *ids = s->ids;
                for (int k = nb; k > 0; k--, ids++, out++)
                {
                    unsigned short id = *ids;
                    if (lim > (short)(id & 0x7fff))
                    {
                        int slot;
                        FUN_40a170(&mat);
                        if (id & 0x8000)
                            slot = g_8573d0[id & 0x7fff];
                        else
                        {
                            slot = slots[(short)id];
                            Mat_m3hi *b = m->FUN_4f1ec0((short)id);
                            if (b)
                                FUN_40a220(b);
                        }
                        FUN_40a220(&pal[slot]);
                        FUN_40a0d0(out);
                    }
                }
                FUN_40a170(&mat);
                FUN_405580(s->prim, 0, 0, -1, tmp, nb);
            }
        }
    }
}
KEEP_FUNCTION(FUN_513e90)

// NONMATCHING: sibling of FUN_513e90 (same register allocation issue)
void FUN_514280(Model_m3hi *m, Mesh_m3hi *mesh, Mat_m3hi *bones)
{
    Mat_m3hi mat;
    Mat_m3hi tmp[4];
    int slots[256];
    Info_m3hi *info = m->FUN_4f1ef0();
    Mat_m3hi *pal = mesh->pal;
    int flags = g_712e38;
    int lim = (unsigned short)info->bones;
    Sub_m3hi *subs = mesh->subs;
    Part_m3hi *parts = mesh->parts;
    int i;
    for (i = 0; i < mesh->map_n; i++)
    {
        int k = mesh->map[i];
        if (k & 0x8000)
            g_8573d0[k & 0x7fff] = i;
        else
            slots[(short)k] = i;
    }
    if (flags & 1)
    {
        FUN_40a0d0(&mat);
        int cnt = mesh->parts_n;
        if (bones)
        {
            for (; cnt > 0; cnt--, parts++)
            {
                unsigned int id = parts->id;
                int idx = id & 0x7fff;
                if (lim > idx)
                {
                    if (id & 0x8000)
                    {
                        FUN_40a170(&mat);
                        FUN_40a220(&bones[idx]);
                    }
                    else
                    {
                        Mat_m3hi *b = m->FUN_4f1ec0(id);
                        if (b)
                        {
                            FUN_40a170(&mat);
                            FUN_40a220(b);
                        }
                        else
                            FUN_40a020();
                    }
                    FUN_405360(parts->prim, 0, 0, 0, -1, 0);
                }
            }
        }
        else
        {
            for (; cnt > 0; cnt--, parts++)
            {
                unsigned int id = parts->id;
                if (lim > (int)(id & 0x7fff))
                {
                    Mat_m3hi *b;
                    if (!(id & 0x8000) && (b = m->FUN_4f1ec0(id)) != 0)
                    {
                        FUN_40a170(&mat);
                        FUN_40a220(b);
                    }
                    else
                        FUN_40a020();
                    FUN_405360(parts->prim, 0, 0, 0, -1, 0);
                }
            }
        }
        FUN_40a170(&mat);
    }
    if (flags & 2)
    {
        FUN_40a0d0(&mat);
        int cnt = mesh->subs_n;
        if (bones)
        {
            for (Sub_m3hi *s = subs; cnt > 0; cnt--, s++)
            {
                int nb = s->count;
                Mat_m3hi *out = tmp;
                unsigned short *ids = s->ids;
                for (int k = nb; k > 0; k--, ids++, out++)
                {
                    unsigned short id = *ids;
                    if (lim > (short)(id & 0x7fff))
                    {
                        int slot;
                        FUN_40a170(&mat);
                        if (id & 0x8000)
                        {
                            slot = g_8573d0[id & 0x7fff];
                            FUN_40a220(&bones[id & 0x7fff]);
                        }
                        else
                        {
                            slot = slots[(short)id];
                            Mat_m3hi *b = m->FUN_4f1ec0((short)id);
                            if (b)
                                FUN_40a220(b);
                        }
                        FUN_40a220(&pal[slot]);
                        FUN_40a0d0(out);
                    }
                }
                FUN_40a170(&mat);
                FUN_405580(s->prim, 0, 0, -1, tmp, nb);
            }
        }
        else
        {
            for (Sub_m3hi *s = subs; cnt > 0; cnt--, s++)
            {
                int nb = s->count;
                Mat_m3hi *out = tmp;
                unsigned short *ids = s->ids;
                for (int k = nb; k > 0; k--, ids++, out++)
                {
                    unsigned short id = *ids;
                    if (lim > (short)(id & 0x7fff))
                    {
                        int slot;
                        FUN_40a170(&mat);
                        if (id & 0x8000)
                            slot = g_8573d0[id & 0x7fff];
                        else
                        {
                            slot = slots[(short)id];
                            Mat_m3hi *b = m->FUN_4f1ec0((short)id);
                            if (b)
                                FUN_40a220(b);
                        }
                        FUN_40a220(&pal[slot]);
                        FUN_40a0d0(out);
                    }
                }
                FUN_40a170(&mat);
                FUN_405580(s->prim, 0, 0, -1, tmp, nb);
            }
        }
    }
}
KEEP_FUNCTION(FUN_514280)

void FUN_42d280(int id, int x, int y, unsigned char flags, float scale, int extra);

// NONMATCHING: register allocation: EXE keeps the five digits in edi/ebp/ebx/esi/stack and spills the scaled row right after the clamp; 3052 keeps the row in esi and spills the thousands digit
void __stdcall FUN_51cc40(int value, int row)
{
    if (value > 99999)
        value = 99999;
    int y = (int)((float)row * 36.0f + 132.0f);
    int big[10] = {0x4405e6, 0x4405eb, 0x4405e5, 0x4405ea, 0x4405e4, 0x4405e9, 0x4405e3, 0x4405e8, 0x4405e7, 0x4405e2};
    int small[10] = {0x440602, 0x44060b, 0x440609, 0x440608, 0x440607, 0x44060a, 0x440606, 0x440605, 0x440604, 0x440603};
    char bigw[10] = {14, 8, 14, 14, 14, 14, 14, 14, 14, 14};
    char smallw[10] = {9, 5, 9, 9, 9, 9, 9, 9, 9, 9};
    unsigned int d4 = value / 10000;
    unsigned int d3 = (value - d4 * 10000) / 1000;
    unsigned int d2 = (value - (d4 * 10 + d3) * 1000) / 100;
    unsigned int d1 = (value - ((d4 * 10 + d3) * 10 + d2) * 100) / 10;
    unsigned int d0 = value - (((d4 * 10 + d3) * 10 + d2) * 10 + d1) * 10;
    if (value < 1000)
    {
        if (value < 100)
        {
            FUN_42d280(big[d1], 248, y, 0, 10.0f, -1);
            FUN_42d280(big[d0], 248 + bigw[d1], y, 0, 10.0f, -1);
        }
        else
        {
            FUN_42d280(big[d2], 248, y, 0, 10.0f, -1);
            FUN_42d280(big[d1], 248 + bigw[d2], y, 0, 10.0f, -1);
            FUN_42d280(big[d0], 248 + bigw[d2] + bigw[d1], y, 0, 10.0f, -1);
        }
    }
    else if (value < 10000)
    {
        int sy = y + 4;
        FUN_42d280(small[d3], 248, sy, 0, 10.0f, -1);
        FUN_42d280(small[d2], 248 + smallw[d3], sy, 0, 10.0f, -1);
        FUN_42d280(small[d1], 248 + smallw[d3] + smallw[d2], sy, 0, 10.0f, -1);
        FUN_42d280(small[d0], 248 + smallw[d3] + smallw[d2] + smallw[d1], sy, 0, 10.0f, -1);
    }
    else
    {
        y += 4;
        FUN_42d280(small[d4], 248, y, 0, 10.0f, -1);
        FUN_42d280(small[d3], 248 + smallw[d4], y, 0, 10.0f, -1);
        FUN_42d280(small[d2], 248 + smallw[d4] + smallw[d3], y, 0, 10.0f, -1);
        FUN_42d280(small[d1], 248 + smallw[d4] + smallw[d3] + smallw[d2], y, 0, 10.0f, -1);
        FUN_42d280(small[d0], 248 + smallw[d4] + smallw[d3] + smallw[d2] + smallw[d1], y, 0, 10.0f, -1);
    }
}
KEEP_FUNCTION(FUN_51cc40)

struct Vec3_m3hi
{
    float x, y, z;
};

struct RoadPos_m3hi
{
    int seg;
    int lane;
    short dist;
    char side;
    char pad;
    int f0c;
};

struct Spawn_m3hi
{
    int done;
    int kind;
    short dist;
    char side;
    unsigned char bb;
    unsigned char bc;
    char padd[3];
    int f10;
};

struct Traffic_m3hi
{
    char pad0[0x5c];
    RoadPos_m3hi road;
    char pad6c[0x1c4 - 0x6c];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    int kmh;
    char pad1f8[0x324 - 0x1f8];
    int kind;
    char pad328[0xb58 - 0x328];
    int fb58;
    int fb5c;
    short wb60;
    short wb62;
    char padb64[2];
    short wb66;
    char padb68[0xb70 - 0xb68];
    short wb70;
    char padb72[0xc5c - 0xb72];
    int flags;
    char padc60[0xd10 - 0xc60];
    int fd10;
    int fd14;
    int fd18;
};

struct Driver_m3hi
{
    char pad0[0x5c];
    RoadPos_m3hi road;
    int f6c_unused;
    char pad70[0x25e - 0x70];
    unsigned short w25e;
};

struct Driver2_m3hi
{
    char pad0[0x5c];
    char road[0xc];
    int car;
};

struct Mission_m3hi
{
    int type;
    int sub;
    char pad8[0x78 - 8];
    unsigned short target;
    short hits;
};

struct Ent_m3hi
{
    char pad0[0x58];
    Mission_m3hi *mission;
};

struct Slot2_m3hi
{
    Traffic_m3hi *car;
    char pad4[0x3c - 4];
};

extern int g_680ad8;
extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Slot2_m3hi g_799b38[];
extern int g_5e0c6c[];
extern int g_5e0c50[];
extern int g_5e0c34[];
extern int g_78024c;
extern float g_5a460c;

int FUN_440370(int);
void FUN_440110(int, int);
int FUN_470240(RoadPos_m3hi *, int, Vec3_m3hi *, Vec3_m3hi *, float *);
int FUN_44dc50(int);
void FUN_46e830(Traffic_m3hi *, int, int, char, Vec3_m3hi, Vec3_m3hi, float, RoadPos_m3hi *, int, short, int);

struct Spawner_m3hi
{
    char pad0[0x80];
    Ent_m3hi *ent;
    char pad84[0x7634 - 0x84];
    short w7634;
    char pad7636[2];
    int spawned;
    int tries;
    int f7640;
    char pad7644[0x7658 - 0x7644];
    int f7658;
    char pad765c[4];
    Driver_m3hi *me;

    Driver_m3hi *FUN_4fbb30();
    int FUN_4fbbb0(Spawn_m3hi *sp, Spawn_m3hi *other);
};

int Spawner_m3hi::FUN_4fbbb0(Spawn_m3hi *sp, Spawn_m3hi *other)
{
    int special = 0;
    int i;
    int slot;
    for (i = 0; i < g_680ad8; i++)
    {
        slot = g_680ad4 + i + 8;
        if (!(g_79fb48[slot] & 3) && !FUN_440370(slot))
            break;
    }
    if (i == g_680ad8)
        return 0;
    if (slot == 0x19a)
        return 0;
    short base = sp->dist;
    RoadPos_m3hi p = me->road;
    p.dist = w7634 + base;
    p.side = sp->side + 1;
    if (f7658 == 1 && other != sp)
    {
        Driver_m3hi *d = FUN_4fbb30();
        if (d)
            p.dist = (short)(*(short *)((char *)d + 0x64) - other->dist) + base;
    }
    Vec3_m3hi pos, dir;
    float speed;
    if (!FUN_470240(&p, 0, &pos, &dir, &speed))
    {
        sp->done = 1;
        spawned++;
        return 1;
    }
    FUN_440110(slot, 0x59);
    tries++;
    Traffic_m3hi *nc = g_799b38[slot].car;
    int kind = sp->kind;
    if (ent)
    {
        Mission_m3hi *m = ent->mission;
        if (m->type == 3 && m->sub == 1)
            kind = 0;
        if (m->type == 16 && m->sub == 6)
        {
            special = 1;
            if (sp->bb == m->target + 3)
                m->hits++;
        }
    }
    if (sp->bc)
        kind = 3;
    int model;
    switch (kind)
    {
    case 0:
    case 1:
        model = 0x2b;
        break;
    case 2:
        model = 0x1f;
        break;
    case 3:
    case 4:
        if (special)
            model = g_5e0c6c[slot % 3];
        else if (FUN_44dc50(*(int *)((char *)me + 0x68)) == 26)
            model = g_5e0c50[slot % 7];
        else
        {
            int n = 7;
            if (g_78024c == 1)
                n = 6;
            model = g_5e0c34[slot % n];
        }
        break;
    }
    char variant;
    switch (model)
    {
    case 0x2b:
        if (ent && ent->mission->type == 3 && ent->mission->sub == 1)
            variant = 2;
        else
            variant = slot % 2;
        break;
    case 0x26:
        variant = (char)slot % 2;
        break;
    default:
        variant = (char)slot % 3;
        break;
    }
    FUN_46e830(nc, slot, model, variant, pos, dir, speed, &p, 0, me->w25e + sp->dist, 1);
    nc->flags |= 0x40000;
    nc->wb70 = slot * 0x25;
    nc->kind = kind;
    nc->wb62 = 60;
    if (!f7640)
    {
        nc->fb58 = 18;
        nc->fb5c = 18;
        nc->speed = 0.0f;
        nc->kmh = 0;
    }
    else
    {
        FUN_470240(&nc->road, 0, &pos, &dir, &speed);
        nc->speed = speed;
        double t = speed;
        nc->kmh = (int)(t * g_5a460c);
        nc->fb58 = 0;
    }
    nc->fd10 = sp->bb;
    nc->fd14 = sp->bc;
    nc->fd18 = sp->f10;
    if (sp->bc == 1)
        nc->wb66 = 0;
    sp->done = 1;
    return 1;
}
KEEP_METHOD(int, Spawner_m3hi, FUN_4fbbb0, (Spawn_m3hi *, Spawn_m3hi *))
