#include "matching.h"
#include <string.h>

extern int g_78026c;
extern int g_780258;
int FUN_49eed0();
short FUN_49b2d0();
void FUN_408310();
void FUN_4517d0();
void FUN_449f50();
void FUN_44a000();
void FUN_4518c0();

void FUN_44a890()
{
    switch (g_78026c)
    {
    case 3:
        if (FUN_49eed0() == 1)
            goto idle;
    case 13:
    case 14:
        if (g_780258 == 3 || g_780258 == 4)
        {
            if (FUN_49b2d0() == 360)
                break;
        }
        else if (FUN_49b2d0() == 300)
            break;
    case 10:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 23:
    case 24:
    case 27:
    case 28:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
        FUN_4517d0();
        FUN_449f50();
        FUN_44a000();
        break;
    default:
    idle:
        FUN_4518c0();
        break;
    }
    FUN_408310();
}

KEEP_FUNCTION(FUN_44a890)

struct Slot_799b30
{
    int f0;
    int index;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int pad24;
    int f28;
    int f2c;
    int f30;
    int pad34[2];
};

struct Spawn_599808
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
};

struct Pal_59be78
{
    int a;
    int b;
    int c;
    int d;
    int e;
};

extern Slot_799b30 g_799b30[];
extern Spawn_599808 g_599808[];
extern Pal_59be78 g_59be78[];
extern unsigned char g_79fb48[];

// NONMATCHING: the EXE bases its induction pointers at slot + 0x14 and spawn + 4
void FUN_440bf0()
{
    for (int i = 0; i < 410; i++)
    {
        Slot_799b30 *e = &g_799b30[i];
        Spawn_599808 *s = &g_599808[i];
        memset(e, 0, sizeof(*e));
        g_79fb48[i] = 0;
        e->f0 = s->f0;
        e->f8 = s->f4;
        e->f28 = s->f8;
        e->index = i;
        e->fc = s->f14;
        e->f2c = s->fc;
        e->f30 = s->f10;
        if (s->fc)
        {
            e->f10 = g_59be78[s->f10].a;
            e->f14 = g_59be78[s->f10].b;
            e->f18 = g_59be78[s->f10].c;
            g_79fb48[i] = 1;
            e->f1c = g_59be78[s->f10].d;
            e->f20 = g_59be78[s->f10].e;
            e->fc = s->f14;
        }
    }
}

KEEP_FUNCTION(FUN_440bf0)
