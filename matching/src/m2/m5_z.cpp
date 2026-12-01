// Game functions from 0x482f20 upwards (twenty-fourth batch).
#include "matching.h"

extern signed char g_8369a8;
extern signed char g_836918;
extern int g_8367ec;
int FUN_453720(int);
int FUN_4536c0(int);
int FUN_4bfb20();
void FUN_43f920(int);
int FUN_43fa90();
void FUN_43f900(int);
void FUN_424940(int);
void FUN_44fe30(int);
void FUN_43f8c0(int);
void FUN_4409c0();
int FUN_43f980();
void FUN_43f990(int);

// NONMATCHING: block placement of the shared start sequence and the g_8367ec load
void FUN_499eb0()
{
    switch (g_8369a8)
    {
    case 0:
        if (++g_836918 <= 0x1c)
            break;
        g_8369a8 = 1;
        g_836918 = 0;
    case 1:
    {
        int old = g_8367ec;
        int x = FUN_453720(0);
        if (x < -0x40 || FUN_4536c0(0x40))
            g_8367ec = 1;
        else if (x > 0x40 || FUN_4536c0(0x80))
            g_8367ec = 0;
        if (old != g_8367ec)
        {
            g_8369a8 = 3;
            g_836918 = 0;
            break;
        }
        if (++g_836918 >= 0x3b)
            g_836918 = 0;
        if (FUN_4bfb20())
            FUN_43f920(0x1e0);
        if (FUN_43fa90())
        {
        start:
            FUN_43f900(0);
            FUN_424940(0x40);
            g_8369a8 = 2;
            g_836918 = 0;
        }
        break;
    }
    case 3:
        g_836918++;
        if (FUN_4bfb20())
            FUN_43f920(0x1e0);
        if (FUN_43fa90())
            goto start;
        if (g_836918 > 0xe)
        {
            FUN_424940(0x164);
            g_8369a8 = 1;
        }
        break;
    case 2:
        if (++g_836918 >= 0x1d)
        {
            if (g_8367ec)
                FUN_44fe30(-100);
            FUN_43f8c0(0x10);
            FUN_4409c0();
        }
        break;
    }
    if (FUN_43f980())
        FUN_43f990(0x1d);
}
KEEP_FUNCTION(FUN_499eb0)
