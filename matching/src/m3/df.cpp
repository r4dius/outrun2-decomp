// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions of the m3 share (hundred-and-tenth batch).
#include "matching.h"

struct Rec_452f00
{
    int v[4];
};

struct RankEntry
{
    int v[4];
};

extern Rec_452f00 g_84df40[2][5][10];
extern RankEntry g_8504c0[2][5][10];
extern Rec_452f00 g_84e580[2][2][2][5][10];
extern Rec_452f00 g_84fe80[2][10];
extern Rec_452f00 g_84ffc0[2][2][2][10];
void FUN_452f00(const Rec_452f00 *src, unsigned short a, unsigned short b, unsigned short c);
void FUN_452f70(const RankEntry *e, unsigned short a, unsigned short b, unsigned short c);
void FUN_452fc0(const Rec_452f00 *src, unsigned short a, unsigned short b, unsigned short c, unsigned short d,
                unsigned short e);
void FUN_453330();

void FUN_4f3ad0()
{
    unsigned short a;
    unsigned short b;
    unsigned short c;
    unsigned short d;
    unsigned short e;
    for (a = 0; a < 2; a++)
    {
        for (b = 0; b < 5; b++)
        {
            for (c = 0; c < 10; c++)
            {
                FUN_452f00(&g_84df40[a][b][c], a, b, c);
                FUN_452f70(&g_8504c0[a][b][c], a, b, c);
                for (d = 0; d < 2; d++)
                {
                    for (e = 0; e < 2; e++)
                        FUN_452fc0(&g_84e580[a][d][e][b][c], a, d, e, b, c);
                }
            }
        }
    }
    b = 0;
    for (a = 0; a < 2; a++)
    {
        b++;
        for (c = 0; c < 10; c++)
        {
            FUN_452f00(&g_84fe80[a][c], a + 2, b, c);
            for (d = 0; d < 2; d++)
            {
                for (e = 0; e < 2; e++)
                    FUN_452fc0(&g_84ffc0[a][d][e][c], a + 2, d, e, b, c);
            }
        }
    }
    FUN_453330();
}
KEEP_FUNCTION(FUN_4f3ad0)
