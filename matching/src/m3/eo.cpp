// Game functions of the m3 share (batch eo).
#include "matching.h"

struct Group_m3eo
{
    unsigned int vals[5];
    char pad14[0x60];
};

struct Race_m3eo
{
    char pad0[0x68];
    int fixed;
    char pad6c[4];
    int fixedValue;
    char pad74[0x8c];
    volatile int sel[4];
    char pad110[0x5c];
    int mode;
    char pad170[0x38f4];
    Group_m3eo groups[65];
    char padrest[0x38];
    int state;

    int Count(int g, int n)
    {
        int c = 0;
        int i;
        for (i = 0; i < n; i++)
            if (groups[g].vals[i] > 0)
                c++;
        return c;
    }
    void FUN_4ff210();
};

void Race_m3eo::FUN_4ff210()
{
    int old = state;
    state = 0;
    if (fixed)
    {
        state = fixedValue;
        return;
    }
    if (mode == 1)
    {
        if (Count(sel[0], 4) == 0 && Count(sel[1], 4) == 0)
            state = 1;
        else
            state = 0;
    }
    else if (mode == 2)
    {
        state = Count(sel[2], 3) == 0;
        if (old == 1)
            if (Count(sel[2], 4) == 0)
            state = 2;
    }
    else if (mode == 3)
    {
        state = Count(sel[3], 3) == 0;
        if (old >= 1 && Count(sel[3], 4) == 0)
            state = 2;
        if (old == 2 && Count(sel[3], 5) == 0)
            state = 3;
    }
}
KEEP_METHOD(void, Race_m3eo, FUN_4ff210, ())
