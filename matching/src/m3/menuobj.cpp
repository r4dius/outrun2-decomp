// Small menu object initialiser.
#include "matching.h"

struct Part_m3mo
{
    int state;
    void FUN_48f8e0();
};

struct Menu_m3mo
{
    int f0;
    Part_m3mo part;
    char pad8[0x14 - 0x8];
    int f14;

    void FUN_430ee0();
};

void Menu_m3mo::FUN_430ee0()
{
    part.FUN_48f8e0();
    part.state = 1;
    f14 = 5;
}

KEEP_METHOD(void, Menu_m3mo, FUN_430ee0, ())
