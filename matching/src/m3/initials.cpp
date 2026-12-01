// High score initials entry (FUN_4b1010).
#include "matching.h"

extern int g_842394;
extern unsigned int g_842704;
extern int g_8422bc;
extern int g_8422b0;
extern int g_84229c;
extern int g_8422a0;
extern int g_842298;
extern int g_842288[];
extern int g_842808;
extern int g_842398;
extern int g_84239c;
extern int g_8423a8;
extern int g_8423ac;
extern int g_8423a0;
extern short g_8423a4;
extern short g_8423a6;

int FUN_453720(int);
int FUN_450560(int);
void FUN_44dc50(int);
int FUN_4536f0(int);
int FUN_4536c0(int);
void FUN_4249f0(int);
void FUN_424940(int);
int FUN_428880(int);
void FUN_4285a0(int);
int FUN_428460(int, int, int, int, int);
int FUN_4bfb20();
int FUN_4bfb70();
int FUN_4b0f10();

// NONMATCHING: written, not compared in detail yet
int FUN_4b1010()
{
    int dir = 0;
    int pad = FUN_453720(0);
    FUN_44dc50(FUN_450560(4));
    if (g_842394 >= 0)
    {
        if (--g_842394 == 0 || g_842394 == 1500 || FUN_4536f0(1))
        {
            if (g_842704 <= 2)
                FUN_4249f0(0x80ae);
        }
        if (g_842394 == 0 || FUN_4536f0(1))
        {
            if (g_842298 == 0)
            {
                g_84229c = 0x28;
                FUN_4285a0(g_8422b0);
                g_8422b0 = -1;
                for (; g_842298 < 4; g_842298++)
                    g_842288[g_842298] = g_84229c;
            }
            else
            {
                for (; g_842298 < 4; g_842298++)
                    g_842288[g_842298] = 0x2f;
            }
            if (g_842394 >= 1500 && g_842704 <= 2)
                FUN_4249f0(0x80ae);
            return 1;
        }
        if (g_842394 / 60 <= 10 && g_842394 % 60 == 0)
            FUN_424940(0x518d);
    }
    if (FUN_428880(g_8422bc) == 3)
    {
        FUN_4285a0(g_8422bc);
        g_8422bc = FUN_428460(0x360006, 7, 0, 1, 0x1e);
    }
    int a, b;
    if (FUN_4bfb20())
    {
        FUN_424940(0xa4);
        if (g_84229c == 0x30)
            dir = 1;
        else if (g_84229c == 0x31)
        {
            for (; g_842298 < 4; g_842298++)
                g_842288[g_842298] = 0x2f;
            if (g_842394 >= 1500 && g_842704 <= 2)
                FUN_4249f0(0x80ae);
            return 1;
        }
        else
        {
            g_842288[g_842298] = g_84229c;
            g_842298++;
            FUN_4285a0(g_8422b0);
            switch (g_842298)
            {
            case 0:
                a = 0x33;
                b = 0x34;
                break;
            case 1:
                a = 0x3d;
                b = 0x3e;
                break;
            case 2:
                a = 0x47;
                b = 0x48;
                break;
            case 3:
                a = 0x51;
                b = 0x52;
                break;
            case 4:
                a = 0x5b;
                b = 0x5c;
                break;
            case 5:
                a = 0x79;
                b = 0x7a;
                break;
            }
            g_8422b0 = FUN_428460(0x360007, 5, 0, a, b);
            if (g_842298 >= 4)
            {
                g_8422a0 = 0x31;
                g_84229c = 0x31;
                g_842808 = 1;
                return 0;
            }
        }
    }
    if (FUN_4bfb70() || dir)
    {
        g_842808 = 0;
        if (g_842298 <= 0)
        {
            g_842288[0] = 0;
            return 1;
        }
        FUN_424940(0x165);
        g_842298--;
        FUN_4285a0(g_8422b0);
        switch (g_842298)
        {
        case 0:
            a = 0x33;
            b = 0x34;
            break;
        case 1:
            a = 0x3d;
            b = 0x3e;
            break;
        case 2:
            a = 0x47;
            b = 0x48;
            break;
        case 3:
            a = 0x51;
            b = 0x52;
            break;
        case 4:
            a = 0x5b;
            b = 0x5c;
            break;
        }
        g_8422b0 = FUN_428460(0x360007, 5, 0, a, b);
    }
    int mv = FUN_4b0f10();
    if (mv)
    {
        g_84239c = g_842398;
        g_842398 = mv;
    }
    else if (g_8423ac)
    {
        if (!g_8423a8)
        {
            if (FUN_4536c0(0x80))
            {
                g_84239c = g_842398;
                mv = 1;
                g_842398 = 1;
                g_8423a8 = 3;
            }
            else if (FUN_4536c0(0x40))
            {
                g_84239c = g_842398;
                mv = -1;
                g_842398 = -1;
                g_8423a8 = 3;
            }
            else
                g_8423ac = 0;
        }
        else if (FUN_4536c0(0xc0))
            g_8423a8--;
        else
        {
            g_8423ac = 0;
            g_8423a8 = 0;
        }
    }
    else if (FUN_4536f0(0x80))
    {
        g_84239c = g_842398;
        mv = 1;
        g_842398 = 1;
        g_8423a8 = 20;
        g_8423ac = 1;
    }
    else if (FUN_4536f0(0x40))
    {
        g_84239c = g_842398;
        mv = -1;
        g_842398 = -1;
        g_8423a8 = 20;
        g_8423ac = 1;
    }
    else
    {
        g_8423ac = 0;
        g_8423a8 = 0;
    }
    int sp;
    if (g_842808 == 1)
    {
        if (mv == 1)
        {
            if (g_84229c == 0x31)
                return 0;
        }
        else
        {
            if (mv != -1)
                return 0;
            if (g_84229c == 0x30)
                return 0;
        }
    }
    if (mv == -1)
    {
        FUN_424940(0x164);
        g_8423a6 = -1;
        if (pad < -120)
            sp = 3;
        else if (pad < -60)
            sp = 10;
        else
            sp = 0x2d;
        g_8423a0 = sp;
        g_8423a4 = (short)sp;
        FUN_4285a0(g_8422bc);
        g_8422bc = FUN_428460(0x360006, 7, 1, 0x3c, 0x58);
        g_8422a0 = g_84229c;
        if (--g_84229c < 0)
            g_84229c = 0x31;
        return 0;
    }
    if (mv == 1)
    {
        FUN_424940(0x164);
        g_8423a6 = 1;
        if (pad > 120)
            sp = 3;
        else if (pad > 60)
            sp = 10;
        else
            sp = 0x2d;
        g_8423a0 = sp;
        g_8423a4 = (short)sp;
        FUN_4285a0(g_8422bc);
        g_8422bc = FUN_428460(0x360006, 7, 1, 0x1f, 0x3c);
        g_8422a0 = g_84229c;
        if ((unsigned int)++g_84229c >= 0x32)
            g_84229c = 0;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4b1010)
