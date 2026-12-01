// flags: /O2 /Ob1 /Gy /arch:SSE
// m3 functions built without whole program optimisation: their callers in the EXE
// keep the standard register convention around the call.
#include "matching.h"

struct Sound_85b2f8
{
    int id;
    int a;
    int b;
    int c;
};
extern Sound_85b2f8 g_85b2f8[];

// NONMATCHING: the EXE tests the first entry before saving esi (shrink-wrapped prologue).
int FUN_51b740(int id, int which)
{
    int i;
    int r = 0;
    for (i = 0; g_85b2f8[i].id; i++)
    {
        if (g_85b2f8[i].id == id)
        {
            if (which == 0)
                r = g_85b2f8[i].a;
            else if (which == 1)
                r = g_85b2f8[i].b;
            else if (which == 2)
                r = g_85b2f8[i].c;
            return r;
        }
    }
    return r;
}
KEEP_FUNCTION(FUN_51b740)
