#include "matching.h"
struct SortKey
{
    int id;
    float value;
};

int __cdecl FUN_4772d0(const void *pa, const void *pb)
{
    const SortKey *a = (const SortKey *)pa;
    const SortKey *b = (const SortKey *)pb;
    if (a->id == b->id)
    {
        if (a->value == b->value)
            return 0;
        if (b->value > a->value)
            return 1;
        return -1;
    }
    return b->id - a->id;
}

struct TrafficA
{
    char pad[0xc36];
    unsigned char lane;
};

struct TrafficB
{
    char pad[0x3c];
    int whole;
    float best;
    char pad2[0x30];
    unsigned char lane;
};

// NONMATCHING: the EXE converts with fld + __ftol2 and gets the pointers in eax/esi.
void FUN_476480(TrafficB *b, TrafficA *a, float x)
{
    x = (float)(a->lane - b->lane) * 0.0f + x + 61.0f;
    if (x > b->best)
    {
        b->best = x;
        b->whole = (int)x;
    }
}
KEEP_FUNCTION(FUN_476480)

struct Control
{
    char pad[0x268];
    float speed;
    char pad2[0x10];
    int disabled;
    signed char gear;
};

void FUN_46eb40(Control *c)
{
    if (c->disabled == 0)
    {
        c->gear = (signed char)(int)c->speed / 4;
        if (c->gear > 5)
            c->gear = 5;
    }
    else
        c->gear = -1;
}

struct SlotDesc
{
    int a;
    int b;
    int c;
    int d;
    void (*callback)(int);
};

struct SlotState
{
    int pad0[2];
    int arg;
    int extra;
    SlotDesc desc;
};

struct Slot
{
    int pad0[4];
    SlotState state;
    int pad2[2];
};

struct SlotExtra
{
    int value;
    int pad[5];
};

extern SlotDesc g_59be78[];
extern SlotExtra g_59981c[];
extern unsigned char g_79fb48[];
extern Slot g_799b20[];

void FUN_440200(int i)
{
    unsigned char f = g_79fb48[i];
    if (f & 1)
    {
        g_79fb48[i] = f & ~1;
        return;
    }
    if (!(f & 2))
        return;
    g_79fb48[i] = 0;
    if (g_799b20[i].state.desc.callback)
        g_799b20[i].state.desc.callback(g_799b20[i].state.arg);
}

void *keep_46eb40 = (void *)FUN_46eb40;
void *keep_440200 = (void *)FUN_440200;
void *keep_4772d0 = (void *)FUN_4772d0;

void FUN_440110(int i, int k)
{
    SlotState *st = &g_799b20[i].state;
    g_79fb48[i] = g_79fb48[i] & 0xe7 | 1;
    st->desc.a = g_59be78[k].a;
    st->desc.b = g_59be78[k].b;
    st->desc.c = g_59be78[k].c;
    st->desc.d = g_59be78[k].d;
    st->desc.callback = g_59be78[k].callback;
    st->extra = g_59981c[i].value;
}

void FUN_49fa80(int, char, int, char, int);

// NONMATCHING: the EXE keeps 0x4081 in esi across the first call.
void FUN_440480(int a, int b)
{
    FUN_440110(8, 0x28);
    FUN_49fa80(8, 0, a, b, 0x4081);
}

// NONMATCHING: same as FUN_440480.
void FUN_4404b0(int a, int b)
{
    FUN_440110(8, 0x29);
    FUN_49fa80(8, 0, a, b, 0x4081);
}

KEEP_FUNCTION(FUN_440110)
KEEP_FUNCTION(FUN_440480)
KEEP_FUNCTION(FUN_4404b0)

struct Obj_slot_arg
{
    char pad[0x68];
    int a68;
};

void FUN_440bb0(int i, int v)
{
    g_799b20[i].state.desc.b = v;
}

void FUN_440bd0(int i, int v)
{
    g_799b20[i].state.extra = v;
}

KEEP_FUNCTION(FUN_440bb0)
KEEP_FUNCTION(FUN_440bd0)

struct Obj_slot_arg2
{
    char pad[0x64];
    short w64;
};

short FUN_4503a0(int i)
{
    return ((Obj_slot_arg2 *)g_799b20[i].state.arg)->w64;
}

KEEP_FUNCTION(FUN_4503a0)

struct SlotObj
{
    char pad[0x40];
    unsigned short timeA;
    char pad42[0x1a];
    int kind;
    char pad60[0x44];
    unsigned short timeB;
};
unsigned short FUN_43f370(void *);

char FUN_45c8e0(short lo, short hi, int kind)
{
    char count = 0;
    for (int i = 0; i < 250; i++)
    {
        if ((g_79fb48[32 + i] & 3) == 2)
        {
            SlotObj *o = (SlotObj *)g_799b20[32 + i].state.arg;
            if (o->kind == kind)
            {
                int t = FUN_43f370(kind != 0x12 ? (void *)&o->timeA : (void *)&o->timeB);
                if (t >= lo && t <= hi)
                    count++;
            }
        }
    }
    return count;
}


struct Entry_80fbd8
{
    int value;
    char rest[0xa0];
};
extern Entry_80fbd8 g_80fbd8[];

struct SlotCar
{
    char pad[0xc5c];
    unsigned int flags;
};

// NONMATCHING: the EXE keeps the store before the flag load (scheduling).
void FUN_47ed00(int i)
{
    int s = i + 9;
    g_80fbd8[i].value = 0;
    unsigned char f = g_79fb48[s];
    SlotCar *car = (SlotCar *)g_799b20[s].state.arg;
    if (f & 3)
        car->flags &= ~0x300000u;
}

struct SlotCar2
{
    char pad[0x74];
    int a74;
    float f78;
};
int FUN_4f0660();
int FUN_440b80();

void FUN_4a8c20()
{
    FUN_4f0660();
    FUN_440bd0(FUN_440b80(), 0x100);
    SlotCar2 *c = (SlotCar2 *)g_799b20[FUN_440b80()].state.arg;
    c->f78 = 0.0f;
    c->a74 = 0;
}

struct Course_80fb00
{
    char pad[0x4c];
    int slot;
    char rest[0xa0 - 0x50];
};
extern Course_80fb00 *g_80fb00_c;
extern int g_64e190;
extern void *g_799d18_v;

void *FUN_4773f0()
{
    Course_80fb00 *c = 0;
    if (g_80fb00_c && g_64e190 >= 0)
        c = &g_80fb00_c[g_64e190];
    if (!c)
        return g_799d18_v;
    int k = c->slot;
    if (k < 0)
        return 0;
    return (void *)g_799b20[k].state.arg;
}

struct SlotCar3
{
    char pad[0x300];
    float f300;
};

int __cdecl FUN_46e420(const void *pa, const void *pb)
{
    SlotCar3 *a = (SlotCar3 *)g_799b20[*(const int *)pa].state.arg;
    SlotCar3 *b = (SlotCar3 *)g_799b20[*(const int *)pb].state.arg;
    if (a->f300 > b->f300)
        return 1;
    return -1;
}

KEEP_FUNCTION(FUN_46e420)

struct SlotCar4
{
    char pad[0xd14];
    int state;
    int counter;
};

struct Obj_510b80
{
    void FUN_510b80(int);
};

// NONMATCHING: induction variable choice (index compare in the EXE).
void Obj_510b80::FUN_510b80(int)
{
    for (int i = 1; i < 24; i++)
    {
        if ((g_79fb48[i + 8] & 3) == 2)
        {
            SlotCar4 *c = (SlotCar4 *)g_799b20[i + 8].state.arg;
            if (c->state == 5)
                c->counter++;
        }
    }
}

KEEP_METHOD(void, Obj_510b80, FUN_510b80, (int))

void FUN_440180(int i, int k)
{
    SlotState *st = &g_799b20[i].state;
    FUN_440110(i, k);
    if (g_79fb48[i] & 1)
    {
        if (st->desc.a)
            ((void (*)(int))st->desc.a)(st->arg);
        g_79fb48[i] = g_79fb48[i] & 0xfe | 2;
    }
}
KEEP_FUNCTION(FUN_440180)

unsigned int FUN_4af5a0();
extern SlotState *g_7a01d0_cur;

void FUN_4400c0()
{
    int i;
    if (FUN_4af5a0())
    {
        for (i = 0; i < 410; i++)
        {
            SlotState *st = &g_799b20[i].state;
            g_7a01d0_cur = st;
            if (g_79fb48[i] & 2)
            {
                void (*f)(int) = (void (*)(int))st->desc.d;
                if (f)
                    f(st->arg);
            }
        }
    }
}
KEEP_FUNCTION(FUN_4400c0)


struct Car_4b0330
{
    char pad0[0xb64];
    short timer;
    char padb66[0xf6];
    unsigned int flags;
};
extern int g_680ad4;

void FUN_4b0330()
{
    int i;
    for (i = g_680ad4 + 8; i < 32; i++)
    {
        if (g_79fb48[i] & 3)
        {
            Car_4b0330 *c = (Car_4b0330 *)g_799b20[i].state.arg;
            if (!(c->flags & 1))
            {
                c->timer = 60;
                c->flags |= 1;
            }
        }
    }
}
KEEP_FUNCTION(FUN_4b0330)

struct Car_4793c0
{
    char pad0[0x5c];
    int track[1];
    char pad60[0xff0];
    float progress;
};
int FUN_46f990(int *, int *);

int __cdecl FUN_4793c0(const void *pa, const void *pb)
{
    Car_4793c0 *a = (Car_4793c0 *)g_799b20[*(const int *)pa].state.arg;
    Car_4793c0 *b = (Car_4793c0 *)g_799b20[*(const int *)pb].state.arg;
    float d = (float)FUN_46f990(a->track, b->track) + a->progress - b->progress;
    if (0.0f > d)
        return 1;
    return -1;
}
KEEP_FUNCTION(FUN_4793c0)

void FUN_440a10(int start, int n)
{
    int i;
    for (i = start; i < start + n; i++)
        g_79fb48[i] |= 0x10;
}
KEEP_FUNCTION(FUN_440a10)

void FUN_440a30(int start, int n)
{
    int i;
    for (i = start; i < start + n; i++)
        g_79fb48[i] &= 0xef;
}
KEEP_FUNCTION(FUN_440a30)

void FUN_4401d0(int i);

void FUN_4f0ba0()
{
    int i;
    for (i = 0x134; i < 0x15c; i++)
    {
        if ((g_79fb48[i] & 3) == 2)
            FUN_4401d0(i);
    }
}
KEEP_FUNCTION(FUN_4f0ba0)

struct Rand24_4fc460
{
    void FUN_4fc460(int n);
};

struct Base_521930
{
    void FUN_521930();
};

struct Times_4f0030
{
    char pad0[0xe];
    short lap[7];
    short best[7];
    char rest[0x1c];
};

struct Car_510be0
{
    char pad0[0x5c];
    char block5c[8];
    short position;
    char pad66[0x28e];
    int f2f4;
    char pad2f8[0x874];
    char fb6c;
    char padb6d[0x1a3];
    int fd10;
    int state;
};

struct Info_510be0
{
    int id;
    int type;
    char pad8[8];
    Times_4f0030 times;
    char pad56[4];
    void *handle;
    char pad60[4];
    short f64;
    short f66;
    char pad68[0xc];
    float step;
    int lo;
    int hi;
};

struct Player_510be0
{
    char pad0[8];
    int state;
    char padc[0x18];
    int kind;
    float score;
    char pad2c[8];
    int bonus;
    char pad38[0x20];
    Info_510be0 *info;
};

struct Race_510be0
{
    char pad0[0x80];
    Player_510be0 *player;
    char pad84[0x110];
    int f194;
    int f198;
    int f19c;
    char pad1a0[0x73f0];
    int f7590;
    char pad7594[0xc4];
    int f7658;
    char pad765c[4];
    Car_510be0 *car;
};

struct Mode_510be0
{
    void *vtable;
    Race_510be0 *race;
    int id;
    int timer;
    int count;
    int f14;
    int f18;

    void FUN_510be0();
};

void FUN_429780(int id, int *a, int *b);
void FUN_521270(void *h, int v);
void FUN_5212a0(void *h, int v);
Times_4f0030 *FUN_4f0030(void *src, int i);
void FUN_4ef870(Times_4f0030 *t);
int FUN_44fe40();
void FUN_424940(int id);
extern int g_5b02e0[3];
extern const float g_6addc4;

// NONMATCHING: the 80.0f load and the loop pointer register are scheduled differently
void Mode_510be0::FUN_510be0()
{
    ((Base_521930 *)this)->FUN_521930();
    if (!race)
        return;
    Player_510be0 *p = race->player;
    if (!p)
        return;
    Info_510be0 *info = p->info;
    if (!info || !race->car || info->id != id)
        return;
    if (p->state == 1)
    {
        FUN_429780(0x2c00e5, &f14, &f18);
        f18 = 0x1a;
        timer = 0;
        count = 0;
        if (info->handle && info->type == 1)
        {
            FUN_521270(info->handle, 1);
            FUN_5212a0(info->handle, 2);
        }
        info->times = *FUN_4f0030(race->car->block5c, 0);
        short *t = info->times.lap;
        for (int n = 7; n; n--, t++)
        {
            if (info->type == 1)
            {
                if (info->f64 == -1)
                {
                    *t = 0xa5;
                    goto copy;
                }
            }
            else if (info->f64 == -1)
            {
                *t = 0x96;
                goto copy;
            }
            *t = info->f64;
        copy:
            t[7] = *t;
        }
        FUN_4ef870(&info->times);
        race->f19c = 1;
        if (info->f66 == -1)
            ((Rand24_4fc460 *)race)->FUN_4fc460(0x19);
        else
            ((Rand24_4fc460 *)race)->FUN_4fc460(info->f66);
        race->f7658 = 1;
    }
    else if (p->state == 2)
    {
        if (info->type == 2)
            ((Obj_510b80 *)this)->FUN_510b80((int)p);
    }
    else if (p->state == 3)
    {
        race->f194 = 1;
        if (info->type == 2)
            race->f198 = 1;
        if (info->type != 1)
            race->car->fd10 = 1;
        info->step = 80.0f / (float)info->lo;
        if (info->type == 2)
            ((Obj_510b80 *)this)->FUN_510b80((int)p);
    }
    if (p->state == 4)
    {
        int *arg = &g_799b20[9].state.arg;
        for (int i = 1; i < 24; i++, arg += 15)
        {
            if ((g_79fb48[i + 8] & 3) != 2)
                continue;
            Car_510be0 *c = (Car_510be0 *)*arg;
            if (c->state == 1)
            {
                if (c->position - race->car->position == 7 && timer >= 60)
                {
                    FUN_424940(g_5b02e0[FUN_44fe40() % 3]);
                    timer = 0;
                }
                if (c->fb6c && !c->f2f4)
                {
                    p->score += info->step;
                    race->f7590 = 1;
                    count++;
                }
            }
            else if (c->fb6c && !c->f2f4)
            {
                p->score += info->step;
                race->f7590 = 1;
                count++;
            }
        }
        timer++;
        if (info->type == 2)
            ((Obj_510b80 *)this)->FUN_510b80((int)p);
    }
    else if (p->state == 5)
    {
        race->f7658 = 0;
        race->f19c = 0;
        FUN_4ef870(0);
        race->car->fd10 = 0;
        if (p->kind == 6)
        {
            int n = count;
            int add = 0;
            if (n > info->lo)
            {
                if (n < info->hi)
                    add = (int)((float)(n - info->lo) / (float)(info->hi - info->lo) * 7e+01f);
                else
                    add = (n - info->hi + 14) * 5;
            }
            p->bonus += add;
        }
    }
}
KEEP_METHOD(void, Mode_510be0, FUN_510be0, ())
