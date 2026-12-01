// Game functions from 0x482f20 upwards (tenth batch).
#include "matching.h"
#include <string.h>

extern int g_780258;
extern char g_836ce0;
void FUN_427630();
void FUN_428600();
void FUN_43f900(int);
void FUN_440a10(int, int);
void FUN_45aef0();

struct Obj_799d18
{
    char pad0[4];
    unsigned int f4;
};
extern Obj_799d18 *g_799d18;

void FUN_49a1e0()
{
    int mode = g_780258;
    Obj_799d18 *o = g_799d18;
    g_836ce0 = 0;
    FUN_427630();
    FUN_428600();
    if ((short)mode == 2 || (short)mode == 5)
        FUN_43f900(0x258);
    else
        FUN_43f900(0xf0);
    FUN_440a10(8, 0x18);
    FUN_440a10(0x186, 1);
    FUN_440a10(0x187, 1);
    FUN_440a10(0x20, 0xfa);
    FUN_440a10(0x11a, 0x1a);
    if ((o->f4 & 0x80000000) == 0x80000000)
        FUN_440a10(0x16a, 0x15);
    FUN_45aef0();
}
KEEP_FUNCTION(FUN_49a1e0)

int FUN_43fa90();
char FUN_4957f0();
char FUN_43f860();
void FUN_43f8c0(int);
int FUN_43f980();
void FUN_43f990(int);

struct Net_7f9460
{
    int FUN_55a930();
};
extern Net_7f9460 g_7f9460;

void FUN_49a280()
{
    if (FUN_43fa90())
    {
        if (!FUN_4957f0() && !g_7f9460.FUN_55a930() && !FUN_43f860())
        {
            if (g_780258 == 5)
                FUN_43f8c0(0x1b);
            else
                FUN_43f8c0(0x19);
        }
        else
            FUN_43f8c0(0x22);
    }
    if (FUN_43f980())
        FUN_43f990(0x1d);
}
KEEP_FUNCTION(FUN_49a280)

struct Vec3_4ad280
{
    float x;
    float y;
    float z;
};

struct Car_4ad280
{
    int f0;
    unsigned int f4;
    char pad8[0xc];
    Vec3_4ad280 f14;
    char pad20[0xb62 - 0x20];
    short fb62;
    short fb64;
    char padb66[0xc5c - 0xb66];
    unsigned int fc5c;
    char padc60[0xd24 - 0xc60];
    float fd24;
    Vec3_4ad280 fd28;
    char padd34[0x10d0 - 0xd34];
    int f10d0;
    int f10d4;
    char pad10d8[8];
    float f10e0;
};
void FUN_46f350(Car_4ad280 *);
void FUN_440bd0(int, int);

void FUN_4ad280(Car_4ad280 *c)
{
    c->f10d0 = -1;
    c->f10e0 = -1.0f;
    c->f10d4 = 0;
    FUN_46f350(c);
    c->f4 = c->f4 & 0xffffffbc | 0xa0;
    c->fd24 = 0.0f;
    c->fb62 = g_780258 == 4 ? 0 : 0x3c;
    c->fb64 = 0;
    c->fd28 = c->f14;
    FUN_440bd0(c->f0, 0x40);
}
KEEP_FUNCTION(FUN_4ad280)

void FUN_4ad310(Car_4ad280 *c)
{
    FUN_46f350(c);
    c->f4 = c->f4 & 0xfffffffc | 0xe0;
    c->fc5c |= 0x2000;
    c->fd28 = c->f14;
    c->fd24 = 0.0f;
    c->fb62 = 0x3c;
    c->fb64 = 0;
    FUN_440bd0(c->f0, 0x100);
}
KEEP_FUNCTION(FUN_4ad310)

struct Fx_465250
{
    void FUN_465250();
    void FUN_465860(void *, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct List_51bc30
{
    void FUN_51bc30();
};

struct Game_m5d
{
    void FUN_441130();
};
Game_m5d *FUN_4035f0_m5d();
extern char g_440045[];
extern int g_84b210;

struct Scr_4dd300
{
    char pad0[0x34];
    List_51bc30 list;
    char pad35[0xe8 - 0x35];
    int fe8;
    char padec[0x14c - 0xec];
    Fx_465250 fx;
    char pad14d[0x1ec - 0x14d];
    char f1ec;
    char f1ed;

    void FUN_4dd300();
};

void Scr_4dd300::FUN_4dd300()
{
    list.FUN_51bc30();
    fx.FUN_465250();
    FUN_4035f0_m5d()->FUN_441130();
    if (f1ec == 1)
    {
        if (!fe8)
        {
            fx.FUN_465860(g_440045, 0x2e, 0x46, 0xc, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            g_84b210 = 5;
        }
        else
        {
            fx.FUN_465860(g_440045, 0x74, 0x8a, 0xc, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            g_84b210 = 6;
        }
    }
    else
    {
        if (!fe8)
        {
            fx.FUN_465860(g_440045, 0x4b, 0x5a, 0xc, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            g_84b210 = 7;
        }
        else
        {
            fx.FUN_465860(g_440045, 0x91, 0xa0, 0xc, 3, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            g_84b210 = 8;
        }
    }
    fx.FUN_465970();
    f1ed = 1;
}
KEEP_METHOD(void, Scr_4dd300, FUN_4dd300, ())

struct Rec_830e0c
{
    int f0;
    char pad4[0x1c];
    char b[11];
    char name[0xb8 - 0x2b];
};
extern Rec_830e0c g_830e0c_recs[];
extern char g_624ce8[];
int FUN_465eb0(int);
void FUN_48ee80(void *, const char *, ...);

struct Page_4e4b50
{
    char pad0[0x48c];
    char f48c[0x918 - 0x48c];
    char b[11];
    char pad923[0x9e0 - 0x923];
    char f9e0;

    bool FUN_4e4b50(int);
};

bool Page_4e4b50::FUN_4e4b50(int idx)
{
    if (!f9e0)
        return false;
    b[0] = g_830e0c_recs[idx].b[0];
    b[1] = g_830e0c_recs[idx].b[1];
    b[2] = g_830e0c_recs[idx].b[2];
    b[3] = g_830e0c_recs[idx].b[3];
    b[4] = g_830e0c_recs[idx].b[4];
    b[5] = g_830e0c_recs[idx].b[5];
    b[6] = g_830e0c_recs[idx].b[6];
    b[7] = g_830e0c_recs[idx].b[7];
    b[8] = g_830e0c_recs[idx].b[8];
    b[9] = g_830e0c_recs[idx].b[9];
    b[10] = g_830e0c_recs[idx].b[10];
    char *name = g_830e0c_recs[idx].name;
    FUN_48ee80(f48c, name);
    if (strlen(name))
        FUN_48ee80(f48c, g_624ce8, FUN_465eb0(0x289), name);
    FUN_48ee80(this, (const char *)g_830e0c_recs[idx].f0);
    return true;
}
KEEP_METHOD(bool, Page_4e4b50, FUN_4e4b50, (int))
