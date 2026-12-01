// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include "d3d9_min.h"
// Screen-space light flare points (x87 code).

struct Matrix_418590
{
    float m[4][4];
};

struct Vec4_418590
{
    float x;
    float y;
    float z;
    float w;
};

struct Point_418590
{
    int flags;
    float x;
    float y;
    float z;
    char pad10[0x10];
};

struct Flares_418590
{
    int f0;
    unsigned int count;
    char pad8[0x3c];
    float size;
    char pad48[4];
    unsigned int colour;
    void *texture;
    char pad54[0x1c];
    DWORD srcBlend;
    DWORD dstBlend;
};

struct Vertex_418590
{
    float x;
    float y;
    float z;
    float rhw;
    unsigned int colour;
    float u;
    float v;
};

extern IDirect3DDevice9 *g_89bd60;
extern Matrix_418590 *g_89b564;
extern int g_89b568;
extern int g_89b56c;
extern Matrix_418590 g_95d8a0;
extern Matrix_418590 g_95d860;
extern Vertex_418590 g_74f708[4];
extern float g_740c8c;
extern float g_740c90;
extern float g_74f7bc;
extern float g_74f7c0;
extern const float g_619a34;

Vec4_418590 *__stdcall FUN_4393b2(Vec4_418590 *out, const Vec4_418590 *v, const Matrix_418590 *m);
Matrix_418590 *__stdcall FUN_439394(Matrix_418590 *out, const Matrix_418590 *a, const Matrix_418590 *b);

static inline void SetState_418590(DWORD state, DWORD value)
{
    DWORD cur;
    g_89bd60->GetRenderState(state, &cur);
    if (value != cur)
        g_89bd60->SetRenderState(state, value);
}

// NONMATCHING: x87 operand order of the screen projection and one stack slot less (sy stays on the FPU stack)
int FUN_418590(Point_418590 *pts, Flares_418590 *f)
{
    void *tex = f->texture;
    Vec4_418590 v;
    v.x = 1.0f;
    v.y = 1.0f;
    v.z = 0.0f;
    v.w = 1.0f;
    int drawn = 0;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        *g_89b564 = g_95d8a0;
    }
    FUN_4393b2(&v, &v, g_89b564);
    float scale = v.x;
    FUN_439394(g_89b564, &g_95d860, g_89b564);
    FUN_439394(g_89b564, g_89b564 - 1, g_89b564);
    g_89bd60->SetVertexShader(0);
    g_89bd60->SetFVF(0x144);
    g_89bd60->SetTexture(0, tex);
    SetState_418590(0x16, 1);
    SetState_418590(0x18, 0);
    SetState_418590(0x1b, 1);
    SetState_418590(0x13, f->srcBlend);
    SetState_418590(0x14, f->dstBlend);
    for (unsigned int i = 0; i < f->count; i++, pts++)
    {
        if (pts->flags < 0)
        {
        v.x = pts->x;
        v.y = pts->y;
        v.z = pts->z;
        v.w = 1.0f;
        FUN_4393b2(&v, &v, g_89b564);
        if (v.w <= g_619a34)
            continue;
        float inv = 1.0f / v.w;
        float tx = g_740c8c * v.x * inv;
        float sx = tx + g_740c8c;
        float ty = -(g_740c90 * v.y) * inv;
        float sy = ty + g_740c90;
        float size = g_740c8c * f->size * inv * scale;
        if (size > g_74f7bc)
            size = (size - g_74f7bc) * g_74f7c0 + g_74f7bc;
        float z = inv * v.z;
        unsigned int colour = f->colour;
        g_74f708[3].z = z;
        g_74f708[3].colour = colour;
        g_74f708[2].z = z;
        g_74f708[2].colour = colour;
        g_74f708[1].z = z;
        g_74f708[1].colour = colour;
        g_74f708[0].z = z;
        g_74f708[0].colour = colour;
        g_74f708[0].x = sx - size;
        g_74f708[0].y = sy - size;
        g_74f708[1].x = sx + size;
        g_74f708[1].y = sy - size;
        g_74f708[2].x = sx - size;
        g_74f708[2].y = sy + size;
        g_74f708[3].x = sx + size;
        g_74f708[3].y = sy + size;
        g_89bd60->DrawPrimitiveUP(5, 2, g_74f708, sizeof(Vertex_418590));
        drawn++;
        }
    }
    if (--g_89b568 >= 0)
        g_89b564--;
    g_89bd60->SetTexture(0, 0);
    return drawn;
}
KEEP_FUNCTION(FUN_418590)
