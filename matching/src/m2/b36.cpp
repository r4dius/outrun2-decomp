// flags: /O2 /Ob1 /Gy /arch:SSE
#include "matching.h"
#include "d3d9_min.h"
#include <string.h>

extern int g_780258;
extern int g_680ad4;

struct Sound_7de418
{
    void FUN_456720(int);
};

extern Sound_7de418 g_7de418;
int FUN_4503d0();

void FUN_456cf0()
{
    g_7de418.FUN_456720(FUN_4503d0());
}

KEEP_FUNCTION(FUN_456cf0)

struct Node_7d34d0
{
    int used;
    char pad[0x2c];
};

extern Node_7d34d0 g_7d34d0[];
extern Node_7d34d0 g_7d3650[];
void FUN_44fbe0(Node_7d34d0 *);


struct Item_456ae0
{
    unsigned short id;
    short pad2;
    int pad4;
    int kind;
};

struct Slot_456ae0
{
    Item_456ae0 *item;
    int id;
    char pad8[0x54 - 8];
    int time;
    char pad58[0x6c - 0x58];
};

struct Slots_456ae0
{
    int count;
    Slot_456ae0 slots[1];

    bool FUN_456ae0(int i);
};

extern int g_7f1938;
char FUN_4f53b0();

// NONMATCHING: the EXE keeps a pointer to the slot entry and swaps esi/edi
bool Slots_456ae0::FUN_456ae0(int i)
{
    int time = slots[i].time;
    Slot_456ae0 *s = &slots[i];
    int age = g_7f1938 - time;
    if (!FUN_4f53b0())
        age = 0;
    if (s->item->id == s->id && (s->item->kind == 3 || s->item->kind == 4) && age < 255)
        return true;
    return false;
}

KEEP_METHOD(bool, Slots_456ae0, FUN_456ae0, (int))

extern IDirect3DDevice9 *g_89bd60_device;
int FUN_452370();
int FUN_452390();
int FUN_4523a0();
float FUN_4523b0();
void FUN_409f30();
void FUN_40a2d0(int);
void FUN_452080(float);
void FUN_40a010();

// NONMATCHING: register allocation differs
void FUN_4522d0()
{
    if (FUN_452370() == -1)
        return;
    g_89bd60_device->SetRenderState(7, 0);
    int a = FUN_452390();
    int b = FUN_4523a0();
    float c = FUN_4523b0();
    FUN_409f30();
    FUN_40a2d0(b);
    FUN_452080(c);
    FUN_40a010();
    g_89bd60_device->SetRenderState(7, 1);
}

KEEP_FUNCTION(FUN_4522d0)

unsigned int __fastcall FUN_452be0(unsigned short *p, unsigned int len)
{
    unsigned int sum = 0;
    while (len > 1)
    {
        sum += *p++;
        if (sum & 0x80000000)
            sum = (sum & 0xffff) + (sum >> 16);
        len -= 2;
    }
    if (len == 1)
    {
        unsigned short last = 0;
        *(unsigned char *)&last = *(unsigned char *)p;
        sum += last;
    }
    while (sum >> 16)
        sum = (sum & 0xffff) + (sum >> 16);
    return sum == 0xffff ? sum : ~sum;
}

struct Course_44c420
{
    char pad[0x44];
    int id;
    int d;
    int a;
    int b;
    int c;
};

struct Info_44c420
{
    char pad[0x14];
    Course_44c420 *course;
};

struct Spec_44c420
{
    int pad0;
    int a;
    int b;
    int c;
    int d;
    float x;
    float y;
};

extern Info_44c420 *g_7d3188_i44c420;
extern Info_44c420 *g_7d31dc;
int FUN_448820(int);

// NONMATCHING: matches the call shape once FUN_448820 is built without /GL (requested); xorps placement still differs
void FUN_44c420(Spec_44c420 *s, int second)
{
    Info_44c420 *info = !second ? g_7d3188_i44c420 : g_7d31dc;
    if (!info)
    {
        s->a = -1;
        s->b = -1;
        s->x = 0.0f;
        s->y = 0.0f;
        return;
    }
    Course_44c420 *c = info->course;
    if (FUN_448820(c->id) == 1)
    {
        s->a = c->a;
        s->b = c->b;
        s->c = c->c;
        s->d = c->d;
        s->x = 0.0f;
        s->y = 0.0f;
    }
    else
    {
        s->a = -1;
        s->b = -1;
        s->c = -1;
        s->d = -1;
        s->x = 0.0f;
        s->y = 0.0f;
    }
}

KEEP_FUNCTION(FUN_44c420)

struct Voice_7ee240
{
    int time;
    char pad[0x20];
};

extern Voice_7ee240 g_7ee240[];
extern int g_7df334[];

// NONMATCHING: register allocation differs
Voice_7ee240 *FUN_456000(int ch, int now)
{
    int slot;
    int best = 0xffff;
    Voice_7ee240 *v = &g_7ee240[ch * 64 + 3];
    for (int i = 3; i < 64; i += 4, v += 4)
    {
        int t = v->time;
        if (t != 0x7fff)
        {
            int d = now - t;
            if (d >= 0 && d < best)
            {
                best = d;
                slot = i;
            }
        }
    }
    if (best == 0xffff)
        return 0;
    int n = g_7df334[ch];
    Voice_7ee240 *q = &g_7ee240[ch * 64 - n + slot];
    Voice_7ee240 *p;
    do
    {
        p = q;
        if (n)
        {
            n--;
            q++;
        }
    } while (p->time == 0x7fff);
    g_7df334[ch] = n;
    return p;
}

KEEP_FUNCTION(FUN_456000)

struct Cell_4545d0
{
    short v;

    Cell_4545d0()
    {
        v = 0;
    }
};

struct Net_4545d0
{
    virtual void v0();

    char b4;
    char b5;
    char b6;
    char b7;
    char b8;
    char b9;
    short pada;
    int fc;
    int f10;
    int f14;
    char pad18[0x40 - 0x18];
    Cell_4545d0 a[10];
    int f54;
    int f58;
    int f5c;
    char pad60[0x86 - 0x60];
    Cell_4545d0 b[4];

    __declspec(dllexport) Net_4545d0();
};

extern int g_7d68d8;
extern int g_7dd130;

Net_4545d0::Net_4545d0()
{
    fc = 0;
    b9 = 0;
    b4 = 0;
    b5 = 0;
    b7 = 0;
    f14 = 0;
    f58 = 0;
    f5c = 0;
    g_7d68d8 = 0;
    f10 = 0;
    b6 = 0;
    f54 = -1;
    g_7dd130 = 0;
}

struct Peer_454bb0
{
    char pad[0x14];
    int sent;
    int acked;

    void FUN_4f4bd0();
};

struct Session_454bb0
{
    char pad[7];
    char host;
    char pad8[0x14 - 8];
    int count;
    Peer_454bb0 *list[16];
    Peer_454bb0 *f58;
    Peer_454bb0 *f5c;

    void FUN_454bb0(Peer_454bb0 *p);
};

extern Session_454bb0 g_98a650_s454bb0;
extern int g_77ff98;
extern int g_77ff9c;
void FUN_454a90(Peer_454bb0 *);

void Session_454bb0::FUN_454bb0(Peer_454bb0 *p)
{
    FUN_454a90(p);
    if (this == &g_98a650_s454bb0 && host)
    {
        g_77ff9c -= p->sent;
        g_77ff98 += p->sent - p->acked;
    }
    p->FUN_4f4bd0();
    if (f58 == p)
        f58 = 0;
    if (f5c == p)
        f5c = 0;
    for (int i = 0; i < count; i++)
    {
        if (list[i] == p)
        {
            for (; i < count - 1; i++)
                list[i] = list[i + 1];
            count--;
            return;
        }
    }
}

KEEP_METHOD(void, Session_454bb0, FUN_454bb0, (Peer_454bb0 *))

struct Slot_7de420
{
    int key;
    char pad4[0x20 - 4];
    int a;
    char pad24[0x34 - 0x24];
    int b;
    int f;
    int c;
    char pad40[0x50 - 0x40];
    int time;
    char active;
    char pad55[0x6c - 0x55];
};

struct Slots_7de418
{
    int count;
    int pad4;
    Slot_7de420 slots[1];
};

struct Car_457790
{
    char pad[0x1054];
    int slot;
};

struct Entry_457790
{
    Car_457790 *car;
    char pad[0x38];
};

extern Slots_7de418 g_7de418_s457790;
extern char g_7de784;
extern Entry_457790 g_799d18_e457790[];
void FUN_4401d0(int);

void FUN_457790(int a, int b, int c, int unused, int key, int f)
{
    int idx;
    for (unsigned int i = 0; i < g_7de418_s457790.count; i++)
    {
        if (key == g_7de418_s457790.slots[i].key)
        {
            idx = i;
            goto found;
        }
    }
    idx = -1;
found:
    if (b)
        g_7de784 = 1;
    g_7de418_s457790.slots[idx].active = 1;
    g_7de418_s457790.slots[idx].a = a;
    g_7de418_s457790.slots[idx].b = b;
    g_7de418_s457790.slots[idx].f = f;
    g_7de418_s457790.slots[idx].c = c;
    g_7de418_s457790.slots[idx].time = g_7f1938;
    for (int k = 0; k < g_7de418_s457790.count; k++)
    {
        if (g_799d18_e457790[k].car->slot == idx)
        {
            FUN_4401d0(k + 8);
            return;
        }
    }
}

KEEP_FUNCTION(FUN_457790)

struct Lobby_98aae0
{
    void FUN_437f50();
};

struct Menu_98ab00
{
    void FUN_438900(char *);
    void FUN_438a80(int);
};

struct Session_98a650
{
    void FUN_435d60();
};

extern char g_7d68bc;
extern int g_63aa70;
extern char g_7d68be;
extern char g_7d68d4;
extern Lobby_98aae0 g_98aae0;
extern Menu_98ab00 g_98ab00;
extern Session_98a650 g_98a650_s454b00;
extern char g_659952[][16];
extern char g_830c40;
extern char g_830c38;
extern char g_830c10[];
extern char g_830c20[];

void FUN_454b00(int idx, char keep)
{
    if (g_7d68bc)
    {
        g_63aa70 = idx;
        g_7d68d8 = 10;
        g_7d68be = 0;
        g_7d68d4 = 1;
        g_98aae0.FUN_437f50();
        return;
    }
    g_7d68bc = 0;
    g_98ab00.FUN_438900(g_659952[0]);
    g_98a650_s454b00.FUN_435d60();
    g_830c40 = 1;
    g_830c38 = 1;
    if (!keep)
    {
        strcpy(g_830c10, g_659952[idx]);
        strcpy(g_830c20, g_659952[idx]);
        g_98ab00.FUN_438a80(idx);
    }
}

KEEP_FUNCTION(FUN_454b00)

struct Car_455f50
{
    int pad0;
    unsigned int flags;
    char pad8[0x10 - 8];
    unsigned char slot;
    char pad11[0x14 - 0x11];
    float x;
    float y;
    float z;
    char pad20[0x2e - 0x20];
    short rot;
    char pad30[0x5c - 0x30];
    int lane;
    char pad60[0x16c - 0x60];
    float px;
    float py;
    float pz;
    char pad178[0x17e - 0x178];
    short prot;
    char pad180[0x260 - 0x180];
    unsigned short speed;
};

struct Trail_7df350
{
    int time;
    float x;
    float z;
    float dx;
    float dz;
    float rot;
    float drot;
    int flag;
    int packed;
};

extern Trail_7df350 g_7df350[64];

void FUN_455f50(Car_455f50 *car)
{
    g_7df350[g_7f1938 & 0x3f].time = g_7f1938;
    g_7df350[g_7f1938 & 0x3f].x = car->x;
    g_7df350[g_7f1938 & 0x3f].z = car->z;
    g_7df350[g_7f1938 & 0x3f].dx = car->x - car->px;
    g_7df350[g_7f1938 & 0x3f].dz = car->z - car->pz;
    g_7df350[g_7f1938 & 0x3f].rot = car->rot;
    g_7df350[g_7f1938 & 0x3f].drot = car->rot - car->prot;
    g_7df350[g_7f1938 & 0x3f].flag = (car->flags >> 18) & 1;
    g_7df350[g_7f1938 & 0x3f].packed = ((car->lane << 22 | car->speed) << 8) | car->slot;
}

KEEP_FUNCTION(FUN_455f50)

extern char g_7d39f0;
extern int g_7d38f0;
extern int g_7d38ac[];
char FUN_4962a0();
void FUN_467190();
int FUN_456d50();
void FUN_453080(int);
int FUN_4ef710();

void FUN_450170()
{
    int v = g_780258;
    if (v != 3 && v != 4)
    {
        if (g_7d39f0 & 1)
        {
            g_7d38f0 = 2;
        }
        else if (g_7d39f0 & 4)
        {
            g_7d38f0 = 1;
            if (v == 7 || FUN_4962a0())
                FUN_467190();
        }
    }
    else if (g_7d38f0 != 7 && g_7d38f0 != 6)
    {
        if (g_7d39f0 & 4)
        {
            g_7d38f0 = 3;
        }
        else if (g_7d39f0 & 1)
        {
            int r = FUN_456d50();
            g_7d38f0 = 4;
            if (!r)
                g_7d38f0 = 5;
        }
    }
    if (g_7d39f0 & 4)
    {
        FUN_453080(1);
        g_7d38ac[FUN_4ef710()] = 1;
    }
}

KEEP_FUNCTION(FUN_450170)

extern int g_7d2e70[];
extern int g_7d2e64[];
extern int g_7d306c[];
int FUN_44f880(int);
void FUN_44fc60(int, int *, int *, int *);
void FUN_49a650_i(int);
int FUN_44fd80(int, int);

// NONMATCHING: switch layout and stack slot reuse differ
int FUN_44c310(int name, int slot)
{
    int *state = &g_7d2e70[slot];
    int ok = 1;
    switch (*state)
    {
    case 0:
        if (!name)
        {
            *state = 2;
            return 0;
        }
        g_7d2e64[slot] = FUN_44fd80(name, 7);
        *state = 1;
        return ok;
    case 1:
    {
        int *handle = &g_7d2e64[slot];
        if (!FUN_44f880(*handle))
            return ok;
        int a;
        int b;
        int *out = &g_7d306c[slot];
        FUN_44fc60(*handle, &a, &b, out);
        FUN_49a650_i(*out);
        *handle = 0;
        *state = 2;
        return 0;
    }
    }
    return 0;
}

KEEP_FUNCTION(FUN_44c310)

struct View_7d30bc
{
    char pad[0x80];
    float pos[3];
    float pitch;
    float yaw;
    float roll;
};

extern View_7d30bc *g_7d30bc;
extern float g_7d2da0[];
extern float g_7d3130[];
extern float g_7d3190[];
extern float g_7d3124;
extern float g_7d3128;
extern float g_7d312c;
extern float g_7d3178;
extern float g_7d317c;
extern float g_7d3180;
void FUN_409ef0();
void FUN_40a020();
void FUN_40a0d0(float *);
void FUN_40a2d0(float *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);

void FUN_44c0d0()
{
    if (!g_7d30bc)
        return;
    FUN_409ef0();
    FUN_40a020();
    FUN_40a0d0(g_7d2da0);
    FUN_40a0d0(g_7d3130);
    FUN_40a2d0(g_7d30bc->pos);
    FUN_40a410(g_7d30bc->yaw);
    FUN_40a3e0(g_7d30bc->pitch);
    FUN_40a440(g_7d30bc->roll);
    FUN_40a0d0(g_7d3190);
    FUN_40a010();
    g_7d312c = 0.0f;
    g_7d3128 = 0.0f;
    g_7d3124 = 0.0f;
    g_7d3180 = 0.0f;
    g_7d317c = 0.0f;
    g_7d3178 = 0.0f;
}

KEEP_FUNCTION(FUN_44c0d0)

struct Player_42e030
{
    char pad[0x29];
    char state;
};

struct Net_7f1888
{
    char pad[0x29];
    char state;
};

extern int g_7df34c;
extern char g_7df108;
extern signed char g_7df10a;
extern signed char g_7df10b;
extern int g_7df1b4;
extern Net_7f1888 *g_7f1888;
Player_42e030 *FUN_42e030(int);

int FUN_455940(int force)
{
    if (!g_7df34c)
        return force;
    if (g_7df108)
        return force;
    int ready = 0;
    for (int i = 0; i < g_7df10a; i++)
    {
        if (FUN_42e030(i == g_7df10b ? -1 : i)->state == 5)
            ready++;
    }
    int r = 0;
    Player_42e030 *me = FUN_42e030(-1);
    if ((force && !me->state) || ready < g_7df1b4)
        r = 1;
    if (force)
    {
        g_7f1888->state = 0;
        g_7df1b4 = 0;
    }
    else
    {
        g_7f1888->state = 5;
        g_7df1b4 = ready;
    }
    return r;
}

KEEP_FUNCTION(FUN_455940)

void FUN_451800(int, int, float, float, int);
void FUN_407f40(int, int, int, float, float);
void FUN_408030(int, int, int, float);
void FUN_407cf0(int, int, int, float, float, float);
void FUN_407dd0(int, int, int, float, float, float);
void FUN_407e40(int, int, int, float, float, float);
void FUN_408390(int, float, float, float);
void FUN_4083c0(int, float, float, float);

void FUN_451d10()
{
    for (int i = 0; i < 3; i++)
    {
        FUN_451800(i, 0, 1.0f, 1500.0f, 0);
        FUN_407f40(i, 0, 0, -0.785398185f, 0.785398185f);
        FUN_408030(i, 0, 0, 300.0f);
        FUN_407cf0(i, 0, 0, 1.0f, 1.0f, 1.0f);
        FUN_407dd0(i, 0, 0, 1.0f, 1.0f, 1.0f);
        FUN_407e40(i, 0, 0, 0.0f, 0.0f, 0.0f);
        FUN_408390(i, 0.254999995f, 0.254999995f, 0.254999995f);
        FUN_4083c0(i, 0.254999995f, 0.254999995f, 0.254999995f);
    }
}

KEEP_FUNCTION(FUN_451d10)

struct Mat_451dd0
{
    float m[16];
};

struct Cam_79f6dc
{
    char pad[0x28];
    short w28;
    short w2a;
    short w2c;
    short pad2e;
    float f30;
    float f34;
    int f38;
    int f3c;
    float f40;
    char pad44[0x50 - 0x44];
    Mat_451dd0 base;
    char pad90[0xb8 - 0x90];
    short wb8;
    short wba;
    short wbc;
    short padbe;
    float fc0;
    float fc4;
    int fc8;
    int fcc;
    float fd0;
    char padd4[0xe0 - 0xd4];
    Mat_451dd0 cur;
};

extern int g_7d33b4;
extern Cam_79f6dc *g_79f6dc;
extern short g_638664;
extern int g_7d3a64;
char FUN_44c640();

// NONMATCHING: scheduling of the camera field stores differs
void FUN_451dd0()
{
    if (g_7d33b4 != 0)
        return;
    Cam_79f6dc *c = g_79f6dc;
    short fov = FUN_44c640();
    c->w28 = 0;
    c->f30 = 1.0f;
    c->f34 = 1.0f;
    c->f38 = 0;
    c->f3c = 0;
    c->w2c = 0;
    fov *= 60;
    c->w2a = fov / 3;
    c->wb8 = c->w2a;
    c->wba = c->w2a;
    c->wbc = fov;
    c->f40 = 1.0f;
    c->fc0 = 1.0f;
    c->fc4 = 1.0f;
    c->fc8 = 1;
    c->fcc = 1;
    c->fd0 = 1.0f;
    g_638664 = fov;
    c->cur = c->base;
    g_7d3a64 = 0;
}

KEEP_FUNCTION(FUN_451dd0)

extern int g_7d39a0[14];

int FUN_4503d0()
{
    return ((((((((((((((g_7d39a0[13] & 3) << 2 | (g_7d39a0[12] & 3)) << 2 | (g_7d39a0[11] & 3)) << 2 | (g_7d39a0[10] & 3)) << 2 | (g_7d39a0[9] & 3)) << 2 | (g_7d39a0[8] & 3)) << 2 | (g_7d39a0[7] & 3)) << 2 | (g_7d39a0[6] & 3)) << 2 | (g_7d39a0[5] & 3)) << 2 | (g_7d39a0[4] & 3)) << 2 | (g_7d39a0[3] & 3)) << 2 | (g_7d39a0[2] & 3)) << 2 | (g_7d39a0[1] & 3)) << 2 | (g_7d39a0[0] & 3));
}

struct Net_455730
{
    char pad[0x15];
    char b15;
    char b16;
    char b17;
    char pad18[0x29 - 0x18];
    char state;
    char pad2a[0x2f - 0x2a];
    char b2f;
    char b30;
    char b31;
    char b32;
    char pad33[0x38 - 0x33];
    int f38;
    int f3c;
    char pad40[0x4e - 0x40];
    char b4e;
};

extern Net_455730 *g_7f1888_n455730;
extern int g_7f1930;
extern int g_7f1884;
extern int g_7e16f8[0x3228];
extern short g_7df198;
extern char g_7df10f;
extern char g_7dd138;
extern int g_7f1844;
extern int g_7df1a0;
extern int g_7df1a4;
extern int g_7df1a8;
extern char g_7df110[];
extern char g_7df118[];
void FUN_450490(unsigned int);

void FUN_455730()
{
    if (g_7df34c)
    {
        Net_455730 *n = g_7f1888_n455730;
        n->b17 = 0;
        n->b30 = 0;
        n->b31 = 0;
        n->b32 = 0;
        n->b15 = g_7df10b;
        n->b16 = g_7df10b;
        n->b2f = 0;
        n->f38 = 0xaa;
        n->f3c = 0xaa;
        n->state = 0;
        n->b4e = 0;
        g_7f1930 = g_7f1884;
        memset(g_7e16f8, 0, sizeof(g_7e16f8));
    }
    g_7df198 = 0;
    g_7df10f = 0;
    g_7dd138 = 0;
    g_7f1844 = 1;
    g_7df1a0 = 0;
    g_7df1a4 = 0;
    g_7df1a8 = 0;
    int i = 0;
    if (g_680ad4 > 0)
    {
        do
        {
            g_7df110[i] = 0;
            g_7df118[i] = 0;
        } while (++i < g_680ad4);
    }
    FUN_450490(0xaa);
}

KEEP_FUNCTION(FUN_455730)

struct Ver_455880
{
    char v[5];
};

struct Player_455880
{
    char pad[0x28];
    char mode;
    char pad29[0x58 - 0x29];
    Ver_455880 ver;
};

Ver_455880 FUN_49ef40();
void FUN_49ef70(int *);
Player_455880 *FUN_42e030_p(int);

// NONMATCHING: stack layout of the version copies differs
int FUN_455880()
{
    if (!g_7df34c)
        return 1;
    if (g_7df108)
        return 1;
    Ver_455880 mine = FUN_49ef40();
    int same = 0;
    int count = 0;
    for (int i = g_7df10a - 1; i >= 0; i--)
    {
        Player_455880 *p = FUN_42e030_p(i == g_7df10b ? -1 : i);
        if (p->mode == 2)
        {
            Ver_455880 v = p->ver;
            count++;
            if (memcmp(&mine, &v, 5) == 0)
                same++;
        }
    }
    FUN_49ef70(&same);
    return count == same;
}

KEEP_FUNCTION(FUN_455880)

void FUN_450490(unsigned int v)
{
    g_7d39a0[0] = v & 3;
    g_7d39a0[1] = v >> 2 & 3;
    g_7d39a0[2] = v >> 4 & 3;
    g_7d39a0[3] = v >> 6 & 3;
    g_7d39a0[4] = v >> 8 & 3;
    g_7d39a0[5] = v >> 10 & 3;
    g_7d39a0[6] = v >> 12 & 3;
    g_7d39a0[7] = v >> 14 & 3;
    g_7d39a0[8] = v >> 16 & 3;
    g_7d39a0[9] = v >> 18 & 3;
    g_7d39a0[10] = v >> 20 & 3;
    g_7d39a0[11] = v >> 22 & 3;
    g_7d39a0[12] = v >> 24 & 3;
    g_7d39a0[13] = v >> 26 & 3;
}

KEEP_FUNCTION(FUN_450490)

struct Car_457a60
{
    char pad[0x10];
    char slot;
    char pad11[0x1054 - 0x11];
    int voice;
};

struct Entry_457a60
{
    Car_457a60 *car;
    char pad[0x38];
};

struct Slot_457a60
{
    int key;
    char pad4[0x58 - 4];
    int index;
    char pad5c[0x6c - 0x5c];
};

struct Slots_457a60
{
    int count;
    int pad4;
    Slot_457a60 slots[1];
};

struct Course_457a60
{
    char pad[0x58];
    unsigned short *id;
};

extern Slots_457a60 g_7de418_s457a60;
extern unsigned char g_7de418_b457a60;
extern Entry_457a60 g_799d18_e457a60[];
extern Course_457a60 *g_7d68ac_c457a60;
void FUN_4f5380();

void FUN_457a60()
{
    int n = g_7de418_b457a60;
    FUN_4f5380();
    Car_457a60 *me = g_799d18_e457a60[0].car;
    g_7df10f = n;
    g_7df108 = 1;
    int idx;
    for (unsigned int i = 0; i < g_7de418_s457a60.count; i++)
    {
        if (*g_7d68ac_c457a60->id == g_7de418_s457a60.slots[i].key)
        {
            idx = i;
            goto found;
        }
    }
    idx = -1;
found:
    me->voice = idx;
    me->slot = idx;
    g_7df110[0] = idx;
    g_7df10b = idx;
    g_7dd138 = idx;
    int k = 0;
    for (int i = 1; i < n; i++)
    {
        if (k == idx)
            k++;
        Car_457a60 *c = g_799d18_e457a60[i].car;
        c->voice = k;
        c->slot = k;
        g_7df110[i] = k;
        k++;
    }
    for (int j = 0; j < n; j++)
        g_7de418_s457a60.slots[j].index = j;
}

KEEP_FUNCTION(FUN_457a60)

extern int g_7d6764;
extern short g_5a7ab4[];
unsigned short FUN_451350_s(int);
int FUN_44c940(int);
void FUN_4505a0(int);
float FUN_4505e0();
float FUN_4505f0_f(int);

// NONMATCHING: register allocation differs
void FUN_453370()
{
    short path[5] = {0, -1, -1, -1, -1};
    unsigned short i = 1;
    unsigned short node = 0;
    do
    {
        unsigned short r = FUN_451350_s(i - 1);
        if (r == 2)
            break;
        node = g_5a7ab4[r + node * 2];
        path[i] = node;
        i++;
    } while (i < 5);
    if (g_7d6764 == 0)
        i--;
    if (i > 0)
    {
        for (int k = 0; k < i; k++)
        {
            int c = FUN_44c940(path[k]);
            FUN_4505a0(k);
            c >= 4 ? FUN_4505e0() : FUN_4505f0_f(k);
        }
    }
    g_7d6764 = 0;
}

KEEP_FUNCTION(FUN_453370)

struct Car_44c530
{
    char pad[0x5c];
    int racing;
    char pad60[0x64 - 0x60];
    short pos;
    char pad66[0x2b0 - 0x66];
    float dist;
};

extern Car_44c530 *g_799d18_c44c530;
extern float g_7d3184;
extern float g_7d2e6c;

// NONMATCHING: block layout differs
int FUN_44c530()
{
    Car_44c530 *me = g_799d18_c44c530;
    if (me->racing == 0 || me->pos >= 240)
    {
        g_7d3184 = 1.0f;
        return 0;
    }
    if (me->pos <= 132)
    {
        g_7d3184 = 0.0f;
        g_7d2e6c = -1.0f;
        return 1;
    }
    float start = g_7d2e6c;
    if (start < 0.0f)
    {
        start = me->dist;
        g_7d2e6c = start;
    }
    float len;
    if (g_780258 == 3 || g_780258 == 4)
        len = 0.0799999982f;
    else
        len = 0.200000003f;
    float t = (me->dist - start) / len;
    g_7d3184 = t;
    if (t < 0.0f)
    {
        g_7d3184 = 0.0f;
        return 1;
    }
    if (t > 1.0f)
    {
        g_7d3184 = 1.0f;
        return 0;
    }
    return 1;
}

KEEP_FUNCTION(FUN_44c530)

struct Pad_451b40
{
    int a;
    int b;
    int c;
    int d;
    float x;
    float y;
    int pad18;
    float dx;
    float dy;
    char pad24[0x90 - 0x24];
};


void FUN_451b40(Pad_451b40 *pads)
{
    for (int i = 0; i < 2; i++)
    {
        Spec_44c420 s;
        if (i == 0)
            FUN_44c420(&s, i);
        else
            FUN_44c420(&s, 1);
        float k = 0.0002617994f;
        pads[i].dx = s.x;
        pads[i].dy = s.y;
        pads[i].a = s.a;
        pads[i].b = s.b;
        pads[i].c = s.c;
        pads[i].d = s.d;
        pads[i].x += s.x * k;
        pads[i].y += s.y * k;
    }
    if (pads[0].a == pads[1].a)
        pads[1].a = -1;
    if (pads[0].b == pads[1].b)
        pads[1].b = -1;
    if (pads[0].c == pads[1].c)
        pads[1].c = -1;
    if (pads[0].d == pads[1].d)
        pads[1].d = -1;
}

KEEP_FUNCTION(FUN_451b40)

struct Entry_4568e0
{
    unsigned int head;
    Item_456ae0 *item;
    int id;
    char padc[0x48 - 0xc];
    unsigned int score;
    int who;
    int when;
    char pad54[0x58 - 0x54];
    int time;
    char pad5c[0x6c - 0x5c];
};

struct Bank_4568e0
{
    Entry_4568e0 e[8];
    char pad360[0x370 - 0x360];
    int last;
    unsigned int hits;

    bool FUN_4568e0(unsigned int best, int *who, int bump);
};

// NONMATCHING: register allocation of the final update differs
bool Bank_4568e0::FUN_4568e0(unsigned int best, int *who, int bump)
{
    if (bump)
    {
        hits++;
        last = *who;
        if (hits > best)
            best++;
    }
    int when = g_7f1938;
    for (unsigned int i = 0; i < e[0].head; i++)
    {
        int age = g_7f1938 - e[i].time;
        if (!FUN_4f53b0())
            age = 0;
        if (e[i].item->id == e[i].id && (e[i].item->kind == 3 || e[i].item->kind == 4) && age < 255 && best < e[i].score)
        {
            best = e[i].score;
            *who = e[i].who;
            when = e[i].when;
        }
    }
    int k = (unsigned char)g_7dd138;
    if (e[k].score < best)
    {
        e[k].score = best;
        e[k].who = *who;
        e[k].when = when;
        return true;
    }
    return false;
}

KEEP_METHOD(bool, Bank_4568e0, FUN_4568e0, (unsigned int, int *, int))

struct Info_44dc70
{
    char pad[0x10];
    int laps;
};

struct Obj_44c8d0
{
    char pad[8];
    int value;
};

extern Info_44dc70 *g_7d3188_i44dc70;
extern int g_635f2c;
extern int g_635f30;
extern short g_7d2e98[];
extern short g_636904[];
char FUN_48b1a0();
Obj_44c8d0 *FUN_44c8d0(int);
int FUN_43f960();
unsigned char FUN_456d60();

__forceinline int CourseValue_44dc70(int course)
{
    if (g_635f2c == course)
        return g_635f30;
    Obj_44c8d0 *o = FUN_44c8d0(course);
    int v = 0;
    if (o)
        v = o->value;
    g_635f2c = course;
    g_635f30 = v;
    return v;
}

int FUN_44dc70(int mode, int sel, int lane)
{
    char net = FUN_48b1a0();
    if (g_7d3188_i44dc70->laps)
        return g_7d3188_i44dc70->laps * 60;
    char row;
    if (mode == 1)
        row = 0;
    else if (mode == 2 || mode == 5)
        row = 1;
    else if (mode == 0 || mode == 7)
        row = 2;
    else
        row = 0;
    int base;
    if (sel >= 0 && sel < 15)
    {
        base = FUN_44c940(sel);
    }
    else
    {
        sel = 14;
        base = CourseValue_44dc70(sel);
    }
    int t = g_7d2e98[(row * 15 + base) * 5 + lane];
    if (!FUN_43f960() && FUN_456d60() <= 1)
        t += g_636904[sel];
    if (net != 1 && base != 0)
        t += 60;
    return t;
}

KEEP_FUNCTION(FUN_44dc70)

struct View_451c20
{
    char pad0[0xc];
    int light;
    char pad10[0x40 - 0x10];
    float level;
    char pad44[0x50 - 0x44];
    float mat[16];
};

struct Cams_451c20
{
    View_451c20 views[2];
};

extern Cams_451c20 *g_79f6dc_c451c20;
int FUN_411220();
void FUN_409f90(int);
void FUN_40a190(float *);
void FUN_4044f0(int, int, int, int, int);
void FUN_405360(int, int, int, int, int, int);
void FUN_4056d0(int, float, int, int);
void FUN_404540();

void FUN_451c20()
{
    Cams_451c20 *c = g_79f6dc_c451c20;
    FUN_409f90(FUN_411220());
    for (int i = 0; i < 2; i++)
    {
        View_451c20 *v = &c->views[i];
        if (v->level > 1.1920929e-07f && v->light != -1)
        {
            FUN_40a190(v->mat);
            if (i == 0)
            {
                FUN_4044f0(0, 0, 0, 8, 15);
                FUN_4044f0(1, 0, 0, 8, 15);
                FUN_405360(v->light, 1, 0, 0, -1, 0);
            }
            else
            {
                int dim = v->level < 1.0f;
                FUN_4044f0(0, dim, 0, 8, 15);
                FUN_4044f0(1, dim, 0, 8, 15);
                FUN_4056d0(v->light, v->level, 0, -1);
            }
        }
    }
    FUN_404540();
    FUN_40a010();
}

KEEP_FUNCTION(FUN_451c20)

struct Course_44ca00
{
    int id;
};

struct Info_44ca00
{
    char pad[0x14];
    Course_44ca00 *course;
    char pad18[0x24 - 0x18];
    int sky;
    int sea;
};

struct Pal_7d33bc
{
    int index;
    char pad[0x74];
};

struct Fog_5d540c
{
    int a;
    int b;
    int c;
    int d;
    int e;
};

struct Sky_5d4fdc
{
    int a;
    int b;
    int c;
    int d;
};

extern Info_44ca00 *g_7d3188_i44ca00;
extern Pal_7d33bc *g_7d33bc;
extern const Fog_5d540c g_5d540c[];
extern const Sky_5d4fdc g_5d4fdc[];
extern int g_63685c;
extern int g_636860;
extern int g_636864;
extern int g_636868;
extern int g_63686c;
extern int g_636870;
extern int g_636874;
extern int g_636878;
extern int g_636894;
extern int g_63689c;
extern int g_6368a4;
extern int g_6368ac;
bool FUN_48b310();
bool FUN_48b350();

// NONMATCHING: store scheduling differs
void FUN_44ca00()
{
    Course_44ca00 *cs = g_7d3188_i44ca00->course;
    int a;
    if (g_7d3188_i44ca00->sky == -1)
        a = 0x42;
    else
        a = g_7d33bc[g_7d3188_i44ca00->sky].index;
    int b;
    if ((FUN_48b310() && FUN_48b350()) || g_7d3188_i44ca00->sea == -1)
        b = 0x42;
    else
        b = g_7d33bc[g_7d3188_i44ca00->sea].index;
    g_63685c = g_5d540c[cs->id].a;
    g_636860 = g_5d4fdc[a].a;
    g_636864 = g_5d540c[cs->id].c;
    g_636868 = g_5d4fdc[a].c;
    g_63686c = g_5d540c[cs->id].b;
    g_636870 = g_5d4fdc[b].b;
    g_636874 = g_5d540c[cs->id].d;
    g_636878 = g_5d4fdc[b].c;
    g_636894 = g_5d4fdc[a].a;
    g_63689c = g_5d4fdc[a].c;
    g_6368a4 = g_5d4fdc[b].b;
    g_6368ac = g_5d4fdc[b].c;
}

KEEP_FUNCTION(FUN_44ca00)

struct Net_7e16f8
{
    int pad0;
    unsigned int low : 3;
    unsigned int owner : 4;
    unsigned int host : 4;
    char pad8[0x85c - 8];
};

struct Car_4551e0
{
    int id;
    unsigned int flags;
    char pad8[0xdc8 - 8];
    char group;
    char state;
};

struct Entry_4551e0
{
    Car_4551e0 *car;
    char pad[0x38];
};

extern Net_7e16f8 g_7e16f8_n4551e0[];
extern Entry_4551e0 g_799d18_e4551e0[];
void FUN_440bb0(int, void (*)());
void FUN_47e780();
void FUN_4758c0();

// NONMATCHING: block layout of the owner branches differs
void FUN_4551e0()
{
    for (unsigned int i = g_680ad4 + 8; i < 32; i++)
    {
        Car_4551e0 *car = g_799d18_e4551e0[i - 8].car;
        Net_7e16f8 *n = &g_7e16f8_n4551e0[car->id - 8];
        if (!(n->owner != n->host))
        {
            if ((char)n->owner == g_7df10b)
            {
                FUN_440bb0(car->id, FUN_47e780);
                car->flags &= ~2;
            }
            else
            {
                FUN_440bb0(car->id, FUN_4758c0);
                car->flags |= 2;
            }
        }
        else
        {
            if (n->host == g_7df10b)
            {
                FUN_440bb0(car->id, FUN_47e780);
                car->flags &= ~2;
            }
            else
            {
                FUN_440bb0(car->id, FUN_4758c0);
                car->flags |= 2;
            }
            car->state = car->group = n->host;
        }
    }
}

KEEP_FUNCTION(FUN_4551e0)

struct Name_456560
{
    char c[16];
};

struct Peer_456560
{
    unsigned short id;
    char pad2[0x20 - 2];
    Name_456560 name;
    char pad30[0x80 - 0x30];
    int car;
    char pad84[0x94 - 0x84];
    char team;
    char pad95[3];
    char lane;
};

struct Src_456560
{
    int id;
    int pad4;
    Name_456560 name;
    char team;
    char lane;
    short pad1a;
    int car;
};

struct Lobby_456560
{
    char pad[0x14];
    int count;
    Peer_456560 *list[16];
};

struct Slot_456560
{
    Peer_456560 *peer;
    int key;
    char active;
    char team;
    char lane;
    Name_456560 name;
    char b1b;
    int car;
    char pad20[0x54 - 0x20];
    int time;
    char pad58[0x6c - 0x58];

    void FUN_456560(Src_456560 *s);
};

extern Lobby_456560 *g_7d68ac_l456560;
extern char g_5a91c0[];
extern char g_5a91e4[];
void FUN_580f92(const char *, const char *);

// NONMATCHING: the EXE reloads the lobby pointer instead of keeping it in a register
void Slot_456560::FUN_456560(Src_456560 *s)
{
    memset(this, 0, sizeof(*this));
    key = s->id;
    peer = 0;
    if (g_7d68ac_l456560)
    {
        for (int i = 0; i < g_7d68ac_l456560->count; i++)
        {
            if (g_7d68ac_l456560->list[i]->id == s->id)
            {
                peer = g_7d68ac_l456560->list[i];
                if (peer)
                {
                    FUN_580f92(g_5a91c0, peer->name.c);
                    team = peer->team;
                    lane = peer->lane;
                    car = peer->car;
                    name = peer->name;
                    goto done;
                }
                break;
            }
        }
    }
    FUN_580f92(g_5a91e4, s->name.c);
    peer = g_7d68ac_l456560->list[0];
    team = s->team;
    lane = s->lane;
    car = s->car;
    name = s->name;
done:
    b1b = 0;
    time = g_7f1938;
    active = 1;
}

KEEP_METHOD(void, Slot_456560, FUN_456560, (Src_456560 *))

struct Mat_451a30
{
    float m[16];
};

struct View_451a30
{
    int light[3];
    int padc;
    float fade[3];
    int color[3];
    short a;
    short b;
    short c;
    short pad2e;
    float sx;
    float sy;
    int on;
    int f3c;
    float level;
    char pad44[0x50 - 0x44];
    Mat_451a30 mat;
};

struct Cams_451a30
{
    View_451a30 views[2];
};

extern int g_638668[3];
void FUN_407c30(int, int, int, int);
Mat_451a30 *FUN_44bea0_m();
Mat_451a30 *FUN_44beb0();

// NONMATCHING: the EXE iterates with a pointer to the fade shorts
void FUN_451a30(Cams_451a30 *c)
{
    FUN_407c30(0, 0, 0, 0);
    int i;
    for (i = 0; i < 2; i++)
        FUN_407c30(0, 2, i, 0);
    for (i = 0; i < 2; i++)
        FUN_407c30(0, 1, i, 0);
    FUN_407e40(0, 0, 0, 0.0f, 0.0f, 0.0f);
    for (int v = 0; v < 2; v++)
    {
        View_451a30 *w = &c->views[v];
        for (int k = 0; k < 3; k++)
        {
            w->fade[k] = 0.0f;
            w->color[k] = g_638668[k];
            w->light[k] = -1;
        }
        w->a = 0;
        w->b = 0;
        w->c = 0;
        w->sx = 1.0f;
        w->sy = 1.0f;
        w->level = 1.0f;
    }
    c->views[0].on = 1;
    c->views[0].f3c = 0;
    c->views[1].on = 0;
    c->views[1].f3c = 0;
    g_7d3a64 = 2;
    c->views[0].mat = *FUN_44bea0_m();
    c->views[1].mat = *FUN_44beb0();
}

KEEP_FUNCTION(FUN_451a30)

struct Player_455530
{
    char pad[0x12];
    short score;
    char pad14[0x20 - 0x14];
    char ranks[8];
};

struct Net_455530
{
    char pad[0x20];
    char ranks[8];
};

extern unsigned char g_7df10f_u;
extern unsigned char g_7df110_u[];
extern Net_455530 *g_7f1888_n455530;
Player_455530 *FUN_42e030_r(int);

// NONMATCHING: register allocation differs
int FUN_455530()
{
    char rank[8];
    short score[8];
    int i;
    for (i = 0; i < g_7df10f_u; i++)
    {
        score[i] = FUN_42e030_r(g_7df110_u[i])->score;
        if (score[i] < 0)
            score[i] = 0;
        rank[i] = 0;
    }
    int n = g_7df10f_u;
    for (i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (score[i] > score[j] || (score[i] == score[j] && i > j))
                rank[j]++;
        }
    }
    int ok = 1;
    if (g_7df108)
    {
        for (int k = 0; k < n; k++)
        {
            g_7df118[k] = rank[k];
            g_7f1888_n455530->ranks[k] = rank[k];
        }
        return 1;
    }
    for (i = 0; i < n; i++)
    {
        g_7f1888_n455530->ranks[i] = rank[i];
        Player_455530 *p = FUN_42e030_r(g_7df110_u[i]);
        for (int j = 0; j < g_7df10f_u; j++)
        {
            if (p->ranks[j] != rank[j])
                ok = 0;
        }
    }
    return ok;
}

KEEP_FUNCTION(FUN_455530)

struct Setup_458d10
{
    char pad[0x4f];
    unsigned char b4f;
    unsigned char b50;
    unsigned char b51;
    unsigned char b52;
    unsigned char b53;
    unsigned char b54;
};

extern Setup_458d10 *g_7f1888_s458d10;
extern Setup_458d10 *g_7e16c0;
extern int g_7c24c0;
extern int g_7c24bc;
int FUN_4532e0();
int FUN_4532f0();
int FUN_453300();
int FUN_453310();
void FUN_49a650();
void FUN_4532b0(int);
void FUN_453290(int);
void FUN_4532a0(int);
void FUN_4532c0(int);
void FUN_4532d0(int);
Setup_458d10 *FUN_42e030_s(int);

// NONMATCHING: evaluation order of the setup compares differs
int FUN_458d10()
{
    g_7f1888_s458d10->b52 = g_7c24c0;
    g_7f1888_s458d10->b4f = FUN_4532e0();
    g_7f1888_s458d10->b50 = FUN_4532f0();
    g_7f1888_s458d10->b51 = g_7c24bc;
    g_7f1888_s458d10->b53 = FUN_453300();
    g_7f1888_s458d10->b54 = FUN_453310();
    FUN_49a650();
    FUN_49a650_i(2);
    if (g_7df34c == 2)
    {
        FUN_4532b0(g_7e16c0->b52);
        FUN_453290(g_7e16c0->b50);
        FUN_4532a0(g_7e16c0->b51);
        FUN_4532c0(g_7e16c0->b53);
        FUN_4532d0(g_7e16c0->b54);
    }
    int same = 0;
    for (int i = 0; i < g_7df10a; i++)
    {
        Setup_458d10 *p = FUN_42e030_s(i);
        if (p->b52 == g_7c24c0 && p->b50 == FUN_4532f0() && p->b51 == g_7c24bc && p->b53 == FUN_453300() && p->b54 == FUN_453310())
            same++;
    }
    return same == g_7df10a;
}

KEEP_FUNCTION(FUN_458d10)

extern int g_5a3c88[];
extern char *g_636934[];
extern char *g_636944[];
extern char *g_63694c[];
extern char *g_636988[];
extern char *g_636990[];
extern int g_7d33c8;

void FUN_44c680(char *buf, int unused, int mode, unsigned int course, int lap, int part)
{
    int kind;
    int sub = course;
    if (course >= 60)
    {
        kind = g_5a3c88[course];
        sub = 0;
    }
    else if (course >= 45)
    {
        sub = course - 45;
        kind = 2;
    }
    else if (course >= 30)
    {
        sub = course - 30;
        kind = 3;
    }
    else if (course >= 15)
    {
        sub = course - 15;
        kind = 0;
    }
    else
    {
        kind = 1;
    }
    strcpy(buf, "\\OCP\\");
    strcat(buf, "ocp");
    strcat(buf, g_636934[kind]);
    strcat(buf, g_636944[mode]);
    strcat(buf, g_63694c[sub]);
    if (mode == 0 && lap == 1 && g_7d33c8 == 1)
        lap = 2;
    strcat(buf, g_636988[lap]);
    strcat(buf, g_636990[part]);
    strcat(buf, "_tgt.sz");
}

KEEP_FUNCTION(FUN_44c680)

struct Course_44cd30
{
    int id;
    char pad4[0x60 - 4];
    int model;
};

struct Info_44cd30
{
    char pad[0x14];
    Course_44cd30 *course;
};

struct Car_44cd30
{
    char pad[0x5c];
    int racing;
    char pad60[0x64 - 0x60];
    short pos;
    char pad66[0x68 - 0x66];
    int track;
};

struct Model_44cd30
{
    int single;
    int pad4;
    int parts[1];
};

struct Desc_448810
{
    char pad[0xc];
    int count;
};

extern Info_44cd30 *g_7d3188_i44cd30;
extern Car_44cd30 *g_799d18_c44cd30;
extern int g_7d2e88;
extern int g_7d2e60;
extern int g_7d2e80;
extern Model_44cd30 **g_7d3070;
extern int g_5d4ed0[];
void FUN_4044e0(int);
void FUN_40a170(float *);
void FUN_405360_p(int, int, char *, int, int, int);
unsigned short FUN_44b8d0(Car_44cd30 *);
Desc_448810 *FUN_448810(int);
int FUN_451350(int);

void FUN_44cd30()
{
    Course_44cd30 *cs = g_7d3188_i44cd30->course;
    Car_44cd30 *me = g_799d18_c44cd30;
    int racing = me->racing;
    FUN_409ef0();
    FUN_4044e0(6);
    if (racing)
    {
        if (g_7d2e88 != 20)
            goto end;
        int id = g_7d2e60;
        if (id == 0x223)
            goto end;
        int key = id << 16;
        int r = FUN_451350(FUN_44c940(me->track));
        short pos = me->pos;
        FUN_44c940(me->track);
        FUN_40a170(g_7d3190);
        if (pos < 148)
            FUN_405360_p(key, 0, 0, 0, -1, 0);
        if (pos <= 28)
            goto end;
        if (r == 1)
            FUN_405360_p(key | 2, 0, 0, 0, -1, 0);
        else if (r == 0)
            FUN_405360_p(key | 1, 0, 0, 0, -1, 0);
    }
    else
    {
        if (g_7d2e80 < 14 || !g_7d3070)
            goto end;
        Model_44cd30 *m = *g_7d3070;
        unsigned short sel = FUN_44b8d0(me);
        FUN_40a170(g_7d2da0);
        if (m->single)
        {
            FUN_405360_p(cs->model << 16, 0, (char *)m + ((int *)m)[sel], 0, -1, 0);
        }
        else
        {
            int n = FUN_448810(cs->model)->count;
            int key = cs->model << 16;
            for (int i = 0; i < n; i++)
            {
                char *part = (char *)m + m->parts[i];
                FUN_405360_p(i | key, 0, part + ((int *)part)[sel], 0, -1, 0);
            }
        }
        int t = g_5d4ed0[cs->id];
        if (t != -1)
            FUN_405360_p(t, 0, 0, 0, -1, 0);
    }
end:
    FUN_4044e0(7);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_44cd30)

struct Car_451e90
{
    char pad[0x64];
    short pos;
};

extern Car_451e90 *g_799d18_c451e90;
Mat_451dd0 *FUN_44bea0_c();
short FUN_44c610();

// NONMATCHING: block layout differs
int FUN_451e90()
{
    if (g_7d33b4)
        return 0;
    Cam_79f6dc *c = g_79f6dc;
    int ret = 1;
    switch (g_7d3a64)
    {
    case 0:
        if (g_799d18_c451e90->pos < FUN_44c610())
            return ret;
        c->cur = *FUN_44bea0_c();
        ret = 1;
        g_7d3a64 = ret;
    case 1:
    {
        short full = g_638664;
        if (c->wb8 > 0)
        {
            c->fc0 = (float)c->wb8 / (float)(full / 3);
            if (--c->wb8 <= 0)
            {
                c->fc0 = 0.0f;
                c->fc8 = 0;
                c->fcc = 1;
                c->f3c = 1;
            }
        }
        else if (c->wba > 0)
        {
            c->fc4 = (float)c->wba / (float)(full / 3);
            if (--c->wba <= 0)
            {
                c->fc4 = 0.0f;
                c->fcc = 0;
                c->f3c = 1;
                c->f38 = 1;
            }
        }
        else if (c->w2a > 0)
        {
            c->f34 = (float)c->w2a / (float)(full / 3);
            if (--c->w2a <= 0)
            {
                c->f34 = 0.0f;
                c->f3c = 0;
                c->f38 = 1;
                ret = 0;
                g_7d3a64 = 2;
                goto fade;
            }
        }
        else
        {
            goto fade;
        }
        ret = 1;
    fade:
        c->fd0 = (float)c->wbc / (float)full;
        if (--c->wbc <= 0)
            c->fd0 = 0.0f;
        return ret;
    }
    }
    return 0;
}

KEEP_FUNCTION(FUN_451e90)

// NONMATCHING: the EXE keeps the loop unrotated
void FUN_44fd00()
{
    Node_7d34d0 *n = g_7d34d0;
next:
    if (n < g_7d3650)
    {
        FUN_44fbe0(n);
        n++;
        goto next;
    }
}
