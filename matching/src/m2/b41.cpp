#include "matching.h"

struct Light_5a6ab8
{
    float amb[3];
    float dif[3];
    float spec[3];
    float spec2[3];
    float angle[2];
    float range;
    float fall;
};

extern Light_5a6ab8 *g_5a6ab8[];
extern float g_6281c4;
void FUN_407cf0(int, int, int, float, float, float);
void FUN_407dd0(int, int, int, float, float, float);
void FUN_408390(int, float, float, float);
void FUN_4083c0(int, float, float, float);
void FUN_407f40(int, int, int, float, float);
void FUN_408030(int, int, int, float);
void FUN_407d60(int, int, int, float);

// NONMATCHING: the EXE walks the light table with two pointers (base and base + 0x10)
void FUN_4523e0(int course, int lane)
{
    Light_5a6ab8 *base = g_5a6ab8[course * 10 + lane];
    for (int i = 0; i < 3; i++)
    {
        FUN_407cf0(i, 0, 0, base[i].amb[0], base[i].amb[1], base[i].amb[2]);
        FUN_407dd0(i, 0, 0, base[i].dif[0], base[i].dif[1], base[i].dif[2]);
        FUN_408390(i, base[i].spec[0], base[i].spec[1], base[i].spec[2]);
        FUN_4083c0(i, base[i].spec2[0], base[i].spec2[1], base[i].spec2[2]);
        FUN_407f40(i, 0, 0, base[i].angle[0] * g_6281c4, base[i].angle[1] * g_6281c4);
        FUN_408030(i, 0, 0, base[i].range);
        FUN_407d60(i, 0, 0, base[i].fall);
    }
}

struct Mode_5a4878
{
    int flag;
    char pad[0x48];
};

struct Mode_5a4830
{
    int id;
    char pad[0x48];
};

struct Music_5a4744
{
    int id;
    char pad[0x14];
};

struct Car_4524e0
{
    int pad0;
    unsigned int flags;
};

extern int g_7d3a74;
extern int g_638e98;
extern int g_638e9c;
extern int g_638ea0;
extern int g_7d3a84;
extern int g_780258;
extern Mode_5a4878 g_5a4878[];
extern Mode_5a4830 g_5a4830[];
extern Music_5a4744 g_5a4744[];
extern int g_638df0[];
extern Car_4524e0 *g_79f010_c4524e0;
extern Car_4524e0 *g_79f04c;
int FUN_448b90();
int FUN_448980();
int FUN_4f21b0();
int FUN_42df90();
int FUN_4299a0();
int FUN_427700(int);
void FUN_440110(int, int);
void FUN_4103f0(int, int);
int FUN_428320(int, int, int);
void FUN_4b5f60(int);
int FUN_4b5fd0();
void FUN_44fcc0(int);
void FUN_44fce0(int);
void FUN_4afba0();
int FUN_4b5fc0();
int FUN_428880(int);
int FUN_4bfb20();
void FUN_4401d0(int);
void FUN_440330(int, int);
void FUN_43f8c0(int);
void FUN_428730(int, int);

void FUN_4524e0()
{
    switch (g_7d3a74)
    {
    case 0:
        if (FUN_448b90())
            break;
        g_7d3a74 = 1;
    case 1:
        if (!FUN_448980() || !FUN_4f21b0() || !FUN_42df90() || !FUN_4299a0() || FUN_427700(0xa3))
            break;
        g_7d3a74 = 2;
    case 2:
        if (g_5a4878[g_638e98].flag)
            FUN_440110(8, 0x2d);
        FUN_440110(0x186, 0x44);
        FUN_440110(0x187, 0x45);
        FUN_440110(0x18d, 0x1b);
        FUN_440110(0x181, 0xd);
        FUN_440110(0x17f, 0x17);
        FUN_440110(0x183, 0x34);
        FUN_440110(6, 0x19);
        if (g_638e9c > 4 && g_638e9c != -1)
            FUN_4103f0(g_5a4744[g_638e9c].id, 5);
        g_638ea0 = FUN_428320(g_638df0[g_638e98], 7, 1);
        g_7d3a74 = 3;
        break;
    case 3:
        FUN_4b5f60(g_5a4830[g_638e98].id);
        g_7d3a74 = 4;
    case 4:
        if (FUN_4b5fd0() != 3)
            break;
        FUN_44fcc0(0);
        FUN_44fce0(0);
        FUN_4523e0(g_638e98, g_638e9c);
        FUN_4afba0();
        g_7d3a74 = 5;
    case 5:
        if (g_638e98 == 6 && FUN_4b5fc0() >= 0x460)
        {
            Car_4524e0 *a = g_79f010_c4524e0;
            Car_4524e0 *b = g_79f04c;
            a->flags |= 0x10000;
            b->flags |= 0x10000;
        }
        if (((FUN_4b5fd0() == 5 || FUN_4b5fd0() == 0) && FUN_428880(g_638ea0) == 3) || FUN_4bfb20())
            g_7d3a74 = 6;
        break;
    default:
        FUN_4401d0(8);
        FUN_4401d0(0x186);
        FUN_4401d0(0x187);
        FUN_4401d0(0x18d);
        FUN_4401d0(0x181);
        FUN_4401d0(0x17f);
        FUN_4401d0(0x183);
        FUN_4401d0(6);
        FUN_440330(0x16a, 0x15);
        if (g_780258 == 5)
            FUN_43f8c0(0x1d);
        else
            FUN_43f8c0(0x19);
        break;
    }
    FUN_428730(g_638ea0, g_7d3a84 == 0);
}

KEEP_FUNCTION(FUN_4524e0)
