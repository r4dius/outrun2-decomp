// Network lobby packets of the m3 share (register-convention cluster 5162b0).
#include "matching.h"

struct Packet_m3ga
{
    virtual void write(const void *p, int size);
};

struct Name_m3ga
{
    char text[16];
};

struct Unit_m3ga
{
    unsigned short id;
    char pad2[0x1e];
    Name_m3ga name;
    char pad30[0x50];
    int car;
    char pad84[0x10];
    unsigned char b94;
    char pad95[3];
    unsigned char b98;
};

struct Entry_m3ga
{
    int id;
    int match;
    Name_m3ga name;
    unsigned char b18;
    unsigned char b19;
    char pad1a[2];
    float car;
};

struct Net_m3ga
{
    char pad0[0x14];
    int count;
    Unit_m3ga *units[18];
    int ids;
};

struct Slot_m3ga
{
    unsigned short id;
    char pad2[0x12];
};

extern Net_m3ga *g_7d68ac;
Net_m3ga **g_7d68ac_addr_ga = &g_7d68ac;
extern int g_7d68a4;
extern int g_7d688c;
extern int g_850b30;
extern int g_850b34;
extern Entry_m3ga *g_850b1c_m3ga;
extern char g_65a7a4[];
extern char g_5e6b60[];
extern Slot_m3ga g_7d68e0[];

void *keep_m3_g_850b1c_ga = &g_850b1c_m3ga;

char *FUN_580f92(char *, const char *);

static inline void put8(Packet_m3ga *w, unsigned char v)
{
    w->write(&v, 1);
}

static inline void put16(Packet_m3ga *w, int v)
{
    w->write(&v, 2);
}

static inline void put32(Packet_m3ga *w, int v)
{
    w->write(&v, 4);
}

static inline void putf(Packet_m3ga *w, float v)
{
    w->write(&v, 4);
}

// NONMATCHING: id list loop: the EXE builds the 16-bit id with xor/mov into the dead page argument slot and keeps j in edi; ours movzx into a local, j in ebx
void FUN_516040(Packet_m3ga *w, int page)
{
    put32(w, g_7d68a4);
    put32(w, g_7d688c);
    w->write(g_65a7a4, 0x28);
    if (g_7d68a4 != g_850b30)
    {
        g_850b30 = g_7d68a4;
        g_850b34 = g_7d68ac->count;
        int i;
        for (i = 0; i < g_7d68ac->count; i++)
        {
            Unit_m3ga *u = g_7d68ac->units[i];
            FUN_580f92(g_5e6b60, u->name.text);
            g_850b1c_m3ga[i].match = i;
            g_850b1c_m3ga[i].id = u->id;
            g_850b1c_m3ga[i].b18 = u->b94;
            g_850b1c_m3ga[i].b19 = u->b98;
            *(int *)&g_850b1c_m3ga[i].car = u->car;
            g_850b1c_m3ga[i].name = u->name;
        }
    }
    int lo = page * 6;
    int hi = lo + 6;
    int n = g_7d68ac->ids;
    if (n >= hi)
        n = hi;
    put8(w, n - page * 6);
    int j;
    for (j = lo; j < (g_7d68ac->ids >= hi ? hi : g_7d68ac->ids); j++)
        put16(w, g_7d68e0[j].id);
    put8(w, g_850b34);
    int i;
    for (i = 0; i < g_850b34; i++)
    {
        put8(w, g_850b1c_m3ga[i].match);
        put32(w, g_850b1c_m3ga[i].id);
        put8(w, g_850b1c_m3ga[i].b18);
        put8(w, g_850b1c_m3ga[i].b19);
        putf(w, g_850b1c_m3ga[i].car);
        w->write(&g_850b1c_m3ga[i].name, 0x10);
    }
}

void FUN_5162b0(Packet_m3ga *w)
{
    FUN_516040(w, 0);
}
KEEP_FUNCTION(FUN_5162b0)
