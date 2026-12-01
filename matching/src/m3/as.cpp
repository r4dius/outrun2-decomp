// Game functions from 0x4b99e0 upwards (forty-fifth batch).
#include "matching.h"

struct Cfg_m3as_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3as_4035f0
{
    Cfg_m3as_535ef0 *FUN_535ef0();
    bool FUN_441260();
    void FUN_444b20(int, int, int);
};
Game_m3as_4035f0 *FUN_4035f0();
extern char g_84b0f6;
extern char g_84b20d;

struct Menu_4cdd70
{
    char pad0[0xe8];
    int kind;

    void FUN_4cdd70();
};

void Menu_4cdd70::FUN_4cdd70()
{
    if (!g_84b0f6)
    {
        switch (kind)
        {
        case 2:
            FUN_4035f0()->FUN_535ef0()->mode = 4;
            g_84b20d = 1;
            break;
        case 1:
            FUN_4035f0()->FUN_535ef0()->mode = 2;
            g_84b20d = 0;
            break;
        case 0:
            FUN_4035f0()->FUN_535ef0()->mode = 1;
            g_84b20d = 0;
            break;
        }
    }
    else
    {
        switch (kind)
        {
        case 2:
            FUN_4035f0()->FUN_535ef0()->mode = 4;
            g_84b20d = 1;
            break;
        case 1:
            FUN_4035f0()->FUN_535ef0()->mode = 2;
            g_84b20d = 0;
            break;
        case 0:
            FUN_4035f0()->FUN_535ef0()->mode = 1;
            g_84b20d = 0;
            break;
        }
    }
}
KEEP_METHOD(void, Menu_4cdd70, FUN_4cdd70, ())

struct Net_m3as
{
    virtual void v0();
    virtual void v1(int);
    char pad4;
    char b5;
};
extern Net_m3as *g_7d68ac;
Net_m3as **g_7d68ac_addr_as = &g_7d68ac;
extern int g_84b208;
extern int g_780258;
extern char g_830c00;
extern int g_7d68d8;
extern unsigned char g_7c27d4;

struct Save_m3as_7c24f0
{
    void FUN_4eef20(int);
};
extern Save_m3as_7c24f0 g_7c24f0;
int FUN_456e10();
bool FUN_4964b0();
void FUN_454220(int);
void FUN_450230(int);

struct Fade_m3as
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Screen_4d7c70
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x9ac - 4];
    int f9ac;
    int f9b0;
    int f9b4;
    char pad9b8[4];
    Fade_m3as fade;

    int FUN_4d7c70();
};

int Screen_4d7c70::FUN_4d7c70()
{
    int n;
    switch (g_84b208)
    {
    case 2:
        if (g_780258 == 3 || g_780258 == 4)
        {
            if (g_830c00)
                break;
            if (FUN_4035f0()->FUN_441260())
                break;
        }
        f9ac++;
        f9b0 = 2;
        return 0;
    case 1:
        if (g_780258 == 3 || g_780258 == 4)
        {
            n = FUN_456e10() - 1;
            if (n > 0 && FUN_4964b0())
            {
                g_7c24f0.FUN_4eef20(n);
                g_7c27d4 |= 2;
            }
            FUN_4035f0()->FUN_444b20(0, 1, 0);
            FUN_454220(1);
            g_7d68d8 = 0x14;
            if (g_7d68ac && g_7d68ac->b5)
                g_7d68ac->v1(0);
            FUN_450230(7);
        }
        g_84b208++;
        return 0;
    case 0:
        switch (v5(1))
        {
        case 1:
            f9ac++;
            f9b4 = 0;
            f9b0 = 1;
            return 0;
        case 0:
            g_84b208++;
            fade.v4();
            break;
        }
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4d7c70, FUN_4d7c70, ())
