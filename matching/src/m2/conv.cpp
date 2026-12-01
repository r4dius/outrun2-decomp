#include "matching.h"
#include <string.h>

struct Stats_804390
{
    int v[12];
};

struct Mark_800da8
{
    short id;
    char pad[0x102e];
};

struct Mark_80a670
{
    short id;
    char pad[0x70a];
};

extern Stats_804390 g_804390[];
extern Stats_804390 g_80a5a8[];
extern Mark_800da8 g_804480[];
extern Mark_800da8 g_800da8[];
extern Mark_800da8 g_802e08[];
extern Mark_80a670 g_80a670[];
extern int g_803730[];
extern int g_800d44[];

// NONMATCHING: zero stores interleave two 12-int blocks; body not matched yet (convention already right).
void FUN_46fac0(int index)
{
    if (!(!index))
    {
        memset(&g_804390[index], 0, sizeof(Stats_804390));
        memset(&g_80a5a8[index], 0, sizeof(Stats_804390));
        for (int i = 0; i < 12; i++)
            g_80a670[i].id = 0;
    }
    else
    {
        memset(g_804390, 0, sizeof(Stats_804390));
        memset(g_80a5a8, 0, sizeof(Stats_804390));
        for (int i = 0; i < 12; i++)
        {
            if (i < 6)
                g_804480[i].id = 0;
        }
        for (Mark_800da8 *m = g_800da8; m < g_802e08; m++)
            m->id = 0;
    }
    g_803730[index] = 0;
    g_800d44[index] = 0;
}

void FUN_46fc30(int index)
{
    FUN_46fac0(index);
}

KEEP_FUNCTION(FUN_46fc30)
