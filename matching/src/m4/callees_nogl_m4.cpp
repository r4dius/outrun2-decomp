// flags: /O2 /Ob1 /Gy /arch:SSE
#include "matching.h"
// Leaf callees that the EXE treats as opaque (built without /GL).
extern int g_7d30ac;
int FUN_44c2c0()
{
    return g_7d30ac;
}

extern int g_84df18;
extern int g_84def8;
extern int g_84df08;
extern int g_84df14;
extern int g_84defc;
extern int g_84df04;
extern int g_84df00;
extern int g_84df0c;
extern char g_84df38;
extern char g_84df10;

void FUN_4f2ac0()
{
    g_84df18 = 0;
    g_84def8 = 0;
    g_84df08 = 0;
    g_84df14 = 0;
    g_84defc = 0;
    g_84df04 = 0;
    g_84df00 = 0;
    g_84df0c = 0;
    g_84df38 = 0;
    g_84df10 = 0;
}

extern int g_7d394c;

int FUN_44fe40()
{
    return g_7d394c;
}

extern int g_836388;

int FUN_495800()
{
    return g_836388;
}

extern int g_7f1c80;

int FUN_45b820()
{
    return g_7f1c80;
}

// NONMATCHING: loop layout of the widening copy
void FUN_445e30(short *dst, const char *src, int max)
{
    int i = 0;
    while (*src)
    {
        if (i >= max)
            break;
        *dst++ = *src++;
        i++;
    }
}
KEEP_FUNCTION(FUN_445e30)
