// Game functions from 0x482f20 upwards (seventeenth batch).
#include "matching.h"
#include <string.h>

int FUN_465eb0(int);
void FUN_48ca40(void *, int, ...);
extern char g_84b21c;

struct Scr_4dfec0
{
    char pad0[0x38];
    int f38;
    char pad3c[0x780 - 0x3c];
    char f780[0x1b48 - 0x780];
    char f1b48[0x10];
    char f1b58[0x10];

    int FUN_4dfe40();
    int FUN_4dfe80();
    void FUN_4dfec0();
};

// NONMATCHING: tail merging of the string-id calls differs
void Scr_4dfec0::FUN_4dfec0()
{
    if (strlen(f1b48) && f38 == 0)
    {
        switch (FUN_4dfe40())
        {
        case 2:
            FUN_48ca40(f780, FUN_465eb0(0x3ab));
            return;
        case 1:
            FUN_48ca40(f780, FUN_465eb0(0x3aa), 6);
            return;
        case 0:
            FUN_48ca40(f780, FUN_465eb0(0x3a9));
            return;
        }
    }
    if (strlen(f1b58) && f38 == 1)
    {
        switch (FUN_4dfe80())
        {
        case 2:
            FUN_48ca40(f780, FUN_465eb0(0x3ae));
            return;
        case 1:
            FUN_48ca40(f780, FUN_465eb0(0x3ad), 4);
            return;
        case 0:
            FUN_48ca40(f780, FUN_465eb0(0x3ac));
            return;
        }
    }
    switch (f38)
    {
    case 2:
    {
        int id;
        if (!FUN_4dfe80() && !FUN_4dfe40())
            id = g_84b21c ? 0x3d8 : 0x3b1;
        else
            id = g_84b21c ? 0x3d8 : 0x3b2;
        FUN_48ca40(f780, FUN_465eb0(id));
    }
        return;
    case 1:
        FUN_48ca40(f780, FUN_465eb0(0x3b0), 4);
        return;
    case 0:
        FUN_48ca40(f780, FUN_465eb0(0x3af), 6);
        return;
    }
}
KEEP_METHOD(void, Scr_4dfec0, FUN_4dfec0, ())

extern int g_83db24;
void *keep_m5_g_83db24 = &g_83db24;
extern int g_83daf4;
extern int g_83db10;
int FUN_453310();
int FUN_4bfb20();
int FUN_4552f0();
int FUN_458c10();
int FUN_43f910();
int FUN_42df90();
int FUN_4299a0();
void FUN_43f8c0(int);
void FUN_4249f0(int);
void FUN_4b72f0(int);
void FUN_43f900(int);
void FUN_440110(int, int);

// NONMATCHING: block placement of the first error branch (the EXE keeps it inline)
void FUN_49eb80()
{
    switch (g_83db24)
    {
    case 2:
        if (FUN_453310() || FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            g_83db24 = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_4552f0())
        {
            FUN_43f8c0(6);
            g_83db24 = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_458c10())
        {
            FUN_43f8c0(2);
            g_83db24 = 0;
            return;
        }
        if (FUN_43f910() > 0)
            return;
        switch (g_83daf4)
        {
        case 1:
            FUN_43f8c0(4);
            g_83db24 = 0;
            return;
        case 2:
        case 3:
            FUN_43f8c0(3);
            g_83db24 = 0;
            return;
        case 4:
            FUN_43f8c0(2);
            g_83db24 = 0;
            return;
        }
        g_83db24 = 0;
        return;
    case 0:
        if (FUN_453310() || FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            FUN_4b72f0(1);
            return;
        }
        if (FUN_42df90() && FUN_4299a0())
        {
            switch (g_83daf4)
            {
            case 1:
                FUN_43f900(0);
                g_83db24 = 2;
                return;
            case 2:
                FUN_43f900(0xa8c);
                FUN_440110(3, 0x12);
                g_83db10 = 0;
                g_83db24 = 2;
                return;
            case 3:
            case 4:
                FUN_43f900(0xa8c);
                FUN_440110(3, 0x13);
                g_83db10 = 0;
                g_83db24 = 2;
                return;
            }
            g_83db24 = 2;
        }
        return;
    }
}
KEEP_FUNCTION(FUN_49eb80)

struct Rules_4d90a0
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int rest : 30;
};

struct Game_m5h
{
    Rules_4d90a0 *FUN_535ef0();
};
Game_m5h *FUN_4035f0_m5h();
extern char g_84b20c;
extern char g_84b0f6;
extern char g_7d68bc;
extern int g_63aa6c;

struct List_51be30
{
    void FUN_51be30();
    void FUN_51bc30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct Scr_4d90a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int f4;
    char pad8[0x34 - 8];
    List_51be30 list;
    char pad35[0xe8 - 0x35];
    int fe8;
    char padec[0x14d - 0xec];
    char f14d;
    char pad14e[2];
    int f150;

    void FUN_4d8ff0();
    int FUN_4d90a0();
};

int Scr_4d90a0::FUN_4d90a0()
{
    if (f14d)
        return f150;
    list.FUN_51be30();
    switch (v5(1))
    {
    case 0:
        f150 = 1;
        FUN_4035f0_m5h()->FUN_535ef0()->b0 = 0;
        switch (fe8)
        {
        default:
            f4 = 0x33;
            g_84b20c = 0;
            FUN_4d8ff0();
            return 0;
        case 2:
            if (g_7d68bc)
            {
                g_84b20c = 2;
                g_84b0f6 = 2;
                f4 = 0x34;
                FUN_4d8ff0();
                return 0;
            }
            g_63aa6c = 2;
            f4 = 0x16;
            return 4;
        case 1:
            g_84b0f6 = 1;
            g_84b20c = 1;
            f4 = 0x33;
            FUN_4d8ff0();
            return 0;
        case 0:
            g_84b0f6 = 0;
            g_84b20c = 0;
            f4 = 0x33;
            FUN_4d8ff0();
            return 0;
        }
    case 1:
        f150 = 2;
        g_84b20c = 0;
        g_84b0f6 = 0;
        list.FUN_51bc30();
        f14d = 1;
        return 0;
    case 3:
        if (fe8)
            list.FUN_51bba0();
        return 0;
    case 5:
        if (fe8 != 2)
            list.FUN_51bb10();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d90a0, FUN_4d90a0, ())
