// Game functions of the m3 share (hundred-and-thirty-second batch).
#include "matching.h"

struct Cfg_m3eb
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
    unsigned int sub : 3;
    unsigned int alt : 1;
    unsigned int stage : 6;
    unsigned int extra : 3;
    unsigned int rest : 11;
};

struct Game_m3eb
{
    Cfg_m3eb *FUN_535ef0();
};
Game_m3eb *FUN_4035f0();

struct Links_m3eb
{
    int up;
    int down;
    int fwd;
    int prev;
};

struct Course_m3eb
{
    char pad0[0x1c];
    int id;
    char pad20[0x58];
};

extern int g_84b7f8;
extern Course_m3eb *g_84b7d0[];
extern Links_m3eb g_5ce850[];
int FUN_4ea030(int k, int arg);
void FUN_4249f0(int);

struct Screen_4ea3c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int state;
    char pad8[0x2c];
    char picking;
    char pad35[3];
    unsigned int pick;

    void FUN_4ea210();
    int FUN_4ea3c0();
};

int Screen_4ea3c0::FUN_4ea3c0()
{
    int idx = g_84b7f8 - 1;
    idx = idx < 0 ? 0 : idx;
    int course = g_84b7d0[FUN_4035f0()->FUN_535ef0()->sub][idx].id;
    int ok = FUN_4ea030(idx, course);
    int next;
    switch (v5(0))
    {
    case 0:
        if (g_84b7f8 && !ok)
        {
            FUN_4249f0(3);
            return 0;
        }
        FUN_4249f0(0x40);
        if (g_84b7f8 && !picking)
        {
            picking = 1;
            pick = 0;
            FUN_4ea210();
            return 0;
        }
        FUN_4035f0()->FUN_535ef0()->stage = g_84b7f8;
        FUN_4035f0()->FUN_535ef0()->extra = pick;
        state = 10;
        return 1;
    case 1:
        if (picking)
        {
            picking = 0;
            pick = 0;
            FUN_4ea210();
            return 0;
        }
        FUN_4035f0()->FUN_535ef0()->stage = 0;
        FUN_4035f0()->FUN_535ef0()->extra = 0;
        return 2;
    case 2:
        if (picking)
            return 0;
        next = g_5ce850[g_84b7f8].up;
        break;
    case 4:
        if (picking)
            return 0;
        next = g_5ce850[g_84b7f8].down;
        break;
    case 5:
        if (picking)
        {
            if (pick >= (unsigned int)(FUN_4ea030(idx, course) - 1))
                return 0;
            pick++;
            goto moved;
        }
        next = g_5ce850[g_84b7f8].fwd;
        break;
    case 3:
        if (picking)
        {
            if ((int)pick <= 0)
                return 0;
            pick--;
            goto moved;
        }
        next = g_5ce850[g_84b7f8].prev;
        break;
    default:
        return 0;
    }
    if (next == -1)
        return 0;
    g_84b7f8 = next;
moved:
    FUN_4ea210();
    FUN_4249f0(1);
    return 0;
}
KEEP_METHOD(int, Screen_4ea3c0, FUN_4ea3c0, ())
