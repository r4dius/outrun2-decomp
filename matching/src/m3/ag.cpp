// Game functions from 0x4b99e0 upwards (thirty-third batch).
#include "matching.h"

struct Seat_m3ag_7d68e0
{
    unsigned short id;
    short b;
    int c;
    int score;
    char ready;
    int given;
};
extern Seat_m3ag_7d68e0 g_7d68e0[];

struct Slot_m3ag
{
    char pad0[0x34];
    int points;
    char pad38[0x88 - 0x38];
};

struct Car_m3ag
{
    char pad0[0x20];
    Slot_m3ag slots[4];
};

struct Net_m3ag_7d68ac
{
    char pad0[0x60];
    int count;
    char busy;

    Car_m3ag *FUN_453e70(unsigned int);
};
extern Net_m3ag_7d68ac *g_7d68ac;
Net_m3ag_7d68ac **g_7d68ac_addr_ag = &g_7d68ac;
void *keep_m3_g_7d68ac = &g_7d68ac;

void FUN_4f4fc0(int idx, int score, char ready)
{
    Seat_m3ag_7d68e0 *s = &g_7d68e0[idx];
    Slot_m3ag *slots[6];
    int i;
    if (score == s->score && (s->ready || !ready))
        return;
    if (s->ready && !ready)
        return;
    s->score = score;
    if (ready)
        s->ready = 1;
    if (g_7d68ac->busy)
        return;
    for (i = 0; i < g_7d68ac->count; i++)
    {
        slots[i] = 0;
        Car_m3ag *car = g_7d68ac->FUN_453e70(g_7d68e0[i].id & 0xfffc);
        if (car && g_7d68e0[i].ready)
        {
            Slot_m3ag *slot = &car->slots[g_7d68e0[i].id & 3];
            slots[i] = slot;
            slot->points -= g_7d68e0[i].given;
        }
    }
    for (i = 0; i < g_7d68ac->count; i++)
    {
        if (slots[i])
        {
            g_7d68e0[i].given = g_7d68e0[i].score > 0 ? g_7d68e0[i].score : 0;
            slots[i]->points += g_7d68e0[i].given;
        }
    }
}
KEEP_FUNCTION(FUN_4f4fc0)

struct Icon_m3ag_5cae00
{
    int a;
    int b;
    int c;
};
extern Icon_m3ag_5cae00 g_5cae00[];

struct Sprite_m3ag_465860
{
    void FUN_4659f0();
    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
    char pad[0xa0];
};

struct Save_m3ag_7c23e0
{
    bool FUN_4474e0(int);
};
extern Save_m3ag_7c23e0 g_7c23e0_obj;

struct Rec_m3ag
{
    int course;
    char pad4[0x18];
};

struct Screen_4d4520
{
    char pad0[0x3c];
    Rec_m3ag recs[20];
    char pad[0x380 - 0x3c - 20 * 0x1c];
    int f380;
    char pad384[0xb38 - 0x384];
    int b38;
    Sprite_m3ag_465860 icon;
    char bdc;
    char padbdd[3];
    int be0;

    int FUN_4d4520();
};

int Screen_4d4520::FUN_4d4520()
{
    int anim;
    int id;
    icon.FUN_4659f0();
    if (!icon.FUN_4652e0() && !bdc)
        return 0;
    icon.FUN_465250();
    anim = -1;
    if (bdc)
    {
        id = 0;
        if (be0 != 0xcf)
        {
            if (be0 < 0)
                id = recs[f380].course;
            else
                id = f380 + be0;
        }
        if (g_7c23e0_obj.FUN_4474e0(id))
        {
            b38 = 1;
            anim = 0xb;
        }
        else
        {
            b38 = 0;
            anim = 8;
        }
    }
    else
    {
        switch (b38)
        {
        case 0:
            anim = 8;
            break;
        case 1:
            anim = 0xb;
            break;
        case 2:
            anim = 0xe;
            break;
        }
    }
    icon.FUN_465860(g_5cae00[anim].a, g_5cae00[anim].b, g_5cae00[anim].c, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    if (be0 != 0xcf)
        icon.FUN_465970();
    bdc = 0;
    return 0;
}
KEEP_METHOD(int, Screen_4d4520, FUN_4d4520, ())
