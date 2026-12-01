// Sprite bank loading, one bank per call.
#include "matching.h"

struct Entry_429870
{
    int a;
    int b;
    int res;
};
extern Entry_429870 g_9565b0_e[];
extern int *g_956938_p[];
extern int g_956a68[];
extern int g_956a64;
extern const char *g_755860[];
extern void *g_9565ac;

struct Item_429b00
{
    int flags;
    char pad4[0x10];
};

struct Rec_429b00
{
    char pad0[0xc];
    int count;
    Item_429b00 *items;
    char pad14[4];
};

struct Bank_429b00
{
    char pad0[8];
    int count;
    Rec_429b00 *recs;
};

int FUN_44f880(void *);
void FUN_44fc60_p(void *, int **, int *, int *);
void *FUN_44fd80_p(const char *, int);
void FUN_48bdd0(int, int *);

void FUN_429b00(Bank_429b00 *b, int id)
{
    for (int i = 0; i < b->count; i++)
    {
        Rec_429b00 *r = &b->recs[i];
        for (int j = 0; j < r->count; j++)
            r->items[j].flags |= id << 16;
    }
}

void FUN_429ac0(int i)
{
    int *base = g_956938_p[i];
    for (int *p = base; *p; p++)
    {
        *p += (int)base;
        FUN_48bdd0(*p, base);
        FUN_429b00((Bank_429b00 *)*p, i + 0x20);
    }
}

// NONMATCHING: EXE keeps the bank index in edi and the entry in esi (swapped)
int FUN_429870(int id)
{
    Entry_429870 *e;
    int ret;
    id -= 0x20;
    e = &g_9565b0_e[id];
    ret = 1;
    switch (e->b)
    {
    case 1:
        if (!FUN_44f880(g_9565ac))
            break;
        FUN_44fc60_p(g_9565ac, &g_956938_p[id], &g_956a64, &e->res);
        FUN_429ac0(id);
    done:
        g_9565ac = 0;
        e->a = 2;
        e->b = 2;
        ret = 0;
        break;
    case 0:
        if (g_755860[id])
        {
            g_9565ac = FUN_44fd80_p(g_755860[id], g_956a68[id]);
            e->b = ret;
            break;
        }
        goto done;
    default:
        ret = 0;
    }
    return ret;
}

int FUN_429960()
{
    int id;
    for (id = 0x20; id < 0x4b; id++)
    {
        if (g_9565b0_e[id - 0x20].b != 2)
        {
            FUN_429870(id);
            break;
        }
    }
    return id != 0x4b;
}
KEEP_FUNCTION(FUN_429960)
