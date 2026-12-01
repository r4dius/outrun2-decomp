// Game functions of the m3 share (ninety-sixth batch).
#include "matching.h"

extern float g_6addac[7];
extern float g_6ade24[];
void FUN_424940(int);

struct Lap_4ffe10
{
    char pad0[0x24];
    int rank;
    float f28;
    float f2c;
    char pad30[0x40 - 0x30];
    int f40;
    int f44;
    int f48;
};

struct Race_4ffe10
{
    int FUN_4ffe10(Lap_4ffe10 *);
};

struct Flags_m3cr
{
    int on[19];
};

struct Race_4ffec0
{
    char pad0[0x75a0];
    Flags_m3cr lamps;

    void FUN_4fd4e0(int, int);
    void FUN_4ffec0(Lap_4ffe10 *r);
};

void Race_4ffec0::FUN_4ffec0(Lap_4ffe10 *r)
{
    int lvl = ((Race_4ffe10 *)this)->FUN_4ffe10(r);
    float x = r->f28 - r->f2c - g_6addac[lvl];
    float f = 0.0f;
    if (lvl < 6)
    {
        float span = g_6addac[lvl + 1] - g_6addac[lvl];
        if (x > span)
            x = span;
        f = x / span;
    }
    int n = (int)(g_6ade24[lvl] * f);
    if (f > 0.01f && !n)
        n = 1;
    int total = n;
    int i;
    for (i = 0; i < lvl; i++)
        total += (int)g_6ade24[i];
    int old[19];
    for (i = 0; i < 19; i++)
        old[i] = lamps.on[i];
    int out = 0;
    int lit = 0;
    for (i = 0; i < 19; i++)
    {
        if (i < total)
        {
            lamps.on[i] = 1;
            if (!old[i])
            {
                FUN_4fd4e0(i, 0);
                if (!lit)
                {
                    FUN_424940(0xd7);
                    lit = 1;
                }
            }
        }
        else
            lamps.on[i] = 0;
        if (!lamps.on[i] && old[i] == 1)
        {
            FUN_4fd4e0(i, 1);
            if (!out)
            {
                FUN_424940(0xd4);
                out = 1;
            }
        }
    }
}
KEEP_METHOD(void, Race_4ffec0, FUN_4ffec0, (Lap_4ffe10 *))
