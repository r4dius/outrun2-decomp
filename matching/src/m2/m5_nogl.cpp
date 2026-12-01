// flags: /O2 /Ob1 /Gy /arch:SSE
#include "matching.h"
// Game functions from 0x482f20 upwards whose EXE callers assume the standard register convention.

struct Obj_48caa0
{
    char pad0[0x38];
    unsigned short f38;
    char pad3a[7];
    char f41;
    char f42;

    int FUN_48caa0();
};

int Obj_48caa0::FUN_48caa0()
{
    short v = f38;
    if (f42 || f41)
        v -= 0x20;
    return (short)v - 0x50;
}
KEEP_METHOD(int, Obj_48caa0, FUN_48caa0, ())


struct Game_m5i;
Game_m5i *FUN_4035f0_m5i();

struct Sprite_465860
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
};
struct Sound_465970
{
    void FUN_465970();
};
struct Obj_442f20
{
    void FUN_442f20(char, char);
};
struct Screen_4d4520
{
    int FUN_4d4520();
};
struct Sound2_465970
{
    void FUN_4659f0();
};
struct Voice_4652e0
{
    int FUN_4652e0();
};
struct Obj_465250b
{
    void FUN_465250();
};
void FUN_4c50d0();
void FUN_4c50f0(float);
void FUN_4c5100(float);
extern char g_440035[];
extern char g_44009a[];

struct Screen_4d4c50 { bool FUN_4d4c50(); };
struct Screen_4d3f80 { int FUN_4d3f80(); };
struct Menu_4d4090 { void FUN_4d4090(); };
struct Screen_4d4d00 { bool FUN_4d4d00(); };
struct Scr_4d4e70 { int FUN_4d4e70(); };
struct Menu_4d40c0 { void FUN_4d40c0(); void FUN_4d4180(); };
struct Screen_4d4fb0 { bool FUN_4d4fb0(); bool FUN_4d55e0(); };
struct Screen_4d5060 { int FUN_4d5060(); };
struct Menu_4d4110 { void FUN_4d4110(); void FUN_4d41d0(); };
struct Screen_4d5130 { bool FUN_4d5130(); };
struct Scr_4d5210 { int FUN_4d5210(); };
struct Obj_4d4140 { void FUN_4d4140(); };
struct Scr_4d5350 { bool FUN_4d5350(); };
struct Scr_4d54e0 { int FUN_4d54e0(); };
struct Screen_4d5690 { int FUN_4d5690(); };
struct Scr_4d4840 { int FUN_4d4840(); };
struct Menu_4d49c0 { void FUN_4d49c0(); };

struct Menu_4d5880
{
    char pad0[0x37c];
    int f37c;
    char pad380[0x898 - 0x380];
    char fx2;
    char pad899[0x1f40 - 0x899];
    char fx1;

    int FUN_4d5880();
};

// NONMATCHING: 3052 merges the identical FUN_4d4090 tails of cases 1, 4, 7, 10, 13 and 16, the EXE keeps one per case
int Menu_4d5880::FUN_4d5880()
{
    ((Obj_442f20 *)FUN_4035f0_m5i())->FUN_442f20(0, 1);
    ((Screen_4d4520 *)this)->FUN_4d4520();
    ((Sound2_465970 *)&fx1)->FUN_4659f0();
    FUN_4c50d0();
    FUN_4c50f0(0.0f);
    FUN_4c5100(1.0f);
    if (((Voice_4652e0 *)&fx1)->FUN_4652e0())
    {
        ((Obj_465250b *)&fx1)->FUN_465250();
        ((Sprite_465860 *)&fx1)->FUN_465860((int)g_440035, 0x14, 0x14, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        ((Sound_465970 *)&fx1)->FUN_465970();
    }
    if (((Voice_4652e0 *)&fx2)->FUN_4652e0() && f37c == 1)
    {
        ((Obj_465250b *)&fx2)->FUN_465250();
        ((Sprite_465860 *)&fx2)->FUN_465860((int)g_44009a, 0x1e, 0x1e, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        ((Sound_465970 *)&fx2)->FUN_465970();
    }
    switch (f37c)
    {
    case 0:
        ((Screen_4d4c50 *)this)->FUN_4d4c50();
        return 0;
    case 1:
        if (((Screen_4d3f80 *)this)->FUN_4d3f80() == 1)
            ((Menu_4d4090 *)this)->FUN_4d4090();
        return 0;
    case 2:
        ((Menu_4d4090 *)this)->FUN_4d4090();
        return 2;
    case 3:
        ((Screen_4d4d00 *)this)->FUN_4d4d00();
        return 0;
    case 4:
        if (((Scr_4d4e70 *)this)->FUN_4d4e70() == 1)
            ((Menu_4d4090 *)this)->FUN_4d4090();
        return 0;
    case 5:
        ((Menu_4d40c0 *)this)->FUN_4d40c0();
        return 0;
    case 6:
        ((Screen_4d4fb0 *)this)->FUN_4d4fb0();
        return 0;
    case 7:
        if (((Screen_4d5060 *)this)->FUN_4d5060() == 1)
            ((Menu_4d4090 *)this)->FUN_4d4090();
        return 0;
    case 8:
        ((Menu_4d4110 *)this)->FUN_4d4110();
        return 0;
    case 9:
        ((Screen_4d5130 *)this)->FUN_4d5130();
        return 0;
    case 10:
        if (((Scr_4d5210 *)this)->FUN_4d5210() == 1)
            ((Menu_4d4090 *)this)->FUN_4d4090();
        return 0;
    case 11:
        ((Obj_4d4140 *)this)->FUN_4d4140();
        return 0;
    case 12:
        ((Scr_4d5350 *)this)->FUN_4d5350();
        return 0;
    case 13:
        if (((Scr_4d54e0 *)this)->FUN_4d54e0() == 1)
            ((Menu_4d4090 *)this)->FUN_4d4090();
        return 0;
    case 14:
        ((Menu_4d40c0 *)this)->FUN_4d4180();
        return 0;
    case 15:
        ((Screen_4d4fb0 *)this)->FUN_4d55e0();
        return 0;
    case 16:
        if (((Screen_4d5690 *)this)->FUN_4d5690() == 1)
            ((Menu_4d4090 *)this)->FUN_4d4090();
        return 0;
    case 17:
        ((Menu_4d4110 *)this)->FUN_4d41d0();
        return 0;
    case 21:
    case 22:
        if (!((Scr_4d4840 *)this)->FUN_4d4840())
            f37c = 0x16;
        return 0;
    case 23:
        ((Menu_4d49c0 *)this)->FUN_4d49c0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Menu_4d5880, FUN_4d5880, ())
