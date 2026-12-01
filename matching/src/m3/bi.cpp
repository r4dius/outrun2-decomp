// Game functions from 0x4b99e0 upwards (sixty-first batch).
#include "matching.h"

struct Cfg_m3bi_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3bi_4035f0
{
    Cfg_m3bi_535ef0 *FUN_535ef0();
};
Game_m3bi_4035f0 *FUN_4035f0();
extern char g_84b0f6;
extern char g_7d68bc;
extern char g_5ca08c[];
void FUN_48ee80(char *, const char *);

struct Menu_4cce50
{
    char pad0[0x26459];
    signed char page;
    char pad2645a[0x27afc - 0x2645a];
    char title[0x40];

    void FUN_4cc5f0(int);
    void FUN_4cce50();
};

void Menu_4cce50::FUN_4cce50()
{
    if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6)
    {
        if (g_7d68bc)
        {
            switch (page)
            {
            default:
                FUN_48ee80(title, g_5ca08c);
                break;
            case 7:
                FUN_4cc5f0(7);
                break;
            case 8:
                FUN_4cc5f0(8);
                break;
            case 9:
                FUN_4cc5f0(9);
                break;
            case 10:
                FUN_4cc5f0(10);
                break;
            case 0:
                FUN_4cc5f0(0);
                break;
            }
        }
        else
        {
            switch (page)
            {
            case 7:
                FUN_4cc5f0(7);
                break;
            case 8:
                FUN_4cc5f0(8);
                break;
            case 9:
                FUN_4cc5f0(9);
                break;
            case 10:
                FUN_4cc5f0(10);
                break;
            }
        }
    }
    else if (g_7d68bc)
    {
        switch (page)
        {
        case 0:
            FUN_4cc5f0(0);
            break;
        case 4:
            FUN_4cc5f0(3);
            break;
        case 5:
            FUN_4cc5f0(4);
            break;
        case 6:
            FUN_4cc5f0(5);
            break;
        case 2:
            FUN_4cc5f0(1);
            break;
        case 1:
            FUN_4cc5f0(2);
            break;
        case 3:
            FUN_4cc5f0(6);
            break;
        default:
            FUN_48ee80(title, g_5ca08c);
            break;
        }
    }
    else
    {
        switch (page)
        {
        case 2:
            FUN_4cc5f0(1);
            break;
        case 1:
            FUN_4cc5f0(2);
            break;
        case 0:
            FUN_4cc5f0(6);
            break;
        default:
            FUN_48ee80(title, g_5ca08c);
            break;
        }
    }
}
KEEP_METHOD(void, Menu_4cce50, FUN_4cce50, ())

struct Menu_4da180
{
    char pad0[0x26459];
    signed char page;
    char pad2645a[0x27674 - 0x2645a];
    char title[0x40];

    void FUN_4d98b0(int);
    void FUN_4da180();
};

void Menu_4da180::FUN_4da180()
{
    if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6)
    {
        if (g_7d68bc)
        {
            switch (page)
            {
            default:
                FUN_48ee80(title, g_5ca08c);
                break;
            case 7:
                FUN_4d98b0(7);
                break;
            case 8:
                FUN_4d98b0(8);
                break;
            case 9:
                FUN_4d98b0(9);
                break;
            case 10:
                FUN_4d98b0(10);
                break;
            case 0:
                FUN_4d98b0(0);
                break;
            case 4:
                FUN_4d98b0(3);
                break;
            case 5:
                FUN_4d98b0(4);
                break;
            case 6:
                FUN_4d98b0(5);
                break;
            }
        }
        else
        {
            switch (page)
            {
            case 7:
                FUN_4d98b0(7);
                break;
            case 8:
                FUN_4d98b0(8);
                break;
            case 9:
                FUN_4d98b0(9);
                break;
            case 10:
                FUN_4d98b0(10);
                break;
            }
        }
    }
    else if (g_7d68bc)
    {
        switch (page)
        {
        case 0:
            FUN_4d98b0(0);
            break;
        case 4:
            FUN_4d98b0(3);
            break;
        case 5:
            FUN_4d98b0(4);
            break;
        case 6:
            FUN_4d98b0(5);
            break;
        case 2:
            FUN_4d98b0(1);
            break;
        case 1:
            FUN_4d98b0(2);
            break;
        case 3:
            FUN_4d98b0(6);
            break;
        default:
            FUN_48ee80(title, g_5ca08c);
            break;
        }
    }
    else
    {
        switch (page)
        {
        case 2:
            FUN_4d98b0(1);
            break;
        case 1:
            FUN_4d98b0(2);
            break;
        case 0:
            FUN_4d98b0(6);
            break;
        default:
            FUN_48ee80(title, g_5ca08c);
            break;
        }
    }
}
KEEP_METHOD(void, Menu_4da180, FUN_4da180, ())

extern char g_5e65dc[];
extern char g_5e65f0[];
extern char g_5e6604[];
extern char g_5e6614[];
extern char g_5e6624[];
extern char g_5e6634[];
extern char g_5e6644[];
extern char g_5e6654[];
int FUN_448cd0(const char *);

struct Hook_513a30
{
    char pad0[0x58];
    int textA;
    int textB;

    void FUN_513a30(int);
};

void Hook_513a30::FUN_513a30(int key)
{
    switch (key)
    {
    case 11:
        textA = 0xbe0017;
        textB = 0xbe0019;
        break;
    case 17:
        textA = 0x1eb0018;
        textB = 0x1eb001a;
        break;
    case 18:
        textA = 0x1ec001f;
        textB = 0x1ec0021;
        break;
    case 12:
        textA = FUN_448cd0(g_5e6654);
        textB = FUN_448cd0(g_5e6644);
        break;
    case 9:
        textA = 0xbf001a;
        textB = 0xbf001c;
        break;
    case 10:
        textA = FUN_448cd0(g_5e6634);
        textB = FUN_448cd0(g_5e6624);
        break;
    case 5:
        textA = 0xc4001f;
        textB = 0xc40021;
        break;
    case 6:
        textA = 0xca0020;
        textB = 0xca0022;
        break;
    case 19:
        textA = 0x1ed001c;
        textB = 0x1ed001d;
        break;
    case 7:
        textA = FUN_448cd0(g_5e6614);
        textB = FUN_448cd0(g_5e6604);
        break;
    case 8:
        textA = FUN_448cd0(g_5e65f0);
        textB = FUN_448cd0(g_5e65dc);
        break;
    default:
        textA = -1;
        textB = -1;
        break;
    }
}
KEEP_METHOD(void, Hook_513a30, FUN_513a30, (int))
