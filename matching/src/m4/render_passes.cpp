#include "matching.h"
#include "d3d9_min.h"
// Scene render passes: per-pass render targets, clears and draw callbacks.

struct Surf_448ed0;

struct Pass_448ed0
{
    Surf_448ed0 *target;
    Surf_448ed0 *depth;
    void (*draw)();
};

struct Viewport_449050
{
    DWORD X;
    DWORD Y;
    DWORD Width;
    DWORD Height;
    float MinZ;
    float MaxZ;
};

extern IDirect3DDevice9 *g_89bd60;
extern Pass_448ed0 g_7d2618[9];
extern Surf_448ed0 *g_7d25e8;
extern Surf_448ed0 *g_7d25ec;
extern Surf_448ed0 *g_7d25f4;
extern Surf_448ed0 *g_7d2610;
extern int g_7d25f0;
extern int g_7d2614;
extern unsigned char g_79fccf;
extern int g_78026c;
extern int g_5a27b4[];
extern char g_95af09;
extern int g_84a318;
extern unsigned char g_79fb50;
struct Race_449050;
extern Race_449050 *g_799d18;
extern float g_740c94;
extern float g_740c98;
extern const float g_62820c;
extern const float g_6281c8;
extern const float g_6281cc;

void FUN_40ed60();
void FUN_448db0();
void FUN_448e40();
void FUN_4c50a0();
void FUN_410670();
void FUN_404540();
void FUN_40d840(int idx);
void FUN_4089a0(int mode);
void FUN_40bd80(int);
void FUN_40be70(int);
void FUN_4400c0();
void FUN_414340_s();
void FUN_440ca0(int bit);
void FUN_414e50();
void FUN_414f00_s();
void FUN_42d710(int, int);
void FUN_49f4d0_s(Race_449050 *);

// NONMATCHING: LTCG passes the pass index in edi here, the EXE uses ebx (register choice)
void FUN_448ed0(int pass)
{
    int changed = 0;
    Surf_448ed0 *cur = g_7d25e8;
    if ((g_7d2618[pass].target && g_7d2618[pass].target != cur) ||
        (g_7d2618[pass].depth && g_7d2618[pass].depth != g_7d2610))
    {
        g_89bd60->SetDepthStencilSurface(g_7d2618[pass].depth);
        g_89bd60->SetRenderTarget(0, g_7d2618[pass].target);
        cur = g_7d25e8;
        changed = 1;
    }
    if (g_7d2618[pass].target)
    {
        cur = g_7d2618[pass].target;
        g_7d25e8 = cur;
    }
    if (g_7d2618[pass].depth)
        g_7d2610 = g_7d2618[pass].depth;
    if (!changed)
        return;
    DWORD flags = 7;
    if (g_7d25ec == cur)
        flags = 6;
    if (g_7d25f4 == cur)
        flags &= ~6;
    for (int i = 0; i < pass; i++)
    {
        if (g_7d2618[i].target == cur)
            flags &= ~1;
        if (g_7d2618[i].depth == cur)
            flags &= ~6;
    }
    if (pass == 3 && (g_79fccf & pass) == 2)
        flags &= ~1;
    if (flags)
        g_89bd60->Clear(0, 0, flags, 0, 1.0f, 0);
}

// NONMATCHING: pass index register follows FUN_448ed0 (edi instead of ebx)
void FUN_449050()
{
    int pass = 0;
    int fog = -1;
    if (!g_7d2614)
        FUN_40ed60();
    FUN_448db0();
    Viewport_449050 saved;
    if (g_78026c == 0x18)
    {
        g_89bd60->GetViewport(&saved);
        Viewport_449050 vp;
        vp.X = pass;
        vp.Y = (DWORD)(g_740c98 * g_62820c);
        vp.Width = (DWORD)(g_740c94 * g_6281c8);
        vp.Height = (DWORD)(g_740c98 * g_6281cc);
        vp.MinZ = 0.0f;
        vp.MaxZ = 1.0f;
        g_89bd60->SetViewport(&vp);
    }
    do
    {
        g_7d25f0 = pass;
        FUN_448ed0(pass);
        if (g_78026c == 0x20 && pass == 8)
            FUN_4c50a0();
        FUN_410670();
        FUN_404540();
        if (g_5a27b4[pass] != fog && g_5a27b4[pass] != -1)
        {
            fog = g_5a27b4[pass];
            FUN_40d840(fog);
            FUN_4089a0(fog);
        }
        FUN_40bd80(pass);
        switch (pass)
        {
        case 0:
            FUN_414340_s();
            break;
        case 1:
        case 4:
            break;
        case 2:
            FUN_4400c0();
            break;
        default:
            FUN_440ca0(pass);
            break;
        }
        FUN_40be70(pass);
        if (pass == 6 && g_95af09)
        {
            FUN_414e50();
            FUN_414f00_s();
        }
        if (g_7d2618[pass].draw)
            g_7d2618[pass].draw();
    } while (++pass < 9);
    if (g_78026c == 0x18)
        g_89bd60->SetViewport(&saved);
    FUN_448e40();
    FUN_42d710(0, 0x15);
    if (g_84a318 == 2 && (g_79fb50 & 3) == 2)
        FUN_49f4d0_s(g_799d18);
}
KEEP_FUNCTION(FUN_449050)
