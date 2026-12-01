// Game functions from 0x482f20 upwards (fourth batch).
#include "matching.h"
#include <stdio.h>

struct C_48e4d0_m5
{
    char pad4[0x48];

    C_48e4d0_m5();
    virtual ~C_48e4d0_m5();
};

struct Elem_m5_48e590 : C_48e4d0_m5
{
    char f4c;
    char f4d;
    char f4e;
    char pad4f[0x450 - 0x4f];
    int f450;
    int f454;
    int f458;
    int f45c;
    int f460;
    int f464;
    int f468;
    int f46c;
    char f470;
    char pad471[3];
    unsigned int f474;
    float f478;
    float f47c;
    int f480;
    int f484;
    int f488;

    __declspec(dllexport) Elem_m5_48e590();
    virtual ~Elem_m5_48e590();
};

Elem_m5_48e590::Elem_m5_48e590()
{
    f4e = 0;
    f458 = 0;
    f46c = 0;
    f464 = 0;
    f460 = 0;
    f468 = 0;
    f4d = 0;
    f488 = 0;
    f450 = 9;
    f470 = 1;
    f45c = 0x400;
    f474 = 0xffdddddd;
    f454 = 0xd;
    f478 = 1.0f;
    f47c = 1.0f;
    f480 = 1;
    f4c = 1;
    f484 = 0xe;
}

struct Font_688de0
{
    int glyphs[10];
};
extern Font_688de0 g_688de0[];
extern int g_5c6f28[];
void FUN_42d280(int, int, int, int, float, int);
void FUN_42cc30(int *, int *);
void FUN_42cc00(int, int);

// NONMATCHING: the EXE keeps the advance in ebp and spills the font pointer into the first argument slot
void FUN_4bab40(int font, int x, int y, const char *s, int scale, int color)
{
    int adv = g_5c6f28[font];
    Font_688de0 *f = &g_688de0[font];
    for (; *s; s++)
    {
        if (*s >= '0' && *s <= '9')
        {
            int d = *s - '0';
            if (d >= 0 && d < 10)
                FUN_42d280(f->glyphs[d], x, y, 0, (float)scale, color);
        }
        else
        {
            int a;
            int b;
            FUN_42cc30(&a, &b);
            FUN_42cc00(b, y + adv);
        }
        x += adv;
    }
}
KEEP_FUNCTION(FUN_4bab40)

void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cca0(unsigned int);
extern int g_692b30;
extern float g_692bf0;
extern float g_692bec;

struct Label_4463a0
{
    void FUN_4463a0(int, int, int);
};

struct Panel_4d62a0
{
    char pad0[0x73c];
    Label_4463a0 label;

    void FUN_4d62a0();
};

void Panel_4d62a0::FUN_4d62a0()
{
    int i;
    for (i = 0; i < 2; i++)
    {
        FUN_42ca60(9);
        FUN_42ccb0(g_692b30);
        FUN_42cca0(0xff3f474a);
        float off = i * 16.0f;
        FUN_42cc00((int)g_692bec, (int)((int)g_692bf0 + off));
        switch (i)
        {
        case 1:
            label.FUN_4463a0((int)g_692bec, (int)((int)g_692bf0 + off), 0x97);
            break;
        }
    }
}
KEEP_METHOD(void, Panel_4d62a0, FUN_4d62a0, ())

struct Rules_4cfb90
{
    char pad0[0x208];
    unsigned int low : 5;
    unsigned int mode : 3;
};

struct Game_m5b
{
    Rules_4cfb90 *FUN_535ef0();
};
Game_m5b *FUN_4035f0_m5b();
extern char g_85b318;
extern char g_85b324;

struct Race_4cfb90
{
    char pad0[0xec];
    int fec;
    char padf0[0x3d3 - 0xf0];
    char f3d3;

    char FUN_4cfb90();
};

#pragma warning(disable : 4715)
// NONMATCHING: the EXE hoists the [esi+0xec] load and uses bl as the zero register
char Race_4cfb90::FUN_4cfb90()
{
    int mode = FUN_4035f0_m5b()->FUN_535ef0()->mode;
    g_85b318 = 0;
    g_85b324 = 0;
    if (!(mode != 1))
    {
        if (fec >= 5)
        {
            g_85b318 = 1;
            return 0;
        }
    }
    else
    {
        if (mode == 4 || mode == 5)
        {
            if (fec < 5)
            {
                if (f3d3)
                    g_85b324 = 1;
                else
                    g_85b324 = 0;
            }
            else
            {
                if (mode == 4 && fec == 5)
                {
                    g_85b318 = 1;
                    g_85b324 = 1;
                    if (!f3d3)
                        g_85b324 = 0;
                }
                return 0;
            }
        }
    }
}
KEEP_METHOD(char, Race_4cfb90, FUN_4cfb90, ())

extern int g_780258;
int FUN_4505b0();
int FUN_4505c0();
int FUN_450690();
int FUN_450590();
int FUN_4505d0();
void FUN_449ac0(unsigned short *, unsigned short *, unsigned short *, unsigned short *, unsigned int);
void FUN_449b30(unsigned short *, unsigned short *, unsigned short *, unsigned short *, unsigned int, float);
extern char g_5c7000[];
void FUN_4ba9d0(int, int, int, char *, int, float);

void FUN_4bd900()
{
    unsigned short d;
    unsigned short c;
    unsigned short b;
    unsigned short a;
    char buf[0x20];
    int ok = g_780258 ? FUN_4505b0() : FUN_4505c0();
    if (!ok)
        ok = FUN_450690();
    if (ok)
        FUN_449ac0(&d, &c, &b, &a, FUN_450590());
    else
        FUN_449b30(&d, &c, &b, &a, FUN_4505d0(), 0.0f);
    sprintf(buf, g_5c7000, c, b, a);
    FUN_4ba9d0(10, 0x46, 0x49, buf, 9, 1.0f);
}
KEEP_FUNCTION(FUN_4bd900)
