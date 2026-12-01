// Game functions from 0x4b99e0 upwards (sixty-fifth batch).
#include "matching.h"

struct Mgr_m3bm_7c23e0
{
    int f0;
};
extern Mgr_m3bm_7c23e0 g_7c23e0;
int FUN_4e81d0(int, Mgr_m3bm_7c23e0 *);
int FUN_4e8230(int, Mgr_m3bm_7c23e0 *);

bool __stdcall FUN_4e8410(int kind)
{
    int sum;
    int avg;
    unsigned i;
    int r;
    switch (kind)
    {
    case 0:
    case 4:
        return true;
    case 1:
        sum = 0;
        for (i = 0; i < 5; i++)
        {
            if (FUN_4e81d0(i, &g_7c23e0) != 7)
                sum += FUN_4e81d0(i, &g_7c23e0) + 1;
        }
        avg = sum / 5 - 1;
        if (avg >= 0 && avg != 7 && avg >= 4)
            return true;
        break;
    case 2:
        sum = 0;
        for (i = 5; i < 0xe; i++)
        {
            if (FUN_4e81d0(i, &g_7c23e0) != 7)
                sum += FUN_4e81d0(i, &g_7c23e0) + 1;
        }
        avg = sum / 9 - 1;
        if (avg >= 0 && avg != 7 && avg >= 4)
            return true;
        break;
    case 3:
        sum = 0;
        for (i = 0xe; i < 0x19; i++)
        {
            if (FUN_4e81d0(i, &g_7c23e0) != 7)
                sum += FUN_4e81d0(i, &g_7c23e0) + 1;
        }
        avg = sum / 11 - 1;
        if (avg >= 0 && avg != 7 && avg >= 4)
            return true;
        break;
    case 5:
        r = FUN_4e8230(0, &g_7c23e0);
        return r != 7 && r >= 4;
    case 6:
        r = FUN_4e8230(1, &g_7c23e0);
        return r != 7 && r >= 4;
    }
    return false;
}
KEEP_FUNCTION(FUN_4e8410)

struct Data_m3bm
{
    int kind;
    int sub;
    char pad8[4];
    void *style;
};

struct Ev_m3bm
{
    char pad0[0xc];
    int mode;
    float a0;
    float a1;
    float b0;
    float b1;
    char pad20[0x58 - 0x20];
    Data_m3bm *data;
};

struct Style_m3bm
{
    char bytes[0x18];
};
extern Style_m3bm g_6af9d0[];
extern Style_m3bm g_6afa30;
extern Style_m3bm g_6afac0;
extern Style_m3bm g_6afcd0;

struct Hook_5053a0
{
    char pad0[0xd8];
    int fd8;

    void FUN_5053a0(Ev_m3bm *);
};

// NONMATCHING: kind/sub registers swapped in the style tail
void Hook_5053a0::FUN_5053a0(Ev_m3bm *e)
{
    Data_m3bm *d = e->data;
    if (!d)
        return;
    switch (d->kind)
    {
    case 5:
        switch (d->sub)
        {
        case 2:
            e->a0 = e->a1 = 0.25f;
            e->mode = 4;
            e->b0 = e->b1 = 0.75f;
            break;
        case 1:
            e->mode = 3;
            e->a0 = e->a1 = 0.5f;
            e->b0 = e->b1 = 1.0f;
            break;
        case 0:
            e->a0 = e->a1 = 0.0f;
            e->mode = 2;
            e->b0 = e->b1 = 0.5f;
            break;
        }
        break;
    case 18:
        e->mode = 8;
        e->a0 = e->a1 = 0.0f;
        e->b0 = e->b1 = 1.0f;
        break;
    case 11:
        switch (d->sub)
        {
        case 2:
            fd8 = 1;
        }
        break;
    case 21:
        fd8 = 1;
        break;
    case 22:
        e->mode = 9;
        e->a0 = e->a1 = 0.0f;
        e->b0 = e->b1 = 1.0f;
        break;
    default:
        e->mode = 0;
        e->a0 = e->a1 = 0.0f;
        e->b0 = e->b1 = 0.0f;
        break;
    case 24:
        break;
    }
    d = e->data;
    if (d->kind == 5)
        d->style = &g_6afac0;
    else if (d->kind == 2)
        d->style = &g_6afa30;
    else if (d->kind == 0x10)
        d->style = &g_6afcd0;
    else
        d->style = &g_6af9d0[(d->sub < 2 ? d->sub : 1) + d->kind * 2];
}
KEEP_METHOD(void, Hook_5053a0, FUN_5053a0, (Ev_m3bm *))
