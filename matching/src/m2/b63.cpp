#include "matching.h"

struct Bonus_45e2f0
{
    int drift;
    int pass;
    int air;
    int slip;
    int clean;
    int wall;
};

struct Hits_45e2f0
{
    unsigned int h[4];
};

struct Car_45e2f0
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x64 - 8];
    short line;
    char pad66[0x1c4 - 0x66];
    float speed;
    char pad1c8[0x24c - 0x1c8];
    Hits_45e2f0 hits;
    char pad25c[0x264 - 0x25c];
    float lateral;
    float grip;
    float slide;
    char pad270[0x2f0 - 0x270];
    unsigned int state;
    char pad2f4[0xd36 - 0x2f4];
    signed char boost;
    char padd37[0xdd4 - 0xd37];
    int target;
};

struct Slot_45e2f0
{
    Car_45e2f0 *car;
    char pad4[0x3c - 4];
};

extern Car_45e2f0 *g_799d18_b;
extern Slot_45e2f0 g_799b38_b[];
extern int g_7f23c4;
extern int g_7f1c80;
extern int g_7f1c64;
extern int g_7f1994;
extern int g_7f24e8;
extern int g_7f24ec;
extern int g_7f24f4;
extern int g_7f24f8;
extern int g_7f24fc;
extern int g_7f2500;
extern int g_7f2504;
extern int g_7f2508;
void FUN_45bd30(int, int, int);

// NONMATCHING: the EXE keeps the hit mask in ebp and car in edi (16-byte hit copy in the frame)
int FUN_45e2f0(Bonus_45e2f0 *b)
{
    Car_45e2f0 *car = g_799d18_b;
    int r = 0;
    if (!(car->flags & 0x80000) && !(car->state & 1))
    {
        if (car->flags & 0x4000000)
        {
            int v = b->slip;
            g_7f1c80 = g_7f23c4;
            g_7f23c4 -= v;
            g_7f24e8 += v;
            g_7f24ec++;
            g_7f24f4++;
            r = 1;
        }
        else if (car->flags & 0x500000)
        {
            int v = b->wall;
            g_7f1c80 = g_7f23c4;
            g_7f23c4 -= v;
            g_7f24e8 += v;
            g_7f2504++;
            r = 1;
        }
    }
    else
    {
        int kind = (car->state >> 2) & 0x1f;
        switch (kind)
        {
        case 1:
        case 2:
        case 5:
        case 6:
        case 12:
        case 13:
        case 14:
            g_7f1c80 = g_7f23c4;
            g_7f23c4 -= b->drift;
            g_7f1c64 = g_7f1994;
            if (kind == 1)
                FUN_45bd30(0x14d, 0x3c, 5);
            else
                FUN_45bd30(0x14e, 0x3c, 5);
            g_7f24e8 += b->drift;
            g_7f24ec++;
            g_7f24fc++;
            r = 1;
            break;
        case 3:
        case 4:
        case 7:
            if (car->target != 0x19a)
            {
                float mine = car->speed;
                float other = g_799b38_b[car->target].car->speed;
                if ((car->flags & 0x4000000) ? other > mine : mine > other)
                {
                    int v = b->pass;
                    g_7f1c80 = g_7f23c4;
                    g_7f23c4 -= v;
                    g_7f24e8 += v;
                    g_7f1c64 = g_7f1994;
                    FUN_45bd30(0x149, 0x3c, 5);
                    g_7f24f8++;
                }
                g_7f24ec++;
            }
            r = 1;
            break;
        }
    }
    Hits_45e2f0 hits = car->hits;
    if (!(hits.h[0] & 0x2f03f82))
    {
        g_7f24e8 += b->clean;
        g_7f2500++;
    }
    if (!(hits.h[1] & 0x2f03f82))
    {
        g_7f24e8 += b->clean;
        g_7f2500++;
    }
    if (!(hits.h[2] & 0x2f03f82))
    {
        g_7f24e8 += b->clean;
        g_7f2500++;
    }
    if (!(hits.h[3] & 0x2f03f82))
    {
        g_7f24e8 += b->clean;
        g_7f2500++;
    }
    if (car->flags & 0x20000)
    {
        g_7f24e8 += b->air;
        g_7f2508++;
    }
    return r;
}


extern Bonus_45e2f0 g_5b0174;
extern int g_7f2428;
extern int g_7f2538;
extern short g_7f253c;
extern int g_7f2540;
extern short g_7f2530;
extern short g_7f2532;
extern int g_7f2534;
extern int g_7f8afc;
void FUN_487d90(int, int);
void FUN_487dd0(int);

// NONMATCHING: 3052 subtracts the two short counters with 32-bit loads
void FUN_45eeb0()
{
    Car_45e2f0 *car = g_799d18_b;
    FUN_45e2f0(&g_5b0174);
    float a = (float)g_7f2538 * car->slide;
    float b = car->grip * car->lateral;
    int ok = 1;
    if (g_7f2428 == 0x17 && car->boost <= 0)
        ok = 0;
    if (a > 0.0f && 0.0f > b && ok)
    {
        short line = car->line;
        short last = g_7f253c;
        if (last < 0)
        {
            last = line - 1;
            g_7f253c = last;
        }
        if (line > last)
        {
            g_7f2540 += line - last;
            g_7f253c = line;
        }
        FUN_487d90(1, 5);
        FUN_487dd0(1);
    }
    else
        g_7f253c = -1;
    int score = (int)((float)g_7f2540 / ((short)(g_7f2532 - g_7f2530) * 0.9f) * 800000.0f);
    int best = g_7f2534;
    if (score > best)
    {
        best = score;
        g_7f2534 = best;
    }
    g_7f8afc = best - g_7f24e8;
}

KEEP_FUNCTION(FUN_45eeb0)
