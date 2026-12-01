// Game functions from 0x4b99e0 upwards (forty-seventh batch).
#include "matching.h"
#include <string.h>

struct Sprite_m3au_465860
{
    void FUN_4659f0();
    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad[0xa0];
};
extern int g_7c23fc;

struct Flags_m3au
{
    unsigned char first : 1;
    unsigned char saved : 1;
};
extern Flags_m3au g_7c27d4_bits;

struct Screen_4de020
{
    char pad0[0x38];
    int f38;
    char pad3c[8];
    int value;
    char pad48[0xec - 0x48];
    Sprite_m3au_465860 icon;
    char pad18c[0x36c - 0x18c];
    Sprite_m3au_465860 cursor;

    void FUN_4dda90(int);
    void FUN_4de020(int);
};

// NONMATCHING: EXE sets the flag bit with a register load/or/store, ours ors memory directly
void Screen_4de020::FUN_4de020(int key)
{
    cursor.FUN_4659f0();
    switch (key)
    {
    case 0:
        icon.FUN_465250();
        icon.FUN_465860(0x440077, value, value, 4, 0, -216.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        cursor.FUN_465250();
        g_7c27d4_bits.saved = 1;
        g_7c23fc = value;
        f38 = 1;
        break;
    case 1:
        cursor.FUN_465250();
        f38 = 1;
        break;
    case 2:
        if (value > 3)
        {
            value -= 4;
            FUN_4dda90(value);
        }
        break;
    case 4:
        if (value < 0x16)
        {
            value += 4;
            FUN_4dda90(value);
        }
        break;
    case 5:
        if ((value & 3) != 3 && value < 0x19)
        {
            value++;
            FUN_4dda90(value);
        }
        break;
    case 3:
        if (value & 3)
        {
            value--;
            FUN_4dda90(value);
        }
        break;
    }
}
KEEP_METHOD(void, Screen_4de020, FUN_4de020, (int))

struct Game_m3au_4035f0
{
    char pad0[0x218];
    int f218;

    void FUN_440e00(int);
};
Game_m3au_4035f0 *FUN_4035f0();

struct Ent_m3au
{
    char pad0[8];
    int kind;
};

struct Net_m3au
{
    char pad0[0x5c];
    Ent_m3au *ent;
};
extern Net_m3au *g_7d68ac;
Net_m3au **g_7d68ac_addr_au = &g_7d68ac;
extern int g_780258;
extern float g_692c9c;
extern int g_5cc1f0[];
extern int g_5cc1d8[];
int FUN_4536f0(int);

struct Choice_m3au_48dda0
{
    int value;
    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Screen_4d7300
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    Choice_m3au_48dda0 choice;
    char pad38[0x9ac - 0x38];
    int f9ac;
    int f9b0;
    int f9b4;

    int FUN_4d7300();
};

// NONMATCHING: case 0 table path laid out after the failure block in the EXE
int Screen_4d7300::FUN_4d7300()
{
    int sel;
    int *table;
    choice.FUN_48dda0();
    sel = choice.value;
    if (FUN_4035f0()->f218 == 3 && g_780258 == 4 && sel >= 1 && g_7d68ac && g_7d68ac->ent->kind == 7)
        sel++;
    if (FUN_4035f0()->f218 == 2)
        table = g_5cc1f0;
    else
        table = g_5cc1d8;
    if (g_692c9c > 0.0f)
        g_692c9c -= 1.0f;
    if (0.0f >= g_692c9c)
    {
        switch (v5(1))
        {
        case 0:
            if (!FUN_4536f0(1))
            {
                int v = table[sel];
                if (v != -1)
                {
                    f9b4 = v;
                    f9ac++;
                    f9b0 = 1;
                    return 0;
                }
            }
            f9ac++;
            f9b0 = 2;
            return 0;
        case 1:
            f9b4 = 0x12;
            f9ac++;
            f9b0 = 1;
            return 0;
        case 2:
            choice.FUN_48dc10(1);
            return 0;
        case 4:
            choice.FUN_48dc60(1);
            return 0;
        }
    }
    return 0;
}
KEEP_METHOD(int, Screen_4d7300, FUN_4d7300, ())

struct Menu_m3au_51be30
{
    void FUN_51be30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct List_m3au_659930
{
    void FUN_4164f0();
    void FUN_48fc70(int);
};
extern List_m3au_659930 g_659930;
extern char g_830c10[];
extern char g_7c23e0_name[];
extern char g_830c30;
extern int g_7d68d8;
void FUN_454140(int, int);
void FUN_454220(int);
void FUN_454100(int);

struct Screen_4c61a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    Menu_m3au_51be30 menu;
    char pad35[0xe8 - 0x35];
    int kind;
    char padec[0x14c - 0xec];
    Sprite_m3au_465860 anim;
    char b1ec;
    char pad1ed[3];
    int result;

    void FUN_4c6050();
    int FUN_4c61a0();
};

int Screen_4c61a0::FUN_4c61a0()
{
    anim.FUN_4659f0();
    if (!anim.FUN_4652e0() && ((int *)&anim)[2] != -1)
        return 0;
    if (b1ec)
        return result;
    menu.FUN_51be30();
    switch (v5(1))
    {
    case 0:
        FUN_4035f0()->FUN_440e00(0);
        strcpy(g_830c10, g_7c23e0_name);
        g_659930.FUN_4164f0();
        if (g_830c30)
        {
            switch (kind)
            {
            case 1:
                g_7d68d8 = 0x16;
                FUN_454220(1);
                FUN_454100(0);
                return 0;
            case 0:
                g_7d68d8 = 0x16;
                FUN_454140(0, 1);
                return 0;
            }
            FUN_4c6050();
            return 0;
        }
        g_659930.FUN_48fc70(0);
        return 0;
    case 1:
        result = 2;
        FUN_4c6050();
        return 0;
    case 3:
        menu.FUN_51bba0();
        return 0;
    case 5:
        menu.FUN_51bb10();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c61a0, FUN_4c61a0, ())
