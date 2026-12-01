// Game functions of the m7 share (first batch).
#include "matching.h"
#include <new>

typedef unsigned long DWORD;

struct Vec3_m7a
{
    float x, y, z;
};

void FUN_49a650();
void FUN_4249f0(int);
void FUN_40a170(void *);
void FUN_40a7d0(Vec3_m7a *, const Vec3_m7a *);
int __cdecl rand();

// operator delete[] wrapper
void FUN_51f750(void *p)
{
    operator delete[](p);
}
KEEP_FUNCTION(FUN_51f750)

// ---------------------------------------------------------------- 51bb10

struct Sprite_51bb10
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Key_51bb10
{
    int a, b, c;
};

struct Anim_51bb10
{
    Key_51bb10 *keys;
    Sprite_51bb10 sprite;
    char pad8[0xa4];
    int count;
    volatile int cur;
    int next;
    int flags;
    float x;
    float y;
    char padc4[0x1c];
    float w;
    float h;

    void FUN_51bb10();
};

void Anim_51bb10::FUN_51bb10()
{
    if (count > next)
    {
        cur = next;
        next = 1 + next;
        int i = cur * 2 + 2;
        sprite.FUN_465250();
        Key_51bb10 *k = &keys[i];
        sprite.FUN_465860(k->a, k->b, k->c, flags, 3, x, y, w, h, 1.0f, 0);
        sprite.FUN_465970();
        FUN_4249f0(1);
    }
}
KEEP_METHOD(void, Anim_51bb10, FUN_51bb10, ())

// ---------------------------------------------------------------- 516550

struct Buffer_516550
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_516550(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }
};

struct Writer_516550 : Buffer_516550
{
    virtual void write(const void *p, int size);

    char storage[0x518];

    Writer_516550() : Buffer_516550(storage, 0x518)
    {
    }
};

inline void put8(Writer_516550 *s, unsigned char v)
{
    s->write(&v, 1);
}

struct Peer_516550
{
    void FUN_4f4ed0(Writer_516550 *w);
};

struct Slot_5155a0
{
    int value;
    char pad[0x84];
};

struct Player_516550
{
    unsigned short key;
    char pad2[0x46];
    unsigned char id;
    char pad49[0xf];
    Slot_5155a0 slots[4];
};

struct Net_516550
{
    char pad[0x14];
    int count;
    Player_516550 *list[16];
    Player_516550 *self;
    Peer_516550 *peer;
};

extern Net_516550 *g_7d68ac;
Net_516550 **g_7d68ac_addr_m7_a = &g_7d68ac;
extern int g_7d68a4;

void FUN_516550()
{
    Writer_516550 w;
    put8(&w, 0x16);
    put8(&w, g_7d68a4);
    put8(&w, g_7d68ac->self->id);
    g_7d68ac->peer->FUN_4f4ed0(&w);
}

// ---------------------------------------------------------------- 5155a0

struct Reader_5155a0
{
    int f0;
    int size;
    int f8;
    int pos;

    void FUN_491860(void *dst, int size);
};


char FUN_5155a0(Reader_5155a0 *r)
{
    char ok = 1;
    int i = 0;
    while (r->pos < r->size)
    {
        int key;
        int value;
        r->FUN_491860(&key, 2);
        r->FUN_491860(&value, 4);
#define n g_7d68ac
        for (; i < n->count; i++)
        {
            if ((unsigned short)(key & 0xfffc) <= n->list[i]->key)
                break;
        }
        if (i < n->count && (unsigned short)(key & 0xfffc) == n->list[i]->key)
        {
            Player_516550 *e = n->list[i];
            if (e != n->self)
                e->slots[key & 3].value = value;
        }
        else
            ok = 0;
    }
#undef n
    return ok;
}
KEEP_FUNCTION(FUN_5155a0)

// ---------------------------------------------------------------- 514ec0

struct Src_514ec0
{
    int key;
    int id;
    int f8;
    Vec3_m7a pos;
    int f18;
    int f1c;
};

struct Dst_514ec0
{
    int id;
    Vec3_m7a pos;
    int f10;
    int f14;
    int f18;
};

struct Model_514ec0
{
    float *FUN_4f1ec0(int key);
};

void FUN_514ec0(Model_514ec0 *model, Src_514ec0 *src, Dst_514ec0 *dst)
{
    if (!src)
    {
        dst->id = 0;
        return;
    }
    for (; src->id; src++, dst++)
    {
        if (src->key != -1)
        {
            float *m = model->FUN_4f1ec0(src->key);
            if (!m)
                break;
            FUN_40a170(m);
            FUN_40a7d0(&dst->pos, &src->pos);
        }
        else
        {
            Vec3_m7a *o = &dst->pos;
            *o = src->pos;
        }
        dst->id = src->id;
        dst->f10 = src->f8;
        dst->f14 = src->f18;
        dst->f18 = src->f1c;
    }
    dst->id = 0;
}
KEEP_FUNCTION(FUN_514ec0)

// ---------------------------------------------------------------- 5084f0

struct Entry_5084f0
{
    int f0;
    int id;
    char pad8[0x1c];
    float f24;
    int f28;
};

struct Info_5084f0
{
    char pad[0x74];
    Entry_5084f0 *table;
};

struct Obj_5084f0
{
    short id;
    char pad[0x56];
    Info_5084f0 *info;
};

struct Slot_5084f0
{
    float a;
    float b;
    float c;
    float d;
    char pad[0x10];
};

struct Hooks_5084f0
{
    char pad[0x1c];
    Slot_5084f0 slots[1];

    void FUN_5219b0(Entry_5084f0 *e, int id);
    void FUN_5084f0(Obj_5084f0 *o);
};

extern int g_85b350;

// NONMATCHING: 0.98: EXE bumps the entry offset before the slot pointer; pointer-in-header variant is worse
void Hooks_5084f0::FUN_5084f0(Obj_5084f0 *o)
{
    g_85b350 = 0;
    Info_5084f0 *info = o->info;
    for (int i = 0; info->table; i++)
    {
        Entry_5084f0 *e = &info->table[i];
        if (e->id == -1)
            break;
        FUN_5219b0(e, o->id);
        Slot_5084f0 *s = &slots[i];
        s->a = 0.0f;
        s->d = 0.0f;
        if (info->table[i].f28 == 0)
        {
            s->b = 1.6f;
            s->c = info->table[i].f24;
        }
        else
        {
            s->b = 4.8f;
            s->c = 0.0f - info->table[i].f24;
        }
    }
}
KEEP_METHOD(void, Hooks_5084f0, FUN_5084f0, (Obj_5084f0 *))

// ---------------------------------------------------------------- 50bf30

struct Ids_50bf30
{
    int v[6];
    void clear()
    {
        for (int k = 0; k < 6; k++)
            v[k] = -1;
    }
};

struct Entry_50bf30
{
    Ids_50bf30 ids;
    int f18;
    char f1c;
    char f1d;
    char pad1e[2];
    int f20;
    char f24;
    char pad25;
    short f26;
    short f28;
    char f2a;
    char pad2b;
};

struct Board_50bf30
{
    char pad0[0xc];
    Entry_50bf30 a[50];
    Entry_50bf30 b[50];
    char pad[0x1204 - 0x8a4 - 50 * 0x2c];
    int f1204;

    void FUN_50bf30();
};

inline void clear_50bf30(Ids_50bf30 *p)
{
    p->v[0] = -1;
    p->v[1] = -1;
    p->v[2] = -1;
    p->v[3] = -1;
    p->v[4] = -1;
    p->v[5] = -1;
}

// NONMATCHING: 0.46: EXE stores the six -1 ids through a copied element pointer (ebp) and rematerialises -1; inline clear helpers do not reproduce it
void Board_50bf30::FUN_50bf30()
{
    FUN_49a650();
    f1204 = 0;
    int i;
    for (i = 0; i < 50; i++)
    {
        Entry_50bf30 *e = &a[i];
        e->f20 = 0;
        e->ids.clear();
        e->f24 = 0;
        e->f1c = 0;
        e->f1d = 0;
        e->f26 = -1;
        e->f28 = 0;
        e->f2a = 0;
        e->f18 = 1;
    }
    for (i = 0; i < 50; i++)
    {
        Entry_50bf30 *e = &b[i];
        e->f20 = 1;
        e->ids.clear();
        e->f24 = 0;
        e->f1c = 0;
        e->f1d = 0;
        e->f26 = -1;
        e->f28 = 0;
        e->f2a = 0;
        e->f18 = 1;
    }
}
KEEP_METHOD(void, Board_50bf30, FUN_50bf30, ())

// ---------------------------------------------------------------- 50ecc0

struct Rule_50ecc0
{
    int id;
    int kind;
};

struct Src_50ecc0
{
    char pad[0x58];
    Rule_50ecc0 *rule;
};

struct Race_50ecc0
{
    char pad[0x80];
    Src_50ecc0 *src;
    char pad84[0x7660 - 0x84];
    int active;
};

struct Board_50ecc0
{
    int f0;
    Race_50ecc0 *race;
    int id;

    void FUN_50e460(Src_50ecc0 *);
    void FUN_50e4e0(Src_50ecc0 *);
    void FUN_50e4e0_b(Src_50ecc0 *);
    void FUN_50e4e0_c(Src_50ecc0 *);
    void FUN_50e4e0_d(Src_50ecc0 *);
    void FUN_50e9a0(Src_50ecc0 *);
    void FUN_50e9a0_b(Src_50ecc0 *);
    void FUN_50ecc0();
};

// NONMATCHING: 0.72: EXE tests race->active through a spilled edi and reloads src->rule before the switch; four separate FUN_50e4e0 blocks (ICF names used)
void Board_50ecc0::FUN_50ecc0()
{
    FUN_49a650();
    Race_50ecc0 *r = race;
    if (!r || !r->src || !r->src->rule || !r->active)
        return;
    if (r->src->rule->id != id)
        return;
    switch (r->src->rule->kind)
    {
    case 0:
        FUN_50e460(r->src);
        return;
    case 1:
        FUN_50e4e0(r->src);
        return;
    case 2:
        FUN_50e4e0_b(r->src);
        return;
    case 3:
        FUN_50e4e0_c(r->src);
        return;
    case 4:
        FUN_50e4e0_d(r->src);
        return;
    case 5:
        FUN_50e9a0(r->src);
        return;
    case 6:
        FUN_50e9a0_b(r->src);
        return;
    }
}
KEEP_METHOD(void, Board_50ecc0, FUN_50ecc0, ())

// ---------------------------------------------------------------- 516d10

struct INTERFACE_INFO_m7
{
    int flags;
    short family1;
    unsigned short port1;
    unsigned long addr;
    char pad1[16];
    short family2;
    unsigned short port2;
    unsigned long bcast;
    char pad2[16];
    short family3;
    unsigned short port3;
    unsigned long mask;
    char pad3[16];
};

extern "C" __declspec(dllimport) int __stdcall WSAIoctl(unsigned int, DWORD, void *, DWORD, void *, DWORD,
                                                         DWORD *, void *, void *);
extern "C" __declspec(dllimport) int __stdcall WSAGetLastError();
extern "C" __declspec(dllimport) char *__stdcall inet_ntoa(unsigned long);

extern INTERFACE_INFO_m7 g_85afb8[10];

struct Lan_516d10
{
    int count;

    char FUN_516d10(unsigned int s);
};

char Lan_516d10::FUN_516d10(unsigned int s)
{
    if (s == (unsigned int)-1)
    {
        count = 0;
        return 0;
    }
    DWORD bytes = 0;
    if (WSAIoctl(s, 0x4004747f, 0, 0, g_85afb8, sizeof(g_85afb8), &bytes, 0, 0) < 0)
    {
        WSAGetLastError();
        return 0;
    }
    count = bytes / sizeof(INTERFACE_INFO_m7);
    if (count == 0)
        return 0;
    for (int i = 0; i < count; i++)
    {
        inet_ntoa(g_85afb8[i].addr);
        inet_ntoa(g_85afb8[i].bcast);
        inet_ntoa(g_85afb8[i].mask);
    }
    return 1;
}
KEEP_METHOD(char, Lan_516d10, FUN_516d10, (unsigned int))

// ---------------------------------------------------------------- 521a20

struct Seg_521a20
{
    int count;
    int a;
    int b;
    int relative;
    int lo;
    int hi;
    float t0;
    float t1;
};

struct Hook_521a20
{
    float time;
    int value;
    int f8;
    int fc;
    int a;
    int f14;
    int b;
    char pad[0x10];
};

extern Hook_521a20 g_85b358[];

struct Hooks_521a20
{
    void FUN_521a20(Seg_521a20 *s, short *base);
};

void Hooks_521a20::FUN_521a20(Seg_521a20 *s, short *base)
{
    float dt = (s->t1 - s->t0) / (float)s->count;
    float t = s->t0;
    float dv = (float)(s->hi - s->lo) / (float)s->count;
    float v = (float)s->lo;
    if (s->relative)
        v = (float)*base + v;
    for (int i = 0; i < s->count; i++)
    {
        g_85b358[g_85b350].a = s->a;
        g_85b358[g_85b350].b = s->b;
        g_85b358[g_85b350].f14 = -1;
        g_85b358[g_85b350].value = (int)v;
        g_85b358[g_85b350].time = t;
        g_85b358[g_85b350].fc = 0;
        t += dt;
        v += dv;
        if (++g_85b350 > 250)
            break;
    }
}
KEEP_METHOD(void, Hooks_521a20, FUN_521a20, (Seg_521a20 *, short *))

// ---------------------------------------------------------------- 4fed60

struct Nibbles_4fed60
{
    unsigned short a : 4;
    unsigned short b : 4;
    unsigned short c : 4;
    unsigned short d : 4;
};

struct Pad_4fed60
{
    char pad0[0x36e];
    Nibbles_4fed60 keys[0x43];
    unsigned char flags;

    void FUN_4fed60(int i, int part, int v);
};

void Pad_4fed60::FUN_4fed60(int i, int part, int v)
{
    flags |= 2;
    switch (part)
    {
    case 0:
        keys[i].a = v;
        break;
    case 1:
        keys[i].b = v;
        break;
    case 2:
        keys[i].c = v;
        break;
    case 3:
        keys[i].d = v;
        break;
    }
}
KEEP_METHOD(void, Pad_4fed60, FUN_4fed60, (int, int, int))

// ---------------------------------------------------------------- 50da00

struct Rec_50da00
{
    char pad0[8];
    short id;
    char kind;
    char type;
    char pad[8];
};

struct Board_50da00
{
    void FUN_50da00(Rec_50da00 *r, int mode);
};

// NONMATCHING: 0.83: the EXE gives b (char, uninitialised for other modes) a stack home and frame 8; a is volatile here to keep its stack slot
void Board_50da00::FUN_50da00(Rec_50da00 *r, int mode)
{
    volatile int a;
    int b;
    switch (mode)
    {
    case 3:
        a = 4;
        b = 5;
        break;
    case 4:
        a = 3;
        b = 5;
        break;
    case 5:
        a = 4;
        b = 3;
        break;
    }
    for (int i = 0; i < 100; i++, r++)
    {
        if (r->id < 0)
            break;
        if (r->kind < 0)
            break;
        if ((float)(rand() & 0x7fff) * 3.0517578125e-05f < 0.5f)
            r->type = mode;
        else if (!(rand() & 1))
            r->type = b;
        else
            r->type = a;
    }
}
KEEP_METHOD(void, Board_50da00, FUN_50da00, (Rec_50da00 *, int))
