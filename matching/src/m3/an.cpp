// Game functions from 0x4b99e0 upwards (fortieth batch).
#include "matching.h"
#include <stdlib.h>

struct Cfg_m3an_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3an_4035f0
{
    Cfg_m3an_535ef0 *FUN_535ef0();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m3an_4035f0 *FUN_4035f0();

struct List_m3an_659930
{
    int FUN_48fb40(int, int, int);
};
extern List_m3an_659930 g_659930;
extern char g_7d68bc;
extern char g_84b0f6;

struct Slot_m3an
{
    int active;
    char pad4[0x144c - 4];
};

struct Screen_4d9b90
{
    char pad0[0x34];
    char b34;
    char pad35[0x333 - 0x35];
    char b333;
    char pad334[0x13414 - 0x334];
    Slot_m3an slots[10];
    char pad[0x26459 - 0x13414 - 10 * 0x144c];
    char page;

    void FUN_4d9b90();
};

// NONMATCHING: the two b333 blocks are laid out in the opposite order
void Screen_4d9b90::FUN_4d9b90()
{
    bool any;
    int i;
    Game_m3an_4035f0 *g;
    if (g_7d68bc)
        return;
    any = false;
    for (i = 0; i < 10; i++)
    {
        if (slots[i].active)
        {
            any = true;
            break;
        }
    }
    if (!b34 || any)
    {
        if (!b333)
        {
            if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6)
            {
                g = FUN_4035f0();
                g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(page, 1, 0), -1, -1, 8, 0x296);
                return;
            }
            FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
        }
    }
    else if (b333)
    {
        if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6)
        {
            g = FUN_4035f0();
            g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(page, 1, 0), -1, -1, 8, 0x296);
            return;
        }
        FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
    }
}
KEEP_METHOD(void, Screen_4d9b90, FUN_4d9b90, ())

struct Desc_m3an_48d570
{
    Desc_m3an_48d570();
    char b0;
    char pad1[0x3ff];
    int f400;
    int f404;
    char pad408[0x14];
    char b41c;
    char pad41d[3];
    int color;
    char pad424[0x438 - 0x424];
};

struct Text_m3an_48f2d0
{
    virtual void v0();
    virtual void v1();
    void FUN_48f2d0(Desc_m3an_48d570 *);
    void FUN_48e530(float, float);
};

struct Panel_m3an_51c440
{
    void FUN_51c440(int, int);
    void FUN_51ec80();
};

struct Label_m3an_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
};
extern char g_6255d5[];
extern char g_5cd7a0[];
float FUN_4af500();
void FUN_48ee80(void *, const char *);

struct Screen_4db4f0
{
    int f0;
    int state;
    char pad8[0x30];
    int f38;
    char b3c;
    char b3d;
    char pad3e[6];
    Panel_m3an_51c440 panel;
    char pad45[0x26161 - 0x45];
    char sel;
    char pad26162[0x26ee8 - 0x26162];
    Label_m3an_51b7b0 label;
    char pad26ee9[0x27140 - 0x26ee9];
    char b27140;
    char pad27141[3];
    Text_m3an_48f2d0 text;
    char pad27148[0x275d0 - 0x27148];
    float start;
    int f275d4;

    void FUN_4db1e0(int, int);
    bool FUN_4db4f0();
};

bool Screen_4db4f0::FUN_4db4f0()
{
    state = 0x53;
    b3d = 0;
    b27140 = 0;
    f275d4 = 0;
    start = FUN_4af500();
    Desc_m3an_48d570 d;
    d.f400 = 9;
    d.f404 = 13;
    d.b41c = 0;
    d.color = 0xff3f474a;
    text.v1();
    text.FUN_48f2d0(&d);
    FUN_48ee80(&text, g_6255d5);
    text.FUN_48e530(60.0f, 342.0f);
    panel.FUN_51c440(1, 0);
    sel = 0;
    label.FUN_51b7b0(g_5cd7a0, 0, 1);
    f38 = 0;
    if (g_7d68bc)
        FUN_4db1e0(0, 5);
    Game_m3an_4035f0 *g = FUN_4035f0();
    g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(sel, 1, 1), -1, -1, 8, 0x296);
    panel.FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Screen_4db4f0, FUN_4db4f0, ())

struct Rec_m3an
{
    int used;
    char pad4[0xc];
    int value;
};

struct Data_m3an
{
    char pad0[0x5c];
    Rec_m3an *recs;
    char pad60[0x78 - 0x60];
    unsigned char count;
    char pad79[0x8c - 0x79];
    int values[8];
};

struct Ent_m3an
{
    char pad0[0x58];
    Data_m3an *data;
};

struct Obj_m3an
{
    char pad0[0x80];
    Ent_m3an *ent;
};

struct Hook_50fee0
{
    int f0;
    Obj_m3an *obj;
    int f8;
    int count;
    int done[4];

    void FUN_50fee0(int);
};

void Hook_50fee0::FUN_50fee0(int idx)
{
    Data_m3an *d = obj->ent->data;
    int i;
    int same;
    float r;
    if (d->recs)
    {
        same = 0;
        for (i = 0; i < count; i++)
        {
            if (d->recs[i].used == 0)
            {
                r = (float)(rand() & 0x7fff) * 3.0517578e-05f;
                if (same)
                {
                    if (0.15f > r)
                        d->recs[i].value = d->values[idx];
                    else
                        d->recs[i].value = d->values[rand() % d->count];
                }
                else
                {
                    if (0.85f > r)
                        d->recs[i].value = d->values[idx];
                    else
                        d->recs[i].value = d->values[rand() % d->count];
                }
                same = d->recs[i].value == d->values[idx];
            }
        }
    }
    done[idx] = 1;
}
KEEP_METHOD(void, Hook_50fee0, FUN_50fee0, (int))
