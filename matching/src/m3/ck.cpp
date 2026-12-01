// Game functions of the m3 share (eighty-ninth batch).
#include "matching.h"
#include <string.h>

struct Block3c;
Block3c *FUN_520950(signed char i);
float FUN_449380(float);
float FUN_449390(float);

struct Arc_m3ck
{
    float x0;
    float x1;
    float z0;
    float y;
    float x2;
    float z1;
    float r;
};

struct Shape_m3ck
{
    unsigned char count;
    char pad1[3];
    Arc_m3ck arcs[2];
};

struct Link_m3ck
{
    int a;
    int b;
    int c;
    char padc[0x28];
};

struct Quad_m3ck
{
    int v[4];

    void clear()
    {
        v[0] = 0;
        v[1] = 0;
        v[2] = 0;
        v[3] = 0;
    }
};

struct Seg_m3ck
{
    Arc_m3ck src;
    float cx;
    float mx;
    float mz;
    float cy;
    float mx2;
    float mz2;
    int f34;
    Link_m3ck links0[4];
    int f108;
    Link_m3ck links1[4];
    Quad_m3ck tail;
};

struct Track_m3ck
{
    char pad0[0x11];
    unsigned char shape;
    char pad12[0x334 - 0x12];
    unsigned char shape2;
    unsigned char count;
    char pad336[2];
    Seg_m3ck segs[2];
};

// NONMATCHING: EXE bases the segment pointer at links1[0].c (seg+0x114), ours at seg+0x20; also needs FUN_520950 moved to callees_nogl.cpp (EXE reloads the shape byte after the call)
void FUN_4f6e40(Track_m3ck *t)
{
    Shape_m3ck *s = (Shape_m3ck *)FUN_520950(t->shape);
    t->shape2 = t->shape;
    t->count = s->count;
    for (int i = 0; i < s->count; i++)
    {
        Seg_m3ck *g = &t->segs[i];
        Arc_m3ck *a = &s->arcs[i];
        g->src = *a;
        float h = (a->z0 - a->z1) * 0.5f;
        float d = a->r * a->r - h * h;
        g->cx = a->x0 - FUN_449380(FUN_449390(d));
        g->mx = (a->x1 + a->x2) * 0.5f;
        g->mz = (a->z1 + a->z0) * 0.5f;
        g->cy = FUN_449380(FUN_449390(d)) + a->y;
        g->mx2 = g->mx;
        g->mz2 = g->mz;
        g->f34 = 0;
        for (int j = 0; j < 4; j++)
        {
            g->links0[j].b = 0;
            g->links0[j].c = -1;
            g->links0[j].a = 0;
        }
        g->f108 = 0;
        for (int j = 0; j < 4; j++)
        {
            g->links1[j].b = 0;
            g->links1[j].c = -1;
            g->links1[j].a = 0;
        }
        memset(&g->tail, 0, sizeof(g->tail));
    }
}
KEEP_FUNCTION(FUN_4f6e40)
