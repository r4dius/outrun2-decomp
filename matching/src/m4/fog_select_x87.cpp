// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Picks the fog/light setting of the current area and blends it towards
// the next one.

struct Fog_4160f0
{
    int f0;
    int f4;
    float f8;
    char padc[0xc];
    float f18;
    char pad1c[0x28];
};

struct Car_4160f0
{
    char pad0[0x5c];
    int track;
};

extern Fog_4160f0 g_622528[];
extern Fog_4160f0 g_8a8c18;
extern int g_78026c;
extern Car_4160f0 *g_799d18;

int FUN_452370();
int FUN_450380(int i);
int FUN_44dc50(int);
unsigned short FUN_43d470(int i);
unsigned short FUN_4503a0(int i);
int FUN_44c830();

void FUN_4160f0()
{
    float t;
    Fog_4160f0 *src;
    Car_4160f0 *car = g_799d18;
    if (g_78026c == 24)
    {
        int area = FUN_452370();
        t = 1.0f;
        int id = 15;
        if (area > -1 && area < 10)
        {
            switch (area)
            {
            case 5:
                id = 0x1d;
                break;
            case 6:
                id = 0x19;
                break;
            case 7:
                id = 0x1b;
                break;
            case 8:
                id = 0x1c;
                break;
            case 9:
                id = 0x1a;
                break;
            }
            src = &g_622528[id % 66];
        }
        else
            src = &g_622528[15];
    }
    else
    {
        if (car->track == 0)
        {
            src = &g_622528[FUN_44dc50(FUN_450380(8)) % 66];
            t = 1.0f;
        }
        else if (car->track == 1)
        {
            float half = FUN_43d470(1) * 0.5f;
            float pos = FUN_4503a0(8);
            if (pos < half)
            {
                src = &g_622528[FUN_44dc50(FUN_450380(8)) % 66];
                t = 1.0f - pos / half;
            }
            else
            {
                src = &g_622528[FUN_44dc50(FUN_44c830()) % 66];
                t = (pos - half) / half;
            }
        }
    }
    g_8a8c18 = *src;
    g_8a8c18.f18 = (g_8a8c18.f18 - 4.0f) * t + 4.0f;
    g_8a8c18.f8 = (g_8a8c18.f8 - 4.0f) * t + 4.0f;
}
KEEP_FUNCTION(FUN_4160f0)
