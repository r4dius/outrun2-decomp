// Game functions of the m3 share (ninety-eighth batch).
#include "matching.h"

struct Player_m3ct
{
    char pad0[0xe78];
    unsigned int fe78;
};

struct Net_m3ct_7f9460
{
    int FUN_55a930();
};
extern Net_m3ct_7f9460 g_7f9460;
extern Player_m3ct *g_799d18;
extern unsigned int g_84bcf4;
extern int g_84bcf8;
extern unsigned char g_84bcfc;
extern float g_84bd00;
extern int g_84b900[];
extern int g_84bc5c[];
int FUN_44ff10();
int FUN_496510();
unsigned int FUN_495890();
int FUN_4b99d0(int *p);
unsigned int FUN_45b820();

// NONMATCHING: player lands in esi and the score delta clamp becomes cmovs; the EXE uses edi and sets/dec/and
void FUN_4ef550(int kind)
{
    Player_m3ct *p = g_799d18;
    g_84bcf4 = 0;
    if (FUN_44ff10() && kind == 6)
    {
        int a = FUN_496510();
        int b = FUN_495890();
        int d = g_84b900[a] - g_84b900[b];
        if (d < 0)
            d = 0;
        g_84bcf4 += d;
    }
    else if (kind == 4)
    {
        float f = g_84bd00 * 50.0f;
        float t = 100.0f > f ? 100.0f : f;
        g_84bd00 = 0.0f;
        g_84bcf4 += (unsigned int)t;
    }
    if (g_84bcfc)
    {
        g_84bcf4 += g_84bc5c[kind];
        switch (kind)
        {
        case 1:
        case 9:
            g_84bcf4 += FUN_4b99d0((int *)p) / 1000;
            break;
        case 2:
            g_84bcf4 += (unsigned int)(((float)(int)FUN_45b820() * 0.0001f) * 0.4f);
            break;
        }
        g_84bcfc = 0;
    }
    else
    {
        switch (kind)
        {
        case 1:
        case 9:
            g_84bcf4 += FUN_4b99d0((int *)p) / 3000;
            break;
        case 2:
            g_84bcf4 += (unsigned int)(((float)(int)FUN_45b820() * 0.0001f) * 0.1f);
            break;
        }
    }
    g_84bcf4 += g_84bcf8;
    if (!g_7f9460.FUN_55a930())
        g_84bcf4 += p->fe78 / 60 * 5;
    p->fe78 = 0;
}
KEEP_FUNCTION(FUN_4ef550)
