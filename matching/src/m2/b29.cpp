#include "matching.h"
#include <stdlib.h>
#include <string.h>

extern char g_842884;
extern int g_84284c;
extern int g_842860;
extern int g_842820;
extern char g_842850;
extern char g_842874;
extern char g_84286c;
extern char g_842851;
extern char g_842828;
extern int g_84283c;
extern int g_842858;
extern float g_842838;
extern float g_842848;
extern int g_687774;
extern int g_687778;
extern int g_842888;
void FUN_455940(int);
int FUN_49eed0();
void FUN_428600();
void FUN_401030(int);
void FUN_45af40();
void FUN_487240();
void FUN_4285a0(int);
int FUN_428320(int, int, int);

static __forceinline void Start_4b86b0(int mode)
{
    if (g_687774 < 0)
    {
        g_687774 = FUN_428320(0x330001, 1, 0);
        if (g_687778 >= 0)
        {
            if (g_842888 == mode)
                return;
            FUN_4285a0(g_687778);
            g_687778 = -1;
        }
    }
    g_687778 = FUN_428320(0x330000, 1, 0);
    g_842888 = mode;
}

void FUN_4b86b0()
{
    FUN_455940(1);
    int m = FUN_49eed0();
    if (m == 4)
    {
        char c = ++g_842884;
        if (c >= g_84284c || c < 0)
            g_842884 = 0;
    }
    FUN_428600();
    FUN_401030(0);
    FUN_45af40();
    FUN_487240();
    g_842860 = 0;
    g_842820 = 0;
    g_842850 = 0;
    g_842874 = 0;
    g_84286c = 0;
    g_842851 = 3;
    g_842828 = 0;
    g_84283c = -1;
    g_842858 = 0;
    g_842838 = 0.0f;
    g_842848 = 0.0f;
    FUN_4285a0(g_687774);
    g_687774 = -1;
    FUN_4285a0(g_687778);
    g_687778 = -1;
    if (m == 4)
        Start_4b86b0(2);
    else
        Start_4b86b0(1);
}

KEEP_FUNCTION(FUN_4b86b0)

struct Rect_491e70
{
    int x0, y0, x1, y1;
};

struct Source_491e70
{
    int count;
    char pad4[0x20 - 4];
    char name[1];
};

struct Item_491e70
{
    Source_491e70 *source;
    void *owner;
    Item_491e70 *parent;
    const char *name;
    Rect_491e70 rect;
    int pad20[2];
    bool has_source;
    char visible;
    bool has_owner;
    bool orphan;
    bool filled;
    char b2d;
    char b2e;
    char b2f;
    char b30;
    char b31;
    char b32;
    char b33;
    char b34;
    char b35;
    char b36;
    char b37;

    void FUN_491e70(Source_491e70 *source, void *owner, Item_491e70 *parent, Rect_491e70 rect);
};

struct Block_4920e0
{
    Item_491e70 item;
    char pad38[0xb8 - 0x38];
};

struct Elem_4920e0
{
    char pad[0x18];
    Rect_491e70 rect;
};

extern char g_6255d5[];
extern int g_98a5f0;
extern void *g_7d68ac_v4920e0;
int FUN_454800(void *, void *, int, int);

struct Panel_4920e0
{
    char pad0[0xb8];
    Block_4920e0 blocks[100];
    Source_491e70 *sources[100];
    void *owners[100];
    Item_491e70 *parents[100];
    Rect_491e70 rects[100];

    void FUN_491f80(Rect_491e70, Source_491e70 **);
    void FUN_4920e0(int mode);
};

// NONMATCHING: EXE cross-jumps the two FUN_454800 calls and keeps this in esi; 3052 keeps two calls and this in ecx/stack
void Panel_4920e0::FUN_4920e0(int mode)
{
    Source_491e70 *found;
    Elem_4920e0 *elems[16];
    void *groups[16];
    int n;
    if (g_7d68ac_v4920e0)
    {
        switch (mode)
        {
        case 0:
            n = FUN_454800(elems, groups, 3, 0);
            break;
        case 1:
            n = FUN_454800(elems, groups, 4, 0);
            break;
        }
    }
    else
        n = 0;
    for (int i = 0; i < 100; i++)
    {
        Item_491e70 *it = &blocks[i].item;
        it->name = g_6255d5;
        it->visible = 0;
        it->has_owner = 0;
        it->orphan = 0;
        it->filled = 0;
        it->b2d = 0;
        it->b2e = 0;
        it->b30 = 0;
        it->b31 = 0;
        it->b32 = 0;
        it->b33 = 0;
        it->b34 = 0;
        it->b35 = 0;
        it->b36 = 0;
        it->b2f = 0;
        it->b37 = 0;
        if (!(mode == 2))
        {
            if (i >= n)
                return;
            FUN_491f80(elems[i]->rect, &found);
            it->FUN_491e70(found, groups[i], (Item_491e70 *)elems[i], elems[i]->rect);
        }
        else
        {
            if (i >= g_98a5f0)
                return;
            it->FUN_491e70(sources[i], owners[i], parents[i], rects[i]);
        }
    }
}

KEEP_METHOD(void, Panel_4920e0, FUN_4920e0, (int))

struct Fx_4f6250
{
    char data[0x28];
};

extern char *g_7f9228;
extern char *g_7f9224;
extern int g_7f91e4[2];
extern int g_7f8f00[0xb4];
extern int g_7f91ec;
extern int g_7f91f4;
extern int g_7f8ef8;
extern char g_7f922c;
extern int g_7f91d4;
extern int g_7f91d8;
extern int g_7f91dc;
extern int g_7f91e0;
extern char g_7f91d0;
extern char g_7f9204;
extern char g_7f9208;
extern char g_7f8ef0;
extern int g_7f8ef4;
extern char *g_7f91f0;
extern char *g_7f8d84;
extern int g_7f9220;
extern int g_7f91f8[3];
extern Fx_4f6250 g_7f8d88[9];
extern int g_7f92b8;
extern int g_7f92bc;
extern int g_7f92c0;
extern int g_7f92c4;
extern int g_780258;
extern int g_672df0;
extern int g_7f8d80;
void FUN_4f6250(Fx_4f6250 *);
char FUN_48b320();
void FUN_466340(int, int);
struct Course_416700
{
    char id;
};

int FUN_416700(int, int, int, int, int, int, Course_416700);

// NONMATCHING: EXE stores g_7f91e8 and the two final 1s from eax/immediates; 3052 uses ebx and caches 1 in eax
void FUN_467ac0()
{
    char *a = g_7f9228;
    if (!a)
    {
        a = (char *)malloc(0x9cac);
        g_7f9228 = a;
    }
    char *b = g_7f9224;
    if (!b)
    {
        b = (char *)malloc(0x1d604);
        a = g_7f9228;
        g_7f9224 = b;
    }
    memset(a, 0, 0x9cac);
    memset(b, 0, 0x1d604);
    memset(g_7f91e4, 0, sizeof(g_7f91e4));
    memset(g_7f8f00, 0, sizeof(g_7f8f00));
    memset(&g_7f91ec, 0, sizeof(g_7f91ec));
    g_7f91f4 = 0;
    g_7f8ef8 = 0;
    g_7f922c = 0;
    g_7f91d4 = 0;
    g_7f91d8 = 0;
    g_7f91dc = 0;
    g_7f91e0 = 0;
    g_7f91d0 = 0;
    g_7f9204 = 1;
    g_7f9208 = 0;
    g_7f8ef0 = 0;
    g_7f8ef4 = 0;
    g_7f91f0 = a + 0x120;
    g_7f8d84 = a + 0x120;
    g_7f9220 = 0;
    for (int i = 0; i < 3; i++)
    {
        g_7f91f8[i] = 0;
        FUN_4f6250(&g_7f8d88[i * 3]);
        FUN_4f6250(&g_7f8d88[i * 3 + 1]);
        FUN_4f6250(&g_7f8d88[i * 3 + 2]);
    }
    g_7f92b8 = 0;
    g_7f92bc = 0;
    g_7f92c0 = 0;
    if (g_780258 == 7)
    {
        if (g_672df0 == FUN_48b320())
        {
            FUN_466340(1, 0);
            g_7f92c4 = 1;
            return;
        }
        Course_416700 c;
        c.id = FUN_48b320();
        g_7f8d80 = FUN_416700(0, 0, 0, 0, 0, 0, c);
        g_7f92c0 = 1;
        g_7f92c4 = 1;
        return;
    }
    g_7f92c4 = 0;
}

KEEP_FUNCTION(FUN_467ac0)
