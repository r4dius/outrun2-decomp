// Game functions of the m3 share (hundredth batch).
#include "matching.h"

struct Rec_m3cv
{
    int key;
    char pad4[0x24];
    int car;
    char pad2c[0x74 - 0x2c];
};

extern int g_5e0d10[];
extern float g_5e0d2c[];
int FUN_44c940(int);
void FUN_429530(int, float, float, int, int);

struct Race_4fe0d0
{
    char pad0[0x68];
    int alt;
    char pad6c[0x100 - 0x6c];
    int slot[0x1b];
    int last;
    char pad170[0x3a14 - 0x170];
    Rec_m3cv recs[1];
    char pad3a88[0x7604 - 0x3a88];
    int count;
    char pad7608[8];
    int player;
    char pad7614[4];
    int playerCar;

    void FUN_4fe0d0();
};

void Race_4fe0d0::FUN_4fe0d0()
{
    int id = 0x2c006c;
    int i;
    if (alt)
        id = 0x2b0060;
    FUN_44c940(recs[slot[player]].key);
    switch (count)
    {
    case 0:
    case 1:
        return;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        FUN_429530(id, 0.0f, 0.0f, 2, 0);
        for (i = 0; i <= count - 2; i++)
        {
            if (i == count - 2)
                FUN_429530(g_5e0d10[playerCar], 120.0f, g_5e0d2c[i], 4, 0);
            else
                FUN_429530(g_5e0d10[recs[slot[i]].car], 120.0f, g_5e0d2c[i], 4, 0);
        }
        break;
    case 7:
        FUN_429530(id, 0.0f, 0.0f, 3, 0);
        for (i = 0; i <= last; i++)
            FUN_429530(g_5e0d10[recs[slot[i]].car], 120.0f, g_5e0d2c[i], 4, 0);
        break;
    case 8:
        FUN_429530(id, 0.0f, 0.0f, 3, 0);
        for (i = 0; i <= last; i++)
            FUN_429530(g_5e0d10[recs[slot[i]].car], 120.0f, g_5e0d2c[i], 4, 0);
        break;
    }
}
KEEP_METHOD(void, Race_4fe0d0, FUN_4fe0d0, ())
