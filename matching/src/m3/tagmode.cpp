// Race-mode HUD update for the timed tag/countdown modes (menu frame 4970e0).
#include "matching.h"

struct Sprite_m3tg
{
    int f0;
    int f4;
    int f8;
    char padc[0xa0 - 0xc];

    void FUN_465250();
    void FUN_465310(float x, float y, float z, int flag);
    void FUN_4653c0(float x, float y, float z, int flag);
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
};

struct Car_m3tg
{
    char pad0[0x4];
    unsigned int f4;
    char pad8[0x1c4 - 0x8];
    float speed;
    char pad1c8[0x244 - 0x1c8];
    unsigned int f244;
    char pad248[0xd36 - 0x248];
    signed char bd36;
    char padd37[0xda4 - 0xd37];
    signed char bda4;
    char padda5[0xdbc - 0xda5];
    float fdbc;
};

struct Racer_m3tg
{
    char pad0[0x76];
    unsigned char b76;
};

struct Mode_m3tg
{
    char pad0[0x20];
    int kind;
};

extern Sprite_m3tg g_836450;
extern Sprite_m3tg g_8364f0;
extern Sprite_m3tg g_836590;
extern Sprite_m3tg g_8363b0;
extern int g_78026c;
extern int g_780258;
extern Car_m3tg *g_799d18;
extern int g_836390;
extern int g_836394;
extern int g_836388;
extern int g_83638c;
extern int g_8363a8;
extern unsigned char g_8363a4;
extern Mode_m3tg *g_83637c;
extern const unsigned short g_5c1d44[];
extern const int g_67e6bc[];
extern const int g_67e6f8[];
extern int g_67e6b8;
extern unsigned char g_67e6ac;
extern const float g_5a460c;
extern const float g_628244;
extern const float g_5b4328;
extern const float g_6282e8;
extern const float g_62806c;

char FUN_4965a0();
int FUN_450240();
short FUN_49b2d0();
int FUN_495b20();
void FUN_45bd30(int id, int a, int b);
int FUN_4b8ef0(Car_m3tg *car);
int FUN_496580(Car_m3tg *car);
char FUN_496460(Car_m3tg *car);
void FUN_495a20();
void FUN_450230(int);
void FUN_495e90();
void FUN_45bcd0();
Racer_m3tg *FUN_477350();
int FUN_4774a0();
void FUN_424940(int);
void FUN_477430(Racer_m3tg *r);
int FUN_4961f0();
void FUN_477b60();
void FUN_495c20(Car_m3tg *car);

// NONMATCHING: the EXE keeps the racer in esi and gives the case-2 FUN_496580 call its own call site (ours shares it with case 3)
void FUN_496a30()
{
    if (!FUN_4965a0())
        return;
    g_836450.FUN_4659f0();
    g_8364f0.FUN_4659f0();
    g_836590.FUN_4659f0();
    g_8363b0.FUN_4659f0();
    if (g_78026c != 0x10 || FUN_450240() || FUN_49b2d0() > 0)
    {
        FUN_45bcd0();
        return;
    }
    Car_m3tg *car = g_799d18;
    if (g_836390)
    {
        if (g_836390 == 0x168)
        {
            g_836590.FUN_465860(0x2b0020, -1, -1, 9, 3, 170.0f, 20.0f, 1.0f, 4.0f, 1.0f, 0);
            g_836590.FUN_465970();
            g_836590.FUN_465310(1.0f, 1.0f, 0.2f, 0);
            g_836590.FUN_4653c0(170.0f, -80.0f, 0.2f, 0);
            g_836450.FUN_465860(0x2b003e, -1, -1, 10, 3, 170.0f, 20.0f, 1.0f, 4.0f, 1.0f, 0);
            g_836450.FUN_465970();
            g_836450.FUN_465310(1.0f, 1.0f, 0.2f, 0);
            g_836450.FUN_4653c0(170.0f, -80.0f, 0.2f, 0);
        }
        else if (g_836390 == 0xb4)
        {
            FUN_45bd30(g_5c1d44[FUN_495b20()], 0xb4, 0xf);
            g_836590.FUN_465250();
            g_836590.FUN_465860(0x2b0020, -1, -1, 9, 5, 170.0f, 20.0f, 1.0f, 4.0f, 1.0f, 0);
            g_836590.FUN_465970();
            g_836590.FUN_465310(1.0f, 1.0f, 0.2f, 0);
            g_836590.FUN_4653c0(170.0f, -80.0f, 0.2f, 0);
            g_836450.FUN_465250();
            g_836450.FUN_465860(g_67e6bc[FUN_495b20()], -1, -1, 10, 3, 170.0f, 20.0f, 1.0f, 4.0f, 1.0f, 0);
            g_836450.FUN_465970();
            g_836450.FUN_465310(1.0f, 1.0f, 0.2f, 0);
            g_836450.FUN_4653c0(170.0f, -80.0f, 0.2f, 0);
        }
        int t = g_836390 - 1;
        if (t > 0)
            g_836390 = t - 1;
        else
            g_836390 = 0;
        if (!g_836390)
        {
            g_836590.FUN_465250();
            g_836450.FUN_465250();
        }
    }
    {
        int t = g_836394 - 1;
        if (t > 0)
            g_836394 = t - 1;
        else
            g_836394 = 0;
    }
    switch (g_83637c ? g_83637c->kind : 0)
    {
    case 3:
        if (car->f244 & 0x9c)
            break;
        if (car->bda4 > 0)
            break;
        if ((car->f4 & 0x10000) && (car->f4 & 0x4000000))
        {
            int t = g_836388 - 2000;
            if (t < 0)
                g_836388 = 0;
            else
                g_836388 = t;
            car->bda4 = 0x1e;
        }
        else if (FUN_4b8ef0(car))
            g_836388 += FUN_496580(car);
        break;
    case 2:
        if (car->bd36 > 0 && car->speed * g_5a460c > g_628244 && !(car->f244 & 0x9c) && car->bda4 <= 0)
            g_836388 += FUN_496580(car);
        break;
    case 6:
        if (FUN_496460(car))
        {
            if (g_836388 > 0)
                g_836388--;
            if (!g_836388)
            {
                FUN_495a20();
                FUN_450230(2);
                g_8363a4 = 1;
            }
            break;
        }
        if (g_780258 != 4)
            goto mode;
        g_836394 = 0xb4;
        FUN_495e90();
        FUN_45bcd0();
        return;
    case 1:
    {
        int t = g_836388 - 1;
        if (t <= 0)
            g_836388 = 0;
        else
            g_836388 = t;
        Racer_m3tg *r = FUN_477350();
        if (r && FUN_4774a0() == 2)
            g_67e6b8 = g_67e6f8[r->b76];
        int sec = g_836388 / 60;
        if (sec <= 5 && (g_8363a8 != sec || g_836388 == 1))
        {
            g_8363a8 = sec;
            FUN_424940(0x518d);
        }
        if (g_836388 == 0x168)
        {
            g_836450.FUN_465250();
            g_836450.FUN_465860(0x2b0062, -1, -1, 10, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            g_836450.FUN_465970();
        }
        else if (g_836388 < 0x168 && g_836388 > 0x3c)
        {
            if (g_67e6ac && FUN_496460(car))
            {
                FUN_45bd30(0x1f2, 0x3c, 0xa);
                g_67e6ac = 0;
            }
        }
        else if (!g_836388)
        {
            if (FUN_496460(car))
            {
                FUN_495a20();
                FUN_450230(2);
            }
            else if (g_780258 != 4)
            {
                r = FUN_477350();
                if (r)
                {
                    if (FUN_4774a0() == 2)
                    {
                        FUN_450230(1);
                        g_8363a4 = 1;
                    }
                    FUN_477430(r);
                    g_836394 = 0xb4;
                    int k = r->b76;
                    if (k < 0 || k >= 6)
                        k = 0;
                    g_67e6b8 = g_67e6f8[k];
                    g_836450.FUN_465250();
                    g_836450.FUN_465860(g_67e6f8[k], -1, -1, 10, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                    g_836450.FUN_465970();
                    FUN_45bd30(0x1f0, 0x3c, 0xa);
                }
            }
            else
                g_836394 = 0xb4;
            g_836388 = FUN_4961f0();
            g_67e6ac = 1;
        }
        break;
    }
    }
    if (g_780258 != 4)
    {
    mode:
        if (FUN_495b20() == 6 || FUN_495b20() == 1)
        {
            if (!FUN_477350())
            {
                int t = g_83638c + 1;
                if (t < 600)
                    g_83638c = t;
                else
                    g_83638c = 600;
            }
            else
            {
                int t = g_83638c - 1;
                if (t <= 0)
                    g_83638c = 0;
                else
                    g_83638c = t;
            }
        }
        car->fdbc = (float)g_83638c * g_5b4328 * g_6282e8 + g_62806c;
        FUN_477b60();
        FUN_495c20(car);
    }
    FUN_495e90();
    FUN_45bcd0();
}
KEEP_FUNCTION(FUN_496a30)
