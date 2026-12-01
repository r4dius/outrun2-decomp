// flags: /O2 /Ob1 /Gy /arch:SSE
// Small value stacks, compiled without whole program optimisation.
#include "matching.h"

extern int g_7b11a8[];
extern unsigned int g_7b11bc_u;
extern unsigned int g_7b11c0_u;
extern int g_7b1194[];

void FUN_440d10(int v)
{
    if (g_7b11bc_u < 4)
        g_7b11a8[g_7b11bc_u++] = v;
}
KEEP_FUNCTION(FUN_440d10)

void FUN_440d50(int v)
{
    if (g_7b11c0_u < 4)
        g_7b1194[g_7b11c0_u++] = v;
}
KEEP_FUNCTION(FUN_440d50)

extern unsigned char g_79fb48[];
extern int g_7a0db0;
void FUN_429810(int v);
void FUN_43f9d0(char value);
void FUN_449040(int value);

void FUN_4409c0()
{
    int i;
    if (--g_7a0db0 <= 0)
    {
        g_7a0db0 = 0;
        FUN_429810(0);
        FUN_43f9d0(0);
        FUN_449040(0);
        for (i = 0; i < 410; i++)
            g_79fb48[i] &= 0xf7;
    }
}
KEEP_FUNCTION(FUN_4409c0)

extern int g_8a89f4;

int FUN_414040()
{
    return g_8a89f4;
}

struct Obj_44bdd0
{
    int pad0;
    int f4;
};
extern Obj_44bdd0 *g_7d3188_o;
extern int g_7d2e80;
extern void *g_7d31dc_v;
extern int g_7d30ac;

// NONMATCHING: branch layout of the two fallback tests
int FUN_44bdd0()
{
    Obj_44bdd0 *o = g_7d3188_o;
    if (o)
    {
        if (g_7d2e80 > 8)
            return o->f4;
        o = (Obj_44bdd0 *)g_7d31dc_v;
        if (o)
            return o->f4;
    }
    return g_7d30ac;
}
KEEP_FUNCTION(FUN_44bdd0)

void FUN_4401d0(int i)
{
    unsigned char f = g_79fb48[i];
    if (f & 1)
        g_79fb48[i] = f & 0xfe;
    else if (f & 2)
        g_79fb48[i] = f & 0xfd | 4;
}
KEEP_FUNCTION(FUN_4401d0)

extern int g_7d39dc;

int FUN_4505d0()
{
    return g_7d39dc;
}
