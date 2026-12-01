// Game functions from 0x482f20 upwards (twenty-third batch).
#include "matching.h"

struct Sel_4c2ac0
{
    int *list;
    char pad4[6];
    unsigned char fa;
    char padb[0xa];
    signed char f15;
    char pad16[2];
    char f18;
    char pad19[0x3c - 0x19];
    unsigned short f3c;
    unsigned short f3e;
    int f40;
};
extern Sel_4c2ac0 *g_799c28;
extern int g_8449a8;
extern int g_8449bc;
extern int g_8449c0;
void FUN_4c0de0();
void FUN_4c2570();
void FUN_4bf3b0();
void FUN_4c2610();
void FUN_4c0110();
void FUN_4bffc0();
int FUN_428460(int, int, int, int, int);

void FUN_4c2ac0(int *list, signed char k)
{
    int v = list[k];
    for (;;)
    {
        switch (v)
        {
        case 1:
        {
            Sel_4c2ac0 *o = g_799c28;
            o->fa |= 1;
            o->f15++;
            v = o->list[o->f15];
            break;
        }
        default:
            return;
        case 11:
            FUN_4c0de0();
            return;
        case 5:
            FUN_4c2570();
            return;
        case 6:
            FUN_4bf3b0();
            return;
        case 8:
            FUN_4c2610();
            return;
        case 9:
            g_8449a8 = FUN_428460(0x2e0050, 9, 1, 0, 0xd);
            g_8449bc = -1;
            g_8449c0 = -1;
            return;
        case 4:
            FUN_4c0110();
            return;
        case 2:
            FUN_4bffc0();
            return;
        }
    }
}
KEEP_FUNCTION(FUN_4c2ac0)

int FUN_4493c0();
void FUN_424940(unsigned int);

// NONMATCHING: custom convention: the EXE passes the value in esi; with only FUN_4c2b70 defined LTCG picks ecx (callers 4c30b0, 4c3530 still missing)
void FUN_4bee60(unsigned int v)
{
    if (!FUN_4493c0() || v < 6 || v > 0x3f)
        FUN_424940(v);
}

struct Snd_6898d8
{
    char pad0[0xf0];
    unsigned int ff0;
};
extern Snd_6898d8 *g_6898d8;
extern int g_84a210;
extern int g_84a244;
extern int g_84a218;
extern int g_5c8be0[];
void FUN_455ab0();
int FUN_47f110();
void FUN_4b89b0();
void FUN_4285a0(int);
int FUN_455b40();
unsigned char FUN_456d60();
int FUN_428320(int, int, int);

// NONMATCHING: follows FUN_4bee60's convention (esi argument)
void FUN_4c2b70(Sel_4c2ac0 *s)
{
    FUN_455ab0();
    switch (s->f3c)
    {
    case 1:
        g_84a244 = FUN_47f110();
        if (!g_84a210)
        {
            if (!g_84a244 && s->f3e++ != 0x78)
                return;
            FUN_4b89b0();
        }
        FUN_4285a0(s->f40);
        s->fa |= 1;
        s->f15++;
        s->f3c = 3;
        s->f18 = 0;
        FUN_4c2ac0(s->list, s->f15);
        return;
    case 0:
        if (FUN_455b40())
        {
            s->f3c = 1;
            if (FUN_456d60() <= 1)
            {
                g_84a218 = 0;
                s->list = g_5c8be0;
                g_84a244 = FUN_47f110();
                if (!g_84a210 && !g_84a244)
                {
                    s->f40 = FUN_428320(0x2e004e, 7, 1);
                    FUN_4bee60(g_6898d8->ff0);
                }
            }
        }
        return;
    }
}
KEEP_FUNCTION(FUN_4c2b70)

struct Cur_4d86f0
{
    int index;

    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Bar_446050
{
    char pad0[0x18];

    void FUN_446050();
    void FUN_446010();
};

struct Game_m5c
{
    char pad0[0x218];
    int f218;
};
Game_m5c *FUN_4035f0_m5c();
int FUN_4536f0(int);

struct Scr_4d86f0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    Cur_4d86f0 cur;
    char pad38[0x6dc - 0x38];
    Bar_446050 bars[4];
    char pad73c[0x9ac - 0x73c];
    int f9ac;
    int f9b0;
    int f9b4;

    void FUN_4d76f0();
    int FUN_4d86f0();
};

int Scr_4d86f0::FUN_4d86f0()
{
    int sel = cur.index;
    cur.FUN_48dda0();
    if (FUN_4035f0_m5c()->f218 == 3)
    {
        if (sel >= 0)
            sel++;
        if (sel >= 2)
            sel++;
    }
    switch (v5(1))
    {
    case 0:
        if (FUN_4536f0(1))
        {
            f9ac++;
            f9b0 = 2;
        }
        return 0;
    case 1:
        FUN_4d76f0();
        f9ac++;
        f9b4 = 0;
        f9b0 = 1;
        return 0;
    case 2:
        cur.FUN_48dc10(1);
        return 0;
    case 4:
        cur.FUN_48dc60(1);
        return 0;
    case 3:
        switch (sel)
        {
        case 0:
            bars[0].FUN_446050();
            return 0;
        case 1:
            bars[1].FUN_446050();
            return 0;
        case 2:
            bars[2].FUN_446050();
            return 0;
        case 3:
            bars[3].FUN_446050();
            return 0;
        }
        return 0;
    case 5:
        switch (sel)
        {
        case 0:
            bars[0].FUN_446010();
            return 0;
        case 1:
            bars[1].FUN_446010();
            return 0;
        case 2:
            bars[2].FUN_446010();
            return 0;
        case 3:
            bars[3].FUN_446010();
            return 0;
        }
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d86f0, FUN_4d86f0, ())
