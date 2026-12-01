#include "matching.h"

struct Obj_48ee60
{
    char pad[0x4c];
    char active;

    void FUN_48ee60();
};

void Obj_48ee60::FUN_48ee60()
{
    active = 0;
}

KEEP_METHOD(void, Obj_48ee60, FUN_48ee60, ())

extern char g_836ce8;

void FUN_49a050()
{
    g_836ce8 = 0;
}

KEEP_FUNCTION(FUN_49a050)

struct Obj_7f9460
{
    void FUN_4829d0();
};

extern Obj_7f9460 g_7f9460;

void FUN_46c240()
{
    g_7f9460.FUN_4829d0();
}

KEEP_FUNCTION(FUN_46c240)

extern char g_5c51f0[];
extern char g_8421b0[];
extern int g_686298[];
extern int g_8421d0;
extern int g_8421cc;
int FUN_4f12a0(void *, void *, int, int);
int FUN_4f1a90(int, void *);
int FUN_4f1ba0(int, void *);

bool FUN_4b02d0(int i)
{
    if (FUN_4f12a0(g_5c51f0, g_8421b0, 1, 0))
    {
        g_8421d0 = FUN_4f1a90(g_686298[i], g_8421b0);
        if (g_8421d0)
            g_8421cc = FUN_4f1ba0(g_686298[i], g_8421b0);
        return true;
    }
    return false;
}

KEEP_FUNCTION(FUN_4b02d0)

struct Event_4b69c0
{
    unsigned int flags;
    int pad4;
    int kind;
    char padc[0xc];
    int value;
    char pad1c[8];
};

struct Task_4b6a30
{
    unsigned int flags;
    char pad[0x1c];
    int f20;
    int pad24;
    void (*callback)(Task_4b6a30 *);
    char pad2c[0x68 - 0x2c];
    int count;
    int pad6c;
    Event_4b69c0 *events;
};

void FUN_409f30();
void FUN_40a010();
void FUN_4b5750(Task_4b6a30 *, int);
extern int g_84281c;

void FUN_4b69c0(Task_4b6a30 *t)
{
    for (int i = 0; i < t->count; i++)
    {
        Event_4b69c0 *e = &t->events[i];
        if (!(e->flags & 1))
            continue;
        if (t->f20 == 0 && (e->flags & 0x400))
            continue;
        if (t->f20 != 0 && !(e->flags & 0x400))
            continue;
        switch (e->kind)
        {
        case 1:
            FUN_4b5750(t, e->value);
            break;
        case 2:
            continue;
        case 8:
            g_84281c = i;
            break;
        }
    }
}

void FUN_4b6a30(Task_4b6a30 *t)
{
    void (*cb)(Task_4b6a30 *) = t->callback;
    if (t->flags & 1)
    {
        FUN_409f30();
        t->f20 = 0;
        FUN_4b69c0(t);
        if (cb)
            cb(t);
        FUN_40a010();
    }
}

KEEP_FUNCTION(FUN_4b6a30)

struct Slot_80fb1c
{
    char pad[0x10];
    int index;
};

struct Car_80fb00
{
    char pad[0x4c];
    int id;
    char pad2[0x50];
};

struct Entry_799b38
{
    int value;
    char pad[0x38];
};

extern int g_80fb2c;
extern Car_80fb00 *g_80fb00;
extern Slot_80fb1c *g_80fb1c;
extern int g_799d18;
extern Entry_799b38 g_799b38[];

int FUN_477390()
{
    int r = 0;
    for (int i = 0; i < g_80fb2c; i++)
    {
        int k = g_80fb1c[i].index;
        if (k < 0)
        {
            r = g_799d18;
            break;
        }
        Car_80fb00 *c = &g_80fb00[k];
        if (c->id >= 0)
        {
            r = g_799b38[c->id].value;
            break;
        }
    }
    return r;
}

KEEP_FUNCTION(FUN_477390)

struct Timer_7f1998
{
    int id;
    unsigned int delay;
    int pad;
};

extern int g_7f1c64;
extern int g_7f1994;
extern int g_7f8b40;
extern Timer_7f1998 g_7f1998[];
double FUN_4af500();
void FUN_424940(int);

void FUN_45bcd0()
{
    if (g_7f1c64 != g_7f1994)
    {
        int t = (int)FUN_4af500();
        if ((unsigned int)(t - g_7f8b40) > g_7f1998[g_7f1c64].delay)
        {
            g_7f8b40 = t;
            g_7f1c64 = (g_7f1c64 + 1) & 7;
            Timer_7f1998 *p = &g_7f1998[g_7f1c64];
            if (p->id != -1)
                FUN_424940(p->id);
        }
    }
}

KEEP_FUNCTION(FUN_45bcd0)

extern int g_842854;
extern int g_5c6b68[];
int FUN_43f910();
unsigned int FUN_455c20();
int FUN_428320(int, int, int);
void FUN_4285a0(int);
void FUN_43fa90();
int FUN_47f110();
void FUN_43f900(int);

void FUN_4b6e80(int)
{
    int t = FUN_43f910();
    if (t == 0x708)
    {
        unsigned int k = FUN_455c20();
        if (k > 1)
            g_842854 = FUN_428320(g_5c6b68[k], 9, 2);
    }
    else if (t == 300)
        FUN_4285a0(g_842854);
    FUN_43fa90();
    if (!FUN_47f110())
        FUN_43f900(0);
}

KEEP_FUNCTION(FUN_4b6e80)
