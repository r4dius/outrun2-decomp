#include "matching.h"

extern int g_7d28cc[];
extern int g_7d2d68[];
extern int g_7d26c4[];
extern int g_7d26b8[];
extern int g_78026c;
extern int g_7d28b0;
extern int g_7d28b4;
extern int g_7d28b8;
extern int g_7d28bc;
extern int g_7d28c0;
extern int g_7d28c4;
extern int g_7d28c8;
int FUN_44f880(int);
void FUN_44fc60(int, int *, int *, int *);
int FUN_44fd80(int, int);
void FUN_44a940();

// NONMATCHING: the EXE keeps the state/handle pointers and the result 1 in callee-saved registers (slot arrives in edi)
int FUN_44a0f0(int name, int slot)
{
    int *state = &g_7d28cc[slot];
    int ok = 1;
    switch (*state)
    {
    case 0:
        if (!name)
        {
            *state = 2;
            return 0;
        }
        g_7d2d68[slot] = FUN_44fd80(name, 7);
        *state = 1;
        return ok;
    case 1:
    {
        int *handle = &g_7d2d68[slot];
        if (!FUN_44f880(*handle))
            return ok;
        int size;
        FUN_44fc60(*handle, &g_7d26c4[slot], &size, &g_7d26b8[slot]);
        *handle = 0;
        *state = 2;
        return 0;
    }
    }
    return 0;
}

// NONMATCHING: follows the register convention of FUN_44a0f0 (slot in edi) and duplicates the return 1
int FUN_44aa80(int n0, int n1, int n2)
{
    if (FUN_44a0f0(n0, 0) || FUN_44a0f0(n1, 1) || FUN_44a0f0(n2, 2))
        return 1;
    FUN_44a940();
    if (g_78026c == 13 || g_78026c == 14)
    {
        g_7d28b0 = 1;
        g_7d28b4 = 1;
        g_7d28b8 = 1;
        g_7d28bc = 1;
        g_7d28c0 = 1;
        g_7d28c4 = 1;
        g_7d28c8 = 3;
        return 0;
    }
    g_7d28c8 = 0;
    return 0;
}

KEEP_FUNCTION(FUN_44aa80)
