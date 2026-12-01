#include "matching.h"
#include "d3d9_min.h"
// Device state changes that remember the previous value for a later restore.

struct StateCache_406810
{
    DWORD renderState[210];
    DWORD stageState[4][33];
    DWORD samplerState[4][14];
    unsigned char renderSaved[210];
    unsigned char stageSaved[4][33];
    unsigned char samplerSaved[4][14];
};

extern IDirect3DDevice9 *g_89bd60;
extern StateCache_406810 *g_893d20;
extern unsigned char g_79fcd5;
extern void *g_8a8c40;
void FUN_4068d0(DWORD stage, DWORD type, DWORD value);
void FUN_41b5c0();
void FUN_41b7a0();
void FUN_408880();
void FUN_4152e0();
void FUN_415630();
void FUN_415ed0();

void FUN_406810(DWORD state, DWORD value)
{
    DWORD old;
    g_89bd60->GetRenderState(state, &old);
    if (value != old)
        g_89bd60->SetRenderState(state, value);
    g_893d20->renderState[state] = old;
    g_893d20->renderSaved[state] = 1;
}

void FUN_406930(DWORD sampler, DWORD type, DWORD value)
{
    DWORD old;
    g_89bd60->GetSamplerState(sampler, type, &old);
    if (value != old)
        g_89bd60->SetSamplerState(sampler, type, value);
    g_893d20->samplerState[sampler][type] = old;
    g_893d20->samplerSaved[sampler][type] = 1;
}

void FUN_406990(DWORD stage, DWORD type)
{
    DWORD saved = g_893d20->stageState[stage][type];
    DWORD current;
    g_89bd60->GetTextureStageState(stage, type, &current);
    if (saved != current)
        g_89bd60->SetTextureStageState(stage, type, saved);
    g_893d20->stageSaved[stage][type] = 0;
}

void FUN_406a00(DWORD sampler, DWORD type)
{
    DWORD saved = g_893d20->samplerState[sampler][type];
    DWORD current;
    g_89bd60->GetSamplerState(sampler, type, &current);
    if (saved != current)
        g_89bd60->SetSamplerState(sampler, type, saved);
    g_893d20->samplerSaved[sampler][type] = 0;
}

static inline void SetRenderState_414f00(DWORD state, DWORD value)
{
    DWORD old;
    g_89bd60->GetRenderState(state, &old);
    if (old != value)
        g_89bd60->SetRenderState(state, value);
}

void FUN_414f00()
{
    if ((g_79fcd5 & 3) == 2 && g_8a8c40)
    {
        FUN_41b5c0();
        FUN_406930(0, 5, 2);
        FUN_406930(0, 6, 2);
        FUN_406930(0, 7, 0);
        FUN_406930(0, 1, 3);
        FUN_406930(0, 2, 3);
        FUN_4068d0(0, 0xb, 0);
        FUN_4068d0(0, 0x18, 0);
        FUN_4068d0(0, 1, 4);
        FUN_4068d0(0, 2, 0);
        FUN_4068d0(0, 3, 2);
        FUN_4068d0(0, 4, 1);
        SetRenderState_414f00(0x1b, 1);
        SetRenderState_414f00(0xf, 0);
        SetRenderState_414f00(0xab, 1);
        SetRenderState_414f00(0x13, 2);
        SetRenderState_414f00(0x14, 2);
        SetRenderState_414f00(7, 0);
        SetRenderState_414f00(0xe, 0);
        SetRenderState_414f00(0x16, 1);
        SetRenderState_414f00(0xa8, 0xf);
        SetRenderState_414f00(0x89, 0);
        SetRenderState_414f00(0x1c, 0);
        FUN_4152e0();
        FUN_415630();
        FUN_415ed0();
        for (int i = 0; i < 4; i++)
            g_89bd60->SetTexture(i, 0);
        g_89bd60->SetPixelShader(0);
        SetRenderState_414f00(0x1b, 1);
        SetRenderState_414f00(0x89, 1);
        FUN_406990(0, 0xb);
        FUN_406990(0, 0x18);
        FUN_406990(0, 1);
        FUN_406990(0, 2);
        FUN_406990(0, 3);
        FUN_406990(0, 4);
        FUN_406a00(0, 5);
        FUN_406a00(0, 6);
        FUN_406a00(0, 7);
        FUN_406a00(0, 1);
        FUN_406a00(0, 2);
        FUN_41b7a0();
        FUN_408880();
    }
}

void FUN_406870(DWORD state);
extern unsigned int g_8a8c54;
extern unsigned int g_8a8c58;
extern DWORD g_6237f0[];
extern void *const g_8a8c08;
extern void *g_8a8c0c;
extern char g_744990[];

static __forceinline void SaveRenderState_415ed0(DWORD state, DWORD value)
{
    DWORD old;
    g_89bd60->GetRenderState(state, &old);
    if (value != old)
        g_89bd60->SetRenderState(state, value);
    g_893d20->renderState[state] = old;
    g_893d20->renderSaved[state] = 1;
}

void FUN_415ed0()
{
    SaveRenderState_415ed0(0xa8, 7);
    SaveRenderState_415ed0(0x1b, 1);
    SaveRenderState_415ed0(0xab, 1);
    SaveRenderState_415ed0(0x13, g_6237f0[g_8a8c54]);
    SaveRenderState_415ed0(0x14, g_6237f0[g_8a8c58]);
    g_89bd60->SetTexture(0, g_8a8c08);
    g_89bd60->SetFVF(0x444);
    g_89bd60->SetPixelShader(g_8a8c0c);
    g_89bd60->DrawPrimitiveUP(5, 2, g_744990, 0x34);
    g_89bd60->SetPixelShader(0);
    g_89bd60->SetTexture(0, 0);
    FUN_406870(0xa8);
    FUN_406870(0x1b);
    FUN_406870(0xab);
    FUN_406870(0x13);
    FUN_406870(0x14);
}
