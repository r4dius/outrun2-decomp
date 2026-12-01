// Game functions of the m3 share (batch eu).
#include "matching.h"

struct Cfg_m3eu
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
    unsigned int car : 3;
    unsigned int b11 : 1;
    unsigned int color : 6;
    unsigned int gear : 3;
};

struct Game_m3eu
{
    Cfg_m3eu *FUN_535ef0();
};
Game_m3eu *FUN_4035f0();

struct Link_m3eu
{
    int next[4];
};

extern int g_84b7f0;
extern Link_m3eu g_5ce400[];

void FUN_4249f0(int);

struct Menu_4e8780
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int f4;

    bool FUN_4e8410(int);
    void FUN_4e8580();
    int FUN_4e8780();
};

int Menu_4e8780::FUN_4e8780()
{
    int n;
    switch (v5(0))
    {
    case 0:
        if (!FUN_4e8410(g_84b7f0))
        {
            FUN_4249f0(3);
            return 0;
        }
        FUN_4249f0(0x40);
        switch (g_84b7f0)
        {
        case 0:
            FUN_4035f0()->FUN_535ef0()->car = 0;
            f4 = 0x3b;
            return 1;
        case 1:
            FUN_4035f0()->FUN_535ef0()->car = 1;
            f4 = 0x3b;
            return 1;
        case 2:
            FUN_4035f0()->FUN_535ef0()->car = 2;
            f4 = 0x3b;
            return 1;
        case 3:
            FUN_4035f0()->FUN_535ef0()->car = 3;
            f4 = 0x3b;
            return 1;
        case 4:
            FUN_4035f0()->FUN_535ef0()->car = 4;
            f4 = 0x3c;
            return 1;
        case 5:
            FUN_4035f0()->FUN_535ef0()->car = 5;
            f4 = 0x3c;
            return 1;
        case 6:
            FUN_4035f0()->FUN_535ef0()->car = 6;
            f4 = 0x3c;
            return 1;
        }
        return 1;
    case 1:
        FUN_4035f0()->FUN_535ef0()->car = 0;
        FUN_4035f0()->FUN_535ef0()->color = 0;
        FUN_4035f0()->FUN_535ef0()->gear = 0;
        return 2;
    case 2:
        n = g_5ce400[g_84b7f0].next[0];
        break;
    case 4:
        n = g_5ce400[g_84b7f0].next[1];
        break;
    case 5:
        n = g_5ce400[g_84b7f0].next[2];
        break;
    case 3:
        n = g_5ce400[g_84b7f0].next[3];
        break;
    default:
        return 0;
    }
    if (n != -1)
    {
        g_84b7f0 = n;
        FUN_4249f0(1);
    }
    FUN_4e8580();
    return 0;
}
KEEP_METHOD(int, Menu_4e8780, FUN_4e8780, ())
