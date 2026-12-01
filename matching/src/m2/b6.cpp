#include "matching.h"
#include <stdlib.h>
#include <string.h>

struct Node_4820b0
{
    int value;
    Node_4820b0 *next;
    int owner;

    Node_4820b0(int v)
    {
        value = v;
        next = 0;
    }
};

struct List_4820b0
{
    int pad[2];
    int owner;
    Node_4820b0 *head;
    Node_4820b0 *tail;
    Node_4820b0 *cursor;

    void FUN_4820b0(int value);
};

void List_4820b0::FUN_4820b0(int value)
{
    if (!head)
    {
        head = new Node_4820b0(value);
        if (head)
            head->owner = owner;
        tail = cursor = head;
    }
    else
    {
        tail->next = new Node_4820b0(value);
        if (tail->next)
            tail->next->owner = owner;
        tail = tail->next;
    }
}

KEEP_METHOD(void, List_4820b0, FUN_4820b0, (int))

struct Guid_468f20
{
    unsigned int data[4];
};

struct Device_8606d4
{
    char pad[5];
    char removed;
    char pad6[0x3c - 6];
    Guid_468f20 type;
};

struct Sub_465250
{
    char data[4];

    void FUN_465250();
};

extern int g_95af38;
extern int g_64c838;
extern Device_8606d4 *g_8606d4[];
extern Guid_468f20 g_59672c;

struct Input_468f20
{
    char pad[0x4c];
    Sub_465250 s4c;
    char pad50[0x554 - 0x50];
    Sub_465250 s554;
    char pad558[0x708 - 0x558];
    int f708;

    void FUN_468e00();
    void FUN_468f20();
};

void Input_468f20::FUN_468f20()
{
    s554.FUN_465250();
    FUN_468e00();
    s4c.FUN_465250();
    f708 = 0;
    g_95af38 = 0;
    if (g_64c838 != -1)
    {
        Device_8606d4 *d = g_8606d4[g_64c838];
        Guid_468f20 type = d->type;
        if (!memcmp(&type, &g_59672c, sizeof(type)))
        {
            d->removed = 1;
            g_64c838 = -1;
        }
    }
}

KEEP_METHOD(void, Input_468f20, FUN_468f20, ())

struct Car_478ff0
{
    char pad[0xc5c];
    unsigned int flags;
    char pad2[0xdc8 - 0xc60];
    char cdc8;
    char cdc9;
    char pad3[0xdd0 - 0xdca];
    unsigned short wdd0;
};

struct Entry_478ff0
{
    Car_478ff0 *car;
    char pad[0x38];
};

extern int g_680ad8;
extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Entry_478ff0 g_799b38_e478ff0[];
int FUN_4551c0(int);
int FUN_42e020(int, unsigned short);
void FUN_440110(int, int);
void FUN_46eb80(Car_478ff0 *);

void FUN_478ff0()
{
    for (int i = 0; i < g_680ad8; i++)
    {
        int k = g_680ad4 + i + 8;
        if (FUN_4551c0(i))
        {
            Car_478ff0 *c = g_799b38_e478ff0[k].car;
            c->flags &= ~0x4000;
            if (g_79fb48[k] & 3)
            {
                if (FUN_42e020(i, c->wdd0))
                    continue;
            }
            else
                FUN_440110(k, 0x5a);
            FUN_46eb80(c);
            c->cdc9 = c->cdc8;
        }
    }
}

KEEP_FUNCTION(FUN_478ff0)

struct Panel_48e640
{
    char pad[0x4c];
    char b4c;
    char b4d;
    char b4e;
    char pad4f[0x450 - 0x4f];
    int f450;
    int f454;
    int f458;
    int f45c;
    int f460;
    int f464;
    int f468;
    int f46c;
    char b470;
    char pad471[3];
    unsigned int f474;
    float f478;
    float f47c;
    int f480;
    int f484;
    int f488;

    void FUN_48e640();
};

// NONMATCHING: zero and one take swapped registers (edx/eax).
void Panel_48e640::FUN_48e640()
{
    b4e = 0;
    f450 = 9;
    f458 = 0;
    b470 = 1;
    f45c = 0x400;
    f474 = 0xffdddddd;
    f454 = 0xd;
    f478 = 1.0f;
    f47c = 1.0f;
    f46c = 0;
    f464 = 0;
    f460 = 0;
    f468 = 0;
    f480 = 1;
    b4c = 1;
    b4d = 0;
    f484 = 0xe;
    f488 = 0;
}

KEEP_METHOD(void, Panel_48e640, FUN_48e640, ())

struct Vec4_487880
{
    float x, y, z, w;
};

struct Light_487880
{
    int pad[2];
    Vec4_487880 color;
};

struct Car_487880
{
    char pad[0x58];
    float shade;
};

extern Car_487880 *g_799d18;
Light_487880 *FUN_4082b0(int, int, int);
void FUN_40d840(int);
void FUN_514e60(int);

void FUN_487880(int model)
{
    Car_487880 *c = g_799d18;
    Light_487880 *l = FUN_4082b0(2, 0, 0);
    float s = c->shade;
    Vec4_487880 *col = &l->color;
    Vec4_487880 saved = *col;
    col->x *= s;
    col->y *= s;
    col->z *= s;
    FUN_40d840(2);
    FUN_514e60(model);
    *col = saved;
    FUN_40d840(2);
}

KEEP_FUNCTION(FUN_487880)

struct Pos_4a3f80
{
    int segment;
    int f4;
    short lane;
    short pad;
    int fc;
};

struct Car_4a3f80
{
    char pad[0x5c];
    Pos_4a3f80 pos;
    char pad6c[0x105c - 0x6c];
    char path[0x10c0 - 0x105c];
    Pos_4a3f80 cached;
    int cached_key;
};

int FUN_43e3b0(char *, Pos_4a3f80 *, int);

int FUN_4a3f80(Car_4a3f80 *c, int key)
{
    if (c->cached_key >= 0)
    {
        if (c->pos.segment == c->cached.segment && c->pos.lane == c->cached.lane && c->pos.fc == c->cached.fc &&
            key == c->cached_key)
            goto done;
        c->cached_key = -1;
    }
    if (!FUN_43e3b0(c->path, &c->pos, key))
        return 0;
    c->cached_key = key;
    c->cached = c->pos;
done:
    return 1;
}

KEEP_FUNCTION(FUN_4a3f80)

struct Obj_4ab160
{
    char pad[0x50];
    float f50;
    char pad54[0x60 - 0x54];
    int f60;
    char pad64[0x74 - 0x64];
    float f74;
    int pad78;
    int f7c;
    int f80;
    char pad84[0x90 - 0x84];
    float f90;
    int f94;
    int f98;
    char f9c[4];
    char fa0[4];
};

Obj_4ab160 *FUN_4f0660();
void FUN_409f90(Obj_4ab160 *);
void FUN_40a290(int, int, int);
void FUN_40a0d0(Obj_4ab160 *);
void FUN_40a010();
void FUN_429780(int, void *, void *);

void FUN_4ab160()
{
    Obj_4ab160 *o = FUN_4f0660();
    FUN_409f90(o);
    FUN_40a290(0, 0, 0);
    FUN_40a0d0(o);
    FUN_40a010();
    o->f80 = -1;
    o->f60 = -1;
    o->f90 = 1.0f;
    o->f74 = 0.0f;
    o->f7c = 0;
    o->f94 = 1;
    o->f50 = 0.01f;
    FUN_429780(0x2c0000, o->f9c, o->fa0);
    o->f98 = 0;
}

KEEP_FUNCTION(FUN_4ab160)

extern int g_7f91e4;
extern int g_7f91e8;
extern int g_7f91ec;
extern char *g_7f9228;
extern char *g_7f91f0;
extern char *g_7f8d84;
extern void *g_7f9224;
extern int g_7f8ef4;
extern int g_7f9220;
extern int g_7f91f4;
extern int g_7f8ef8;
extern int g_7f9230;
extern int g_7f92c4;
extern int g_7f92b8;
extern int g_7f92bc;

void FUN_465fa0()
{
    memset(&g_7f91e4, 0, 12);
    g_7f8d84 = g_7f91f0 = g_7f9228 + 0x120;
    g_7f8ef4 = 0;
    g_7f9220 = 0;
    g_7f91f4 = 0;
    g_7f8ef8 = 0;
    g_7f9230 = 0;
    g_7f92c4 = 0;
    g_7f92b8 = 0;
    g_7f92bc = 0;
    if (g_7f9224)
    {
        free(g_7f9224);
        g_7f9224 = 0;
    }
    if (g_7f9228)
    {
        free(g_7f9228);
        g_7f9228 = 0;
    }
}

KEEP_FUNCTION(FUN_465fa0)

struct Joy_659930
{
    unsigned char FUN_56ee70();
};

struct Item_48f8e0
{
    int state;

    void FUN_48f8e0();
};

extern Joy_659930 g_659930;
extern char g_7d68d0;
extern char g_7d68cb;
extern int g_7d68cc;
void FUN_49e4d0(int);

struct Menu_4942e0
{
    int pad;
    Item_48f8e0 item;
    int value;

    bool FUN_4942e0();
};

// NONMATCHING: 3052 places the first return false after the switch; the EXE puts it after the flag tests.
bool Menu_4942e0::FUN_4942e0()
{
    if (!(g_659930.FUN_56ee70() & 3))
        return false;
    if ((g_659930.FUN_56ee70() & 4))
        return false;
    if (!item.state)
        return true;
    switch (item.state)
    {
    case 0:
        return false;
    case 1:
        return false;
    case 2:
        item.FUN_48f8e0();
        if (!g_7d68d0)
            g_7d68cb = 1;
        return false;
    case 3:
        return false;
    case 4:
        g_7d68cc = value;
        FUN_49e4d0(0x46);
        item.FUN_48f8e0();
        return false;
    }
    return false;
}

KEEP_METHOD(bool, Menu_4942e0, FUN_4942e0, ())
