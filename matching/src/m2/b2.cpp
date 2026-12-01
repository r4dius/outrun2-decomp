#include "matching.h"
#include <string.h>

struct Item_48dc60
{
    char pad[4];
    int enabled;
    int visible;
    char pad2[0x5d0];
    Item_48dc60 *next;
};

void FUN_4249f0(int);

struct List_48dc60
{
    int current;
    int count;
    Item_48dc60 *head;

    Item_48dc60 *At(int index)
    {
        int i = 0;
        for (Item_48dc60 *it = head; it; it = it->next)
        {
            if (i == index)
                return it;
            i++;
        }
        return 0;
    }

    void FUN_48dc60(int notify);
    void FUN_48dcc0(int index);
    void FUN_48dd20(int index);
    void FUN_48e2b0();
};

void List_48dc60::FUN_48dc60(int notify)
{
    do
    {
        if (++current >= count)
            current = 0;
    } while (!At(current)->visible);
    if (notify)
        FUN_4249f0(1);
}

void List_48dc60::FUN_48dcc0(int index)
{
    At(index)->visible = 0;
    if (index == current && ++index < count && At(index)->visible)
        current++;
}

void List_48dc60::FUN_48dd20(int index)
{
    FUN_48dcc0(index);
    At(index)->enabled = 0;
}

void List_48dc60::FUN_48e2b0()
{
    for (int i = 0; i < count; i++)
    {
        if (At(i)->enabled && At(i)->visible)
        {
            current = i;
            return;
        }
    }
}

KEEP_METHOD(void, List_48dc60, FUN_48dc60, (int))
KEEP_METHOD(void, List_48dc60, FUN_48dcc0, (int))
KEEP_METHOD(void, List_48dc60, FUN_48dd20, (int))
KEEP_METHOD(void, List_48dc60, FUN_48e2b0, ())

struct Obj_98a708
{
    void FUN_435ff0();
};

extern Obj_98a708 g_98a708;

struct Slot_4940d0
{
    int id;
    char pad[0x18];
    int a;
    int b;
    char pad2[0x1c];
};

struct Flag_4940d0
{
    int a;
    int b;
    char on;
    char pad[3];
    int c;
    int d;
};

struct Mgr_4940d0
{
    char pad0[0x14];
    Slot_4940d0 slots[15];
    char pad1[0x13d1c - 0x3d4];
    int f13d1c;
    int f13d20;
    int f13d24;
    char pad2[0x13d34 - 0x13d28];
    char b13d34;
    char pad3[0x1d9f4 - 0x13d35];
    Flag_4940d0 flags[15];
    int f1db20;

    void FUN_4940d0();
    void FUN_493de0(int a, int b, int c, int d);
};

void Mgr_4940d0::FUN_4940d0()
{
    g_98a708.FUN_435ff0();
    f13d20 = f13d1c;
    f13d1c = 0;
    f13d24 = 0;
    f1db20 = 0;
    b13d34 = 0;
    for (int i = 0; i < 15; i++)
    {
        flags[i].a = 0;
        flags[i].b = 0;
        flags[i].on = 1;
        slots[i].id = -1;
        slots[i].a = 0;
        slots[i].b = 0;
    }
}

KEEP_METHOD(void, Mgr_4940d0, FUN_4940d0, ())

void Mgr_4940d0::FUN_493de0(int a, int b, int c, int d)
{
    if (f1db20 <= 15)
    {
        flags[f1db20].a = a;
        flags[f1db20].b = b;
        flags[f1db20].on = 0;
        flags[f1db20].c = c;
        flags[f1db20].d = d;
        f1db20++;
    }
}

KEEP_METHOD(void, Mgr_4940d0, FUN_493de0, (int, int, int, int))

struct Key_836370
{
    int key;
    int pad;
};

struct Rec_4958c0
{
    int key;
    int sub;
    char pad[0x3c];
};

extern Key_836370 *g_836370;
extern char g_836350[];
extern char g_5c1d6c[];
Rec_4958c0 *FUN_4f1a90(void *, void *);
unsigned int FUN_4f1ba0(void *, void *);

Rec_4958c0 *FUN_4958c0(int index, int sub)
{
    int key = g_836370[index].key;
    Rec_4958c0 *recs = FUN_4f1a90(g_5c1d6c, g_836350);
    unsigned int n = FUN_4f1ba0(g_5c1d6c, g_836350);
    for (unsigned int i = 0; i < n; i++)
    {
        if (recs[i].key == key && recs[i].sub == sub)
            return &recs[i];
    }
    return 0;
}

KEEP_FUNCTION(FUN_4958c0)

struct Sound_5b44ec
{
    unsigned short id;
    short pad;
};

extern Sound_5b44ec g_5b44ec[];
void FUN_4278c0(unsigned short);

struct Voice_481490
{
    char pad[0xec];
    int fec;
    int ff0;
    int kind;
    unsigned short playing[3];

    void FUN_481490();
};

void Voice_481490::FUN_481490()
{
    for (int i = 0; i < 3; i++)
    {
        if (!playing[i])
            break;
        FUN_4278c0(playing[i]);
        playing[i] = 0;
    }
    FUN_4278c0(g_5b44ec[kind].id);
    ff0 = 0;
    fec = 0;
}

KEEP_METHOD(void, Voice_481490, FUN_481490, ())

extern int g_82f328;
extern int g_82f2e8;
extern int g_82f2ec;
extern int g_82f274;
extern int g_82f284;
extern int g_82f294;
extern int g_82f2a4;
extern int g_82f2b4;
extern int g_82f2c4;
extern int g_82f2d4;
extern int g_82f2e4;
extern int g_82f374;
extern int g_82f228;
extern int g_82f258;
extern int g_82f344;
extern int g_82f2f4;
extern int g_82f5a0;
extern int g_82f240;
extern int g_82f5cc;

void FUN_4880c0()
{
    g_82f328 = 0;
    g_82f2e8 = 0;
    g_82f2ec = 0;
    g_82f274 = 0;
    g_82f284 = 0;
    g_82f294 = 0;
    g_82f2a4 = 0;
    g_82f2b4 = 0;
    g_82f2c4 = 0;
    g_82f2d4 = 0;
    g_82f2e4 = 0;
    g_82f374 = 0;
    g_82f228 = 0;
    g_82f258 = 0;
    g_82f344 = 0;
    g_82f2f4 = 0;
    g_82f5a0 = 0;
    g_82f240 = 0;
    g_82f5cc = 0;
}

KEEP_FUNCTION(FUN_4880c0)

struct Part_4b0390
{
    int id;
    char pad[0x24];
};

struct Rec_4b0390
{
    char pad[0x34];
    Part_4b0390 *parts;
    char pad2[0x14];
};

extern Rec_4b0390 *g_8421d0_recs;
extern unsigned int g_8421cc_count;
void FUN_477290(int, Rec_4b0390 *);
char *FUN_46c8a0(unsigned char);

void FUN_4b0390(int index)
{
    Rec_4b0390 *r = g_8421d0_recs;
    for (unsigned int i = 0; i < g_8421cc_count; i++, r++)
    {
        FUN_477290(index, r);
        Part_4b0390 *p = r->parts;
        if (p && p->id >= 0)
        {
            do
            {
                FUN_46c8a0(p->id)[index] = 1;
                p++;
            } while (p->id >= 0);
        }
    }
}

KEEP_FUNCTION(FUN_4b0390)

struct Node_46f920
{
    int seg;
    int pad;
    short pos;
};

unsigned short FUN_43d470(int);

int FUN_46f920(Node_46f920 *a, Node_46f920 *b)
{
    if (a->seg == b->seg)
        return a->pos - b->pos;
    int x = FUN_43d470(b->seg) + (a->pos - b->pos) + 1;
    int y = FUN_43d470(a->seg) + (b->pos - a->pos) + 1;
    if (x < y)
        return x;
    return -y;
}

KEEP_FUNCTION(FUN_46f920)

struct Car_46f730
{
    char pad[0x5c];
    int auto_gear;
    char pad2[0xc33 - 0x60];
    unsigned char gear_mask;
};

unsigned char FUN_46f730(Car_46f730 *car, unsigned char gear)
{
    if (car->auto_gear)
        return gear;
    unsigned char mask = car->gear_mask;
    if (mask & (1 << (5 - gear)))
    {
        if (gear < 2)
        {
            do
                gear++;
            while (mask & (1 << (5 - gear)));
        }
        else if (gear > 3)
        {
            do
                gear--;
            while (mask & (1 << (5 - gear)));
        }
    }
    return gear;
}

KEEP_FUNCTION(FUN_46f730)

struct Player_46c9d0
{
    int id;
    char pad[0xdc4];
    char cdc8;
    char cdc9;
};

struct Entry_46c9d0
{
    Player_46c9d0 *player;
    char pad[0x38];
};

extern int g_680ad4;
extern Entry_46c9d0 g_799b38_entries[];
extern int g_802e10[];
extern char g_80373a;
extern char g_800d4d;
void FUN_46c950();
void FUN_46c8d0();
char FUN_456d60();

void FUN_46c9d0()
{
    for (int i = g_680ad4; i < 24; i++)
    {
        Player_46c9d0 *p = g_799b38_entries[i + 8].player;
        p->id = i + 8;
        p->cdc8 = 7;
        p->cdc9 = 7;
    }
    memset(g_802e10, 0, 0x900);
    FUN_46c950();
    FUN_46c8d0();
    char r = FUN_456d60();
    g_80373a = r;
    g_800d4d = r;
}

KEEP_FUNCTION(FUN_46c9d0)

struct Ghost_47fc50
{
    int magic;
    char pad[0x20];
    short version;
    char pad2[5];
    char tag[4];
};

struct Tag_47fc50
{
    char text[5];
};

extern char *g_813740;
extern Tag_47fc50 g_5b4490_noName;

// NONMATCHING: 3052 places the failure block last and copies the tag through ecx.
void FUN_47fc50(int course, int slot, Tag_47fc50 *out)
{
    if (!g_813740)
    {
        out->text[0] = 0;
        return;
    }
    Ghost_47fc50 *g = (Ghost_47fc50 *)(g_813740 + (slot + course * 2) * 0xfd4);
    if (g && g->magic == 0x544f4851 && g->version == 0x132)
    {
        if (!g->tag[0])
        {
            *out = g_5b4490_noName;
            return;
        }
        *(int *)out->text = *(int *)g->tag;
        out->text[4] = 0;
        return;
    }
    out->text[0] = 0;
}

KEEP_FUNCTION(FUN_47fc50)

int FUN_43f910();
int FUN_4536f0(int);
int FUN_453780(int);
void FUN_43f920(int);
int FUN_43fa90();
void FUN_43f8c0(int);
int FUN_43f980();
void FUN_43f990(int);

void FUN_49a480()
{
    if (FUN_43f910() <= 0x1a4 && (FUN_4536f0(0xc0) || FUN_453780(1) || FUN_453780(2)))
        FUN_43f920(0x3c);
    if (FUN_43fa90())
        FUN_43f8c0(0x19);
    if (FUN_43f980())
        FUN_43f990(0x1d);
}

KEEP_FUNCTION(FUN_49a480)

extern int g_836848;
extern int g_8367a0;
extern int g_8367a4;
void FUN_4527f0();
int FUN_42df90();
int FUN_4299a0();
void FUN_4285a0(int);
void FUN_4524e0();

void FUN_49a710()
{
    if (g_836848)
    {
        if (--g_836848 == 0)
            FUN_4527f0();
        return;
    }
    if (FUN_42df90() && FUN_4299a0())
    {
        if (g_8367a0 != -1)
        {
            FUN_4285a0(g_8367a0);
            g_8367a0 = -1;
        }
        if (g_8367a4 != -1)
        {
            FUN_4285a0(g_8367a4);
            g_8367a4 = -1;
        }
        FUN_4524e0();
    }
}

KEEP_FUNCTION(FUN_49a710)

extern int g_6847b0;
extern int g_6847a8[];
extern int g_842100;
void FUN_4289b0(int, int, int, int);
int FUN_428320(int, int, int);

void FUN_4af160()
{
    int t = 900 - FUN_43f910();
    if (g_6847b0 > t)
        FUN_4289b0(g_6847a8[g_842100], 1, 0, 0);
    else if (g_6847b0 == t)
        FUN_428320(g_6847a8[g_842100], 1, 1);
    else if (t == 0xf0)
        FUN_428320(0x220002, 1, 1);
}

KEEP_FUNCTION(FUN_4af160)

char FUN_46d110(float x)
{
    if (x <= 4.0f)
        return 6;
    if (x <= 6.4f)
        return 5;
    if (x <= 8.8f)
        return 4;
    if (x <= 11.2f)
        return 3;
    if (x <= 13.6f)
        return 2;
    if (x <= 16.0f)
        return 1;
    return 0;
}

KEEP_FUNCTION(FUN_46d110)
