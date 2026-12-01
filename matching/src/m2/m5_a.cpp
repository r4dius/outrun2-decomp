// Game functions from 0x482f20 upwards (first batch).
#include "matching.h"

struct Obj_4964b0
{
    char pad0[0x30];
    char f30;
};
extern Obj_4964b0 *g_83637c;

char FUN_4964b0()
{
    if (g_83637c)
        return g_83637c->f30;
    return 0;
}
KEEP_FUNCTION(FUN_4964b0)

void FUN_495b90();

void FUN_4964c0()
{
    FUN_495b90();
}
KEEP_FUNCTION(FUN_4964c0)

extern char g_842198;
extern char g_842199;

char FUN_4afea0(char v)
{
    char old = g_842198;
    g_842198 = v;
    return old;
}
KEEP_FUNCTION(FUN_4afea0)

void FUN_4afeb0()
{
    g_842198 = 0;
    g_842199 = 0;
}
KEEP_FUNCTION(FUN_4afeb0)


extern char g_627c48[];

struct Obj_490670
{
    void *f0;
    char *f4;
    int f8;
    int fc;
    int f10;
    char f14[4];

    Obj_490670 *FUN_490670();
};

// NONMATCHING: 3052 loads the zero register before the 0xc store
Obj_490670 *Obj_490670::FUN_490670()
{
    f4 = f14;
    fc = 2;
    f8 = f10 = 0;
    f0 = g_627c48;
    return this;
}
KEEP_METHOD(Obj_490670 *, Obj_490670, FUN_490670, ())

extern int g_78026c;
int FUN_43f8e0();
void FUN_43f8c0(int);

void FUN_4af200(int)
{
    if (g_78026c != 8 && FUN_43f8e0())
        FUN_43f8c0(8);
}
KEEP_FUNCTION(FUN_4af200)

void FUN_42dfd0();
void FUN_429a10();
void FUN_4401d0(int);
extern int g_67ee4c;
extern int g_67ee50;

void FUN_4983d0()
{
    FUN_42dfd0();
    FUN_429a10();
    FUN_4401d0(0x199);
    g_67ee4c = -1;
    g_67ee50 = -1;
}
KEEP_FUNCTION(FUN_4983d0)

struct Rec_83db70
{
    char data[0xfd4];
};
extern Rec_83db70 g_83db70_recs[];

Rec_83db70 *FUN_49f830(int i)
{
    return &g_83db70_recs[i];
}
KEEP_FUNCTION(FUN_49f830)

void FUN_46bd30(int *);
void FUN_4ae5f0(int *);

void FUN_49f840(int *p)
{
    if (*p == 8)
        FUN_46bd30(p);
    else
        FUN_4ae5f0(p);
}
KEEP_FUNCTION(FUN_49f840)

extern unsigned char g_79fb4a;
void FUN_49a650();

void FUN_49f1b0()
{
    if (g_79fb4a & 3)
        FUN_49a650();
    FUN_4401d0(2);
    FUN_4401d0(3);
}
KEEP_FUNCTION(FUN_49f1b0)

void FUN_42deb0(int, int);

void FUN_49f1d0()
{
    FUN_42deb0(0x13, 9);
}
KEEP_FUNCTION(FUN_49f1d0)

struct Hdr_4904e0
{
    char pad0[0x58];
    unsigned short *keys;
    char pad5c[4];
    int count;
};
extern Hdr_4904e0 *g_7d68ac;

struct Ent_7d68e0
{
    unsigned short id;
    char pad2[0x12];
};
extern Ent_7d68e0 g_7d68e0_ents[];
extern int g_7d68a4;
extern int g_7d68a8;

bool FUN_4904e0()
{
    int i;
    for (i = 0; i < g_7d68ac->count; i++)
    {
        if ((unsigned short)(g_7d68e0_ents[i].id & 0xfffc) == *g_7d68ac->keys)
            return true;
    }
    g_7d68a8 = g_7d68a4;
    return false;
}
KEEP_FUNCTION(FUN_4904e0)
