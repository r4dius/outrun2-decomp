// Game functions from 0x4b99e0 upwards (thirtieth batch).
#include "matching.h"
#include <stdio.h>

extern char g_5c18c4[];
extern char g_5b026c[];
void FUN_429530(int, float, float, int, int);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_42cc00(int, int);
void FUN_42cce0(const char *);
void FUN_4297f0(int);
void FUN_4ba9d0(int, int, int, const char *, int, float);

void FUN_4bb9e0(int idx, int value)
{
    int color;
    int ids[5];
    char buf[0x14];
    ids[0] = 0x2c003d;
    ids[1] = 0x2c003e;
    ids[2] = 0x2c003f;
    ids[3] = 0x2c0040;
    ids[4] = 0x2c0041;
    color = -1;
    FUN_429530(ids[idx], 60.0f, 0.0f, 1, 1);
    if (value < 0)
    {
        value = -value;
        color = 0xffff0000;
        FUN_42ca60(3);
        FUN_42cc60(1.0f, 1.0f);
        FUN_42ccb0(1);
        FUN_42cca0(color);
        FUN_42cc00(value >= 100 ? 0x1fe : (value >= 10 ? 0x20e : 0x21e), idx * 0x15 + 0x43);
        FUN_42cce0(g_5c18c4);
    }
    FUN_4297f0(color);
    sprintf(buf, g_5b026c, value);
    FUN_4ba9d0(10, 0x21d, idx * 0x15 + 0x53, buf, 1, 1.0f);
    FUN_4297f0(-1);
}
KEEP_FUNCTION(FUN_4bb9e0)
