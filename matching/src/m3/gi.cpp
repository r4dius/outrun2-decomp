#include "matching.h"
#include <string.h>

struct Record_m3gi
{
    unsigned int score : 24;
    unsigned int car : 4;
    unsigned int colour : 4;
    int time;
    unsigned int laps : 12;
    unsigned int pad12 : 5;
    unsigned int manual : 1;
    unsigned int mirror : 1;
    unsigned int rest : 13;
    char name[4];
};

extern Record_m3gi g_84df40[100];
extern Record_m3gi g_84e580[2][2][2][50];
extern Record_m3gi g_84fe80[20];
extern Record_m3gi g_84ffc0[2][2][2][10];
extern Record_m3gi g_8504c0[100];
extern unsigned int g_5da318[4];
extern char g_5da328[4];
extern char g_5da32c[4];
extern char g_5da330[4];
extern int g_5da334[5];

void FUN_4f3cc0();
int FUN_47f110();
int FUN_449c10(int h, int m, int s, int ms);

// NONMATCHING: loop induction variables differ (EXE keeps short k and int k apart, counts r/c down with a g_5da334 pointer); bodies match
int FUN_4f3ea0()
{
    FUN_4f3cc0();
    if (FUN_47f110() && g_84df40[0].time && g_8504c0[0].time && g_84e580[0][0][0][0].time)
        return 1;
    for (int r = 0; r < 2; r++)
    {
        for (int c = 0; c < 5; c++)
        {
            for (short k = 0; k < 10; k++)
            {
                int m = (c + k) % 3;
                switch (m)
                {
                case 0:
                    strncpy(g_84df40[r * 50 + c * 10 + k].name, g_5da328, 4);
                    strncpy(g_8504c0[r * 50 + c * 10 + k].name, g_5da328, 4);
                    break;
                case 1:
                    strncpy(g_84df40[r * 50 + c * 10 + k].name, g_5da32c, 4);
                    strncpy(g_8504c0[r * 50 + c * 10 + k].name, g_5da32c, 4);
                    break;
                case 2:
                    strncpy(g_84df40[r * 50 + c * 10 + k].name, g_5da330, 4);
                    strncpy(g_8504c0[r * 50 + c * 10 + k].name, g_5da330, 4);
                    break;
                }
                g_84df40[r * 50 + c * 10 + k].score = 100000;
                g_84df40[r * 50 + c * 10 + k].laps = 0;
                g_84df40[r * 50 + c * 10 + k].time = FUN_449c10(0, 4, 50, 0);
                g_84df40[r * 50 + c * 10 + k].colour = g_5da318[(c + k) % 4];
                g_84df40[r * 50 + c * 10 + k].car = *(&g_5da334[c % 5]);
                if (k % 3 != 0 && k % 7 != 0 && k != 0)
                    g_84df40[r * 50 + c * 10 + k].manual = 0;
                else
                    g_84df40[r * 50 + c * 10 + k].manual = 1;
                g_8504c0[r * 50 + c * 10 + k].score = 100000;
                g_8504c0[r * 50 + c * 10 + k].laps = 250;
                g_8504c0[r * 50 + c * 10 + k].time = FUN_449c10(0, 4, 50, 0);
                g_8504c0[r * 50 + c * 10 + k].colour = g_5da318[(c + k + 1) % 4];
                g_8504c0[r * 50 + c * 10 + k].car = *(&g_5da334[c % 5]);
                if (k % 3 != 0 && k % 7 != 0 && k != 0)
                    g_8504c0[r * 50 + c * 10 + k].manual = 0;
                else
                    g_8504c0[r * 50 + c * 10 + k].manual = 1;
                for (short i = 0; i < 2; i++)
                {
                    for (short j = 0; j < 2; j++)
                    {
                        Record_m3gi *e = &g_84e580[r][i][j][c * 10 + k];
                        switch (m)
                        {
                        case 0:
                            strncpy(e->name, g_5da328, 4);
                            break;
                        case 1:
                            strncpy(e->name, g_5da32c, 4);
                            break;
                        case 2:
                            strncpy(e->name, g_5da330, 4);
                            break;
                        }
                        e->score = 100000;
                        e->laps = 0;
                        e->pad12 = 0;
                        e->time = FUN_449c10(0, 4, 50, 0);
                        e->colour = g_5da318[(c + k + 2) % 4];
                        e->car = *(&g_5da334[c % 5]);
                        e->manual = (unsigned char)i;
                        e->mirror = (unsigned char)j;
                    }
                }
            }
        }
    }
    for (short r = 1; r <= 2; r++)
    {
        for (short k = 0; k < 10; k++)
        {
            int m = (r + k) % 3;
            Record_m3gi *e = &g_84fe80[(r - 1) * 10 + k];
            switch (m)
            {
            case 0:
                strncpy(e->name, g_5da328, 4);
                break;
            case 1:
                strncpy(e->name, g_5da32c, 4);
                break;
            case 2:
                strncpy(e->name, g_5da330, 4);
                break;
            }
            e->score = 100000;
            e->laps = 0;
            e->time = FUN_449c10(0, 14, 40, 0);
            e->colour = g_5da318[(r + k) % 4];
            e->car = g_5da334[r];
            if (k % 3 != 0 && k % 7 != 0 && k != 0)
                e->manual = 0;
            else
                e->manual = 1;
            for (short i = 0; i < 2; i++)
            {
                for (short j = 0; j < 2; j++)
                {
                    Record_m3gi *f = &g_84ffc0[r - 1][i][j][k];
                    switch (m)
                    {
                    case 0:
                        strncpy(f->name, g_5da328, 4);
                        break;
                    case 1:
                        strncpy(f->name, g_5da32c, 4);
                        break;
                    case 2:
                        strncpy(f->name, g_5da330, 4);
                        break;
                    }
                    f->score = 100000;
                    f->laps = 0;
                    f->pad12 = 0;
                    f->time = FUN_449c10(0, 14, 40, 0);
                    f->colour = g_5da318[(r + k + 2) % 4];
                    f->car = g_5da334[r];
                    f->manual = (unsigned char)i;
                    f->mirror = (unsigned char)j;
                }
            }
        }
    }
    return 0;
}

KEEP_FUNCTION(FUN_4f3ea0)
