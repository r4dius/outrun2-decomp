// Game functions from 0x4b99e0 upwards (fifty-fifth batch).
#include "matching.h"
#include <string.h>
#include <stdlib.h>

struct Cfg_m3bc_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3bc_4035f0
{
    Cfg_m3bc_535ef0 *FUN_535ef0();
};
Game_m3bc_4035f0 *FUN_4035f0();

struct Menu_m3bc_51be30
{
    void FUN_51be30();
    void FUN_51bc30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct Choice_m3bc_68ba94
{
    int next;
    char multi;
    char pad5[3];
};
extern Choice_m3bc_68ba94 g_68ba94[];

struct Screen_4c5a50
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int next;
    char pad8[0x34 - 8];
    Menu_m3bc_51be30 menu;
    char pad35[0xe8 - 0x35];
    int kind;
    char padec[0x14c - 0xec];
    char done;
    char pad14d[3];
    int result;

    int FUN_4c5a50();
};

int Screen_4c5a50::FUN_4c5a50()
{
    int k;
    if (done)
        return result;
    menu.FUN_51be30();
    switch (v5(1))
    {
    case 0:
        k = kind;
        next = g_68ba94[k].next;
        if (k < 3)
            FUN_4035f0()->FUN_535ef0()->mode = k;
        else if (k == 3)
            FUN_4035f0()->FUN_535ef0()->mode = 4;
        else
            FUN_4035f0()->FUN_535ef0()->mode = 6;
        result = g_68ba94[kind].multi ? 4 : 1;
        menu.FUN_51bc30();
        done = 1;
        break;
    case 1:
        FUN_4035f0()->FUN_535ef0()->mode = 0;
        result = 2;
        menu.FUN_51bc30();
        done = 1;
        break;
    case 3:
        menu.FUN_51bba0();
        break;
    case 5:
        menu.FUN_51bb10();
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c5a50, FUN_4c5a50, ())

struct Rec_m3bc
{
    int f0;
    char pad4[8];
    char state;
    char padd[3];
    int f10;
};

struct DataB_m3bc
{
    char pad0[0x5c];
    Rec_m3bc *recs;
    char pad60[0x78 - 0x60];
    unsigned char count;
    char pad79;
    short marks[3];
    int prev[3];
    int picks[3];
    char pad98[2];
    unsigned char marksCount;
};

struct EvB_m3bc
{
    short w0;
    short w2;
    char pad4[0x54];
    DataB_m3bc *data;
};
int FUN_5212d0(Rec_m3bc *);

struct Mode_50fd80
{
    char pad0[0xc];
    int recCount;
    char pad10[0x3c - 0x10];
    int range;

    void FUN_50fd80(EvB_m3bc *);
};

void Mode_50fd80::FUN_50fd80(EvB_m3bc *e)
{
    DataB_m3bc *d = e->data;
    int i;
    int j;
    int r;
    int dup;
    if (!d->recs)
        return;
    if (d->count > 3)
        d->count = 3;
    for (i = 0; i < d->count; i++)
    {
        d->picks[i] = range;
        do
        {
            dup = 0;
            r = rand() % range;
            for (j = 0; j < i; j++)
            {
                if (d->picks[j] == r)
                {
                    dup = 1;
                    j = i;
                }
            }
        } while (dup == 1);
        d->picks[i] = r;
    }
    if (d->marksCount > 3)
        d->marksCount = 3;
    for (i = 0; i < d->marksCount; i++)
        d->prev[i] = d->picks[i];
    int step = (e->w2 - e->w0) / d->marksCount;
    memset(d->marks, 0xff, sizeof(d->marks));
    for (int k = 0; k < d->marksCount; k++)
        d->marks[k] = step * k + e->w0;
    recCount = FUN_5212d0(d->recs);
    for (i = 0; i < recCount; i++)
    {
        d->recs[i].state = 2;
        d->recs[i].f10 = 0;
        d->recs[i].f0 = 0;
    }
}
KEEP_METHOD(void, Mode_50fd80, FUN_50fd80, (EvB_m3bc *))

struct Group_m3bc
{
    int vals[9];
    unsigned char count;
    char pad25[7];
};

struct Hand_m3bc
{
    int out[7];
    char half;
    char last;
    char pad1e[6];
    unsigned char total;
    char pad25[7];
};

struct DataC_m3bc
{
    char pad0[0x70];
    short groups;
};

struct EvC_m3bc
{
    char pad0[0x58];
    DataC_m3bc *data;
};

struct Mode_50c5c0
{
    char pad0[0xc];
    Group_m3bc groups[0x31];
    char pad[0x8a4 - 0xc - 0x31 * 0x2c];
    Hand_m3bc hands[0x31];

    void FUN_50c5c0(EvC_m3bc *);
};

void Mode_50c5c0::FUN_50c5c0(EvC_m3bc *e)
{
    DataC_m3bc *d = e->data;
    int g;
    for (g = 0; g < d->groups; g++)
    {
        int i;
        int same;
        int half;
        int src;
        int cmp;
        hands[g].total = groups[g].count * 2;
        for (i = 0; i < groups[g].count; i++)
            groups[g].vals[i] = rand() % 6;
        same = 0;
        half = rand() % 2;
        hands[g].half = half;
        src = 0;
        cmp = 0;
        for (i = 0; i < hands[g].total; i++)
        {
            if (i >= groups[g].count * half && i < (half + 1) * groups[g].count)
            {
                hands[g].last = groups[g].vals[src];
                hands[g].out[i] = groups[g].vals[src];
                src++;
            }
            else
            {
                hands[g].out[i] = rand() % 6;
                if (hands[g].out[i] == groups[g].vals[cmp])
                    same++;
                while (same == groups[g].count)
                {
                    same--;
                    hands[g].out[i] = rand() % 6;
                    if (hands[g].out[i] == groups[g].vals[cmp])
                        same++;
                }
                cmp++;
            }
        }
    }
}
KEEP_METHOD(void, Mode_50c5c0, FUN_50c5c0, (EvC_m3bc *))

struct HandU_m3bc
{
    int out[7];
    unsigned char pick;
    unsigned char last;
    char pad1e[6];
    unsigned char total;
    char pad25[7];
};

struct DataD_m3bc
{
    char pad0[8];
    signed char b8;
    char pad9[0x72 - 9];
    short groups;
};

struct EvD_m3bc
{
    char pad0[0x58];
    DataD_m3bc *data;
};

struct Mode_50cac0
{
    char pad0[0xc];
    Group_m3bc groups[0x31];
    char pad[0x8a4 - 0xc - 0x31 * 0x2c];
    union
    {
        HandU_m3bc hands[0x31];
        int table[0x31][11];
    };

    void FUN_50cac0(EvD_m3bc *);
};

void Mode_50cac0::FUN_50cac0(EvD_m3bc *e)
{
    DataD_m3bc *d = e->data;
    int g;
    for (g = 0; g < d->groups; g++)
    {
        int i;
        hands[g].pick = rand() % hands[g].total;
        if (e->data->b8 < 0)
            hands[g].last = rand() % 7;
        else
            hands[g].last = e->data->b8;
        groups[g].vals[0] = hands[g].last;
        groups[g].count = 1;
        for (i = 0; i < hands[g].total; i++)
        {
            if (i == hands[g].pick)
                table[g][i] = hands[g].last;
            else
            {
                for (;;)
                {
                    int dup = 0;
                    int j;
                    hands[g].out[i] = rand() % 7;
                    if (hands[g].out[i] == hands[g].last)
                        continue;
                    for (j = 0; j < i; j++)
                    {
                        if (hands[g].out[i] == table[g][j])
                        {
                            dup = 1;
                            j = i;
                        }
                    }
                    if (dup != 1)
                        break;
                }
            }
        }
    }
}
KEEP_METHOD(void, Mode_50cac0, FUN_50cac0, (EvD_m3bc *))
