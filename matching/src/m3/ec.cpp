// Game functions of the m3 share (hundred-and-thirty-third batch).
#include "matching.h"

struct Row_m3ec
{
    int value;
    char pad4[0x20];
    unsigned char kind;
    char pad25;
    short limit;
    char pad28[4];
};

struct Grp_m3ec
{
    int vals[7];
    unsigned char sel;
    unsigned char val;
    char pad1e[6];
    unsigned char count;
    char pad25;
    short limit;
    char pad28[4];
};

struct Range_m3ec
{
    int lo;
    int hi;
};

struct Desc_m3ec
{
    char pad0[0x70];
    short rows;
    short groups;
};

struct Ev_m3ec
{
    char pad0[0x58];
    Desc_m3ec *desc;
};

extern Range_m3ec g_6b3ad4[];
int FUN_580f40();

struct Quiz_50cd40
{
    char pad0[0xc];
    Row_m3ec rows[50];
    Grp_m3ec groups[1];

    void FUN_50cd40(Ev_m3ec *e);
};

// NONMATCHING: register allocation: the EXE keeps this in ebp (and a stack copy) with the row counter in ebx; ours keeps this only on the stack
void Quiz_50cd40::FUN_50cd40(Ev_m3ec *e)
{
    Desc_m3ec *d = e->desc;
    int i;
    for (i = 0; i < d->rows; i++)
    {
        int k = rows[i].kind;
        rows[i].kind = 1;
        if (k && !(0.5f > (float)(FUN_580f40() & 0x7fff) * 3.0517578e-05f))
        {
            rows[i].value = FUN_580f40() % g_6b3ad4[k].hi;
            if (!rows[i].value)
                rows[i].value = 1;
        }
        else
        {
            rows[i].value = FUN_580f40() % (g_6b3ad4[k].hi - g_6b3ad4[k].lo);
            rows[i].value = g_6b3ad4[k].lo + rows[i].value;
        }
        switch (k)
        {
        case 2:
            if (FUN_580f40() % 4 == 0)
                rows[i].value = -rows[i].value;
            break;
        case 1:
            if (FUN_580f40() % 5 == 0)
                rows[i].value = -rows[i].value;
            break;
        }
    }
    for (int g = 0; g < d->groups; g++)
    {
        int sel = FUN_580f40() % groups[g].count;
        int j;
        groups[g].sel = sel;
        for (j = 0; j < groups[g].count; j++)
            groups[g].vals[j] = 0;
        for (i = 0; i < d->rows; i++)
        {
            if ((g <= 0 || rows[i].limit > groups[g - 1].limit) && rows[i].limit < groups[g].limit)
                groups[g].vals[sel] += rows[i].value;
        }
        int *p = &groups[g].vals[sel];
        groups[g].val = *p;
        for (j = 0; j < groups[g].count; j++)
        {
            if (j == sel)
                continue;
            int dup;
            do
            {
                dup = 0;
                int v = FUN_580f40() % 10 + *p - 5;
                groups[g].vals[j] = v;
                if (v == *p)
                    dup = 1;
                for (int k = 0; k < j; k++)
                {
                    if (v == groups[g].vals[k])
                        dup = 1;
                }
            } while (dup == 1);
        }
    }
}
