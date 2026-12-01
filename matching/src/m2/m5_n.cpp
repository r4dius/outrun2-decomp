// Game functions from 0x482f20 upwards (thirteenth batch).
#include "matching.h"

void FUN_43f900(int);
void FUN_42deb0(int, int);
void FUN_429920(int, int);
extern int g_836d0c;
void FUN_4b72f0(int);

void FUN_49ab90()
{
    FUN_43f900(0);
    FUN_42deb0(0x3d, 9);
    FUN_42deb0(0x12, 9);
    FUN_42deb0(0x14, 9);
    FUN_42deb0(0x15, 9);
    FUN_429920(0x3d, 9);
    FUN_42deb0(0x36, 9);
    FUN_429920(0x36, 9);
    FUN_42deb0(0x37, 9);
    FUN_429920(0x37, 9);
    g_836d0c = 0;
    FUN_4b72f0(1);
}
KEEP_FUNCTION(FUN_49ab90)

int FUN_4b0960();
int FUN_43fa90();
void FUN_43f8c0(int);
int FUN_42df90();
int FUN_4299a0();
void FUN_440110(int, int);
void FUN_4b7630();
int FUN_43f980();
void FUN_43f990(int);

void FUN_49ac00()
{
    switch (g_836d0c)
    {
    case 1:
        if (!FUN_4b0960())
            break;
        g_836d0c++;
    case 2:
        if (FUN_43fa90())
            FUN_43f8c0(0x1b);
        break;
    case 0:
        if (FUN_42df90() && FUN_4299a0())
        {
            FUN_440110(0x18b, 0x1e);
            FUN_440110(0x17f, 0x17);
            FUN_4b7630();
            g_836d0c++;
        }
        break;
    }
    if (FUN_43f980())
        FUN_43f990(0x1d);
}
KEEP_FUNCTION(FUN_49ac00)

void FUN_4401d0(int);
void FUN_427630();
void FUN_42dfb0(int);
void FUN_4299c0(int);

void FUN_49ac80()
{
    FUN_4401d0(0x18b);
    FUN_427630();
    FUN_4401d0(0x17f);
    FUN_42dfb0(0x3d);
    FUN_42dfb0(0x12);
    FUN_42dfb0(0x14);
    FUN_42dfb0(0x15);
    FUN_42dfb0(0x36);
    FUN_42dfb0(0x37);
    FUN_4299c0(0x3d);
    FUN_4299c0(0x36);
    FUN_4299c0(0x37);
}
KEEP_FUNCTION(FUN_49ac80)

struct Fx_4de160
{
    void FUN_465250();
    void FUN_4659f0();
    void FUN_465860(void *, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};
extern char g_440078[];
struct Bits_7c27d4
{
    unsigned char b0 : 1;
    unsigned char b1 : 1;
    unsigned char rest : 6;
};
extern Bits_7c27d4 g_7c27d4_bits;
extern int g_7c23f8;

struct Scr_4de160
{
    char pad0[0x38];
    int f38;
    char pad3c[0xc];
    int f48;
    char pad4c[0x18c - 0x4c];
    Fx_4de160 fx;
    char pad18d[0x40c - 0x18d];
    Fx_4de160 fx2;

    void FUN_4ddae0(int);
    void FUN_4de160(int);
};

// NONMATCHING: the EXE sets the flag bit through cl with the f48 load scheduled in between
void Scr_4de160::FUN_4de160(int key)
{
    fx2.FUN_4659f0();
    switch (key)
    {
    case 0:
        fx.FUN_465250();
        fx.FUN_465860(g_440078, f48, f48, 4, 0, -182.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
        fx.FUN_465970();
        fx2.FUN_465250();
        g_7c23f8 = f48;
        g_7c27d4_bits.b1 = 1;
        f38 = 1;
        return;
    case 1:
        fx2.FUN_465250();
        f38 = 1;
        return;
    case 2:
        if (f48 > 2)
        {
            f48 -= 3;
            FUN_4ddae0(f48);
        }
        return;
    case 4:
        if (f48 < 9)
        {
            f48 += 3;
            FUN_4ddae0(f48);
        }
        return;
    case 3:
        if (f48 != 0 && f48 != 3 && f48 != 6 && f48 != 9)
        {
            f48--;
            FUN_4ddae0(f48);
        }
        return;
    case 5:
        if (f48 != 2 && f48 != 5 && f48 != 8 && f48 != 0xb)
        {
            f48++;
            FUN_4ddae0(f48);
        }
        return;
    }
}
KEEP_METHOD(void, Scr_4de160, FUN_4de160, (int))
