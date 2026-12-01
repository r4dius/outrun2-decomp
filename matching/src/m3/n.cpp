// Game functions from 0x4b99e0 upwards (fourteenth batch).
#include "matching.h"
#include <stdlib.h>

struct List_446120
{
    void FUN_446120(int *, int, int, int);
};

struct Pick_4461c0
{
    int FUN_4461c0();
};
extern int g_69bec0[];
extern int g_69bed0[];
extern int g_69bf70[];
extern int g_69bf90[];

struct Screen_4e6620
{
    char pad0[0x614];
    Pick_4461c0 pick;
    char pad615[0x628 - 0x615];
    List_446120 list;

    void fill(int *table, int count)
    {
        list.FUN_446120(table, count, 0, 10);
    }
    void FUN_4e6620();
};

// NONMATCHING: the EXE uses a jump table with a full call per case (ours merges the tail).
void Screen_4e6620::FUN_4e6620()
{
    switch (pick.FUN_4461c0())
    {
    case 1:
        fill(g_69bed0, 0x14);
        return;
    case 2:
        fill(g_69bf70, 4);
        return;
    case 3:
        fill(g_69bf90, 3);
        return;
    case 0:
    default:
        fill(g_69bec0, 2);
        return;
    }
}
KEEP_METHOD(void, Screen_4e6620, FUN_4e6620, ())

struct Sprite_m3n_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Wheel_48d970
{
    void FUN_48d970(void *, int, int, int, int, int, int, int);
    void FUN_48e250(float);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
};

struct Bar_446710
{
    void FUN_446710(int, int, int, int, int);
};
extern char g_5cae00[];

struct Screen_4d4c50
{
    char pad0[0x37c];
    int count;
    Wheel_48d970 wheel;
    char pad381[0x9d8 - 0x381];
    Bar_446710 bar;
    char pad9d9[0xb3c - 0x9d9];
    Sprite_m3n_465860 sprite;
    char padbdc[0xbe0 - 0xbdc];
    int offset;

    void FUN_4d4430();
    bool FUN_4d4c50();
};

bool Screen_4d4c50::FUN_4d4c50()
{
    int i;
    offset = 0xcf;
    sprite.FUN_465250();
    FUN_4d4430();
    wheel.FUN_48d970(g_5cae00, 1, 2, 1, 0, 0x60, 0, 0);
    wheel.FUN_48e250(19.0f);
    wheel.FUN_48e260(-180.0f, -50.0f);
    wheel.FUN_48e2a0(1);
    for (i = 0x28; i <= 0x2c; i++)
        wheel.FUN_48e390(i);
    bar.FUN_446710(0x44005e, 4, 0x14, 10, 1);
    count++;
    return true;
}
KEEP_METHOD(bool, Screen_4d4c50, FUN_4d4c50, ())

extern int g_844a00;
extern int g_844a04;
extern int g_8449fc;
void FUN_42e020(int, float, int);
void FUN_401000(int, int, int);
float FUN_427aa0(int);

void FUN_4bf970()
{
    if (g_844a00 == -1)
    {
        if (g_844a04 >= 20)
            return;
        FUN_42e020(0, 0.0f, 1);
        g_8449fc = g_844a00;
        g_844a04++;
        return;
    }
    if (g_8449fc == g_844a00)
        return;
    if (g_844a04 < 20)
    {
        FUN_42e020(0, 0.0f, 1);
        g_844a04++;
        return;
    }
    FUN_401000(0, g_844a00, 1);
    FUN_42e020(0, FUN_427aa0(g_844a00), 1);
    g_8449fc = g_844a00;
    g_844a04 = 0;
}
KEEP_FUNCTION(FUN_4bf970)

struct Iface_4c7410
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Part_m3n_48e440
{
    void FUN_48e440();
};

struct Row_m3n_4edc80
{
    void FUN_4edc80();
    char data[0x8c];
};

struct Screen_4c7410
{
    char pad0[0x38];
    Sprite_m3n_465860 sprite;
    char padd8[0x574 - 0xd8];
    Part_m3n_48e440 part;
    char pad575[0x9ec - 0x575];
    Sprite_m3n_465860 sprite2;
    char busy;
    char pada8d[0x173c - 0xa8d];
    Row_m3n_4edc80 rows[6];
    char pad[0x1a88 - 0x173c - 6 * 0x8c];
    Iface_4c7410 iface;

    void FUN_4ee380();
    void FUN_4c7360();
    void FUN_4c7410();
};

void Screen_4c7410::FUN_4c7410()
{
    Row_m3n_4edc80 *row;
    int n;
    sprite.FUN_465250();
    part.FUN_48e440();
    sprite2.FUN_465250();
    iface.v4();
    FUN_4ee380();
    FUN_4c7360();
    row = rows;
    for (n = 6; n; n--)
    {
        row->FUN_4edc80();
        row++;
    }
    sprite.FUN_465250();
    sprite.FUN_465860(0x440001, 0x74, 0x52, 1, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    sprite.FUN_465970();
    busy = 1;
}
KEEP_METHOD(void, Screen_4c7410, FUN_4c7410, ())

struct Screen_4c8660
{
    char pad0[0x38];
    Sprite_m3n_465860 sprite;
    char padd8[0x574 - 0xd8];
    Part_m3n_48e440 part;
    char pad575[0x9ec - 0x575];
    Sprite_m3n_465860 sprite2;
    char busy;
    char pada8d[0x173c - 0xa8d];
    Row_m3n_4edc80 rows[6];
    Iface_4c7410 iface;

    void FUN_4ee380();
    void FUN_4c7360();
    void FUN_4c8660();
};

void Screen_4c8660::FUN_4c8660()
{
    Row_m3n_4edc80 *row;
    int n;
    sprite.FUN_465250();
    part.FUN_48e440();
    sprite2.FUN_465250();
    iface.v4();
    FUN_4ee380();
    FUN_4c7360();
    row = rows;
    for (n = 6; n; n--)
    {
        row->FUN_4edc80();
        row++;
    }
    sprite.FUN_465250();
    sprite.FUN_465860(0x440001, 0x74, 0x52, 1, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    sprite.FUN_465970();
    busy = 1;
}
KEEP_METHOD(void, Screen_4c8660, FUN_4c8660, ())

extern int g_5ea280[];
void FUN_45bcc0();
void FUN_45bd30(int, int, int);

struct Voice_5217e0
{
    char pad0[0xf4];
    int voice;

    void FUN_5217e0(int, int);
};

extern unsigned int g_85b340;
extern unsigned int g_85b33c;
extern unsigned int g_85b338;

void Voice_5217e0::FUN_5217e0(int, int kind)
{
    int k;
    if (!(g_85b340 & 1))
    {
        g_85b340 |= 1;
        g_85b33c = rand();
    }
    if (!(g_85b340 & 2))
    {
        g_85b340 |= 2;
        g_85b338 = g_85b33c;
    }
    FUN_45bcc0();
    k = kind;
    if (kind >= 4)
    {
        g_85b33c++;
        k = g_85b33c % 3 + 4;
    }
    else if (kind <= 1)
    {
        g_85b338++;
        k = g_85b338 & 1;
    }
    FUN_45bd30(g_5ea280[voice * 7 + k], 0x3c, 10);
}
KEEP_METHOD(void, Voice_5217e0, FUN_5217e0, (int, int))

struct Chunk_4f14c0
{
    int items[32];
    Chunk_4f14c0 *next;

    Chunk_4f14c0()
    {
        next = 0;
    }
};

struct Pool_4f14c0
{
    int count;
    Chunk_4f14c0 *first;
    Chunk_4f14c0 *last;
    int lastIndex;

    int *FUN_4f14c0(int);
};

// NONMATCHING: register allocation of the chunk walk.
int *Pool_4f14c0::FUN_4f14c0(int index)
{
    int chunk = index >> 5;
    int n = chunk;
    Chunk_4f14c0 *p;
    if (!first)
    {
        first = new Chunk_4f14c0;
        last = first;
    }
    if (n >= lastIndex)
    {
        p = last;
        n -= lastIndex;
    }
    else
        p = first;
    for (; n; n--)
    {
        if (!p->next)
            p->next = new Chunk_4f14c0;
        p = p->next;
    }
    if (index >= count)
        count = index + 1;
    last = p;
    lastIndex = chunk;
    return &p->items[index & 0x1f];
}
KEEP_METHOD(int *, Pool_4f14c0, FUN_4f14c0, (int))

extern char g_65a7ac;
struct Ids_m3n
{
    int ids[30];
    int count;
};
extern Ids_m3n g_84b800;
bool FUN_4ee390(int);

// NONMATCHING: the EXE keeps 0/1 constants in edx/eax and increments the count in memory.
void FUN_4ee720()
{
    int i;
    g_84b800.count = 0;
    if (g_65a7ac == 1)
    {
        for (i = 0; i < 10; i++)
            g_84b800.ids[i] = i;
        g_84b800.count = 10;
        return;
    }
    for (i = 0; i < 0x1e; i++)
    {
        if (FUN_4ee390(i))
            g_84b800.ids[g_84b800.count++] = i;
    }
}
KEEP_FUNCTION(FUN_4ee720)
