#include "matching.h"

struct Item_m3gw
{
    int f0;
    char pad4[4];
    unsigned short state : 2;
    unsigned short rest8 : 14;
    unsigned char fa0 : 1;
    unsigned char fa1 : 7;
    char padb[0x10 - 0xb];
    short w10;
    char pad12[0x15 - 0x12];
    unsigned char b15;
    char pad16[0x18 - 0x16];
    char b18;
    char sel;
    char prev;
    char b1b;
    char pad1c;
    char b1d;
    char b1e;
};

struct Desc_m3gw
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
};

struct Anim_m3gw
{
    int id;
    int start;
    int end;
};

struct Slot_m3gw
{
    int f0;
    int f4;
    char b8;
    char pad9[3];
};

struct Pad_m3gw
{
    char pad0[0x518];
    int f518;
};

struct Car_m3gw
{
    char pad0[0x12];
    char b12;
};

extern Desc_m3gw *g_5c91dc[];
extern Slot_m3gw *g_5c9204[];
extern Anim_m3gw g_5c7170[];
extern int g_5c70a8[][10];
extern int g_5c9408[];
extern int *g_6898d8_gw;
extern int g_689aac[];
extern int g_689abc[];
extern int g_689afc[];
extern int g_8449cc;
extern int g_8449c4;
extern int g_84497c;
extern int g_844980;
extern int g_844984;
extern int g_844958;
extern int g_84a2b8;
extern float g_84a20c;
extern float g_84a280;
extern float g_84a284;
extern int g_780258;
extern Slot_m3gw *g_84a208_gw;
extern int g_84a218;
extern int g_8449ec;
extern int g_8449bc;
extern int g_8449c0;
extern short g_84494c;
extern int g_84a214;
extern int g_84a2e0;
extern int g_689b24;
extern int g_84a2e8_gw[10];
extern int g_84a2d8;
extern int g_84a2dc;
extern int g_84a2e4;
extern char g_84494e;
extern int g_844948;
extern int g_844928;
extern int g_844954;
extern char g_84a2a4;
extern Car_m3gw *g_799d18_gw;
extern char g_844a08[];

Pad_m3gw *FUN_4035f0();
int FUN_4536c0(int);
int FUN_4536f0(int);
int FUN_4bfac0();
int FUN_4bfb20();
int FUN_428460(int id, int a, int b, int c, int d);
void FUN_428800(int h, float v);
void FUN_4285a0(int h);
int FUN_428880(int h);
unsigned char FUN_455ad0();
unsigned char FUN_455b00(int);
unsigned char FUN_456d60();
signed char FUN_4591f0(int);
int FUN_4493c0();
void FUN_424940(int);
void FUN_49a650_v();
void FUN_48b130(unsigned char);
void FUN_4c2ac0(int, unsigned char);
void FUN_4401d0(int);
void FUN_440330(int, int);
void FUN_44fd00();
void FUN_42ebf0();
void FUN_44fcc0(int);
void FUN_4489c0();
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_4f2210();
void FUN_4c0eb0(Item_m3gw *it, int mode, int flag);
void FUN_4bf260();
void **FUN_449fa0(int i);
void FUN_4bf340(char mode, int slot);
int FUN_4bf370(char mode, int target);
void FUN_4bf2e0(int x);
int FUN_448980();
int FUN_4f21b0();
void FUN_4c2430();
void FUN_429530(int id, float x, float y, int layer, int frame);

void FUN_4bf030(Item_m3gw *it)
{
    Desc_m3gw *d = g_5c91dc[it->sel];
    if (g_8449cc >= 0 && FUN_428880(g_8449cc) == 3)
    {
        Anim_m3gw *a = &g_5c7170[d->f8];
        FUN_4285a0(g_8449cc);
        if (g_844958)
        {
            FUN_4285a0(g_8449c4);
            int id;
            if (g_780258 != 3 && g_780258 != 4)
                id = 0x2e0019;
            else
                id = g_689aac[FUN_455b00(FUN_455ad0())];
            g_8449c4 = FUN_428460(id, 7, 2, (int)g_84a280, (int)g_84a284);
        }
        g_8449cc = FUN_428460(a->id, 3, 0, a->start, a->end);
        g_844958 = 0;
    }
    if (g_84497c >= 0 && FUN_428880(g_84497c) == 3)
    {
        FUN_4285a0(g_84497c);
        g_84497c = -1;
        if (g_84a2b8 != -1)
        {
            Anim_m3gw *a = &g_5c7170[g_84a2b8];
            if (g_84a20c > 0.5f)
            {
                g_844980 = FUN_428460(a->id, 4, 1, a->start, a->end);
                FUN_428800(g_844980, g_84a20c);
            }
            else
            {
                g_844980 = FUN_428460(a->id, 4, 1, a->end, a->start);
                FUN_428800(g_844980, g_84a20c);
            }
            return;
        }
        Anim_m3gw *a = &g_5c7170[d->f1c];
        g_844984 = FUN_428460(a->id, 4, 0, a->start, a->end);
        g_84a2b8 = -1;
        g_84a20c = 1.0f;
    }
    if (g_844980 >= 0 && FUN_428880(g_844980) == 3)
    {
        FUN_4285a0(g_844980);
        g_844980 = -1;
        Anim_m3gw *a = &g_5c7170[d->f1c];
        g_844984 = FUN_428460(a->id, 4, 0, a->start, a->end);
        g_84a2b8 = -1;
        g_84a20c = 1.0f;
    }
}

// NONMATCHING: EXE keeps &g_5c91dc[sel] and the sound id in stack slots across the calls
int FUN_4bfbd0(Item_m3gw *it)
{
    if (!((FUN_4035f0()->f518 <= 0 && FUN_4536f0(8)) || FUN_4bfb20() || it->state == 1))
        return 0;
    char s = it->sel;
    Desc_m3gw **pd = &g_5c91dc[s];
    if (!(FUN_4035f0()->f518 <= 0 && FUN_4536f0(8)))
    {
        volatile unsigned int snd = g_6898d8_gw[g_5c9408[s]];
        if (!FUN_4493c0() || snd < 6 || snd > 0x3f)
            FUN_424940(snd);
    }
    FUN_4285a0(g_8449c4);
    FUN_4285a0(g_8449cc);
    FUN_4285a0(g_84497c);
    FUN_4285a0(g_844980);
    FUN_4285a0(g_844984);
    g_8449c4 = -1;
    g_8449cc = -1;
    g_84497c = -1;
    g_844980 = -1;
    int id;
    if (g_780258 != 3 && g_780258 != 4)
        id = 0x2e001a;
    else
        id = g_689abc[FUN_455b00(FUN_455ad0())];
    g_8449c4 = FUN_428460(id, 3, 1, g_5c7170[(*pd)->f10].start, g_5c7170[(*pd)->f10].end);
    it->b1d = s;
    it->b1e = (char)g_5c70a8[g_84a218][s];
    FUN_48b130(*(unsigned char *)*pd);
    if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(8))
    {
        it->state = 3;
        FUN_49a650_v();
        it->w10 = 0;
        return 1;
    }
    it->state = 2;
    FUN_4493c0();
    FUN_424940(0x40);
    it->w10 = 0;
    return 1;
}

// NONMATCHING: LTCG passes the item in eax (EXE: edi) and the EXE compares results against the zero in ebx
void FUN_4c1ac0(Item_m3gw *it)
{
    if (FUN_4035f0()->f518 <= 0 && FUN_4536c0(0x10))
    {
        if (g_84494e < 10)
            g_84494e++;
        else
        {
            g_844948 = 1;
            g_844928 = 1;
            g_84a208_gw = g_5c9204[it->sel];
            g_84a2a4 = 1;
            int d = FUN_4bfac0();
            if ((FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x400)) || (FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x800)) || d)
            {
                int v;
                if (!(FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x800)) && d >= 0)
                    v = g_844954 + 1;
                else
                    v = g_844954 - 1;
                g_844954 = v;
                if (v < 0)
                {
                    char k = 0;
                    do
                        k++;
                    while (g_84a208_gw[k].f0);
                    g_844954 = k - 1;
                }
                else if (!g_84a208_gw[v].f0)
                    g_844954 = 0;
            }
        }
    }
    else
    {
        if (g_84494e > 0 && g_84494e < 10)
        {
            g_844954++;
            g_844948 = 1;
            if (!g_84a208_gw[g_844954].f0)
                g_844954 = 0;
        }
        g_844928 = 0;
        g_84494e = 0;
    }
    FUN_4c0eb0(it, 0, 1);
    if (it->b18)
    {
        Desc_m3gw *d = g_5c91dc[it->prev];
        FUN_4285a0(g_84497c);
        FUN_4285a0(g_844980);
        FUN_4285a0(g_844984);
        g_84497c = -1;
        g_844980 = -1;
        g_844984 = -1;
        switch (it->b18)
        {
        case 1:
        {
            Anim_m3gw *a = &g_5c7170[d->fc];
            g_844954 = 0;
            g_84a208_gw = g_5c9204[it->sel];
            FUN_4285a0(g_8449cc);
            g_8449cc = FUN_428460(0x2e0017, 3, 1, a->start, a->end);
            FUN_428800(g_8449cc, 1.0f);
            break;
        }
        case 2:
        {
            Anim_m3gw *a = &g_5c7170[d->f4];
            g_844954 = 0;
            g_84a208_gw = g_5c9204[it->sel];
            FUN_4285a0(g_8449cc);
            g_8449cc = FUN_428460(0x2e0017, 3, 1, a->end, a->start);
            FUN_428800(g_8449cc, -1.0f);
            break;
        }
        }
        FUN_4493c0();
        FUN_424940(1);
    }
    FUN_4bf260();
    if (!g_84a2d8)
        return;
    if (g_84a2dc)
    {
        g_84a208_gw = g_5c9204[it->sel];
        g_799d18_gw->b12 = g_84a208_gw[g_844954].b8;
    }
    if (it->b18)
    {
        FUN_4401d0(0x181);
        FUN_440330(8, 0x18);
        g_84a2dc = 0;
        g_84a2e4 = 1;
        return;
    }
    if (g_84a2e4 == 1)
    {
        g_84a2e4 = 2;
        *FUN_449fa0(1) = g_844a08;
        *FUN_449fa0(2) = g_844a08;
        return;
    }
    if (g_84a2e4 == 2)
    {
        g_84a2e4 = 3;
        return;
    }
    if (g_84a2e4 == 3)
    {
        char s = it->sel;
        Desc_m3gw *d = g_5c91dc[s];
        if (g_84a2e8_gw[g_689afc[s]] == 2)
        {
            Slot_m3gw *t = g_5c9204[s];
            g_84a208_gw = t;
            if (!g_84a218)
            {
                FUN_4bf340(t->b8, d->f0);
                g_84a2dc = 1;
                g_84a2e4 = 0;
            }
            else
            {
                FUN_4bf340(t[FUN_4bf370(s, g_8449ec)].b8, d->f0);
                g_84a2e4 = 0;
            }
        }
    }
}

int FUN_4c2c60(Item_m3gw *it)
{
    if (g_8449c4 >= 0)
    {
        if (FUN_428880(g_8449c4) != 3)
            return 0;
        g_84494c = 1;
    }
    FUN_4285a0(g_8449c4);
    FUN_4285a0(g_8449cc);
    if (it->state == 2)
        it->b15++;
    else
        it->b15 = 8;
    it->fa0 = 1;
    FUN_4c2ac0(it->f0, it->b15);
    FUN_4401d0(0x181);
    FUN_440330(8, 0x18);
    FUN_44fd00();
    FUN_42ebf0();
    FUN_44fcc0(0);
    FUN_4489c0();
    FUN_44c3d0();
    FUN_44a1a0();
    FUN_4f2210();
    g_84a214 = 12;
    return 1;
}

// NONMATCHING: register choice for the inlined rank loop and the helper conventions differ
void FUN_4c2d20(Item_m3gw *it)
{
    if (g_84a2e0 == 0)
    {
        FUN_4bf2e0(g_5c91dc[it->sel]->f0);
        g_689b24 = 0;
        g_84a2e8_gw[0] = 0;
        g_84a2e8_gw[1] = 0;
        g_84a2e8_gw[2] = 0;
        g_84a2e8_gw[3] = 0;
        g_84a2e8_gw[4] = 0;
        g_84a2e8_gw[5] = 0;
        g_84a2e8_gw[6] = 0;
        g_84a2e8_gw[7] = 0;
        g_84a2e8_gw[8] = 0;
        g_84a2e8_gw[9] = 0;
        g_84a2e0++;
        return;
    }
    if (g_84a2e0 == 1)
    {
        if (FUN_448980() && FUN_4f21b0())
            g_84a2e0++;
        return;
    }
    if (g_84a2e0 == 2)
    {
        char s = it->sel;
        Slot_m3gw *t = g_5c9204[s];
        Desc_m3gw *d = g_5c91dc[s];
        g_84a208_gw = t;
        if (!g_84a218)
        {
            FUN_4bf340(t->b8, d->f0);
            g_84a2dc = 1;
        }
        else
        {
            g_8449ec = g_5c70a8[g_84a218][s];
            FUN_4bf340(t[FUN_4bf370(s, g_8449ec)].b8, d->f0);
        }
        g_84a2e0++;
        g_84a2d8 = 1;
        return;
    }
    if (it->state <= 1)
        FUN_4bf030(it);
    FUN_4c2430();
    g_8449bc = -1;
    g_8449c0 = -1;
    if (g_844958)
        return;
    if (it->b1b == 0 || it->b1b == 1)
        FUN_429530(0x2e0005, 0.0f, 0.0f, 10, 0);
    else
        FUN_429530(0x2c00e2, 0.0f, 0.0f, 10, 0);
    if (FUN_456d60() > 1)
    {
        char i = 0;
        if (FUN_456d60())
        {
            do
            {
                if (i != FUN_455ad0())
                {
                    char rank = FUN_455b00(i);
                    char ahead = 0;
                    char j = 0;
                    if (FUN_456d60())
                    {
                        do
                        {
                            if (j != FUN_455ad0() && j != i && FUN_455b00(j) < rank)
                                ahead++;
                            j++;
                        } while (j < FUN_456d60());
                    }
                    int col = FUN_4591f0(i);
                    if (col < 0 || col >= 10)
                        col = 0;
                    float xs[10];
                    xs[0] = 35.0f;
                    xs[1] = 434.0f;
                    xs[2] = 320.0f;
                    xs[3] = 377.0f;
                    xs[4] = 491.0f;
                    xs[5] = 92.0f;
                    xs[6] = 263.0f;
                    xs[7] = 149.0f;
                    xs[8] = 206.0f;
                    xs[9] = 548.0f;
                    FUN_429530(0x2e0056, ahead * 19.0f + xs[col], 385.0f, 10, rank);
                }
                i++;
            } while (i < FUN_456d60());
        }
    }
    if (it->state <= 1)
    {
        if (it->w10 <= 0 && it->state == 0)
            it->state = 1;
        if (FUN_4bfbd0(it) == 1)
            return;
        FUN_4c1ac0(it);
        FUN_48b130(*(unsigned char *)g_5c91dc[it->sel]);
    }
    else
        FUN_4c2c60(it);
}

KEEP_FUNCTION(FUN_4c2d20)
