// Game functions of the m3 share (batch fb).
#include "matching.h"
#include <stdlib.h>

struct Group_m3fb
{
    int slots[7];
    unsigned char pick;
    unsigned char value;
    char pad1e[6];
    unsigned char count;
    char pad25;
    short pos;
    char pad28[4];
};

static inline void Swap_m3fb(int &a, int &b)
{
    int t = a;
    a = b;
    b = t;
}

struct Player_m3fb
{
    char pad0[0x70];
    short groups;
    short checks;
    char pad74[2];
    short shown;
    unsigned short colors;
};

struct Car_m3fb
{
    char pad0[0x58];
    Player_m3fb *player;
};

struct Race_m3fb
{
    void FUN_4fe6c0(int, int, float, int, int);
};

extern int g_5e5c20[];

struct Hook_50e560
{
    char pad0[4];
    Race_m3fb *race;
    char pad8[4];
    Group_m3fb lanes[49];
    char pad8a8[0x8a4 - 0xc - 49 * 0x2c];
    Group_m3fb gates[91];
    char pad184c_[4];
    int order[5];

    void FUN_50e560(Car_m3fb *car);
};

// NONMATCHING: the EXE loads lanes[g].pos once before the k > 0 test (hoisted into both paths); we load it in each branch, and a local copy changes the frame
void Hook_50e560::FUN_50e560(Car_m3fb *car)
{
    Player_m3fb *p = car->player;
    int i;
    int k;
    order[0] = 0;
    order[1] = 1;
    order[2] = 2;
    order[3] = 3;
    order[4] = 4;
    k = rand() % 5;
    Swap_m3fb(order[k], order[0]);
    for (i = 1; i < p->colors; i++)
    {
        k = rand() % 4;
        Swap_m3fb(order[1 + k], order[i]);
    }
    int found;
    do
    {
        found = 0;
        int g;
        for (g = 0; g < p->groups; g++)
        {
            int j;
            for (j = 0; j < lanes[g].count; j++)
            {
                float f = (float)(rand() & 0x7fff) * (1.0f / 32768.0f);
                if (0.4f > f)
                {
                    lanes[g].slots[j] = order[0];
                    found++;
                }
                else if (f > 0.8f && p->colors > 1)
                    lanes[g].slots[j] = order[1 + rand() % (p->colors - 1)];
                else
                    lanes[g].slots[j] = 5;
            }
        }
    } while (!found);
    for (k = 0; k < p->checks; k++)
    {
        int pick = rand() % gates[k].count;
        gates[k].pick = pick;
        gates[k].value = order[0];
        int j;
        for (j = 0; j < gates[k].count; j++)
            gates[k].slots[j] = 0;
        int g;
        for (g = 0; g < p->groups; g++)
        {
            for (j = 0; j < lanes[g].count; j++)
            {
                if ((k <= 0 || lanes[g].pos > gates[k - 1].pos) && lanes[g].pos < gates[k].pos)
                {
                    if (lanes[g].slots[j] == order[0])
                        gates[k].slots[pick]++;
                }
            }
        }
        for (j = 0; j < gates[k].count; j++)
        {
            if (j != pick)
            {
                int v;
                do
                {
                    v = rand() % 8 + gates[k].slots[pick] - 4;
                    gates[k].slots[j] = v;
                } while (v == gates[k].slots[pick] || v <= 0);
            }
        }
    }
    race->FUN_4fe6c0(g_5e5c20[gates[p->shown].value], 0, 0.5f, 1, 0);
}
KEEP_METHOD(void, Hook_50e560, FUN_50e560, (Car_m3fb *))
