// Game functions from 0x4b99e0 upwards (thirty-first batch).
#include "matching.h"

struct Base_m3ae_51d050
{
    virtual void v0();
    char pad4[0x30];

    Base_m3ae_51d050 &operator=(const Base_m3ae_51d050 &);
};

struct Rect_m3ae
{
    int a;
    int b;
    int c;
    int d;
};

struct Text_51efc0 : Base_m3ae_51d050
{
    int f34;
    int f38;
    int f3c;
    int f40;
    int f44;
    int f48;
    char b4c;
    char b4d;
    char text[0x400];
    int f450;
    int f454;
    int f458;
    int f45c;
    Rect_m3ae r460;
    char b470;
    int f474;
    int f478;
    int f47c;
    int f480;
    int f484;
    int f488;
};
Text_51efc0 &(Text_51efc0::*keep_Text_51efc0_assign)(const Text_51efc0 &) = &Text_51efc0::operator=;

struct Cfg_m3ae_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3ae_4035f0
{
    Cfg_m3ae_535ef0 *FUN_535ef0();
};
Game_m3ae_4035f0 *FUN_4035f0();

struct List_m3ae_659930
{
    int FUN_48f990(int, int, int, int, int, int);
};
extern List_m3ae_659930 g_659930;

struct Sound_m3ae_65f0c0
{
    void FUN_4940d0();
    int FUN_493c10(int, int);
    void FUN_493de0(int, int, int, int);
    void FUN_493e50();
};
extern Sound_m3ae_65f0c0 g_65f0c0;
extern int g_7d68d8;

struct Menu_4ce230
{
    char pad0[0xec];
    int fec;
    char padf0[0x27140 - 0xf0];
    char b27140;

    void FUN_4ce230();
};

// NONMATCHING: esi/edi swapped between loop counter and mode
void Menu_4ce230::FUN_4ce230()
{
    int i;
    g_65f0c0.FUN_4940d0();
    i = 0;
    if (fec == 0)
    {
        for (; i < 6; i++)
        {
            int mode = FUN_4035f0()->FUN_535ef0()->mode;
            int h = g_659930.FUN_48f990(mode, 0, i, FUN_4035f0()->FUN_535ef0()->laps, -1, 0);
            h = g_65f0c0.FUN_493c10(1, h);
            g_65f0c0.FUN_493de0(h, 0, -1, -1);
        }
    }
    else
    {
        for (; i < 15; i++)
        {
            int mode = FUN_4035f0()->FUN_535ef0()->mode;
            int h = g_659930.FUN_48f990(mode, 0, 0, FUN_4035f0()->FUN_535ef0()->laps, i, 0);
            h = g_65f0c0.FUN_493c10(1, h);
            g_65f0c0.FUN_493de0(h, 0, -1, -1);
        }
    }
    b27140 = 1;
    g_7d68d8 = 0x1c;
    g_65f0c0.FUN_493e50();
}
KEEP_METHOD(void, Menu_4ce230, FUN_4ce230, ())
