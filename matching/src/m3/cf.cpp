// Game functions of the m3 share (eighty-fourth batch).
#include "matching.h"

struct Options_m3cf
{
    unsigned short level;
    char b2;
    char b3;
    char b4;
    char b5;
    char b6;
    char b7;
    char b8;
    char b9;
    char ba;
    char bb;
};

struct Race_m3cf
{
    int f0;
    int f4;
    short level;
    short wa;
    int key;
};

struct Rec_m3cf
{
    char pad0[0x64];
    int done[1];
};

struct Net_m3cf_7f9460
{
    int FUN_55a930();
};
extern Net_m3cf_7f9460 g_7f9460;
extern int g_80fb14;
extern Options_m3cf g_84cab4;
extern Options_m3cf g_6a5dc4;
extern Options_m3cf g_84bd08[8];
int FUN_44be30();
Rec_m3cf *FUN_44c8d0(int);
float FUN_477220();

Options_m3cf *FUN_4efb90(Race_m3cf *r)
{
    int fallback = 0;
    if (r->f0 != 0)
    {
        if (r->level >= 0x78 && FUN_44be30())
            g_84cab4 = g_84bd08[0];
        else
        {
            g_84cab4 = g_6a5dc4;
            fallback = 1;
        }
    }
    else
    {
        unsigned short level = r->level;
        for (int i = 0; i < 8; i++)
        {
            if (g_84bd08[i].level == 0xffff)
                break;
            if (g_84bd08[i].level <= level && g_84bd08[i + 1].level > level)
            {
                g_84cab4 = g_84bd08[i];
                break;
            }
        }
    }
    g_84cab4.b2 = 0;
    g_84cab4.b3 = 0;
    if (g_7f9460.FUN_55a930() || g_80fb14)
    {
        if (FUN_44c8d0(r->key)->done[r->f0])
            return &g_84cab4;
        if (!fallback)
        {
            float f = FUN_477220();
            g_84cab4.b4 = (char)(g_84cab4.b4 * f);
            if (f > 0.0f)
            {
                float t = g_84cab4.b5 / f;
                if (t > 127.0f)
                    t = 127.0f;
                g_84cab4.b5 = (char)t;
            }
        }
    }
    g_84cab4.b6 = 0;
    g_84cab4.b7 = 0;
    g_84cab4.b8 = 0;
    g_84cab4.b9 = 0;
    g_84cab4.ba = 100;
    return &g_84cab4;
}
KEEP_FUNCTION(FUN_4efb90)
