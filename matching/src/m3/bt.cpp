// Game functions from 0x4b99e0 upwards (seventy-second batch).
#include "matching.h"

struct Cfg_m3bt_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3bt_4035f0
{
    Cfg_m3bt_535ef0 *FUN_535ef0();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m3bt_4035f0 *FUN_4035f0();

struct List_m3bt_659930
{
    int FUN_48fb40(int, int, int);
};
extern List_m3bt_659930 g_659930;
extern char g_7d68bc;
extern char g_84b0f6;

struct Slot_m3bt
{
    int active;
    char pad4[0x144c - 4];
};

struct Menu_4cc970
{
    char pad0[0x334];
    char shown;
    char pad335[0x13414 - 0x335];
    Slot_m3bt slots[10];
    char pad[0x26459 - 0x13414 - 10 * 0x144c];
    char page;

    void FUN_4cc970();
};

void Menu_4cc970::FUN_4cc970()
{
    int i;
    Game_m3bt_4035f0 *g;
    if (g_7d68bc)
        return;
    for (i = 0; i < 10; i++)
    {
        if (slots[i].active)
            goto found;
    }
    if (!shown)
        return;
    if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6)
    {
        g = FUN_4035f0();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(page, 0, 0), -1, -1, 8, 0x296);
        shown = 0;
        return;
    }
    FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    shown = 0;
    return;
found:
    if (shown)
        return;
    if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6)
    {
        g = FUN_4035f0();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(page, 0, 0), -1, -1, 8, 0x296);
        shown = 1;
        return;
    }
    FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    shown = 1;
}
KEEP_METHOD(void, Menu_4cc970, FUN_4cc970, ())
