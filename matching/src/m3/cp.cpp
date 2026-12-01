// Game functions of the m3 share (ninety-fourth batch).
#include "matching.h"

struct Grp_m3cp
{
    int vals[7];
    unsigned char sel;
    unsigned char val;
    char pad1e[6];
    unsigned char count;
    char pad25[7];
};

struct Row_m3cp
{
    int vals[9];
    unsigned char count;
    char pad25[7];
};

struct Desc_m3cp
{
    char pad0[0x70];
    short rows;
    short groups;
};

struct Ev_m3cp
{
    char pad0[0x58];
    Desc_m3cp *desc;
};

extern int g_5e5c00[];
int FUN_580f40();

struct Quiz_50c800
{
    char pad0[0xc];
    Row_m3cp rows[50];
    Grp_m3cp groups[1];

    void FUN_50c800(Ev_m3cp *e);
};

void Quiz_50c800::FUN_50c800(Ev_m3cp *e)
{
    Desc_m3cp *d = e->desc;
    int g;
    int i;
    for (g = 0; g < d->groups; g++)
    {
        int kind = FUN_580f40() % 2;
        int other = 0;
        if (kind == 0)
            other = 1;
        groups[g].sel = FUN_580f40() % groups[g].count;
        groups[g].val = FUN_580f40() % g_5e5c00[kind];
        if (kind == 1)
            groups[g].val += 9;
        for (i = 0; i < groups[g].count; i++)
        {
            int dup;
            if (i == groups[g].sel)
            {
                groups[g].vals[i] = groups[g].val;
                continue;
            }
            for (;;)
            {
                dup = 0;
                groups[g].vals[i] = FUN_580f40() % g_5e5c00[other];
                if (other == 1)
                    groups[g].vals[i] += 9;
                if (groups[g].vals[i] == groups[g].val)
                    continue;
                for (int k = 0; k < i; k++)
                {
                    if (groups[g].vals[i] == groups[g].vals[k])
                    {
                        dup = 1;
                        k = i;
                    }
                }
                if (dup != 1)
                    break;
            }
        }
    }
    for (i = 0; i < d->rows; i++)
    {
        rows[i].count = groups[i].count;
        for (int j = 0; j < rows[i].count; j++)
            rows[i].vals[j] = groups[i].vals[j];
    }
}
KEEP_METHOD(void, Quiz_50c800, FUN_50c800, (Ev_m3cp *))
