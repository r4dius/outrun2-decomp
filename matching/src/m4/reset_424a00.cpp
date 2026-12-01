// Sound channel table reset.
#include "matching.h"

struct Slot_424a00
{
    int active;
    char pad4[0x28];
};
extern Slot_424a00 g_956218[4][2];

struct Voice_424a00
{
    int active;
    char pad4[0x14];
};
extern Voice_424a00 g_95619c[4];
extern int g_956168;

extern int g_956378;
extern int g_95637c;
extern int g_956380;
extern int g_956384;
extern int g_956388;
extern int g_95638c;
extern int g_956390;
extern int g_956394;
extern int g_956398;
extern int g_95639c;
extern int g_9563a0;
extern int g_9563a4;
extern int g_9563a8;
extern int g_9563ac;
extern int g_9563b0;
extern int g_9563b4;
extern int g_9563b8;
extern int g_9563bc;
extern int g_9563c0;
extern int g_9563c4;
extern int g_9563c8;
extern int g_9563cc;
extern int g_9563d0;
extern int g_9563d4;
extern int g_9563d8;
extern int g_9563dc;
extern int g_9563e0;
extern int g_9563e4;

// NONMATCHING: EXE stores g_956168 with an immediate and zeroes eax again for the trailing block
void FUN_424a00()
{
    g_956168 = 0;
    g_95619c[0].active = 0;
    g_95619c[1].active = 0;
    g_95619c[2].active = 0;
    g_95619c[3].active = 0;
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 2; j++)
            g_956218[i][j].active = 0;
    }
    g_956378 = 0;
    g_95637c = 0;
    g_956380 = 0;
    g_956384 = 0;
    g_956388 = 0;
    g_95638c = 0;
    g_956390 = 0;
    g_956394 = 0;
    g_956398 = 0;
    g_95639c = 0;
    g_9563a0 = 0;
    g_9563a4 = 0;
    g_9563a8 = 0;
    g_9563ac = 0;
    g_9563b0 = 0;
    g_9563b4 = 0;
    g_9563b8 = 0;
    g_9563bc = 0;
    g_9563c0 = 0;
    g_9563c4 = 0;
    g_9563c8 = 0;
    g_9563cc = 0;
    g_9563d0 = 0;
    g_9563d4 = 0;
    g_9563d8 = -1;
    g_9563dc = 0;
    g_9563e0 = 0;
    g_9563e4 = 0;
}
KEEP_FUNCTION(FUN_424a00)
