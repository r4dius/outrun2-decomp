// Pixel shader creation.
#include "matching.h"
#include "d3d9_min.h"

struct Shaders_420b00
{
    void *f0;
    void *ps1;
    void *ps2;
    void *ps3;
    void *ps4;
    void *ps5;
};
extern Shaders_420b00 g_89b5b4_s;
extern IDirect3DDevice9 *g_89bd60_d;
extern const DWORD g_623cf0[];
extern const DWORD g_623d40[];
extern const DWORD g_623da8[];
extern const DWORD g_623bb0[];
extern const DWORD g_623c88[];
extern const DWORD *g_73dbe4[6];
extern void *g_89b5cc[6];

void FUN_420b00(Shaders_420b00 *s)
{
    g_89bd60_d->CreatePixelShader(g_623cf0, &s->ps1);
    g_89bd60_d->CreatePixelShader(g_623d40, &s->ps2);
    g_89bd60_d->CreatePixelShader(g_623da8, &s->ps3);
    g_89bd60_d->CreatePixelShader(g_623bb0, &s->ps4);
    g_89bd60_d->CreatePixelShader(g_623c88, &s->ps5);
}

void FUN_40af40()
{
    FUN_420b00(&g_89b5b4_s);
    for (int i = 0; i < 6; i++)
        g_89bd60_d->CreatePixelShader(g_73dbe4[i], &g_89b5cc[i]);
}
KEEP_FUNCTION(FUN_40af40)
