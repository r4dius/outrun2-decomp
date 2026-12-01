// Game functions of the m3 share (hundred-and-seventeenth batch).
#include "matching.h"
#include <stdlib.h>

struct Rec_m3dm
{
    char pad0[8];
    int target;
    int shown;
    char pad10[0x74 - 0x10];
};

struct Sprite_m3dm
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad0[8];
    int frame;
};

void FUN_424940(int);

struct Race_4fee30
{
    char pad0[0x100];
    int slot[0x1b];
    int last;
    char pad170[0x3a18 - 0x170];
    Rec_m3dm recs[1];
    char pad3a8c[0x57fc - 0x3a8c];
    int target;
    int shown;
    int ticks;
    char pad5808[0x6188 - 0x5808];
    Sprite_m3dm sprite;

    void FUN_4fee30();
};

// NONMATCHING: register assignment: the EXE keeps shown in ebx and the tick count in ebp, k in ecx and the sign in edi; ours swaps them
void Race_4fee30::FUN_4fee30()
{
    int n = ++ticks;
    int d = target - shown;
    int lim = 2;
    int k = 0;
    int s;
    int a;
    if (d < 20)
        lim = 4;
    if (d < 10)
        lim += 4;
    if (d < 5)
        lim += 8;
    if (n <= lim)
        return;
    for (int i = 0; i <= last; i++)
    {
        d = recs[slot[i]].target - recs[slot[i]].shown;
        if (d)
        {
            s = 0;
            if (d > 0)
                s = 1;
            else if (d < 0)
                s = -1;
            a = abs(d);
            if (a > 1000)
                k = 200;
            else if (a > 100)
                k = 20;
            else if (a > 20)
                k = 4;
            else if (a > 10)
                k = 3;
            else if (a > 1)
                k = 2;
            else if (a == 1)
                k = 1;
            recs[slot[i]].shown += k * s;
        }
    }
    d = target - shown;
    if (d)
    {
        s = 0;
        if (d > 0)
            s = 1;
        else if (d < 0)
            s = -1;
        a = abs(d);
        if (a > 1000)
            k = 200;
        else if (a > 100)
            k = 20;
        else if (a > 20)
            k = 4;
        else if (a > 10)
            k = 3;
        else if (a > 1)
            k = 2;
        else if (a == 1)
            k = 1;
        shown += k * s;
        if (s < 0)
        {
            FUN_424940(0xd4);
            if (sprite.frame == -1)
            {
                sprite.FUN_465860(0x2b000e, -1, -1, 9, 3, 150.0f, 180.0f, 1.0f, 1.0f, 1.0f, 0);
                sprite.FUN_465970();
            }
        }
        else
            FUN_424940(0xd5);
    }
    ticks = 0;
}
KEEP_METHOD(void, Race_4fee30, FUN_4fee30, ())
