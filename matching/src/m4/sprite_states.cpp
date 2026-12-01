#include "matching.h"
#include "d3d9_min.h"
// Resets the device states for 2D sprite drawing.

struct Sprite_429c60
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall GetTransform(void *) = 0;
    virtual HRESULT __stdcall SetTransform(const void *) = 0;
    virtual HRESULT __stdcall SetWorldViewRH(const void *, const void *) = 0;
    virtual HRESULT __stdcall SetWorldViewLH(const void *, const void *) = 0;
    virtual HRESULT __stdcall Begin(DWORD) = 0;
};

extern IDirect3DDevice9 *g_89bd60;
extern Sprite_429c60 *g_95b218;
extern int g_956bf8;
extern int g_956b94;
extern int g_956b98;
extern int g_956bfc;
void FUN_408880();

static inline void SetRenderState_429c60(DWORD state, DWORD value)
{
    DWORD old;
    g_89bd60->GetRenderState(state, &old);
    if (old != value)
        g_89bd60->SetRenderState(state, value);
}

static inline void SetSamplerState_429c60(DWORD sampler, DWORD type, DWORD value)
{
    DWORD old;
    g_89bd60->GetSamplerState(sampler, type, &old);
    if (old != value)
        g_89bd60->SetSamplerState(sampler, type, value);
}

void FUN_429c60()
{
    g_956bf8 = -1;
    g_956b94 = -1;
    g_956b98 = -1;
    FUN_408880();
    if (g_95b218)
    {
        SetRenderState_429c60(0x18, 0);
        g_95b218->Begin(0);
    }
    SetSamplerState_429c60(0, 5, 2);
    SetSamplerState_429c60(0, 6, 2);
    SetSamplerState_429c60(0, 1, 1);
    SetSamplerState_429c60(0, 2, 1);
    SetSamplerState_429c60(0, 3, 1);
    SetSamplerState_429c60(0, 7, 0);
    g_89bd60->SetVertexShader(0);
    g_89bd60->SetFVF(0x144);
    SetRenderState_429c60(0x16, 1);
    SetRenderState_429c60(0x1b, 1);
    SetRenderState_429c60(0x18, 0);
    SetRenderState_429c60(0xa8, 7);
    SetRenderState_429c60(0x17, 8);
    SetRenderState_429c60(7, 0);
    SetRenderState_429c60(0x34, 0);
    g_956bfc = 0xff;
}

static inline void SetBlendState_42a2b0(DWORD state, DWORD value)
{
    DWORD old;
    g_89bd60->GetRenderState(state, &old);
    if (value == old)
        return;
    g_89bd60->SetRenderState(state, value);
}

extern DWORD g_626494[];
extern DWORD g_626480[];

// NONMATCHING: EXE loads the device vtable before storing the cached source blend
void FUN_42a2b0(unsigned int mode)
{
    unsigned int dest = mode & 0xf;
    unsigned int src = (mode >> 4) & 0xf;
    unsigned int op = (mode >> 8) & 7;
    if (dest != g_956bf8)
    {
        g_956bf8 = dest;
        SetBlendState_42a2b0(0x14, g_626494[dest]);
    }
    if (src != g_956b94)
    {
        g_956b94 = src;
        SetBlendState_42a2b0(0x13, g_626494[src]);
    }
    if (op != g_956b98)
    {
        g_956b98 = op;
        SetBlendState_42a2b0(0xab, g_626480[op]);
    }
}
