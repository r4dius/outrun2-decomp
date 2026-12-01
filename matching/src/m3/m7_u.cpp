// Game functions of the m7 share (twenty-first batch).
#include "matching.h"
#include <stdio.h>

const char *FUN_465eb0(int);

// ---------------------------------------------------------------- 4e4f80

struct Text_4e4f80
{
    void FUN_48cac0(int);
};

struct Row_4e4f80
{
    char pad[8];
    int f8;
};

struct List_4e4f80
{
    int sel;

    Row_4e4f80 *FUN_4ed0d0(int);
    void FUN_4ed360(int);
    void FUN_4ed390(int);
    int FUN_4ed810();
    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Net_4e4f80
{
    char pad0[5];
    char host;
    char pad6;
    char ready;
};

struct Lan_4e4f80
{
    void FUN_491fe0(int, int);
};

struct Game_4e4f80
{
    void FUN_4459f0(int);
};

Game_4e4f80 *FUN_4035f0();
Game_4e4f80 *FUN_4035f0_e();
void FUN_492690_e(int, const char *, int, int);
void FUN_492690(int, const char *, int, int);
extern char g_830d76;
extern int g_84b340;
extern Net_4e4f80 *g_7d68ac_n4e4f80;
Net_4e4f80 **g_7d68ac_n4e4f80_addr_m7_u = &g_7d68ac_n4e4f80;
extern int g_830d54;
extern int g_7d68d8;
extern Lan_4e4f80 g_830d48;

struct Scr_4e4f80
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);

    int next;
    char pad8[0x3194 - 8];
    Text_4e4f80 text;
    char pad3195[0x4444 - 0x3195];
    char f4444;
    char pad4445[3];
    int result;
    char f444c;
    char pad444d[3];
    int page;
    List_4e4f80 list;

    void FUN_4e4730();
    int FUN_4e4f80();
};

int Scr_4e4f80::FUN_4e4f80()
{
    char msg[0x100];
    char err[0x100];
    page = list.sel;
    if (f4444)
        return result;
    if (!g_830d76)
    {
        if (list.FUN_4ed0d0(5)->f8)
            list.FUN_4ed360(5);
    }
    else
    {
        if (!list.FUN_4ed0d0(5)->f8)
            list.FUN_4ed390(5);
    }
    int v = (int)((float)list.FUN_4ed810() * 17.0f);
    text.FUN_48cac0((int)((float)v > 34.0f ? (float)v : 34.0f));
    switch (poll(1))
    {
    case 0:
        switch (page)
        {
        case 0:
            g_84b340 = 1;
            result = 4;
            next = 0x28;
            FUN_4e4730();
            return 0;
        case 1:
            g_84b340 = 0;
            result = 4;
            next = 0x28;
            FUN_4e4730();
            return 0;
        case 2:
            g_84b340 = 3;
            result = 4;
            next = 0x28;
            FUN_4e4730();
            return 0;
        case 3:
        {
            const char *s;
            if (g_7d68ac_n4e4f80 && g_7d68ac_n4e4f80->host && g_7d68ac_n4e4f80->ready)
                s = FUN_465eb0(0x448);
            else
                s = FUN_465eb0(0x292);
            sprintf(msg, s, g_830d54);
            FUN_492690(0xb, msg, -1, 10);
            FUN_4035f0()->FUN_4459f0(0);
            return 0;
        }
        case 4:
            g_7d68d8 = 0x19;
            g_830d48.FUN_491fe0(2, 0);
            f444c = 0;
        case 5:
        default:
            result = 2;
            FUN_4e4730();
            return 0;
        case 6:
        {
            const char *s = FUN_465eb0(0x465);
            sprintf(err, s, g_830d54);
            result = 2;
            f444c = 0;
            FUN_492690_e(0x13, err, -1, 10);
            FUN_4035f0_e()->FUN_4459f0(0);
            return 0;
        }
        }
    case 1:
        result = 2;
        FUN_4e4730();
        return 0;
    case 2:
        list.FUN_4ed250();
        page = list.sel;
        return 0;
    case 4:
        list.FUN_4ed2a0();
        page = list.sel;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4e4f80, FUN_4e4f80, ())
