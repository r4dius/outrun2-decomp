// Game functions of the m3 share (batch fd).
#include "matching.h"
#include <stdio.h>

struct Group_m3fd
{
    int id;
    int count;
    char pad8[0xc];
    int scores[10];
    int marks[14];
};

extern int g_5b0288[];
extern float g_5b0274[];
extern int g_5b0258[];
extern char g_5b026c[];
extern int g_5e0d10[];
extern int g_5e0cf4[];

int FUN_44c940(int);
void FUN_429530(int, float, float, int, int);
void FUN_4bc990(int, int, int, const char *);

struct Hud_m3fd
{
    char pad0[0x100];
    int sel[0xe45];
    Group_m3fd groups[0x82];
    char pad[0x75f8 - 0x3a14 - 0x82 * 0x74];
    int phase;
    char pad75fc[0x14];
    int player;
    char pad7614[4];
    int pick;

    void FUN_4fdc10();
};

void Hud_m3fd::FUN_4fdc10()
{
    char buf[12];
    int k = FUN_44c940(groups[sel[player]].id);
    if (!groups[sel[player]].count)
        return;
    int icon;
    switch (groups[sel[player]].count)
    {
    case 1:
        icon = 0x2c0096;
        break;
    case 2:
        icon = 0x2c0097;
        break;
    case 4:
        icon = 0x2c00e4;
        break;
    case 5:
        icon = 0x2c00e6;
        break;
    default:
        icon = 0x2c0098;
        break;
    }
    int i;
    switch (phase)
    {
    case 0:
        return;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        FUN_429530(g_5b0288[k], 0, 0, 9, 0);
        FUN_429530(icon, 0, 0, 2, 0);
        for (i = 0; i <= phase - 2; i++)
        {
            if (i == phase - 2)
                FUN_429530(g_5e0d10[pick], 5.0f, g_5b0274[i], 4, 0);
            else
                FUN_429530(g_5e0d10[groups[sel[player]].marks[i]], 5.0f, g_5b0274[i], 4, 0);
        }
        for (i = 0; i < groups[sel[player]].count; i++)
        {
            sprintf(buf, g_5b026c, groups[sel[player]].scores[i]);
            FUN_4bc990(10, 0x19d, g_5b0258[i], buf);
        }
        break;
    case 7:
        FUN_429530(g_5b0288[k], 0, 0, 9, 0);
        FUN_429530(icon, 0, 0, 3, 0);
        for (i = 0; i < groups[sel[player]].count; i++)
        {
            FUN_429530(g_5e0d10[groups[sel[player]].marks[i]], 5.0f, g_5b0274[i], 4, 0);
            sprintf(buf, g_5b026c, groups[sel[player]].scores[i]);
            FUN_4bc990(10, 0x19d, g_5b0258[i], buf);
        }
        break;
    case 10:
        FUN_429530(0x2c0087, 0, 0, 9, 0);
        FUN_429530(g_5e0cf4[pick], 0, 0, 4, 0);
        break;
    case 11:
        FUN_429530(0x2c0087, 0, 0, 9, 0);
        break;
    }
}
KEEP_METHOD(void, Hud_m3fd, FUN_4fdc10, ())
