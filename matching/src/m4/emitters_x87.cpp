// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Particle emitter set-up and render state restore.
#include "d3d9_min.h"

struct ItemHead_41de20
{
    int v[8];
};
extern ItemHead_41de20 g_95af54_h;

struct Item50_41de20
{
    ItemHead_41de20 head;
    char pad20[0x30];
};
extern Item50_41de20 g_8fa340[0x100];

struct Item5c_41ee40
{
    ItemHead_41de20 head;
    char pad20[0x3c];
};
extern Item5c_41ee40 g_913b10[0x40];

struct ResHead_41de20
{
    int pad0[2];
    unsigned int count;
};

struct ResInfo_41de20
{
    char pad0[0x54];
    int f54;
    char pad58[0xc];
    int f64;
};

struct Res_41de20
{
    ResHead_41de20 *head;
    char pad4[0x20];
    ResInfo_41de20 **info;
};
Res_41de20 *FUN_448810_r(int i);

extern unsigned int g_8a8d9c;
extern int g_8a8da0;
extern Item50_41de20 *g_8a8da4;
extern void *g_8a8da8;
extern int g_8a8dac;
extern float g_8a8de0;
extern float g_8a8de4;
extern int g_8a8de8;
extern int g_8a8dec;
extern int g_8a8df0;
extern int g_8a8df4;
extern int g_8a8dfc;
extern int g_8a8e00;
extern int g_8a8e04;
extern int g_8a8e0c;
extern int g_8a8e10;
void FUN_41e190();

struct Emitter_41de20
{
    unsigned int active : 1;
    unsigned int visible : 1;
    unsigned int sorted : 1;
    unsigned int pad3 : 28;
    unsigned int used : 1;
    int count;
    Item50_41de20 *items;
    void *update;
    int limit;
    char padb0[0x30];
    float scaleX;
    float scaleY;
    int last;
    int res;
    int f54;
    int f58;
    char pad5c[8];
    int f64;
    int f68;
    int stride;
    char pad70[4];
    int f74;
    int f78;
};
extern Emitter_41de20 g_8a8d9c_e;

// NONMATCHING: flags and item pointer registers swapped (EXE keeps the flags in edx)
void FUN_41de20()
{
    Emitter_41de20 *e = &g_8a8d9c_e;
    e->active = 0;
    e->sorted = 0;
    e->visible = 1;
    e->count = 0x100;
    e->items = g_8fa340;
    Item50_41de20 *p = g_8fa340;
    for (int n = 0x100; n; n--)
    {
        p->head = g_95af54_h;
        p++;
    }
    e->used = 1;
    g_8a8dfc = 0;
    g_8a8e00 = 0;
    g_8a8e04 = 0x50;
    g_8a8da8 = (void *)FUN_41e190;
    g_8a8de0 = 0.05f;
    g_8a8de4 = 0.05f;
    g_8a8dac = 0x7fff;
    g_8a8de8 = -1;
    g_8a8e0c = 5;
    g_8a8e10 = 6;
    Res_41de20 *r = FUN_448810_r(0x57);
    int v;
    if (r->head->count <= 0x15)
        v = 0;
    else
        v = (*r->info)->f54;
    g_8a8df0 = 0;
    g_8a8df4 = 0;
    g_8a8dec = v;
}
KEEP_FUNCTION(FUN_41de20)

extern unsigned int g_8a9030;
extern int g_8a9034;
extern Item5c_41ee40 *g_8a9038;
extern int g_8a9040;
extern int g_8a9080;
extern int g_8a9084;
extern int g_8a9088;
extern int g_8a9090;
extern int g_8a9094;
extern int g_8a9098;
extern int g_8a90a0;
extern int g_8a90a4;
extern int g_8a90a8;
extern int g_8a90ac;

// NONMATCHING: same register swap as FUN_41de20
void FUN_41ee40()
{
    unsigned int flags = g_8a9030;
    g_8a9034 = 0x40;
    g_8a9038 = g_913b10;
    flags = (flags & ~4) | 3;
    Item5c_41ee40 *p = g_913b10;
    for (int n = 0x40; n; n--)
    {
        p->head = g_95af54_h;
        p++;
    }
    flags |= 0x80000000;
    g_8a9090 = 0;
    g_8a9094 = 0;
    g_8a9098 = 0x5c;
    g_8a9040 = 0x7fff;
    g_8a9030 = flags;
    Res_41de20 *r = FUN_448810_r(0x57);
    int v;
    if (r->head->count <= 0x19)
        v = 0;
    else
        v = (*r->info)->f64;
    g_8a9084 = 0;
    g_8a9088 = 0;
    g_8a90ac = 0;
    g_8a9080 = v;
    g_8a90a0 = 5;
    g_8a90a4 = 6;
    g_8a90a8 = 1;
}
KEEP_FUNCTION(FUN_41ee40)

extern IDirect3DDevice9 *g_89bd60_d;
extern DWORD g_89f670;
extern DWORD g_89f674;
extern DWORD g_89f678;
extern DWORD g_89f67c;

static inline void SetRenderStateIfChanged_4115c0(DWORD state, DWORD value)
{
    DWORD cur;
    g_89bd60_d->GetRenderState(state, &cur);
    if (value != cur)
        g_89bd60_d->SetRenderState(state, value);
}

void FUN_4115c0()
{
    SetRenderStateIfChanged_4115c0(7, g_89f670);
    SetRenderStateIfChanged_4115c0(0xe, g_89f674);
    SetRenderStateIfChanged_4115c0(0xf, g_89f678);
    SetRenderStateIfChanged_4115c0(0xa8, g_89f67c);
}
KEEP_FUNCTION(FUN_4115c0)
