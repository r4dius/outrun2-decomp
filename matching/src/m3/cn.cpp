// Game functions of the m3 share (ninety-second batch).
#include "matching.h"

struct Car_4b9770;
struct Car_4b9980;

struct Net_m3cn_7f9460
{
    int FUN_55a930();
};
extern Net_m3cn_7f9460 g_7f9460;
extern int *g_799d18;
extern int g_780258;
extern int g_84df1c;
extern int g_84df20;
extern int g_84df24;
extern int g_84df28;
extern int g_84df2c;
extern int g_84df30;
extern int g_84df34;
void FUN_4ef460(char a, char b, char c, char d, char e, char f);
void FUN_4ef440(int n);
int FUN_4b00f0();
char FUN_4957f0();
void FUN_4b9770(int *player, Car_4b9770 *car, int amount, int type);
void FUN_4b9980(Car_4b9980 *c);

void FUN_4f2b20(int time)
{
    int *player = g_799d18;
    int score = 0;
    if (time < 60)
        score = (60 - time) * 1000;
    if (!g_84df1c)
        score += 2500;
    if (!g_84df20)
        score += 2500;
    if (!g_84df24)
        score += 5000;
    if (!g_84df28)
        score += 10000;
    if (!g_84df2c)
        score += 2500;
    if (!g_84df30)
        score += 10000;
    if (g_84df34)
        score += g_84df34 * 1000 / 60;
    if (!g_7f9460.FUN_55a930())
    {
        FUN_4ef460(!g_84df28, !g_84df1c, !g_84df20, !g_84df24, !g_84df2c, !g_84df30);
        FUN_4ef440(60 - time < 0 ? 0 : 60 - time);
    }
    if (g_780258 == 9)
    {
        switch (FUN_4b00f0())
        {
        case 0:
            score += 100000;
            break;
        case 1:
            score += 50000;
            break;
        case 2:
            score += 25000;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            score += 12500;
            break;
        case 7:
            score += 750;
            break;
        }
    }
    if (!FUN_4957f0())
        FUN_4b9770(player, 0, score - score % 10 + 10, 4);
    FUN_4b9980((Car_4b9980 *)player);
}
KEEP_FUNCTION(FUN_4f2b20)
