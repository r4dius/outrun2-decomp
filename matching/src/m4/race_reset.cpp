#include "matching.h"
#include <string.h>
// Race state reset before the start of a race.

struct Car_450790
{
    char pad0[0x68];
    int area;
};

struct Slot_450790
{
    Car_450790 *car;
    char pad4[0x38];
};

extern Slot_450790 g_799d18[24];
extern int g_680ad4;
extern int g_780258;
extern int g_7c24c0;
extern int g_7d39a0[14];
extern unsigned int g_7d39f0;
extern unsigned int g_7d38e8;
extern int g_7d388c[];
extern int g_7d39e0;
extern int g_7d39e4;
extern int g_7d39e8;
extern short g_7d39ec;
extern char g_7d39ee;
extern int g_7d394c;
extern int g_7d39dc;
extern int g_7d3930;
extern int g_7d3948;
extern int g_7d387c;
extern float g_7d3938;
extern float g_7d3888;
extern float g_7d39f8;
extern int g_7d3950;
extern int g_7d3990;
extern int g_7d38f0;
extern int g_7d3880;
extern int g_7d38ec;
extern float g_7d3838[];
extern int g_7d3954[];
extern int g_7d38f4[];
extern int g_7d38ac[];
extern int g_7d3650[];
extern short g_7d3940;
extern int g_7d3740;
extern char g_7d399c;
extern char g_7d399d;
extern int g_7d3874;
extern int g_7d3944;
extern int g_7d3934;
extern int g_7d393c;
extern int g_7d39f4;
extern int g_7d3884;
extern float g_7d3878;

void FUN_46fab0();
void FUN_47dac0();
int FUN_44c2c0();
char FUN_43f860();
int FUN_44dc70(int variant, int a, int b);
void FUN_4f0dd0();
int FUN_44c940(int key);
void FUN_456cf0();
void FUN_4f2ac0();

void FUN_450790()
{
    int i;
    g_7d39f0 = 0;
    g_7d38e8 = 4;
    for (i = 0; i < 14; i++)
        g_7d39a0[i] = 2;
    for (i = 0; i < g_680ad4; i++)
        g_7d388c[i] = 0x19a;
    memset(&g_7d39e0, 0xff, 15);
    FUN_46fab0();
    FUN_47dac0();
    Car_450790 *car;
    for (i = 0; i < 24; i++)
    {
        car = g_799d18[i].car;
        car->area = FUN_44c2c0();
    }
    int variant = g_780258;
    g_7d394c = FUN_44dc70(variant, FUN_44c2c0(), FUN_43f860() ? 0 : (variant == 4 ? 2 : g_7c24c0));
    g_7d39dc = 0;
    g_7d3930 = 0;
    g_7d3948 = 0;
    g_7d387c = 0;
    g_7d3938 = 0.0f;
    g_7d3888 = 0.0f;
    g_7d39f8 = 0.0f;
    g_7d3950 = 0;
    g_7d3990 = 0;
    g_7d38f0 = 0;
    g_7d3880 = 0;
    g_7d38ec = 0;
    FUN_4f0dd0();
    for (i = 0; i < 15; i++)
    {
        g_7d38f4[i] = -1;
        g_7d3954[i] = 0;
        g_7d3838[i] = 0.0f;
    }
    int area = car->area;
    g_7d38f4[FUN_44c940(area)] = area;
    if (g_780258 == 4)
        FUN_456cf0();
    FUN_4f2ac0();
    memset(g_7d3650, 0xff, 240);
    g_7d3940 = 0;
    g_7d3740 = 0;
    g_7d399c = 0;
    g_7d399d = 0;
    g_7d3874 = 0;
    g_7d3944 = 0;
    g_7d3934 = 0;
    g_7d393c = 0;
    g_7d39f4 = 0;
    g_7d3884 = 0;
    g_7d3878 = 0.0f;
    for (i = 0; i < 15; i++)
        g_7d38ac[i] = 0;
}
KEEP_FUNCTION(FUN_450790)
