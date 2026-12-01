// Game functions of the m3 share (hundred-and-twenty-seventh batch).
#include "matching.h"

struct Buffer_m3dw
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_m3dw(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }
};

struct Writer_m3dw : Buffer_m3dw
{
    virtual void write(const void *p, int size);

    char storage[0x100];

    Writer_m3dw() : Buffer_m3dw(storage, 0x100)
    {
    }
};

inline void put8(Writer_m3dw *s, unsigned char v)
{
    s->write(&v, 1);
}

inline void put32(Writer_m3dw *s, int v)
{
    s->write(&v, 4);
}

inline void putf(Writer_m3dw *s, float v)
{
    s->write(&v, 4);
}

struct Reader_m3dw
{
    char *buffer;
    int f4;
    int f8;
    int pos;

    void FUN_491860(void *dst, int size);
};

struct Peer_m3dw
{
    unsigned short id;
    char pad2[6];
    int state;
    char padc[0x85c - 0xc];
    char known;
    char pad85d[3];
    float lag;
    char high;
    char pad865[3];
    int mode;

    void FUN_4f4ed0(Writer_m3dw *w);
};

struct Net_m3dw
{
    char pad0[0x14];
    int count;
    Peer_m3dw *peers[16];
    Peer_m3dw *self;
};

extern Net_m3dw *g_7d68ac;
Net_m3dw **g_7d68ac_addr_dw = &g_7d68ac;
void FUN_457410(char *, int);
void FUN_4f53d0(unsigned char *p, Peer_m3dw *from);

// NONMATCHING: EXE keeps the flag byte in bl for the later reply and the peer index in memory; ours reloads the byte and keeps id in a register
void FUN_4f6020(Reader_m3dw *r, Peer_m3dw *from)
{
    unsigned char type;
    if (!g_7d68ac)
        return;
    r->FUN_491860(&type, 1);
    switch (type)
    {
    case 0:
        FUN_457410(r->buffer + r->pos, from->id);
        return;
    case 1:
    {
        int id;
        int i;
        Peer_m3dw *p;
        r->FUN_491860(&id, 4);
        Net_m3dw *n = g_7d68ac;
        for (i = 0; i < n->count; i++)
        {
            if (id == n->peers[i]->id)
                goto found;
        }
        return;
    found:
        p = n->peers[i];
        if (!p)
            return;
        float lag;
        unsigned char b;
        r->FUN_491860(&lag, 4);
        r->FUN_491860(&b, 1);
        p->high = b >> 7;
        p->known = 1;
        p->lag = lag;
        p->mode = b & 3;
        if (p != from)
            return;
        for (int j = 0; j < g_7d68ac->count; j++)
        {
            Peer_m3dw *q = g_7d68ac->peers[j];
            if (q == g_7d68ac->self)
                continue;
            if (q->state == 1 || q->state == 2)
            {
                Writer_m3dw w;
                put8(&w, 0x18);
                put8(&w, 1);
                put32(&w, id);
                putf(&w, lag);
                put8(&w, b);
                q->FUN_4f4ed0(&w);
            }
        }
        return;
    }
    case 2:
        FUN_4f53d0((unsigned char *)(r->buffer + r->pos), from);
        return;
    }
}
KEEP_FUNCTION(FUN_4f6020)
