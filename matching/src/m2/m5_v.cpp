// Game functions from 0x482f20 upwards (twentieth batch).
#include "matching.h"

struct Ent_4d5350
{
    unsigned char f0;
    char pad1[3];
    int f4;
    char pad8[4];
    int fc;
    char pad10;
    unsigned char f11;
    unsigned char f12[8];
    unsigned char f1a;
    char pad1b;
};
extern int g_5cbe70[30];
extern int g_68ea10[30];
void FUN_482e70(int);
unsigned char FUN_4c8f90(int);
bool FUN_4c8fc0(int, int);

struct Part_4d5350
{
    void FUN_48c170(int, unsigned char);
    void FUN_48c290(int, int, int);
};

struct Cur_4d5350
{
    void FUN_48d970(void *, int, int, int, int, int, int, int);
    void FUN_48e250(float);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
};

struct Snd_4d5350
{
    void FUN_446710(void *, int, int, int, int);
};
extern char g_5cae00[];
extern char g_440061[];

struct Scr_4d5350
{
    char pad0[0x34];
    Ent_4d5350 ents[30];
    int f37c;
    Cur_4d5350 cur;
    char pad381[0x9d8 - 0x381];
    Snd_4d5350 snd;
    char pad9d9[0xaa4 - 0x9d9];
    Part_4d5350 part;
    char padaa5[0xbdc - 0xaa5];
    char fbdc;
    char padbdd[3];
    int fbe0;

    void FUN_4d3de0(int);
    void FUN_4d4430();
    bool FUN_4d5350();
};

bool Scr_4d5350::FUN_4d5350()
{
    fbe0 = 0x1c;
    FUN_482e70(1);
    int i;
    for (i = 0; i < 30; i++)
    {
        int idx = 0;
        int j;
        for (j = 0; j < 30; j++)
        {
            if (g_68ea10[j] == g_5cbe70[i])
            {
                idx = j;
                break;
            }
        }
        ents[i].fc = idx;
        ents[i].f0 = FUN_4c8f90(idx);
        int k;
        for (k = 0; k < 8; k++)
        {
            if (FUN_4c8fc0(ents[i].fc, k))
                ents[i].f12[k] = k + 1;
            else
                ents[i].f12[k] = 0xff;
        }
        ents[i].f1a = 0;
        ents[i].f11 = 1;
        for (k = 0; k < 8; k++)
        {
            if (ents[i].f12[k] != 0xff)
            {
                ents[i].f11 = ents[i].f12[k];
                break;
            }
        }
        ents[i].f4 = g_5cbe70[i];
    }
    part.FUN_48c170(ents[0].fc, ents[0].f0);
    part.FUN_48c290(ents[1].fc, 4, 1);
    fbdc = 1;
    cur.FUN_48d970(g_5cae00, 1, 2, 1, 1, 7, 0, 0);
    cur.FUN_48e250(19.0f);
    cur.FUN_48e260(-180.0f, -50.0f);
    cur.FUN_48e2a0(1);
    for (i = 0x49; i <= 0xb6; i++)
        cur.FUN_48e390(i);
    snd.FUN_446710(g_440061, 0x6d, 10, 9, 1);
    FUN_4d3de0(0x1f);
    f37c++;
    FUN_4d4430();
    return true;
}
KEEP_METHOD(bool, Scr_4d5350, FUN_4d5350, ())
