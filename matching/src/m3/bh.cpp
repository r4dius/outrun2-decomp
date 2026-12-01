// Game functions from 0x4b99e0 upwards (sixtieth batch).
#include "matching.h"

struct Game_m3bh_4035f0
{
    void FUN_440df0(int);
};
Game_m3bh_4035f0 *FUN_4035f0();
extern int g_635f34;
extern int g_635f38;
extern int g_7d33b0;
int FUN_4536c0(int);

struct Screen_4e7800
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int next;
    char pad8[0x34 - 8];
    int sel;
    char pad38[0x130e4 - 0x38];
    char extra;

    int FUN_4e7800();
};

int Screen_4e7800::FUN_4e7800()
{
    int idx;
    int key;
    if (sel < 60)
        idx = sel % 2 * 30 + sel / 2;
    else
        idx = sel;
    key = v5(1);
    if (FUN_4536c0(0x10))
    {
        switch (idx)
        {
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
            extra = 1;
            break;
        default:
            extra = 0;
            break;
        }
    }
    else
        extra = 0;
    switch (key)
    {
    case 0:
        g_635f34 = idx;
        g_635f38 = idx;
        g_7d33b0 = 0;
        switch (idx)
        {
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
            if (extra)
            {
                g_7d33b0 = 1;
                break;
            }
        default:
            g_635f38 = 0;
            break;
        }
        FUN_4035f0()->FUN_440df0(3);
        next = 0x1c;
        return 1;
    case 1:
        return 2;
    case 2:
        if (sel > 0)
            sel--;
        else
            sel = 0x41;
        break;
    case 4:
        if (sel < 0x41)
            sel++;
        else
            sel = 0;
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4e7800, FUN_4e7800, ())
