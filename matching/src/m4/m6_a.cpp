// Race HUD sound cues and course helpers.
#include "matching.h"

extern short g_8446e8;
extern short g_8447f4;
extern int g_842bf0;
extern int g_842a98;
extern int g_7d3a7c;
extern int g_78024c;

int FUN_428320(int, int, int);
void FUN_4285a0(int index);
int FUN_44dc50(int key);
unsigned short FUN_44c990(int);

struct Car_4ba070
{
    char pad0[0x13];
    char b13;
    char pad14[0xe80 - 0x14];
    int fe80;
};

void FUN_4ba070(Car_4ba070 *c)
{
    if (g_8446e8 <= 0 && g_8447f4 <= 0 && c->b13 == 1 && c->fe80)
    {
        if (g_842bf0 < 0)
            g_842bf0 = FUN_428320(0x2c00a0, 4, 0);
        return;
    }
    if (g_842bf0 >= 0)
        FUN_4285a0(g_842bf0);
    g_842bf0 = -1;
}

struct Obj_4bb970
{
    char pad0[0x5c];
    int f5c;
    char pad60[4];
    short s64;
    short pad66;
    int f68;
};

void FUN_4bb970(Obj_4bb970 *o)
{
    if (g_842a98 < 0 && !o->f5c)
    {
        if (o->s64 > FUN_44c990(FUN_44dc50(o->f68)) - 0x23)
            g_842a98 = FUN_428320(0x2b005a, 0, 0);
    }
    if (o->f5c && g_842a98 >= 0)
    {
        FUN_4285a0(g_842a98);
        g_842a98 = -1;
    }
}

int FUN_4b5a80(int mode)
{
    int r;
    int v = g_7d3a7c;
    if (mode)
    {
    if (mode > 0 && mode <= 2)
    {
        if (v == 1)
            return 0xd;
        if (v == 2)
            return 0xe;
        if (v == 3)
            return 0xf;
        r = (mode != 1) + 0xd;
    }
    else if (g_78024c != 1 && g_78024c != 3)
        r = 4;
    else
        r = 3;
    }
    else
        r = 0x10;
    if (v == 0 && r == 0xe)
        r = 0xf;
    return r;
}
