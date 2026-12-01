#include "matching.h"
#include <string.h>
extern const float g_62818c;
extern const float g_5a29ec;

struct Car_482e80
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char course;
};

struct Box_5ba4ec
{
    float max_x, max_y, max_z;
    float min_x, min_y, min_z;
    char pad18[0x24 - 0x18];
};

struct Cam_482e80
{
    char pad0[0xe0];
    float x, y, z;
    char padec[0x354 - 0xec];
    int inside;
};

extern Car_482e80 *g_799d18_c482e80;
extern Box_5ba4ec g_5ba4ec[];
void FUN_4a2ba0(Car_482e80 *);

void FUN_482e80(Cam_482e80 *cam)
{
    Car_482e80 *car = g_799d18_c482e80;
    car->flags &= ~0x10;
    cam->inside = 0;
    Box_5ba4ec *b = &g_5ba4ec[car->course];
    if (!(cam->x > b->max_x) && !(cam->y > b->max_y))
    {
        float z = cam->z - 1.0f;
        if (!(z > b->max_z) && !(b->min_x > cam->x) && !(b->min_y > cam->y) && !(b->min_z > z))
        {
            car->flags |= 0x10;
            cam->inside = 1;
        }
    }
    FUN_4a2ba0(car);
}

struct Obj_4561e0
{
    char pad0[0x1054];
    int id;
};

struct Spawn_456000
{
    int id;
    float a, b, c, d, e, f;
};

struct Chan_7dd140
{
    int type;
    int id;
    float x;
    float y;
    char pad10[0x104 - 0x10];
};

struct Slot_7dd140
{
    Chan_7dd140 ch[3];
};

extern int g_7f1938;
extern Slot_7dd140 g_7dd140[];
Spawn_456000 *FUN_456000(int id, int key);

static inline void SetChan_7dd140(Chan_7dd140 *c, float x, float y, int id)
{
    c->type = 0;
    c->x = x;
    c->y = y;
    c->id = id;
}

void FUN_4561e0(Obj_4561e0 *o)
{
    int id = o->id;
    Spawn_456000 *e = FUN_456000(id, g_7f1938);
    if (!e)
        return;
    SetChan_7dd140(&g_7dd140[id].ch[0], e->a, e->c, e->id);
    SetChan_7dd140(&g_7dd140[id].ch[1], e->b, e->d, e->id);
    SetChan_7dd140(&g_7dd140[id].ch[2], e->e, e->f, e->id);
}

struct CarRef_451220
{
    char pad0[0x68];
    int key;
};

struct Slot_799b38_451220
{
    CarRef_451220 *car;
    char pad4[0x3c - 4];
};

struct Car_451220
{
    int slot;
    char pad4[0x5c - 4];
    int block;
    char pad60[0x25d - 0x60];
    unsigned char flags25d;
};

extern int g_780258;
extern unsigned int g_7d38e8;
extern int g_7d39a0[];
extern Slot_799b38_451220 g_799b38_s451220[];
void FUN_45a0a0();
int FUN_456d10();
void FUN_450490(int);
int FUN_44c940(int);
bool FUN_44b7b0(int);
void FUN_451140(int, int);

// NONMATCHING: needs FUN_44c940/44b7b0 without /GL; then g_7d39a0[k] is loaded before the flag store (0.80)
void FUN_451220(Car_451220 *car)
{
    if (g_780258 == 4)
    {
        FUN_45a0a0();
        FUN_450490(FUN_456d10());
    }
    if (!(g_7d38e8 & 8) || (g_7d38e8 & 1))
        return;
    int k = FUN_44c940(g_799b38_s451220[car->slot].car->key);
    if (FUN_44b7b0(car->block) || !(car->flags25d & 0xc))
        return;
    g_7d38e8 = (g_7d38e8 & ~8) | 1;
    if (g_7d39a0[k] != 2)
        return;
    if (car->flags25d & 8)
        FUN_451140(k, 1);
    else
        FUN_451140(k, 0);
}

struct Steer_5a7c30
{
    int accel;
    int start;
    int decel;
    int decel_div;
    float f10;
    float f14;
};

extern signed char g_7c24cb;
extern Steer_5a7c30 g_5a7c30[];
extern "C" int __cdecl abs(int);
#pragma intrinsic(abs)

int FUN_4537c0(int target, int cur)
{
    Steer_5a7c30 *s = &g_5a7c30[g_7c24cb];
    int d = target - cur;
    if (!d)
        return target;
    int step;
    if (target * cur >= 0 && abs(target) > abs(cur))
    {
        step = d;
        if (step < -s->accel)
            step = -s->accel;
        else if (step > s->accel)
            step = s->accel;
        if (!cur)
        {
            step = step / s->start;
            if (!step)
                step = d > 0 ? 1 : -1;
        }
    }
    else
    {
        step = d / s->decel_div;
        if (!step)
            step = d > 0 ? 1 : -1;
        if (step < -s->decel)
            step = -s->decel;
        else if (step > s->decel)
            step = s->decel;
    }
    return step + cur;
}

struct Car_4506b0
{
    char pad0[0x14];
    float pos[3];
    char pad20[0x5c - 0x20];
    char spot[0x16c - 0x5c];
    float f16c[6];
    char spot184[0x1c0 - 0x184];
    int track;
};

void FUN_4a4440(int, void *, void *, float *, float *);

float FUN_4506b0(Car_4506b0 *car)
{
    float a0;
    float a1;
    FUN_4a4440(car->track, car->spot, car->pos, &a1, &a0);
    float d = 0.0f - a0;
    FUN_4a4440(car->track, car->spot184, car->f16c, &a1, &a0);
    float r = 0.0f - d / (d - (0.0f - a1));
    if (-2.0f > r)
        r = -2.0f;
    else if (r > 2.0f)
        r = 2.0f;
    return r;
}

struct BlockA0
{
    char pad0[0x4c];
    int key;
    char pad50[0x70 - 0x50];
    unsigned char index;
    char pad71[0xa0 - 0x71];
};

extern BlockA0 *g_80fb00;
extern int g_80fb04;

BlockA0 *FUN_476380(int key)
{
    int idx = -1;
    BlockA0 *b = g_80fb00;
    for (int i = 0; i < g_80fb04; i++, b++)
    {
        if (b->key == key)
        {
            idx = b->index;
            break;
        }
    }
    return &g_80fb00[idx];
}

struct Packed_470050
{
    short x;
    short z;
    short y : 12;
    short wide : 1;
    unsigned short pad : 3;
};

struct Node_470050
{
    float x, y, z;
    float w;
    int f10;
};


void FUN_470050(Node_470050 *out, const Packed_470050 *in)
{
    out->x = in->x * g_5a29ec * g_62818c;
    out->y = in->y * g_5a29ec * g_62818c;
    out->z = in->z * g_5a29ec * g_62818c;
    if (in->wide)
        out->w = -3.691162f;
    else
        out->w = 1.3840332f;
    out->f10 = 0;
}

struct Info_455010
{
    int f0;
    int count;
    char pad8[0x5c - 8];
};

extern int g_680ad4;
extern char g_5a916c[];
extern char g_5a915c[];
extern char g_5a9148[];
extern char g_5a9130[];
extern char g_5a9114[];
extern char g_5a9100[];
extern char g_5a90f0[];
extern char g_5a90dc[];
void FUN_49a650(...);
void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cb90(int, int);
void FUN_42cce0(const char *, ...);

void FUN_455010(unsigned int flags)
{
    Info_455010 info;
    FUN_49a650(&info);
    FUN_42ca60(0);
    FUN_42ccb0(5);
    FUN_42cb90(3, 0xb);
    FUN_42cce0(g_5a916c);
    FUN_42cb90(3, 0xe);
    if (info.count > g_680ad4 || (flags & 0x100000))
        FUN_42cce0(g_5a915c, g_680ad4);
    if (flags & 0x2000000)
        FUN_42cce0(g_5a9148);
    if (flags & 0x20000000)
        FUN_42cce0(g_5a9130);
    if (flags & 0x10000000)
        FUN_42cce0(g_5a9114);
    if (flags & 0x40000000)
        FUN_42cce0(g_5a9100);
    if (flags & 0x200000)
        FUN_42cce0(g_5a90f0);
    if (flags & 0x80000)
        FUN_42cce0(g_5a90dc);
}

struct Curve_4f6250
{
    char data[0x28];
};

struct Quad_455c30
{
    int a, b, c, d;
};

struct Lane_455c30
{
    int f0;
    int f4;
    int f8;
    Curve_4f6250 c0c[6];
    char padfc[0x124 - 0xfc];
    Curve_4f6250 c124;
    char pad14c[0x174 - 0x14c];
    Curve_4f6250 c174[3];
    char pad1ec[0x214 - 0x1ec];
    Quad_455c30 q214;
    short w224;
    char b226;
    char b227;
    Curve_4f6250 c228[4];
    char pad2c8[0x2f0 - 0x2c8];
    Curve_4f6250 c2f0;
    int f318;
    int pad31c;
    int f320;
    int f324;
    int f328;
    short w32c;
};

void FUN_4f6250(Curve_4f6250 *);

static inline void Clear_455c30(Lane_455c30 *l)
{
    memset(&l->q214, 0, sizeof(l->q214));
    l->w224 = 0;
    l->b226 = 0;
    l->b227 = 0;
    l->f318 = 0;
}

// NONMATCHING: the argument cleanup lands four stores earlier than in the EXE (0.98)
void FUN_455c30(Lane_455c30 *l)
{
    FUN_4f6250(&l->c0c[0]);
    FUN_4f6250(&l->c0c[1]);
    FUN_4f6250(&l->c0c[2]);
    FUN_4f6250(&l->c0c[3]);
    FUN_4f6250(&l->c0c[4]);
    FUN_4f6250(&l->c0c[5]);
    FUN_4f6250(&l->c124);
    FUN_4f6250(&l->c174[0]);
    FUN_4f6250(&l->c174[1]);
    FUN_4f6250(&l->c174[2]);
    FUN_4f6250(&l->c228[0]);
    FUN_4f6250(&l->c228[1]);
    FUN_4f6250(&l->c228[2]);
    FUN_4f6250(&l->c228[3]);
    FUN_4f6250(&l->c2f0);
    Clear_455c30(l);
    l->f0 = 0;
    l->f4 = 0;
    l->f8 = -1;
    l->f320 = 0;
    l->f324 = 0;
    l->f328 = 0;
    l->w32c = 0;
}

struct Filter_455d50
{
    int n;
    int last;
    float f8;
    float prev;
    float avg;
    float hist[60];
};

// NONMATCHING: store scheduling of prev/f8 and the remainder-loop add order differ (0.89)
void FUN_455d50(Filter_455d50 *f, int t, float v, float w)
{
    if (t <= f->last)
        return;
    float rate = (v - f->prev) / (t - f->last);
    f->last = t;
    f->f8 = w;
    f->avg = 0.0f;
    f->prev = v;
    for (int i = f->n; i > 0; i--)
    {
        f->hist[i] = f->hist[i - 1];
        f->avg += f->hist[i];
    }
    f->hist[0] = rate;
    f->avg = (f->avg + rate) / (f->n + 1.0f);
    f->n++;
    if (f->n >= 0x3b)
        f->n = 0x3b;
}

struct Car_450cc0
{
    char pad0[0x68];
    int key;
};

extern unsigned int g_7d39f0;
extern int g_7d3948;
extern float g_62812c;
extern int g_7d3990;
extern int g_7d394c;
extern int g_7d3880;
extern int g_7c24c0;
extern unsigned char g_84490c;
char FUN_43f860();
unsigned char FUN_456d60();
int FUN_456dc0(int a, int b, int c);
int FUN_46c500();
int FUN_44dc70(int, int, int);
void FUN_4f2b20(int);

// NONMATCHING: the EXE keeps the new total in ecx and reloads g_780258 into eax (0.91)
void FUN_450cc0(Car_450cc0 *car)
{
    int key = car->key;
    int mode;
    if (FUN_43f860())
        mode = 0;
    else if (g_780258 == 4)
        mode = 2;
    else
        mode = g_7c24c0;
    if (FUN_456d60() > 1 || g_780258 == 4)
    {
        if (g_7d39f0 & 8)
            FUN_4f2b20((int)(g_7d3948 * g_62812c));
        if (FUN_456dc0(g_7d3990, (int)&key, (g_7d39f0 >> 3) & 1))
            g_7d39f0 |= 8;
        else
            g_7d39f0 &= ~8;
    }
    if (!(g_7d39f0 & 8))
        return;
    g_7d3990++;
    int m = g_780258;
    g_84490c = 1;
    int d;
    if (m == 6)
        d = g_7d394c + 0xf3c;
    else if (FUN_46c500())
        d = FUN_44dc70(m, key, mode);
    else
    {
        if (m == 7)
            m = 0;
        d = g_7d394c + FUN_44dc70(m, key, mode);
    }
    g_7d394c = d - g_7d3880;
    g_7d3880 = 0;
    if (g_780258 != 4)
        FUN_4f2b20((int)(g_7d3948 * g_62812c));
}

struct Table_800da8
{
    short magic;
    unsigned short count;
    Packed_470050 items[(0x1030 - 4) / 6];
};

extern Table_800da8 g_800da8[];

char FUN_476280(int flag, Node_470050 *out, int which, unsigned short id)
{
    if (flag || which < 0 || which >= 2)
        return -1;
    Table_800da8 *t = &g_800da8[which];
    if (t->magic != 0x4f53 || id >= t->count)
        return -1;
    Packed_470050 *p = &t->items[id];
    if (p->wide)
        return -1;
    char lane = (char)p->pad;
    if (out)
        FUN_470050(out, p);
    return lane;
}

struct Vec3i_7de3b0
{
    int a, b, c;
};

struct Vec3f_7edfb0
{
    float x, y, z;
};

struct Peer_7df1d0
{
    int f0;
    char pad4[0x18 - 4];
    float f18;
    float f1c;
    char pad20[0x2c - 0x20];
};

struct Item_4f5380
{
    int id;
    char pad4[0x20 - 4];
};

struct Slot_7dec1c
{
    char pad0[0x18];
};

extern Vec3i_7de3b0 g_7de3b0[];
extern int g_7debfc[];
extern int g_7ee030[];
extern int g_7ee210[];
extern Peer_7df1d0 g_7df1d0[];
extern Vec3f_7edfb0 g_7edfb0[];
extern int g_7ee050[];
extern Lane_455c30 g_7dfc58[];
extern int g_7e15d8[];
extern int g_7de390[];
extern int g_7f184c[];
extern int g_7e16c8[];
extern int g_7ee010[];
extern int g_7dece8[0x108];
extern int g_7df1cc;
extern int g_7de410;
extern int g_7de388;
extern int g_7df19c;
extern int g_7e16ec;
extern int g_7df330;
extern int g_7f1848;
extern int g_7de790;
extern int g_7ee23c;
extern int g_7debf4;
extern int g_7debf8;
extern int g_7f1880;
extern int g_7f187c;
extern int g_7e16e8;
extern int g_7f1874;
extern unsigned short g_7f186c;
extern int g_7f1870;
extern int g_7f1878;
extern int g_7dec34;
extern int g_7dec4c;
extern int g_7dec64;
extern int g_7dec7c;
extern int g_7dec94;
extern int g_7decac;
extern int g_7decc4;
extern int g_7decdc;
extern float g_7ee208;
extern int g_7f1840;
int FUN_4f5390();
Item_4f5380 *FUN_4f5380();
void FUN_455ef0();

void FUN_459210()
{
    int n = FUN_4f5390();
    Item_4f5380 *items = FUN_4f5380();
    for (int i = 0; i < 8; i++)
    {
        g_7de3b0[i].a = 0;
        g_7de3b0[i].b = 0;
        g_7de3b0[i].c = 0;
        g_7debfc[i] = 0x7fffffff;
        g_7ee030[i] = 1;
        g_7ee210[i] = 0;
        g_7df1d0[i].f18 = 0.0f;
        g_7df1d0[i].f0 = 0;
        g_7df1d0[i].f1c = 0.0f;
        g_7edfb0[i].x = 0.0f;
        g_7edfb0[i].y = 0.0f;
        g_7edfb0[i].z = 0.0f;
        g_7ee050[i] = 0;
        FUN_455c30(&g_7dfc58[i]);
        g_7e15d8[i] = 1;
        g_7de390[i] = 0;
        g_7f184c[i] = 0;
        g_7e16c8[i] = 0;
        g_7ee010[i] = 0;
    }
    memset(g_7dece8, 0, sizeof(g_7dece8));
    g_7df1cc = 0;
    g_7de410 = 0;
    g_7de388 = -1;
    g_7df19c = 0;
    g_7e16ec = 0;
    g_7df330 = 0;
    g_7f1848 = 6;
    g_7de790 = 0;
    g_7ee23c = 0;
    g_7debf4 = 0;
    g_7debf8 = 0;
    g_7f1880 = 0;
    g_7f187c = 0;
    g_7e16e8 = 0;
    g_7f1874 = 0;
    g_7f186c = 0xffff;
    g_7f1870 = 0;
    g_7f1878 = 0;
    g_7dec34 = 0;
    g_7dec4c = 0;
    g_7dec64 = 0;
    g_7dec7c = 0;
    g_7dec94 = 0;
    g_7decac = 0;
    g_7decc4 = 0;
    g_7decdc = 0;
    g_7ee208 = 0.0f;
    g_7f1840 = 0;
    for (int k = 0; k < n; k++)
        g_7ee010[k] = items[k].id;
    FUN_455ef0();
}

KEEP_FUNCTION(FUN_459210)
