// Game functions from 0x4b99e0 upwards (fifty-fourth batch).
#include "matching.h"

struct Spot_m3bb
{
    int id;
    float x;
    float y;
};

struct Pos_m3bb
{
    float ax;
    float ay;
    float bx;
    float by;
};
extern Spot_m3bb g_5c7194;
extern Spot_m3bb g_5c71dc;
extern Spot_m3bb g_5c7224;
extern Spot_m3bb g_5c726c;
extern Pos_m3bb g_689ed8[];
extern signed char g_84a2bc;
extern int g_8449ac;
extern int g_8449b0;
extern int g_8449b4;
extern int g_8449b8;
extern unsigned char g_8449f4;
void FUN_4285a0(int);
int FUN_428460(int, int, int, float, float);
void __stdcall FUN_4393a6(void *, float, float, float);
void FUN_4287b0(int, void *);

void FUN_4bf780()
{
    float ay;
    float ax;
    float by;
    float bx;
    char m[0x40];
    Spot_m3bb *a = &g_5c7194;
    Spot_m3bb *b = &g_5c71dc;
    if (g_84a2bc == 2)
    {
        a = &g_5c7224;
        b = &g_5c726c;
    }
    ax = g_689ed8[g_84a2bc].ax;
    ay = g_689ed8[g_84a2bc].ay;
    bx = g_689ed8[g_84a2bc].bx;
    by = g_689ed8[g_84a2bc].by;
    FUN_4285a0(g_8449ac);
    FUN_4285a0(g_8449b0);
    FUN_4285a0(g_8449b4);
    FUN_4285a0(g_8449b8);
    g_8449ac = -1;
    g_8449b0 = -1;
    g_8449b4 = -1;
    g_8449b8 = -1;
    if (g_8449f4 & 2)
    {
        g_8449b4 = FUN_428460(a->id, 10, 1, a->x, a->y);
        FUN_4393a6(m, ax, ay, 0.0f);
        FUN_4287b0(g_8449b4, m);
    }
    if (g_8449f4 & 1)
    {
        g_8449b8 = FUN_428460(b->id, 10, 1, b->x, b->y);
        FUN_4393a6(m, bx, by, 0.0f);
        FUN_4287b0(g_8449b8, m);
    }
}
KEEP_FUNCTION(FUN_4bf780)
