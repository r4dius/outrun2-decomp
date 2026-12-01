// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x482f20 upwards (twenty-second batch).
#include "matching.h"

extern int g_8a8cdc;
extern int g_836d10;
extern int g_65994c;
extern int g_780258;
void FUN_49ad00();
char FUN_43f860();
void FUN_4b72f0(int);
void FUN_4999d0();
void FUN_44fd00();
void FUN_42ebf0();
void FUN_4489f0();
void FUN_4489c0();
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_43de50(int);
void FUN_4f11b0(int);
void FUN_4f0600(int);
void FUN_46fc30(int);
void FUN_4f2210();
void FUN_42dfd0();
void FUN_429a10();
void FUN_47ed40();
void FUN_465fa0();
void FUN_45aef0();
void FUN_451a00();
void FUN_4276b0();
void FUN_496170();
void FUN_4e85e0();
char FUN_496180();
char FUN_4e8620();
int FUN_499890();
void FUN_43f8c0(int);
void FUN_450230(int);
void FUN_455730();

void FUN_49af90()
{
    if (g_8a8cdc)
        return;
    switch (g_836d10)
    {
    case 0:
        FUN_49ad00();
        if (!FUN_43f860() && !g_65994c)
        {
            FUN_4b72f0(1);
            g_836d10 = 1;
            return;
        }
        FUN_4999d0();
        g_836d10 = 1;
        return;
    case 1:
        FUN_44fd00();
        FUN_42ebf0();
        FUN_4489f0();
        FUN_4489c0();
        FUN_44c3d0();
        FUN_44a1a0();
        FUN_43de50(0);
        FUN_43de50(1);
        FUN_43de50(2);
        FUN_43de50(3);
        FUN_4f11b0(0);
        FUN_4f11b0(1);
        FUN_4f11b0(2);
        FUN_4f0600(0);
        FUN_4f0600(1);
        FUN_4f0600(2);
        FUN_46fc30(0);
        FUN_46fc30(1);
        FUN_4f2210();
        FUN_42dfd0();
        FUN_429a10();
        FUN_47ed40();
        FUN_465fa0();
        FUN_45aef0();
        FUN_451a00();
        FUN_4276b0();
        if (g_780258 == 6 || g_780258 == 5)
        {
            FUN_496170();
            FUN_4e85e0();
            g_836d10 = 2;
            return;
        }
        g_836d10 = 3;
        return;
    case 2:
        if (FUN_496180() && FUN_4e8620())
            g_836d10 = 3;
        return;
    case 3:
        if (FUN_43f860())
        {
            if (FUN_499890())
                FUN_43f8c0(0x24);
            else
                FUN_43f8c0(0x20);
        }
        else
        {
            if (g_65994c)
                FUN_43f8c0(0x20);
            else
                FUN_43f8c0(0xa);
        }
        FUN_450230(0);
        FUN_455730();
        g_836d10 = 3;
        return;
    }
}
KEEP_FUNCTION(FUN_49af90)

extern char g_836ce0;
extern char g_836ce1;
extern float g_7c24e4;
void FUN_457840();
int FUN_456d70();
unsigned char FUN_455ad0();
char FUN_45a0b0(int);
int FUN_456e10();
int FUN_427700(int);
int FUN_43fa90();
int FUN_4872e0();
int FUN_43f910();
char FUN_4957f0();
void FUN_495c10();
void FUN_49b2e0();
int FUN_456d40();
void FUN_428600();

void FUN_49cc50()
{
    g_836ce0 = 1;
    if (g_780258 == 4)
    {
        FUN_457840();
        if (!g_836ce1 && FUN_456d70())
        {
            if (!FUN_45a0b0(FUN_455ad0()) && FUN_456e10() > 1)
                g_7c24e4 += 1.0f;
            g_836ce1 = 1;
        }
    }
    if (FUN_427700(4))
        return;
    if (g_780258 == 5 || g_780258 == 2)
    {
        if (FUN_427700(0x8405))
            return;
    }
    else if (g_780258 == 6 || g_780258 == 4)
    {
        if (FUN_427700(0x889c))
            return;
    }
    FUN_43fa90();
    if (!FUN_4872e0())
    {
        switch (g_780258)
        {
        case 0:
        case 1:
        case 2:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            if (FUN_43f910() < 0)
            {
                if (FUN_43f860())
                {
                    if (FUN_4957f0())
                        FUN_495c10();
                    if (g_780258 == 6 || g_780258 == 5)
                        goto end22;
                }
                FUN_43f8c0(0x21);
                FUN_49b2e0();
                return;
            }
            break;
        case 3:
        case 4:
            if (FUN_456d40() + 0x294 < 0)
            {
                if (!g_836ce1 && !FUN_45a0b0(FUN_455ad0()) && FUN_456e10() > 1)
                    g_7c24e4 += 1.0f;
                FUN_428600();
            end22:
                FUN_43f8c0(0x22);
            }
            break;
        }
    }
    FUN_49b2e0();
}
KEEP_FUNCTION(FUN_49cc50)
