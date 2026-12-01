// Game functions from 0x4b99e0 upwards (sixty-second batch).
#include "matching.h"

struct Mgr_m3bj_7c23e0
{
    int f0;
};
extern Mgr_m3bj_7c23e0 g_7c23e0;
int FUN_4e81d0(int, Mgr_m3bj_7c23e0 *);
int FUN_4e8230(int, Mgr_m3bj_7c23e0 *);

// NONMATCHING: tail merging of the average/clamp blocks goes to the first case in the EXE
int FUN_4e82a0(int kind, Mgr_m3bj_7c23e0 *m)
{
    int sum;
    int avg;
    unsigned i;
    if (!m)
        m = &g_7c23e0;
    sum = 0;
    switch (kind)
    {
    case 0:
        for (i = 0; i < 5; i++)
        {
            if (FUN_4e81d0(i, m) != 7)
                sum += FUN_4e81d0(i, m) + 1;
        }
        avg = sum / 5 - 1;
        if (avg < 0)
            return 7;
        return avg;
    case 1:
        for (i = 5; i < 0xe; i++)
        {
            if (FUN_4e81d0(i, m) != 7)
                sum += FUN_4e81d0(i, m) + 1;
        }
        avg = sum / 9 - 1;
        if (avg < 0)
            return 7;
        return avg;
    case 2:
        for (i = 0xe; i < 0x19; i++)
        {
            if (FUN_4e81d0(i, m) != 7)
                sum += FUN_4e81d0(i, m) + 1;
        }
        avg = sum / 11 - 1;
        if (avg < 0)
            return 7;
        return avg;
    case 3:
        for (i = 0x19; i < 0x28; i++)
        {
            if (FUN_4e81d0(i, m) != 7)
                sum += FUN_4e81d0(i, m) + 1;
        }
        avg = sum / 15 - 1;
        if (avg < 0)
            return 7;
        return avg;
    case 4:
        return FUN_4e8230(0, m);
    case 5:
        return FUN_4e8230(1, m);
    case 6:
        return FUN_4e8230(2, m);
    }
    return 7;
}
KEEP_FUNCTION(FUN_4e82a0)
