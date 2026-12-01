// Game functions from 0x4b99e0 upwards (forty-second batch).
#include "matching.h"

struct Net_m3ap
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    char pad4;
    char b5;

    void FUN_453c40();
    void FUN_454200();
};
extern Net_m3ap *g_7d68ac;
Net_m3ap **g_7d68ac_addr_ap = &g_7d68ac;
extern Net_m3ap *g_7d68b0;

struct Lobby_m3ap_830bec
{
    void FUN_490530(int);
};
extern Lobby_m3ap_830bec g_830bec;

struct List_m3ap_659930
{
    int FUN_56ee70();
};
extern List_m3ap_659930 g_659930;

struct Game_m3ap_4035f0
{
    char pad0[0x218];
    int f218;

    void FUN_441300(int);
};
Game_m3ap_4035f0 *FUN_4035f0();
bool FUN_454240();

struct Screen_4ebe60
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    void FUN_48d600();
    void FUN_4eb6a0();
    int FUN_4ebe60();
};

// NONMATCHING: 0.96: the EXE keeps both success tails, ours cross-jumps them
int Screen_4ebe60::FUN_4ebe60()
{
    Net_m3ap *n;
    FUN_48d600();
    if (v5(1))
        return 0;
    if (g_659930.FUN_56ee70() != 2)
        return 2;
    FUN_4035f0()->FUN_441300(0x16);
    FUN_4035f0()->FUN_441300(0x1e);
    FUN_4035f0()->FUN_441300(0x1d);
    FUN_4035f0()->FUN_441300(0x1f);
    if (FUN_4035f0()->f218 != 2)
        return 2;
    n = g_7d68ac;
    if (n)
    {
        if (n->b5)
        {
            if (g_7d68b0)
                g_7d68b0->FUN_453c40();
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
            if (FUN_454240())
                goto failed;
            FUN_4eb6a0();
            return 3;
        }
        n->FUN_453c40();
        g_830bec.FUN_490530(0);
        g_7d68ac->FUN_454200();
        g_7d68ac->v6();
    }
    if (FUN_454240())
        goto failed;
    FUN_4eb6a0();
    return 3;
failed:
    return 2;
}
KEEP_METHOD(int, Screen_4ebe60, FUN_4ebe60, ())

struct Sprite_m3ap_465860
{
    void FUN_4659f0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad[0xa0];
};
extern int g_7c2400;
extern unsigned char g_7c27d4;

struct Screen_4ddef0
{
    char pad0[0x38];
    int f38;
    char pad3c[4];
    int value;
    char pad44[8];
    Sprite_m3ap_465860 icon;
    char padec[0x2cc - 0xec];
    Sprite_m3ap_465860 cursor;

    void FUN_4dda40(int);
    void FUN_4ddef0(int);
};

// NONMATCHING: EXE loads the value into esi before the flags byte
void Screen_4ddef0::FUN_4ddef0(int key)
{
    cursor.FUN_4659f0();
    switch (key)
    {
    case 0:
        icon.FUN_465250();
        icon.FUN_465860(0x44006a, value, value, 4, 0, -199.0f, -8.0f, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        f38 = 1;
        cursor.FUN_465250();
        g_7c2400 = value;
        g_7c27d4 |= 2;
        break;
    case 1:
        f38 = 1;
        cursor.FUN_465250();
        break;
    case 2:
        if (value > 1)
        {
            value -= 2;
            FUN_4dda40(value);
        }
        break;
    case 4:
        if (value < 4)
        {
            value += 2;
            FUN_4dda40(value);
        }
        break;
    case 3:
        if (value & 1)
        {
            value--;
            FUN_4dda40(value);
        }
        break;
    case 5:
        if (!(value & 1))
        {
            value++;
            FUN_4dda40(value);
        }
        break;
    }
}
KEEP_METHOD(void, Screen_4ddef0, FUN_4ddef0, (int))

struct Req_m3ap
{
    int type;
    int has;
    int index;
    int slot;
    int mode;
};
int FUN_495930(int);
void FUN_4957d0();
void FUN_4958a0(int, int);
void FUN_43f940(int);
void FUN_43f950(int);
void FUN_46c280(Req_m3ap *);

// NONMATCHING: needs FUN_4957d0 moved to callees_nogl (move requested); ok constant placed before the range check
bool FUN_4eeb50(int kind, int a, int b)
{
    bool ok = true;
    Req_m3ap r;
    switch (kind)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    {
        unsigned n = FUN_495930(a) - 1;
        unsigned v = b;
        if (v > n)
            v = n;
        FUN_4957d0();
        FUN_4958a0(a, v + 1);
        FUN_43f940(6);
        break;
    }
    case 4:
        r.type = 1;
        r.mode = 1;
        if (a == 0)
        {
            r.has = 0;
            r.index = 0;
        }
        else
        {
            r.has = 1;
            r.index = a - 1;
        }
        r.slot = (unsigned)b < 4 ? b : 0;
        FUN_46c280(&r);
        FUN_43f950(0);
        FUN_43f940(5);
        break;
    case 5:
        r.type = 0;
        r.mode = 0;
        if (a == 0)
        {
            r.has = 0;
            r.index = 0;
        }
        else
        {
            r.has = 1;
            r.index = a - 1;
        }
        r.slot = (unsigned)b < 4 ? b : 0;
        FUN_46c280(&r);
        FUN_43f950(1);
        FUN_43f940(5);
        break;
    case 6:
        r.type = 3;
        r.mode = 2;
        if (a == 0)
        {
            r.has = 0;
            r.index = 0;
        }
        else
        {
            r.has = 1;
            r.index = a - 1;
        }
        r.slot = (unsigned)b < 4 ? b : 0;
        FUN_46c280(&r);
        FUN_43f950(0);
        FUN_43f940(5);
        break;
    default:
        ok = false;
        break;
    }
    return ok;
}
KEEP_FUNCTION(FUN_4eeb50)
