// Game functions of the m3 share (eighty-second batch).
#include "matching.h"
#include <string.h>

struct Pair_m3cd
{
    int index;
    int value;
};

extern int g_84bcb0;
extern void *g_84bcb4;
extern int g_84bcb8;
extern int g_84bcf4;
extern int g_84b920[0xcf];
extern char g_5cee0c[];
extern char g_5cee04[];
extern char g_5cedfc[];
extern int g_84b900, g_84b904, g_84b908, g_84b90c, g_84b910, g_84b914, g_84b918, g_84b91c;
extern int g_84bc90, g_84bc94, g_84bc98, g_84bc9c, g_84bca0, g_84bca4, g_84bca8, g_84bcac;
extern int g_84bc60, g_84bc64, g_84bc78, g_84bc7c, g_84bc80;
extern int g_84bcc4, g_84bcc8, g_84bcdc, g_84bce0, g_84bce4;
void FUN_4f12a0(void *, void *, int, int);
int FUN_4f1a90(void *, void *);
int FUN_4f1210(void *, void *);
void FUN_580c38(void *);

void FUN_4ef280()
{
    int *v;
    Pair_m3cd *pairs;
    int n;
    int i;
    g_84bcb8 = 1;
    FUN_4f12a0(g_5cee0c, &g_84bcb0, 0, 0);
    FUN_4f1a90(g_5cee04, &g_84bcb0);
    memset(g_84b920, 0, sizeof(g_84b920));
    for (i = 0; i < 0xcf; i++)
        g_84b920[i] = i * 10;
    v = (int *)FUN_4f1a90(g_5cee04, &g_84bcb0);
    pairs = (Pair_m3cd *)FUN_4f1a90(g_5cedfc, &g_84bcb0);
    n = FUN_4f1210(pairs, &g_84bcb0);
    for (i = 0; i < n; i++)
        g_84b920[pairs[i].index] = pairs[i].value;
    g_84bca8 = g_84b918 = v[0];
    g_84bca4 = g_84b914 = v[1];
    g_84bca0 = g_84b910 = v[2];
    g_84bc9c = g_84b90c = v[3];
    g_84bc98 = g_84b908 = v[4];
    g_84bc94 = g_84b904 = v[5];
    g_84bc90 = g_84b900 = v[6];
    g_84b91c = 0;
    g_84bcac = 0;
    g_84bc60 = v[7];
    g_84bc64 = v[9];
    g_84bc78 = v[11];
    g_84bc7c = v[15];
    g_84bc80 = v[13];
    g_84bcc4 = v[8];
    g_84bcc8 = v[10];
    g_84bcdc = v[12];
    g_84bce0 = v[16];
    g_84bce4 = v[14];
    g_84bcb0 = 0;
    FUN_580c38(g_84bcb4);
    g_84bcb4 = 0;
    g_84bcf4 = 0;
    g_84bcb8 = 1;
}
KEEP_FUNCTION(FUN_4ef280)
