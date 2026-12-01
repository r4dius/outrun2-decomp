// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Bink movie: full screen frame quad and shutdown (x87 code).

struct Bink_414a40;

struct Unknown_414a40
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

extern "C" __declspec(dllimport) void __stdcall BinkClose(Bink_414a40 *);

extern Bink_414a40 *g_95af18;
extern unsigned int g_95af20;
extern unsigned int g_95af24;
extern unsigned int g_95af28;
extern unsigned int g_95af2c;
extern Unknown_414a40 *g_8a8c00;
extern Unknown_414a40 *g_8a8c04;

struct Mat_414a40
{
    float m[4][4];
};

struct Quad_414a40
{
    int f0;
    int f4;
    int f8;
    Unknown_414a40 *tex;
    int f10;
    Mat_414a40 world;
    float pos[4][3];
    float uv[4][2];
    float scale[2];
    int blendSrc;
    int blendDst;
    int fb4;
};

void FUN_42d0c0(Quad_414a40 *q, float depth);

static inline void Identity_414a40(Mat_414a40 *m)
{
    m->m[0][1] = m->m[0][2] = m->m[0][3] = m->m[1][0] = m->m[1][2] = m->m[1][3] =
        m->m[2][0] = m->m[2][1] = m->m[2][3] = m->m[3][0] = m->m[3][1] = m->m[3][2] = 0.0f;
    m->m[0][0] = m->m[1][1] = m->m[2][2] = m->m[3][3] = 1.0f;
}

void FUN_414a40()
{
    if (!g_95af18 || !g_8a8c04)
        return;
    Quad_414a40 q;
    q.tex = g_8a8c04;
    q.blendSrc = 3;
    q.blendDst = 3;
    float u = (float)(int)g_95af28 / (int)g_95af20;
    q.f0 = 0;
    q.f4 = -1;
    Identity_414a40(&q.world);
    q.f10 = 1;
    q.pos[0][0] = 0.0f;
    q.pos[0][1] = 0.0f;
    q.pos[0][2] = 0.0f;
    q.uv[0][1] = 0.0f;
    q.pos[1][0] = 0.0f;
    q.pos[1][1] = 480.0f;
    q.pos[1][2] = 0.0f;
    q.pos[2][0] = 640.0f;
    q.pos[2][1] = 0.0f;
    q.pos[2][2] = 0.0f;
    q.uv[2][0] = 0.0f;
    q.pos[3][0] = 640.0f;
    q.pos[3][1] = 480.0f;
    q.pos[3][2] = 0.0f;
    q.uv[3][0] = 0.0f;
    q.uv[3][1] = 0.0f;
    q.scale[0] = 1.0f;
    q.scale[1] = 1.0f;
    q.uv[0][0] = u;
    q.uv[1][0] = u;
    q.f8 = 0x45;
    q.fb4 = 0;
    float v = (float)(int)g_95af2c / (int)g_95af24;
    q.uv[1][1] = v;
    q.uv[2][1] = v;
    FUN_42d0c0(&q, 0.0f);
}
KEEP_FUNCTION(FUN_414a40)

void FUN_414bb0()
{
    if (g_95af18)
    {
        BinkClose(g_95af18);
        g_95af18 = 0;
    }
    if (g_8a8c00)
    {
        g_8a8c00->Release();
        g_8a8c00 = 0;
    }
    if (g_8a8c04)
    {
        g_8a8c04->Release();
        g_8a8c04 = 0;
    }
}
KEEP_FUNCTION(FUN_414bb0)
