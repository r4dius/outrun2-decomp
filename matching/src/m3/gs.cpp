// Game functions, m3 share (singletons).
#include "matching.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

struct Ent_m3gs
{
    unsigned short id;
    short w2;
    int a;
    int b;
};

extern Ent_m3gs g_6a5dc4[2];
extern Ent_m3gs g_84bd08[8];

void FUN_4efd20(Ent_m3gs *src, int flag)
{
    if (flag)
    {
        g_6a5dc4[0] = src[0];
        g_6a5dc4[1] = src[1];
        return;
    }
    Ent_m3gs *d = g_84bd08;
    for (int n = 0; src->id != 0xffff; n++)
    {
        if (n >= 7)
            break;
        *d++ = *src++;
    }
    d->id = 0xffff;
}

KEEP_FUNCTION(FUN_4efd20)

struct Sel_m3gs
{
    char pad0[0x1c];
    unsigned char b1c;
    signed char b1d;
    signed char b1e;
    unsigned char b1f;
    unsigned char b20;
    char pad21[3];
    unsigned char b24;
};

extern Sel_m3gs *g_799c28;
extern char g_65a7ac;
extern int g_65a7a8;

unsigned char FUN_455ad0();
signed char FUN_4591f0(int);
signed char FUN_4591c0(int);
void FUN_48b190(int);
void FUN_4c05f0(Sel_m3gs *);

// NONMATCHING: the EXE pops each call's argument separately (add esp,4 after FUN_48b190); ours merges the cleanup
void FUN_4f5150()
{
    Sel_m3gs *s = g_799c28;
    s->b1c = 0xff;
    s->b1d = FUN_4591f0(FUN_455ad0());
    s->b20 = rand() & 3;
    s->b1f = 1;
    s->b1e = FUN_4591c0(FUN_455ad0());
    s->b24 = 0xff;
    if (g_65a7ac == 1)
    {
        if ((g_65a7a8 & 0xff000000) == 0x1000000)
        {
            FUN_48b190(1);
            FUN_4c05f0(s);
            return;
        }
    }
    else if (s->b1d >= 15)
    {
        FUN_48b190(1);
        FUN_4c05f0(s);
        return;
    }
    FUN_48b190(0);
    FUN_4c05f0(s);
}

KEEP_FUNCTION(FUN_4f5150)

struct Buffer_m3gs
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_m3gs(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }

    unsigned char FUN_491840(int start, int end);
};

struct Writer_m3gs : Buffer_m3gs
{
    virtual void write(const void *p, int size);
    void FUN_491900(const char *src, int count);

    char storage[0x100];

    Writer_m3gs() : Buffer_m3gs(storage, 0x100)
    {
    }
};

struct Writer4k_m3gs : Buffer_m3gs
{
    virtual void write(const void *p, int size);

    char storage[0x1000];

    Writer4k_m3gs() : Buffer_m3gs(storage, 0x1000)
    {
    }
};

struct Writer4_m3gs : Buffer_m3gs
{
    virtual void write(const void *p, int size);
    void FUN_491b60(void *to, int a, int b);

    char storage[4];

    Writer4_m3gs() : Buffer_m3gs(storage, 4)
    {
    }
};

template <class W> inline void put8(W *s, unsigned char v)
{
    s->write(&v, 1);
}

template <class W> inline void put16(W *s, int v)
{
    s->write(&v, 2);
}

template <class W> inline void put16u(W *s, unsigned short v)
{
    s->write(&v, 2);
}

template <class W> inline void putf(W *s, float v)
{
    s->write(&v, 4);
}

template <class W> inline void put32(W *s, int v)
{
    s->write(&v, 4);
}

struct Out_m3gs
{
    virtual void write(const void *p, int size);

    char *buffer;
    int pos;
    int capacity;
    int length;
};

struct Peer_m3gs
{
    unsigned short id;
    char pad2[6];
    int state;
    char padc[0x244 - 0xc];
    char addr[0x298 - 0x244];
    Out_m3gs out;
    char pad2ac[0x7c4 - 0x2ac];
    int last;
    int sizes[8];
    int count;
    char pad7ec[0x858 - 0x7ec];
    int extra;

    void FUN_4f4cd0(int reason);
    void FUN_4f4d80();
    void FUN_4f4ed0(Writer_m3gs *w);
    void FUN_4f4ed0(Writer4k_m3gs *w);
};

struct Net_m3gs
{
    char pad0[0x14];
    int count;
    Peer_m3gs *peers[16];
    Peer_m3gs *self;
    Peer_m3gs *peer;
    char pad60[0x94 - 0x60];
    int f94;
};

extern Net_m3gs *g_7d68ac;
Net_m3gs **g_7d68ac_addr_gs = &g_7d68ac;
extern int g_7d68a4;
extern int g_850b18;

void FUN_4f55d0()
{
    Writer_m3gs w;
    put8(&w, 0x18);
    put8(&w, 2);
    put32(&w, g_7d68a4);
    put32(&w, g_850b18);
    g_7d68ac->peer->FUN_4f4ed0(&w);
}

KEEP_FUNCTION(FUN_4f55d0)

void Peer_m3gs::FUN_4f4ed0(Writer_m3gs *w)
{
    if (out.pos + w->pos + extra + (extra != 0) + count * 2 + 2 > out.capacity || count >= 8)
    {
        if (w->pos + 2 > out.capacity)
            return;
        FUN_4f4d80();
    }
    if (out.pos == 0)
    {
        int hdr = 0;
        out.write(&hdr, 2);
    }
    else
    {
        int len = out.pos - last;
        if (len < 0x100)
            out.buffer[last] |= 0x20;
        else
            out.buffer[last] |= 0x40;
        sizes[count] = len;
        count++;
    }
    last = out.pos;
    memcpy(out.buffer + out.pos, w->buffer, w->pos);
    out.pos += w->pos;
}

void (Peer_m3gs::*keep_Peer_m3gs_FUN_4f4ed0)(Writer_m3gs *) = static_cast<void (Peer_m3gs::*)(Writer_m3gs *)>(&Peer_m3gs::FUN_4f4ed0);

int FUN_455d40();
int FUN_4575b0(int key);
int FUN_457600(int id, char *buf, int a, int b);

void FUN_4f5b90()
{
    if (!g_7d68ac)
        return;
    Writer_m3gs w;
    put8(&w, 0x18);
    put8(&w, 0);
    put32(&w, FUN_455d40());
    for (int i = 0; i < g_7d68ac->count; i++)
    {
        Peer_m3gs *p = g_7d68ac->peers[i];
        if ((p->state == 3 || p->state == 4) && FUN_4575b0(p->id))
            p->FUN_4f4ed0(&w);
    }
}

KEEP_FUNCTION(FUN_4f5b90)

void FUN_4f5a60(int a, int b)
{
    char buf[256];
    if (!g_7d68ac)
        return;
    for (int i = 0; i < g_7d68ac->count; i++)
    {
        Peer_m3gs *p = g_7d68ac->peers[i];
        if (FUN_4575b0(p->id) && p != g_7d68ac->self)
        {
            g_7d68ac->f94 = 0;
            Writer_m3gs w;
            put8(&w, 0x17);
            int n = FUN_457600(p->id, buf, a, b);
            w.FUN_491900(buf, n);
            put8(&w, w.FUN_491840(0, w.length));
            p->FUN_4f4ed0(&w);
        }
    }
}

KEEP_FUNCTION(FUN_4f5a60)

extern int g_78024c;

void FUN_4f5c70(float f, unsigned char flag)
{
    if (!g_7d68ac)
        return;
    for (int i = 0; i < g_7d68ac->count; i++)
    {
        Peer_m3gs *p = g_7d68ac->peers[i];
        if (p->state == 1 || p->state == 2)
            continue;
        if (FUN_4575b0(p->id) == 1)
            continue;
        Writer_m3gs w;
        put8(&w, 0x18);
        put8(&w, 1);
        put32(&w, g_7d68ac->self->id);
        putf(&w, f);
        if (g_78024c == 2 || g_78024c == 3)
            put8(&w, flag | 0x80);
        else
            put8(&w, flag);
        p->FUN_4f4ed0(&w);
        return;
    }
}

KEEP_FUNCTION(FUN_4f5c70)

void FUN_4f5dc0(int a, int b, float c, int d)
{
    if (!g_7d68ac)
        return;
    Writer4k_m3gs w;
    put8(&w, 0x1c);
    put16(&w, FUN_455d40());
    put16(&w, a);
    put16(&w, b);
    putf(&w, c);
    put32(&w, d);
    for (int i = 0; i < g_7d68ac->count; i++)
    {
        Peer_m3gs *p = g_7d68ac->peers[i];
        if (p->state == 3 && FUN_4575b0(p->id) && p != g_7d68ac->self)
            p->FUN_4f4ed0(&w);
    }
}

KEEP_FUNCTION(FUN_4f5dc0)

void FUN_4f5f00(int a, float c, int d)
{
    if (!g_7d68ac)
        return;
    Writer4k_m3gs w;
    put8(&w, 0x1d);
    put16(&w, FUN_455d40());
    put16(&w, a);
    putf(&w, c);
    put32(&w, d);
    for (int i = 0; i < g_7d68ac->count; i++)
    {
        Peer_m3gs *p = g_7d68ac->peers[i];
        if (p->state == 3 && FUN_4575b0(p->id) && p != g_7d68ac->self)
            p->FUN_4f4ed0(&w);
    }
}

KEEP_FUNCTION(FUN_4f5f00)

void Peer_m3gs::FUN_4f4cd0(int reason)
{
    if (reason != 5)
    {
        Writer4_m3gs w;
        put16(&w, 2);
        put8(&w, 0x11);
        put8(&w, reason);
        for (int i = 6; i; i--)
            w.FUN_491b60(addr, 0, 0);
    }
    state = 7;
}

KEEP_METHOD(void, Peer_m3gs, FUN_4f4cd0, (int))

struct Vobj_m3gs
{
    virtual void vf0();
    virtual void vf1();
    virtual void vf2();
    virtual void vf3();
};

struct Input_m3gs : Vobj_m3gs
{
    char FUN_48cbb0();
};

struct Mover_m3gs
{
    void FUN_51bfd0();
};

struct Hud_m3gs
{
    void FUN_4ed3e0();
};

struct Card_m3gs
{
    void FUN_4e4a70();
    char pad[0x9e4];
};

struct Scr_m3gs
{
    char pad0[0x38];
    int total;
    int first;
    char pad40[0xf4 - 0x40];
    Mover_m3gs mover;
    char padf5[0x130 - 0xf5];
    Input_m3gs input;
    char pad134[0x13e0 - 0x134];
    Card_m3gs cards[3];
    char busy;
    char pad318d[0x3194 - 0x318d];
    Vobj_m3gs anim;
    char pad3198[0x444c - 0x3198];
    char animating;
    char pad444d[0x4454 - 0x444d];
    Hud_m3gs hud;

    void FUN_4e48a0();
    void FUN_4e5240();
};

void Scr_m3gs::FUN_4e5240()
{
    Input_m3gs *in = &input;
    in->vf3();
    if (busy)
        return;
    if (animating)
    {
        hud.FUN_4ed3e0();
        Vobj_m3gs *a = &anim;
        a->vf2();
        a->vf3();
    }
    if (!in->FUN_48cbb0())
        return;
    mover.FUN_51bfd0();
    FUN_4e48a0();
    for (int i = 0; i < 3; i++)
    {
        if (first + i >= total)
            break;
        cards[i].FUN_4e4a70();
    }
}

KEEP_METHOD(void, Scr_m3gs, FUN_4e5240, ())

struct Bank_m3gs
{
    int f0;
    int *ids;
    int f8;
    int fc;
};

struct Anim_m3gs
{
    int f0;
    int id;
    unsigned int flags;
    float fc;
    float f10;
    float f14;
    float f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    float f2c;
    float f30;
    float f34;
    float f38;
    char pad3c[0x54 - 0x3c];
    int f54;
    char state[0x12];
    short len;
    char pad6c[0x9c - 0x6c];
    int f9c;
    int fa0;

    int FUN_4f2280(int id);
    void FUN_4f1d30(float t);
    void FUN_4f2410(float t);
    void FUN_4f2520();
};

extern char *g_84dd68[];
extern Bank_m3gs *g_84d970;

void FUN_520750(void *state, void *entry, void *base);

int Anim_m3gs::FUN_4f2280(int key)
{
    char **tab = &g_84dd68[key >> 16];
    char *base = *tab;
    if (!base)
        return 0;
    id = key;
    FUN_520750(state, *tab + (key & 0x7fff) * 24, base);
    fa0 = g_84d970[(unsigned int)key >> 16].ids[key & 0xffff];
    flags &= ~0x3d;
    float l = len;
    fc = 0.0f;
    f10 = 0.0f;
    f14 = l;
    f1c = l;
    f9c = 0;
    return 1;
}

KEEP_METHOD(int, Anim_m3gs, FUN_4f2280, (int))

float FUN_4af510();
void FUN_51b6d0(void *state, float t);
void FUN_51b650(void *state, float t, float k);

// NONMATCHING: operand order of fc + t after the FUN_51b6d0 call (EXE loads fc, adds t from the stack)
void Anim_m3gs::FUN_4f2520()
{
    if (!f54)
        return;
    float t = FUN_4af510() * f18;
    if (!(flags & 0x10))
    {
        if (f10 > f1c)
            f10 = f1c;
        fc = f10;
        FUN_51b6d0(state, fc);
        FUN_4f1d30(t + fc);
        flags |= 0x20;
    }
    else
    {
        f28 = f2c;
        FUN_51b650(state, fc, f28 / f38);
        FUN_4f2410(f28 + t);
        flags |= 0x20;
    }
}

KEEP_METHOD(void, Anim_m3gs, FUN_4f2520, ())

struct Load_m3gs
{
    int size;
    int state;
    int handle;
    int arg;
};

extern Load_m3gs g_84d978[];
extern int g_84de70;
extern char g_84de78[];
extern char g_5da2dc[];

int FUN_44f880(int handle);
void FUN_44fc60(int handle, char **out, int *len, int *size);
int FUN_44fd80(const char *name, int arg);

// NONMATCHING: EXE keeps the constant 1 in ebx for the state store and both return-1 paths; 3052 uses immediates
int FUN_4f2060(int idx)
{
    switch (g_84d978[idx].state)
    {
    case 0:
        if (idx < g_84de70 && !g_84dd68[idx])
        {
            sprintf(g_84de78, g_5da2dc, g_84d970[idx].f0);
            g_84d978[idx].handle = FUN_44fd80(g_84de78, g_84d978[idx].arg);
            g_84d978[idx].state = 1;
            return 1;
        }
        break;
    case 1:
        if (!FUN_44f880(g_84d978[idx].handle))
            return 1;
        {
            int len;
            FUN_44fc60(g_84d978[idx].handle, &g_84dd68[idx], &len, &g_84d978[idx].size);
        }
        break;
    default:
        return 0;
    }
    g_84d978[idx].handle = 0;
    g_84d978[idx].state = 2;
    return 0;
}

KEEP_FUNCTION(FUN_4f2060)

struct Cursor_m3gs
{
    int FUN_446080();
    void FUN_446010();
    void FUN_446050();
    char pad[0x18];
};

struct Input2_m3gs
{
    float FUN_48cae0();
};

struct Text_m3gs
{
    void FUN_4edaf0(const char *s, int x, int y, int w, unsigned int colour);
};

struct Colour_m3gs
{
    unsigned char id;
    char pad[3];
};

struct Picker_m3gs
{
    char pad0[0x34];
    int ids[30];
    int idcount;
    int list[30];
    int count;
    int list3[30];
    int count3;
    int row;
    char pad1ac[0x1e4 - 0x1ac];
    Input2_m3gs input;
    char pad1e5[0x15ac - 0x1e5];
    Text_m3gs text;
    char pad15ad[0x16ec - 0x15ad];
    Cursor_m3gs rows[6];
    char pad[0x297c - 0x16ec - 6 * 0x18];
    signed char current;

    void FUN_4ec2d0(int row);
    void FUN_4ec470();
    void FUN_4ec850();
    void FUN_4ec930();
    void FUN_4eca10();
};

extern int g_6a1e80;
extern float g_6a1e94;
extern int g_84b390;
extern int g_84b394;
extern Colour_m3gs g_68f370[];

const char *FUN_465eb0(int);
char FUN_48b140();
void FUN_48b130(unsigned char);
void FUN_48b150(unsigned char);
void FUN_48b170(int);
void FUN_48b1d0(unsigned char);

void Picker_m3gs::FUN_4ec850()
{
    rows[row].FUN_446010();
    if (row == 0)
    {
        FUN_4ec470();
        rows[0].FUN_446080();
        int c = rows[2].FUN_446080();
        rows[3].FUN_446080();
        text.FUN_4edaf0(FUN_465eb0(list[c] + 0x1c9), (int)g_6a1e94, (int)(input.FUN_48cae0() + 39.0f), g_6a1e80, 0xff3f474a);
    }
    else if (row == 2)
        current = (signed char)list[rows[2].FUN_446080()];
    FUN_4ec2d0(row);
}

KEEP_METHOD(void, Picker_m3gs, FUN_4ec850, ())

void Picker_m3gs::FUN_4ec930()
{
    rows[row].FUN_446050();
    if (row == 0)
    {
        FUN_4ec470();
        rows[0].FUN_446080();
        int c = rows[2].FUN_446080();
        rows[3].FUN_446080();
        text.FUN_4edaf0(FUN_465eb0(list[c] + 0x1c9), (int)g_6a1e94, (int)(input.FUN_48cae0() + 39.0f), g_6a1e80, 0xff3f474a);
    }
    else if (row == 2)
        current = (signed char)list[rows[2].FUN_446080()];
    FUN_4ec2d0(row);
}

KEEP_METHOD(void, Picker_m3gs, FUN_4ec930, ())

void Picker_m3gs::FUN_4eca10()
{
    int a = rows[0].FUN_446080();
    int b = rows[2].FUN_446080();
    if (a < 0 || a >= idcount)
        a = 0;
    if (b < 0 || b >= count)
        b = 0;
    FUN_48b130((unsigned char)ids[a]);
    if (g_84b390 == 1)
    {
        if (g_84b394 == 1)
            FUN_48b190(1);
        else
            FUN_48b190(0);
    }
    else if (FUN_48b140() >= 15)
        FUN_48b190(1);
    else
        FUN_48b190(0);
    FUN_48b150((unsigned char)list[b]);
    FUN_48b170(rows[1].FUN_446080());
    int c = rows[3].FUN_446080();
    if (c < 0 || c >= count3)
        c = 0;
    FUN_48b1d0(g_68f370[list3[c]].id);
}

KEEP_METHOD(void, Picker_m3gs, FUN_4eca10, ())

struct Vec3_m3gs
{
    float x;
    float y;
    float z;
};

struct Track_m3gs
{
    char pad0[0xb0];
    float fb0;
    float fb4;
    char padb8[0x140 - 0xb8];
    char view[0x34a - 0x140];
    signed char lanes;
};

struct Car_m3gs
{
    char pad0[0xb0];
    char mat[0x40];
};

struct Race_m3gs
{
    char pad0[0x7660];
    Car_m3gs *car;
    char pad7664[0x7684 - 0x7664];
    float sx;
    float sy;

    void FUN_4faeb0();
};

extern Track_m3gs *g_79f574;
extern Vec3_m3gs g_5e0ac8[];

void FUN_409f90(void *m);
void FUN_40a7d0(Vec3_m3gs *out, const Vec3_m3gs *v);
void FUN_40a170(void *m);
float FUN_449940(float a, float b, Vec3_m3gs *out, const Vec3_m3gs *v);
void FUN_40a010();

void Race_m3gs::FUN_4faeb0()
{
    if (!car)
        return;
    Track_m3gs *t = g_79f574;
    if (t->lanes > 1)
    {
        Vec3_m3gs v = g_5e0ac8[FUN_48b140()];
        FUN_409f90(car->mat);
        FUN_40a7d0(&v, &v);
        FUN_40a170(t->view);
        FUN_449940(t->fb0, t->fb4, &v, &v);
        sx = v.x;
        sy = 0.0f - v.y;
        FUN_40a010();
    }
    else
    {
        sx = 234.0f;
        sy = 108.0f;
    }
}

KEEP_METHOD(void, Race_m3gs, FUN_4faeb0, ())

extern Ent_m3gs g_84c8e8[8];

void FUN_4efdb0(int flag)
{
    if (flag)
        return;
    for (int i = 0; i < 8; i++)
        g_84c8e8[i] = g_84bd08[i];
}

KEEP_FUNCTION(FUN_4efdb0)

struct Key_m3gs
{
    unsigned int key;
    int f4;
    int offset;
};

struct Dict_m3gs
{
    Key_m3gs *keys;
    int *data;
};

struct Elem_m3gs
{
    int f0;
    int value;
    int owner;
};

struct Names_m3gs
{
    char **FUN_4f14c0(int index);
    int count;
};

struct Elems_m3gs
{
    Elem_m3gs *FUN_4f1730(int index);
    int count;
};

extern Names_m3gs g_84d91c;
extern Elems_m3gs g_84d95c;

int FUN_4f1260(const char *s);

int FUN_4f1a90(const char *name, Dict_m3gs *d)
{
    if (d && d->keys && d->data)
    {
        unsigned int h = (unsigned int)FUN_4f1260(name);
        int *data = d->data;
        int lo = -1;
        int hi = data[0];
        while (hi - lo > 1)
        {
            int mid = (hi + lo) >> 1;
            if (h <= d->keys[mid].key)
                hi = mid;
            else
                lo = mid;
        }
        Key_m3gs *k = &d->keys[hi];
        if (h == k->key)
            return (int)((char *)data + k->offset);
        return 0;
    }
    for (int i = 0; i < g_84d91c.count; i++)
    {
        if (!strcmp(*g_84d91c.FUN_4f14c0(i), name))
        {
            for (int j = 0; j < g_84d95c.count; j++)
            {
                if (g_84d95c.FUN_4f1730(j)->owner == i)
                    return g_84d95c.FUN_4f1730(j)->value;
            }
        }
    }
    return 0;
}

KEEP_FUNCTION(FUN_4f1a90)

struct Desc_m3gs
{
    Vec3_m3gs pos;
    Vec3_m3gs rot;
    int kind;
    int f1c;
    int mode;
    int f24;
};

struct Pair_m3gs
{
    int a;
    int b;
};

struct Prop_m3gs
{
    char pad0[0x40];
    Vec3_m3gs pos;
    int f4c;
    float f50;
    unsigned int flags;
    int f58;
    int f5c;
    int f60;
    int f64;
    Vec3_m3gs rot;
    char pad74[0x7c - 0x74];
    int f7c;
    int f80;
    Vec3_m3gs f84;
    float f90;
    int f94;
    int f98;
    int f9c;
    int fa0;
    union
    {
        int fa4;
        float va4[3];
    };
    Vec3_m3gs fb0;
    int fbc;
    int fc0;
    int fc4;
    int fc8;
};

struct Slot_m3gs
{
    Prop_m3gs *prop;
    char pad[0x3c - 4];
};

extern Slot_m3gs g_799b38[32];
extern Pair_m3gs g_5da0a8[];

void *FUN_44bea0();
void *FUN_44bec0();
void FUN_40a2d0(const Vec3_m3gs *v);
void FUN_40a410(float a);
void FUN_40a3e0(float a);
void FUN_40a440(float a);
void FUN_40a250(const Vec3_m3gs *v);
void FUN_449640(Vec3_m3gs *v, int a);
void FUN_40a020();
void FUN_40a0d0(void *m);

void FUN_4f07f0(int idx, Desc_m3gs *d, int mode)
{
    Prop_m3gs *p = g_799b38[idx].prop;
    if (!p)
        return;
    p->f58 = mode;
    p->pos = d->pos;
    p->rot = d->rot;
    p->f5c = d->kind;
    p->f64 = g_5da0a8[d->kind].a;
    p->f4c = g_5da0a8[d->kind].b;
    p->f60 = -1;
    p->f50 = 1.0f;
    if (d->mode == 2)
        p->f7c = d->f24;
    FUN_409f90(!mode ? FUN_44bea0() : FUN_44bec0());
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a250(&p->pos);
    FUN_449640(&p->rot, 0);
    FUN_40a020();
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a0d0(p);
    FUN_40a010();
    p->flags |= 1;
}

KEEP_FUNCTION(FUN_4f07f0)

struct Spr_m3gs
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad[0xa0];
};

struct Fpair_m3gs
{
    float a;
    float b;
};

struct Tri_m3gs
{
    int a;
    int b;
    int c;
};

struct Badge_m3gs
{
    char pad0[0x34];
    char shown;
    char pad35[3];
    int kind;
    char pad3c[0x17c - 0x3c];
    Spr_m3gs back;
    Spr_m3gs icon;

    void FUN_4ea210();
    void FUN_4e8f80();
};

extern int g_84b7f8;
extern Fpair_m3gs g_5ce738[];
extern int g_69ef64;
extern Tri_m3gs g_5ce990[];
extern Fpair_m3gs g_69ef24[];

void Badge_m3gs::FUN_4ea210()
{
    icon.FUN_465250();
    if (!shown)
    {
        back.FUN_465250();
        back.FUN_465860(g_69ef64, 0, 0x34, 4, 0, g_5ce738[g_84b7f8].a, g_5ce738[g_84b7f8].b, 1.0f, 1.0f, 1.0f, 0);
        back.FUN_465970();
        return;
    }
    icon.FUN_465860(g_5ce990[kind].a, g_5ce990[kind].b, g_5ce990[kind].c, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon.FUN_465970();
    back.FUN_465250();
    back.FUN_465860(g_69ef64, 0, 0x34, 5, 0, g_69ef24[kind].a - 3.2e+02f, g_69ef24[kind].b - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
    back.FUN_465970();
}

KEEP_METHOD(void, Badge_m3gs, FUN_4ea210, ())

struct Box_m3gs
{
    virtual void vf0();
    virtual void vf1();

    void FUN_48d0c0(const char *a, const char *b, int c, int x, int y, int w, int h, int d, int e);
    int FUN_48ca90(int a, int b, int c);
    float FUN_48cae0();
    float FUN_48cad0(float v);
};

struct Menu2_m3gs
{
    void FUN_4ecfb0(const char *title, float n);
    void FUN_4ed8a0(float v);
    void FUN_4ed880(float v);
    void FUN_4ed8c0(int v);
    int FUN_4ed160(const char *text, int b);
};

struct Game2_m3gs
{
    void FUN_4940d0();
};

struct Dlg_m3gs
{
    char pad0[8];
    int state;
    char padc[0x34 - 0xc];
    Menu2_m3gs menu;
    char pad35[0x47 - 0x35];
    char b47;
    char pad48[0x70 - 0x48];
    Box_m3gs box;

    char FUN_4c6dc0();
};

extern int g_68dc70;
extern int g_68dc74;
extern int g_68dc78;
extern int g_68dc7c;
extern int g_68dc80;
extern char g_6255d5[];
extern char g_5c9908[];
extern Game2_m3gs g_65f0c0;

char Dlg_m3gs::FUN_4c6dc0()
{
    int v = g_68dc70;
    state = 0x13;
    if (v < 500 || v > 502)
        g_68dc70 = 500;
    Box_m3gs *b = &box;
    b->vf1();
    b->FUN_48d0c0(g_6255d5, FUN_465eb0(g_68dc70), 0, g_68dc74, g_68dc78, g_68dc7c, g_68dc80, 5, 0);
    Menu2_m3gs *m = &menu;
    m->FUN_4ecfb0(g_5c9908, (float)b->FUN_48ca90(1, 0, 0));
    b47 = 0;
    m->FUN_4ed8a0(b->FUN_48cad0(b->FUN_48cae0() + 4e+01f));
    m->FUN_4ed880(17.0f);
    m->FUN_4ed8c0(7);
    if (g_68dc70 == 500)
        m->FUN_4ed160(FUN_465eb0(0x1f3), 0);
    else
    {
        m->FUN_4ed160(FUN_465eb0(0x1f1), 0);
        m->FUN_4ed160(FUN_465eb0(0x1f2), 0);
    }
    g_65f0c0.FUN_4940d0();
    return 1;
}

KEEP_METHOD(char, Dlg_m3gs, FUN_4c6dc0, ())

struct Profile_m3gs
{
    char pad0[0x208];
    unsigned int flags;
};

struct App_m3gs
{
    Profile_m3gs *FUN_535ef0();
};

App_m3gs *FUN_4035f0();

extern int g_84b7f4;
extern Fpair_m3gs *g_69e848[];
extern int g_69e878;
extern Fpair_m3gs g_69e2f4[];
extern Tri_m3gs g_5ce668[];

void Badge_m3gs::FUN_4e8f80()
{
    int v = (FUN_4035f0()->FUN_535ef0()->flags >> 8) & 7;
    icon.FUN_465250();
    if (!shown)
    {
        back.FUN_465250();
        Fpair_m3gs *t = &g_69e848[v][g_84b7f4];
        back.FUN_465860(g_69e878, 0, 0x34, 4, 0, t->a - 3.2e+02f, t->b - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
        back.FUN_465970();
        return;
    }
    back.FUN_465250();
    back.FUN_465860(g_69e878, 0, 0x34, 5, 0, g_69e2f4[kind].a - 3.2e+02f, g_69e2f4[kind].b - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
    back.FUN_465970();
    icon.FUN_465860(g_5ce668[kind].a, g_5ce668[kind].b, g_5ce668[kind].c, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon.FUN_465970();
}

KEEP_METHOD(void, Badge_m3gs, FUN_4e8f80, ())

extern Ent_m3gs g_6a5ddc[2];

void FUN_4efed0(int flag)
{
    if (flag)
    {
        for (int i = 0; i < 2; i++)
            g_6a5dc4[i] = g_6a5ddc[i];
        return;
    }
    for (int i = 0; i < 8; i++)
        g_84bd08[i] = g_84c8e8[i];
}

KEEP_FUNCTION(FUN_4efed0)

struct Opts_m3gs
{
    char pad0[0x34];
    char changed;
    char pad35[0x4ac - 0x35];
    int vals[6];
    char pad4c4[0x568 - 0x4c4];
    int peers;

    int FUN_4ede20(signed char k);
    void FUN_4edf00();
};

extern signed char g_65a7a8_c;
extern signed char g_65a7a9;
extern signed char g_65a7ad;
extern signed char g_65a7af;
extern signed char g_65a7b1;

int Opts_m3gs::FUN_4ede20(signed char k)
{
    int base = 0;
    switch (k)
    {
    case 0:
        base = 0x63;
        break;
    case 1:
        switch (vals[0])
        {
        case 0:
            base = 0x69;
            break;
        case 1:
            base = 0x6c;
            break;
        case 2:
            base = 0xbe;
            break;
        case 3:
            base = 0xc3;
            break;
        }
        break;
    case 2:
        base = 0xd3;
        break;
    case 3:
        base = 0xd6;
        break;
    case 4:
        base = 0xdc;
        break;
    }
    return vals[k] + base;
}

KEEP_METHOD(int, Opts_m3gs, FUN_4ede20, (signed char))

void Opts_m3gs::FUN_4edf00()
{
    char c = 0;
    if (vals[0] != g_65a7a8_c)
    {
        vals[0] = g_65a7a8_c;
        c = 1;
    }
    if (vals[1] != g_65a7a9)
    {
        vals[1] = g_65a7a9;
        c = 1;
    }
    if (vals[2] != g_65a7ac)
    {
        vals[2] = g_65a7ac;
        c = 1;
    }
    if (vals[3] != g_65a7ad)
    {
        vals[3] = g_65a7ad;
        c = 1;
    }
    if (vals[4] != g_65a7af)
    {
        vals[4] = g_65a7af;
        c = 1;
    }
    if (vals[5] != g_65a7b1)
    {
        vals[5] = g_65a7b1;
        c = 1;
    }
    if (g_7d68ac && g_7d68ac->count != peers)
    {
        peers = g_7d68ac->count;
        c = 1;
    }
    changed = c;
}

KEEP_METHOD(void, Opts_m3gs, FUN_4edf00, ())

struct Anim2_m3gs
{
    int f0;
    int id;
    unsigned int loop : 1;
    unsigned int b1 : 1;
    unsigned int clamped : 1;
    unsigned int wrapped : 1;
    unsigned int rest : 28;
    float fc;
    float pos;
    float len;
    char pad18[0x9c - 0x18];
    int repeat;

    void FUN_4f1d30(float t);
};

void Anim2_m3gs::FUN_4f1d30(float t)
{
    pos = t;
    wrapped = 0;
    loop = !(repeat == 0 || repeat == 1);
    if (loop)
    {
        while (pos > len)
        {
            pos -= len;
            wrapped = 1;
        }
        while (0.0f > pos)
        {
            pos += len;
            wrapped = 1;
        }
    }
    else
    {
        while (pos > len)
        {
            pos = len;
            clamped = 1;
            wrapped = 1;
        }
        while (0.0f > pos)
        {
            pos = 0.0f;
            clamped = 1;
            wrapped = 1;
        }
    }
    if (wrapped && repeat > 0)
        repeat--;
}

KEEP_METHOD(void, Anim2_m3gs, FUN_4f1d30, (float))

struct Kart_m3gs
{
    char pad0[0x64];
    short lap;
};

struct Racer_m3gs
{
    char pad0[0x164];
    int f164;
    char pad168[0x7590 - 0x168];
    int hit;
    char pad7594[0x7660 - 0x7594];
    Kart_m3gs *kart;

    void FUN_4fe990();
    void FUN_4fe920();
    void FUN_4fe980();
};

struct Course_m3gs
{
    char pad0[0x70];
    short count_b;
    short count_a;
    char pad74[2];
    short got;
    char pad78[2];
    unsigned short target;
};

struct Event_m3gs
{
    char pad0[4];
    int f4;
    int type;
    char padc[0x28 - 0xc];
    float score;
    char pad2c[0x58 - 0x2c];
    Course_m3gs *course;
};

struct RecA_m3gs
{
    int active;
    unsigned char b4;
    unsigned char b5;
    char pad6[6];
    unsigned char bc;
    char padd;
    short when;
    char pad10[0x2c - 0x10];
};

struct RecB_m3gs
{
    int kind;
    char pad4[0x18 - 4];
    int active;
    char pad1c[0x26 - 0x1c];
    short when;
    char pad28[0x2c - 0x28];
};

struct SprA_m3gs
{
    void FUN_4659f0();
    void FUN_465250();
    void FUN_465860(void *, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad0[8];
    int f8;
    char padc[0xa0 - 0xc];
};

struct Pick_m3gs
{
    char pad0[4];
    Racer_m3gs *racer;
    char pad8[0xc - 8];
    RecB_m3gs b[50];
    int vals[6];
    RecA_m3gs a[16];
    char padb7c[0x113c - 0xb7c];
    int end;
    char pad1140[0x1208 - 0x1140];
    SprA_m3gs spr[10];
    int delay;

    int FUN_50bfd0(int x, int y);
    void FUN_50d1c0(Event_m3gs *e);
    void FUN_50c9b0(Event_m3gs *e);
    void FUN_50cc20(Event_m3gs *e);
    void FUN_50d4b0(Event_m3gs *e);
};

extern float g_6addc4;
extern int g_5e5d48[];

int FUN_45bd30(int, int, int);
int FUN_428320(int, int, int);

void Pick_m3gs::FUN_50c9b0(Event_m3gs *e)
{
    if (e->type != 4)
        return;
    Kart_m3gs *k = racer->kart;
    Course_m3gs *c = e->course;
    int i;
    i = 0;
    if (c->count_a > 0)
    {
        RecA_m3gs *r = a;
        do
        {
            if (r->active && k->lap >= r->when)
            {
                if (FUN_50bfd0(r->bc, r->b4))
                {
                    e->score += g_6addc4 * 1.1f / c->count_a;
                    racer->hit = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                r->active = 0;
            }
            i++;
            r++;
        } while (i < c->count_a);
    }
    i = 0;
    if (c->count_b > 0)
    {
        RecB_m3gs *r = b;
        do
        {
            if (r->active && k->lap >= r->when - 20)
            {
                r->active = 0;
                racer->FUN_4fe990();
            }
            i++;
            r++;
        } while (i < c->count_b);
    }
}

KEEP_METHOD(void, Pick_m3gs, FUN_50c9b0, (Event_m3gs *))

void Pick_m3gs::FUN_50cc20(Event_m3gs *e)
{
    if (e->type != 4)
        return;
    Kart_m3gs *k = racer->kart;
    Course_m3gs *c = e->course;
    int i;
    i = 0;
    if (c->count_b > 0)
    {
        int *r = &b[0].active;
        do
        {
            if (*r && k->lap >= ((RecB_m3gs *)((char *)r - 0x18))->when)
            {
                FUN_45bd30(g_5e5d48[((RecB_m3gs *)((char *)r - 0x18))->kind], 0x3c, 0xb);
                *r = 0;
                racer->FUN_4fe990();
            }
            i++;
            r += 0x2c / 4;
        } while (i < c->count_b);
    }
    i = 0;
    if (c->count_a > 0)
    {
        RecA_m3gs *r = a;
        do
        {
            if (r->active && k->lap >= r->when)
            {
                if (FUN_50bfd0(r->bc, r->b4))
                {
                    e->score += g_6addc4 * 1.1f / c->count_a;
                    racer->hit = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                r->active = 0;
                c->got++;
            }
            i++;
            r++;
        } while (i < c->count_a);
    }
}

KEEP_METHOD(void, Pick_m3gs, FUN_50cc20, (Event_m3gs *))

void Pick_m3gs::FUN_50d4b0(Event_m3gs *e)
{
    if (e->type != 4)
        return;
    Kart_m3gs *k = racer->kart;
    Course_m3gs *c = e->course;
    int *slot = &vals[a[0].b4];
    int i;
    if (*slot != c->target)
    {
        *slot = c->target;
        a[0].b5 = (unsigned char)vals[a[0].b4];
        for (i = 0; i < a[0].bc; i++)
        {
            if (i == a[0].b4)
                continue;
            do
                vals[i] = rand() % 3 + a[0].b5 - 1;
            while (vals[i] <= 0 || vals[i] == a[0].b5);
        }
    }
    i = 0;
    if (c->count_a > 0)
    {
        RecA_m3gs *r = a;
        do
        {
            if (r->active && k->lap >= r->when)
            {
                if (FUN_50bfd0(r->bc, r->b4))
                {
                    e->score += g_6addc4 * 1.1f / c->count_a;
                    racer->hit = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                r->active = 0;
            }
            i++;
            r++;
        } while (i < c->count_a);
    }
}

KEEP_METHOD(void, Pick_m3gs, FUN_50d4b0, (Event_m3gs *))

struct __declspec(align(16)) Probe_m3gs
{
    char pad0[0x40];
    Vec3_m3gs pos;
    char pad4c[0x64 - 0x4c];
    void *shape;
    char pad68[0x78 - 0x68];
    int kind;
    char pad7c[0x80 - 0x7c];
    int hit;
    char pad84[0x90 - 0x84];
    float radius;
    char pad94[0xb0 - 0x94];
};

extern char g_570024[];

void FUN_409f30();
void FUN_40a360(float x, float y, float z);
int FUN_4aa370(Probe_m3gs *p);
void FUN_4ab1f0();
void FUN_440b90(void *fn);

void FUN_4ac790(Prop_m3gs *p)
{
    Probe_m3gs q;
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a360(0.0f, 0.0f, 0.0f);
    FUN_40a0d0(p);
    FUN_40a010();
    q.pos = p->pos;
    q.radius = p->f90 * 1.75f;
    q.kind = 0x92;
    q.shape = g_570024;
    if ((p->flags & 1) && p->f94)
    {
        p->f98++;
        if (FUN_4aa370(&q))
        {
            p->f98 = p->f9c;
            p->f7c = 1;
            p->f80 = q.hit;
            FUN_440b90(FUN_4ab1f0);
            p->f90 = 0.0f;
            FUN_409f30();
            FUN_40a2d0(&p->pos);
            FUN_40a360(p->f90, p->f90, p->f90);
            FUN_40a0d0(p);
            FUN_40a010();
        }
    }
}

KEEP_FUNCTION(FUN_4ac790)

struct Road_m3gs
{
    char pad0[0x33c];
    short width;
    char pad33e[0x34a - 0x33e];
    signed char lanes;
    char pad34b[0x368 - 0x34b];
    short narrow;
};

struct Drv_m3gs
{
    int f0;
    unsigned int flags;
    char pad8[0x162 - 8];
    short angle;
    char pad164[0xe9c - 0x164];
    float fade;
    short steps;
};

extern unsigned char g_79fcc9;
extern int g_78026c;
extern Road_m3gs *g_79f574_r;

float __fastcall FUN_4493a0(int v);
float FUN_449370(float a);

void FUN_4a2ba0(Drv_m3gs *c)
{
    Road_m3gs *t = g_79f574_r;
    signed char lanes = 2;
    short w = 0;
    if ((g_79fcc9 & 3) == lanes)
    {
        switch (g_78026c)
        {
        case 27:
            if (t->lanes < 2)
                goto other;
            lanes = t->lanes;
            goto wide;
        case 15:
        case 16:
        case 17:
        case 18:
        case 20:
        case 21:
        case 22:
            lanes = t->lanes;
        wide:
            w = t->width;
            if (w <= 0)
                goto other;
            c->flags = (c->flags & ~0x8000) | 0x4000;
            if (c->flags & 0x10)
            {
                if (!lanes && t->narrow)
                    goto narrow;
                c->flags = (c->flags & ~0x4000) | 0x8000;
            }
            goto done;
        }
    }
other:
    switch (lanes)
    {
    case 0:
        if (c->steps > 0)
            c->flags = (c->flags & ~0x4000) | 0x8000;
        else
            c->flags &= ~0xc000;
        break;
    case 1:
        c->flags = (c->flags & ~0x4000) | 0x8000;
        break;
    default:
        c->flags = (c->flags & ~0x8000) | 0x4000;
        break;
    }
done:
    if (!lanes)
    {
    narrow:
        if (c->steps < w)
        {
            c->steps = w;
            c->fade = FUN_449370(FUN_4493a0(c->angle) * (3.14159265f / 32768.0f));
        }
        if ((c->flags & 0xc000) == 0x8000)
        {
            c->fade -= c->fade / (short)c->steps;
            c->steps--;
            return;
        }
        c->fade = 1.0f;
        if (c->steps > 10)
            c->steps = 10;
        return;
    }
    c->steps = 0;
    c->fade = 1.0f;
}

KEEP_FUNCTION(FUN_4a2ba0)

struct Quad_m3gs
{
    char pad0[0x24];
    Vec3_m3gs p[4];
    char pad54[0x64 - 0x54];
};

int FUN_43e3b0(Quad_m3gs *q, int b, int a);
void FUN_487790(float x0, float z0, float x1, float z1, float *nx, float *nz);

// NONMATCHING: the EXE computes the four midpoints on x87 with a float 0.5 and stores each to a float local; 3052 uses SSE (float) or keeps them on the x87 stack (double)
void FUN_4a4440(int a, int b, Vec3_m3gs *p, float *o1, float *o2)
{
    Quad_m3gs q;
    if (!FUN_43e3b0(&q, b, a))
    {
        *o1 = 4.0f;
        *o2 = -4.0f;
        return;
    }
    Vec3_m3gs va = q.p[0];
    Vec3_m3gs vd = q.p[3];
    Vec3_m3gs vb = q.p[1];
    Vec3_m3gs vc = q.p[2];
    float nx;
    float nz;
    float m1x = (vb.x + va.x) * 0.5;
    float m1z = (vb.z + va.z) * 0.5;
    float m2x = (vc.x + vd.x) * 0.5;
    float m2z = (vc.z + vd.z) * 0.5;
    FUN_487790(m2x, m2z, m1x, m1z, &nx, &nz);
    *o1 = 0.0f - ((vb.x - p->x) * nx + (vb.z - p->z) * nz);
    *o2 = 0.0f - ((vd.x - p->x) * nx + (vd.z - p->z) * nz);
}

KEEP_FUNCTION(FUN_4a4440)

struct Bits_m3gs
{
    void FUN_523cd0(int n);
    void FUN_5236e0(void *p, int bits);
    void FUN_431c10(char *s, int n);
};

inline void putInt_m3gs(Bits_m3gs *s, int v)
{
    s->FUN_523cd0(7);
    int t = v;
    s->FUN_5236e0(&t, 32);
}

struct Packet_m3gs
{
    char pad0[0x24];
    int f24;
    char name[0x11];
    char addr[0x13];
    int vals[13];

    void FUN_527550(Bits_m3gs *s);
    void FUN_431e80(Bits_m3gs *s);
};

void Packet_m3gs::FUN_431e80(Bits_m3gs *s)
{
    FUN_527550(s);
    putInt_m3gs(s, f24);
    s->FUN_431c10(name, 16);
    s->FUN_431c10(addr, 16);
    putInt_m3gs(s, vals[0]);
    putInt_m3gs(s, vals[1]);
    putInt_m3gs(s, vals[2]);
    putInt_m3gs(s, vals[3]);
    putInt_m3gs(s, vals[4]);
    putInt_m3gs(s, vals[5]);
    putInt_m3gs(s, vals[6]);
    putInt_m3gs(s, vals[7]);
    putInt_m3gs(s, vals[8]);
    putInt_m3gs(s, vals[9]);
    putInt_m3gs(s, vals[10]);
    putInt_m3gs(s, vals[11]);
    putInt_m3gs(s, vals[12]);
}

KEEP_METHOD(void, Packet_m3gs, FUN_431e80, (Bits_m3gs *))

struct Unlock_m3gs
{
    unsigned int b0 : 1;
    unsigned int b1 : 1;
    unsigned int b2 : 1;
    unsigned int b3 : 1;
    unsigned int b4 : 1;
    unsigned int b5 : 1;
    unsigned int b6 : 1;
    unsigned int b7 : 1;
    unsigned int b8 : 1;
    unsigned int b9 : 1;
    unsigned int b10 : 1;
    unsigned int b11 : 1;
    unsigned int b12 : 1;
    unsigned int b13 : 1;
    unsigned int b14 : 1;
    unsigned int b15 : 1;
    unsigned int b16 : 1;
    unsigned int b17 : 1;
    unsigned int b18 : 1;
    unsigned int b19 : 1;
    unsigned int b20 : 1;
    unsigned int b21 : 1;
    unsigned int b22 : 1;
    unsigned int b23 : 1;
    unsigned int b24 : 1;
    unsigned int b25 : 1;
    unsigned int b26 : 1;
    unsigned int b27 : 1;
    unsigned int b28 : 1;
    unsigned int b29 : 1;
    unsigned int b30 : 1;
    unsigned int b31 : 1;
};

extern Unlock_m3gs g_65a7b4;
extern signed char g_65a7ab;
extern int g_5e3104[];

char FUN_4ee390(int k)
{
    int m = g_65a7ab;
    if (m)
    {
        switch (m)
        {
        case 1:
            if (g_5e3104[k] != 0xe)
                return 0;
            break;
        case 2:
            if (g_5e3104[k] != 0xf && g_5e3104[k] != 0x10)
                return 0;
            break;
        case 3:
            if (g_5e3104[k] != 0x11 && g_5e3104[k] != 0x12)
                return 0;
            break;
        case 4:
            if (k < 15)
                return 0;
            break;
        }
    }
check:
    switch (k)
    {
    case 0:
        return g_65a7b4.b4;
    case 1:
        return 1;
    case 2:
        return g_65a7b4.b8;
    case 3:
        return g_65a7b4.b24;
    case 4:
        return 1;
    case 5:
        return g_65a7b4.b28;
    case 6:
        return g_65a7b4.b10;
    case 7:
        return g_65a7b4.b6;
    case 8:
        return g_65a7b4.b26;
    case 9:
        return g_65a7b4.b22;
    case 10:
        return g_65a7b4.b12;
    case 11:
        return g_65a7b4.b14;
    case 12:
        return g_65a7b4.b16;
    case 13:
        return g_65a7b4.b18;
    case 14:
        return g_65a7b4.b20;
    case 15:
        return g_65a7b4.b5;
    case 16:
        return g_65a7b4.b1;
    case 17:
        return g_65a7b4.b9;
    case 18:
        return g_65a7b4.b25;
    case 19:
        return g_65a7b4.b3;
    case 20:
        return g_65a7b4.b29;
    case 21:
        return g_65a7b4.b11;
    case 22:
        return g_65a7b4.b7;
    case 23:
        return g_65a7b4.b27;
    case 24:
        return g_65a7b4.b23;
    case 25:
        return g_65a7b4.b13;
    case 26:
        return g_65a7b4.b15;
    case 27:
        return g_65a7b4.b17;
    case 28:
        return g_65a7b4.b19;
    case 29:
        return g_65a7b4.b21;
    }
    return 0;
}

KEEP_FUNCTION(FUN_4ee390)

struct Item2_m3gs
{
    void FUN_4edb90();
    char pad[0x8c];
};

struct Spr2_m3gs
{
    void FUN_4659f0();
    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(void *, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char pad0[8];
    int f8;
};

struct Opts2_m3gs
{
    char pad0[0xd8];
    Item2_m3gs items[7];
    int vals[6];
    char pad4c4[0x4c8 - 0x4c4];
    Spr2_m3gs sprite;

    void FUN_4ee090();
};

extern int g_6a3320;
extern int g_6a3324;
extern char g_440068[];

void Opts2_m3gs::FUN_4ee090()
{
    int id = 0;
    switch (vals[0])
    {
    case 0:
        switch (vals[1])
        {
        case 0:
            id = 0x3f;
            break;
        case 1:
            id = 0x40;
            break;
        }
        break;
    case 1:
        switch (vals[1])
        {
        case 0:
            id = 0xa;
            break;
        case 1:
            id = 0xb;
            break;
        case 2:
            id = 0xc;
            break;
        case 3:
            id = 0xe;
            break;
        case 4:
            id = 0xd;
            break;
        case 5:
            id = 0x1d;
            break;
        case 6:
            id = 0x19;
            break;
        case 7:
            id = 0x1b;
            break;
        case 8:
            id = 0x1c;
            break;
        case 9:
            id = 0x1a;
            break;
        case 10:
            id = 0x28;
            break;
        case 11:
            id = 0x29;
            break;
        case 12:
            id = 0x2a;
            break;
        case 13:
            id = 0x2c;
            break;
        case 14:
            id = 0x2b;
            break;
        case 15:
            id = 0x3b;
            break;
        case 16:
            id = 0x37;
            break;
        case 17:
            id = 0x39;
            break;
        case 18:
            id = 0x3a;
            break;
        case 19:
            id = 0x38;
            break;
        }
        break;
    case 2:
        switch (vals[1])
        {
        case 0:
            id = 0xd;
            break;
        case 1:
            id = 0x1a;
            break;
        case 2:
            id = 0x1e;
            break;
        case 3:
            id = 0x2d;
            break;
        }
        break;
    case 3:
        switch (vals[1])
        {
        case 0:
            id = 0x3c;
            break;
        case 1:
            id = 0x3d;
            break;
        case 2:
            id = 0x3e;
            break;
        }
        break;
    }
    Spr2_m3gs *s = &sprite;
    s->FUN_4659f0();
    if (sprite.f8 == -1 || s->FUN_4652e0())
    {
        s->FUN_465250();
        s->FUN_465860(g_440068, id, id, 1, 3, (float)g_6a3320, (float)g_6a3324, 1.0f, 1.0f, 1.0f, 0);
        s->FUN_465970();
    }
    for (int i = 0; i < 7; i++)
        items[i].FUN_4edb90();
}

KEEP_METHOD(void, Opts2_m3gs, FUN_4ee090, ())

struct Rect_m3gs
{
    float a;
    float b;
    float c;
    float d;
};

struct Box4_m3gs
{
    float x;
    float y;
    float z;
    float w;
};

struct Gate_m3gs
{
    char pad0[0x40];
    Vec3_m3gs pos;
    char pad4c[0x50 - 0x4c];
    float scale;
    unsigned int flags;
    char pad58[0x68 - 0x58];
    Vec3_m3gs rot;
    char pad74[0x7c - 0x74];
    int state;
    char pad80[0x84 - 0x80];
    Vec3_m3gs seen;
    char pad90[0xa0 - 0x90];
    int fa0;
    char pada4[0xb4 - 0xa4];
    Box4_m3gs box;
};

struct Car3_m3gs
{
    char pad0[0x14];
    Vec3_m3gs pos;
    char pad20[0x16c - 0x20];
    float f16c;
    float f170;
    float f174;
};

extern Car3_m3gs *g_799d18_c3;
extern char g_570031[];

int FUN_449d00(Rect_m3gs *r, Box4_m3gs *b);
int FUN_45c440();
int FUN_45df60(Car3_m3gs *c);
int FUN_4aa140(Probe_m3gs *p);
struct Mine_m3gs;
void FUN_4aa920(Mine_m3gs *p);
void FUN_4ab2e0(Mine_m3gs *p);

void FUN_4ac200(Gate_m3gs *p)
{
    Car3_m3gs *car = g_799d18_c3;
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a360(p->scale, p->scale, p->scale);
    FUN_40a0d0(p);
    FUN_40a010();
    if (!(p->flags & 1) || !p->fa0)
        return;
    Rect_m3gs r;
    r.a = car->f16c;
    r.b = car->f174;
    r.c = car->pos.x;
    r.d = car->pos.z;
    p->seen = car->pos;
    if (FUN_449d00(&r, &p->box) == 1 && p->scale * 3.0f + p->pos.y > car->pos.y)
    {
        if (FUN_45c440() == 0x19 && !FUN_45df60(car))
            goto front;
        p->state = 3;
        FUN_440b90(FUN_4aa920);
        return;
    }
    Probe_m3gs q1;
    q1.pos.x = p->box.z;
    q1.pos.y = p->pos.y + 0.3f;
    q1.pos.z = p->box.w;
    q1.radius = p->scale * 0.3f;
    q1.kind = 0xcd;
    q1.shape = g_570031;
    if (FUN_4aa140(&q1))
    {
    front:
        p->state = 1;
        FUN_440b90(FUN_4aa920);
        return;
    }
    Probe_m3gs q2;
    q2.pos.x = p->box.x;
    q2.pos.y = p->pos.y + 0.3f;
    q2.pos.z = p->box.y;
    q2.radius = p->scale * 0.3f;
    q2.kind = 0xcd;
    q2.shape = g_570031;
    if (FUN_4aa140(&q2))
    {
        p->state = 2;
        FUN_440b90(FUN_4aa920);
    }
}

KEEP_FUNCTION(FUN_4ac200)

void FUN_4ac8c0(Gate_m3gs *p)
{
    Car3_m3gs *car = g_799d18_c3;
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a360(p->scale, p->scale, p->scale);
    FUN_40a0d0(p);
    FUN_40a010();
    if (!(p->flags & 1) || !p->fa0)
        return;
    Rect_m3gs r;
    r.a = car->f16c;
    r.b = car->f174;
    r.c = car->pos.x;
    r.d = car->pos.z;
    p->seen = car->pos;
    if (FUN_449d00(&r, &p->box) == 1 && p->scale * 3.0f + p->pos.y > car->pos.y)
    {
        if (FUN_45c440() == 0x19 && !FUN_45df60(car))
            goto front;
        p->state = 3;
        FUN_440b90(FUN_4ab2e0);
        return;
    }
    Probe_m3gs q1;
    q1.pos.x = p->box.z;
    q1.pos.y = p->pos.y + 0.3f;
    q1.pos.z = p->box.w;
    q1.radius = p->scale * 0.3f;
    q1.kind = 0xcd;
    q1.shape = g_570031;
    if (FUN_4aa140(&q1))
    {
    front:
        p->state = 1;
        FUN_440b90(FUN_4ab2e0);
        return;
    }
    Probe_m3gs q2;
    q2.pos.x = p->box.x;
    q2.pos.y = p->pos.y + 0.3f;
    q2.pos.z = p->box.y;
    q2.radius = p->scale * 0.3f;
    q2.kind = 0xcd;
    q2.shape = g_570031;
    if (FUN_4aa140(&q2))
    {
        p->state = 2;
        FUN_440b90(FUN_4ab2e0);
    }
}

KEEP_FUNCTION(FUN_4ac8c0)

struct Seg_m3gs
{
    int a;
    int b;
    short c;
    short d;
    int e;
};

struct Lane_m3gs
{
    char pad0[0x24];
    Vec3_m3gs p0;
    Vec3_m3gs p1;
    char pad3c[0x64 - 0x3c];
};

struct Spawn_m3gs
{
    char pad0[0x40];
    Vec3_m3gs pos;
    char pad4c[0xa4 - 0x4c];
    Vec3_m3gs home;
    Vec3_m3gs vel;
    char padbc[0xc8 - 0xbc];
    int still;
    short seg;
    short lane;
};

Spawn_m3gs *FUN_4f0660();
void FUN_43eb60(int kind, Vec3_m3gs *p, int a, int *idx, int b);
short FUN_43f370(Vec3_m3gs *p);
short FUN_43f3d0(Vec3_m3gs *p);
void FUN_43e570(Lane_m3gs *out, Seg_m3gs *s, int k);
void FUN_40efa0(Vec3_m3gs *out, const Vec3_m3gs *a, const Vec3_m3gs *b);
void FUN_40a820(Vec3_m3gs *out, const Vec3_m3gs *v);
float FUN_40eeb0(Vec3_m3gs *v);
int FUN_417f70();
int FUN_44bdd0();
int FUN_44dc50(int);
unsigned int FUN_44ddc0(int t, short c);
void FUN_40f050(Vec3_m3gs *out, const Vec3_m3gs *v, float s);
void FUN_40ef10(Vec3_m3gs *out, const Vec3_m3gs *v);
void FUN_4aacd0(Spawn_m3gs *o);

void FUN_4aadc0()
{
    Vec3_m3gs d;
    unsigned int idx;
    Seg_m3gs s;
    Lane_m3gs q;
    Lane_m3gs q2;
    Spawn_m3gs *o = FUN_4f0660();
    idx = 0xffffffff;
    o->home = o->pos;
    FUN_43eb60(0x100, &o->home, 0, (int *)&idx, 0);
    s.a = 0;
    s.b = 0;
    s.c = o->seg = FUN_43f370(&o->pos);
    o->lane = FUN_43f3d0(&o->pos);
    if (o->lane < 0)
        o->lane = 4;
    FUN_43e570(&q, &s, -1);
    s.c++;
    FUN_43e570(&q2, &s, -1);
    FUN_40efa0(&d, &q.p0, &q.p1);
    FUN_409f90(FUN_44bea0());
    FUN_40a820(&d, &d);
    FUN_40a010();
    d.y = 0.0f;
    FUN_40eeb0(&d);
    d.y = -0.5f;
    srand(FUN_417f70());
    d.y -= rand() * 3.05185094e-05f;
    int t = FUN_44dc50(FUN_44bdd0());
    o->still = 1;
    if (idx != 0xffffffff)
    {
        if (t != 0x1c)
            goto move;
        if (idx < FUN_44ddc0(t, s.c))
            goto move;
        goto flip;
    }
    if (rand() >= 0x3fff)
        goto move;
flip:
    d.x *= -1.0f;
    d.z *= -1.0f;
    o->still = 0;
move:
    FUN_40eeb0(&d);
    FUN_40f050(&o->vel, &d, 6.0f);
    FUN_40f050(&d, &d, -200.0f);
    FUN_40ef10(&o->pos, &d);
    FUN_4aacd0(o);
}

KEEP_FUNCTION(FUN_4aadc0)

void FUN_4ab690(Spawn_m3gs *o);

void FUN_4ab760()
{
    Vec3_m3gs d;
    unsigned int idx;
    Seg_m3gs s;
    Lane_m3gs q;
    Lane_m3gs q2;
    Spawn_m3gs *o = FUN_4f0660();
    idx = 0xffffffff;
    o->home = o->pos;
    FUN_43eb60(0x100, &o->home, 0, (int *)&idx, 0);
    s.a = 0;
    s.b = 0;
    s.c = o->seg = FUN_43f370(&o->pos);
    o->lane = FUN_43f3d0(&o->pos);
    if (o->lane < 0)
        o->lane = 4;
    FUN_43e570(&q, &s, -1);
    s.c++;
    FUN_43e570(&q2, &s, -1);
    FUN_40efa0(&d, &q.p0, &q.p1);
    FUN_409f90(FUN_44bea0());
    FUN_40a820(&d, &d);
    FUN_40a010();
    d.y = 0.0f;
    FUN_40eeb0(&d);
    d.y = (-3.0f);
    srand(FUN_417f70());
    d.y -= rand() * 3.05185094e-05f;
    int t = FUN_44dc50(FUN_44bdd0());
    o->still = 1;
    if (idx != 0xffffffff)
    {
        if (t != 0x1c)
            goto move;
        if (idx < FUN_44ddc0(t, s.c))
            goto move;
        goto flip;
    }
    if (rand() >= 0x3fff)
        goto move;
flip:
    d.x *= -1.0f;
    d.z *= -1.0f;
    o->still = 0;
move:
    FUN_40eeb0(&d);
    FUN_40f050(&o->vel, &d, 1.75f);
    FUN_40f050(&d, &d, -200.0f);
    FUN_40ef10(&o->pos, &d);
    FUN_4ab690(o);
}

KEEP_FUNCTION(FUN_4ab760)

struct Mat_m3gs
{
    float m[16];
};

struct Mover2_m3gs
{
    Mat_m3gs mat;
    Vec3_m3gs pos;
    char pad4c[0x54 - 0x4c];
    unsigned int b0 : 1;
    unsigned int blink : 1;
    unsigned int rest : 30;
    char pad58[0x80 - 0x58];
    int mode;
    char pad84[0x90 - 0x84];
    Mat_m3gs next;
    char padd0[0x3f0 - 0xd0];
    int age;
    char pad3f4[0x3f8 - 0x3f4];
    int f3f8;
    int f3fc;
    int timed;
};

void FUN_409ef0();
void FUN_4a9410(Mover2_m3gs *o);
void FUN_4abce0(Mover2_m3gs *o);
int FUN_440b80();
void FUN_4401d0(int);
float FUN_4493e0();
void FUN_40f180(Vec3_m3gs *out, const Vec3_m3gs *a, float s, const Vec3_m3gs *b, float t);
void FUN_449640(Vec3_m3gs *out, Mat_m3gs *m);
void FUN_40f480(Vec3_m3gs *out, const Vec3_m3gs *a, const Vec3_m3gs *b, float t);

// NONMATCHING: the EXE loads o->mode after the age store; ours hoists the load above it
void FUN_4acbc0(Mover2_m3gs *o)
{
    Vec3_m3gs a;
    Vec3_m3gs e2;
    Vec3_m3gs b;
    Vec3_m3gs e1;
    o->f3f8 = 0;
    o->f3fc = -1;
    FUN_409ef0();
    FUN_4a9410(o);
    o->age++;
    if (o->mode == 1)
        FUN_4abce0(o);
    if (o->timed)
    {
        int left = 900 - o->age;
        if (left <= 0)
            FUN_4401d0(FUN_440b80());
        else if (60.2f >= (float)left)
            o->blink = left;
    }
    FUN_40a010();
    float t = FUN_4493e0();
    a = *(Vec3_m3gs *)&o->next.m[12];
    b = *(Vec3_m3gs *)&o->mat.m[12];
    FUN_40f180(&a, &a, t, &b, 1.0f - t);
    FUN_449640(&e1, &o->mat);
    FUN_449640(&e2, &o->next);
    FUN_40f480(&e2, &e1, &e2, t);
    FUN_409f30();
    FUN_40a2d0(&a);
    FUN_40a410(e2.y);
    FUN_40a3e0(e2.x);
    FUN_40a440(e2.z);
    FUN_40a0d0(o);
    FUN_40a010();
    o->pos = *(Vec3_m3gs *)&o->next.m[12];
    o->mat = o->next;
}

KEEP_FUNCTION(FUN_4acbc0)

extern unsigned char g_79fb48[];

void FUN_40a290(float x, float y, float z);
int FUN_4aa140_p(Prop_m3gs *p);
void FUN_4aa620();
int FUN_4f0db0();
void FUN_4f0dc0(int);

void FUN_4abf20(Prop_m3gs *p)
{
    Car3_m3gs *car = g_799d18_c3;
    {
        float y = p->f5c == 0x39 ? 1.0f : 1.2f;
        p->rot.y += 0.05f;
        FUN_409f30();
        FUN_40a290(0.0f, y, 0.0f);
    }
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a360(1.0f, 1.0f, 1.0f);
    FUN_40a0d0(p);
    FUN_40a010();
    if (!(p->flags & 1) || !p->f94 || !FUN_4aa140_p(p))
        return;
    p->f7c = 1;
    FUN_440b90(FUN_4aa620);
    p->f84.x = p->pos.x = car->pos.x;
    p->pos.y = p->f84.y = car->pos.y;
    p->pos.z = p->f84.z = car->pos.z;
    p->rot.z = 0.0f;
    p->rot.y = 0.0f;
    p->rot.x = 0.0f;
    p->f50 = 0.3f;
    int n = 0;
    for (int i = 0x20; i < 0x20 + 250; i++)
    {
        if ((g_79fb48[i] & 3) == 2)
        {
            Prop_m3gs *q = g_799b38[i].prop;
            if ((q->f5c == 10 || q->f5c == 0x22 || q->f5c == 0x39) && q->fa4 == 1 && q->f94 == 1)
                n++;
        }
    }
    if (n > 0 && FUN_4f0db0() < 6)
    {
        p->f50 = 0.0f;
        p->f94 = 0;
        return;
    }
    FUN_4f0dc0(0);
    p->fa4 = 1;
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a360(p->f50, p->f50, p->f50);
    FUN_40a0d0(p);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4abf20)

struct D3DXMATRIX
{
    float m[16];
};

struct D3DXVECTOR3
{
    float x;
    float y;
    float z;
};

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3TransformCoord(D3DXVECTOR3 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m);
D3DXMATRIX *FUN_411210(int);
void FUN_428ac0(int id, D3DXMATRIX *m, int frame, float scale, float angle, int a);
void FUN_4aafc0();
void FUN_424940(int);
void FUN_40ef40(Vec3_m3gs *out, const Vec3_m3gs *a, const Vec3_m3gs *b);


void FUN_4ac440(Prop_m3gs *p)
{
    Car3_m3gs *car = g_799d18_c3;
    Track_m3gs *t = g_79f574;
    p->rot.y += 0.1f;
    FUN_409f30();
    FUN_40a290(0.0f, 2.0f, 0.0f);
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    float s = p->f50;
    s *= 1.5f;
    FUN_40a360(s, s, s);
    FUN_40a0d0(p);
    FUN_40a010();
    if (!(p->flags & 1) || !p->f94)
        return;
    if (p->fc0 && p->f98 <= p->fa0 && p->fc4)
    {
        if (p->f98 == p->f9c)
        {
            if (p->fc8)
                FUN_424940(0x216e);
            else
                FUN_424940(0x10dc);
        }
        FUN_409f90(t->view);
        Vec3_m3gs a;
        Vec3_m3gs w;
        D3DXVECTOR3 v;
        D3DXMATRIX m;
        if (p->fbc)
        {
            FUN_449940(t->fb0, t->fb4, &p->pos, &a);
            FUN_40ef40(&w, &p->fb0, &p->pos);
        }
        else
        {
            FUN_449940(t->fb0, t->fb4, (Vec3_m3gs *)p->va4, &a);
            FUN_40ef40(&w, &p->fb0, (Vec3_m3gs *)p->va4);
        }
        FUN_449940(t->fb0, t->fb4, &w, &w);
        float angle = atan2(a.x - w.x, a.y - w.y);
        FUN_40a010();
        float scale;
        if (fabs(a.z) < 1.1920929e-07f)
            scale = 0.0f;
        else
            scale = t->fb4 * 3.0f / (0.0f - a.z) * 0.03125f;
        D3DXVec3TransformCoord(&v, (D3DXVECTOR3 *)&a, FUN_411210(3));
        D3DXMatrixTranslation(&m, a.x, 0.0f - a.y, v.z);
        FUN_428ac0(0x2c0006, &m, p->f98, scale, angle, 0);
        p->f98 += 2;
        if (p->f98 >= p->fa0)
            p->f98 = p->fa0 + 1;
    }
    if (!FUN_4aa140_p(p))
        return;
    p->f7c = 1;
    FUN_440b90(FUN_4aafc0);
    p->pos.x = p->f84.x = car->pos.x;
    p->pos.y = p->f84.y = car->pos.y;
    p->pos.z = p->f84.z = car->pos.z;
    p->rot.z = 0.0f;
    p->rot.y = 0.0f;
    p->rot.x = 0.0f;
    p->f50 *= 0.7f;
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a410(p->rot.y);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a360(p->f50, p->f50, p->f50);
    FUN_40a0d0(p);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4ac440)

struct Mine_m3gs
{
    char pad0[0x40];
    Vec3_m3gs pos;
    char pad4c[0x50 - 0x4c];
    float f50;
    unsigned int flags;
    char pad58[0x68 - 0x58];
    Vec3_m3gs rot;
    float f74;
    char pad78[0x7c - 0x78];
    int f7c;
    int f80;
    char pad84[0x94 - 0x84];
    float spin;
    char pad98[0xa0 - 0x98];
    int fa0;
    char pada4[0xa8 - 0xa4];
    int frame;
    char padac[0xb0 - 0xac];
    int last;
};

struct Car4_m3gs
{
    char pad0[0x14];
    Vec3_m3gs pos;
    char pad20[0x2c - 0x20];
    short ax;
    short ay;
    short az;
    char pad32[0x160 - 0x32];
    short yaw;
    char pad162[0xd28 - 0x162];
    Vec3_m3gs look;
};

struct Net2_m3gs
{
    int FUN_55a930();
};

extern Car4_m3gs *g_799d18_c4;
extern Net2_m3gs g_7f9460_n;
extern Vec3_m3gs g_681cac[5];
extern Vec3_m3gs g_681ce8[5];

float FUN_449360(float a);
void FUN_4289e0(int id, int a, D3DXMATRIX *m, int frame, float scale);

void FUN_4aa920(Mine_m3gs *p)
{
    Track_m3gs *t = g_79f574;
    Car4_m3gs *car = g_799d18_c4;
    if (!g_7f9460_n.FUN_55a930() && FUN_45c440() != 0x10 && FUN_45c440() != 0x19)
        return;
    if (p->frame == p->last && !p->f7c)
    {
        if (!(p->flags & 1) || !p->fa0)
            return;
    }
    if (p->f7c == 1)
        p->spin = (-0.2f);
    else if (p->f7c == 2)
        p->spin = 0.2f;
    p->f74 += 0.016666668f;
    p->rot.y += p->spin;
    p->f7c = 0;
    p->f80 = -1;
    if (0.0f == p->spin && p->frame <= p->last)
    {
        Vec3_m3gs tmp;
        Vec3_m3gs pts[5];
        D3DXMATRIX m;
        FUN_409f30();
        FUN_40a2d0(&car->look);
        FUN_40a410(FUN_4493a0(car->ay) * (3.14159265f / 32768.0f));
        FUN_40a3e0(FUN_4493a0(car->ax) * (3.14159265f / 32768.0f));
        FUN_40a440(FUN_4493a0(car->az) * (3.14159265f / 32768.0f));
        int i;
        for (i = 0; i < 5; i++)
        {
            if (p->frame <= 6)
                FUN_40f050(&tmp, &g_681cac[i], (6 - p->frame) * 0.1f + 1.5f);
            else
                FUN_40f050(&tmp, &g_681cac[i], 1.5f);
            Vec3_m3gs *v = &pts[i];
            FUN_40a820(v, &tmp);
            FUN_40ef10(v, &car->pos);
            v->x -= FUN_449360(FUN_4493a0(car->yaw) * (3.14159265f / 32768.0f)) * 3.0f;
            pts[i].z -= FUN_449370(FUN_4493a0(car->yaw) * (3.14159265f / 32768.0f)) * 3.0f;
        }
        FUN_40a010();
        FUN_409f90(t->view);
        Vec3_m3gs *v = pts;
        for (i = 5; i; i--, v++)
        {
            FUN_449940(t->fb0, t->fb4, v, v);
            float scale;
            if (fabs(v->z) < 1.1920929e-07f)
                scale = 0.0f;
            else
                scale = t->fb4 * 0.7f / (0.0f - v->z) * 0.03125f;
            D3DXMatrixTranslation(&m, v->x, 0.0f - v->y, 0.0f);
            FUN_4289e0(0x2c0002, 5, &m, p->frame, scale);
        }
        FUN_40a010();
        p->frame++;
        if (p->frame >= p->last)
            p->frame = p->last + 1;
    }
    float r = 3.0f - p->f74;
    if (0.0f >= r)
        FUN_4401d0(FUN_440b80());
    else if (1.0f >= r)
        p->flags = (p->flags & ~2) | (((int)(r * 60.0f) << 1) & 2);
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a410(p->rot.y);
    FUN_40a360(p->f50, p->f50, p->f50);
    FUN_40a0d0(p);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4aa920)

void FUN_4ab2e0(Mine_m3gs *p)
{
    Track_m3gs *t = g_79f574;
    Car4_m3gs *car = g_799d18_c4;
    if (!g_7f9460_n.FUN_55a930() && FUN_45c440() != 0x10 && FUN_45c440() != 0x19)
        return;
    if (p->frame == p->last && !p->f7c)
    {
        if (!(p->flags & 1) || !p->fa0)
            return;
    }
    if (p->f7c == 1)
        p->spin = (-0.2f);
    else if (p->f7c == 2)
        p->spin = 0.2f;
    p->f74 += 0.016666668f;
    p->rot.y += p->spin;
    p->f7c = 0;
    p->f80 = -1;
    if (0.0f == p->spin && p->frame <= p->last)
    {
        Vec3_m3gs tmp;
        Vec3_m3gs pts[5];
        D3DXMATRIX m;
        FUN_409f30();
        FUN_40a2d0(&car->look);
        FUN_40a410(FUN_4493a0(car->ay) * (3.14159265f / 32768.0f));
        FUN_40a3e0(FUN_4493a0(car->ax) * (3.14159265f / 32768.0f));
        FUN_40a440(FUN_4493a0(car->az) * (3.14159265f / 32768.0f));
        int i;
        for (i = 0; i < 5; i++)
        {
            if (p->frame <= 6)
                FUN_40f050(&tmp, &g_681ce8[i], (6 - p->frame) * 0.1f + 1.5f);
            else
                FUN_40f050(&tmp, &g_681ce8[i], 1.5f);
            Vec3_m3gs *v = &pts[i];
            FUN_40a820(v, &tmp);
            FUN_40ef10(v, &car->pos);
            v->x -= FUN_449360(FUN_4493a0(car->yaw) * (3.14159265f / 32768.0f)) * 3.0f;
            pts[i].z -= FUN_449370(FUN_4493a0(car->yaw) * (3.14159265f / 32768.0f)) * 3.0f;
        }
        FUN_40a010();
        FUN_409f90(t->view);
        Vec3_m3gs *v = pts;
        for (i = 5; i; i--, v++)
        {
            FUN_449940(t->fb0, t->fb4, v, v);
            float scale;
            if (fabs(v->z) < 1.1920929e-07f)
                scale = 0.0f;
            else
                scale = t->fb4 * 0.7f / (0.0f - v->z) * 0.03125f;
            D3DXMatrixTranslation(&m, v->x, 0.0f - v->y, 0.0f);
            FUN_4289e0(0x2c0002, 5, &m, p->frame, scale);
        }
        FUN_40a010();
        p->frame++;
        if (p->frame >= p->last)
            p->frame = p->last + 1;
    }
    float r = 3.0f - p->f74;
    if (0.0f >= r)
        FUN_4401d0(FUN_440b80());
    else if (1.0f >= r)
        p->flags = (p->flags & ~2) | (((int)(r * 60.0f) << 1) & 2);
    FUN_409f30();
    FUN_40a2d0(&p->pos);
    FUN_40a3e0(p->rot.x);
    FUN_40a440(p->rot.z);
    FUN_40a410(p->rot.y);
    FUN_40a360(p->f50, p->f50, p->f50);
    FUN_40a0d0(p);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4ab2e0)

struct Racer5_m3gs
{
    char pad0[0x14];
    Vec3_m3gs pos;
    char pad20[0x64 - 0x20];
    short lap;
    char pad66[0x230 - 0x66];
    int seg;
    char pad234[0x1080 - 0x234];
    Vec3_m3gs a0;
    Vec3_m3gs a1;
    Vec3_m3gs b0;
    Vec3_m3gs b1;
};

int FUN_4a3f80(Racer5_m3gs *c, int seg);
float FUN_449860(Vec3_m3gs *out, const Vec3_m3gs *p, const Vec3_m3gs *o, const Vec3_m3gs *dir);
float FUN_40f140(const Vec3_m3gs *a, const Vec3_m3gs *b);
float FUN_40efd0(const Vec3_m3gs *a, const Vec3_m3gs *b);

float FUN_4a6cf0(Racer5_m3gs *c)
{
    Vec3_m3gs e[2];
    Vec3_m3gs r2;
    Vec3_m3gs r1;
    Vec3_m3gs d;
    Vec3_m3gs p;
    Vec3_m3gs a;
    float l[2];
    if (!FUN_4a3f80(c, c->seg))
        return -1.0f;
    p = c->pos;
    p.y = 0.0f;
    a = c->b0;
    FUN_40efa0(&d, &c->b1, &c->b0);
    d.y = 0.0f;
    a.y = 0.0f;
    FUN_449860(&r1, &p, &a, &d);
    a = c->a0;
    FUN_40efa0(&d, &c->a1, &c->a0);
    d.y = 0.0f;
    a.y = 0.0f;
    FUN_449860(&r2, &p, &a, &d);
    l[0] = FUN_40f140(&p, &r1);
    l[1] = FUN_40f140(&p, &r2);
    FUN_40efa0(&e[0], &p, &r1);
    FUN_40efa0(&e[1], &p, &r2);
    if (FUN_40efd0(&e[0], &e[1]) > 0.0f)
        return (float)c->lap - l[0] / (l[1] - l[0]);
    float f = (float)c->lap;
    return l[0] / (l[1] + l[0]) + f;
}

KEEP_FUNCTION(FUN_4a6cf0)

struct Kstate_m3gs
{
    unsigned int b0 : 1;
    unsigned int b1 : 1;
    unsigned int kind : 5;
    unsigned int sub : 3;
};

struct Car6_m3gs
{
    int f0;
    unsigned int flags;
    char pad8[0x2c8 - 8];
    float time;
    float f2cc;
    float t;
    float speed;
    Vec3_m3gs pos;
    Vec3_m3gs rot;
    Kstate_m3gs state;
    int frames;
    float fade;
    char pad2fc[0xd90 - 0x2fc];
    int fd90;
    char padd94[0x1034 - 0xd94];
    Vec3_m3gs rot2;
    Vec3_m3gs pos2;
};

float FUN_4f6590(signed char i);
int FUN_4f6570(signed char i);
void FUN_5136c0_f(int src, float t, Vec3_m3gs *a, Vec3_m3gs *b);

// NONMATCHING: register choice for the FUN_5136c0 arguments (EXE: kind in eax, t in edx, &pos in ecx)
void FUN_4a2400(Car6_m3gs *c)
{
    c->flags &= 0x7fffffff;
    if (c->time > 0.0f)
    {
        c->time -= 0.0166112948f;
        if (c->t > 0.0f)
            c->state.b0 = 0;
        c->t += c->speed * 0.0166112948f;
        c->frames++;
        if (0.0f >= c->time)
        {
            c->state.b1 = 0;
            c->state.sub = 0;
            c->time = 0.0f;
            c->pos.x = c->pos.y = c->pos.z = 0.0f;
            c->pos2.x = c->pos2.y = c->pos2.z = 0.0f;
            c->rot.x = c->rot.y = c->rot.z = 0.0f;
            c->rot2.x = c->rot2.y = c->rot2.z = 0.0f;
            c->fade = FUN_4f6590(c->state.kind);
            c->fd90 = 0x3c;
        }
        c->flags |= 0x80000000;
    }
    else if (c->fade > 0.0f)
        c->fade -= 0.0166112948f;
    if (c->time > 0.0f)
    {
        FUN_5136c0_f(FUN_4f6570(c->state.kind), c->t, &c->pos, &c->rot);
        int s = c->state.sub;
        if (s == 1)
        {
            c->rot.y = 0.0f - c->rot.y;
            c->rot.z = 0.0f - c->rot.z;
        }
        else if (s == 2)
        {
            c->rot.x = 0.0f - c->rot.x;
            c->rot.y = 0.0f - c->rot.y;
        }
    }
}

KEEP_FUNCTION(FUN_4a2400)

struct Mark_m3gs
{
    char pad0[0x14];
    int lap;
    int start;
};

struct Pilot_m3gs
{
    char pad0[0x64];
    short lap;
    char pad66[0x68 - 0x66];
    int id;
    char pad6c[0xc36 - 0x6c];
    unsigned char pos;
};

extern int g_842280;
extern Spr2_m3gs g_8421e0;
extern int g_8421c0;
extern unsigned int g_8421cc;
extern unsigned int g_686254;
extern Mark_m3gs *g_8421d0;
extern Mark_m3gs *g_8421d4;
extern int g_686258;
extern Pilot_m3gs *g_799d18_p;
extern unsigned char g_8421c4;
extern unsigned int g_8421d8;
extern int g_686260[];
extern int g_68625c;

char FUN_4b02d0(int);
int FUN_44b780();
void FUN_4b02b0();
void FUN_4b0330();
int FUN_44c940(int);
void FUN_47da40();
void FUN_4b01e0();

void FUN_4b0590()
{
    if (g_842280 > 0)
        g_842280--;
    g_8421e0.FUN_4659f0();
    switch (g_8421c0)
    {
    case 1:
        g_8421c0 = 2;
        return;
    case 2:
        if (FUN_4b02d0(1))
            g_8421c0 = 3;
        g_686254 = 0;
        if (g_8421cc > 0)
        {
            g_8421d4 = g_8421d0;
            int v = g_8421d4->start;
            if (v == -1)
                v = FUN_44b780() - 10;
            g_686258 = v;
            g_8421d4->start = -1;
            return;
        }
        g_8421d4 = 0;
        return;
    case 3:
        if (g_8421d4 && g_799d18_p->lap > 0)
        {
            FUN_4b02b0();
            g_8421c0 = 4;
        }
        return;
    case 4:
    {
        int lim = g_8421d4->lap - 7;
        Pilot_m3gs *car = g_799d18_p;
        if (lim < 10)
            lim = 10;
        if (car->lap >= lim)
        {
            FUN_4b0330();
            g_8421c0 = 5;
            g_8421c4 = 1;
            g_842280++;
        }
        return;
    }
    case 5:
    {
        Pilot_m3gs *car = g_799d18_p;
        if (car->lap >= g_686258)
        {
            int pos = car->pos;
            if (g_686254 >= 1)
            {
                unsigned int k = g_8421d8;
                if (k < 2)
                {
                    if (pos <= 2)
                    {
                        g_8421d8 = k + 1;
                        goto done;
                    }
                }
                else if (pos == 1)
                {
                    g_8421d8 = k + 1;
                    goto done;
                }
                if (pos <= 4 && k)
                    g_8421d8 = k - 1;
            }
        done:
            g_686260[FUN_44c940(car->id)] = pos;
            g_68625c = pos;
            FUN_47da40();
            g_8421d4 = 0;
            if (g_686254 < 10)
            {
                g_8421c0 = 6;
                g_842280 = 150;
                return;
            }
            g_686254 = 3;
        }
        if (!g_842280)
            g_8421c4 = 0;
        return;
    }
    case 6:
        if (g_842280)
            return;
        FUN_4b01e0();
        break;
    }
    g_8421c0 = 3;
}

KEEP_FUNCTION(FUN_4b0590)

extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
extern "C" __declspec(dllimport) int __stdcall ReleaseSemaphore(void *, long, long *);

struct File_m3gs;

struct Handler_m3gs
{
    int (*open)(const char *name, const char *mode, File_m3gs *f);
    void *f4;
    void *f8;
    void *fc;
    void (*close)(File_m3gs *f);
};

struct File_m3gs
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    struct Stream_m3gs *stream;
    Handler_m3gs *handler;
    int f30;
};

struct Node_m3gs
{
    File_m3gs *file;
    Node_m3gs *next;
};

extern void *g_955a80;
extern Node_m3gs *g_955a7c;
extern int g_95b000;
extern Handler_m3gs g_752908;
extern char g_625e1c[];
extern int g_955ac0;
extern unsigned int g_955abc;
struct Stream_m3gs
{
    char pad[0x38];
};
extern Stream_m3gs *g_955ab8;
extern int g_95aff0;
extern void *g_955a64;
extern Node_m3gs *g_955a60;

void FUN_43a820(Stream_m3gs *stream);

// NONMATCHING: 0.85 (0.94 with 95aff0 in globals_unaliased.txt, requested): the EXE reuses the loaded file counter for the increment
Node_m3gs *FUN_4239c0(const char *name, const char *mode)
{
    Node_m3gs *node;
    File_m3gs *f;
    if (g_955a80 && WaitForSingleObject(g_955a80, 0xffffffff))
    {
        node = 0;
        f = 0;
    }
    else
    {
        Node_m3gs *n = g_955a7c;
        if (n)
        {
            g_955a7c = n->next;
            n->next = 0;
        }
        ReleaseSemaphore(g_955a80, 1, 0);
        node = n;
        f = n ? n->file : 0;
    }
    g_95b000 = 0;
    if (!f)
        goto out;
    if (g_752908.open(name, mode, f))
    {
        f->handler = &g_752908;
        if ((strstr(name, g_625e1c) && !strrchr(mode, 'u')) || strrchr(mode, 'g'))
        {
            for (int i = 0; i < g_955ac0; i++)
            {
                if (!(g_955abc & (1 << i)))
                {
                    f->stream = &g_955ab8[i];
                    FUN_43a820(f->stream);
                    g_955abc |= 1 << i;
                    break;
                }
            }
            if (!f->stream)
            {
                if (f->handler->close)
                    f->handler->close(f);
                g_95b000 = 1;
                goto fail;
            }
        }
        else
            f->stream = 0;
        int v = f->f10;
        f->f4 = 0;
        f->f8 = 0;
        f->fc = 0;
        f->f14 = v;
        if (f->stream)
            v = -1;
        f->f10 = v;
        f->f18 = g_95aff0;
        f->f1c = 0;
        f->f20 = 0;
        f->f30 = 0;
        f->f24 = 0;
        g_95aff0 = (g_95aff0 + 1) & 0xfffffff;
        if (!g_955a64 || !WaitForSingleObject(g_955a64, 0xffffffff))
        {
            node->next = g_955a60;
            g_955a60 = node;
            ReleaseSemaphore(g_955a64, 1, 0);
        }
        return node;
    }
fail:
    if (!g_955a80 || !WaitForSingleObject(g_955a80, 0xffffffff))
    {
        node->next = g_955a7c;
        g_955a7c = node;
        ReleaseSemaphore(g_955a80, 1, 0);
    }
out:
    return 0;
}

KEEP_FUNCTION(FUN_4239c0)

struct Kart2_m3gs
{
    char pad0[0x4e];
    short slip;
    char pad50[0x1f8 - 0x50];
    float speed;
    char pad1fc[0x2f0 - 0x1fc];
    unsigned char b2f0;
};

struct Stage_m3gs;

struct Racer7_m3gs
{
    char pad0[0x80];
    Stage_m3gs *stage;
    char pad84[0x39fc - 0x84];
    int f39fc;
    char pad3a00[0x758c - 0x3a00];
    int f758c;
    char pad7590[0x764c - 0x7590];
    float f764c;
    char pad7650[0x7660 - 0x7650];
    Kart2_m3gs *kart;
    int f7664;
    char pad7668[0x7690 - 0x7668];
    float t0;
    float t1;

    float FUN_4ff610(int a, int b);
    int FUN_505510(int a, float b);
};

struct Ev2_m3gs
{
    int id;
    char pad4[0x70 - 4];
    float time;
    int on;
};

struct Stage_m3gs
{
    short s0;
    short s2;
    char pad4[8 - 4];
    int state;
    char padc[0x24 - 0xc];
    int kind;
    float f28;
    float f2c;
    char pad30[0x34 - 0x30];
    int score;
    char pad38[0x58 - 0x38];
    Ev2_m3gs *ev;
    int f5c;
    int f60;
};

struct RuleBase_m3gs
{
    virtual void vf0();
    virtual void vf1();
    void FUN_521930();
};

struct Rule_m3gs : RuleBase_m3gs
{
    Racer7_m3gs *racer;
    int id;

    void FUN_50b4f0();
};

// NONMATCHING: register choice: the EXE copies the racer into eax for dt and reuses ebx for the reloaded racer
void Rule_m3gs::FUN_50b4f0()
{
    FUN_521930();
    Racer7_m3gs *r = racer;
    if (!r)
        return;
    Stage_m3gs *c = r->stage;
    if (!c || !r->kart)
        return;
    Ev2_m3gs *e = c->ev;
    if (!e || e->id != id)
        return;
    float dt = r->t0 - r->t1;
    int st = c->state;
    if (st == 1)
    {
        vf1();
        return;
    }
    if (st == 3)
    {
        r->f764c = 0.94f;
        return;
    }
    if (st == 4)
    {
        if (r->FUN_505510(0, 1.0f) == 1 && abs(racer->kart->slip) < 0x2050 && racer->kart->speed > 150.0f)
        {
            if (!e->on)
            {
                e->on = 1;
                e->time = 0.0f;
            }
        }
        else if (e->on)
        {
            e->on = 0;
            e->time = 0.0f;
        }
        e->time += dt;
        Racer7_m3gs *rr;
        float rate;
        rate = g_6addc4 / ((c->s2 - c->s0) * 0.9f);
        rr = racer;
        if (rr->f7664)
        {
            rr->f758c = 1;
            return;
        }
        if (e->on && !(rr->kart->b2f0 & 2))
            c->f28 += rate * dt;
        return;
    }
    if (st == 5)
    {
        r->f764c = 1.0f;
        racer->f39fc = 0;
        if (c->kind == 6)
        {
            float k = (c->f28 - c->f2c - g_6addc4) / (g_6addc4 * 1.1111112f - g_6addc4);
            if (k > 1.0f)
                k = 1.0f;
            c->score += (int)(racer->FUN_4ff610(c->f5c, c->f60) * 40.0f) - (int)(k * -30.0f);
        }
    }
}

KEEP_METHOD(void, Rule_m3gs, FUN_50b4f0, ())

struct Shop3_m3gs
{
    char pad0[0x16cb];
    signed char mode;
    char pad16cc[0x16d4 - 0x16cc];
    Unlock_m3gs unlock;

    char FUN_4ebf90(int k);
};

char Shop3_m3gs::FUN_4ebf90(int k)
{
    int m = mode;
    if (m)
    {
        switch (m)
        {
        case 1:
            if (g_5e3104[k] != 0xe)
                return 0;
            break;
        case 2:
            if (g_5e3104[k] != 0xf && g_5e3104[k] != 0x10)
                return 0;
            break;
        case 3:
            if (g_5e3104[k] != 0x11 && g_5e3104[k] != 0x12)
                return 0;
            break;
        case 4:
            if (k < 15)
                return 0;
            break;
        }
    }
    switch (k)
    {
    case 0:
        return unlock.b4;
    case 1:
        return 1;
    case 2:
        return unlock.b8;
    case 3:
        return unlock.b24;
    case 4:
        return 1;
    case 5:
        return unlock.b28;
    case 6:
        return unlock.b10;
    case 7:
        return unlock.b6;
    case 8:
        return unlock.b26;
    case 9:
        return unlock.b22;
    case 10:
        return unlock.b12;
    case 11:
        return unlock.b14;
    case 12:
        return unlock.b16;
    case 13:
        return unlock.b18;
    case 14:
        return unlock.b20;
    case 15:
        return unlock.b5;
    case 16:
        return unlock.b1;
    case 17:
        return unlock.b9;
    case 18:
        return unlock.b25;
    case 19:
        return unlock.b3;
    case 20:
        return unlock.b29;
    case 21:
        return unlock.b11;
    case 22:
        return unlock.b7;
    case 23:
        return unlock.b27;
    case 24:
        return unlock.b23;
    case 25:
        return unlock.b13;
    case 26:
        return unlock.b15;
    case 27:
        return unlock.b17;
    case 28:
        return unlock.b19;
    case 29:
        return unlock.b21;
    }
    return 0;
}

KEEP_METHOD(char, Shop3_m3gs, FUN_4ebf90, (int))

struct Body_m3gs
{
    char pad0[0x20];
    float pmin;
    float pmax;
    float roll;
    float rmax;
};

struct Car8_m3gs
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char model;
    char pad12[0xf0 - 0x12];
    char mat[0x1cc - 0xf0];
    float slope;
    char pad1d0[0x1f4 - 0x1d0];
    unsigned int rpm;
    char pad1f8[0x30c - 0x1f8];
    float base;
    float phase;
    char pad314[0xd34 - 0x314];
    short steer;
};

Body_m3gs *FUN_4866c0_b(int);

// NONMATCHING: 0.71: the EXE has one more 4-byte local and keeps the zero in xmm3 (KEEP_FUNCTION gives it the EXE's stack argument)
void FUN_4a2910(Car8_m3gs *c)
{
    Body_m3gs *m = FUN_4866c0_b(c->model);
    Vec3_m3gs pos;
    float pitch;
    float roll;
    pos.z = 0.0f;
    pos.y = 0.0f;
    pos.x = 0.0f;
    roll = 0.0f;
    pitch = 0.0f;
    if (c->rpm > 100)
    {
        float s = c->rpm * 0.01f - 1.0f;
        if (s > 4.0f)
            s = 4.0f;
        c->phase += s;
        if (c->phase > 255.0f)
            c->phase = 0.0f;
        float sn = FUN_449360(FUN_4493a0((int)(c->phase * 4096.0f)) * (3.14159265f / 32768.0f));
        int r = rand() & 0x7fff;
        pos.y = (r * 3.05175781e-05f + 0.5f) * 0.666666687f * sn * (s * 0.5f) * c->base;
        pos.y += c->base;
    }
    int on = c->flags & 1;
    if (on)
    {
        float a;
        if (-1.57079637f > c->slope || 1.57079637f > c->slope)
            a = -1.57079637f > c->slope ? -1.57079637f : c->slope;
        else
            a = 1.57079637f;
        float t = c->rpm * 0.00208333344f;
        float p;
        if (0.0f > a)
            p = m->pmin * t;
        else
            p = (1.0f - t) * m->pmax;
        pitch = p * a * a * 0.405284703f;
        if (m->pmin > pitch)
            pitch = m->pmin;
        else if (pitch > m->pmax)
            pitch = m->pmax;
    }
    if (g_78026c == 3 || on != 1)
    {
        float ang = FUN_4493a0(c->steer) * (3.14159265f / 32768.0f);
        float r;
        if (ang > m->rmax)
            r = m->rmax;
        else
        {
            r = ang;
            if (0.0f - m->rmax > ang)
                r = 0.0f - m->rmax;
        }
        roll = m->roll / m->rmax * r;
    }
    FUN_409f30();
    FUN_40a2d0(&pos);
    FUN_40a410(0.0f);
    FUN_40a3e0(pitch);
    FUN_40a440(roll);
    FUN_40a0d0(c->mat);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4a2910)


extern int g_5e5e18[];
extern int g_5e5e40[];

void FUN_4295d0_f(int id, Vec3_m3gs *pos, int a, int b, float scale, float c, float z, int d, int e);

// NONMATCHING: register/stack allocation (EXE keeps scale in edi, z in ebx, count on the stack) and the two sign draw calls are tail-merged
void __stdcall FUN_50f320(Vec3_m3gs *base, Vec3_m3gs *dir, int value, float z, float scale, int sign, int plus)
{
    Vec3_m3gs tmp;
    Vec3_m3gs pos;
    int count;
    int d[3];
    float step = scale * 1.25f;
    int n = abs(value);
    if (n >= 100)
    {
        d[0] = n / 100;
        d[1] = (n - d[0] * 100) / 10;
        d[2] = n - (d[1] + d[0] * 10) * 10;
        count = 3;
    }
    else if (n >= 10)
    {
        d[0] = n / 10;
        d[1] = n - d[0] * 10;
        count = 2;
    }
    else
    {
        d[0] = n;
        count = 1;
    }
    float w = count * step;
    if (sign)
        w += step;
    w *= 0.5f;
    float sc = scale;
    float zz = z;
    int first = 0;
    if (plus)
    {
        first = 1;
        FUN_40f050(&tmp, dir, w);
        FUN_40efa0(&pos, base, &tmp);
        FUN_4295d0_f(0x460019, &pos, -1, 0, sc, 0.0f, z + 0.785398185f, first, 0);
    }
    else if (sign)
    {
        first = 1;
        FUN_40f050(&tmp, dir, w);
        FUN_40efa0(&pos, base, &tmp);
        FUN_4295d0_f(value < 0 ? 0x46000e : 0x460019, &pos, -1, 0, sc, 0.0f, zz, first, 0);
    }
    for (int i = 0; i < count; i++)
    {
        FUN_40f050(&tmp, dir, (i + first) * step - w);
        FUN_40ef40(&pos, base, &tmp);
        FUN_4295d0_f(value < 0 ? g_5e5e18[d[i]] : g_5e5e40[d[i]], &pos, -1, 0, sc, 0.0f, zz, 1, 0);
    }
}

KEEP_FUNCTION(FUN_50f320)

struct Writer518_m3gs : Buffer_m3gs
{
    virtual void write(const void *p, int size);

    char storage[0x518];

    Writer518_m3gs() : Buffer_m3gs(storage, 0x518)
    {
    }
};

struct WriterC_m3gs : Buffer_m3gs
{
    virtual void write(const void *p, int size);

    char storage[0x518];

    WriterC_m3gs();
};

struct Packet530_m3gs
{
    WriterC_m3gs w;
    int pad;
};

struct Peer2_m3gs;

struct Net3_m3gs
{
    char pad0[0x5c];
    Peer2_m3gs *peer;
    char pad60[0x68 - 0x60];
    int counts[7];
    char pad84[0x98 - 0x84];
    int f98;
    char pad9c[0xa4 - 0x9c];
    unsigned short wa4;

    Peer2_m3gs *FUN_453e70(int id);
};

struct Peer2_m3gs
{
    char pad0[8];
    int state;
    char padc[0x254 - 0xc];
    int wait;
    unsigned char dirty[7];
    char pad25f[0x264 - 0x25f];
    unsigned short pending[4];
    unsigned char leaving;
    unsigned char kicked;
    char pad26e[0x288 - 0x26e];
    int since;
    char pad28c[0x290 - 0x28c];
    int since2;

    char FUN_4f4b90();
    void FUN_4f4cd0(int reason);
    void FUN_4f4790(WriterC_m3gs *w);
    void FUN_4f4ed0(WriterC_m3gs *w);
    void FUN_4f4ed0(Writer518_m3gs *w);
};

extern Net3_m3gs *g_7d68ac_n3;
Net3_m3gs **g_7d68ac_n3_addr_gs = &g_7d68ac_n3;
extern Packet530_m3gs g_63afb0[7];
int FUN_43fa00();

char FUN_5165f0(Peer2_m3gs *p)
{
    int st = p->state;
    if (st == 7)
        return 0;
    if (p->leaving)
    {
        p->FUN_4f4cd0((p->kicked != 0) + 2);
        return 1;
    }
    if (!st)
        return 1;
    int limit;
    if (g_7d68ac_n3->peer->state == 3)
    {
        limit = 0xf0;
        if (st == 3)
            goto timed;
    }
    limit = 0x168;
timed:
    p->wait += FUN_43fa00();
    if (p->wait >= limit)
        return 0;
    char ok = p->FUN_4f4b90();
    int i;
    if (ok && p->since > 7)
    {
        for (i = 0; i < 4; i++)
        {
            if (p->pending[i])
            {
                Peer2_m3gs *q = g_7d68ac_n3->FUN_453e70(p->pending[i]);
                if (q && q != p && q != g_7d68ac_n3->peer)
                {
                    WriterC_m3gs w;
                    put8(&w, 0xe);
                    q->FUN_4f4790(&w);
                    p->FUN_4f4ed0(&w);
                }
                p->pending[i] = 0;
                p->since = 0;
                break;
            }
        }
    }
    int sum = 0;
    for (i = 0; i < 7; i++)
    {
        if ((ok && p->dirty[i] && p->since > 7) || (i == 2 && g_7d68ac_n3->f98 < 6))
        {
            p->FUN_4f4ed0(&g_63afb0[i].w);
            p->dirty[i] = 0;
            p->since = 0;
        }
        sum += g_7d68ac_n3->counts[i];
    }
    if (ok && p->since2 > 10)
    {
        Writer518_m3gs w;
        put8(&w, 0xf);
        put32(&w, sum);
        if (p->state == 1 || p->state == 2)
            put16u(&w, g_7d68ac_n3->wa4);
        p->FUN_4f4ed0(&w);
        p->since2 = 0;
    }
    return 1;
}

KEEP_FUNCTION(FUN_5165f0)

struct Row_m3gs
{
    int on;
    char pad[0x144c - 4];
};

struct Pane_m3gs
{
    void FUN_51cb70(int a, int b);
};

struct Board_m3gs
{
    char pad0[0x34];
    char sel;
    char pad35[0x33c - 0x35];
    Pane_m3gs pane;
    char pad33d[0x13414 - 0x33d];
    Row_m3gs rows[(0x26458 - 0x13414) / 0x144c];
    char pad[0x26458 - 0x13414 - ((0x26458 - 0x13414) / 0x144c) * 0x144c];
    char hl;
    signed char mode;
    char pad2645a[0x26988 - 0x2645a];
    int st;
    char pad2698c[0x271e0 - 0x2698c];
    int col;

    void FUN_4d9910(char a, char b, int x, int y, int input);
};

extern char g_7d68bc;
extern int g_6939f4;

// NONMATCHING: the EXE materialises the constant 1 in ebx and keeps the done flag on the stack (3052 uses immediates and a register)
void Board_m3gs::FUN_4d9910(char a, char b, int x, int y, int input)
{
    char done = 0;
    char m;
    if (!b)
    {
        if (g_7d68bc)
            goto reset;
        m = mode;
        if (m != 3 && m)
        {
            if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) != 0x80 || mode < 7)
                return;
        }
        if (!sel)
            return;
        if (input == 1)
        {
            if (sel == 1)
            {
                y = 5;
                hl = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                y = 0;
                sel = 7;
                hl = 2;
                done = 1;
            }
        }
        if (a && input == 1 && st == 1)
            pane.FUN_51cb70(x, x);
        if (done)
            goto last;
        rows[y + x].on = 1;
        g_6939f4 = y;
        col = x;
        return;
    }
    if (g_7d68bc && mode != 3)
    {
    reset:
        sel = 0;
        hl = 0;
        g_6939f4 = 5;
        return;
    }
    m = mode;
    if (m != 3 && (m || g_7d68bc))
    {
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) != 0x80 || mode < 7)
            return;
    }
    if (!sel)
        return;
    if (input == 6)
    {
        int s = st;
        if (s == 5 && y == 5)
        {
            y = 4;
            sel = 1;
        }
        if (s == 1 && y == 5)
        {
            y = 4;
            sel = 2;
        }
    }
    else if (input == 1)
    {
        int s = st;
        if (s == 6)
        {
            x = 0;
            if (sel == 1)
            {
                y = 5;
                goto chk;
            }
            if (sel == 7)
            {
                y = 0;
                sel = 6;
                goto chk;
            }
        }
    chk:
        if (s == 1)
        {
            if (sel == 1)
            {
                y = 5;
                hl = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                y = 0;
                sel = 7;
                hl = 2;
                done = 1;
            }
        }
        if (s == 5)
        {
            if (sel == 1)
                y = 4;
            else if (sel == 7)
            {
                y = 0;
                sel = 5;
            }
            x = 0;
        }
        if (s == 1)
            pane.FUN_51cb70(x, x);
        if (done)
            goto last;
    }
    rows[y + x].on = 1;
last:
    col = x;
    g_6939f4 = y;
}

KEEP_METHOD(void, Board_m3gs, FUN_4d9910, (char, char, int, int, int))

extern int g_5e5d98[];
void FUN_424940(int);
int FUN_44fe40();

// NONMATCHING: the EXE computes rand() % 10 * 0.1f + 1.0f on x87 (fild/fmul/fadd); 3052 uses cvtsi2ss/SSE
void Pick_m3gs::FUN_50d1c0(Event_m3gs *e)
{
    int i;
    if (e->f4 == 3)
    {
        racer->FUN_4fe920();
        racer->f164 = 1;
    }
    else if (e->type == 5)
    {
        for (i = 0; i < 10; i++)
            spr[i].FUN_465250();
        racer->FUN_4fe980();
        racer->f164 = 0;
    }
    else if (e->type < 5)
    {
        short lap = racer->kart->lap;
        if (lap >= b[0].when && lap < end - 40)
        {
            if (a[0].b5 < 200)
                delay--;
            if (delay <= 0)
            {
                for (int k = 0; k < 10; k++)
                {
                    if (spr[k].f8 == -1)
                    {
                        int r = rand() % 10;
                        spr[k].FUN_465860((void *)0x46005a, -1, -1, 9, 3, 0.0f, -50.0f, 0.55f, 0.55f, r * 0.1f + 1.0f, 0);
                        spr[k].FUN_465970();
                        delay = rand() % 40 + 30;
                        k = 10;
                        vals[a[0].b4]++;
                        a[0].b5 = (unsigned char)vals[a[0].b4];
                        for (int j = 0; j < a[0].bc; j++)
                        {
                            if (j == a[0].b4)
                                continue;
                            do
                                vals[j] = rand() % 8 + a[0].b5 - 4;
                            while (vals[j] <= 0 || vals[j] == a[0].b5);
                        }
                        FUN_424940(0x188);
                        FUN_424940(g_5e5d98[FUN_44fe40() % 3]);
                    }
                }
            }
        }
        for (i = 0; i < 10; i++)
            spr[i].FUN_4659f0();
    }
    if (e->type != 4)
        return;
    Kart_m3gs *kt = racer->kart;
    Course_m3gs *c = e->course;
    i = 0;
    if (c->count_a > 0)
    {
        RecA_m3gs *r = a;
        do
        {
            if (r->active && kt->lap >= r->when)
            {
                if (FUN_50bfd0(r->bc, r->b4))
                {
                    e->score += g_6addc4 * 1.1f / c->count_a;
                    racer->hit = 1;
                    FUN_428320(0x2c0002, 5, 3);
                }
                r->active = 0;
            }
            i++;
            r++;
        } while (i < c->count_a);
    }
}

KEEP_METHOD(void, Pick_m3gs, FUN_50d1c0, (Event_m3gs *))

struct Zone_m3gs
{
    int start;
    int end;
    float f8;
    float fc;
    int id;
    int done;
};

struct Course2_m3gs
{
    char pad0[0x7c];
    Zone_m3gs *zones;
};

struct Stage2_m3gs
{
    short base;
    char pad2[0x28 - 2];
    float f28;
    float f2c;
    char pad30[0x58 - 0x30];
    Course2_m3gs *course;
};

struct Kart3_m3gs
{
    char pad0[0x1058];
    int zone;
};

struct Racer8_m3gs
{
    char pad0[0x7660];
    Kart3_m3gs *kart;

    int FUN_505510(int a, float b);
};

struct Rule2_m3gs
{
    void *vt;
    Racer8_m3gs *racer;
    char pad8[0xc - 8];
    int count;
    char pad10[0x14 - 0x10];
    float len;
    int state;
    float last;
    float start;
    int cur;
    int next;
    int sel;

    void FUN_509010(Stage2_m3gs *st);
};

int FUN_4536c0(int);

void Rule2_m3gs::FUN_509010(Stage2_m3gs *st)
{
    Kart3_m3gs *k = racer->kart;
    float pos = FUN_4a6cf0((Racer5_m3gs *)k);
    cur = -1;
    next = -1;
    Zone_m3gs *z = st->course->zones;
    int i;
    for (i = 0; i < count; i++)
    {
        Zone_m3gs *e = &z[i];
        if (e->done == 1)
            continue;
        int b = st->base;
        if (pos >= (float)(e->start + b) + e->f8 && (float)(e->end + b) + e->fc >= pos)
        {
            cur = i;
            i = count;
            continue;
        }
        if (pos > (float)(e->end + b) + e->fc)
            e->done = 1;
    }
    if (cur == -1)
    {
        for (i = -1; i < count - 1; i++)
        {
            if (z[i + 1].done != 1 && (float)(z[i + 1].start + st->base) + z[i + 1].f8 >= pos)
            {
                next = i + 1;
                i = count;
            }
        }
    }
    switch (state)
    {
    case 0:
        k->zone = 0;
        if (FUN_4536c0(0x10))
        {
            state = 1;
            FUN_424940(0x9bc);
            start = pos;
            if (next != -1)
                sel = next;
            else if (cur != -1)
                sel = cur;
            else
                sel = -2;
        }
        break;
    case 1:
        if (FUN_4536c0(0x10))
        {
            if (sel == cur)
            {
                if (racer->FUN_505510(0, 1.0f))
                    st->f28 += (pos - last) / len * g_6addc4 * 1.25f;
                k->zone = z[cur].id;
            }
            else
                st->f2c += (pos - last) / len * g_6addc4 * 0.25f;
        }
        else
        {
            state = 0;
            FUN_424940(0x81bc);
        }
        break;
    }
    last = pos;
}

KEEP_METHOD(void, Rule2_m3gs, FUN_509010, (Stage2_m3gs *))

struct Q4_m3gs
{
    int v[4];
};

struct Car9_m3gs
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x14 - 8];
    Vec3_m3gs pos;
    float f20;
    float f24;
    float f28;
    short ax;
    short ay;
    short az;
    char pad32[0x5c - 0x32];
    Q4_m3gs q;
    char pad6c[0x16c - 0x6c];
    Vec3_m3gs prevpos;
    char pad178[4];
    short pax;
    short pay;
    short paz;
    char pad182[2];
    Q4_m3gs pq;
    char pad194[0x1c4 - 0x194];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    int kmh;
    char pad1f8[0x1fc - 0x1f8];
    short vx;
    short vy;
    short vz;
    char pad202[0x2d8 - 0x202];
    Vec3_m3gs tgt;
    Vec3_m3gs tgt2;
    char pad2f0[0xc2c - 0x2f0];
    short tilt;
    short tilt2;
    char padc30[0xd24 - 0xc30];
    float lift;
    Vec3_m3gs liftv;
    char padd34[0x1034 - 0xd34];
    Vec3_m3gs prevtgt2;
    Vec3_m3gs prevtgt;
};

void FUN_458810(Car9_m3gs *c);
float FUN_40f0e0(const Vec3_m3gs *v);
void FUN_449800(Vec3_m3gs *out, const Vec3_m3gs *v);
short __stdcall FUN_4493b0(float a);
void FUN_49f860(Car9_m3gs *c);
void FUN_4a2400_c(Car9_m3gs *c);
void FUN_40f080(Vec3_m3gs *out, const Vec3_m3gs *v, float len);
void FUN_4a2650(Car9_m3gs *c);
void FUN_4a2910_c(Car9_m3gs *c);
void FUN_4a2ee0(Car9_m3gs *c);

void FUN_4a5c70(Car9_m3gs *c)
{
    Vec3_m3gs v;
    Vec3_m3gs d;
    Vec3_m3gs e;
    Vec3_m3gs ang;
    c->prevpos = c->pos;
    c->pax = c->ax;
    c->pay = c->ay;
    c->paz = c->az;
    c->pq = c->q;
    c->prevtgt2 = c->tgt2;
    c->prevtgt = c->tgt;
    FUN_458810(c);
    v.x = 0.0f - c->f20;
    v.y = 0.0f - c->f24;
    v.z = 0.0f - c->f28;
    c->speed = FUN_40f0e0(&v);
    c->kmh = (int)(c->speed * 216.720001f);
    FUN_449800(&ang, &v);
    c->vx = FUN_4493b0(ang.x * 10430.3779f);
    c->vy = FUN_4493b0(ang.y * 10430.3779f);
    c->vz = FUN_4493b0(ang.z * 10430.3779f);
    if (!(c->flags & 0x800000))
    {
        FUN_49f860(c);
        FUN_4a2400_c(c);
    }
    else
    {
        FUN_40efa0(&d, &c->tgt, &c->prevtgt);
        float l = FUN_40f0e0(&d);
        if (l > c->speed)
            l = c->speed;
        l = FUN_449370(c->tgt2.y) * l;
        if (0.0f > l)
            l = 0.0f;
        FUN_40f080(&d, &d, l);
        FUN_40ef40(&c->tgt, &c->prevtgt, &d);
        void *m = FUN_44bec0();
        FUN_409f90(m);
        FUN_449640(&e, (Mat_m3gs *)m);
        c->ax = FUN_4493b0(e.x * 10430.3779f);
        c->ay = FUN_4493b0(e.y * 10430.3779f);
        c->az = FUN_4493b0(e.z * 10430.3779f);
        FUN_40a010();
    }
    FUN_4a2650(c);
    FUN_4a2910_c(c);
    FUN_4a2ee0(c);
}

KEEP_FUNCTION(FUN_4a5c70)

void FUN_40a270(Vec3_m3gs *v);
char FUN_4872f0();

// NONMATCHING: EXE tail-duplicates the liftv copy and the 0x800000 matrix block into both branches; 3052 merges them
void FUN_4a2650(Car9_m3gs *c)
{
    float t = FUN_4493e0();
    FUN_409f30();
    float u = 1.0f - t;
    Vec3_m3gs a;
    Vec3_m3gs v;
    Vec3_m3gs b;
    FUN_40f180(&v, &c->pos, t, &c->prevpos, u);
    FUN_40a2d0(&v);
    a.x = FUN_4493a0(c->ax) * (3.14159265f / 32768.0f);
    a.y = FUN_4493a0(c->tilt + c->ay) * (3.14159265f / 32768.0f);
    a.z = FUN_4493a0(c->az) * (3.14159265f / 32768.0f);
    b.x = FUN_4493a0(c->pax) * (3.14159265f / 32768.0f);
    b.y = FUN_4493a0(c->tilt2 + c->pay) * (3.14159265f / 32768.0f);
    b.z = FUN_4493a0(c->paz) * (3.14159265f / 32768.0f);
    FUN_40f480(&a, &b, &a, t);
    FUN_40a410(a.y);
    FUN_40a3e0(a.x);
    FUN_40a440(a.z);
    if (c->lift > 1.1920929e-07f)
    {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = c->lift;
        FUN_40a7d0(&v, &v);
        FUN_40a270(&v);
    }
    c->liftv = v;
    if (c->flags & 0x800000)
    {
        FUN_40f180(&v, &c->tgt, t, &c->prevtgt, u);
        FUN_40a2d0(&v);
        FUN_40f480(&a, &c->prevtgt2, &c->tgt2, t);
        if (FUN_4872f0() == 6 || FUN_4872f0() == 15)
        {
            FUN_40a440(a.z);
            FUN_40a410(a.y);
            FUN_40a3e0(a.x);
        }
        else
        {
            FUN_40a410(a.y);
            FUN_40a440(a.z);
            FUN_40a3e0(a.x);
        }
    }
    else if ((c->flags & 0x80000000) == 0x80000000)
    {
        FUN_40f180(&v, &c->tgt, t, &c->prevtgt, u);
        FUN_40a2d0(&v);
        FUN_40f480(&a, &c->prevtgt2, &c->tgt2, t);
        FUN_40a440(a.z);
        FUN_40a410(a.y);
        FUN_40a3e0(a.x);
    }
    FUN_40a0d0((char *)c + 0xb0);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4a2650)

struct Res_m3gs
{
    void *data;
    char *buf;
    int state;
    int pos;
};

extern void *g_84d908;
extern char g_5da2d8[];
extern char g_62563c[];
void FUN_440d50(int);
void FUN_440d70();
void FUN_440d90(const char *);
void *FUN_580c33(unsigned int);
void FUN_580c38(void *);
unsigned int FUN_423f10(void *);
int FUN_423cb0(void *, int, int, void *);
int FUN_423cf0(void *, int, int, void *, int);
int FUN_423e30(void *, int);
void FUN_423bd0(void *);

int FUN_4f12a0(const char *path, Res_m3gs *r, int async, int lock)
{
    if (r)
    {
        if (r->state == 1)
        {
            if (lock)
                FUN_440d50(1);
            else
                FUN_440d50(0);
            if (r->buf)
            {
                FUN_580c38(r->buf);
                r->buf = 0;
            }
            if (async)
            {
                g_84d908 = FUN_4239c0(path, g_5da2d8);
                if (!g_84d908)
                {
                    FUN_440d70();
                    return 0;
                }
            }
            else
                g_84d908 = FUN_4239c0(path, g_62563c);
            if (g_84d908)
            {
                if (FUN_423f10(g_84d908) > 0)
                {
                    FUN_440d90(path);
                    r->buf = (char *)FUN_580c33(FUN_423f10(g_84d908));
                    FUN_440d90(0);
                    if (r->buf)
                    {
                        if (async)
                            r->pos = FUN_423cf0(r->buf, FUN_423f10(g_84d908), 0, g_84d908, 0);
                        else
                            r->pos = FUN_423cb0(r->buf, FUN_423f10(g_84d908), 1, g_84d908);
                        r->state = 2;
                    }
                    FUN_440d70();
                    goto loaded;
                }
                FUN_440d70();
                FUN_423bd0(g_84d908);
            }
            else
                FUN_440d70();
            r->buf = 0;
            r->data = 0;
            r->state = 3;
            return 1;
        }
loaded:
        if (r->state == 2 && (!async || FUN_423e30(g_84d908, r->pos)))
        {
            int n = *(int *)(r->buf + 4);
            int *p = (int *)(r->buf + 8);
            for (int i = 0; i < n; i++)
                *(char **)(r->buf + p[i * 2]) = r->buf + p[i * 2 + 1];
            r->data = p + n * 2;
            r->state = 3;
            FUN_423bd0(g_84d908);
            return 1;
        }
    }
    return 0;
}

KEEP_FUNCTION(FUN_4f12a0)

struct Car10_m3gs
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x70 - 0x8];
    char mat[0x40];
    char padb0[0x338 - 0xb0];
    float x0;
    char pad33c[0x340 - 0x33c];
    float z0;
    float x1;
    char pad348[0x34c - 0x348];
    float z1;
    char pad350[0xd28 - 0x350];
    Vec3_m3gs look;
};

struct Slot10_m3gs
{
    Car10_m3gs *car;
    char pad4[0x38];
};

extern Slot10_m3gs g_799d18_s10[];
extern unsigned char g_79fb50_s10[24];

void FUN_40a220(const void *m);
void FUN_40a240();

// NONMATCHING: 3052 biases the loop index (i+8 IV with g_79fb50-8 base) and down-counts; the EXE keeps i and count on the stack
int FUN_4aa370(Probe_m3gs *p)
{
    __declspec(align(16)) D3DXMATRIX m;
    Vec3_m3gs v;
    Vec3_m3gs d;
    Vec3_m3gs look;
    float hx;
    float hz;
    int count = 24;
    switch ((int)p->shape)
    {
    case 0x570021:
    case 0x570022:
    case 0x570023:
    case 0x570024:
    case 0x57002a:
    case 0x57002b:
    case 0x57002c:
    case 0x570031:
    case 0x570039:
        count = 1;
        break;
    }
    FUN_409ef0();
    int hit = 0;
    Slot10_m3gs *s = g_799d18_s10;
    for (int i = 0; i < count; i++, s++)
    {
        if ((g_79fb50_s10[i] & 3) != 2)
            continue;
        Car10_m3gs *car = s->car;
        look = car->look;
        hx = (car->x0 - car->x1) * 0.5f;
        hz = (car->z0 - car->z1) * 0.5f;
        FUN_40efa0(&d, &p->pos, &look);
        FUN_40a020();
        FUN_40a2d0(&look);
        FUN_40a220(car->mat);
        FUN_40a0d0(&m);
        FUN_40a240();
        FUN_40a7d0(&v, &p->pos);
        float r = p->radius + hz;
        if (0.0f - r > v.z || v.z > r)
            continue;
        r = p->radius + hx;
        if (v.x > r || 0.0f - r > v.x)
            continue;
        if (g_78026c == 0x10 && (car->flags & 1) && !(car->flags & 2) && p->kind)
            FUN_424940(p->kind);
        hit = 1;
        p->hit = i + 8;
    }
    FUN_40a010();
    return hit;
}

KEEP_FUNCTION(FUN_4aa370)

float FUN_40f110(const Vec3_m3gs *v);

// NONMATCHING: 3052 biases the loop index (i+8 IV with g_79fb50-8 base); the EXE keeps i plain and reloads p each use
int FUN_4aa140(Probe_m3gs *p)
{
    __declspec(align(16)) D3DXMATRIX m;
    Vec3_m3gs v;
    Vec3_m3gs d;
    Vec3_m3gs look;
    float range = 3.0f;
    int count = 24;
    switch ((int)p->shape)
    {
    case 0x2450003d:
        range = 20.0f;
    case 0x570021:
    case 0x570022:
    case 0x570023:
    case 0x570024:
    case 0x57002a:
    case 0x57002b:
    case 0x57002c:
    case 0x570031:
    case 0x570039:
    case 0x24500046:
        count = 1;
        break;
    }
    FUN_409ef0();
    int hit = 0;
    Slot10_m3gs *s = g_799d18_s10;
    for (int i = 0; i < count; i++, s++)
    {
        if ((g_79fb50_s10[i] & 3) != 2)
            continue;
        Car10_m3gs *car = s->car;
        look = car->look;
        FUN_40efa0(&d, &p->pos, &look);
        if (FUN_40f110(&d) > range * range)
            continue;
        FUN_40a020();
        FUN_40a2d0(&look);
        FUN_40a220(car->mat);
        FUN_40a0d0(&m);
        FUN_40a240();
        FUN_40a7d0(&v, &p->pos);
        float hx = (car->x0 - car->x1) * 0.5f;
        float hz = (car->z0 - car->z1) * 0.5f;
        float r = p->radius + hz;
        if (0.0f - r > v.z || v.z > r)
            continue;
        r = p->radius + hx;
        if (v.x > r || 0.0f - r > v.x)
            continue;
        if (g_78026c == 0x10 && (car->flags & 1) && !(car->flags & 2) && p->kind)
            FUN_424940(p->kind);
        hit = 1;
        p->hit = i + 8;
    }
    FUN_40a010();
    return hit;
}

KEEP_FUNCTION(FUN_4aa140)

float FUN_449390(float x);


static __forceinline int Cross_m3gs(const float *s, const float *b, float d, float plane, int i, int j)
{
    if (FUN_449390(d) < 1e-08f)
        return 0;
    float t = (plane - s[i]) / d;
    if (!(t >= 0.0f && 1.0f >= t))
        return 0;
    float v = (1.0f - t) * s[j] + s[j + 3] * t;
    if (b[j + 3] > v || v > b[j])
        return 0;
    return 1;
}

static __forceinline int Low_m3gs(const float *s, const float *b, int i, int j)
{
    float d = s[i + 3] - s[i];
    return !(d >= 1e-08f) && Cross_m3gs(s, b, d, b[i], i, j);
}

static __forceinline int High_m3gs(const float *s, const float *b, int i, int j)
{
    float d = s[i + 3] - s[i];
    return !((-1e-08f) >= d) && Cross_m3gs(s, b, d, b[i + 3], i, j);
}

// NONMATCHING: EXE keeps a second stack copy of each axis delta (inline parameter copy) before the fabs call; 3052 coalesces it
int FUN_4f6bd0(const float *s, const float *b)
{
    if (Low_m3gs(s, b, 0, 2))
        return 1;
    if (High_m3gs(s, b, 0, 2))
        return 1;
    if (Low_m3gs(s, b, 2, 0))
        return 1;
    if (High_m3gs(s, b, 2, 0))
        return 1;
    return 0;
}


struct Range_m3gs
{
    short lo;
    short hi;
};

struct Ranges_m3gs
{
    Range_m3gs r[16];
};

struct Crash_m3gs
{
    unsigned int on : 2;
    unsigned int kind : 5;
    unsigned int sub : 3;
    unsigned int rest : 22;
};

struct Car11_m3gs
{
    char pad0[4];
    unsigned char flags;
    char pad5[0x5c - 0x5];
    int f5c;
    char pad60[0x64 - 0x60];
    short w64;
    char pad66[0x68 - 0x66];
    int f68;
    char pad6c[0x1fe - 0x6c];
    short w1fe;
    char pad200[0x2c8 - 0x200];
    float f2c8;
    float f2cc;
    float f2d0;
    float f2d4;
    char pad2d8[0x2f0 - 0x2d8];
    Crash_m3gs crash;
    int f2f4;
    float f2f8;
    char pad2fc[0xd8c - 0x2fc];
    short wd8c;
};

extern Ranges_m3gs g_5c2570[];
extern char g_82e7f0[];
extern int g_80fb14;

int FUN_44dc50(int);
float FUN_4f6580(unsigned char);
void FUN_504900(Car11_m3gs *car, void *ctx, int n);
void FUN_46c780(Car11_m3gs *car, int kind, float scale);

// NONMATCHING: only the loop counter zeroing is scheduled one instruction later
void FUN_4a2270(Car11_m3gs *car, int kind, int sub, int flag, float power)
{
    if (kind == 1 && !car->f5c)
    {
        Range_m3gs *r = g_5c2570[FUN_44dc50(car->f68)].r;
        short p = car->w64;
        for (int i = 0; i < 16; i++, r++)
        {
            if (r->lo < 0)
                break;
            if (p >= r->lo && p <= r->hi)
            {
                kind = 5;
                break;
            }
        }
    }
    car->crash.sub = sub;
    car->crash.kind = kind;
    car->crash.on = 3;
    float t = FUN_4f6580(car->crash.kind);
    car->f2cc = t;
    car->f2c8 = t;
    car->wd8c = car->w1fe;
    car->f2d0 = 0.0f;
    car->f2d4 = power;
    car->f2f8 = 0.0f;
    car->f2f4 = 0;
    if (flag && (car->flags & 1))
        FUN_504900(car, g_82e7f0, (int)(t * 60.2f));
    if ((car->flags & 0x20) && g_80fb14)
    {
        switch (kind)
        {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            FUN_46c780(car, 0, 1.0f);
            break;
        case 12:
        case 13:
        case 17:
        case 18:
            FUN_46c780(car, 1, 1.0f);
            break;
        case 16:
            FUN_46c780(car, 2, 1.0f);
            break;
        }
    }
}

KEEP_FUNCTION(FUN_4a2270)
