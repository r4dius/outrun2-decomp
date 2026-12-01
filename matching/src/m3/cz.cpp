// Game functions of the m3 share (hundred-and-fourth batch).
#include "matching.h"

struct __declspec(align(16)) Mat_m3cz
{
    float m[4][4];
};

struct MatU_m3cz
{
    float m[4][4];
};

struct Quad_m3cz
{
    int f0;
    int f4;
    int f8;
    int tex;
    int f10;
    MatU_m3cz world;
    float pos[4][3];
    float uv[4][2];
    char pada4[8];
    int blendSrc;
    int blendDst;
    int fb4;
};

void FUN_42d0c0(Quad_m3cz *q, float depth);

void __stdcall FUN_507450(int tex, float u, float v, float x0, float x1, float y0, float y1, int add)
{
    Mat_m3cz m;
    Quad_m3cz q;
    m.m[0][0] = 1.0f;
    m.m[0][1] = 0.0f;
    m.m[0][2] = 0.0f;
    m.m[0][3] = 0.0f;
    m.m[1][0] = 0.0f;
    m.m[1][1] = 1.0f;
    m.m[1][2] = 0.0f;
    m.m[1][3] = 0.0f;
    m.m[2][0] = 0.0f;
    m.m[2][1] = 0.0f;
    m.m[2][2] = 1.0f;
    m.m[2][3] = 0.0f;
    m.m[3][0] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][2] = 0.0f;
    m.m[3][3] = 1.0f;
    q.tex = tex;
    q.f4 = -1;
    q.fb4 = 0;
    q.f8 = 0x10;
    if (add)
    {
        q.blendSrc = 1;
        q.blendDst = 1;
    }
    else
    {
        q.blendSrc = 3;
        q.blendDst = 3;
    }
    q.f10 = 1;
    q.world = *(MatU_m3cz *)&m;
    q.uv[0][0] = u;
    q.uv[0][1] = 0.0f;
    q.uv[1][0] = u;
    q.uv[1][1] = v;
    q.uv[2][0] = 0.0f;
    q.uv[2][1] = v;
    q.uv[3][0] = 0.0f;
    q.uv[3][1] = 0.0f;
    q.pos[0][0] = x0;
    q.pos[0][1] = y0;
    q.pos[0][2] = 0.0f;
    q.pos[1][0] = x0;
    q.pos[1][1] = y1;
    q.pos[1][2] = 0.0f;
    q.pos[2][0] = x1;
    q.pos[2][1] = y0;
    q.pos[2][2] = 0.0f;
    q.pos[3][0] = x1;
    q.pos[3][1] = y1;
    q.pos[3][2] = 0.0f;
    FUN_42d0c0(&q, 12.0f);
}
KEEP_FUNCTION(FUN_507450)
