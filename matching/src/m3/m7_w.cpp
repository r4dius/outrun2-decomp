// Game functions of the m7 share (twenty-third batch: setup menu lists).
#include "matching.h"
#include <string.h>

const char *FUN_465eb0(int);

// ---------------------------------------------------------------- 4e68b0

struct Game_4e68b0
{
    int FUN_442ef0();
};

Game_4e68b0 *FUN_4035f0();

struct Car_4e68b0
{
    bool FUN_447520(int);
};

struct Entry_4e68b0
{
    int name;
    int id;
};

struct Pick_4e68b0
{
    int FUN_4461c0();
};

struct Menu_4e68b0
{
    char pad[0x14];

    void FUN_446120(Entry_4e68b0 *, int, int, int);
    void FUN_4461e0(int);
    int FUN_4461d0();
};

struct Label_4e68b0
{
    char pad[0x8c];

    void FUN_4edaf0(const char *, int, int, int, int);
    void FUN_4f1ce0(int);
};

struct Names_4e68b0
{
    void FUN_48f930();
};

extern Names_4e68b0 g_659930_m;
extern Car_4e68b0 g_7c23e0_c2;
extern int g_5e3104[];
extern Entry_4e68b0 g_84b348[];
extern int g_69bfb8[];
extern Entry_4e68b0 g_69bfcc[];
extern int g_84b394;
extern int g_84b388;
extern int g_84b390;
extern int g_84b370[];
extern Entry_4e68b0 g_69bd54[];
extern Entry_4e68b0 g_69bd68[];
extern Entry_4e68b0 g_69be38[];
extern Entry_4e68b0 g_69be40[];
extern Entry_4e68b0 g_69be68[];
extern Entry_4e68b0 g_69be98[];
extern Entry_4e68b0 g_69bea8[];
extern Entry_4e68b0 g_69bec0[];
extern Entry_4e68b0 g_69bed0[];
extern Entry_4e68b0 g_69bf70[];
extern Entry_4e68b0 g_69bf90[];
extern Entry_4e68b0 g_69bfa8[];
extern Entry_4e68b0 g_69bfdc[];
extern Entry_4e68b0 g_69bfec[];

struct Scr_4e68b0
{
    char pad0[0x47];
    char f47;
    char pad48[0x59c - 0x48];
    Menu_4e68b0 menus[12];
    Label_4e68b0 labels[12];
    char padd1c[0x1fe1 - 0x68c - 12 * 0x8c];
    char f1fe1;
    char f1fe2;

    void FUN_4e68b0();
};

void Scr_4e68b0::FUN_4e68b0()
{
    Entry_4e68b0 *items;
    int n;
    g_659930_m.FUN_48f930();
    for (int i = 0; i < 12; i++)
    {
        switch (i)
        {
        case 0:
            items = g_69bd54;
            n = 2;
            break;
        case 1:
            items = g_69bd68;
            n = 0x1a;
            break;
        case 2:
            items = g_69be38;
            n = 1;
            break;
        case 3:
            items = g_69be40;
            n = 5;
            break;
        case 4:
            items = g_69be68;
            n = 6;
            break;
        case 5:
            items = g_69be98;
            n = 2;
            break;
        case 6:
            items = g_69bea8;
            n = 3;
            break;
        case 7:
            switch (g_84b388)
            {
            case 0:
                items = g_69bec0;
                n = 2;
                break;
            case 1:
                items = g_69bed0;
                n = 0x14;
                break;
            case 2:
                items = g_69bf70;
                n = 4;
                break;
            case 3:
                items = g_69bf90;
                n = 3;
                break;
            default:
                items = g_69bec0;
                n = 2;
                break;
            }
            break;
        case 8:
            items = g_69bfa8;
            n = 2;
            break;
        case 9:
            if (FUN_4035f0()->FUN_442ef0() == 12)
            {
                if (g_84b390 == 0)
                {
                    char have[19];
                    memset(have, 0, sizeof(have));
                    int k;
                    for (k = 0; k < 15; k++)
                    {
                        if (g_7c23e0_c2.FUN_447520(k))
                            have[g_5e3104[k]] = 1;
                    }
                    char any = 0;
                    for (k = 0x10; k < 0x1e; k++)
                    {
                        if (g_7c23e0_c2.FUN_447520(k))
                        {
                            any = 1;
                            break;
                        }
                    }
                    g_84b348[0].name = g_69bfb8[0];
                    items = g_84b348;
                    g_84b348[0].id = 0;
                    n = 1;
                    if (have[14])
                    {
                        g_84b348[1].name = g_69bfb8[1];
                        g_84b348[1].id = 1;
                        n = 2;
                    }
                    if (have[15] || have[16])
                    {
                        g_84b348[n].name = g_69bfb8[2];
                        g_84b348[n].id = 2;
                        n++;
                    }
                    if (have[17] || have[18])
                    {
                        g_84b348[n].name = g_69bfb8[3];
                        g_84b348[n].id = 3;
                        n++;
                    }
                    if (any)
                    {
                        g_84b348[n].name = g_69bfb8[4];
                        g_84b348[n].id = 4;
                        n++;
                    }
                }
                else if (g_84b390 == 1)
                {
                    items = g_69bfcc;
                    n = 2;
                }
            }
            else
            {
                switch (((Pick_4e68b0 *)((char *)this + 0x63c))->FUN_4461c0())
                {
                case 0:
                    g_84b348[0].id = g_84b394;
                    g_84b348[0].name = g_69bfb8[g_84b394];
                    items = g_84b348;
                    n = 0;
                    break;
                case 1:
                    items = g_69bfcc;
                    n = 2;
                    break;
                }
            }
            break;
        case 10:
            items = g_69bfdc;
            n = 2;
            break;
        case 11:
            items = g_69bfec;
            n = 2;
            break;
        }
        Menu_4e68b0 *m = &menus[i];
        m->FUN_446120(items, n, 0, 10);
        m->FUN_4461e0(g_84b370[i]);
        Label_4e68b0 *l = &labels[i];
        l->FUN_4edaf0(FUN_465eb0(m->FUN_4461d0()), 0x140, (int)((float)i * 17.0f), 0x88, 0xff3f474a);
        l->FUN_4f1ce0(10);
        if (FUN_4035f0()->FUN_442ef0() == 12)
        {
            f1fe2 = 1;
            f1fe1 = 0;
            f47 = 0;
        }
        else
        {
            if (FUN_4035f0()->FUN_442ef0() == 13)
            {
                m->FUN_4461e0(g_84b370[i]);
                f1fe1 = 1;
                f47 = 1;
            }
            f1fe2 = 0;
        }
    }
}
KEEP_METHOD(void, Scr_4e68b0, FUN_4e68b0, ())
