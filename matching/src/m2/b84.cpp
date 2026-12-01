#include "matching.h"

struct Car_44ff20
{
    char pad0[0x10];
    unsigned char b10;
    char pad11[0x5c - 0x11];
    int f5c;
    char pad60[0x68 - 0x60];
    int key;
    char pad6c[0x25c - 0x6c];
    unsigned short w25c;
    char pad25e[0x2b0 - 0x25e];
    float f2b0;
};

extern unsigned int g_7d38e8;
extern unsigned int g_7d39f0;
extern int g_7d3950;
extern int g_7d3930;
extern int g_7d3948;
extern float g_7d3888;
extern float g_7d39f8;
extern float g_7d3938;
extern float g_7d3834[];
extern float g_7d3838[];
extern int g_7d38f4[];
extern unsigned char g_7d39df[];
extern int g_7d38a8[];
extern int g_7d39a0[];
extern int g_7d33b0;
int FUN_44bdd0();
int FUN_44c940(int);
unsigned char FUN_45a2b0(int);
bool FUN_4957f0();
void FUN_495b60();
int FUN_495b10();
unsigned int FUN_495b70();
unsigned int FUN_495b30();
bool FUN_4b00d0();
int FUN_4b0190();
void FUN_4b0110(int, int);
bool FUN_48b310();
void FUN_48b3a0();
bool FUN_495490();
void FUN_495610();

// NONMATCHING: our build keeps 1 in edi and caches the flag globals across calls (0.80)
bool FUN_44ff20(Car_44ff20 *car)
{
    if (!(g_7d38e8 & 2))
        return false;
    if (g_7d38e8 & 4)
        return false;
    if (car->f5c == 1)
        return false;
    if (!(car->w25c & 0x10) && !(car->w25c & 0x100))
        return false;
    g_7d39f0 |= 8;
    g_7d3950++;
    car->key = FUN_44bdd0();
    car->f2b0 = 0.0f;
    g_7d38e8 = (g_7d38e8 & ~2) | 4;
    g_7d39f0 |= 2;
    g_7d39f8 = g_7d3888;
    g_7d3948 = g_7d3930;
    g_7d3930 = 0;
    g_7d3938 = 0.0f;
    g_7d3834[FUN_44c940(car->key)] = g_7d39f8;
    g_7d38f4[FUN_44c940(car->key)] = car->key;
    g_7d39df[FUN_44c940(car->key)] = FUN_45a2b0(car->b10);
    g_7d38a8[FUN_44c940(car->key)] = 1;
    if (FUN_4957f0())
    {
        FUN_495b60();
        if (FUN_495b10() == 2 && FUN_495b70() >= FUN_495b30())
        {
            g_7d39f0 |= 4;
            g_7d39f8 = g_7d3888;
            g_7d3838[FUN_44c940(car->key)] = g_7d39f8;
        }
    }
    else if (FUN_4b00d0())
        FUN_4b0110(car->key, FUN_4b0190());
    else if (FUN_48b310())
        FUN_48b3a0();
    else if (FUN_495490())
        FUN_495610();
    else if (!g_7d33b0)
    {
        g_7d39f8 = g_7d3888;
        g_7d3838[FUN_44c940(car->key)] = g_7d39f8;
    }
    if (!FUN_4957f0())
        g_7d39a0[FUN_44c940(car->key)] = 2;
    return true;
}

struct Obj_82f5f0
{
    void FUN_4f2280(int);
    void FUN_4f1d30(float);
    void FUN_4f2520();
    void FUN_4f1e60(int);
    char bytes[4];
    int f4;
    char pad8[0xa4 - 8];
};

struct Car_4884d0
{
    char pad0[0x11];
    signed char course;
};

extern Obj_82f5f0 g_82f5f0[];
extern Car_4884d0 *g_799d18_c4884d0;
extern int g_5c0b80[];
extern int g_82f588;
extern short g_82f58c;
extern short g_82f58e;
extern int g_82f59c;
extern char g_82f2f8;
extern char g_82f2f9;
extern char g_6546c0[];
void FUN_487810(const int *index);
int FUN_487ee0();
void FUN_487c30(const int *index, int);
int __cdecl FUN_487920(const void *, const void *);
void FUN_580cb0(void *, unsigned int, unsigned int, int(__cdecl *)(const void *, const void *));
bool FUN_487940();
void FUN_5148d0(const int *index);
void FUN_5148f0(const int *index);

// NONMATCHING: the EXE keeps a dead load of o->f4 into esi after the sort (0.99)
void FUN_4884d0(const int *index)
{
    Car_4884d0 *car = g_799d18_c4884d0;
    FUN_487810(index);
    FUN_487c30(index, FUN_487ee0());
    Obj_82f5f0 *o = &g_82f5f0[*index];
    o->FUN_4f2280(g_5c0b80[car->course]);
    o->FUN_4f1d30(0.0f);
    o->FUN_4f2520();
    o->FUN_4f1d30(85.0f);
    o->FUN_4f1e60(0);
    g_82f588 = 8;
    g_82f58c = 0;
    g_82f58e = 0;
    g_82f59c = 0;
    g_82f2f8 = 0;
    g_82f2f9 = 0;
    FUN_580cb0(g_6546c0, 0x22, 4, FUN_487920);
    if (FUN_487940())
        FUN_5148d0(index);
    else
        FUN_5148f0(index);
}

KEEP_FUNCTION(FUN_4884d0)
