// Game functions of the m3 share (gearbox shift lever animation).
#include "matching.h"

struct Item_m3hf
{
    int f0;
    char pad4[4];
    unsigned short state : 2;
    unsigned short rest8 : 14;
    unsigned char fa0 : 1;
    unsigned char fa1 : 7;
    char padb[0x10 - 0xb];
    short w10;
    short w12;
    char pad14;
    unsigned char b15;
    char pad16[0x18 - 0x16];
    char b18;
    char b19;
    char b1a;
    char pad1b[0x23 - 0x1b];
    char b23;
    char b24;
    char b25;
    char b26;
    char pad27[0x3c - 0x27];
    signed char b3c;
    signed char b3d;
    char b3e;
    char pad3f[0x58 - 0x3f];
    int f58;
    int f5c;
    int f60;
};

struct Desc_m3hf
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

struct Anim_m3hf
{
    int id;
    int start;
    int end;
};

struct Snd_m3hf
{
    char pad0[0x48];
    unsigned int f48;
    unsigned int f4c;
    char pad50[4];
    unsigned int f54[4];
    unsigned int f64[16];
};

struct Game_m3hf
{
    char pad0[0x518];
    int f518;
};

extern Desc_m3hf *g_84a240_hf;
extern Anim_m3hf g_5c7170_hf[];
extern Snd_m3hf *g_6898d8_hf;
extern int g_8449a0;
extern int g_84499c;
extern int g_844958;
extern int g_8449bc;
extern int g_8449c0;
extern int g_8449cc;
extern int g_8449d8;
extern char g_84a2a8;
extern float g_6898d0;

int FUN_428880(int);
void FUN_4285a0(int);
int FUN_428460(int, int, int, int, int);
void FUN_428800(int, float);
void FUN_4c2430();
Game_m3hf *FUN_4035f0();
void FUN_453720(int);
void FUN_453750(int);
int FUN_4c0bd0(int);
unsigned int FUN_4536f0(unsigned int);
int FUN_4bfb20();
int FUN_4493c0_s();
void FUN_424940(int);
void FUN_4c2ac0(int, unsigned char);

// NONMATCHING: needs 84a240 in globals_unaliased.txt and FUN_4493c0 opaque; EXE tests FUN_4536f0's result with cmp eax,ebx (zero register) where 3052 emits test
void FUN_4c3960(Item_m3hf *it)
{
    int dir = 0;
    if (it->state <= 1 && g_8449a0 >= 0 && FUN_428880(g_8449a0) == 3)
    {
        FUN_4285a0(g_8449a0);
        g_8449a0 = -1;
        Anim_m3hf *p;
        Anim_m3hf *q;
        if (!it->b3e)
        {
            p = &g_5c7170_hf[g_84a240_hf->f4];
            q = &g_5c7170_hf[g_84a240_hf->fc];
        }
        else
        {
            p = &g_5c7170_hf[g_84a240_hf->f8];
            q = &g_5c7170_hf[g_84a240_hf->f10];
        }
        if (!g_84a2a8)
        {
            g_8449a0 = FUN_428460(p->id, 12, 1, p->start, p->end);
            g_84a2a8 = 1;
        }
        else
        {
            g_84499c = FUN_428460(q->id, 12, 0, q->start, q->end);
            g_844958 = 0;
        }
    }
    FUN_4c2430();
    if (g_844958)
        return;
    if (it->state <= 1)
    {
        if (FUN_4035f0()->f518 <= 0)
            FUN_453720(0);
        if (FUN_4035f0()->f518 <= 0)
            FUN_453750(0);
        it->b18 = 0;
        if (g_8449a0 == -1)
            dir = FUN_4c0bd0(1);
        g_8449bc = -1;
        g_8449c0 = -1;
        if (it->w10 <= 0 && it->state == 0)
            it->state = 1;
        if ((FUN_4035f0()->f518 > 0 || !FUN_4536f0(8)) && !FUN_4bfb20() && it->state != 1)
        {
            Anim_m3hf *a;
            if (dir == -1)
            {
                if (!it->b3e)
                    return;
                it->b3e = 0;
                it->b1a = it->b19;
                it->b19 = 0;
                it->b18 = 1;
                a = &g_5c7170_hf[g_84a240_hf->f14];
                FUN_4285a0(g_84499c);
                FUN_4285a0(g_8449a0);
                g_8449a0 = FUN_428460(a->id, 12, 1, a->end, a->start);
                FUN_428800(g_8449a0, 0.0f - g_6898d0);
            }
            else if (dir == 1)
            {
                if (it->b3e == 1)
                    return;
                it->b3e = 1;
                it->b1a = it->b19;
                it->b19 = 1;
                it->b18 = 1;
                a = &g_5c7170_hf[g_84a240_hf->f14];
                FUN_4285a0(g_84499c);
                FUN_4285a0(g_8449a0);
                g_8449a0 = FUN_428460(a->id, 12, dir, a->start, a->end);
                FUN_428800(g_8449a0, g_6898d0);
            }
            else
                return;
            FUN_4493c0_s();
            FUN_424940(0x164);
            return;
        }
        it->b23 = it->b3e;
        int idx;
        if (!it->b3e)
        {
            unsigned int snd = g_6898d8_hf->f48;
            if (!FUN_4493c0_s() || snd < 6 || snd > 0x3f)
                FUN_424940(snd);
            idx = g_84a240_hf->f18;
        }
        else
        {
            unsigned int snd = g_6898d8_hf->f4c;
            if (!FUN_4493c0_s() || snd < 6 || snd > 0x3f)
                FUN_424940(snd);
            idx = g_84a240_hf->f1c;
        }
        Anim_m3hf *a = &g_5c7170_hf[idx];
        FUN_4285a0(g_84499c);
        g_84499c = -1;
        g_8449a0 = -1;
        g_8449a0 = FUN_428460(a->id, 12, 1, a->start, a->end);
        if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(8))
        {
            it->state = 3;
            it->b23 = -1;
        }
        else
            it->state = 2;
        it->w10 = 0;
        FUN_4493c0_s();
        FUN_424940(0x40);
        g_8449bc = -1;
        g_8449c0 = -1;
        Anim_m3hf *b = &g_5c7170_hf[it->f58];
        FUN_4285a0(g_8449cc);
        FUN_4285a0(g_8449d8);
        FUN_428460(it->f5c, 4, 3, b->start, b->end);
        FUN_428460(it->f60, 9, 3, b->start, b->end);
    }
    else
    {
        if (g_8449a0 >= 0 && FUN_428880(g_8449a0) != 3)
            return;
        FUN_4285a0(g_8449a0);
        it->fa0 = 1;
        if (it->state == 2)
            it->b15++;
        else if (it->state == 3)
        {
            it->b23 = -1;
            it->b15--;
        }
        FUN_4c2ac0(it->f0, it->b15);
        return;
    }
}
KEEP_FUNCTION(FUN_4c3960)

extern int g_8449d4;
extern int g_8449d0;
extern int g_8449c4;
extern int g_84a310;
extern unsigned char g_5c9510[];
extern Anim_m3hf g_5c79bc[];
extern int g_5c94fc[];
extern int g_5c9290[][6];
extern signed char g_5c9308[];

void FUN_4bf780();
void FUN_4bee60(unsigned int);

// NONMATCHING: FUN_4bee60 takes its argument in esi in the EXE (our LTCG passes ecx), so the EXE keeps the item in edi and pushes esi late
void FUN_4c3530(Item_m3hf *it)
{
    if (it->state <= 1 && g_8449d4 >= 0 && FUN_428880(g_8449d4) == 3)
    {
        FUN_4285a0(g_8449d0);
        FUN_4285a0(g_8449c4);
        FUN_4285a0(g_8449d4);
        g_8449d4 = -1;
        g_8449d0 = FUN_428460(0x2e001a, 4, 0, 0x1f, 0x5a);
        g_8449c4 = FUN_428460(0x2e001a, 7, 0, 0x1f, 0x3c);
        g_844958 = 0;
    }
    FUN_4c2430();
    g_8449bc = -1;
    g_8449c0 = -1;
    if (g_844958)
        return;
    if (g_84a310 > 0)
        g_84a310--;
    if (it->state <= 1)
    {
        if (it->w10 <= 0 && it->state == 0)
            it->state = 1;
        if ((FUN_4035f0()->f518 > 0 || !FUN_4536f0(8)) && !FUN_4bfb20() && it->state != 1)
        {
            int r;
            switch (it->b3e)
            {
            case 0:
                r = FUN_4c0bd0(1);
                if (r == -1)
                {
                    if (it->b3c <= 0)
                        return;
                    it->b3c--;
                }
                else if (r == 1)
                {
                    if (it->b3c >= 4)
                        return;
                    it->b3c++;
                }
                else
                    return;
                break;
            case 1:
                r = FUN_4c0bd0(1);
                if (r == -1)
                {
                    if (it->b3d <= 0)
                        return;
                    it->b3d--;
                }
                else if (r == 1)
                {
                    if (it->b3d >= g_5c9510[it->b3c] - 1)
                        return;
                    it->b3d++;
                    FUN_4bf780();
                }
                else
                    return;
                break;
            default:
                return;
            }
            if (!it->b3e)
            {
                Anim_m3hf *a = &g_5c79bc[it->b3c];
                FUN_4285a0(g_8449d0);
                g_8449d0 = FUN_428460(a->id, 6, 0, a->start, a->end);
            }
            FUN_4493c0_s();
            FUN_424940(0x164);
            return;
        }
        switch (it->b3e)
        {
        case 0:
        {
            FUN_4493c0_s();
            FUN_424940(0x40);
            signed char c = it->b3c;
            it->w10 = 600;
            it->w12 = 60;
            it->b3e = 1;
            it->b25 = c;
            unsigned int snd = g_6898d8_hf->f54[c];
            if (!FUN_4493c0_s() || snd < 6 || snd > 0x3f)
                FUN_424940(snd);
            g_84a310 = 60;
            if (it->b25 != 0 && it->b25 != 4)
                return;
            break;
        }
        case 1:
            break;
        default:
            return;
        }
        Anim_m3hf *b = &g_5c7170_hf[g_5c94fc[it->b3c]];
        FUN_4285a0(g_8449d0);
        FUN_4285a0(g_8449c4);
        FUN_4285a0(g_8449d4);
        g_8449d0 = -1;
        g_8449d4 = FUN_428460(0x2e001a, 4, 1, 0x1e1, 0x1fe);
        g_8449c4 = FUN_428460(0x2e001a, 7, 1, 0x3d, 0x5a);
        FUN_428460(b->id, 9, 3, b->start, b->end);
        signed char d = it->b3d;
        it->b26 = d;
        it->b24 = (char)g_5c9290[it->b3c][d];
        if (g_84a310 <= 0)
            FUN_4bee60(g_6898d8_hf->f64[g_5c9308[it->b3c * 6 + d]]);
        if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(8))
            it->state = 3;
        else
            it->state = 2;
        it->w10 = 0;
        FUN_4493c0_s();
        FUN_424940(0x40);
        return;
    }
    if (g_8449c4 >= 0 && FUN_428880(g_8449c4) != 3)
        return;
    FUN_4285a0(g_8449d0);
    FUN_4285a0(g_8449d4);
    FUN_4285a0(g_8449c4);
    g_8449d0 = -1;
    g_8449d4 = -1;
    g_8449c4 = -1;
    if (it->state == 2)
        it->b15++;
    else if (it->state == 3)
        it->b15--;
    it->fa0 = 1;
    FUN_4c2ac0(it->f0, it->b15);
}
KEEP_FUNCTION(FUN_4c3530)
