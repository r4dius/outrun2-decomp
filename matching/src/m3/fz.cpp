// Network packet builders of the m3 share (register-convention cluster 516440).
#include "matching.h"

struct Packet_m3fz
{
    virtual void write(const void *p, int size);

    char *buffer;
    int pos;
    int capacity;
    int dirty;
    short mark;
    char changed;
    char storage[0x530 - 0x17];

    void FUN_491890();
};

struct Unit_m3fz
{
    char pad0[0x258];
    char stale[8];
};

struct Net_m3fz
{
    char pad0[0x14];
    int count;
    Unit_m3fz *units[16];
    Unit_m3fz *self;
    char pad5c[0xc];
    int serial[8];
    char pad88[0x1c];
    int fa4;
};

struct List_m3fz
{
    int FUN_56ee70();
};

extern Packet_m3fz g_63afb0[];
extern Net_m3fz *g_7d68ac;
Net_m3fz **g_7d68ac_addr_fz = &g_7d68ac;
extern int g_7d68a4;
extern List_m3fz g_659930;

void *keep_m3_g_7d68ac_fz = &g_7d68ac;

typedef void (*Fill_m3fz)(Packet_m3fz *);

static inline void put8(Packet_m3fz *w, unsigned char v)
{
    w->write(&v, 1);
}

static inline void put32(Packet_m3fz *w, int v)
{
    w->write(&v, 4);
}

void FUN_515ec0(Packet_m3fz *);
void FUN_515ee0(Packet_m3fz *);
void FUN_515ef0(Packet_m3fz *);
void FUN_515f70(Packet_m3fz *);
void FUN_5162b0(Packet_m3fz *);
void FUN_5162d0(Packet_m3fz *);

void FUN_5162f0(int idx, Fill_m3fz fill)
{
    Packet_m3fz *w = &g_63afb0[idx];
    int *serial = &g_7d68ac->serial[idx];
    w->mark = (short)w->pos;
    w->changed = 0;
    w->FUN_491890();
    put8(w, idx);
    put32(w, *serial);
    fill(w);
    if (w->changed || w->pos != w->mark)
    {
        ++*serial;
        w->dirty = 1;
        put32(w, *serial);
        int i;
        for (i = 0; i < g_7d68ac->count; i++)
        {
            if (g_7d68ac->units[i] != g_7d68ac->self)
                g_7d68ac->units[i]->stale[idx] = 1;
        }
    }
}

void FUN_5163c0()
{
    FUN_5162f0(0, FUN_515ec0);
    FUN_5162f0(1, FUN_515ee0);
    FUN_5162f0(2, FUN_515ef0);
    FUN_5162f0(3, FUN_515f70);
    if (g_7d68a4)
        FUN_5162f0(4, FUN_5162b0);
    g_7d68ac->fa4 = (g_659930.FUN_56ee70() & 1) ? 0x64 : -1;
}
KEEP_FUNCTION(FUN_5163c0)

void FUN_516440()
{
    FUN_5162f0(6, FUN_5162d0);
}
KEEP_FUNCTION(FUN_516440)
