// Race loading sequence: one step per frame, resumes at g_842840.
#include "matching.h"

void FUN_49eed0();
void FUN_44fcc0(int);
void FUN_43db00(int);
int FUN_46bbe0(int);
void FUN_448ad0(int, int);
void FUN_499c00();
int FUN_488090(int);
int FUN_44dbb0(int);
void FUN_4f2020(int, int);
int FUN_448980();
int FUN_4f21b0();
int FUN_44c220(int);
int FUN_43dba0(int, int);
void FUN_44a080();
int FUN_44aa80(int, int, int);
void FUN_44c2e0_s();
int FUN_44c310(int, int);
void FUN_4f0380_s(int);
void FUN_4f0400(int);
void FUN_46fc30(int);
void FUN_4ef860();
void FUN_4ef850();
int FUN_4f10d0(int, int);
int FUN_4f0430(int, int);
void FUN_49a650();
int FUN_47f110();
int FUN_428880(int);
void FUN_4ad190();
void FUN_47f1e0(int);
void FUN_4404e0(int);
void FUN_43f900(int);
void FUN_4404b0(int, int);
void FUN_440110(int, int);
void FUN_4518a0();
void FUN_4871a0(int);
void FUN_4b7630();
void FUN_4285a0(int);
void FUN_43fa90();
int FUN_43f910();
void FUN_42e020(int, int, int);
short FUN_49b2d0();
void FUN_49b2b0(int);
void FUN_4b6fa0();

extern int g_842840;
extern int g_84282c;
extern int g_842870;
extern int g_842864;
extern int g_842880;

void FUN_4b7730(int a)
{
    FUN_49eed0();
    switch (g_842840)
    {
    case 0:
        FUN_44fcc0(0);
        FUN_43db00(0);
        g_842840 = 0x12;
    case 0x12:
        FUN_448ad0(FUN_46bbe0(0), 8);
        FUN_499c00();
        FUN_448ad0(0xba, 8);
        FUN_448ad0(0x57, 8);
        FUN_448ad0(FUN_488090(0), 8);
        FUN_448ad0(FUN_488090(1), 8);
        FUN_448ad0(0xbb, 8);
        FUN_448ad0(FUN_44dbb0(0), 9);
        FUN_448ad0(FUN_44dbb0(2), 9);
        FUN_448ad0(FUN_44dbb0(6), 9);
        FUN_448ad0(FUN_44dbb0(10), 9);
        FUN_4f2020(6, 0);
        FUN_4f2020(4, 0);
        FUN_4f2020(0x23, 1);
        FUN_4f2020(0x24, 1);
        FUN_4f2020(0x25, 1);
        FUN_4f2020(0x26, 1);
        FUN_4f2020(0x27, 1);
        FUN_4f2020(0x22, 1);
        FUN_4f2020(0x20, 0);
        g_842840 = 0x13;
    case 0x13:
        if (!FUN_448980())
            return;
        if (!FUN_4f21b0())
            return;
        g_842840 = 1;
    case 1:
        if (FUN_43dba0(FUN_44c220(0), 0))
            return;
        g_842840 = 2;
    case 2:
        FUN_43db00(1);
        g_842840 = 3;
    case 3:
        if (FUN_43dba0(FUN_44c220(1), 1))
            return;
        g_842840 = 4;
    case 4:
        FUN_44a080();
        g_842840 = 5;
    case 5:
        if (FUN_44aa80(FUN_44c220(5), FUN_44c220(6), FUN_44c220(7)))
            return;
        g_842840 = 6;
    case 6:
        FUN_44c2e0_s();
        g_842840 = 7;
    case 7:
        if (FUN_44c310(FUN_44c220(4), 0))
            return;
        if (FUN_44c310(FUN_44c220(0xc), 1))
            return;
        g_842840 = 8;
    case 8:
        FUN_4f0380_s(0);
        FUN_4f0400(0);
        FUN_46fc30(0);
        FUN_4ef860();
        FUN_4ef850();
        g_842840 = 9;
    case 9:
        if (FUN_4f10d0(FUN_44c220(8), 0))
            return;
        if (FUN_4f0430(FUN_44c220(0xa), 0))
            return;
        g_842840 = 10;
    case 10:
        FUN_4f0380_s(1);
        FUN_4f0400(1);
        FUN_46fc30(1);
        g_842840 = 11;
    case 11:
        if (FUN_4f10d0(FUN_44c220(9), 1))
            return;
        if (FUN_4f0430(FUN_44c220(0xb), 1))
            return;
        g_842840 = 12;
        FUN_44fcc0(0);
    case 12:
    case 13:
        g_842840 = 14;
    case 14:
        FUN_49a650();
        g_842840 = 15;
    case 15:
        if (FUN_47f110())
            return;
    case 16:
        g_842840 = 17;
    case 17:
        if (g_84282c != g_842870)
            return;
        if (FUN_428880(g_842864) != 3)
            return;
        g_842840 = 20;
    case 20:
        if (g_842880)
        {
            FUN_4ad190();
            FUN_47f1e0(0);
            FUN_4404e0(0);
            FUN_43f900(0x1252);
        }
        else
            FUN_4404b0(0, 1);
        FUN_440110(0x167, 0x32);
        FUN_440110(0x181, 0xd);
        FUN_440110(0x186, 0x43);
        FUN_440110(0x187, 0x14);
        FUN_440110(0x18d, 0x1b);
        FUN_440110(0x183, 0x34);
        FUN_440110(0x16a, 0x38);
        FUN_440110(0x16b, 0x3a);
        FUN_4518a0();
        if (g_842880)
            FUN_4871a0(0x10);
        else
            FUN_4871a0(0xf);
        g_842840 = 0x16;
        FUN_4b7630();
        FUN_4285a0(g_842864);
        return;
    default:
        FUN_43fa90();
        if (FUN_43f910() == 0x78)
            FUN_42e020(0, 0, 0x78);
        if (FUN_49b2d0() > 0)
            FUN_49b2b0(1);
        FUN_4b6fa0();
    }
}

KEEP_FUNCTION(FUN_4b7730)

void FUN_428600();
void FUN_401030(int);
void FUN_45af40();
void FUN_487240();
int FUN_428320(int, int, int);

extern int g_842860;
extern int g_842820;
extern int g_687774;
extern int g_687778;
extern int g_842888;

void FUN_4b7c40()
{
    FUN_428600();
    FUN_401030(0);
    FUN_45af40();
    FUN_487240();
    g_842860 = 0;
    g_842820 = 0;
    if (++g_842880 >= 2)
        g_842880 = 0;
    FUN_4285a0(g_687774);
    g_687774 = -1;
    FUN_4285a0(g_687778);
    g_687778 = -1;
    if (g_687774 < 0)
    {
        g_687774 = FUN_428320(0x330001, 1, 0);
        if (g_687778 >= 0)
        {
            if (g_842888 == 1)
                return;
            FUN_4285a0(g_687778);
            g_687778 = -1;
        }
    }
    g_687778 = FUN_428320(0x330000, 1, 0);
    g_842888 = 1;
}

KEEP_FUNCTION(FUN_4b7c40)
