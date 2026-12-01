// Game functions of the m3 share (hundred-and-sixth batch).
#include "matching.h"

struct Rec_m3db
{
    int f0;
    int laps;
    int count;
    int total;
    int f10;
    int split[5];
    int average;
    int best[4];
    int times[5];
    int hits[7];
    int f6c;
    int f70;
};

struct Race_4ff490
{
    void FUN_4ff490(int);
};

struct Ev_m3db
{
    char pad0[0x24];
    int time;
    char pad28[8];
    int a;
    int b;
};

struct Race_4ffc40
{
    char pad0[0x100];
    int order[27];
    int current;
    char pad170[0x3a14 - 0x170];
    Rec_m3db recs[8];
    char pad[0x5808 - 0x3a14 - 8 * 0x74];
    int mean;

    void FUN_4ffc40(Ev_m3db *e);
};

void Race_4ffc40::FUN_4ffc40(Ev_m3db *e)
{
    int sum = e->a + e->b;
    int n = recs[order[current]].count;
    if (current >= 0 && current <= 15)
    {
        int j;
        recs[order[current]].total += sum;
        recs[order[current]].times[n] = e->time;
        recs[order[current]].split[n] = sum;
        for (j = 0; j < 7; j++)
            recs[order[current]].hits[j] = 0;
        for (j = 0; j <= n; j++)
            recs[order[current]].hits[recs[order[current]].times[j]]++;
    }
    ((Race_4ff490 *)this)->FUN_4ff490(current);
    if (current > -1)
    {
        float s = 0.0f;
        for (int i = 0; i <= current; i++)
            s = (float)recs[order[i]].average + s;
        mean = (int)(s / ((float)current + 1.0f));
    }
}
KEEP_METHOD(void, Race_4ffc40, FUN_4ffc40, (Ev_m3db *))
