// Game functions from 0x4b99e0 upwards (sixty-third batch).
#include "matching.h"

int FUN_448cd0(const char *);
extern char g_5e64d4[];
extern char g_5e64e8[];
extern char g_5e64fc[];
extern char g_5e650c[];
extern char g_5e651c[];
extern char g_5e652c[];
extern char g_5e653c[];
extern char g_5e654c[];

struct Hook_513ba0
{
    char pad0[0x58];
    int textA;
    int textB;

    void FUN_513ba0(int);
};

void Hook_513ba0::FUN_513ba0(int key)
{
    switch (key)
    {
    case 11:
        textA = 0xbe0016;
        textB = 0xbe0018;
        break;
    case 17:
        textA = 0x1eb0017;
        textB = 0x1eb0019;
        break;
    case 18:
        textA = 0x1ec001e;
        textB = 0x1ec0020;
        break;
    case 12:
        textA = FUN_448cd0(g_5e654c);
        textB = FUN_448cd0(g_5e653c);
        break;
    case 9:
        textA = 0xbf001b;
        textB = 0xbf001d;
        break;
    case 10:
        textA = FUN_448cd0(g_5e652c);
        textB = FUN_448cd0(g_5e651c);
        break;
    case 5:
        textA = 0xc40020;
        textB = 0xc40022;
        break;
    case 6:
        textA = 0xca0021;
        textB = 0xca0023;
        break;
    case 19:
        textA = 0x1ed001e;
        textB = 0x1ed001f;
        break;
    case 7:
        textA = FUN_448cd0(g_5e650c);
        textB = FUN_448cd0(g_5e64fc);
        break;
    case 8:
        textA = FUN_448cd0(g_5e64e8);
        textB = FUN_448cd0(g_5e64d4);
        break;
    default:
        textA = -1;
        textB = -1;
        break;
    }
}
KEEP_METHOD(void, Hook_513ba0, FUN_513ba0, (int))

struct Info_m3bk
{
    int id;
    int mode;
};

struct Ent_m3bk
{
    char pad0[8];
    int kind;
    char padc[0x4c];
    Info_m3bk *info;
};

struct Car_m3bk
{
    char pad0[4];
    unsigned char flags;
    char pad5[0xf];
    char pos[0x50];
    short lap;
    char pad66[0x2c8 - 0x66];
    float speed;
    char pad2cc[0xb66 - 0x2cc];
    short hits;
    char pad68[4];
    char out;
};

struct Obj_m3bk
{
    char pad0[0x80];
    Ent_m3bk *ent;
    char pad84[0x7660 - 0x84];
    Car_m3bk *car;
};

struct Slot_m3bk_799d18
{
    Car_m3bk *car;
    char pad4[0x38];
};
extern Slot_m3bk_799d18 g_799d18[];
extern unsigned char g_79fb50[];
void FUN_4295d0(int, void *, int, int, float, float, int, int, int);

struct Hook_510a10
{
    int f0;
    Obj_m3bk *obj;
    int id;
    char padc[0xc];
    int limit;

    void FUN_49a650();
    void FUN_510a10();
};

void Hook_510a10::FUN_510a10()
{
    Ent_m3bk *e;
    Car_m3bk *me;
    int i;
    FUN_49a650();
    e = obj->ent;
    if (!e)
        return;
    if (!e->info)
        return;
    if (!obj->car)
        return;
    if (e->info->id != id)
        return;
    if (e->kind != 4)
        return;
    if (e->info->mode != 1)
        return;
    me = g_799d18[0].car;
    Slot_m3bk_799d18 *s = &g_799d18[1];
    for (i = 1; i < 24; s++, i++)
    {
        if ((g_79fb50[i] & 3) == 2)
        {
            Car_m3bk *c = s->car;
            if (!(c->flags & 1) && !c->out && c->speed == 0.0f && c->lap - me->lap < 10)
            {
                float a;
                if (c->hits <= 25)
                    a = 1.68f;
                else
                    a = 1.68f - (float)(c->hits - 25) * 0.2f;
                FUN_4295d0(0x2c00e5, c->pos, -1, c->hits, a, -0.02f, 0, 0, 0);
                c->hits++;
                if (c->hits >= limit)
                    c->hits = limit - 1;
            }
        }
    }
}
KEEP_METHOD(void, Hook_510a10, FUN_510a10, ())
