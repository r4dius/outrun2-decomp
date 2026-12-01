#include "matching.h"

void FUN_4249f0(int id);

void FUN_44bb30(int t)
{
    if (t == 0)
        FUN_4249f0(0x88d);
    if (t < 600 && (t % 200 == 0 || t % 320 == 0))
        FUN_4249f0(0x8c);
    if (t == 600)
        FUN_4249f0(0x808c);
}

KEEP_FUNCTION(FUN_44bb30)

void FUN_44bb90(int v)
{
    if (!v)
        FUN_4249f0(0x8e);
}

KEEP_FUNCTION(FUN_44bb90)
