// flags: /O2 /Ob1 /GL /Gy
// Coast-to-coast ranking: distances between the player, the other cars and the ghosts.
#include "matching.h"

struct Rank_80fb00
{
    char pad0[0x3c];
    int seg;
    float frac;
    char pad44[0x6c - 0x44];
    int shown;
    unsigned char b70;
    char pad71;
    unsigned char b72;
    unsigned char b73;
    char pad74[2];
    unsigned char b76;
    char pad77;
    int f78[8];
    int f98;
    char pad9c[0xa0 - 0x9c];
};
struct Car_476760
{
    int key;
    unsigned int flags;
    char pad8[0x11 - 0x8];
    unsigned char b11;
    unsigned char b12;
    char pad13[0x5c - 0x13];
    int f5c;
    char pad60[0x25c - 0x60];
    unsigned short f25c;
    unsigned short seg;
    char pad262[0xb64 - 0x262];
    short fb64;
    char padb66[0xbdc - 0xb66];
    float frac;
    char padbe0[0xc35 - 0xbe0];
    unsigned char bc35;
    char padc36[0xc5c - 0xc36];
    unsigned int fc5c;
};
struct CarSlot_476760
{
    Car_476760 *car;
    char pad[0x38];
};
struct BlockA0;
struct Car_476740
{
    void FUN_476740();
};
extern CarSlot_476760 g_799b38_r[];
extern unsigned char g_79fb48[];
extern int g_680ad4;
extern Rank_80fb00 *g_80fb00;
extern int g_80fb04;
extern char g_7c23e0[];
bool FUN_44b7b0(int v);
int FUN_4505d0();
int FUN_495800();
int FUN_4765f0(unsigned char key, char b, char c, char d, int f0, int f4, int f14, int f18, int f8);
BlockA0 *FUN_476380(int key);
void FUN_4b0330();
void FUN_476680();

static __forceinline unsigned int pos_476760(Car_476760 *c)
{
    return (c->seg << 8) - (int)(c->frac * (-255.0f));
}

static __forceinline unsigned int ghost_476760(Rank_80fb00 *e)
{
    return (e->seg << 8) - (int)((e->frac - (float)(int)e->frac) * (-255.0f));
}

static __forceinline int lead_476760(unsigned int d, unsigned int base, int total)
{
    return (int)((double)d / (double)base * total);
}

static __forceinline void show_476760(Rank_80fb00 *e, unsigned int pos, int score)
{
    FUN_4765f0(e->b70, e->b76, e->b72, e->b73, pos, score, e->f98, (int)e->f78, 0);
    e->shown = 1;
}

// NONMATCHING: first draft
void FUN_476760(Car_476760 *me)
{
    if (!(me->f25c & 0x110) || !me->f5c || !FUN_44b7b0(0))
        return;
    unsigned int mine = pos_476760(me);
    int total = FUN_4505d0();
    int i;
    for (i = 8; i < g_680ad4 + 8; i++)
    {
        if ((g_79fb48[i] & 3) != 2)
            continue;
        Car_476760 *c = g_799b38_r[i].car;
        if (c == me)
            continue;
        unsigned int pos = pos_476760(c);
        if (pos < mine)
            continue;
        int lead = lead_476760(pos - mine, mine, total);
        if (me->flags & 1)
            FUN_4765f0((unsigned char)g_80fb04, me->bc35, me->b11, me->b12, pos, total - lead, FUN_495800(), (int)g_7c23e0, 1);
        else
        {
            show_476760((Rank_80fb00 *)FUN_476380(c->key), pos, total - lead);
            ((Car_476740 *)c)->FUN_476740();
        }
    }
    int k;
    for (k = 0; k < g_80fb04; k++)
    {
        Rank_80fb00 *e = &g_80fb00[k];
        unsigned int pos = ghost_476760(e);
        if (pos < mine)
            continue;
        show_476760(e, pos, total - lead_476760(pos - mine, mine, total));
    }
    if (me->flags & 1)
        FUN_4765f0((unsigned char)g_80fb04, me->bc35, me->b11, me->b12, mine, total, FUN_495800(), (int)g_7c23e0, 1);
    else
    {
        show_476760((Rank_80fb00 *)FUN_476380(me->key), mine, total);
        if (!(me->fc5c & 1))
        {
            me->fb64 = 0x3c;
            me->fc5c |= 1;
        }
    }
    if (me->flags & 1)
    {
        for (i = 8; i < g_680ad4 + 8; i++)
        {
            if ((g_79fb48[i] & 3) != 2)
                continue;
            Car_476760 *c = g_799b38_r[i].car;
            if (c == me)
                continue;
            unsigned int pos = pos_476760(c);
            if (pos > mine)
                continue;
            Rank_80fb00 *e = (Rank_80fb00 *)FUN_476380(c->key);
            show_476760(e, pos, total + lead_476760(mine - pos, mine, total));
            if (!(c->fc5c & 1))
            {
                c->fb64 = 0x3c;
                c->fc5c |= 1;
            }
        }
        for (k = 0; k < g_80fb04; k++)
        {
            Rank_80fb00 *e = &g_80fb00[k];
            unsigned int pos = ghost_476760(e);
            if (pos > mine)
                continue;
            show_476760(e, pos, total + lead_476760(mine - pos, mine, total));
        }
        FUN_4b0330();
    }
    FUN_476680();
}
KEEP_FUNCTION(FUN_476760)
