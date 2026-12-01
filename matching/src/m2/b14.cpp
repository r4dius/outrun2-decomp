#include "matching.h"
#include <string.h>

struct Car_4b7200
{
    char pad[0x10];
    char id;
    char pad11[0x64 - 0x11];
    unsigned short progress;
};

struct Entry_4b7200
{
    Car_4b7200 *car;
    char pad[0x38];
};

struct Rank_4b7200
{
    unsigned short progress;
    char id;
    char pad;
};

extern int g_842834;
extern Entry_4b7200 g_799b38_e4b7200[];
extern char g_842844;
extern char g_842845;
extern char g_842846;
extern char g_842847;

void FUN_4b7200()
{
    if (g_842834 > 0)
    {
        g_842834--;
        return;
    }
    Rank_4b7200 r[4];
    r[0].progress = g_799b38_e4b7200[8].car->progress;
    r[0].id = g_799b38_e4b7200[8].car->id;
    r[1].progress = g_799b38_e4b7200[9].car->progress;
    r[1].id = g_799b38_e4b7200[9].car->id;
    r[2].progress = g_799b38_e4b7200[10].car->progress;
    r[2].id = g_799b38_e4b7200[10].car->id;
    r[3].progress = g_799b38_e4b7200[11].car->progress;
    r[3].id = g_799b38_e4b7200[11].car->id;
    for (int k = 0; k < 4; k++)
    {
        for (int j = k + 1; j < 4; j++)
        {
            if (r[k].progress < r[j].progress)
            {
                Rank_4b7200 t = r[j];
                r[j] = r[k];
                r[k] = t;
            }
        }
    }
    g_842844 = r[0].id;
    g_842845 = r[1].id;
    g_842846 = r[2].id;
    g_842847 = r[3].id;
    g_842834 = 30;
}

KEEP_FUNCTION(FUN_4b7200)

extern int g_83daf0;
void FUN_424600();
void FUN_4276b0();
void FUN_427db0();
void FUN_42deb0(int, int);
int FUN_42df90();
int FUN_4299a0();
void FUN_42ca00();
int FUN_45a310();
void FUN_44da00(int, int);
void FUN_488b80();
void FUN_496130();
void FUN_4ef280();
void FUN_43f8c0(int);

void FUN_49e6a0()
{
    switch (g_83daf0)
    {
    case 0:
        FUN_424600();
        FUN_4276b0();
        FUN_427db0();
    case 1:
        g_83daf0 = 2;
    case 2:
        FUN_42deb0(0, 8);
        FUN_42deb0(3, 8);
        FUN_42deb0(0x17, 8);
        g_83daf0 = 3;
    case 3:
        if (!FUN_42df90())
            return;
        if (!FUN_4299a0())
            return;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        g_83daf0 = 9;
    case 9:
        FUN_42ca00();
    case 10:
        g_83daf0 = 11;
    case 11:
        if (!FUN_45a310())
            return;
        g_83daf0 = 12;
    case 12:
        FUN_44da00(0, 0);
        FUN_488b80();
        FUN_496130();
        FUN_4ef280();
        FUN_43f8c0(0x20);
    }
}

KEEP_FUNCTION(FUN_49e6a0)

struct Pair_4b53f0
{
    int used;
    int ptr;
};

struct Node_4b53f0
{
    char pad[0xc];
    int fc;
    char pad10[0x38 - 0x10];
    Pair_4b53f0 *pairs;
    int count;
    Node_4b53f0 *children;
};

struct Ctx_4b53f0
{
    char pad[0x60];
    int base;
};

void FUN_4b53f0(Ctx_4b53f0 *c, Node_4b53f0 *n)
{
    if (n->fc)
        n->fc += c->base;
    if (n->pairs)
        n->pairs = (Pair_4b53f0 *)((char *)n->pairs + c->base);
    if (n->children)
        n->children = (Node_4b53f0 *)((char *)n->children + c->base);
    Pair_4b53f0 *p = n->pairs;
    if (p)
    {
        if (p[0].used)
            p[0].ptr += c->base;
        if (p[1].used)
            p[1].ptr += c->base;
        if (p[2].used)
            p[2].ptr += c->base;
        if (p[3].used)
            p[3].ptr += c->base;
        if (p[4].used)
            p[4].ptr += c->base;
        if (p[5].used)
            p[5].ptr += c->base;
        if (p[6].used)
            p[6].ptr += c->base;
        if (p[7].used)
            p[7].ptr += c->base;
        if (p[8].used)
            p[8].ptr += c->base;
        if (p[9].used)
            p[9].ptr += c->base;
    }
    for (int i = 0; i < n->count; i++)
        FUN_4b53f0(c, &n->children[i]);
}

KEEP_FUNCTION(FUN_4b53f0)

struct Vec4_4a8d80
{
    float x, y, z, w;
};

struct Light_4a8d80
{
    int pad[2];
    Vec4_4a8d80 diffuse;
    char pad18[0x28 - 0x18];
    Vec4_4a8d80 ambient;
};

struct Obj_4a8d80
{
    char pad[0x64];
    int model;
    char pad68[0x78 - 0x68];
    int frame;
};

Light_4a8d80 *FUN_4082b0(int, int, int);
void FUN_410740();
void FUN_4107a0(Light_4a8d80 *);
void FUN_409f90(void *);
void FUN_4044a0();
void FUN_4044e0(int);
void FUN_4056d0(int, int, int, int);
void FUN_4044c0();
void FUN_40a010();

void FUN_4a8d80(Obj_4a8d80 *o)
{
    Light_4a8d80 *l = FUN_4082b0(2, 0, 0);
    Vec4_4a8d80 *d = &l->diffuse;
    Vec4_4a8d80 *a = &l->ambient;
    Vec4_4a8d80 saved_d = *d;
    Vec4_4a8d80 saved_a = *a;
    d->x = 0.0f;
    d->y = 0.0f;
    d->z = 0.0f;
    a->x = 0.18f;
    a->y = 0.18f;
    a->z = 0.18f;
    FUN_410740();
    FUN_4107a0(l);
    FUN_409f90(o);
    FUN_4044a0();
    FUN_4044e0(8);
    FUN_4056d0(o->model, o->frame, 0, -1);
    FUN_4044c0();
    FUN_40a010();
    *d = saved_d;
    *a = saved_a;
}

KEEP_FUNCTION(FUN_4a8d80)

struct Car_4b0490
{
    char pad[0xc36];
    unsigned char rank;
};

struct Entry_4b0490
{
    Car_4b0490 *car;
    char pad[0x38];
};

struct Sound_4b0490
{
    char pad[0x14];
    int id;
};

struct Snd_7f9460
{
    void FUN_505ca0(int, int);
};

extern int g_78026c;
extern int g_8421c0;
extern Sound_4b0490 *g_8421d4;
extern int g_686258;
extern Snd_7f9460 g_7f9460;
extern Entry_4b0490 g_799b38_e4b0490[];
int FUN_45af80(int, float, float);
int FUN_45af90(int, float, float);
void FUN_4bdaa0(Car_4b0490 *, Car_4b0490 *, int);

// NONMATCHING: block order of the 3/4 and 5 cases differs.
void FUN_4b0490()
{
    if (g_78026c != 0x10)
        return;
    switch (g_8421c0)
    {
    case 3:
    case 4:
        if (g_8421d4)
            g_7f9460.FUN_505ca0(g_8421d4->id, FUN_45af80(0, 1.0f, 1.0f));
        break;
    case 5:
    {
        Car_4b0490 *me = g_799b38_e4b0490[8].car;
        for (int k = 0; k < 3; k++)
        {
            for (int j = 9; j < 24; j++)
            {
                if (g_799b38_e4b0490[j].car->rank == k)
                {
                    FUN_4bdaa0(me, g_799b38_e4b0490[j].car, k);
                    break;
                }
            }
        }
        if (g_8421d4)
        {
            g_7f9460.FUN_505ca0(g_8421d4->id, FUN_45af80(0, 1.0f, 1.0f));
            g_7f9460.FUN_505ca0(g_686258, FUN_45af90(0, 1.0f, 1.0f));
        }
        break;
    }
    }
}

KEEP_FUNCTION(FUN_4b0490)

extern int g_686980;
extern int g_68697c;
extern int g_842814;
extern int g_842810;
int FUN_453720(int);
int FUN_453750(int);

// NONMATCHING: the EXE keeps zero in ebx and the bounds in edx/edi; 3052 uses immediates.
int FUN_4b0f10()
{
    int x = FUN_453720(0);
    FUN_453750(0);
    int lo = g_686980;
    int hi = g_68697c;
    int result = 0;
    int held;
    if (x > lo && x < hi)
    {
        if (++g_842814 > 50)
        {
            g_686980 = lo = -15;
            g_68697c = hi = 15;
            g_842814 = 0;
        }
        held = 0xffff;
        g_842810 = held;
    }
    else
    {
        held = g_842810;
        if (held < 0xffff)
            g_842810 = ++held;
    }
    if ((x >= 120 && held > 3) || (x <= -120 && held > 3) || (x >= 60 && held > 10) || (x <= -60 && held > 10) ||
        (x >= hi && held > 45) || (x <= lo && held > 45))
    {
        g_842814 = 0;
        g_842810 = 0;
        if (x > 0)
        {
            g_68697c = 15;
            g_686980 = -65;
            return 1;
        }
        g_686980 = -15;
        g_68697c = 65;
        return -1;
    }
    return result;
}

KEEP_FUNCTION(FUN_4b0f10)

struct Car_49b470
{
    int pad;
    unsigned int flags;
};

extern Car_49b470 *g_799d18_c49b470;
extern int g_780258;
extern char g_836ce0;
extern int g_836d1c_i;
extern int g_836d20;
extern int g_67f638;
extern char g_836d18;
void FUN_428600();
void FUN_43f900(int);
void FUN_440a10(int, int);
void FUN_4ef550(int);
int FUN_450240();
void FUN_427630();
void FUN_45aef0();
void FUN_49a130();
void FUN_427700(int);
int FUN_428320(int, int, int);

void FUN_49b470()
{
    FUN_428600();
    FUN_43f900(0xf0);
    FUN_440a10(0x16a, 0x15);
    FUN_4ef550(g_780258);
    if (FUN_450240() == 6 || FUN_450240() == 7)
    {
        Car_49b470 *c = g_799d18_c49b470;
        g_836ce0 = 0;
        FUN_427630();
        FUN_428600();
        FUN_440a10(8, 0x18);
        FUN_440a10(0x186, 1);
        FUN_440a10(0x187, 1);
        FUN_440a10(0x20, 0xfa);
        FUN_440a10(0x11a, 0x1a);
        if ((c->flags & 0x80000000) == 0x80000000)
            FUN_440a10(0x16a, 0x15);
        FUN_45aef0();
        FUN_49a130();
        FUN_427700(0x1a1);
    }
    memset(&g_836d1c_i, 0, 8);
    g_67f638 = FUN_428320(0x2b004d, 1, 5);
    g_836d18 = 0;
}

KEEP_FUNCTION(FUN_49b470)
