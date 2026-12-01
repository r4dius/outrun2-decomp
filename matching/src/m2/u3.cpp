#include "matching.h"

struct Patch_5c4ea0
{
    int key;
    int *target;
    int value;
    int pad;
};

struct Camera_4af5b0
{
    char view[0x40];
    char proj[0x40];
    int mode;
};

extern Patch_5c4ea0 g_5c4ea0[];
extern int g_842190;
void FUN_409ef0();
void FUN_40a950(float, float, float, float);
void FUN_40a0d0(void *);
void FUN_40a020();
void FUN_40a010();
void FUN_409f30();

void FUN_4af5b0(Camera_4af5b0 *c)
{
    c->mode = 0x30009;
    if (g_5c4ea0[0].key)
    {
        for (Patch_5c4ea0 *p = g_5c4ea0; p->key; p++)
            *p->target = p->value;
    }
    g_842190 = 999;
    FUN_409ef0();
    FUN_40a950(0.52359879f, 2.0f, 0.1f, 5000.0f);
    FUN_40a0d0(c->view);
    FUN_40a020();
    FUN_40a0d0(c->proj);
    FUN_40a010();
}

struct Scene_4afbb0
{
    char pad[0x10];
    float f10;
    float f14;
    float f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    float f2c;
    float f30;
    char pad34[0x40 - 0x34];
    char m40[0x50];
    int f90;
    int f94;
    int f98;
    float f9c;
    short wa0;
    short pada2;
    short wa4;
    char pada6[0xb0 - 0xa6];
    char mb0[0x80];
    Camera_4af5b0 camera;
};

void FUN_4afbb0(Scene_4afbb0 *s)
{
    s->f10 = 500.0f;
    s->f14 = 500.0f;
    s->f18 = 500.0f;
    s->f1c = 0.0f;
    s->f20 = 0.0f;
    s->f24 = 0.0f;
    s->f28 = 0.1f;
    s->f2c = -0.1f;
    s->f30 = 0.0f;
    FUN_409f30();
    FUN_40a0d0(s->m40);
    FUN_40a010();
    s->wa0 = 0;
    s->f90 = 1;
    s->f94 = 1;
    s->f98 = 1;
    s->f9c = 1.0f;
    s->wa4 = -1;
    FUN_409f30();
    FUN_40a0d0(s->mb0);
    FUN_40a010();
    FUN_4af5b0(&s->camera);
}

KEEP_FUNCTION(FUN_4afbb0)

struct Item_48bd40
{
    char pad[8];
    int f8;
    int fc;
    char pad10[0x30 - 0x10];
    int curves[6];
    char pad48;
    unsigned char mask;
    char pad4a[0x4c - 0x4a];
};

void FUN_48bd40(Item_48bd40 *it, int base)
{
    if (it->f8)
        it->f8 += base;
    if (it->fc)
        it->fc += base;
    unsigned char m = it->mask;
    if ((m & 1) && it->curves[0])
        it->curves[0] += base;
    if ((m & 2) && it->curves[1])
        it->curves[1] += base;
    if ((m & 4) && it->curves[2])
        it->curves[2] += base;
    if ((m & 8) && it->curves[3])
        it->curves[3] += base;
    if ((m & 0x10) && it->curves[4])
        it->curves[4] += base;
    if ((m & 0x20) && it->curves[5])
        it->curves[5] += base;
}

struct Node_48bdd0
{
    char pad[0x1c];
    int count;
    Item_48bd40 *items;
};

struct Sub_48bdd0
{
    char pad[0x10];
    int f10;
    int pad14;
};

struct Model_48bdd0
{
    int nodes;
    Node_48bdd0 *node_list;
    int subs;
    Sub_48bdd0 *sub_list;
};

void FUN_48bdd0(Model_48bdd0 *m, int base)
{
    if (!m)
        return;
    if (m->node_list)
        m->node_list = (Node_48bdd0 *)((char *)m->node_list + base);
    if (m->sub_list)
        m->sub_list = (Sub_48bdd0 *)((char *)m->sub_list + base);
    for (int i = 0; i < m->nodes; i++)
    {
        Node_48bdd0 *n = &m->node_list[i];
        if (n->items)
            n->items = (Item_48bd40 *)((char *)n->items + base);
        for (int j = 0; j < n->count; j++)
            FUN_48bd40(&n->items[j], base);
    }
    for (int k = 0; k < m->subs; k++)
    {
        Sub_48bdd0 *sub = &m->sub_list[k];
        if (sub->f10)
            sub->f10 += base;
    }
}

KEEP_FUNCTION(FUN_48bdd0)
