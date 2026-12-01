// Game functions from 0x4b99e0 upwards (fifty-eighth batch).
#include "matching.h"

struct Car_m3bf
{
    char pad0[0x2b4];
    float *ratios;
};
extern int g_5e3050[];
extern int g_5e308c[];
extern int g_5e30c8[];
extern int g_5e3104[];
extern float g_5e3140[];
extern int g_780258;
extern char g_65a7ac;
extern int g_8514a0;
char FUN_48b1a0();
unsigned char FUN_456d60();

// NONMATCHING: EXE shares one je after the two condition arms and keeps gear in bl
void FUN_5051d0(Car_m3bf *c, char gear)
{
    char mode = FUN_48b1a0();
    if (gear >= 15)
    {
        gear -= 15;
        mode = 1;
    }
    if (FUN_456d60() <= 1)
    {
        bool alt;
        if (g_780258 == 4)
            alt = g_65a7ac == 1;
        else
            alt = g_8514a0 == 0;
        if (!alt)
        {
            switch (mode)
            {
            case 1:
                c->ratios = &g_5e3140[g_5e3104[gear]];
                break;
            default:
                c->ratios = &g_5e3140[g_5e3050[gear]];
                break;
            }
        }
        else
        {
            switch (mode)
            {
            case 1:
                c->ratios = &g_5e3140[g_5e30c8[gear]];
                break;
            default:
                c->ratios = &g_5e3140[g_5e308c[gear]];
                break;
            }
        }
    }
    else
    {
        bool alt;
        if (g_780258 == 4)
            alt = g_65a7ac == 1;
        else
            alt = g_8514a0 == 0;
        if (!alt)
        {
            switch (mode)
            {
            case 1:
                c->ratios = &g_5e3140[g_5e3104[gear]];
                break;
            default:
                c->ratios = &g_5e3140[g_5e3050[gear]];
                break;
            }
        }
        else
        {
            switch (mode)
            {
            case 1:
                c->ratios = &g_5e3140[g_5e30c8[gear]];
                break;
            default:
                c->ratios = &g_5e3140[g_5e308c[gear]];
                break;
            }
        }
    }
}
KEEP_FUNCTION(FUN_5051d0)
