// Game functions from 0x4b99e0 upwards (seventy-fourth batch).
#include "matching.h"
#include <stdlib.h>

struct Rec_m3bv
{
    int f0;
    char pad4[8];
    char state;
    char padd[3];
    int value;
};

struct Data_m3bv
{
    char pad0[0x5c];
    Rec_m3bv *recs;
    char pad60[0x70 - 0x60];
    short total;
    char pad72[2];
    unsigned char level;
};

struct Ent_m3bv
{
    char pad0[0x58];
    Data_m3bv *data;
};

struct Obj_m3bv
{
    char pad0[0x80];
    Ent_m3bv *ent;
};
extern int g_6b483c[];
extern int g_6b4848[][10];
extern int g_6b48c0[];
extern int g_6b48d0[][10];
int FUN_5212d0(Rec_m3bv *);

struct Mode_50f1a0
{
    int f0;
    Obj_m3bv *obj;
    char pad8[4];
    int count;

    void FUN_50f1a0();
};

// NONMATCHING: register allocation of sum/this/index differs
void Mode_50f1a0::FUN_50f1a0()
{
    Data_m3bv *d = obj->ent->data;
    int sum;
    int i;
    int target;
    int tries;
    if (!d->recs)
        return;
    sum = 0;
    count = FUN_5212d0(d->recs);
    for (i = 0; i < count; i++)
    {
        d->recs[i].state = 3;
        unsigned char k = d->level;
        if (0.2f > (float)(rand() & 0x7fff) * (1.0f / 32768.0f))
            d->recs[i].value = g_6b48d0[k][rand() % g_6b48c0[k]];
        else
        {
            d->recs[i].value = g_6b4848[k][rand() % g_6b483c[k]];
            sum += d->recs[i].value;
        }
    }
    target = sum / 8;
    tries = 0;
    do
    {
        for (int j = 0; j < count; j++)
        {
            float r = (float)(rand() & 0x7fff) * (1.0f / 32768.0f);
            if (d->recs[j].value > 0)
            {
                if (0.7f > r)
                    d->total += (short)d->recs[j].value;
            }
            else if (0.4f > r)
                d->total += (short)d->recs[j].value;
        }
        tries++;
    } while (d->total < target && tries < 10);
}
KEEP_METHOD(void, Mode_50f1a0, FUN_50f1a0, ())
