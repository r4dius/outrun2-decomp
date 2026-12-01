// Game functions from 0x482f20 upwards (thirty-second batch).
#include "matching.h"

void FUN_4401d0(int);
void FUN_429a10();
void FUN_42dfd0();
void FUN_401030(int);
void FUN_440330(int, int);
void FUN_44fd00();
void FUN_42ebf0();
void FUN_4489f0();
void FUN_44fcc0(int);
void FUN_4489c0();
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_43de50(int);
void FUN_4f11b0(int);
void FUN_4f0600(int);
void FUN_46fc30(int);
void FUN_4f2210();
extern int g_83daf4;
extern unsigned char g_83daf8;
extern unsigned char g_83db00;
extern unsigned char g_83daeb;
extern char g_83dae9;
extern char g_83db01;
extern char g_83daec;
extern char g_5c2438[];
extern char g_5c2450[];
extern char g_5c2480[];

void FUN_49ed10()
{
    FUN_4401d0(3);
    switch (g_83daf4)
    {
    case 1:
        FUN_429a10();
        FUN_42dfd0();
        break;
    case 3:
    case 4:
        FUN_401030(0);
        if (++g_83daf8 >= 10)
            g_83daf8 = 0;
        if (++g_83db00 >= 6)
            g_83db00 = 0;
        g_83dae9 = g_5c2438[g_83daf8];
        g_83db01 = g_5c2450[g_83db00];
    case 2:
        FUN_440330(8, 0x18);
        FUN_440330(0x16a, 0x15);
        FUN_4401d0(0x167);
        FUN_4401d0(0x181);
        FUN_4401d0(0x186);
        FUN_4401d0(0x187);
        FUN_4401d0(0x18d);
        FUN_4401d0(0x183);
        FUN_44fd00();
        FUN_42ebf0();
        FUN_4489f0();
        FUN_44fcc0(0);
        FUN_4489c0();
        FUN_44c3d0();
        FUN_44a1a0();
        FUN_43de50(0);
        FUN_43de50(1);
        FUN_43de50(2);
        FUN_43de50(3);
        FUN_4f11b0(0);
        FUN_4f11b0(1);
        FUN_4f11b0(2);
        FUN_4f0600(0);
        FUN_4f0600(1);
        FUN_4f0600(2);
        FUN_46fc30(0);
        FUN_46fc30(1);
        FUN_4f2210();
        FUN_429a10();
        FUN_42dfd0();
        if (++g_83daeb >= 5)
            g_83daeb = 0;
        g_83daec = g_5c2480[g_83daeb];
        break;
    }
    if (++g_83daf4 >= 5)
        g_83daf4 = 1;
}
KEEP_FUNCTION(FUN_49ed10)

struct Game_m5c
{
    char pad0[0x218];
    int f218;
};
Game_m5c *FUN_4035f0_m5c();
int FUN_465eb0(int);
int FUN_4493c0();
extern float g_692be4;
extern float g_692be8;

struct Bar_4d60c0
{
    char pad0[0x18];

    int FUN_564c90();
    void FUN_446090(int, int, int);
};

struct Txt_4d60c0
{
    char pad0[0x8c];

    void FUN_4edcf0(int);
    void FUN_4edcc0(int, int);
    void FUN_4edb90();
};

struct Scr_4d60c0
{
    char pad0[0x4ac];
    Txt_4d60c0 txts[4];
    Bar_4d60c0 bars[4];

    void FUN_4d60c0();
};

// NONMATCHING: register allocation of the row and index counters
void Scr_4d60c0::FUN_4d60c0()
{
    int row = 0;
    int i;
    for (i = 0; i < 4; i++)
    {
        if (FUN_4035f0_m5c()->f218 == 3 && (i == 0 || i == 2))
            continue;
        Bar_4d60c0 *bar;
        Txt_4d60c0 *txt;
        switch (i)
        {
        case 0:
            bar = &bars[0];
            txt = &txts[0];
            goto common;
        case 1:
            bar = &bars[1];
            txt = &txts[1];
            goto common;
        case 2:
            bar = &bars[2];
            txt = &txts[2];
        common:
        {
            txt->FUN_4edcf0(FUN_465eb0(bar->FUN_564c90()));
            float off = row * 16.0f;
            bar->FUN_446090((int)g_692be4, (int)((int)g_692be8 + off), 0x97);
            txt->FUN_4edcc0((int)g_692be4, (int)((int)g_692be8 + off));
            break;
        }
        case 3:
        {
            int dx = 0;
            if (FUN_4493c0() == 3)
                dx = 100;
            float off = row * 16.0f;
            txts[3].FUN_4edcc0((int)g_692be4 + dx, (int)((int)g_692be8 + off));
            txts[3].FUN_4edcf0(FUN_465eb0(bars[3].FUN_564c90()));
            bars[3].FUN_446090((int)g_692be4 + dx, (int)((int)g_692be8 + off), 0x97 - dx);
            break;
        }
        }
        txts[i].FUN_4edb90();
        row++;
    }
}
KEEP_METHOD(void, Scr_4d60c0, FUN_4d60c0, ())
