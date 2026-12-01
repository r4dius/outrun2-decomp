// Network track handlers of the m3 share (register-convention cluster 516c10).
#include "matching.h"
#include <string.h>

struct Reader_m3eh
{
    char *buffer;
    int size;
    int f8;
    int pos;

    void FUN_491860(void *dst, int size);
    int FUN_48ffd0();
    char FUN_430780();
    void FUN_491c50(int *type, unsigned char *out);
};

struct Buffer_m3eh
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_m3eh(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }
};

struct Writer_m3eh : Buffer_m3eh
{
    virtual void write(const void *p, int size);

    char storage[0x518];

    Writer_m3eh() : Buffer_m3eh(storage, 0x518)
    {
    }
};

inline void put8(Writer_m3eh *s, unsigned char v)
{
    s->write(&v, 1);
}

inline void put32(Writer_m3eh *s, int v)
{
    s->write(&v, 4);
}

inline void put16(Writer_m3eh *s, int v)
{
    s->write(&v, 2);
}

struct Tag_m3eh
{
    char pad0[4];
    short id;
};

struct Sub_m3eh
{
    void FUN_491800(Reader_m3eh *s);
    void FUN_4917d0(Writer_m3eh *w);
    void FUN_4917a0(Sub_m3eh *src, int code, int a, int b);
    char pad0[4];
    short id;
};

struct Track_m3eh
{
    unsigned short code;
    char pad2[2];
    int key;
    int state;
    char padc[8];
    int reserved;
    int need;
    char pad1c[0x244 - 0x1c];
    Sub_m3eh sub;
    char pad24a[0x258 - 0x24a];
    char beaten[7];
    char pad25f[5];
    short ids[4];
    char pad26c[0x870 - 0x26c];

    Track_m3eh();
    void FUN_4f4740(int);
    void FUN_4f46a0(int);
    void FUN_4f4790(Writer_m3eh *w);
    void FUN_4f4950(Reader_m3eh *s);
    void FUN_4f4cd0(int);
    void FUN_4f4ed0(Writer_m3eh *w);
};

struct Net_m3eh
{
    char pad0[0x5c];
    Track_m3eh *peer;
    char pad60[8];
    int best[7];

    Track_m3eh *FUN_453df0();
};

struct Pool_m3eh
{
    int total;
    int f4;
    int used;
    int fc;
};

struct List_m3eh
{
    int FUN_56ee70();
};

extern Net_m3eh *g_7d68ac;
Net_m3eh **g_7d68ac_addr_eh20 = &g_7d68ac;
extern int g_7d68a4;
extern char g_98a650[];
extern Pool_m3eh g_77ff90;
extern List_m3eh g_659930;
void FUN_453f80(int *, int *);
unsigned short *FUN_453fe0(int *);
void FUN_516b10(Reader_m3eh *s, Tag_m3eh *p);

void FUN_516460(Reader_m3eh *s, Track_m3eh *t)
{
    int i;
    for (i = 0; i < 7; i++)
    {
        int v;
        s->FUN_491860(&v, 4);
        if (v < g_7d68ac->best[i])
            t->beaten[i] = 1;
    }
    for (i = 0; s->pos < s->size; i++)
    {
        short w;
        s->FUN_491860(&w, 2);
        t->ids[i] = w;
    }
    for (; i < 4; i++)
        t->ids[i] = 0;
}

void FUN_516500(Reader_m3eh *s, Track_m3eh *t)
{
    unsigned char k;
    s->FUN_491860(&k, 1);
    t->FUN_4f4740(k);
    while (s->pos < s->size)
    {
        unsigned char out[4];
        int type;
        s->FUN_491c50(&type, out);
    }
}

// NONMATCHING: register-convention cluster 516c10: conventions reproduce; remaining register/scheduling differences
void FUN_516a10(Reader_m3eh *s, Track_m3eh *t)
{
    t->FUN_4f4950(s);
    if (!t->state)
        t->state = 2;
    Writer_m3eh w;
    put8(&w, 0xd);
    int r = g_659930.FUN_56ee70();
    int v = g_7d68a4;
    if (r & 5)
        v--;
    put32(&w, v);
    g_7d68ac->peer->FUN_4f4790(&w);
    t->FUN_4f4ed0(&w);
}

// NONMATCHING: register-convention cluster 516c10: conventions reproduce; remaining register/scheduling differences
void FUN_516850(Reader_m3eh *s, Track_m3eh *t, int key, Tag_m3eh *tag)
{
    if (key != t->key)
    {
        t->FUN_4f4cd0(5);
        return;
    }
    unsigned char c;
    s->FUN_491860(&c, 1);
    int need = c;
    s->FUN_491860(&c, 1);
    t->sub.FUN_491800(s);
    if (tag && t->sub.id != tag->id)
        t->sub.id = tag->id;
    if (!t->need)
    {
        if ((char *)g_7d68ac == g_98a650)
        {
            int flag = c;
            int avail;
            if (!(flag))
                avail = g_77ff90.total - g_77ff90.used - g_77ff90.f4;
            else
                avail = g_77ff90.total - g_77ff90.fc - g_77ff90.used;
            if (need > avail)
            {
                t->FUN_4f4cd0(1);
                return;
            }
            int take;
            if (flag)
            {
                take = g_77ff90.f4 - g_77ff90.fc;
                if (need < take)
                    take = need;
            }
            else
                take = 0;
            g_77ff90.used += need - take;
            g_77ff90.fc += take;
            t->reserved = take;
        }
        else
        {
            int x;
            FUN_453f80((int *)&x, (int *)&c);
            if (need > *(int *)&c)
            {
                t->FUN_4f4cd0(1);
                return;
            }
            t->reserved = 0;
        }
        t->need = need;
        t->FUN_4f46a0(*FUN_453fe0((int *)&c));
    }
    else if (t->need != need)
    {
        t->FUN_4f4cd0(5);
        return;
    }
    Writer_m3eh w;
    put8(&w, 0xb);
    put16(&w, t->code);
    t->sub.FUN_4917d0(&w);
    t->FUN_4f4ed0(&w);
}

// NONMATCHING: register-convention cluster 516c10: conventions reproduce; remaining register/scheduling differences
char FUN_516ac0(int msg, Reader_m3eh *s, Tag_m3eh *tag)
{
    if (msg != 10)
        return 0;
    Track_m3eh *t = g_7d68ac->FUN_453df0();
    if (!t)
        return 0;
    int key;
    s->FUN_491860(&key, 4);
    t->key = key;
    FUN_516850(s, t, key, tag);
    return 1;
}
KEEP_FUNCTION(FUN_516ac0)

struct Packet_m3eh : Buffer_m3eh
{
    virtual void write(const void *p, int size);
    void FUN_491b60(Sub_m3eh *sub, int a, int b);

    char storage[0x14];

    Packet_m3eh() : Buffer_m3eh(storage, 0x14)
    {
    }
};

inline void pput8(Packet_m3eh *s, unsigned char v)
{
    s->write(&v, 1);
}

inline void pput16(Packet_m3eh *s, int v)
{
    s->write(&v, 2);
}

void FUN_516b10(Reader_m3eh *s, Tag_m3eh *p)
{
    Track_m3eh a;
    a.sub.FUN_491800(s);
    if (p && a.sub.id != p->id)
        a.sub.id = p->id;
    Packet_m3eh w;
    Track_m3eh b;
    b.sub.FUN_4917a0(&g_7d68ac->peer->sub, 0xa1ef, 0, 0);
    pput16(&w, 0xb);
    pput8(&w, 0x12);
    b.sub.FUN_4917d0((Writer_m3eh *)&w);
    w.FUN_491b60(&a.sub, 0, 0);
}

// NONMATCHING: register-convention cluster 516c10: conventions reproduce; remaining register/scheduling differences
char FUN_516c10(int msg, Reader_m3eh *s, Track_m3eh *t, int p)
{
    if (t->state == 7)
        return 0;
    switch (msg)
    {
    case 18:
        FUN_516b10(s, (Tag_m3eh *)p);
        return 1;
    case 10:
        FUN_516850(s, t, s->FUN_48ffd0(), (Tag_m3eh *)p);
        return 1;
    case 12:
        FUN_516a10(s, t);
        return 1;
    case 8:
        if (!t->state)
            return 0;
        FUN_516460(s, t);
        return 1;
    case 9:
        if (!t->state)
            return 0;
        return 1;
    case 16:
        if (!t->state)
            return 0;
        FUN_516500(s, t);
        return 1;
    case 17:
        if (!s->FUN_430780())
            t->FUN_4f4cd0(5);
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_516c10)
