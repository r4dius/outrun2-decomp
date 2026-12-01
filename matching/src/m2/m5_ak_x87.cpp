// flags: /O2 /Ob1 /GL /Gy /Op
#include "matching.h"
// Game functions from 0x482f20 upwards built with x87 float code (second file).

struct Info_4c0a10
{
    int *f0;
    char pad4[0x11];
    char f15;
    char pad16[2];
    char f18;
    char pad19[4];
    char f1d;
    char pad1e;
    char f1f;
    char f20;
    char pad21;
    char f22;
    char f23;
    char pad24[3];
    char f27;
    char pad28[0x3c - 0x28];
    unsigned char f3c;
    unsigned char f3d;
    char f3e;

    void FUN_4bf8d0();
};


struct Keys_446cf0
{
    void FUN_446cf0();
};
struct Stack_446a50
{
    void FUN_446a50();
};
extern char g_84a320[];
extern unsigned short g_5c9334[];
void FUN_429530(unsigned int, float, float, int, int);

// NONMATCHING: the call to FUN_4bf8d0 passes the record in ecx instead of edx (see FUN_4bf8d0)
void FUN_4c0a10(Info_4c0a10 *p)
{
    int k = 0;
    p->FUN_4bf8d0();
    ((Keys_446cf0 *)g_84a320)->FUN_446cf0();
    ((Stack_446a50 *)g_84a320)->FUN_446a50();
    int i = 0;
    if (p->f22 != -1)
    {
        FUN_429530(0x2e0011, 580.0f, 90.0f, 5, p->f1d);
        i = 1;
    }
    if (p->f22 != -1)
    {
        float y = (float)g_5c9334[i];
        FUN_429530(0x2e0016, 580.0f, y, 5, p->f22);
        i++;
    }
    if (p->f1f != -1 && p->f1f != 3 && p->f1f != 4)
    {
        switch (p->f1f)
        {
        case 2:
            k = 1;
            break;
        case 1:
            k = 0;
            break;
        case 0:
            k = 2;
            break;
        }
        if (p->f27 == 1)
            k += 3;
        float y = (float)g_5c9334[i];
        FUN_429530(0x2e0012, 580.0f, y, 5, k);
        i++;
    }
    if (p->f23 != -1)
    {
        float y = (float)g_5c9334[i];
        FUN_429530(0x2e0015, 580.0f, y, 5, p->f23);
        i++;
    }
    if (p->f20 != -1)
    {
        float y = (float)g_5c9334[i];
        FUN_429530(0x2e0013, 580.0f, y, 5, p->f20);
    }
}


void FUN_42d5c0(int, int, int, float, int);
void FUN_42d280(int, int, int, unsigned char, float, int);
extern char g_5c9308[];
extern int g_5c94cc[];
extern int g_5c94b8[];
extern int g_5c9440[];

void FUN_42d280_o(int, int, int, unsigned char, float, int);
// NONMATCHING: the EXE loads both index bytes into al and cl before sign-extending them, 3052 uses movsx from memory
void FUN_4c1fa0(Info_4c0a10 *p)
{
    int a = (signed char)p->f3c;
    int k = (signed char)p->f3d + a * 6;
    char v = g_5c9308[k];
    FUN_4c0a10(p);
    FUN_42d5c0(0x12003b, 0x38, 0x4f, 3.0f, -1);
    FUN_42d5c0(g_5c94cc[a], 0x38, 0x4b, 4.0f, -1);
    FUN_42d280_o(g_5c94b8[a], 0xcc, 0x16f, 0, 8.0f, -1);
    if (p->f3e != 1)
        return;
    FUN_42d5c0(g_5c9440[k], 0x38, 0x4b, 5.0f, -1);
    FUN_42d280_o(0x120006, 0x1a5, 0x172, 0, 8.0f, -1);
    if (v >= 10)
        FUN_42d280_o(0x12000f, 0x1f6, 0x172, 0, 8.0f, -1);
    switch (v % 10)
    {
    case 0:
        FUN_42d280_o(0x120010, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 1:
        FUN_42d280_o(0x12000f, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 2:
        FUN_42d280_o(0x12000e, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 3:
        FUN_42d280_o(0x12000d, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 4:
        FUN_42d280_o(0x12000c, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 5:
        FUN_42d280_o(0x12000b, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 6:
        FUN_42d280_o(0x12000a, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 7:
        FUN_42d280_o(0x120009, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 8:
        FUN_42d280_o(0x120008, 0x209, 0x172, 0, 8.0f, -1);
        break;
    case 9:
        FUN_42d280_o(0x120007, 0x209, 0x172, 0, 8.0f, -1);
        break;
    }
}
KEEP_FUNCTION(FUN_4c1fa0)
