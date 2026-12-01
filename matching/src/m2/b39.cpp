#include "matching.h"

extern int g_6a4e2c[];

int FUN_44b750(int i)
{
    g_6a4e2c[i] = (unsigned short)((unsigned short)g_6a4e2c[i] * 0x5e5 + 0x29);
    return g_6a4e2c[i];
}

KEEP_FUNCTION(FUN_44b750)

struct Save_63960c
{
    char pad[0x30];
    unsigned short data[0x4a];
    unsigned short sum;
};

extern Save_63960c *g_63960c;
extern char g_5a7b18[];
unsigned int FUN_47f110();
void FUN_4021b0(char *);
unsigned int __fastcall FUN_452be0(unsigned short *p, unsigned int len);

void FUN_453330()
{
    if (!FUN_47f110())
        return;
    FUN_4021b0(g_5a7b18);
    Save_63960c *s = g_63960c;
    s->sum = 0;
    s->sum = FUN_452be0(s->data, 0x98);
}

KEEP_FUNCTION(FUN_453330)

struct Car_45b520
{
    char pad[0x1c4];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    int kmh;
    char pad1f8[0x324 - 0x1f8];
    int kind;
    char pad328[0xb58 - 0x328];
    int anim;
};

struct Entry_45b520
{
    Car_45b520 *car;
    char pad[0x38];
};

extern Entry_45b520 g_799d18_e45b520[];
extern unsigned char g_79fb51[];
extern int g_7f8a50;
extern int g_7f250c;
extern float g_5afd28;
extern float g_5a460c;

void FUN_45b520()
{
    Car_45b520 *me = g_799d18_e45b520[0].car;
    g_7f8a50 = 1;
    g_7f250c = 1;
    Entry_45b520 *e = &g_799d18_e45b520[1];
    for (int i = 0; i < 24; e++, i++)
    {
        if ((g_79fb51[i] & 3) != 2)
            continue;
        Car_45b520 *c = e->car;
        if (c->kind != 6)
            continue;
        float s = me->speed;
        float lo = g_5afd28;
        c->speed = s;
        if (lo > s)
            c->speed = lo;
        c->kmh = (int)((double)c->speed * g_5a460c);
        c->anim = 0;
    }
}

KEEP_FUNCTION(FUN_45b520)

struct Item_459bb0
{
    unsigned short id;
    short pad2;
    int pad4;
    int kind;
};

struct Entry_459bb0
{
    unsigned int head;
    Item_459bb0 *item;
    int id;
    char padc[0x28 - 0xc];
    unsigned int stamp;
    char pad2c[0x58 - 0x2c];
    int time;
    char pad5c[0x6c - 0x5c];
};

struct Bank_459bb0
{
    Entry_459bb0 e[8];

    unsigned int FUN_459bb0();
};

extern int g_7f1938;
char FUN_4f53b0();

unsigned int Bank_459bb0::FUN_459bb0()
{
    unsigned int oldest = g_7f1938;
    for (unsigned int i = 0; i < e[0].head; i++)
    {
        int age = g_7f1938 - e[i].time;
        if (!FUN_4f53b0())
            age = 0;
        if (e[i].item->id == e[i].id && (e[i].item->kind == 3 || e[i].item->kind == 4) && age < 255 && e[i].stamp < oldest)
            oldest = e[i].stamp;
    }
    return oldest;
}

KEEP_METHOD(unsigned int, Bank_459bb0, FUN_459bb0, ())

struct Car_4722c0
{
    int pad0;
    unsigned char flags;
    char pad5[0x260 - 5];
    unsigned short rank;
};

struct Entry_4722c0
{
    Car_4722c0 *car;
    char pad[0x38];
};

extern int g_680ad4;
extern unsigned char g_79fb50_t[];
extern Entry_4722c0 g_799d18_e4722c0[];

// NONMATCHING: the EXE tests the count before saving esi/edi
Car_4722c0 *FUN_4722c0()
{
    Car_4722c0 *best = g_799d18_e4722c0[0].car;
    unsigned short low = 0x7fff;
    Entry_4722c0 *e;
    int i;
    for (i = 0, e = g_799d18_e4722c0; i < g_680ad4; i++, e++)
    {
        if ((g_79fb50_t[i] & 3) != 2)
            continue;
        Car_4722c0 *c = e->car;
        if ((c->flags & 1) && c->rank < low)
        {
            best = c;
            low = c->rank;
        }
    }
    return best;
}

KEEP_FUNCTION(FUN_4722c0)
