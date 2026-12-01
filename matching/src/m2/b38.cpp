#include "matching.h"

void FUN_440110(int, int);
void FUN_49fa80(int, int, int, char, int);

__forceinline void Open_4406a0(int item, char count, unsigned char wide, int sound)
{
    int flags = (wide & 1) << 6 | 0x4081;
    FUN_440110(8, sound);
    if (count < 1)
        count = 1;
    else if (count > 8)
        count = 8;
    FUN_49fa80(8, 0, item, count, flags);
}

// NONMATCHING: the EXE keeps the 0x4081 flags in esi and clamps the count in place
void FUN_4406a0(int item, char count)
{
    Open_4406a0(item, count, 0, 0x2b);
}

KEEP_FUNCTION(FUN_4406a0)

// NONMATCHING: the EXE keeps the flags in esi and clamps the count in place
void FUN_4406f0(int item, char count, unsigned char wide)
{
    Open_4406a0(item, count, wide, 0x2c);
}

KEEP_FUNCTION(FUN_4406f0)

struct Car_46e110
{
    int pad0;
    unsigned int flags;
};

extern unsigned char g_79fb50;
extern Car_46e110 *g_799d18_c46e110;
extern int g_5b40a0[];
int FUN_44c520();

// NONMATCHING: needs FUN_44c520 built without /GL (requested); then 0.64, the EXE also keeps 12000 in esi on the second path
unsigned int FUN_46e110()
{
    if ((g_79fb50 & 3) == 2)
    {
        unsigned int m = (g_799d18_c46e110->flags >> 14) & 3;
        if (m <= 2)
        {
            int base = 12000 - g_5b40a0[m];
            return base + FUN_44c520() + 5000;
        }
    }
    int base = 12000;
    return FUN_44c520() + base + 5000;
}

KEEP_FUNCTION(FUN_46e110)
