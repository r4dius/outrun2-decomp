// Race loading sequence and in-race service update (FUN_4b7d20).
#include "matching.h"

struct Entry_m3rf
{
    int a;
    int b;
    int c;
    int d;
};

struct Info_m3rf
{
    char pad0[0x28];
    char car;
};

struct Car_m3rf
{
    char pad0[0x5c];
    int track;
    char pad60[0x64 - 0x60];
    short seg;
};

struct Slot_m3rf
{
    Car_m3rf *car;
    char pad4[0x3c - 4];
};

extern int g_842864;
extern int g_84282c;
extern int g_842870;
extern int g_842840;
extern int g_842834;
extern char g_842850;
extern char g_84286c;
extern char g_5c6b58[];
extern int g_5c6b68[];
extern int g_78024c;
extern unsigned char g_79fb50[];
extern Entry_m3rf *g_842824;
extern char g_842884;
extern int g_84287c;
extern int g_842878;
extern int g_842854;
extern int g_84285c;
extern float g_842838;
extern float g_842848;
extern int g_842858;
extern Slot_m3rf g_799d18[];

int FUN_44c2c0();
int FUN_49eed0();
int FUN_428880(int);
void FUN_4285a0(int);
unsigned int FUN_455c20();
int FUN_428320(int, int, int);
void FUN_4b7360();
void FUN_4b72f0(int);
void FUN_43f900(int);
int FUN_453300();
unsigned int FUN_455b20();
unsigned char FUN_49eef0();
void FUN_401000(int, int, int);
float FUN_427aa0(int);
void FUN_42e020(int, float, int);
void FUN_42e020_s(int, int, int);
void FUN_44fcc0(int);
void FUN_43db00(int);
void FUN_49f510(int, int *, int *);
void FUN_49ef20(int);
void FUN_49ef30(int);
int FUN_455c10();
void FUN_49f800(int);
Info_m3rf *FUN_49f830(int);
int FUN_46bbe0(int);
void FUN_448ad0(int, int);
void FUN_499c00();
unsigned char FUN_49ef00();
int FUN_49ef10();
int FUN_488090(int);
int FUN_44dbb0(int);
void FUN_42deb0(int, int);
void FUN_429920(int, int);
void FUN_4f2020(int, int);
int FUN_448980();
int FUN_4f21b0();
int FUN_42df90();
int FUN_44c220(int);
int FUN_43dba0(int, int);
void FUN_44a080();
int FUN_44aa80(int, int, int);
void FUN_44c2e0_s();
int FUN_44c310(int, int);
void FUN_4f0380_s(int);
void FUN_4f0400(int);
int FUN_4f10d0(int, int);
int FUN_4f0430(int, int);
void FUN_440590(char);
void FUN_440480(int, int);
void FUN_4f0d10(int);
void FUN_440110(int, int);
void FUN_4518a0();
void FUN_4871a0(char);
void FUN_4b7630();
void FUN_4b7200();
void FUN_4bc9c0();
int FUN_43f910();
void FUN_4b3e30(int);
void FUN_4b1880(int, int, int, int, int, int, int);
void FUN_4bead0();
void FUN_4fa890();
int FUN_4536f0(int);
int FUN_4b1dc0();
void FUN_4b0970();
int FUN_4872e0();
short FUN_49b2d0();
void FUN_49b2b0(int);
unsigned short FUN_43d470(int);
int FUN_455940(int);
void FUN_4b7140();
void FUN_43fa90();

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_4b7d20()
{
    int online = FUN_44c2c0();
    int mode = FUN_49eed0();
    if (mode == 3 || mode == 4)
    {
        if (FUN_428880(g_842864) == 3 && g_842864 >= 0 && g_84282c < g_842870)
        {
            g_84282c++;
            FUN_4285a0(g_842864);
            if (mode == 4)
            {
                if (FUN_455c20() > 1)
                {
                    g_842864 = FUN_428320(0x320007, mode, 1);
                    FUN_4b7360();
                }
                else
                    g_842864 = FUN_428320(0x320002, mode, 1);
                goto check;
            }
            if (mode == 3)
            {
                g_842864 = FUN_428320(0x320000, 4, 1);
                FUN_4b72f0(2);
            }
        }
        else if (mode == 4)
        {
        check:
            if (FUN_455c20() == 1)
            {
                if (g_84282c == g_842870 && FUN_428880(g_842864) == 3)
                    FUN_43f900(0);
                return;
            }
        }
    }
    int a, b;
    switch (g_842840)
    {
    case 0:
        if (FUN_453300() && !FUN_455b20() && !(mode == 4 && FUN_455c20() == 1))
        {
            FUN_401000(0, FUN_49eef0(), 0);
            FUN_42e020(0, FUN_427aa0(FUN_49eef0()), 0);
        }
        FUN_44fcc0(0);
        FUN_43db00(0);
        FUN_49f510(8, &a, &b);
        FUN_49ef20(a);
        FUN_49ef30(b);
        g_842840 = 0x12;
    case 18:
        if (mode == 4)
        {
            int s = FUN_455c10() - 1;
            FUN_49f800(s);
            char car = FUN_49f830(s)->car;
            FUN_448ad0(FUN_46bbe0(car), 8);
            FUN_499c00();
        }
        else
            FUN_448ad0(FUN_46bbe0(FUN_49ef00()), 0);
        FUN_448ad0(0xba, 8);
        FUN_448ad0(0x57, 8);
        FUN_448ad0(FUN_488090(0), 8);
        FUN_448ad0(FUN_488090(1), 8);
        FUN_448ad0(0xbb, 8);
        FUN_448ad0(FUN_44dbb0(0), 9);
        FUN_448ad0(FUN_44dbb0(2), 9);
        FUN_448ad0(FUN_44dbb0(6), 9);
        FUN_448ad0(FUN_44dbb0(0xa), 9);
        FUN_448ad0(FUN_44dbb0(1), 9);
        FUN_448ad0(FUN_44dbb0(3), 9);
        FUN_448ad0(FUN_44dbb0(7), 9);
        if (mode == 4)
        {
            FUN_448ad0(0xbc, 8);
            FUN_42deb0(0x2d, 8);
            FUN_429920(0x2d, 8);
            FUN_42deb0(0x2b, 8);
            FUN_429920(0x2b, 8);
        }
        FUN_4f2020(6, 0);
        FUN_4f2020(4, 0);
        FUN_4f2020(0x23, 1);
        FUN_4f2020(0x24, 1);
        FUN_4f2020(0x25, 1);
        FUN_4f2020(0x26, 1);
        FUN_4f2020(0x27, 1);
        FUN_4f2020(0x22, 1);
        FUN_4f2020(0x20, 0);
        if (!online)
        {
            if (g_78024c == 1 || g_78024c == 3)
                FUN_448ad0(0xc3, 9);
            else
                FUN_448ad0(0x12b, 9);
            FUN_4f2020(0x17, 1);
            FUN_4f2020(0x21, 1);
        }
        g_842840 = 0x13;
    case 19:
        if (!FUN_448980())
            return;
        if (!FUN_4f21b0())
            return;
        if (mode == 4 && !FUN_42df90())
            return;
        g_842840 = 1;
    case 1:
        if (FUN_43dba0(FUN_44c220(0), 0))
            return;
    case 2:
    case 3:
        g_842840 = 4;
    case 4:
        FUN_44a080();
        g_842840 = 5;
    case 5:
        if (FUN_44aa80(FUN_44c220(5), FUN_44c220(6), FUN_44c220(7)))
            return;
        g_842840 = 6;
    case 6:
        FUN_44c2e0_s();
        g_842840 = 7;
    case 7:
        if (FUN_44c310(FUN_44c220(4), 0))
            return;
        if (FUN_44c310(FUN_44c220(0xc), 1))
            return;
        g_842840 = 8;
    case 8:
        FUN_4f0380_s(0);
        FUN_4f0400(0);
        g_842840 = 9;
    case 9:
        if (FUN_4f10d0(FUN_44c220(8), 0))
            return;
        if (FUN_4f0430(FUN_44c220(0xa), 0))
            return;
    case 10:
    case 11:
        g_842840 = 0xc;
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        if (g_84282c != g_842870)
            return;
        if (FUN_428880(g_842864) != 3)
            return;
        g_842840 = 0x14;
    case 20:
        if (mode == 4)
            FUN_440590((char)(FUN_455c10() - 1));
        else
            FUN_440480(FUN_49ef00(), FUN_49ef10());
        FUN_4f0d10(0);
        FUN_4f0d10(1);
        FUN_440110(0x167, 0x32);
        FUN_440110(0x181, 0xd);
        FUN_440110(0x186, 0x43);
        FUN_440110(0x187, 0x14);
        FUN_440110(0x18d, 0x1b);
        FUN_440110(0x183, 0x34);
        FUN_440110(0x16a, 0x38);
        FUN_440110(0x16b, 0x3a);
        if (!online)
            FUN_440110(0x16c, 0x3b);
        FUN_4518a0();
        if ((!g_842850 || !g_84286c) && mode != 4)
        {
            char c = g_5c6b58[online];
            if (c > 0)
                FUN_4871a0(c);
        }
        if (mode == 4)
            g_842840 = 0x15;
        else
            g_842840 = 0x16;
        FUN_4285a0(g_842864);
        FUN_4b7630();
        return;
    case 21:
        for (int i = 0; i < 4; i++)
        {
            if ((g_79fb50[i] & 3) != 2)
                return;
        }
        g_842834 = 0;
        FUN_4b7200();
        FUN_4bc9c0();
        g_842840 = 0x16;
        return;
    default:
        break;
    }
    int t = FUN_43f910();
    Entry_m3rf *e;
    if (t == 0x960)
    {
        e = &g_842824[g_842884];
        g_84287c = 0;
        unsigned int n = FUN_455c20();
        int m = FUN_49eed0();
        if (m == 3)
        {
            FUN_4b3e30(0);
            FUN_4b1880(e->a, e->b, e->c, e->d, g_842878, g_84287c, 0);
        }
        else if (m == 4 && n > 1)
            g_842854 = FUN_428320(g_5c6b68[n], 9, 2);
        g_84285c = 0x960;
    }
    if (FUN_49eed0() == 4)
    {
        FUN_4b7200();
        FUN_4bead0();
        FUN_4fa890();
    }
    else if (t < 0x960)
    {
        int up = FUN_4536f0(0x40);
        int down = FUN_4536f0(0x80);
        if (FUN_4b1dc0() && FUN_43f910() == 0x384)
        {
            e = &g_842824[g_842884];
            if (e->b != 2 && e->b != 3)
                FUN_4b1880(e->a, e->b, e->c, e->d, 5, g_84287c, 1);
        }
        else if (down | up)
        {
            if (down && ++g_842878 > 4)
                g_842878 = 0;
            if (up && --g_842878 < 0)
                g_842878 = 4;
            e = &g_842824[g_842884];
            FUN_4b1880(e->a, e->b, e->c, e->d, g_842878, g_84287c, 1);
        }
    }
    FUN_4b0970();
    if (!FUN_4872e0() && FUN_49b2d0() > 0)
        FUN_49b2b0(1);
    if ((g_79fb50[0] & 3) == 2)
    {
        Car_m3rf *c = g_799d18[0].car;
        if (FUN_43f910() < 0x3c)
        {
            g_842838 += g_842848;
            if (g_842838 >= 0.99f)
                g_842838 = 0.99f;
            g_842858++;
        }
        else if (FUN_455940(c->seg >= FUN_43d470(c->track) - 0x1e))
            FUN_4b7140();
    }
    if (FUN_43f910() == 0x3c)
        FUN_42e020_s(0, 0, 0x3c);
    FUN_43fa90();
}
KEEP_FUNCTION(FUN_4b7d20)
