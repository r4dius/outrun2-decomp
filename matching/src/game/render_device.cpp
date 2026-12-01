// Direct3D device helpers.
#include "matching.h"
#include "d3d9_min.h"

extern IDirect3DDevice9 *g_89bd60_device;
extern DWORD g_89bd5c;

// NONMATCHING: register allocation.
void FUN_40ec70(int clearStencil)
{
    g_89bd60_device->Clear(0, 0, (clearStencil != 0) + 6, g_89bd5c, 1.0f, 0);
}

KEEP_FUNCTION(FUN_40ec70)

// NONMATCHING: register convention chosen differently (stage on the stack in the EXE).
DWORD FUN_408920(DWORD stage, DWORD type, DWORD value)
{
    DWORD current;
    g_89bd60_device->GetTextureStageState(stage, type, &current);
    if (value != current)
        g_89bd60_device->SetTextureStageState(stage, type, value);
    return current;
}

struct D3DXMATRIX
{
    float m[16];
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranspose(D3DXMATRIX *, const D3DXMATRIX *);
extern D3DXMATRIX g_95dbe0;

void FUN_4111c0(const D3DXMATRIX *world, int bone)
{
    D3DXMATRIX m;
    D3DXMatrixMultiply(&m, world, &g_95dbe0);
    D3DXMatrixTranspose(&m, &m);
    g_89bd60_device->SetVertexShaderConstantF(bone * 4 + 0x38, m.m, 4);
}

void FUN_4116a0()
{
    g_89bd60_device->SetRenderState(7, 1);
    g_89bd60_device->SetRenderState(0xe, 0);
    g_89bd60_device->SetRenderState(0xf, 0);
    g_89bd60_device->SetRenderState(0xa8, 0);
}
KEEP_FUNCTION(FUN_4116a0)

extern int g_95dc5c[8];
extern int g_89edc8[3];
extern float g_6222cc[];

void FUN_410740()
{
    int i;
    for (i = 0; i < 8; i++)
        g_95dc5c[i] = 0;
    for (i = 0; i < 3; i++)
        g_89edc8[i] = 0;
    g_89bd60_device->SetVertexShaderConstantF(0x10, g_6222cc, 1);
}
KEEP_FUNCTION(FUN_410740)

extern DWORD g_89f670[4];

void FUN_411560()
{
    g_89bd60_device->GetRenderState(7, &g_89f670[0]);
    g_89bd60_device->GetRenderState(0xe, &g_89f670[1]);
    g_89bd60_device->GetRenderState(0xf, &g_89f670[2]);
    g_89bd60_device->GetRenderState(0xa8, &g_89f670[3]);
}
KEEP_FUNCTION(FUN_411560)

struct Texture_4227c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual long __stdcall GetSurfaceLevel(unsigned int, void **);
};
extern "C" long __stdcall D3DXCreateTexture(void *, unsigned int, unsigned int, unsigned int, unsigned long, int, int, Texture_4227c0 **);
extern void *g_95afcc;
extern Texture_4227c0 *g_95afc8;
extern void *g_95afc4;

void FUN_4227c0()
{
    g_89bd60_device->CreateDepthStencilSurface(0x200, 0x200, 0x4b, 0, 0, 0, &g_95afcc, 0);
    D3DXCreateTexture(g_89bd60_device, 0x200, 0x200, 1, 1, 0x17, 0, &g_95afc8);
    g_95afc8->GetSurfaceLevel(0, &g_95afc4);
}
KEEP_FUNCTION(FUN_4227c0)

struct Direct3D_89bd9c
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
};
extern Direct3D_89bd9c *g_89bd9c;
int FUN_417740();
void FUN_417810();
void FUN_417b20();
void FUN_417e30();
void FUN_49a650();
void FUN_40e3b0();
void FUN_403fb0();

int FUN_4176e0()
{
    if (FUN_417740())
    {
        FUN_417810();
        FUN_417b20();
        FUN_417e30();
    }
    FUN_49a650();
    FUN_40e3b0();
    FUN_403fb0();
    if (g_89bd60_device)
    {
        g_89bd60_device->Release();
        g_89bd60_device = 0;
    }
    if (g_89bd9c)
    {
        g_89bd9c->Release();
        g_89bd9c = 0;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4176e0)


struct Shader_40bd10
{
    int pad0;
    Direct3D_89bd9c *shader;
    Shader_40bd10 *next;
};
extern Shader_40bd10 *g_95aeec;
extern Direct3D_89bd9c *g_89b5b4[12];

// NONMATCHING: list walk keeps the node in eax then esi
void FUN_40bd10()
{
    g_89bd60_device->SetPixelShader(0);
    while (g_95aeec)
    {
        Shader_40bd10 *p = g_95aeec;
        g_95aeec = p->next;
        p->shader->Release();
        operator delete(p);
    }
    for (int i = 0; i < 12; i++)
    {
        if (g_89b5b4[i])
        {
            g_89b5b4[i]->Release();
            g_89b5b4[i] = 0;
        }
    }
}
KEEP_FUNCTION(FUN_40bd10)

extern void *g_95af9c;

void FUN_41b550()
{
    DWORD v;
    g_89bd60_device->GetRenderState(0x13, &v);
    if (v != 2)
        g_89bd60_device->SetRenderState(0x13, 2);
    g_89bd60_device->GetRenderState(0x14, &v);
    if (v != 6)
        g_89bd60_device->SetRenderState(0x14, 6);
    g_89bd60_device->SetPixelShader(g_95af9c);
}
KEEP_FUNCTION(FUN_41b550)

extern unsigned char g_79fb50;
extern Direct3D_89bd9c *g_8a89f8;
extern Direct3D_89bd9c *g_8a89fc;
extern unsigned int g_8a89f0;

void FUN_413fc0()
{
    if ((g_79fb50 & 3) == 2)
    {
        g_89bd60_device->SetDepthStencilSurface(g_8a89fc);
        g_89bd60_device->SetRenderTarget(0, g_8a89f8);
        if (g_8a89f8)
        {
            g_8a89f8->Release();
            g_8a89f8 = 0;
        }
        if (g_8a89fc)
        {
            g_8a89fc->Release();
            g_8a89fc = 0;
        }
        g_8a89f0 &= ~2;
    }
}
KEEP_FUNCTION(FUN_413fc0)

void FUN_4487d0();
void FUN_429b60();
void FUN_413b30();
void FUN_43f880();
void FUN_440bf0();
void FUN_448ce0();
void FUN_44f7d0_i(int);
void FUN_414ce0();
void FUN_45ae10();
void FUN_44a630();
void FUN_416a40();
void FUN_448730();
extern DWORD g_623830[];
extern DWORD g_623e38[];
extern void *g_955a40;

void FUN_417810()
{
    FUN_4487d0();
    FUN_429b60();
    FUN_413b30();
    FUN_43f880();
    FUN_440bf0();
    FUN_448ce0();
    FUN_44f7d0_i(0);
    FUN_49a650();
    g_89bd60_device->CreatePixelShader(g_623830, &g_95af9c);
    FUN_414ce0();
    g_89bd60_device->CreateVertexShader(g_623e38, &g_955a40);
    FUN_49a650();
    FUN_45ae10();
    FUN_44a630();
    FUN_416a40();
    FUN_448730();
}
KEEP_FUNCTION(FUN_417810)

extern void *g_8999ac;
extern void *g_8999a8;
extern char g_860ebc[];

int FUN_406a70(void *target, void *depth)
{
    if (g_8999ac || g_8999a8)
        return -1;
    g_89bd60_device->GetRenderTarget(0, &g_8999ac);
    g_89bd60_device->GetDepthStencilSurface(&g_8999a8);
    g_89bd60_device->GetViewport(g_860ebc);
    g_89bd60_device->SetDepthStencilSurface(depth);
    g_89bd60_device->SetRenderTarget(0, target);
    return 0;
}
KEEP_FUNCTION(FUN_406a70)

extern Direct3D_89bd9c *g_8999ac_u;
extern Direct3D_89bd9c *g_8999a8_u;

int FUN_406af0()
{
    if (!g_8999ac_u && !g_8999a8_u)
        return -1;
    g_89bd60_device->SetDepthStencilSurface(g_8999a8_u);
    g_89bd60_device->SetRenderTarget(0, g_8999ac_u);
    g_89bd60_device->SetViewport(g_860ebc);
    g_8999ac_u->Release();
    g_8999a8_u->Release();
    g_8999ac_u = 0;
    g_8999a8_u = 0;
    return 0;
}
KEEP_FUNCTION(FUN_406af0)

extern char g_95af09;
extern Texture_4227c0 *g_8a8c14_t;
extern Texture_4227c0 *g_8a8c10_t;
extern Texture_4227c0 *g_8a8c68_t[2];

void FUN_414c00()
{
    if (g_95af09)
    {
        D3DXCreateTexture(g_89bd60_device, 0x280, 0x1e0, 1, 1, 0x15, 0, &g_8a8c14_t);
        D3DXCreateTexture(g_89bd60_device, 0x280, 0x1e0, 1, 1, 0x15, 0, &g_8a8c10_t);
        for (int i = 0; i < 2; i++)
            D3DXCreateTexture(g_89bd60_device, 0x280, 0x1e0, 1, 1, 0x15, 0, &g_8a8c68_t[i]);
    }
}
KEEP_FUNCTION(FUN_414c00)

extern Direct3D_89bd9c *g_955a30[4];
void FUN_4220f0(int);
void FUN_408880();

void FUN_422740(int a)
{
    int i;
    for (i = 0; i < 4; i++)
        g_89bd60_device->GetTexture(i, (void **)&g_955a30[i]);
    FUN_4220f0(a);
    for (i = 0; i < 4; i++)
    {
        g_89bd60_device->SetTexture(i, g_955a30[i]);
        if (g_955a30[i])
        {
            g_955a30[i]->Release();
            g_955a30[i] = 0;
        }
    }
    FUN_408880();
}
KEEP_FUNCTION(FUN_422740)

extern char g_7d25f8[];
extern Direct3D_89bd9c *g_7d25ec;
extern Direct3D_89bd9c *g_7d25f4;
extern Direct3D_89bd9c *g_7d25e8;
extern Direct3D_89bd9c *g_7d2610;
extern unsigned char g_79fccf;
struct Target_7d2618
{
    Direct3D_89bd9c *surf;
    int pad[2];
};
extern Target_7d2618 g_7d2618[4];
void FUN_40ec70(int);

void FUN_448db0()
{
    g_89bd60_device->GetViewport(g_7d25f8);
    g_89bd60_device->GetRenderTarget(0, (void **)&g_7d25ec);
    g_89bd60_device->GetDepthStencilSurface((void **)&g_7d25f4);
    g_7d25e8 = g_7d25ec;
    g_7d2610 = g_7d25f4;
    if ((g_79fccf & 3) == 2)
    {
        for (int i = 0; i <= 3; i++)
        {
            if (g_7d2618[i].surf && g_7d2618[i].surf != g_7d25ec)
                break;
        }
    }
    FUN_40ec70(1);
}
KEEP_FUNCTION(FUN_448db0)

void FUN_448e40()
{
    if (g_7d25ec != g_7d25e8 || g_7d25f4 != g_7d2610)
    {
        g_89bd60_device->SetDepthStencilSurface(g_7d25f4);
        g_89bd60_device->SetRenderTarget(0, g_7d25ec);
    }
    g_7d25ec->Release();
    g_7d25f4->Release();
    g_7d25ec = 0;
    g_7d25f4 = 0;
    g_89bd60_device->SetViewport(g_7d25f8);
}
KEEP_FUNCTION(FUN_448e40)

extern void *g_89b564_r;

void FUN_409e00(int which)
{
    int t = 2;
    switch (which)
    {
    case 0:
        t = 2;
        break;
    case 1:
        t = 3;
        break;
    case 2:
        t = 0x10;
        break;
    case 3:
        t = 0x11;
        break;
    case 4:
        t = 0x12;
        break;
    case 5:
        t = 0x13;
        break;
    case 6:
        t = 0x100;
        break;
    case 7:
        t = 0x101;
        break;
    case 8:
        t = 0x102;
        break;
    case 9:
        t = 0x103;
        break;
    }
    g_89bd60_device->SetTransform(t, g_89b564_r);
}
KEEP_FUNCTION(FUN_409e00)

struct Sound_95b218
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual void __stdcall m3() = 0;
    virtual void __stdcall m4() = 0;
    virtual void __stdcall m5() = 0;
    virtual void __stdcall m6() = 0;
    virtual void __stdcall m7() = 0;
    virtual void __stdcall m8() = 0;
    virtual void __stdcall m9() = 0;
    virtual void __stdcall m10() = 0;
    virtual void __stdcall m11() = 0;
    virtual HRESULT __stdcall Stop() = 0;
};
struct Music_7f94e8
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
};
extern Direct3D_89bd9c *g_8a89f4_u;
extern Direct3D_89bd9c *g_8a8a00_u;
extern Direct3D_89bd9c *g_95afcc_u;
extern Direct3D_89bd9c *g_95afc4_u;
extern Direct3D_89bd9c *g_95afc8_u;
extern Direct3D_89bd9c *g_89f680_u;
extern Sound_95b218 *g_95b218;
extern Music_7f94e8 *g_7f94e8;
void FUN_414c80();

void FUN_417970()
{
    if (g_8a89f4_u)
    {
        g_8a89f4_u->Release();
        g_8a89f4_u = 0;
    }
    if (g_8a8a00_u)
    {
        g_8a8a00_u->Release();
        g_8a8a00_u = 0;
    }
    FUN_414c80();
    if (g_95afcc_u)
    {
        g_95afcc_u->Release();
        g_95afcc_u = 0;
    }
    if (g_95afc4_u)
    {
        g_95afc4_u->Release();
        g_95afc4_u = 0;
    }
    if (g_95afc8_u)
    {
        g_95afc8_u->Release();
        g_95afc8_u = 0;
    }
    g_95b218->Stop();
    if (g_7f94e8)
        g_7f94e8->v10();
    if (g_89f680_u)
    {
        g_89f680_u->Release();
        g_89f680_u = 0;
    }
}
KEEP_FUNCTION(FUN_417970)

extern unsigned char g_79fcd5;
extern int g_8a8c40;
extern Texture_4227c0 *g_8a8c14_t;
extern Texture_4227c0 *g_8a8c08_t;

void FUN_414e50()
{
    if ((g_79fcd5 & 3) == 2 && g_8a8c40)
    {
        Direct3D_89bd9c *src;
        Direct3D_89bd9c *dst;
        char vp[0x18];
        g_89bd60_device->GetViewport(vp);
        g_8a8c14_t->GetSurfaceLevel(0, (void **)&dst);
        g_89bd60_device->GetBackBuffer(0, 0, 0, (void **)&src);
        g_89bd60_device->StretchRect(src, 0, dst, 0, 2);
        if (src)
            src->Release();
        src = 0;
        if (dst)
            dst->Release();
        g_8a8c08_t = g_8a8c14_t;
    }
}
KEEP_FUNCTION(FUN_414e50)

struct Surface_8a8c00
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual void __stdcall m3() = 0;
    virtual void __stdcall m4() = 0;
    virtual void __stdcall m5() = 0;
    virtual void __stdcall m6() = 0;
    virtual void __stdcall m7() = 0;
    virtual void __stdcall m8() = 0;
    virtual void __stdcall m9() = 0;
    virtual void __stdcall m10() = 0;
    virtual void __stdcall m11() = 0;
    virtual void __stdcall m12() = 0;
    virtual HRESULT __stdcall LockRect(void *, const void *, DWORD) = 0;
    virtual HRESULT __stdcall UnlockRect() = 0;
};
struct Locked_414980
{
    int pitch;
    void *bits;
};
extern "C" __declspec(dllimport) int __stdcall BinkWait(void *);
extern "C" __declspec(dllimport) int __stdcall BinkDoFrame(void *);
extern "C" __declspec(dllimport) int __stdcall BinkShouldSkip(void *);
extern "C" __declspec(dllimport) void __stdcall BinkNextFrame(void *);
extern "C" __declspec(dllimport) int __stdcall BinkCopyToBuffer(void *, void *, int, unsigned int, unsigned int, unsigned int, unsigned int);
extern void *g_95af18;
extern int g_8a8c04;
extern Surface_8a8c00 *g_8a8c00;
extern unsigned int g_95af1c;
extern unsigned int g_95af2c;

void FUN_414980()
{
    if (!g_95af18 || !g_8a8c04 || BinkWait(g_95af18))
        return;
    BinkDoFrame(g_95af18);
    if (BinkShouldSkip(g_95af18))
    {
        BinkNextFrame(g_95af18);
        return;
    }
    Locked_414980 lr;
    g_8a8c00->LockRect(&lr, 0, 0);
    BinkCopyToBuffer(g_95af18, lr.bits, lr.pitch, g_95af2c, 0, 0, g_95af1c | 0x80000);
    g_8a8c00->UnlockRect();
    BinkNextFrame(g_95af18);
}
KEEP_FUNCTION(FUN_414980)

extern unsigned int g_89a538[4];
extern int g_89a4fc[4];
extern void *g_89a51c;
extern DWORD g_89a52c;
extern DWORD g_89a54c;
extern int g_89a534;
extern int g_89a550;
extern int g_89a4f8;
extern int g_89a50c;
extern int g_89bc00;

// NONMATCHING: store scheduling of the or/-2 stores
void FUN_408af0()
{
    g_89a538[0] |= 0x3e00000;
    g_89a538[1] |= 0x3e00000;
    g_89a4fc[0] = -2;
    g_89a4fc[1] = -2;
    g_89a4fc[2] = -2;
    g_89a4fc[3] = -2;
    g_89a538[3] |= 0x3e00000;
    g_89a538[2] |= 0x3e00000;
    g_89bd60_device->GetTexture(3, &g_89a51c);
    g_89bd60_device->GetSamplerState(3, 1, &g_89a52c);
    g_89bd60_device->GetRenderState(0x1c, &g_89a54c);
    g_89a534 = -1;
    g_89a550 = -1;
    g_89a4f8 = 0;
    g_89a50c = 0;
    g_89bc00 = 1;
}
KEEP_FUNCTION(FUN_408af0)

