#include "matching.h"
// Per-mode race HUD update.

void FUN_450380(int i);
void FUN_45b3d0();
void FUN_45b7d0();
void FUN_45ca70();
void FUN_45d190();
void FUN_45bdf0();
void FUN_4603f0();
void FUN_45b2a0();
void FUN_45e9b0();
void FUN_45eca0();
extern int g_7f2428;
extern void (*g_7f2524)();
extern int g_78026c;
extern int g_78024c;

static inline void Idle_462cd0()
{
}

void FUN_462cd0()
{
    FUN_450380(8);
    switch (g_7f2428)
    {
    case 11:
        FUN_45b3d0();
        break;
    case 14:
        FUN_45b7d0();
        break;
    case 17:
        FUN_45ca70();
        break;
    case 20:
        FUN_45d190();
        break;
    case 3:
        if (g_7f2524)
            g_7f2524();
        break;
    case 2:
    case 6:
    case 7:
    case 9:
    case 15:
    case 16:
    case 19:
    case 22:
    case 24:
    case 25:
        Idle_462cd0();
        break;
    }
    if (g_78026c == 0x10)
    {
        FUN_45bdf0();
        FUN_4603f0();
        FUN_45b2a0();
    }
    if (!g_78024c)
        FUN_45eca0();
    else
        FUN_45e9b0();
}
