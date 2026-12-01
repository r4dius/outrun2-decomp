#include "matching.h"

struct Racer_454800
{
    char pad[0x2a];
    char ai;
    char pad2b[0x88 - 0x2b];
};

struct Peer_454800
{
    char pad[8];
    int state;
    char padc[0x18 - 0xc];
    int count;
    char pad1c[0x20 - 0x1c];
    Racer_454800 racers[1];
};

struct Session_454800
{
    char pad[0x14];
    int count;
    Peer_454800 *list[16];
    Peer_454800 *self;

    int FUN_454800(Racer_454800 **racers, Peer_454800 **peers, int flags, bool (*less)(Racer_454800 *, Peer_454800 *, Racer_454800 *, Peer_454800 *));
};

extern Session_454800 *g_7d68ac_s454800;
extern Session_454800 g_988dc8;
extern int g_7dd130;
extern Racer_454800 g_7dcbe0[];

int Session_454800::FUN_454800(Racer_454800 **racers, Peer_454800 **peers, int flags, bool (*less)(Racer_454800 *, Peer_454800 *, Racer_454800 *, Peer_454800 *))
{
    int n = 0;
    int bots = flags & 4;
    int max = bots ? 16 : 6;
    if (g_7d68ac_s454800 != &g_988dc8)
    {
        for (int i = 0; i < count; i++)
        {
            Peer_454800 *p = list[i];
            if (p->state == 0 || p->state == 7)
                continue;
            if (p == self && !(flags & 2))
                continue;
            for (int j = 0; j < p->count; j++)
            {
                Racer_454800 *r = &p->racers[j];
                if (r->ai && !(flags & 1))
                    continue;
                if (n >= max)
                    continue;
                if (racers)
                    racers[n] = r;
                if (peers)
                    peers[n] = p;
                n++;
            }
        }
    }
    if (bots)
    {
        for (int j = 0; j < g_7dd130; j++)
        {
            Racer_454800 *r = &g_7dcbe0[j];
            if (r->ai && !(flags & 1))
                continue;
            if (n >= max)
                continue;
            if (racers)
                racers[n] = r;
            if (peers)
                peers[n] = 0;
            n++;
        }
    }
    if (less)
    {
        bool sorted;
        do
        {
            sorted = true;
            for (int k = 0; k < n - 1; k++)
            {
                if (less(racers[k], peers[k], racers[k + 1], peers[k + 1]))
                {
                    Racer_454800 *t = racers[k];
                    racers[k] = racers[k + 1];
                    racers[k + 1] = t;
                    if (peers)
                    {
                        Peer_454800 *q = peers[k];
                        peers[k] = peers[k + 1];
                        peers[k + 1] = q;
                    }
                    sorted = false;
                }
            }
        } while (!sorted);
    }
    return n;
}

KEEP_METHOD(int, Session_454800, FUN_454800, (Racer_454800 **, Peer_454800 **, int, bool (*)(Racer_454800 *, Peer_454800 *, Racer_454800 *, Peer_454800 *)))

struct Obj_44c8d0_b
{
    char pad[8];
    int value;
};

struct Info_44cb00
{
    char pad[0x24];
    int sky;
    int sea;
};

struct Pal_44cb00
{
    int index;
    char pad[0x74];
};

struct Tone_5d4fd8
{
    int w;
    int a;
    int b;
    int c;
};

struct Setup_7d30bc
{
    int f0;
    int f4;
    char pad8[0x38 - 8];
    int f38;
    char pad3c[0x44 - 0x3c];
    int f44;
    char pad48[0x60 - 0x48];
    int f60;
    char pad64[0x78 - 0x64];
    int f78;
};

extern int g_7d2e80;
extern int g_7d2e88;
extern int g_7d2d80;
extern Info_44cb00 *g_7d3188_i44cb00;
extern Info_44cb00 *g_7d31dc_i44cb00;
extern Info_44cb00 g_7d30a8;
extern int g_7d30ac;
extern int g_635f2c;
extern int g_635f30;
extern int g_780258;
extern int g_7d2e5c;
extern int g_7d33ac;
extern const Setup_7d30bc *g_7d30bc_s44cb00;
extern const Setup_7d30bc *g_7d30c0;
extern int g_7d2e90;
extern int g_7d2e8c;
extern int g_7d2e78;
extern int g_7d3174;
extern int g_7d3060;
extern int g_7d31e0;
extern int g_7d31e4;
extern int g_7d2e60;
extern int g_7d2e58;
extern int g_7d3064;
extern char g_7d31d0;
extern int g_7d3074[13];
extern float g_7d3184;
extern int g_7d2e84;
extern int g_7d305c;
extern int g_7d33c8;
extern int g_7d33cc;
extern float g_7d2e6c;
extern int g_7d31d4;
extern Pal_44cb00 *g_7d33bc_p44cb00;
extern const Tone_5d4fd8 g_5d4fd8[];
extern int g_7d3170;
extern int g_7d31d8;
Obj_44c8d0_b *FUN_44c8d0_b(int);
void FUN_44c4b0();
void FUN_44bd50();
void FUN_46fc30(int);
bool FUN_48b310();
bool FUN_48b350();
void FUN_44ca00();

__forceinline int CourseValue_44cb00(int course)
{
    if (g_635f2c == course)
        return g_635f30;
    Obj_44c8d0_b *o = FUN_44c8d0_b(course);
    int v = 0;
    if (o)
        v = o->value;
    g_635f2c = course;
    g_635f30 = v;
    return v;
}

// NONMATCHING: the EXE hoists the setup loads above the stores (its globals are unaliased)
void FUN_44cb00()
{
    g_7d2e80 = 20;
    g_7d2e88 = 20;
    g_7d2d80 = 20;
    g_7d3188_i44cb00 = &g_7d30a8;
    g_7d31dc_i44cb00 = &g_7d30a8;
    int variant = g_780258;
    g_7d2e5c = 15;
    g_7d33ac = CourseValue_44cb00(g_7d30ac);
    const Setup_7d30bc *a = g_7d30bc_s44cb00;
    const Setup_7d30bc *b = g_7d30c0;
    g_7d2e90 = a->f4;
    g_7d2e8c = a->f0;
    if (variant == 0)
        g_7d2e78 = b->f4;
    else
        g_7d2e78 = b->f4;
    g_7d3174 = b->f0;
    g_7d3060 = a->f38;
    g_7d31e0 = b->f38;
    g_7d31e4 = a->f60;
    g_7d2e60 = b->f60;
    g_7d2e58 = a->f44;
    g_7d3064 = 0;
    g_7d31d0 = 0;
    FUN_44c4b0();
    FUN_44bd50();
    FUN_46fc30(1);
    for (int i = 0; i < 13; i++)
        g_7d3074[i] = 0;
    g_7d3074[6] = 1000;
    g_7d3184 = 1.0f;
    g_7d2e84 = 0;
    g_7d305c = 0;
    g_7d33c8 = 0;
    g_7d33cc = 0;
    g_7d2e6c = -1.0f;
    g_7d31d4 = a->f78;
    int sky;
    if (g_7d3188_i44cb00->sky == -1)
        sky = 0x42;
    else
        sky = g_7d33bc_p44cb00[g_7d3188_i44cb00->sky].index;
    g_7d3170 = g_5d4fd8[sky].w;
    int sea;
    if ((FUN_48b310() && FUN_48b350()) || g_7d3188_i44cb00->sea == -1)
        sea = 0x42;
    else
        sea = g_7d33bc_p44cb00[g_7d3188_i44cb00->sea].index;
    g_7d31d8 = g_5d4fd8[sea].w;
    FUN_44ca00();
}

KEEP_FUNCTION(FUN_44cb00)

struct Vec3_458810
{
    float x, y, z;
};

struct Quad_458810
{
    int a, b, c, d;
};

struct State_458810
{
    unsigned int pad0 : 8;
    unsigned int f8 : 1;
    unsigned int f9 : 1;
    unsigned int pad10 : 17;
    unsigned int f27 : 1;
    unsigned int f28 : 3;
    unsigned int top : 1;
    Vec3_458810 pos;
    int v10;
    int v14;
    int v18;
    short r1c;
    short r1e;
    short r20;
    short w22;
    int f24;
    int f28i;
    short w2c;
    short w2e;
    short w30;
    short w32;
    int f34;
    short w38;
    short w3a;
    int f3c;
    int f40;
    int f44;
    int f48;
    char b4c;
    char pad4d;
    short w4e;
    signed char b50;
    signed char b51;
    short pad52;
    Quad_458810 tail;
};

struct Player_458810
{
    char pad[0x7c];
    State_458810 st;
};

struct Car_458810
{
    int pad0;
    unsigned int pad0b : 8;
    unsigned int f8 : 1;
    unsigned int f9 : 1;
    unsigned int pad10 : 17;
    unsigned int f27 : 1;
    unsigned int f28 : 3;
    unsigned int top : 1;
    char pad8[0x10 - 8];
    unsigned char slot;
    char pad11[0x13 - 0x11];
    char b13;
    Vec3_458810 pos;
    int v20;
    int v24;
    int v28;
    short r2c;
    short r2e;
    short r30;
    short w32;
    int f34;
    int f38;
    char pad3c[0x40 - 0x3c];
    short w40;
    short w42;
    short w44;
    short w46;
    int f48;
    short w4c;
    short w4e;
    int f50;
    int f54;
    int f58;
    Quad_458810 tail;
    char pad6c[0x260 - 0x6c];
    short w260;
    char pad262[0x2c8 - 0x262];
    float f2c8;
    float f2cc;
    float f2d0;
    float f2d4;
    char pad2d8[0x2f0 - 0x2d8];
    unsigned int g0 : 1;
    unsigned int g1 : 1;
    unsigned int g2 : 5;
    unsigned int g7 : 3;
    unsigned int g10 : 22;
    int pad2f4;
    float f2f8;
    char pad2fc[0xdbc - 0x2fc];
    int fdbc;
};

extern int g_78026c;
extern char g_7df108;
extern char g_7df109;
extern unsigned char g_7df110[];
Player_458810 *FUN_42e030_p458810(int);
float FUN_4f6580(unsigned char);

// NONMATCHING: the first flag copy uses eax/ecx the other way round
void FUN_458810(Car_458810 *car)
{
    if (g_78026c != 13 && g_78026c != 16)
        return;
    if (g_7df108 || g_7df109)
        return;
    State_458810 *st = &FUN_42e030_p458810(g_7df110[car->slot])->st;
    if (g_78026c != 16)
    {
        car->w32 = st->w22;
        car->b13 = st->b4c;
        car->f34 = st->f24 & 0xff;
        car->f38 = st->f28i & 0xff;
        car->f48 = st->f34;
        car->f58 = st->f44;
        car->w260 = st->w4e;
    }
    else
    {
        car->f8 = st->f8;
        car->f9 = st->f9;
        car->f27 = st->f27;
        car->f28 = st->f28;
        car->pos = st->pos;
        car->r2c = st->r1c;
        car->r2e = st->r1e;
        car->r30 = st->r20;
        car->v20 = st->v10;
        car->v24 = st->v14;
        car->v28 = st->v18;
        car->w32 = st->w22;
        car->w40 = st->w2c;
        car->w42 = st->w2e;
        car->w44 = st->w30;
        car->w46 = st->w32;
        car->f34 = st->f24 & 0xff;
        car->f38 = st->f28i & 0xff;
        car->f48 = st->f34;
        car->w4c = st->w38;
        car->w4e = st->w3a;
        car->f50 = st->f3c;
        car->f54 = st->f40;
        car->fdbc = st->f48;
        car->f58 = st->f44;
        car->b13 = st->b4c;
        car->w260 = st->w4e;
        if ((*(unsigned int *)st & 0x80000000) == 0x80000000 && !car->g1)
        {
            car->g0 = 1;
            car->g1 = 1;
            car->g2 = st->b50;
            car->g7 = st->b51;
            car->f2c8 = car->f2cc = FUN_4f6580(st->b50);
            car->f2d0 = 0.0f;
            car->f2d4 = 1.0f;
            car->f2f8 = 0.0f;
        }
    }
    car->tail = st->tail;
}

KEEP_FUNCTION(FUN_458810)
