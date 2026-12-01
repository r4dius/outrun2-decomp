// Game functions of the m3 share (eighty-seventh batch).
#include "matching.h"

struct Kind_m3ci
{
    int kind;
    int sub;
};

struct Row_m3ci
{
    char pad0[0x58];
    Kind_m3ci *k;
    char pad5c[0x18];
};

struct Name_m3ci
{
    char text[16];
};

extern char *g_64f080[];
extern Name_m3ci g_84b400[];
int FUN_4f1a90(void *, void *);

int FUN_4ea070(int slot, int table, int row)
{
    Row_m3ci *rows = (Row_m3ci *)FUN_4f1a90(g_64f080[table], &g_84b400[slot]);
    Kind_m3ci *k = rows[row].k;
    int sub = k->sub;
    switch (k->kind)
    {
    case 1:
        return 13;
    case 3:
        return sub == 1 ? 6 : 0;
    case 4:
        return 2;
    case 5:
        if (sub == 0)
            return 9;
        return (sub == 2) + 10;
    case 6:
        return 3;
    case 7:
        return 4;
    case 8:
        return 5;
    case 2:
    case 9:
        return 1;
    case 10:
        return 18;
    case 11:
        return sub == 1 ? 7 : 22;
    case 12:
        return 14;
    case 13:
        return 19;
    case 14:
        return 25;
    case 15:
        return 16;
    case 16:
        switch (sub)
        {
        case 0:
            return 27;
        case 1:
            return 31;
        case 2:
            return 28;
        case 3:
            return 29;
        case 4:
            return 26;
        case 5:
            return 30;
        case 6:
            return 32;
        }
        break;
    case 17:
        return 12;
    case 18:
        return 15;
    case 19:
        return 21;
    case 20:
        return 8;
    case 21:
        return 24;
    case 22:
        return 17;
    case 23:
        return 20;
    case 24:
        return 23;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4ea070)
