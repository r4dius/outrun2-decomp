#include "matching.h"

struct Bonus_45e2f0;

struct Car_45e610
{
    char pad0[0x64];
    short line;
    char pad66[0x1c4 - 0x66];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    int kmh;
    char pad1f8[0xd36 - 0x1f8];
    signed char boost;
};

extern Car_45e610 *g_799d18_h;
extern Bonus_45e2f0 g_5b0158;
extern int g_7f8a90;
extern int g_7f8a98;
extern int g_7f8a9c;
extern int g_7f8aa0;
extern int g_7f8aa4;
extern short g_7f8aac;
extern int g_7f8ab0;
extern short g_7f8ab4;
extern short g_7f8ab6;
extern int g_7f24e8;
extern int g_7f8afc;
int FUN_45e2f0(Bonus_45e2f0 *b);
int FUN_450380(int);
int FUN_44c940(int);
void FUN_45bd30(int, int, int);
void FUN_487d90(int, int);
void FUN_487dd0(int);

void FUN_45bd30_o(int, int, int);
// NONMATCHING: 3052 keeps the constant 2 in ebp for the whole function; short subtraction in 32 bits
void FUN_45e610()
{
    Car_45e610 *car = g_799d18_h;
    unsigned int kmh = (int)((double)car->speed * 132.84302f);
    FUN_44c940(FUN_450380(8));
    if (g_7f8a90 != 2)
    {
        if (car->boost > 0)
        {
            short line = car->line;
            g_7f8a90 = 2;
            g_7f8a9c = 0;
            FUN_45bd30_o(0xc6, 0x3c, 0);
            g_7f8aa4 = car->kmh;
            int q = (g_7f8aa0 - g_7f24e8) / 80000;
            g_7f8aac = line;
            switch (q)
            {
            case 0:
            case 1:
            case 2:
                FUN_487d90(1, 0);
                break;
            case 3:
            case 4:
                FUN_487d90(1, 5);
                break;
            case 5:
                FUN_487d90(1, 3);
                break;
            default:
                FUN_487d90(1, 4);
                break;
            }
        }
    }
    else if (car->boost > 0)
    {
        if (--g_7f8a9c < 0)
            g_7f8a9c = 0;
    }
    else if (g_7f8a9c < 0x78)
        g_7f8a9c += 2;
    else
    {
        g_7f8a90 = 1;
        g_7f8aac = 0;
        FUN_487dd0(1);
    }
    FUN_45e2f0(&g_5b0158);
    if (g_7f8a90 == 2)
    {
        int n = g_7f8a98 + 1;
        int len = (short)(g_7f8ab6 - g_7f8ab4) * 0x5a / 100;
        short line = car->line;
        int s = (int)((float)g_7f8ab0 / (float)len * 800000.0f);
        g_7f8a98 = n;
        if (line > g_7f8aac)
        {
            g_7f8ab0 += line - g_7f8aac;
            g_7f8aac = line;
        }
        if (s > g_7f8aa0)
            g_7f8aa0 = s;
        if (kmh > 0xf0 || (kmh > 0xc8 && n % 0x3d == 0) || (kmh > 0x96 && n % 0xbd == 0))
        {
            switch (n % 5)
            {
            case 0:
                FUN_45bd30_o(0xcb, 0x3c, 0);
                break;
            case 1:
                FUN_45bd30_o(0xc7, 0x3c, 0);
                break;
            case 2:
                FUN_45bd30_o(0xc8, 0x3c, 0);
                break;
            case 3:
                FUN_45bd30_o(0xc9, 0x3c, 0);
                break;
            case 4:
                FUN_45bd30_o(0xca, 0x3c, 0);
                break;
            }
        }
    }
    g_7f8afc = g_7f8aa0 - g_7f24e8;
}

KEEP_FUNCTION(FUN_45e610)
