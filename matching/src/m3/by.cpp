// Game functions of the m3 share (seventy-seventh batch).
#include "matching.h"

struct Rec_m3by
{
    int done;
    int f4;
    short start;
    signed char kind;
    char padb[9];
};

struct Car_m3by
{
    char pad0[0x64];
    short lap;
};
extern int g_680ad4;
extern int g_680ad8;
extern unsigned char g_79fb48[];
int FUN_440370(int);

struct Race_4fc0b0
{
    char pad0[0x7630];
    Rec_m3by *table;
    int base;
    int pos;
    char pad763c[0x7654 - 0x763c];
    int pairs;
    char pad7658[8];
    Car_m3by *car;

    int FUN_4fbbb0(Rec_m3by *, Rec_m3by *);
    void FUN_4fc0b0();
};

void Race_4fc0b0::FUN_4fc0b0()
{
    Rec_m3by *last;
    int i;
    if (!table)
        return;
    last = table;
    if (pos >= 100)
        return;
    i = pos;
    do
    {
        if (pairs)
        {
            int miss;
            if (i == 99)
                return;
            miss = 0;
            for (int j = 0; j < g_680ad8; j++)
            {
                int k = g_680ad4 + j + 8;
                if (!(g_79fb48[k] & 3) && !FUN_440370(k))
                {
                    miss++;
                    if (miss >= 2)
                        j = g_680ad8;
                }
            }
            if (miss < 2)
                return;
        }
        if (i > 0)
            last = &table[i - 1];
        Rec_m3by *r = &table[i];
        if (r->done != 1)
        {
            if (r->start < 0 || r->kind < 0)
                return;
            int start = r->start + base;
            int lap = car->lap;
            if (start < lap + 30)
            {
                r->done = 1;
                pos++;
                if (pairs)
                {
                    pos++;
                    i++;
                }
            }
            else
            {
                if (start > lap + 100)
                    return;
                if (!FUN_4fbbb0(r, last))
                    return;
                if (pairs)
                {
                    pos++;
                    i++;
                    FUN_4fbbb0(&table[i], last);
                }
                pos++;
            }
        }
        i++;
    } while (i < 100);
}
KEEP_METHOD(void, Race_4fc0b0, FUN_4fc0b0, ())
