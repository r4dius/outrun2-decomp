#include "matching.h"

extern int g_8428a0[4];
extern int g_842894;
extern int g_842898;
extern int g_84289c;
extern int g_8428b0;
extern int g_8428b4;
extern int g_687e24[];
short FUN_455ab0();
unsigned char FUN_456d60();
int FUN_455c20();
int FUN_455c10();
unsigned char FUN_4b89e0();
void FUN_401000(int, int, int);
void FUN_401030(int);
void FUN_429530(int, float, float, int, int);
void FUN_4285a0(int);
int FUN_428460(int, int, int, int, int);

void FUN_4b8c00()
{
    int t = FUN_455ab0();
    int racers = FUN_456d60();
    int n = FUN_455c20();
    int me = FUN_455c10() - 1;
    unsigned char m = FUN_4b89e0();
    if (m & 1)
        g_8428a0[0] = 1;
    if (m & 2)
        g_8428a0[1] = 1;
    if (m & 4)
        g_8428a0[2] = 1;
    if (m & 8)
        g_8428a0[3] = 1;
    if (g_842894 == 0 && g_842898 == -1)
    {
        g_842898 = 0x1f;
        FUN_401000(0, 0x1f, 1);
    }
    if (t == 0)
    {
        if (g_842898 != -1)
        {
            FUN_401030(t);
            g_842898 = -1;
        }
    }
    else if (t < 0)
        t = 0;
    FUN_429530(0x2e000d, 300.0f, 231.0f, 5, t / 600 % 10);
    FUN_429530(0x2e000d, 345.0f, 231.0f, 5, t / 60 % 10);
    if (racers > 1 && !g_84289c)
    {
        g_84289c = 1;
        FUN_4285a0(g_8428b0);
        g_8428b0 = FUN_428460(0x2e0054, 3, 1, 0, 0);
    }
    for (int i = 0; i < n; i++)
    {
        if (g_8428a0[i])
        {
            if (i != me)
                FUN_429530(0x2e0047, (float)g_687e24[i + n * 4 - 8], 340.0f, 5, g_842894 % 60 + i * 60);
        }
        else
            FUN_429530(0x2e0048, (float)g_687e24[i + n * 4 - 8], 340.0f, 5, i);
    }
    g_842894++;
}

KEEP_FUNCTION(FUN_4b8c00)

void FUN_4b8a20()
{
    int t = FUN_455ab0();
    int n = FUN_455c20();
    unsigned char m = FUN_4b89e0();
    if (m & 1)
        g_8428a0[0] = 1;
    if (m & 2)
        g_8428a0[1] = 1;
    if (m & 4)
        g_8428a0[2] = 1;
    if (m & 8)
        g_8428a0[3] = 1;
    if (g_842894 == 0 && g_842898 == -1)
    {
        g_842898 = 0x1f;
        FUN_401000(0, 0x1f, 1);
    }
    if (t == 0 && g_842898 != -1)
    {
        g_842898 = -1;
        FUN_401030(t);
    }
    switch (g_8428b4)
    {
    case 0:
        if (g_842894 == 10)
        {
            g_8428b4 = 1;
            FUN_4285a0(g_8428b0);
            g_8428b0 = FUN_428460(0x2e0055, 3, 1, 10, 10);
        }
        break;
    case 1:
        if (t >= 0)
        {
            FUN_429530(0x2e000d, 300.0f, 231.0f, 5, t / 600 % 10);
            FUN_429530(0x2e000d, 345.0f, 231.0f, 5, t / 60 % 10);
            for (int i = 0; i < n; i++)
            {
                if (g_8428a0[i])
                    FUN_429530(0x2e0047, (float)g_687e24[(n - 2) * 4 + i], 340.0f, 5, g_842894 % 60 + i * 60);
                else
                    FUN_429530(0x2e0048, (float)g_687e24[(n - 2) * 4 + i], 340.0f, 5, i);
            }
        }
        break;
    }
    g_842894++;
}

KEEP_FUNCTION(FUN_4b8a20)

struct Gear_487570
{
    float ratio;
    char pad4[0x4c - 4];
};

struct Tune_487570
{
    char pad[0xb94];
    float top;
    char padb98[0x10a0 - 0xb98];
    unsigned int gears;
    char pad10a4[0x10ec - 0x10a4];
    Gear_487570 gear[7];
    float f1300;
    char pad1304[0x134c - 0x1304];
    float wheel;
    char pad1350[0x1398 - 0x1350];
    float f1398;
    char pad139c[0x13e4 - 0x139c];
    float f13e4;
    char pad13e8[0x1430 - 0x13e8];
    float f1430;
    char pad1434[0x147c - 0x1434];
    float f147c;
    char pad1480[0x14c8 - 0x1480];
    float f14c8;
    char pad14cc[0x1644 - 0x14cc];
    float f1644;
};

struct Car_487570
{
    char pad[0x2b4];
    Tune_487570 *tune;
    char pad2b8[0xe10 - 0x2b8];
    float low0;
    float up[4];
    float high0;
    float high1;
    float low1;
    float low2;
    float down[4];
    float high2;
    float low3;
    float low4;
    float back[4];
    float high3;
    float rev;
};

void FUN_487570(Car_487570 *car)
{
    float k = car->tune->top / (car->tune->wheel * car->tune->gear[0].ratio * 60.2f);
    car->low0 = -9999.0f;
    car->high0 = 9999.0f;
    car->high1 = 9999.0f;
    for (unsigned int i = 1; i < car->tune->gears; i++)
        car->up[i - 1] = car->tune->f14c8 / car->tune->gear[i + 1].ratio * k;
    car->low1 = -9999.0f;
    car->low2 = -9999.0f;
    car->high2 = 9999.0f;
    for (unsigned int j = 2; j <= car->tune->gears; j++)
    {
        float v;
        if (j == 2)
            v = car->tune->f1398;
        else if (j == car->tune->gears)
            v = car->tune->f1430;
        else
            v = car->tune->f13e4;
        (&car->low1)[j] = v / car->tune->gear[j].ratio * k;
    }
    car->low3 = -9999.0f;
    car->low4 = -9999.0f;
    car->high3 = 9999.0f;
    for (unsigned int m = 2; m <= car->tune->gears; m++)
    {
        float v;
        if (m == 2)
            v = car->tune->f1398;
        else
            v = car->tune->f147c;
        (&car->low3)[m] = v / car->tune->gear[m].ratio * k;
    }
    car->rev = car->tune->f1644 / car->tune->f1300 * k;
}

KEEP_FUNCTION(FUN_487570)
