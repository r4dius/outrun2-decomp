#include "matching.h"

struct Row_6366b8
{
    int music[7];
};

struct Car_44d410
{
    char pad0[0x68];
    int course;
};

extern int g_6368c4;
extern int g_780258;
extern Car_44d410 *g_799d18_m;
extern Row_6366b8 g_6366b8[];
extern int g_6366b8_flat[];
extern int g_7d3074;
extern int g_7d3078;
extern int g_7d307c;
extern int g_7d3080;
extern int g_7d3084;
extern int g_7d3088;
extern int g_7d308c;
extern int g_7d3090;
extern int g_7d3094;
extern int g_7d30a4;
int FUN_44c940(int);
int FUN_450630(int, int);
int FUN_47fbd0(int, int, int);
int FUN_455b80(int);
int FUN_455ba0(int);

int FUN_455ba0_o(int);
// NONMATCHING: the EXE shares the return blocks at the end of the function
int FUN_44d410()
{
    if (g_6368c4 != -1)
        return g_6368c4;
    int mode = g_780258;
    Car_44d410 *car = g_799d18_m;
    Row_6366b8 *row = &g_6366b8[mode];
    if (mode == 0)
    {
        if (g_7d3074 || g_7d3078)
            return row->music[0];
        if (g_7d307c)
            return row->music[1];
        float r = (float)g_7d3088 / (float)g_7d3094;
        if (r >= 0.1f)
            return row->music[1];
        if (!(0.1f > r) || !g_7d3090)
            return row->music[2];
        if (g_7d308c < 0x104)
            return row->music[3];
        if (g_7d308c < 0x113 || g_7d3090 < 0x3c)
            return row->music[4];
        int k = FUN_44c940(car->course);
        if (!k)
            return row->music[4];
        int a = FUN_450630(k, 2);
        int b = FUN_47fbd0(k, 2, 0);
        int c = FUN_47fbd0(k, 2, 1);
        if (a - b >= 0 || a - c >= 0)
            return row->music[5];
        return row->music[6];
    }
    if (mode == 1)
    {
        if (g_7d3074 || g_7d3078)
            return row->music[0];
        if (g_7d307c)
            return row->music[1];
        float r = (float)g_7d3088 / (float)g_7d3094;
        if (r >= 0.1f)
            return row->music[1];
        if (!(0.1f > r) || 0.0f != r)
            return row->music[2];
        if (g_7d3080 || g_7d3084)
            return row->music[3];
        if (g_7d30a4 < 600)
            return row->music[4];
        if (!FUN_44c940(car->course))
            return row->music[4];
        if (g_7d308c >= 0x113)
            return row->music[6];
        return row->music[5];
    }
    if (mode == 3 || mode == 4)
    {
        int k = FUN_44c940(car->course);
        int i = FUN_455b80(k) - 1;
        int j = FUN_455ba0_o(k) - 1;
        if (i < 0 || j < 0)
            return -1;
        return g_6366b8_flat[i * 7 + j];
    }
    if (g_7d3074 || g_7d3078)
        return row->music[0];
    if (g_7d307c)
        return row->music[1];
    float r = (float)g_7d3088 / (float)g_7d3094;
    if (r >= 0.1f)
        return row->music[1];
    if (0.0f != r)
        return row->music[2];
    if (g_7d3080)
        return row->music[3];
    if (g_7d3084 >= 0x3c)
        return row->music[4];
    if (g_7d30a4 < 300)
        return row->music[2];
    if (g_7d3084 > 0)
        return row->music[5];
    return row->music[6];
}

KEEP_FUNCTION(FUN_44d410)
