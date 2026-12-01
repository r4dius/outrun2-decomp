// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// 2D draw command lists by layer (x87 code).
#include <string.h>

struct Info_42c2f0
{
    int id;
    int w14;
    int w16;
    int w18;
    int w1a;
};

struct Draw_42d280
{
    Info_42c2f0 info;
    float sx;
    float sy;
    int pad1c[2];
    float x;
    float y;
    int extra;
    int pad30;
    int flags;
    int pad38[4];
};

struct Node_42dd50
{
    Node_42dd50 *next;
    Node_42dd50 *last;
    Node_42dd50 *list;
    int fc;
    Draw_42d280 draw;
    int extra[0x2e];
};

extern char **g_956bec;
extern unsigned int g_956bf4;
extern int g_95b220;
extern int g_8a8cdc;
extern Node_42dd50 *g_956c00[];

Node_42dd50 *FUN_42dd50(Node_42dd50 *list)
{
    if (g_8a8cdc)
        return 0;
    if (g_95b220 >= 0x230)
        return 0;
    Node_42dd50 *n = (Node_42dd50 *)(*g_956bec + g_956bf4 * sizeof(Node_42dd50));
    g_956bf4++;
    g_95b220++;
    if (g_956bf4 >= 0x230)
        g_956bf4 = 0;
    memset(n, 0, 12);
    if (list)
    {
        if (!list->next)
            list->next = n;
        n->last = list->last;
        n->next = 0;
        n->list = list;
        if (list->last)
            list->last->next = n;
        list->last = n;
        return n;
    }
    n->last = 0;
    n->next = 0;
    n->list = n;
    return n;
}

__forceinline Node_42dd50 *NewList_42cfe0()
{
    if (g_8a8cdc || g_95b220 >= 0x230)
        return 0;
    Node_42dd50 *n = (Node_42dd50 *)(*g_956bec + g_956bf4 * sizeof(Node_42dd50));
    g_956bf4++;
    g_95b220++;
    if (g_956bf4 >= 0x230)
        g_956bf4 = 0;
    memset(n, 0, 12);
    n->last = 0;
    n->next = 0;
    n->list = n;
    return n;
}

// NONMATCHING: layer clamp blocks laid out differently (EXE puts the 0x14 case last)
void FUN_42cfe0(Draw_42d280 *d, float layer)
{
    int l = (int)layer;
    int idx = (l < 0 || l < 0x14) ? (l < 0 ? 0 : l) : 0x14;
    Node_42dd50 *list = g_956c00[idx];
    if (!list)
    {
        list = NewList_42cfe0();
        if (!list)
            return;
        g_956c00[idx] = list;
    }
    Node_42dd50 *n = FUN_42dd50(list);
    if (n)
    {
        n->fc = 0;
        n->draw = *d;
        memset(n->extra, 0, sizeof(n->extra));
    }
}
KEEP_FUNCTION(FUN_42cfe0)

void FUN_42d1a0(int id, int x, int y, float layer)
{
    Draw_42d280 d;
    memset(&d, 0, sizeof(d));
    d.x = (float)x;
    d.y = (float)y;
    d.sx = 1.0f;
    d.sy = 1.0f;
    d.extra = -1;
    d.info.id = id;
    FUN_42cfe0(&d, layer);
}

// NONMATCHING: same layer clamp layout as FUN_42cfe0
void FUN_42d0c0(const int *extra, float layer)
{
    int l = (int)layer;
    int idx = (l < 0 || l < 0x14) ? (l < 0 ? 0 : l) : 0x14;
    Node_42dd50 *list = g_956c00[idx];
    if (!list)
    {
        list = NewList_42cfe0();
        if (!list)
            return;
        g_956c00[idx] = list;
    }
    Node_42dd50 *n = FUN_42dd50(list);
    if (n)
    {
        n->fc = 1;
        memcpy(n->extra, extra, sizeof(n->extra));
        memset(&n->draw, 0, sizeof(n->draw));
    }
}
KEEP_FUNCTION(FUN_42d0c0)
