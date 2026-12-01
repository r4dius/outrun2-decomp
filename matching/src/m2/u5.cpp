#include "matching.h"

struct Stats_804390
{
    int v[12];
};

struct Mark_800da8
{
    short id;
    char pad[0x102e];
};

struct Mark_80a670
{
    short id;
    char pad[0x70a];
};

struct Fade_44fd20
{
    void *owner;
    void *target;
    int stride;
    int a;
    int b;
    int c;
    int kind;
};

extern Stats_804390 g_804390_s[];
extern Stats_804390 g_80a5a8_s[];
extern Mark_800da8 g_804480_m[];
extern Mark_800da8 g_800da8_m[];
extern Mark_80a670 g_80a670_m[];
extern int g_803730[];
extern int g_800d44[];
extern char g_800d58[];
int FUN_44f880(int);
void FUN_44fbe0(int);
void FUN_44c680(void *, int, int, int, int, int);
int FUN_44fd20(Fade_44fd20 *);

// NONMATCHING: draft; LTCG register choice differs from the EXE (eax/ebx inputs).
int FUN_46fc40(int slot, int player, int mode, int arg)
{
    int *state = &g_804390_s[player + mode].v[slot];
    int *handle = &g_80a5a8_s[player + mode].v[slot];
    switch (*state)
    {
    case 0:
        break;
    case 1:
        if (!FUN_44f880(*handle))
            return 1;
        FUN_44fbe0(*handle);
        *handle = 0;
        *state = 2;
        return 0;
    default:
        return 0;
    }
    int extra = 0;
    int base = 0;
    if (!mode)
    {
        if (slot < 6)
            g_804480_m[player * 6 + slot].id = 0;
        else if (slot < 8)
        {
            g_800da8_m[slot - 6].id = 0;
            extra = 1;
            base = 6;
        }
        else
        {
            g_804390_s[player].v[slot] = 2;
            return 0;
        }
    }
    else
        g_80a670_m[player * 12 + slot].id = 0;
    FUN_44c680(g_800d58, 2, mode, arg, extra + player, slot - base);
    Fade_44fd20 f;
    f.owner = g_800d58;
    if (!mode)
    {
        f.stride = 0x1030;
        if (g_800d44[0] >= 6)
            f.target = &g_800da8_m[slot - 6];
        else
            f.target = &g_804480_m[player * 6 + slot];
    }
    else
    {
        f.target = &g_80a670_m[player * 12 + slot];
        f.stride = 0x70c;
    }
    f.a = 0;
    f.b = 0;
    f.c = 0;
    f.kind = 4;
    *handle = FUN_44fd20(&f);
    *state = 1;
    return 1;
}

// NONMATCHING: draft; 3052 LTCG passes the player in esi, the EXE in ecx.
int FUN_46fde0(int player, int arg)
{
    if (*(&g_803730[player]) == 1)
        return 0;
    if (*(&g_803730[player]) < 1)
    {
        int *slot = &g_800d44[player];
        for (;;)
        {
            if (*slot < 12)
            {
                if (!FUN_46fc40(*slot, *(&g_803730[player]), player, arg))
                    (*slot)++;
                break;
            }
            *slot = 0;
            if (++*(&g_803730[player]) >= 1)
                return *(&g_803730[player]) != 1;
        }
    }
    return *(&g_803730[player]) != 1;
}

// NONMATCHING: depends on FUN_46fde0 receiving the player in ecx.
int FUN_46fe50(int player, int arg)
{
    return FUN_46fde0(player, arg);
}

KEEP_FUNCTION(FUN_46fe50)
