// Game functions from 0x482f20 upwards (fifteenth batch).
#include "matching.h"

struct Game_m5g
{
    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5g *FUN_4035f0_m5g();
int FUN_465eb0(int);
extern char g_6255d5[];
extern float g_698444;
extern float g_698448;
extern float g_69844c;
extern float g_698450;

struct Win_4e07a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0();
    void FUN_48cac0(int);
};

struct Text_4e07a0
{
    void FUN_4ecfb0(int, float, char, char, int);
    void FUN_4ed8a0(float, float);
    void FUN_4ed880(float);
    void FUN_4ed8c0(int);
    int FUN_4ed810();
    void FUN_4ed3e0();
};

struct Label_4edb90
{
    void FUN_4edb90();
};

struct Scr_4e07a0
{
    char pad0[0x34];
    Text_4e07a0 text;
    char pad35[0x47 - 0x35];
    char f47;
    char pad48;
    char f49;
    char pad4a[0x70 - 0x4a];
    Label_4edb90 l70;
    char pad71[0xfc - 0x71];
    Label_4edb90 lfc;
    char padfd[0x188 - 0xfd];
    int f188;
    Win_4e07a0 win;
    char pad190[0x143c - 0x190];
    char f143c;

    bool FUN_4e07a0();
    void FUN_4e08d0();
};

bool Scr_4e07a0::FUN_4e07a0()
{
    f143c = 0;
    f188 = 0;
    FUN_4035f0_m5g()->FUN_440f70(1, 0x1e, 7);
    f188 = 0;
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x3d3), g_6255d5, 0, g_698444, g_698448, g_69844c, g_698450, 7, 0);
    text.FUN_4ecfb0(0, (float)win.FUN_48ca90(), 1, 1, 0xc);
    f47 = 0;
    text.FUN_4ed8a0(win.FUN_48cad0(), win.FUN_48cae0() + 6.0f);
    text.FUN_4ed880(17.0f);
    text.FUN_4ed8c0(0xd);
    f49 = 1;
    win.FUN_48cac0((int)((text.FUN_4ed810() + 2) * 17.0f));
    FUN_4035f0_m5g()->FUN_442f20(0, 0);
    FUN_4035f0_m5g()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Scr_4e07a0, FUN_4e07a0, ())

void Scr_4e07a0::FUN_4e08d0()
{
    if (f143c)
        return;
    text.FUN_4ed3e0();
    win.v2();
    win.v3();
    l70.FUN_4edb90();
    lfc.FUN_4edb90();
}
KEEP_METHOD(void, Scr_4e07a0, FUN_4e08d0, ())

struct Car_4b99e0
{
    char pad0[0x12];
    char f12;
    char pad13[0x1054 - 0x13];
    int f1054;
};

struct Slot_799d18
{
    Car_4b99e0 *car;
    char pad4[0x38];
};
extern Slot_799d18 g_799d18_slots[6];
extern unsigned char g_79fb50_flags[6];
extern int g_78024c;
extern int g_5c6ddc[];
unsigned char FUN_456d60();
unsigned char FUN_456e20(int);
void FUN_429530(int, int, int, int, int);

void FUN_4b99e0(Car_4b99e0 *c0)
{
    if (FUN_456d60() <= 1)
        return;
    Car_4b99e0 *cars[6];
    cars[0] = c0;
    cars[1] = g_799d18_slots[1].car;
    cars[2] = g_799d18_slots[2].car;
    cars[3] = g_799d18_slots[3].car;
    cars[4] = g_799d18_slots[4].car;
    cars[5] = g_799d18_slots[5].car;
    short mask = 1;
    if ((g_79fb50_flags[1] & 3) == 2 && cars[1]->f12)
        mask = 3;
    if ((g_79fb50_flags[2] & 3) == 2 && cars[2]->f12)
        mask |= 4;
    if ((g_79fb50_flags[3] & 3) == 2 && cars[3]->f12)
        mask |= 8;
    if ((g_79fb50_flags[4] & 3) == 2 && cars[4]->f12)
        mask |= 0x10;
    if ((g_79fb50_flags[5] & 3) == 2 && cars[5]->f12)
        mask |= 0x20;
    switch (g_78024c)
    {
    case 0:
    case 1:
    case 4:
        FUN_429530(0x2d0001, 0, 0, 1, 0);
        break;
    case 2:
    case 3:
        FUN_429530(0x2d0002, 0, 0, 1, 0);
        break;
    }
    int i;
    for (i = 0; i < 6; i++)
    {
        if (mask & (1 << i))
        {
            int k = cars[i]->f1054;
            FUN_429530(g_5c6ddc[k], 0, 0, 4, FUN_456e20(k));
        }
    }
}
KEEP_FUNCTION(FUN_4b99e0)
