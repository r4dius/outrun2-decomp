// Game functions from 0x482f20 upwards (fourteenth batch).
#include "matching.h"

struct Rules_4cfc40
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
    unsigned int b8 : 4;
    unsigned int course : 6;
};

struct Game_m5e
{
    Rules_4cfc40 *FUN_535ef0();
};
Game_m5e *FUN_4035f0_m5e();

struct List_51bc30
{
    void FUN_51bc30();
    void FUN_51b7b0(const void *, int, int);
    void FUN_51bdb0(int);
};

extern char g_84b0f8;
extern char g_5ca3c8[];
extern char g_5ca468[];
extern char g_5ca508[];
extern char g_5ca5a8[];

struct Mode_4cfc40
{
    char pad0[0x38];
    List_51bc30 list;
    char pad39[0xec - 0x39];
    int fec;
    char padf0[0x3d3 - 0xf0];
    char f3d3;

    void FUN_4cfc40(int);
};

// NONMATCHING: register allocation: the EXE keeps the argument in ebx and the course index in ebp
void Mode_4cfc40::FUN_4cfc40(int a)
{
    if (a == 1)
    {
        char v = !f3d3;
        f3d3 = v;
        g_84b0f8 = v;
    }
    else
        f3d3 = g_84b0f8;
    int e = fec;
    list.FUN_51bc30();
    const void *tbl;
    int x;
    int n;
    if (FUN_4035f0_m5e()->FUN_535ef0()->mode == 4)
    {
        n = 0x18;
        if (!(FUN_4035f0_m5e()->FUN_535ef0()->b0))
        {
            x = 0;
            tbl = f3d3 ? g_5ca468 : g_5ca3c8;
        }
        else
        {
            x = 0;
            tbl = f3d3 ? g_5ca5a8 : g_5ca508;
        }
    }
    list.FUN_51b7b0(tbl, x, n);
    if (a == 1)
    {
        list.FUN_51bdb0(e);
        return;
    }
    if (FUN_4035f0_m5e()->FUN_535ef0()->mode == 4)
    {
        if (f3d3)
            list.FUN_51bdb0(FUN_4035f0_m5e()->FUN_535ef0()->course - 6);
        else
            list.FUN_51bdb0(FUN_4035f0_m5e()->FUN_535ef0()->course);
    }
    else
        list.FUN_51bdb0(FUN_4035f0_m5e()->FUN_535ef0()->course);
}
KEEP_METHOD(void, Mode_4cfc40, FUN_4cfc40, (int))

extern char g_84b0f6;
extern char g_5cd490[];
extern char g_5cd5d0[];
extern char g_5cce78[];
extern char g_5ccc70[];
extern char g_5cd658[];
extern char g_5cd288[];
extern char g_5cd080[];
extern char g_5cd530[];

struct Mode_4d9750
{
    char pad0[0x38];
    List_51bc30 list;
    char pad39[0xec - 0x39];
    int fec;
    char padf0[0x334 - 0xf0];
    char f334;

    void FUN_4d9750(int);
};

// NONMATCHING: jump table: the EXE keeps an entry for mode 5 (empty case), 3052 drops it
void Mode_4d9750::FUN_4d9750(int flag)
{
    int e = fec;
    list.FUN_51bc30();
    if (!FUN_4035f0_m5e()->FUN_535ef0()->b0)
    {
        switch (FUN_4035f0_m5e()->FUN_535ef0()->mode)
        {
        case 1:
            list.FUN_51b7b0(g_5cd490, 0, 0xc);
            break;
        case 2:
        case 3:
            list.FUN_51b7b0(g_5cd5d0, 0, 0xa);
            break;
        case 4:
            if (!g_84b0f6)
            {
                if (f334)
                    list.FUN_51b7b0(g_5cce78, 0, 0x2a);
                else
                    list.FUN_51b7b0(g_5ccc70, 0, 0x2a);
            }
            else
                list.FUN_51b7b0(g_5cd490, 0, 0xc);
            break;
        case 5:
            break;
        }
    }
    else
    {
        switch (FUN_4035f0_m5e()->FUN_535ef0()->mode)
        {
        case 2:
        case 3:
            list.FUN_51b7b0(g_5cd658, 0, 0xa);
            break;
        case 4:
            if (!g_84b0f6)
            {
                if (f334)
                    list.FUN_51b7b0(g_5cd288, 0, 0x2a);
                else
                    list.FUN_51b7b0(g_5cd080, 0, 0x2a);
            }
            else
                list.FUN_51b7b0(g_5cd530, 0, 0xc);
            break;
        case 1:
            list.FUN_51b7b0(g_5cd530, 0, 0xc);
            break;
        case 5:
            break;
        }
    }
    if (!flag)
        list.FUN_51bdb0(0);
    else
        list.FUN_51bdb0(e);
}
KEEP_METHOD(void, Mode_4d9750, FUN_4d9750, (int))

struct Snd_65f0c0
{
    bool FUN_494040();
    void FUN_493fc0(int);
};
extern Snd_65f0c0 g_65f0c0;

struct Game_m5f
{
    char pad0[0x518];
    int f518;

    bool FUN_443060();
};
Game_m5f *FUN_4035f0_m5f();

struct Scr_48d420
{
    void FUN_48d0c0(int, int, int, float, float, float, float, int, int);
    int FUN_48d420();
    void FUN_48ca30();
};
extern Scr_48d420 g_836d30;
extern int g_836d14;
extern char g_672df5;
extern char g_7d68bc;
extern char g_7d68d2;
int FUN_465eb0(int);
char FUN_43f860();
void FUN_43f8c0(int);

void FUN_49d850()
{
    switch (g_836d14)
    {
    case -1:
        if (g_65f0c0.FUN_494040() && !FUN_4035f0_m5f()->FUN_443060())
        {
            if (g_672df5)
            {
                g_836d30.FUN_48d0c0(FUN_465eb0(0x3c9), FUN_465eb0(0x3c8), 3, 100.0f, 150.0f, 440.0f, 180.0f, 0xc, 0);
                g_836d14 = 0;
            }
            else
                g_836d14 = 3;
        }
        return;
    case 0:
        if (FUN_4035f0_m5f()->f518 <= 0)
        {
            switch (g_836d30.FUN_48d420())
            {
            case 2:
                g_836d14 = 3;
                g_836d30.FUN_48ca30();
                return;
            case 1:
                g_836d14++;
                g_836d30.FUN_48ca30();
                return;
            }
        }
        return;
    case 1:
        if (g_7d68bc && !g_7d68d2)
            g_65f0c0.FUN_493fc0(0);
        g_836d14++;
        return;
    case 2:
        if (g_65f0c0.FUN_494040() && !FUN_4035f0_m5f()->FUN_443060())
        {
            if (!FUN_43f860())
                FUN_43f8c0(0x18);
            else
                FUN_43f8c0(0x22);
        }
        return;
    case 3:
        if (!FUN_43f860())
            FUN_43f8c0(0x18);
        else
            FUN_43f8c0(0x22);
        return;
    }
}
KEEP_FUNCTION(FUN_49d850)
