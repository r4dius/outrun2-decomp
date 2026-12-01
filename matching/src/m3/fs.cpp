// Game functions of the m3 share (batch fs).
#include "matching.h"

struct Rec_m3fs
{
    unsigned int f0;
    unsigned int f4;
    unsigned int f8;
    unsigned int fc;
};

extern Rec_m3fs g_84df40[2][5][10];
extern Rec_m3fs g_8504c0[2][5][10];
extern Rec_m3fs g_84e580[2][2][2][5][10];
extern Rec_m3fs g_84fe80[2][10];
extern Rec_m3fs g_84ffc0[2][2][2][10];

int FUN_4b1680(unsigned int, int);

// NONMATCHING: mode 1 swap test: the EXE loads sorted[i] into edi and tests jae; ours loads sorted[j] first (jbe), operands canonicalised
int FUN_4f3440(int n, Rec_m3fs *recs, int *out, int mode, int a, int b, int d, int e)
{
    Rec_m3fs sorted[4];
    Rec_m3fs *table;
    short i;
    short j;
    if (n > 4 || n <= 0)
        return -1;
    int k = ((unsigned char *)recs)[3] & 0xf;
    FUN_4b1680(k, 4);
    switch (mode)
    {
    case 1:
        if (a == 2 || a == 3)
            table = g_84fe80[a - 2];
        else
            table = g_84df40[a][b];
        break;
    case 2:
        table = g_8504c0[a][b];
        break;
    default:
        if (a == 2 || a == 3)
            table = g_84ffc0[a - 2][d][e];
        else
            table = g_84e580[a][d][e][b];
        break;
    }
    for (i = 1; i < n; i++)
    {
        if ((((unsigned char *)&recs[i])[3] & 0xf) != k)
            return -1;
    }
    for (i = 0; i < n; i++)
        sorted[i] = recs[i];
    for (i = 0; i < n - 1; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            switch (mode)
            {
            case 1:
                if ((sorted[j].f0 & 0xffffff) > (sorted[i].f0 & 0xffffff))
                {
                    Rec_m3fs t1 = sorted[i];
                    sorted[i] = sorted[j];
                    sorted[j] = t1;
                }
                break;
            case 2:
                if ((sorted[i].f8 & 0xfff) < (sorted[j].f8 & 0xfff))
                {
                    Rec_m3fs t2 = sorted[i];
                    sorted[i] = sorted[j];
                    sorted[j] = t2;
                }
                break;
            default:
                if (sorted[i].f4 > sorted[j].f4)
                {
                    Rec_m3fs t3 = sorted[i];
                    sorted[i] = sorted[j];
                    sorted[j] = t3;
                }
                break;
            }
        }
    }
    for (i = 0; i < n; i++)
    {
        Rec_m3fs *r = &sorted[i];
        for (j = 0; j < 10; j++)
        {
            if (mode == 0)
            {
                if (r->f4 < table[j].f4)
                    break;
            }
            else if (mode == 1)
            {
                if ((r->f0 & 0xffffff) > (table[j].f0 & 0xffffff))
                    break;
            }
            else if ((r->f8 & 0xfff) > (table[j].f8 & 0xfff))
                break;
        }
        if (j == 10)
            out[i] = -1;
        else
            out[i] = j;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4f3440)
