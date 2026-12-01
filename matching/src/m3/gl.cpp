#include "matching.h"

struct Seat_m3gl
{
    unsigned short id;
    unsigned short peer;
    int score;
    char pad8[0xc];
};

struct Net_m3gl
{
    char pad0[7];
    char host;
    char pad8[0x58 - 8];
    short *self;
    char pad5c[4];
    int count;
};

extern Net_m3gl *g_7d68ac_m3gl;
Net_m3gl **g_7d68ac_m3gl_addr_gl = &g_7d68ac_m3gl;
extern int g_850b00;
extern int g_7d68b4;
extern Seat_m3gl g_7d68e0[];

void FUN_4f4fc0(int idx, int score, char ready);

void FUN_4f51e0()
{
    if (g_7d68ac_m3gl->host && !g_850b00 && g_7d68b4 % 60)
        return;
    for (int i = 0; i < g_7d68ac_m3gl->count; i++)
    {
        short key = *g_7d68ac_m3gl->self;
        if ((g_7d68e0[i].peer & 0xfffc) == (unsigned short)key && g_7d68ac_m3gl->host && g_7d68e0[i].score >= 0)
            FUN_4f4fc0(i, g_7d68e0[i].score, (g_7d68e0[i].id & 0xfffc) == (unsigned short)key);
    }
}

KEEP_FUNCTION(FUN_4f51e0)

struct Record_m3gl
{
    unsigned int score : 24;
    unsigned int car : 4;
    unsigned int colour : 4;
    int time;
    unsigned int laps : 12;
    unsigned int player : 5;
    unsigned int manual : 1;
    unsigned int mirror : 1;
    unsigned int rest : 13;
    char name[4];
};

extern Record_m3gl g_84e580_m3gl[2][2][2][50];
extern Record_m3gl g_84ffc0_m3gl[2][2][2][10];
extern int g_7c23fc;

void FUN_4f39e0(int mode, int a, int b, int c, int d, Record_m3gl rec)
{
    rec.player = g_7c23fc;
    if (mode != 2 && mode != 3)
        g_84e580_m3gl[mode][a][b][c * 10 + d] = rec;
    else
        g_84ffc0_m3gl[mode - 2][a][b][d] = rec;
}

KEEP_FUNCTION(FUN_4f39e0)

extern int g_78024c;
extern int g_6ac898[];
extern int g_6ac8a0[];

// NONMATCHING: index arrives in eax from its only caller 4f6fe0 (m8, unwritten); without that caller it gets a stack argument
int FUN_4f65b0(int i)
{
    if (g_78024c == 1 || g_78024c == 3)
        return g_6ac8a0[i];
    return g_6ac898[i];
}
KEEP_FUNCTION(FUN_4f65b0)

extern int g_84ce70[];
extern int g_84d8e4[];
extern int g_84d6cc[];

int FUN_44f880(int);
void FUN_44fc60(int, int *, int *, int *);
int FUN_44fd80(int, int);
void FUN_49a650(int);
void FUN_4f0ba0();

// NONMATCHING: our build factors idx*4 into one base register; the EXE keeps idx in edi and builds each table pointer with lea
int FUN_4f10d0(int start, int idx)
{
    int *state = &g_84ce70[idx];
    int ret = 1;
    switch (*state)
    {
    case 0:
        if (!start)
        {
            *state = 2;
            ret = 0;
        }
        else
        {
            if (idx == 0)
            {
                g_84d8e4[0] = FUN_44fd80(start, 7);
                FUN_4f0ba0();
            }
            else
                g_84d8e4[idx] = FUN_44fd80(start, 2);
            *state = 1;
        }
        break;
    case 1:
    {
        int *h = &g_84d8e4[idx];
        if (FUN_44f880(*h))
        {
            int tmp;
            int *res = &g_84d6cc[idx];
            FUN_44fc60(*h, &tmp, &idx, res);
            FUN_49a650(*res);
            *h = 0;
            *state = 2;
            ret = 0;
        }
        break;
    }
    }
    return ret;
}

KEEP_FUNCTION(FUN_4f10d0)
