// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Game functions of the m7 share built with exception handling.
#include "matching.h"

extern int g_85b32c;
extern int g_5ea254[];
extern int g_5ea268[];
float FUN_4af500_x();
int FUN_45bd30(int, int, int);

struct Hooks_521350
{
    void FUN_521350(int kind, int pick);
};

void Hooks_521350::FUN_521350(int kind, int pick)
{
    static int next = (int)FUN_4af500_x() + 180;
    if (pick < 0)
        pick = (unsigned int)FUN_4af500_x() % 5;
    if (pick == g_85b32c)
    {
        pick++;
        if (pick > 4)
            pick = 0;
    }
    int ok;
    switch (kind)
    {
    default:
        ok = FUN_45bd30(g_5ea268[pick], 0x3c, 5);
        break;
    case 2:
        ok = FUN_45bd30(g_5ea254[pick], 0x3c, 5);
        break;
    case 1:
        ok = FUN_45bd30(g_5ea254[pick], 0x3c, 5);
        break;
    }
    if (ok)
        g_85b32c = pick;
}
KEEP_METHOD(void, Hooks_521350, FUN_521350, (int, int))
