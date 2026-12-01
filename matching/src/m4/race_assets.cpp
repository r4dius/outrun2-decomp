#include "matching.h"
// Race start: picks the course scenery set and loads its banks.

struct Scenery_4527f0
{
    int banks[15];
    int music;
    int extra;
    int pad44[2];
};

struct Car_4527f0
{
    char pad0[0x11];
    unsigned char model;
};

extern int g_7d3a78;
extern Car_4527f0 *g_799d18;
extern unsigned char g_7d3a80;
extern int g_78024c;
extern int g_780258;
extern int g_638e9c;
extern int g_638e98;
extern int g_7d3a7c;
extern unsigned char g_7d3a88;
extern int g_5a4624[];
extern int g_5a464c[];
extern int g_5a4674[];
extern int g_5a4618[];
extern int g_5a4740[][6];
extern int g_5a46a0[][2];
extern Scenery_4527f0 g_5a4838[];

int FUN_450380(int i);
int FUN_4524b0();
int FUN_45bf30(int laps);
void FUN_401000(int, int, int);
void FUN_4af580();
void FUN_44fcc0(int);
void FUN_44fce0(int);
void FUN_448ad0(int i, int v);
int FUN_46bbe0(int i);
void FUN_4f2020(int i, int v);
void FUN_49a650();
void FUN_42deb0(int, int);
void FUN_429920(int id, int v);

// NONMATCHING: the EXE keeps the constant 3 in ebp for the stores and the modulo
void FUN_4527f0()
{
    if (!g_7d3a78)
    {
        g_7d3a80 = g_799d18->model;
        int mode = g_78024c;
        int variant = g_780258;
        g_638e9c = (FUN_450380(8) - 10) % 5;
        if (mode == 0 || mode == 2)
            g_638e9c += 5;
        g_7d3a7c = 0;
        switch (variant)
        {
        case 0:
            g_638e98 = (FUN_4524b0() != 0) + 14;
            if (g_638e9c == 0 || g_638e9c == 2 || g_638e9c == 4 || g_638e9c == 5 || g_638e9c == 7 || g_638e9c == 9)
                g_7d3a7c = 1;
            else
                g_7d3a7c = 3;
            break;
        case 1:
            g_638e98 = g_5a4624[g_638e9c];
            g_7d3a7c = 1;
            break;
        case 2:
            switch (FUN_45bf30(4))
            {
            case 3:
            case 4:
            case 5:
                if (mode == 0 || mode == 2)
                    g_638e98 = 0x24;
                else
                    g_638e98 = 1;
                g_7d3a7c = 3;
                break;
            case 7:
                if (mode == 0 || mode == 2)
                {
                    g_638e98 = g_5a4674[g_638e9c];
                    g_7d3a7c = 3;
                    break;
                }
            case 6:
                g_638e98 = g_5a464c[g_638e9c];
                g_7d3a7c = 3;
                break;
            default:
                g_638e98 = 0;
                if (mode == 0 || mode == 2)
                    g_638e98 = 0x21;
                g_7d3a7c = 3;
                break;
            }
            break;
        default:
            g_638e98 = g_5a4624[g_638e9c];
            g_7d3a7c = 1;
            break;
        }
    }
    else
    {
        FUN_401000(0, 0x1c, 1);
        FUN_4af580();
    }
    FUN_44fcc0(0);
    FUN_44fce0(0);
    FUN_448ad0(0x57, 8);
    FUN_448ad0(0xd0, 2);
    FUN_448ad0(0xba, 8);
    FUN_448ad0(0xbb, 8);
    if (g_5a4838[g_638e98].extra)
        FUN_448ad0(FUN_46bbe0(g_7d3a80), 8);
    if (g_638e9c > 4 && g_638e9c != -1)
        FUN_448ad0(g_5a4740[g_638e9c][0], 9);
    FUN_448ad0(g_5a46a0[g_7d3a88 + g_638e9c * 2][0], 9);
    FUN_448ad0(0xcc, 2);
    if (g_7d3a7c)
        FUN_448ad0(g_5a4618[(g_7d3a7c - 1) % 3], 9);
    else
    {
        FUN_448ad0(0xcd, 9);
        FUN_448ad0(0xcf, 9);
    }
    for (int i = 0; i < 15; i++)
        FUN_448ad0(g_5a4838[g_638e98].banks[i], 9);
    FUN_4f2020(g_5a4838[g_638e98].music, 0);
    FUN_49a650();
    FUN_42deb0(0x43, 9);
    FUN_429920(0x43, 9);
}
KEEP_FUNCTION(FUN_4527f0)
