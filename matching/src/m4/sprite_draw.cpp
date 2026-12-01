// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include "d3d9_min.h"
#include <math.h>
// Draws a rotated, scaled 2D sprite as a pretransformed quad.

struct SurfaceDesc_42be60
{
    int Format;
    int Type;
    DWORD Usage;
    int Pool;
    int MultiSampleType;
    DWORD MultiSampleQuality;
    unsigned int Width;
    unsigned int Height;
};

struct Texture_42be60
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(const void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(const void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(const void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual DWORD __stdcall SetLOD(DWORD) = 0;
    virtual DWORD __stdcall GetLOD() = 0;
    virtual DWORD __stdcall GetLevelCount() = 0;
    virtual HRESULT __stdcall SetAutoGenFilterType(int) = 0;
    virtual int __stdcall GetAutoGenFilterType() = 0;
    virtual void __stdcall GenerateMipSubLevels() = 0;
    virtual HRESULT __stdcall GetLevelDesc(unsigned int, SurfaceDesc_42be60 *) = 0;
};

struct Sprite_42be60
{
    int pad0;
    int left;
    int top;
    int right;
    int bottom;
    float scaleX;
    float scaleY;
    float centerX;
    float centerY;
    float x;
    float y;
    DWORD color;
    float angle;
    DWORD flags;
    Texture_42be60 *textures[4];
};

struct Vertex_42be60
{
    float x;
    float y;
    float z;
    float rhw;
    DWORD color;
    float u;
    float v;
};

extern IDirect3DDevice9 *g_89bd60;
extern const float g_619a34;

static inline void SetCorner_42be60(Vertex_42be60 *v, const Sprite_42be60 *s, float px, float py, float sn, float cs)
{
    float x = px * s->scaleX;
    float y = py * s->scaleY;
    v->x = x * cs - y * sn + s->x - 0.5f;
    v->y = y * cs + x * sn + s->y - 0.5f;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->color = s->color;
}

// NONMATCHING: x87 stack allocation of the corner and texture scale values differs
int FUN_42be60(Sprite_42be60 *s, Vertex_42be60 *v)
{
    SurfaceDesc_42be60 desc;
    s->textures[0]->GetLevelDesc(0, &desc);
    float w = (float)(s->right - s->left);
    float h = (float)(s->bottom - s->top);
    float cx;
    float cy;
    if (s->flags & 4)
    {
        cx = g_619a34;
        cy = g_619a34;
    }
    else if (s->flags & 8)
    {
        cx = w * 0.5f;
        cy = h * 0.5f;
    }
    else
    {
        cx = s->centerX;
        cy = s->centerY;
    }
    float a = s->angle;
    float sn = (float)sin(a);
    float cs = (float)cos(a);
    float x0 = -cx;
    float y0 = -cy;
    SetCorner_42be60(&v[0], s, x0, y0, sn, cs);
    float x1 = w - cx;
    SetCorner_42be60(&v[1], s, x1, y0, sn, cs);
    float y1 = h - cy;
    SetCorner_42be60(&v[2], s, x1, y1, sn, cs);
    SetCorner_42be60(&v[3], s, x0, y1, sn, cs);
    float iw;
    float ih;
    if (s->flags & 0x400)
    {
        iw = 1.0f;
        ih = 1.0f;
    }
    else
    {
        iw = 1.0f / desc.Width;
        ih = 1.0f / desc.Height;
    }
    float v0 = s->top * ih;
    float v1 = s->bottom * ih;
    float u0 = s->left * iw;
    float u1 = s->right * iw;
    float t;
    if (s->flags & 2)
    {
        t = v0;
        v0 = v1;
        v1 = t;
    }
    if (s->flags & 1)
    {
        t = u0;
        u0 = u1;
        u1 = t;
    }
    v[0].u = u0;
    v[0].v = v0;
    v[1].u = u1;
    v[1].v = v0;
    v[2].u = u1;
    v[2].v = v1;
    v[3].u = u0;
    v[3].v = v1;
    return 1;
}

static inline void SetSamplerState_42c0f0(DWORD sampler, DWORD type, DWORD value)
{
    DWORD old;
    g_89bd60->GetSamplerState(sampler, type, &old);
    if (old != value)
        g_89bd60->SetSamplerState(sampler, type, value);
}

void FUN_42c0f0(Sprite_42be60 *s)
{
    DWORD addrU;
    DWORD addrV;
    DWORD addrW;
    g_89bd60->GetSamplerState(0, 1, &addrU);
    g_89bd60->GetSamplerState(0, 2, &addrV);
    g_89bd60->GetSamplerState(0, 3, &addrW);
    if (addrU != 3)
        SetSamplerState_42c0f0(0, 1, 3);
    if (addrV != 3)
        SetSamplerState_42c0f0(0, 2, 3);
    if (addrW != 3)
        SetSamplerState_42c0f0(0, 3, 3);
    Vertex_42be60 v[4];
    FUN_42be60(s, v);
    if (s->flags & 0x10000)
    {
        int i;
        for (i = 0; i < 4; i++)
            g_89bd60->SetTexture(i, s->textures[i]);
        g_89bd60->SetVertexShader(0);
        g_89bd60->SetFVF(0x144);
        g_89bd60->DrawPrimitiveUP(5, 2, v, sizeof(Vertex_42be60));
        for (i = 0; i < 4; i++)
            g_89bd60->SetTexture(i, 0);
    }
    else
    {
        g_89bd60->SetTexture(0, s->textures[0]);
        g_89bd60->SetVertexShader(0);
        g_89bd60->SetFVF(0x144);
        g_89bd60->DrawPrimitiveUP(5, 2, v, sizeof(Vertex_42be60));
        g_89bd60->SetTexture(0, 0);
    }
}
