// Game functions from 0x4b99e0 upwards (sixty-sixth batch).
#include "matching.h"
#include <string.h>

struct Desc_m3bn
{
    int first;
};
extern Desc_m3bn g_5c8be0;
extern int g_844950;
extern int g_844960[31];
extern int g_8449f4;
extern int g_8449fc;
extern int g_844a00;
extern int g_844a04;
unsigned char FUN_456d60();
void FUN_40ec60(int);
int FUN_417f70();
void FUN_42ccb0(int);
void FUN_401000(int, int, int);
void FUN_48b130(int);

struct Hud_4bfe00
{
    Desc_m3bn *desc;
    int first;
    unsigned char b8;
    char pad9;
    struct
    {
        unsigned char low : 2;
        unsigned char high : 6;
    } ba;
    char padb;
    int fc;
    short w10;
    short w12;
    char b14;
    char b15;
    char pad16[6];
    char b1c;
    char b1d;
    char b1e;
    char b1f;
    char b20;
    char b21;
    char b22;
    char b23;
    char b24;
    char pad25[4];
    char b29;
    char b2a[5];
    char pad2f[0x58 - 0x2f];
    int f58;
};

// NONMATCHING: needs FUN_456d60/40ec60/417f70 moved to callees_nogl (move requested)
void FUN_4bfe00(Hud_4bfe00 *h)
{
    int i;
    FUN_456d60();
    FUN_40ec60(0);
    h->b1c = -1;
    h->b1d = -1;
    h->b22 = -1;
    h->b20 = -1;
    h->b1f = -1;
    h->b23 = -1;
    h->b29 = -1;
    h->f58 = -1;
    memset(h->b2a, 0, sizeof(h->b2a));
    h->b8 &= 0xfc;
    h->ba.low = 0;
    g_844950 = 0;
    h->b1e = 1;
    h->b21 = 1;
    h->b24 = -1;
    h->desc = &g_5c8be0;
    h->fc = FUN_417f70();
    h->w10 = 0;
    h->w12 = 0;
    h->b14 = 0;
    h->b15 = 0;
    h->first = h->desc->first;
    for (i = 0; i < 31; i++)
        g_844960[i] = -1;
    FUN_42ccb0(4);
    g_8449fc = 30;
    g_844a00 = 30;
    g_844a04 = 0;
    FUN_401000(0, 30, 1);
    g_8449f4 = 3;
    FUN_48b130(-1);
}
