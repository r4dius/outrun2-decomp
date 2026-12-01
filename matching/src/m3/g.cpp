// Game functions from 0x4b99e0 upwards (seventh batch).
#include "matching.h"
#include <string.h>

struct Iface_4e0600
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Key_4e0600
{
    int a;
    int b;
    int c;
    int d;
    char e;
};

struct Key16_4e0600
{
    int a;
    int b;
    int c;
    int d;
};

struct Key2_4e0600
{
    int a;
    int b;
    char c;
};

struct List_m3g_4edcf0
{
    void FUN_4edcf0(void *);
};

struct Part_4eda60
{
    void FUN_4eda60();
};

struct Game_m3g_4035f0
{
    void FUN_441130();
};
Game_m3g_4035f0 *FUN_4035f0();

struct Screen_4e0600
{
    char pad0[0x38];
    Part_4eda60 part;
    char pad39[0x74 - 0x39];
    Iface_4e0600 iface74;
    char pad78[0x780 - 0x78];
    Iface_4e0600 iface780;
    char pad784[0x1a30 - 0x784];
    List_m3g_4edcf0 list1;
    char pad1a31[0x1abc - 0x1a31];
    List_m3g_4edcf0 list2;
    char pad1abd[0x1b48 - 0x1abd];
    Key16_4e0600 key1;
    Key2_4e0600 key2;

    void FUN_4e0600();
};

void Screen_4e0600::FUN_4e0600()
{
    Key16_4e0600 *k;
    Key2_4e0600 *k2;
    iface780.v4();
    part.FUN_4eda60();
    iface74.v4();
    k = &key1;
    memset(k, 0, 0x11);
    list1.FUN_4edcf0(k);
    k2 = &key2;
    memset(k2, 0, 9);
    list2.FUN_4edcf0(k2);
    FUN_4035f0()->FUN_441130();
}
KEEP_METHOD(void, Screen_4e0600, FUN_4e0600, ())

struct Buf_84b3c0
{
    int used;
    void *data;
    int dirty;
    int pad;
};
extern Buf_84b3c0 g_84b3c0[4];
extern Buf_84b3c0 g_84b400[62];
extern void *g_84b7e0[];

// NONMATCHING: the EXE indexes both loops by byte offset with an unsigned end test.
void FUN_4e86e0()
{
    int i;
    for (i = 0; i < 4; i++)
    {
        g_84b3c0[i].dirty = 1;
        delete[] (char *)g_84b3c0[i].data;
        g_84b3c0[i].data = 0;
        g_84b3c0[i].used = 0;
        g_84b7e0[i] = 0;
    }
    for (i = 0; i < 62; i++)
    {
        g_84b400[i].dirty = 1;
        delete[] (char *)g_84b400[i].data;
        g_84b400[i].data = 0;
        g_84b400[i].used = 0;
    }
}
KEEP_FUNCTION(FUN_4e86e0)

struct Mesh_514680
{
    int f0;
    int f4;
};

struct Mat_514680
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
};

struct Model_514680
{
    short f0;
    short meshCount;
    short matCount;
    short f6;
    Mesh_514680 *meshes;
    Mat_514680 *mats;
};
void FUN_406730(int, int, int);

void FUN_514680(Model_514680 *m)
{
    int i;
    Mesh_514680 *meshes = m->meshes;
    Mat_514680 *mats = m->mats;
    for (i = 0; i < m->meshCount; i++)
        FUN_406730(meshes[i].f4, 0xfffffdff, 0);
    for (i = 0; i < m->matCount; i++)
        FUN_406730(mats[i].f10, 0xfffffdff, 0);
}
KEEP_FUNCTION(FUN_514680)

struct Slot_4e4b50
{
    void FUN_4e4b50(int);
    char pad[0x924];
    int a;
    int b;
    char pad92c[0x9e4 - 0x92c];
};

struct Pair_5cdd44
{
    int a;
    int b;
};
extern Pair_5cdd44 g_5cdd44[];

struct Page_4e4f00
{
    char pad0[0x38];
    int count;
    int first;
    char pad40[0x13e0 - 0x40];
    Slot_4e4b50 slots[3];

    void FUN_4e4f00();
};

void Page_4e4f00::FUN_4e4f00()
{
    int i;
    for (i = first; i < first + 3 && i < count; i++)
    {
        slots[i - first].FUN_4e4b50(i);
        slots[i - first].a = g_5cdd44[i - first].a;
        slots[i - first].b = g_5cdd44[i - first].b;
    }
}
KEEP_METHOD(void, Page_4e4f00, FUN_4e4f00, ())

struct Save_84d97c
{
    int state;
    int pad[3];
};
extern Save_84d97c g_84d97c[63];
extern int g_84de64;
extern int g_6a81e8;
int FUN_4f2060(int);

int FUN_4f2130()
{
    int i;
    if (!g_84de64)
        return 0;
    if (g_6a81e8 != -1)
    {
        if (FUN_4f2060(g_6a81e8))
            return 1;
        g_6a81e8 = -1;
    }
    for (i = 0; i < 63; i++)
    {
        if (g_84d97c[i].state != 2)
        {
            FUN_4f2060(i);
            g_6a81e8 = i;
            return 1;
        }
    }
    g_84de64 = 0;
    return 0;
}
KEEP_FUNCTION(FUN_4f2130)

struct Player_m3g
{
    short id;
};

struct Net_m3g_7d68ac
{
    char pad0[7];
    char ready;
    char pad8[0xc];
    int count;
    Player_m3g *players[0x12];
    int active;
    char b64;
    char pad65[7];
    int f6c;
};
extern Net_m3g_7d68ac *g_7d68ac;
Net_m3g_7d68ac **g_7d68ac_addr_g = &g_7d68ac;

struct Seat_7d68e0
{
    short a;
    short b;
    int c;
    int d;
    char e;
    int f;
};
extern Seat_7d68e0 g_7d68e0[];
extern int g_7d68a4;
extern int g_7d688c;

void FUN_4f50d0()
{
    Net_m3g_7d68ac *n;
    int i;
    if (!g_7d68ac || !g_7d68ac->ready)
        return;
    g_7d68ac->active = g_7d68ac->count;
    n = g_7d68ac;
    Seat_7d68e0 *seat = g_7d68e0;
    for (i = 0; i < n->active; i++, seat++)
    {
        short id = n->players[i]->id;
        seat->b = id;
        seat->a = id;
        seat->c = -1;
        seat->d = -1;
        seat->e = 0;
        seat->f = 0;
    }
    g_7d68a4++;
    g_7d688c = n->f6c;
    n->b64 = 0;
}
KEEP_FUNCTION(FUN_4f50d0)

struct Tune_4fafa0
{
    char pad[0x2438];
    float scale;
};

struct Car_4fafa0
{
    char pad0[0x1c4];
    float speed;
    char pad1c8[0x2b4 - 0x1c8];
    Tune_4fafa0 *tune;
};
extern float g_5a460c;

struct Stats_4fafa0
{
    char pad0[0x7660];
    Car_4fafa0 *car;
    char pad7664[0x7678 - 0x7664];
    int samples;
    float total;
    float average;

    void FUN_4fafa0();
};

void Stats_4fafa0::FUN_4fafa0()
{
    Car_4fafa0 *c = car;
    if (!c)
        return;
    if (samples < 20000)
    {
        samples++;
        total += c->speed;
        float a = total / (float)samples;
        a = a * g_5a460c;
        average = a * c->tune->scale;
        return;
    }
    samples = 0;
    total = 0.0f;
}
KEEP_METHOD(void, Stats_4fafa0, FUN_4fafa0, ())

struct Car_799d18
{
    char pad[0x11];
    signed char kind;
};
extern Car_799d18 *g_799d18;
extern int g_5ea30c[];
extern int g_5ea2f0[];
void FUN_487dd0(int);
void FUN_487d60(int, int);

void __stdcall FUN_521890(int index)
{
    static Car_799d18 *car = g_799d18;
    int *table = g_5ea30c;
    switch (car->kind)
    {
    case 2:
    case 3:
    case 5:
    case 8:
    case 9:
        table = g_5ea2f0;
        break;
    }
    FUN_487dd0(1);
    FUN_487d60(1, table[index]);
}
KEEP_FUNCTION(FUN_521890)

struct Part_48dc10
{
    int handle;

    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Menu_4e17e0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0xb016 - 4];
    char busy;
    char padb017[0xc2f0 - 0xb017];
    Part_48dc10 part;

    int FUN_4e17e0();
};

int Menu_4e17e0::FUN_4e17e0()
{
    switch (v5(1))
    {
    case 0:
        busy = 0;
        return part.handle ? 1 : -1;
    case 1:
        busy = 0;
        return -1;
    case 4:
        part.FUN_48dc60(1);
        return 0;
    case 2:
        part.FUN_48dc10(1);
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Menu_4e17e0, FUN_4e17e0, ())

struct Player2_m3g
{
    char pad[0x48];
    unsigned short id;
    char pad4a[0x240 - 0x4a];
    char ready;
};

struct Net2_m3g_7d68ac
{
    char pad0[0x14];
    int count;
    Player2_m3g *players[0x12];
};

struct Stream_m3g_491860
{
    void FUN_491860(void *, int);
};
extern int g_850b10;

bool FUN_515700(Stream_m3g_491860 *s)
{
    unsigned char v;
    int id;
    int i;
    Net2_m3g_7d68ac *n;
    s->FUN_491860(&v, 1);
    s->FUN_491860(&v, 1);
    id = v;
    if (g_850b10 == 10)
    {
        n = (Net2_m3g_7d68ac *)g_7d68ac;
        for (i = 0; i < n->count; i++)
        {
            if (n->players[i]->id == id)
            {
                n->players[i]->ready = 1;
                break;
            }
        }
        return true;
    }
    return false;
}
KEEP_FUNCTION(FUN_515700)

struct Car_521930
{
    char pad[0x64];
    short lap;
};

struct Info_521930
{
    int id;
    char pad4[0x54];
    short *out;
};

struct Ent_521930
{
    char pad0[8];
    int kind;
    char padc[0x4c];
    Info_521930 *info;
};

struct Obj_521930
{
    char pad0[0x80];
    Ent_521930 *ent;
    char pad84[0x7660 - 0x84];
    Car_521930 *car;
};
void FUN_4efdb0(int);
void FUN_4efd20(short *, int);
void FUN_4efed0(int);

struct Hook_521930
{
    int f0;
    Obj_521930 *obj;
    int id;

    void FUN_521930();
};

void Hook_521930::FUN_521930()
{
    Obj_521930 *o = obj;
    Ent_521930 *e;
    Info_521930 *info;
    Car_521930 *car;
    if (!o)
        return;
    e = o->ent;
    if (!e)
        return;
    info = e->info;
    if (!info)
        return;
    car = o->car;
    if (!car || info->id != id)
        return;
    if (e->kind == 1)
    {
        if (info->out)
        {
            FUN_4efdb0(0);
            *info->out = car->lap;
            FUN_4efd20(info->out, 0);
        }
    }
    else if (e->kind == 5)
    {
        if (info->out)
            FUN_4efed0(0);
    }
}
KEEP_METHOD(void, Hook_521930, FUN_521930, ())

struct Item_4c0090
{
    char pad0[8];
    unsigned short flags;
    unsigned char b0a;
    char pad0b[5];
    short timer;
    short count;
    char pad14;
    unsigned char b15;
    char pad16[0x14];
    char tag[4];
};
int FUN_4bfb20();
void FUN_4493c0();
void FUN_424940(int);

void FUN_4c0090(Item_4c0090 *p)
{
    if (!(p->flags & 3))
    {
        if (FUN_4bfb20())
        {
            p->timer = 0;
            FUN_4493c0();
            FUN_424940(0x40);
        }
        if (p->timer <= 0 && !(p->flags & 3))
            p->flags = (p->flags & ~2) | 1;
        p->tag[0] = 'A';
        p->tag[1] = 'B';
        p->tag[2] = 'C';
        p->tag[3] = 'D';
        return;
    }
    if (--p->count <= 0)
    {
        p->b0a |= 1;
        p->b15++;
    }
}
KEEP_FUNCTION(FUN_4c0090)

struct Writer_515ef0
{
    virtual void write(void *, int);
};

struct Player3_m3g
{
    unsigned short id;
    short pad2;
    int f4;
    int state;

    char FUN_4f4700();
};

struct Net3_m3g_7d68ac
{
    char pad0[0x14];
    int count;
    Player3_m3g *players[0x12];
};

// NONMATCHING: zero extension as xor + mov ax (3052 gives movzx).
void FUN_515ef0(Writer_515ef0 *w)
{
    int i;
    for (i = 0; i < ((Net3_m3g_7d68ac *)g_7d68ac)->count; i++)
    {
        Player3_m3g *p = ((Net3_m3g_7d68ac *)g_7d68ac)->players[i];
        if (p->state && p->state != 7)
        {
            int id = p->id;
            char c;
            w->write(&id, 2);
            c = p->FUN_4f4700();
            w->write(&c, 1);
        }
    }
}
KEEP_FUNCTION(FUN_515ef0)
