// Game functions of the m3 share (eighty-sixth batch).
#include "matching.h"

struct Rec_m3ch
{
    int count;
    int f4;
    int total;
    char padc[0x4c - 0xc];
    unsigned int marks[5];
    char pad60[0x68 - 0x60];
    int bonus;
    float time;
    char pad70[4];
};

struct Rec74_m3ch
{
    unsigned int value;
    char pad4[0x70];
};

struct Car_m3ch
{
    char pad0[0x260];
    unsigned short f260;
};

struct Race_4ffaa0
{
    char pad0[0x100];
    int slot[0x1b];
    int cur;
    char pad170[0x3a18 - 0x170];
    union
    {
        Rec_m3ch recs[1];
        unsigned int words[1];
    };
    char pad3a8c[0x5814 - 0x3a8c];
    int f5814;
    int score;
    char pad581c[2];
    short f581e;
    short f5820;
    char pad5822[2];
    short f5824;
    char pad5826[0x7610 - 0x5826];
    int player;
    char pad7614[0x7660 - 0x7614];
    Car_m3ch *car;
    char pad7664[0x7680 - 0x7664];
    float time;

    void FUN_4ffaa0();
};

// NONMATCHING: EXE loads car->f260 before f581e for d and reloads the time only after storing the score
void Race_4ffaa0::FUN_4ffaa0()
{
    f5814 = 0;
    int idx = slot[player];
    Car_m3ch *c = car;
    if (recs[idx].count > 0)
    {
        int n = 0;
        for (int j = 0; j < 5; j++)
        {
            if (recs[idx].marks[j] > 0)
                n++;
        }
        if (n == 0)
        {
            float d = (float)(c->f260 - f581e);
            int a = (int)(f5820 / ((d * 0.7f) * 0.2f));
            if (a > 5)
                a = 5;
            int b = (int)(f5824 / ((d * 0.8f) * 0.2f));
            if (b > 5)
                b = 5;
            if (a > b)
                b = a;
            score += b * 10;
            if (time > 250.0f)
                score += (int)(time - 250.0f) * 2;
            recs[slot[cur]].bonus = score;
            recs[slot[cur]].time = time;
            recs[slot[cur]].total += recs[slot[cur]].bonus;
        }
    }
}
KEEP_METHOD(void, Race_4ffaa0, FUN_4ffaa0, ())
