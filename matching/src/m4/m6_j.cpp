// Race HUD: position display.
#include "matching.h"

struct Car_4b9d80
{
    char pad0[0x5c];
    int f5c;
    char pad60[4];
    short f64;
};

extern int g_688b3c;
extern int g_689200;
extern int g_688d68[];
extern char g_6891fe;
extern float g_844924;
extern signed char g_6891f4[];
extern signed char g_6891e8[];
extern int g_5c6cc0[];
extern int g_5c6ce8[];
extern int g_5c6c98[];

void FUN_429530(int id, float x, float y, int a, int b);
unsigned int FUN_44fdf0();
unsigned char FUN_496440_c();
unsigned char FUN_496410_c(Car_4b9d80 *c);
void FUN_424940(int);
int FUN_4493c0_s();
int FUN_495b20_s();
void FUN_42d280(int, int, int, int, float, int);

void FUN_4b9d80(Car_4b9d80 *car)
{
    unsigned char count;
    unsigned char pos;
    unsigned char p;
    int place;
    unsigned char tens;
    unsigned char ones;
    unsigned char ctens;
    unsigned char cones;
    int colour;
    int colour2;
    int k;
    int d;
    if (g_688b3c)
        return;
    FUN_429530(0x2b005f, 0.0f, 0.0f, 1, 0);
    FUN_44fdf0();
    count = FUN_496440_c();
    p = FUN_496410_c(car) + 1;
    if (!p)
        return;
    pos = count;
    if (p <= count)
        pos = p;
    if (!g_689200 && car->f5c == 1 && car->f64 > 100)
        FUN_424940(0x518d);
    d = pos;
    g_689200 = 1;
    place = 3;
    if (FUN_4493c0_s())
    {
        if (d == 1)
            place = 0;
    }
    else if (d / 10 != 1)
        place = g_688d68[d % 10];
    tens = d / 10;
    ones = d % 10;
    cones = count % 10;
    ctens = count / 10;
    if (FUN_495b20_s() == 1 && pos == cones)
    {
        if (g_6891fe)
        {
            g_844924 += 0.03f;
            if (g_844924 >= 1.0f)
            {
                g_6891fe = 0;
                g_844924 = 1.0f;
            }
        }
        else
        {
            g_844924 -= 0.03f;
            if (0.0f >= g_844924)
            {
                g_6891fe = 1;
                g_844924 = 0.0f;
            }
        }
        colour = (unsigned char)((1.0f - g_844924) * 255.0f) << 16 | 0xff003030;
        colour2 = colour;
    }
    else
    {
        colour = -1;
        colour2 = -1;
    }
    if (tens > 0)
    {
        FUN_42d280(g_5c6cc0[tens], g_6891f4[tens] + g_6891e8[ones] + 0x1be, 0x42, 0, 2.0f, colour2);
        FUN_42d280(g_5c6cc0[ones], g_6891e8[ones] + 0x1e6, 0x42, 0, 2.0f, colour2);
    }
    else
        FUN_42d280(g_5c6cc0[ones], g_6891e8[ones] + 0x1e6, 0x42, 0, 2.0f, colour2);
    k = FUN_4493c0_s();
    if (k == 4 || k == 3)
        FUN_42d280(g_5c6ce8[place], 0x20a, 0x38, 0, 2.0f, colour);
    else
        FUN_42d280(g_5c6ce8[place], 0x20a, 0x56, 0, 2.0f, colour);
    if (ctens > 0)
    {
        FUN_42d280(g_5c6c98[ctens], 0x22c, 0x46, 0, 2.0f, -1);
        FUN_42d280(g_5c6c98[cones], 0x23c, 0x46, 0, 2.0f, -1);
    }
    else
        FUN_42d280(g_5c6c98[cones], 0x22c, 0x46, 0, 2.0f, -1);
    FUN_42d280(0x3000f, 0x21c, 0x44, 0, 2.0f, -1);
}
