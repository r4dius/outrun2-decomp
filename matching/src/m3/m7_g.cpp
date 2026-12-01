// Game functions of the m7 share (seventh batch).
#include "matching.h"
#include <string.h>
#include <math.h>

struct Vec3_m7g
{
    float x, y, z;
};

const char *FUN_465eb0(int);
void FUN_409f90(void *);
void FUN_40a010();

// ---------------------------------------------------------------- 4c6860

struct Style_4c6860
{
    char text[0x400];
    int f400;
    int f404;
    char pad408[0x18];
    unsigned int f420;
    char pad424[8];
    float f42c;
    float f430;
    char pad434[4];

    void FUN_48d570();
};

struct Wheel_4c6860
{
    char pad0[0x1b];
    char f1b;
    char pad1c;
    char f1d;

    void FUN_48e440();
    void FUN_48d970(void *, int, int, int, int, int, Style_4c6860 *, int);
    void FUN_48e260(float, float);
    void FUN_48e280(float, float);
    void FUN_48e250(float);
    void FUN_48e2a0(int);
    void FUN_48db30(const char *);
};

extern int g_68d584;
extern int g_68d588;
extern int g_68d58c;
extern int g_68d590;
extern int g_68d594;
extern char g_5c97c0[];
extern int g_659930_count;
extern char g_7dbde8[][0x90];

struct Menu_4c6860
{
    char pad0[0x1d80];
    Wheel_4c6860 wheel;

    int FUN_4c6860();
};

int Menu_4c6860::FUN_4c6860()
{
    Style_4c6860 st;
    wheel.FUN_48e440();
    st.FUN_48d570();
    memset(st.text, 0, sizeof(st.text));
    st.f42c = (float)g_68d584;
    st.f400 = 9;
    st.f404 = 2;
    st.f420 = 0xffffffff;
    st.f430 = (float)g_68d588;
    wheel.FUN_48d970(g_5c97c0, 1, 3, 2, 1, 7, &st, 1);
    wheel.FUN_48e260((float)g_68d58c, (float)g_68d590);
    wheel.FUN_48e280((float)g_68d584, (float)g_68d588);
    wheel.FUN_48e250((float)g_68d594);
    wheel.f1b = 0;
    wheel.FUN_48e2a0(2);
    wheel.f1d = 1;
    int n = g_659930_count;
    if (!n)
        n = 1;
    const char *name = g_7dbde8[0];
    for (int i = 0; i < n; i++)
    {
        if (!g_659930_count)
            wheel.FUN_48db30(FUN_465eb0(0x1ef));
        else
            wheel.FUN_48db30(g_7dbde8[i]);
    }
    return n;
}
KEEP_METHOD(int, Menu_4c6860, FUN_4c6860, ())

// ---------------------------------------------------------------- 517770

struct Body_517770
{
    char pad[0x10];
    char matrix[0x30];
    Vec3_m7g push;
};

struct Pts_517770
{
    int count;
    Vec3_m7g in[26];
    Vec3_m7g out[26];
};

struct Box_517770
{
    Vec3_m7g normal;
    Vec3_m7g lo;
    Vec3_m7g hi;
};

void FUN_40a7f0(Vec3_m7g *out, const Vec3_m7g *in, int n);
float FUN_40efd0(const Vec3_m7g *a, const Box_517770 *b);

int FUN_517770(Body_517770 *b, Box_517770 *box, Pts_517770 *p, float *depth)
{
    FUN_409f90(b->matrix);
    FUN_40a7f0(p->out, p->in, p->count);
    int mask = 0;
    int bit = 1;
    float best = 0.0f;
    for (int i = 0; i < p->count; i++)
    {
        Vec3_m7g d1;
        Vec3_m7g d2;
        d1.x = p->out[i].x - box->lo.x;
        d1.y = p->out[i].y - box->lo.y;
        d1.z = p->out[i].z - box->lo.z;
        d2.x = p->out[i].x - box->hi.x;
        d2.y = p->out[i].y - box->hi.y;
        d2.z = p->out[i].z - box->hi.z;
        float a = FUN_40efd0(&d1, box);
        float c = FUN_40efd0(&d2, box);
        if (0.0f > a)
        {
            mask |= bit;
            if (best > c)
                best = c;
        }
        bit <<= 1;
    }
    best = (float)fabs(best);
    b->push.x += best * box->normal.x;
    b->push.y += best * box->normal.y;
    b->push.z += best * box->normal.z;
    FUN_40a010();
    *depth = best;
    return mask;
}
KEEP_FUNCTION(FUN_517770)

// ---------------------------------------------------------------- 4ca740

struct Rules_4ca740
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
};

struct Game_4ca740
{
    Rules_4ca740 *FUN_535ef0();
};

Game_4ca740 *FUN_4035f0();

struct List_4ca740
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
};

extern char g_85b318;
extern char g_85b317;
extern char g_85b324;

struct Menu_4ca740
{
    char pad0[0xec];
    int players;
    char padf0[0x33c - 0xf0];
    List_4ca740 list;
    char pad33d[0x27f94 - 0x33d];
    int f27f94;

    void FUN_4ca740();
};

void Menu_4ca740::FUN_4ca740()
{
    int n = 5;
    int kind;
    if (FUN_4035f0()->FUN_535ef0()->mode == 1 && players != 0 && players != 1)
    {
        kind = 6;
        g_85b318 = 1;
        n = 10;
    }
    else
    {
        kind = 1;
        g_85b318 = 0;
    }
    g_85b317 = 0;
    g_85b324 = 0;
    int i;
    if (FUN_4035f0()->FUN_535ef0()->mode == 1 && players > 1)
    {
        for (i = 0; i < n; i++)
            list.FUN_51e140(kind, i, 0, 0, 0, i, 0, 0, i, 0, 0, -1);
    }
    else
    {
        for (i = 0; i < n; i++)
            list.FUN_51e140(kind, i, 0, 0, 0, i, 0, i, 0, 0, 0, -1);
    }
    if (kind == 6)
        return;
    if (FUN_4035f0()->FUN_535ef0()->mode == 1 || FUN_4035f0()->FUN_535ef0()->mode == 4)
    {
        g_85b318 = 1;
        f27f94 = 6;
        list.FUN_51e140(1, 5, 0, 0, 0, 0, 0, 5, 0, 0, 0, -1);
        g_85b318 = 0;
    }
    else
    {
        g_85b318 = 0;
        f27f94 = 5;
    }
}
KEEP_METHOD(void, Menu_4ca740, FUN_4ca740, ())
