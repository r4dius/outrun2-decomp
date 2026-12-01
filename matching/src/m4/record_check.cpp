#include "matching.h"
// Checks whether the current race time would enter the local record table.

struct Rec_4b1dd0
{
    unsigned int car : 24;
    unsigned int course : 4;
    unsigned int mode : 4;
    int time;
    unsigned int index : 12;
    unsigned int extra : 5;
    unsigned int gear : 1;
    unsigned int view : 1;
    unsigned int rest : 13;
    char used;
    char pad[3];
};

int FUN_4b99d0(const int *p);
char FUN_48b140();
int FUN_451180(int i);
char FUN_48b180();
char FUN_48b1a0();
int FUN_450320();
int FUN_4f3440(int n, Rec_4b1dd0 *recs, int *out, int mode, int a, int b, int d, int e);
extern int *g_799d18;
extern int g_780258;
extern int g_78024c;

// NONMATCHING: the EXE inserts the bitfields into the uninitialised record words and keeps the result in memory
int FUN_4b1dd0()
{
    int car = FUN_4b99d0(g_799d18);
    int mode = FUN_48b140();
    int time = FUN_451180(0);
    char gear = FUN_48b180();
    char view = FUN_48b1a0();
    int course = FUN_450320();
    if (course >= 16)
        course = 0;
    int result = 0;
    if (g_780258)
        return 0;
    if (view < 0)
        view = 0;
    Rec_4b1dd0 rec;
    rec.car = car;
    rec.mode = mode;
    rec.course = course;
    rec.time = time;
    rec.index = 0;
    rec.gear = gear;
    rec.view = view;
    rec.used = 0;
    int kind;
    switch (course)
    {
    case 0:
        kind = 10;
        break;
    case 1:
    case 2:
    case 4:
    case 8:
        kind = 11;
        break;
    case 3:
    case 5:
    case 6:
    case 9:
    case 10:
    case 12:
        kind = 12;
        break;
    case 7:
    case 11:
    case 13:
    case 14:
        kind = 13;
        break;
    case 15:
        kind = 14;
        break;
    default:
        kind = 15;
        break;
    }
    int rank;
    FUN_4f3440(1, &rec, &rank, 0, g_78024c, kind - 10, gear, view);
    if (rank >= 0 && rank <= 4)
        return 1;
    return result;
}
KEEP_FUNCTION(FUN_4b1dd0)
