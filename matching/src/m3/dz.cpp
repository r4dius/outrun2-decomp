// Game functions of the m3 share (hundred-and-thirtieth batch).
#include "matching.h"

struct Cfg_m3dz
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

struct Game_m3dz
{
    Cfg_m3dz *FUN_535ef0();
};
Game_m3dz *FUN_4035f0();

struct Links_m3dz
{
    int up;
    int down;
    int fwd;
    int prev;
};

extern int g_84b7f4;
extern int g_5ce70c[];
extern Links_m3dz *g_69e868[];
extern unsigned char g_7c25bd[];
int FUN_495930(int);
void FUN_4249f0(int);

struct Screen_4e9360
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
    int pick;

    void FUN_4e8f80();
    char FUN_4e90e0(int);
    int FUN_4e9360();
};

// NONMATCHING: esi/edi swapped between this and the stage index
int Screen_4e9360::FUN_4e9360()
{
    int sub = FUN_4035f0()->FUN_535ef0()->sub;
    int stage = g_5ce70c[sub] + g_84b7f4;
    switch (v5(1))
    {
    case 0:
        if (!picking)
        {
            picking = 1;
            pick = 0;
            FUN_4e8f80();
            return 0;
        }
        FUN_4035f0()->FUN_535ef0()->stage = stage;
        FUN_4035f0()->FUN_535ef0()->extra = pick;
        state = 10;
        return 1;
    case 1:
        if (picking)
        {
            picking = 0;
            pick = 0;
            FUN_4e8f80();
            return 0;
        }
        FUN_4035f0()->FUN_535ef0()->stage = 0;
        FUN_4035f0()->FUN_535ef0()->extra = 0;
        return 2;
    case 2:
        if (picking)
            return 0;
        stage = g_69e868[sub][g_84b7f4].up;
        break;
    case 4:
        if (picking)
            return 0;
        stage = g_69e868[sub][g_84b7f4].down;
        break;
    case 5:
        if (picking)
        {
            int cnt = FUN_495930(stage);
            if (pick >= cnt - 1)
                return 0;
            int v = g_7c25bd[stage * 5 + pick];
            if (v == 7 || v < 4)
                return 0;
            pick++;
            goto moved;
        }
        stage = g_69e868[sub][g_84b7f4].fwd;
        break;
    case 3:
        if (picking)
        {
            FUN_495930(stage);
            if (pick <= 0)
                return 0;
            pick--;
            goto moved;
        }
        stage = g_69e868[sub][g_84b7f4].prev;
        break;
    default:
        return 0;
    }
    if (stage == -1)
        return 0;
    if (!FUN_4e90e0(stage))
        return 0;
    g_84b7f4 = stage;
moved:
    FUN_4e8f80();
    FUN_4249f0(1);
    return 0;
}
KEEP_METHOD(int, Screen_4e9360, FUN_4e9360, ())
