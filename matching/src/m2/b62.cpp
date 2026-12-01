#include "matching.h"

struct Mesh_44b820
{
    char pad0[0x7e];
    unsigned short len;
};

struct Seg_44b820
{
    char pad0[0x14];
    Mesh_44b820 *a;
    Mesh_44b820 *b;
    char pad1c[0x24 - 0x1c];
    int left;
    int right;
    int next;
    int alt;
    char pad34[0x78 - 0x34];
};

extern Seg_44b820 g_7d30a8;
extern Seg_44b820 *g_7d33bc;

// NONMATCHING: 3052 loads the unsigned short fields with 16-bit moves (EXE: movzx then 16-bit add)
int FUN_44b820(int n)
{
    Seg_44b820 *s = &g_7d30a8;
    int sum = 0;
    if (n > 0)
    {
        return ((unsigned short)(s->a->len + s->b->len) + 2) * n;
    }
    for (;;)
    {
        sum += (unsigned short)(s->a->len + 1);
        if (s->next == -1 && s->alt == -1)
            return sum;
        sum += (unsigned short)(s->b->len + 1);
        if (s->next != -1)
            s = &g_7d33bc[s->left];
        else
            s = &g_7d33bc[s->right];
    }
}

KEEP_FUNCTION(FUN_44b820)

void FUN_409f30();
void FUN_4044e0(int);
int FUN_452340();
void FUN_405360(int, int, int, int, int, int);
void FUN_40a010();

void FUN_44b890()
{
    FUN_409f30();
    FUN_4044e0(6);
    FUN_405360(FUN_452340(), 0, 0, 0, -1, 0);
    FUN_4044e0(7);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_44b890)

struct Spot_477f60
{
    int block;
    int kind;
    short line;
    signed char side;
    char padb;
    int fc;
};

struct Car_477f60
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    char course;
    char gear;
    char pad13[0x5c - 0x13];
    Spot_477f60 spot;
    char pad6c[0x324 - 0x6c];
    int state;
    char pad328[0xb64 - 0x328];
    short wb64;
    char padb66[0xc5c - 0xb66];
    unsigned int fc5c;
};

struct Slot_477f60
{
    Car_477f60 *car;
    char pad4[0x3c - 4];
};

extern Slot_477f60 g_799d18_s477[];
extern unsigned char g_79fb50[];
extern int g_80fb14;
extern int g_7f9600;
extern char g_800d41;
extern char g_800d4c;
unsigned short FUN_43d470(int);
int FUN_45c440();
int FUN_46f990(Spot_477f60 *, Spot_477f60 *);

void FUN_477f60(Spot_477f60 *spot)
{
    int lines = FUN_43d470(spot->block);
    Slot_477f60 *slot = g_799d18_s477;
    for (int i = 0; i < 0x18; slot++, i++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        Car_477f60 *c = slot->car;
        if (c->flags & 0x41)
            continue;
        if (c->state == 6)
            continue;
        int hi;
        int lo;
        if (c->fc5c & 0x40000)
        {
            hi = 9999;
            lo = -2;
        }
        else if (c->flags & 0x20)
        {
            if (g_80fb14)
            {
                hi = 0x46;
                lo = -15;
            }
            else
            {
                hi = 0x3c;
                lo = -4;
            }
        }
        else
        {
            hi = 0x3c;
            lo = -2;
        }
        if (FUN_45c440() == 9 || g_7f9600)
            lo = -10;
        int d = FUN_46f990(&c->spot, spot);
        if (d >= lo && d <= hi)
        {
            if (!spot->block)
                continue;
            if (spot->fc != c->spot.fc)
                continue;
            short line = spot->line;
            if (line <= 0x3c)
                continue;
            if (line >= lines - 0x32)
                continue;
            if (!(spot->kind == 0x64 && c->spot.kind == 0x65) && !(spot->kind == 0x65 && c->spot.kind == 0x64))
                continue;
        }
        c->fc5c |= 1;
        c->wb64 = 0;
        if ((c->flags & 0x20) && d > 0x3c)
        {
            g_800d41 = c->course;
            g_800d4c = c->gear;
        }
    }
}

extern int g_780258;
extern int g_78026c;
extern int g_64e08c;
char FUN_4962a0();
void FUN_46ca60(Spot_477f60 *);
void FUN_478340();
void FUN_46cc10();
void FUN_46d250();
void FUN_46db60();
char FUN_4957f0();
int FUN_496390();
int FUN_4efb90(Spot_477f60 *);
char FUN_478b90(Car_477f60 *);
void FUN_4787e0(Car_477f60 *, int);

void FUN_479080(Car_477f60 *car)
{
    if (!g_780258)
        return;
    if (FUN_4962a0())
        return;
    if (g_780258 == 7 || g_780258 == 8)
        return;
    if (g_78026c == 0x13 || g_78026c == 3)
        return;
    Spot_477f60 *spot = &car->spot;
    FUN_477f60(spot);
    FUN_46ca60(spot);
    FUN_478340();
    FUN_46cc10();
    if (g_780258 == 2)
    {
        FUN_46d250();
        FUN_46db60();
    }
    if (FUN_4957f0() && !FUN_496390())
        return;
    if (!g_64e08c)
        return;
    int x = FUN_4efb90(spot);
    if (!FUN_478b90(car))
        FUN_4787e0(car, x);
}

extern Car_477f60 *g_799d18_c479;
extern int g_804350;
void FUN_47eb20();
void FUN_4780d0();
void FUN_46cba0();
int FUN_455670();
int FUN_4503c0();
void FUN_478ff0();
void FUN_4551e0();
extern signed char g_804348;

void FUN_479130(Car_477f60 *car)
{
    FUN_4780d0();
    FUN_46cba0();
    FUN_46cc10();
    if (g_78026c != 0x10 || FUN_455670())
    {
        FUN_4551e0();
        return;
    }
    if (FUN_4503c0() != 8)
        g_804348 = 4;
    else if (g_804348 > 0)
        g_804348--;
    else if (!FUN_478b90(car))
        FUN_4787e0(car, FUN_4efb90(&car->spot));
    FUN_478ff0();
    FUN_4551e0();
}

int FUN_4963b0();
void FUN_4f9ea0();
void FUN_4f9450();
void FUN_46dd00();

void FUN_47eba0()
{
    FUN_47eb20();
    Car_477f60 *car = g_799d18_c479;
    if (g_780258 != 4)
        FUN_479080(car);
    else
        FUN_479130(car);
    if (g_780258 == 4)
    {
        if (FUN_4963b0())
            FUN_4f9ea0();
    }
    else
        FUN_4f9450();
    FUN_46dd00();
    g_804350++;
}

KEEP_FUNCTION(FUN_47eba0)
