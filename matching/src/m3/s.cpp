// Game functions from 0x4b99e0 upwards (nineteenth batch).
#include "matching.h"
#include <stdlib.h>

struct Timer_518360
{
    char pad0[0x304];
    unsigned int left;
    unsigned int total;
};

struct Car_518360
{
    char pad0[0x318];
    float f318;
    char pad31c[0x40c - 0x31c];
    float f40c;
    char pad410[0x500 - 0x410];
    float f500;
    char pad504[0x52e - 0x504];
    short w52e;
    char pad530[0x5f4 - 0x530];
    float f5f4;
    char pad5f8[0x622 - 0x5f8];
    short w622;
};

void FUN_518360(Timer_518360 *t, Car_518360 *c)
{
    float r;
    if (t->left > 0)
    {
        r = (float)t->left / (float)t->total;
        c->f318 *= r;
        c->f40c *= r;
        if (abs(c->w52e) < 0x2000)
            c->f500 *= r;
        if (abs(c->w622) < 0x2000)
            c->f5f4 *= r;
        t->left--;
    }
}
KEEP_FUNCTION(FUN_518360)

struct Writer_515f70
{
    virtual void write(void *, int);
};

struct Slot_515f70
{
    char pad0[0x48];
    unsigned short id;
    char pad4a[0x58 - 0x4a];
    int value;
    char pad5c[0x88 - 0x5c];
};

struct Player_515f70
{
    char pad0[8];
    int state;
    char padc[0xc];
    int count;
    char pad1c[0x3c];
    Slot_515f70 slots[4];
};

struct Net_515f70
{
    char pad0[0x14];
    int count;
    Player_515f70 *players[0x10];
};
extern Net_515f70 *g_7d68ac;
Net_515f70 **g_7d68ac_addr_s = &g_7d68ac;
extern Net_515f70 g_98a650;

// NONMATCHING: the EXE keeps two separate stack temporaries and zero-extends the id with xor + mov cx.
void FUN_515f70(Writer_515f70 *w)
{
    int i;
    int j;
    int v;
    if (g_7d68ac != &g_98a650)
        return;
    for (i = 0; i < g_7d68ac->count; i++)
    {
        Player_515f70 *p = g_7d68ac->players[i];
        if (p->state && p->state != 7)
        {
            for (j = 0; j < p->count; j++)
            {
                v = p->slots[j].id;
                w->write(&v, 2);
                v = p->slots[j].value;
                w->write(&v, 4);
            }
        }
    }
}

struct Car_m3s_509d80
{
    char pad0[0xc5c];
    unsigned int flags;
};

struct Slot_m3s_799b38
{
    Car_m3s_509d80 *car;
    char pad[0x38];
};
extern Slot_m3s_799b38 g_799b38[];
extern unsigned char g_79fb48[];

struct Pair_509d80
{
    int a;
    int b;
    char pad[0x30];
};

struct Race_509d80
{
    char pad0[0xc];
    Pair_509d80 pairs[20];

    void FUN_509d80(unsigned char, int);
};

void Race_509d80::FUN_509d80(unsigned char k, int lock)
{
    Pair_509d80 *p;
    if (k >= 20)
        return;
    p = &pairs[k];
    if ((g_79fb48[p->a] & 3) == 2)
    {
        Car_m3s_509d80 *c = g_799b38[p->a].car;
        c->flags &= ~0x8000;
        if (lock)
            c->flags |= 0x10000;
        else
            c->flags &= ~0x10000;
    }
    p->a = 410;
    if ((g_79fb48[p->b] & 3) == 2)
    {
        Car_m3s_509d80 *c = g_799b38[p->b].car;
        c->flags &= ~0x8000;
        if (lock)
            c->flags |= 0x10000;
        else
            c->flags &= ~0x10000;
    }
    p->b = 410;
}
KEEP_METHOD(void, Race_509d80, FUN_509d80, (unsigned char, int))

struct Obj_m3s_65f0c0
{
    void FUN_493dd0();
    void FUN_4940d0();
};
extern Obj_m3s_65f0c0 g_65f0c0;
extern char g_6255d5[];
extern char g_672df8;
void FUN_48ee80(char *, const char *);

struct Cfg_m3s_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int pad2 : 3;
    unsigned int mode : 3;
};

struct Game_m3s_4035f0
{
    Cfg_m3s_535ef0 *FUN_535ef0();
};
Game_m3s_4035f0 *FUN_4035f0();

struct Panel_m3s_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};

struct Screen_4da0b0
{
    char pad0[0x34];
    char b34;
    char pad35[0x33c - 0x35];
    Panel_m3s_51c600 panel;
    char pad33d[0x26459 - 0x33d];
    unsigned char page;
    char pad2645a[0x271e0 - 0x2645a];
    int f271e0;
    char b271e4;
    char pad271e5[3];
    char name[0x40];

    void FUN_4d94a0();
    void FUN_4d9230(int, int, int);
    void FUN_4da0b0();
};

void Screen_4da0b0::FUN_4da0b0()
{
    unsigned char p;
    b271e4 = 0;
    FUN_48ee80(name, g_6255d5);
    f271e0 = 0;
    b34 = 0;
    g_65f0c0.FUN_493dd0();
    panel.FUN_51c600();
    panel.FUN_51c440(1, 0);
    p = page;
    if (p == 0 || p == 4 || p == 6 || p == 5)
    {
        if (p == 6)
            g_672df8 = 1;
        FUN_4d9230(FUN_4035f0()->FUN_535ef0()->laps, 0, 5);
        return;
    }
    if (p == 1 || p == 2 || p == 3)
    {
        FUN_4d94a0();
        panel.FUN_51f280(page, (unsigned char)f271e0, 0);
    }
}
KEEP_METHOD(void, Screen_4da0b0, FUN_4da0b0, ())

struct Text_m3s_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
    void FUN_51bdb0(int);
};
extern char g_5c95e8[];

struct Screen_4c58b0
{
    char pad0[0x34];
    Text_m3s_51b7b0 text;
    char pad35[0x14c - 0x35];
    char b14c;

    bool FUN_4c58b0();
};

bool Screen_4c58b0::FUN_4c58b0()
{
    b14c = 0;
    text.FUN_51b7b0(g_5c95e8, 0, 10);
    if (FUN_4035f0()->FUN_535ef0()->mode < 7)
    {
        if (FUN_4035f0()->FUN_535ef0()->mode < 3)
            text.FUN_51bdb0(FUN_4035f0()->FUN_535ef0()->mode);
        else
        {
            if (FUN_4035f0()->FUN_535ef0()->mode == 4)
                text.FUN_51bdb0(3);
            if (FUN_4035f0()->FUN_535ef0()->mode == 6)
                text.FUN_51bdb0(4);
        }
    }
    g_65f0c0.FUN_4940d0();
    return true;
}
KEEP_METHOD(bool, Screen_4c58b0, FUN_4c58b0, ())

struct Item_m3s_799c28
{
    int id;
    char pad4[6];
    unsigned char ba;
    char padb[0xa];
    unsigned char b15;
    char b16;
    char b17;
    char pad18[0xf];
    char b27;
    char b28;
    char pad29[0x27];
    int f50;
    int f54;
};
extern Item_m3s_799c28 *g_799c28;

struct Mgr_84a320
{
    void FUN_4470f0();
    void FUN_447000(int, int);
};
extern Mgr_84a320 g_84a320;
extern int g_84a210;
extern int g_84a244;
extern int g_84a214;
extern int g_84a218;
extern int g_84a2b0;
extern short g_8449f8;
extern float g_84a314;
extern int g_5c8be0;
unsigned int FUN_455c20();
void FUN_4c0b70();
int FUN_47f110();
void FUN_4c2ac0(int, unsigned char);

// NONMATCHING: our build merges the two FUN_47f110 calls (callee /GL in our tree, move requested).
void FUN_4c0de0()
{
    Item_m3s_799c28 *it = g_799c28;
    unsigned int n = FUN_455c20();
    g_84a210 = 0;
    g_84a244 = 0;
    g_84a320.FUN_4470f0();
    g_84a320.FUN_447000(1, 0);
    g_84a214 = 0xc;
    FUN_4c0b70();
    it->f50 = 1;
    it->f54 = 0;
    it->b28 = 1;
    it->b27 = -1;
    if (FUN_47f110() && n > 1)
    {
        it->b16 = 0;
        it->b17 = 0;
        g_84a2b0 = 0;
        g_8449f8 = -1;
        g_84a314 = 0.0f;
        g_84a210 = FUN_47f110();
        return;
    }
    it->ba |= 1;
    g_84a218 = 0;
    it->b15++;
    it->id = (int)&g_5c8be0;
    FUN_4c2ac0((int)&g_5c8be0, it->b15);
}
KEEP_FUNCTION(FUN_4c0de0)
