// Game functions of the m3 share (batch fe).
#include "matching.h"

struct Group_m3fe
{
    int id;
    char pad4[8];
    int fc;
    int f10;
    char pad14[0x58];
    int f6c;
    char pad70[4];
};

struct Obj_m3fe
{
    char pad0[0x5c];
    int f5c;
    char pad60[0x124];
    int f184;
};

float FUN_4a6cf0(Obj_m3fe *);
int FUN_450240();
void FUN_46c370();
unsigned int FUN_450130();
void FUN_4ef4f0(unsigned int);
void FUN_44fe30(int);

struct Race_m3fe
{
    char pad0[0x68];
    int fixed;
    char pad6c[0x94];
    int sel[15];
    int f13c;
    int f140;
    char pad144[4];
    int f148;
    char pad14c[4];
    int f150;
    int f154;
    int f158;
    int f15c;
    int f160;
    char pad164[8];
    int f16c;
    int f170;
    char pad174[0x3a14 - 0x174];
    Group_m3fe groups[0x42];
    int f57fc;
    int f5800;
    int f5804;
    char pad5808[4];
    int f580c;
    int f5810;
    int f5814;
    char pad5818[0x75f8 - 0x5818];
    int f75f8;
    char pad75fc[4];
    int f7600;
    int f7604;
    char pad7608[8];
    int f7610;
    char pad7614[0x18];
    int f762c;
    char pad7630[0x30];
    Obj_m3fe *obj;
    char pad7664[0x14];
    int f7678;
    float f767c;
    float f7680;
    char pad7684[0xc];
    float f7690;
    float f7694;

    void FUN_4fafa0();
    void FUN_5000e0(int);
    void FUN_4ff210();
    void FUN_4ff680();
    void FUN_4ff6b0();
    void FUN_4ffaa0();
    int FUN_500070(int);
    void FUN_4ff030(int, int);
    void FUN_4fd490();
    void FUN_500150();
    void FUN_4fe3c0();
    void FUN_4fdf20();
    void FUN_4fc490();
};

// NONMATCHING: the EXE keeps the constant 1 in ebp (pushed after FUN_4fafa0); we use immediates
void Race_m3fe::FUN_4fc490()
{
    if (!obj)
        return;
    f7694 = f7690;
    f7690 = FUN_4a6cf0(obj);
    FUN_4fafa0();
    if (!obj->f184 && obj->f5c)
    {
        if (!f75f8)
        {
            f7610 = f16c;
            if (f148)
            {
                if (!fixed)
                    FUN_5000e0(1);
                f5810 = 0;
                f7600 = 1;
            }
            else
            {
                FUN_4ff210();
                f7600 = 0;
            }
            f75f8 = 1;
        }
        FUN_450240();
        if (!f148)
            FUN_4ff680();
        if (f15c == f140)
            f15c = -1;
    }
    if (f148 && !f7604 && FUN_450240() == 1)
    {
        if (fixed)
            FUN_5000e0(1);
        FUN_46c370();
    }
    if (f5814)
    {
        if (obj->f5c)
            FUN_4ff6b0();
        else if (obj->f184)
            FUN_4ffaa0();
    }
    if (!FUN_450130())
        return;
    int v = FUN_500070(sel[f16c]);
    FUN_4ef4f0(v);
    f580c += v;
    f16c++;
    if (f150 == 1)
    {
        f57fc = 0;
        f5800 = 0;
        f5804 = 0;
        int i;
        for (i = 0; i < 0x42; i++)
            FUN_4ff030(i, 0);
        FUN_4fd490();
        f170 = -1;
        f16c = 0;
        for (i = 0; i < 15; i++)
            sel[i] = 0;
        f170++;
        sel[f170] = f140;
        groups[sel[f170]].id = f13c;
        if (f154)
        {
            f158 = 0;
            FUN_500150();
            f762c = 0;
            FUN_4fe3c0();
            f762c = 0xa0;
            f160 = 0;
        }
        FUN_44fe30(6000);
    }
    else
        FUN_4fdf20();
    f150 = 0;
    groups[sel[f170]].fc = 0;
    groups[sel[f170]].f10 = 0;
    groups[sel[f170]].f6c = 0;
    if (f154 && f15c == f140)
        f160 += 5000;
    f7678 = 0;
    f767c = 0.0f;
    f7680 = 0.0f;
}
KEEP_METHOD(void, Race_m3fe, FUN_4fc490, ())
