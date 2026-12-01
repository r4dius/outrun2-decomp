// Game functions of the m3 share (batch fp).
#include "matching.h"

struct Cfg_m3fp
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3fp
{
    Cfg_m3fp *FUN_535ef0();
};
Game_m3fp *FUN_4035f0();

extern char g_84b0f6;

int __stdcall FUN_51c710(int kind, int idx)
{
    char cars[30] = {0x18, 0xa, 0, 7, 9, 0xb, 8, 0x11, 0x1a, 0xd, 0x1c, 0x15, 1, 0x10, 5, 0x1b, 2, 0x17, 0x1d, 3, 4, 0x14, 6, 0xf, 0x12, 0xe, 0x13, 0xc, 0x16, 0x19};
    char order[16] = {0, 4, 3, 10, 2, 9, 7, 14, 1, 8, 6, 13, 5, 12, 11, 15};
    int map[30] = {13, 8, 1, 4, 7, 9, 14, 3, 11, 0, 10, 2, 12, 5, 6, 13, 8, 1, 4, 7, 9, 14, 3, 11, 0, 10, 2, 12, 5, 6};
    switch (kind)
    {
    case 7:
        return idx + 0x72;
    case 6:
        return idx + 0x5e;
    case 0:
    case 10:
        return idx + 0x14;
    case 1:
        return idx + 0x24;
    case 2:
        return idx + 0x26;
    case 3:
        if (g_84b0f6 == 1)
            return idx + 0x40;
        return (idx != 0) * 2 + 0x40;
    case 4:
        return map[idx] + 0x43;
    case 5:
        return idx + 0x5c;
    case 8:
        return idx + 0x23;
    case 9:
        return order[idx] + 4;
    case 11:
        if (!FUN_4035f0()->FUN_535ef0()->laps)
            return cars[idx] + 0x78;
        return cars[idx + 0xf] + 0x78;
    }
    return 0;
}
KEEP_FUNCTION(FUN_51c710)
