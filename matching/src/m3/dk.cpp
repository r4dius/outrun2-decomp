// Game functions of the m3 share (hundred-and-fifteenth batch).
#include "matching.h"

struct Buffer_m3dk
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_m3dk(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }
};

struct Writer_m3dk : Buffer_m3dk
{
    virtual void write(const void *p, int size);

    char storage[0x100];

    Writer_m3dk() : Buffer_m3dk(storage, 0x100)
    {
    }
};

inline void put8(Writer_m3dk *s, unsigned char v)
{
    s->write(&v, 1);
}

inline void put32(Writer_m3dk *s, int v)
{
    s->write(&v, 4);
}

inline void put16(Writer_m3dk *s, int v)
{
    s->write(&v, 2);
}

struct Net_m3dk
{
    char pad0[7];
    char host;
    char pad8[0x54];
    int peer;
};

struct Peer_m3dk
{
    void FUN_4f4ed0(Writer_m3dk *w);
};

extern Net_m3dk *g_7d68ac;
Net_m3dk **g_7d68ac_addr_dk = &g_7d68ac;
extern int g_7d68a4;
extern int g_850b10;
extern int g_850b14;
extern int g_850b18;
extern int g_850b20;
extern unsigned int g_850b28;

void FUN_4f53d0(unsigned char *p, Peer_m3dk *from)
{
    if (g_7d68ac->host)
    {
        if (g_850b10 != 7)
            return;
        int id = (((p[3] << 8 | p[2]) << 8 | p[1]) << 8) | p[0];
        if (id != g_7d68a4)
            return;
        int t = (((p[7] << 8 | p[6]) << 8 | p[5]) << 8) | p[4];
        Writer_m3dk w;
        put8(&w, 0x18);
        put8(&w, 2);
        put32(&w, id);
        put32(&w, t);
        put16(&w, g_850b14);
        from->FUN_4f4ed0(&w);
        return;
    }
    if ((int)from != g_7d68ac->peer)
        return;
    if (g_850b10 != 9)
        return;
    int id = (((p[3] << 8 | p[2]) << 8 | p[1]) << 8) | p[0];
    if (id != g_7d68a4)
        return;
    unsigned int t = (((p[7] << 8 | p[6]) << 8 | p[5]) << 8) | p[4];
    if (t <= g_850b28)
        return;
    int d = (g_850b18 - t) << 10;
    g_850b28 = t;
    int s = p[9] << 8 | p[8];
    if (g_850b20 != -1)
    {
        g_850b20 = (d + g_850b20) / 2;
        g_850b14 = ((s << 11) - g_850b20 + g_850b14) / 2;
    }
    else
    {
        g_850b20 = d;
        g_850b14 = (s << 11) - d;
    }
}
KEEP_FUNCTION(FUN_4f53d0)
