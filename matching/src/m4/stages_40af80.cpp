// flags: /O2 /Ob1 /GL /Gy
// Material stage constants and pixel shader selection.
#include "matching.h"
#include "d3d9_min.h"
#include <string.h>

struct Stage_40b0c0
{
    int a;
    int b;
    int c;
    int d;
    int e;
    int f;
    int pad18[2];
};

struct Material_40b0c0
{
    int countA;
    int countB;
    Stage_40b0c0 stages[9];
};

extern Material_40b0c0 g_89b638[5];
struct StageConsts_40b0c0
{
    int op[11];
    int e[9];
    int f[9];
    int opArg[9];
    int alpha[12];
    int alphaArg[9];
};
extern StageConsts_40b0c0 g_89bc28_s;
extern int g_89bd14;
extern int g_89bd18;
extern int g_89b5fc;
extern int g_89b60c;
extern int g_89b61c;
extern int g_89b62c;

extern IDirect3DDevice9 *g_89bd60_d;
extern void *g_89b5b4_p[];
extern void *g_95aee8;
extern unsigned char g_95aef4;
extern int g_89bc00;
extern int g_89bc04;
extern DWORD g_89bc08;
extern DWORD g_89bc0c;
extern DWORD g_89bc10;
extern int g_89bc1c;
extern int g_89bc20;
extern int g_89edc8;
extern int g_89edcc;
extern const float g_6222cc[];
extern const float g_6222dc[];
extern int g_95dc68[];

struct Color_410d00
{
    float r;
    float g;
    float b;
    float a;
};
extern Color_410d00 g_95de84_c[];

struct Light9_410d00
{
    int Type;
    Color_410d00 Diffuse;
    char rest[0x54];
};
extern Light9_410d00 g_95dc7c_l[];

DWORD FUN_4088f0(DWORD state, DWORD value);
void FUN_40b200();

// NONMATCHING: EXE spills the stage count and keeps both stage-0 values in edi/ebp; pointer bias on the stage c field
void FUN_40b0c0(unsigned char skipLast)
{
    int n = 0;
    int j = 0;
    for (int m = 0; m < 5; m++)
    {
        if (skipLast && m == 4)
            continue;
        int count = g_89b638[m].countA;
        if (count <= g_89b638[m].countB)
            count = g_89b638[m].countB;
        if (count <= j)
            continue;
        int e = g_89b638[m].stages[0].e;
        int f = g_89b638[m].stages[0].f;
        for (;;)
        {
            if (j < g_89b638[m].countA)
            {
                g_89bc28_s.alpha[n] = g_89b638[m].stages[j].a;
                g_89bc28_s.alphaArg[n] = g_89b638[m].stages[j].b;
            }
            else
            {
                g_89bc28_s.alpha[n] = 0xc200000;
                g_89bc28_s.alphaArg[n] = 0xc0;
            }
            if (j < g_89b638[m].countB)
            {
                g_89bc28_s.op[n] = g_89b638[m].stages[j].c;
                g_89bc28_s.opArg[n] = g_89b638[m].stages[j].d;
            }
            else
            {
                g_89bc28_s.op[n] = 0x1c301010;
                g_89bc28_s.opArg[n] = 0xc0;
            }
            g_89bc28_s.e[n] = e;
            g_89bc28_s.f[n] = f;
            n++;
            if (n == 9)
                break;
            j++;
            if (j >= count)
                break;
        }
        j = 0;
    }
    for (int k = n; k < 9; k++)
    {
        g_89bc28_s.e[k] = 0;
        g_89bc28_s.f[k] = 0;
        g_89bc28_s.alpha[k] = 0;
        g_89bc28_s.alphaArg[k] = 0;
        g_89bc28_s.op[k] = 0;
        g_89bc28_s.opArg[k] = 0;
    }
    g_89bd14 = n | 0x11100;
    g_89bd18 = (((g_89b62c << 5 | g_89b61c) << 5 | g_89b60c) << 5) | g_89b5fc;
}

void FUN_410d00(int on)
{
    unsigned int i;
    if (on && g_89edc8)
    {
        if (!g_89edcc)
        {
            IDirect3DDevice9 *dev = g_89bd60_d;
            g_89edcc = 1;
            dev->SetVertexShaderConstantF(0x10, g_6222dc, 1);
            for (i = 0; i < 5; i++)
            {
                if (g_95dc68[i])
                    g_89bd60_d->SetVertexShaderConstantF(i + 0x15, &g_95de84_c[i].r, 1);
            }
        }
        return;
    }
    if (g_89edcc)
    {
        IDirect3DDevice9 *dev = g_89bd60_d;
        g_89edcc = 0;
        dev->SetVertexShaderConstantF(0x10, g_6222cc, 1);
        for (i = 0; i < 5; i++)
        {
            if (g_95dc68[i])
                g_89bd60_d->SetVertexShaderConstantF(i + 0x15, &g_95dc7c_l[i].Diffuse.r, 1);
        }
    }
}

void FUN_40af80()
{
    DWORD cur;
    if (!g_89bc20)
    {
        if (g_89bc00)
        {
            FUN_40b0c0(g_95aef4);
            FUN_40b200();
            g_89bd60_d->SetPixelShader(g_95aee8);
            FUN_410d00(1);
            g_89bc1c = g_89bc20;
            g_89bc00 = 0;
        }
        if (g_89bc04)
        {
            if (g_95aef4)
                FUN_4088f0(0xa8, g_89bc08);
            else
                FUN_4088f0(0xa8, g_89bc0c);
            g_89bd60_d->GetRenderState(0x18, &cur);
            if (cur != 0x80)
                g_89bd60_d->SetRenderState(0x18, 0x80);
        }
        return;
    }
    if (g_89bc1c != g_89bc20)
    {
        g_89bd60_d->SetPixelShader(g_89b5b4_p[g_89bc20]);
        FUN_410d00(0);
        if ((g_89bc1c == 0 || g_89bc1c == 0xc) && g_89bc04)
        {
            FUN_4088f0(0xa8, g_89bc08);
            FUN_4088f0(0x18, g_89bc10);
        }
        g_89bc1c = g_89bc20;
        g_89bc00 = 1;
    }
}
KEEP_FUNCTION(FUN_40af80)

struct TexSlot_40ac60
{
    int a;
    int b;
    int c;
    int d;
};

extern TexSlot_40ac60 g_89b5f8[4];
extern int g_89bc28[0x42];
extern int g_89bd24;
extern int g_89bd28;
extern int g_89b5e4[4];
extern int g_89bd30[4];
extern int g_89bc54[9];
extern int g_89bc78[9];
extern int g_89bce4;
extern int g_89bd1c;
extern int g_89bd20;
extern int g_89bce8;
extern int g_89bcec;
extern int g_89bd2c;
extern int g_89bc4c;
extern int g_89bc50;
extern int g_89bc04_a[6];

void FUN_40af40();

static inline void SetState_40ac60(int *state, int value)
{
    if (*state != value)
    {
        *state = value;
        g_89bc00 = 1;
    }
}

// NONMATCHING: 0.88: the EXE keeps the texture-slot loop on a pointer bound with a byte counter and stores -1 from a register
void FUN_40ac60()
{
    FUN_40af40();
    memset(g_89b638, 0, sizeof(g_89b638));
    memset(g_89b5f8, 0, sizeof(g_89b5f8));
    memset(g_89bc28, 0, sizeof(g_89bc28));
    int i;
    int k;
    for (k = 0; k < 5; k++)
    {
        g_89b638[k].countA = 0;
        g_89b638[k].countB = 0;
        for (i = 0; i < 9; i++)
        {
            g_89b638[k].stages[i].a = 0;
            g_89b638[k].stages[i].b = 0;
            g_89b638[k].stages[i].c = 0;
            g_89b638[k].stages[i].d = 0;
            g_89b638[k].stages[i].e = 0;
            g_89b638[k].stages[i].f = 0;
            g_89b638[k].stages[i].pad18[0] = 0xf;
            g_89b638[k].stages[i].pad18[1] = 0xf;
        }
    }
    for (unsigned char n = 0; n < 4; n++)
    {
        int prev = n - 1;
        g_89b5f8[n].a = 0;
        g_89b5f8[n].b = 0;
        g_89b5f8[n].c = 0;
        g_89b5f8[n].d = prev > 0 ? prev : 0;
    }
    g_89bd60_d->SetPixelShader(0);
    g_89bd24 = -1;
    g_89bd28 = -1;
    g_89bc00 = 0;
    g_89bc20 = 0;
    for (i = 0; i < 4; i++)
    {
        g_89b5e4[i] = 1;
        g_89bd30[i] = 1;
    }
    for (i = 0; i < 9; i++)
    {
        g_89bc54[i] = 0;
        g_89bc78[i] = 0;
    }
    g_89bce4 = 0;
    g_89bd18 = 0;
    g_89bd1c = 0;
    g_89bd20 = 0x210000;
    if (g_89bce8 || g_89bcec)
    {
        g_89bce8 = 0;
        g_89bcec = 0;
        g_89bc00 = 1;
    }
    SetState_40ac60(&g_89bd2c, 0x1ff);
    SetState_40ac60(&g_89bc4c, 0x130c0305);
    SetState_40ac60(&g_89bc50, 0x1c80);
    memset(g_89bc04_a, 0, sizeof(g_89bc04_a));
}
KEEP_FUNCTION(FUN_40ac60)
