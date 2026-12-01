// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Scene lights and fog render states (x87 code).
#include "d3d9_min.h"

struct Color_40d840
{
    float r;
    float g;
    float b;
    float a;
};

struct Vector_40d840
{
    float x;
    float y;
    float z;
};

struct Light9_40d840
{
    int Type;
    Color_40d840 Diffuse;
    Color_40d840 Specular;
    Color_40d840 Ambient;
    Vector_40d840 Position;
    Vector_40d840 Direction;
    float Range;
    float Falloff;
    float Attenuation0;
    float Attenuation1;
    float Attenuation2;
    float Theta;
    float Phi;
};

struct Light_40d840
{
    int enabled;
    Light9_40d840 light;
    float pos[3];
    float dir[3];
    char pad84[0xc];
    float intensity;
    char pad94[0xc];
};

struct Vec4_40d840
{
    float x;
    float y;
    float z;
    float w;
};

struct Fog_40d870
{
    int enabled;
    int mode;
    float start;
    float end;
    float density;
    DWORD color;
};

extern IDirect3DDevice9 *g_89bd60_d;
extern Light_40d840 g_899b98[];
extern Light_40d840 g_89a138[][2];
extern Light_40d840 g_899d78[][2];
extern int g_95dc5c;
extern int g_95dc60;
extern int g_95dc64;
extern int g_95dc68[];
extern Light9_40d840 g_95dc7c[];
extern Color_40d840 g_95de84[];
extern Vec4_40d840 g_95dc20_v[1];
extern Vec4_40d840 g_95dc30_v[1];
extern float g_95dc20;
extern float g_95dc24;
extern float g_95dc28;
extern float g_95dc30;
extern float g_95dc34;
extern float g_95dc38;
extern float g_95dc40;
extern float g_95dc44;
extern float g_95dc48;
extern float g_95dc4c;
extern char g_79fcca;
extern char g_740c88;

void FUN_410740();
Fog_40d870 *FUN_451880_f(int i);
DWORD FUN_449460_f(float value);

static inline DWORD FtoDW_40d870(float f)
{
    return FUN_449460_f(f);
}
float FUN_449370(float x);

DWORD FUN_4088f0(DWORD state, DWORD value)
{
    DWORD cur;
    g_89bd60_d->GetRenderState(state, &cur);
    if (value != cur)
    {
        g_89bd60_d->SetRenderState(state, value);
        return cur;
    }
    return cur;
}

struct LightState_410810
{
    float eye[4];
    float at[4];
    float center[4];
    char pad30[0x234];
    Color_40d840 colors[1];
};

extern LightState_410810 g_95dc20_ls;

void FUN_410810(Light_40d840 *l, unsigned int i)
{
    float d[4];
    float e[4];
    if (l->light.Type != 3 || i >= 1)
        return;
    g_95dc68[i] = 1;
    g_95dc7c[i] = l->light;
    g_89bd60_d->SetVertexShaderConstantF(i + 0x15, &l->light.Diffuse.r, 1);
    float s;
    if (l->intensity < 1.0f)
        s = 1.0f;
    else if (l->intensity > 2.0f)
        s = 2.0f;
    else
        s = l->intensity;
    s *= 0.5f;
    g_95dc20_ls.colors[i].r = s * l->light.Diffuse.r;
    g_95dc20_ls.colors[i].g = s * l->light.Diffuse.g;
    g_95dc20_ls.colors[i].b = s * l->light.Diffuse.b;
    g_95dc20_ls.colors[i].a = l->light.Diffuse.a;
    d[0] = (g_95dc20_ls.eye[0] - g_95dc20_ls.at[0]) * 0.5f;
    d[1] = (g_95dc20_ls.eye[1] - g_95dc20_ls.at[1]) * 0.5f;
    d[2] = (g_95dc20_ls.eye[2] - g_95dc20_ls.at[2]) * 0.5f;
    d[3] = 0;
    g_89bd60_d->SetVertexShaderConstantF(0x1a, d, 1);
    g_95dc20_ls.center[0] = g_95dc20_ls.at[0] + l->light.Ambient.r;
    g_95dc20_ls.center[1] = g_95dc20_ls.at[1] + l->light.Ambient.g;
    g_95dc20_ls.center[2] = g_95dc20_ls.at[2] + l->light.Ambient.b;
    g_95dc20_ls.center[3] = 0;
    e[0] = g_95dc20_ls.center[0] + d[0];
    e[1] = g_95dc20_ls.center[1] + d[1];
    e[2] = g_95dc20_ls.center[2] + d[2];
    e[3] = 0;
    g_89bd60_d->SetVertexShaderConstantF(0x1b, e, 1);
}

void FUN_4109c0(Light_40d840 *l, unsigned int i)
{
    float v[4];
    float sp[4];
    if (l->light.Type != 2 || i >= 2)
        return;
    int k = i + 1;
    if (!l->enabled)
    {
        g_95dc68[k] = 0;
        v[0] = 1.0f;
        v[1] = v[2] = v[3] = 0;
        g_89bd60_d->SetVertexShaderConstantF(i + 0x2c, v, 1);
        return;
    }
    g_95dc68[k] = 1;
    g_95dc7c[k] = l->light;
    g_89bd60_d->SetVertexShaderConstantF(i + 0x16, &l->light.Diffuse.r, 1);
    g_89bd60_d->SetVertexShaderConstantF(i + 0x1c, &l->light.Ambient.r, 1);
    float s;
    if (l->intensity < 1.0f)
        s = 1.0f;
    else if (l->intensity > 2.0f)
        s = 2.0f;
    else
        s = l->intensity;
    s *= 0.5f;
    g_95de84[k].r = s * l->light.Diffuse.r;
    g_95de84[k].g = s * l->light.Diffuse.g;
    g_95de84[k].b = s * l->light.Diffuse.b;
    g_95de84[k].a = l->light.Diffuse.a;
    v[0] = l->light.Attenuation0;
    v[1] = l->light.Attenuation1;
    v[2] = l->light.Attenuation2;
    v[3] = l->light.Range;
    g_89bd60_d->SetVertexShaderConstantF(i + 0x2c, v, 1);
    float outer = FUN_449370(l->light.Phi * 0.5f);
    float inner = FUN_449370(l->light.Theta * 0.5f);
    float inv = 1.0f / (inner - outer);
    sp[0] = inv;
    sp[1] = -(inv * outer);
    sp[2] = l->light.Falloff;
    g_89bd60_d->SetVertexShaderConstantF(i + 0x30, sp, 1);
}

void FUN_410b90(Light_40d840 *l, unsigned int i)
{
    float v[4];
    if (l->light.Type != 1 || i >= 2)
        return;
    int k = i + 3;
    if (!l->enabled)
    {
        g_95dc68[k] = 0;
        v[0] = 1.0f;
        v[1] = v[2] = v[3] = 0;
        g_89bd60_d->SetVertexShaderConstantF(i + 0x2e, v, 1);
        return;
    }
    g_95dc68[k] = 1;
    g_95dc7c[k] = l->light;
    g_89bd60_d->SetVertexShaderConstantF(i + 0x18, &l->light.Diffuse.r, 1);
    g_89bd60_d->SetVertexShaderConstantF(i + 0x1e, &l->light.Ambient.r, 1);
    float s;
    if (l->intensity < 1.0f)
        s = 1.0f;
    else if (l->intensity > 2.0f)
        s = 2.0f;
    else
        s = l->intensity;
    s *= 0.5f;
    g_95de84[k].r = s * l->light.Diffuse.r;
    g_95de84[k].g = s * l->light.Diffuse.g;
    g_95de84[k].b = s * l->light.Diffuse.b;
    g_95de84[k].a = l->light.Diffuse.a;
    v[0] = l->light.Attenuation0;
    v[1] = l->light.Attenuation1;
    v[2] = l->light.Attenuation2;
    v[3] = l->light.Range;
    g_89bd60_d->SetVertexShaderConstantF(i + 0x2e, v, 1);
}

__forceinline void FUN_4107a0(Light_40d840 *l)
{
    switch (l->light.Type)
    {
    case 3:
        FUN_410810(l, g_95dc5c++);
        break;
    case 2:
        if (l->enabled)
            FUN_4109c0(l, g_95dc60++);
        break;
    case 1:
        if (l->enabled)
            FUN_410b90(l, g_95dc64++);
        break;
    }
}
KEEP_FUNCTION(FUN_4107a0)

void FUN_40dd70(int idx)
{
    Light_40d840 *l = &g_899b98[idx];
    Vec4_40d840 a;
    a.x = l->pos[0];
    a.y = l->pos[1];
    a.z = l->pos[2];
    a.w = 1.0f;
    g_95dc20_v[0] = a;
    Vec4_40d840 b;
    b.x = l->dir[0];
    b.y = l->dir[1];
    b.z = l->dir[2];
    b.w = 1.0f;
    g_95dc30_v[0] = b;
}

void FUN_40db80(int idx)
{
    int i;
    FUN_410740();
    Light_40d840 *l = &g_899b98[idx];
    g_89bd60_d->LightEnable(0, l->enabled);
    if (l->enabled)
        g_89bd60_d->SetLight(0, &l->light);
    FUN_4107a0(l);
    int n;
    i = 1;
    l = g_89a138[idx];
    for (n = 2; n; n--)
    {
        g_89bd60_d->LightEnable(i, l->enabled);
        if (l->enabled)
            g_89bd60_d->SetLight(i, &l->light);
        FUN_4107a0(l);
        l++;
        i++;
    }
    i = 3;
    l = g_899d78[idx];
    for (n = 2; n; n--)
    {
        g_89bd60_d->LightEnable(i, l->enabled);
        if (l->enabled)
            g_89bd60_d->SetLight(i, &l->light);
        FUN_4107a0(l);
        l++;
        i++;
    }
}

static inline void SetRenderStateIfChanged_40d870(DWORD state, DWORD value)
{
    DWORD cur;
    g_89bd60_d->GetRenderState(state, &cur);
    if (value != cur)
        g_89bd60_d->SetRenderState(state, value);
}

// NONMATCHING: the two exponential fog cases are tail-merged from the start clamp in our build (EXE merges only the FOGEND part)
void FUN_40d870(int idx)
{
    Fog_40d870 *f = FUN_451880_f(idx);
    DWORD on;
    if (f->enabled && f->mode && f->density > 0.0f)
        on = 1;
    else
        on = 0;
    SetRenderStateIfChanged_40d870(0x1c, on);
    if (!on)
        return;
    SetRenderStateIfChanged_40d870(0x22, f->color);
    switch (f->mode)
    {
    default:
        SetRenderStateIfChanged_40d870(0x23, 0);
        break;
    case 3:
    {
        float st = -f->start;
        float en = -f->end;
        FUN_4088f0(0x24, FtoDW_40d870(st));
        FUN_4088f0(0x25, FtoDW_40d870(en));
        SetRenderStateIfChanged_40d870(0x23, 3);
        break;
    }
    case 2:
        if (g_740c88)
        {
            FUN_4088f0(0x26, FtoDW_40d870(f->density));
            FUN_4088f0(0x23, 2);
            return;
        }
        else
        {
            float k = 1.0f / f->density;
            float t = -0.32459286f * k;
            float r = -0.7f / (k * -1.2686362f - t);
            float start = 0.9f - r * t;
            if (start > 1.0f)
                start = 1.0f;
            float inv = 1.0f / r;
            FUN_4088f0(0x24, FUN_449460_f((1.0f - start) * inv));
            FUN_4088f0(0x25, FUN_449460_f(inv * start));
            FUN_4088f0(0x23, 3);
        }
        break;
    case 1:
        if (g_740c88)
        {
            FUN_4088f0(0x26, FtoDW_40d870(f->density));
            FUN_4088f0(0x23, 1);
            return;
        }
        else
        {
            float k = 1.0f / f->density;
            float t = -0.10536052f * k;
            float r = -0.6f / (k * -1.2039728f - t);
            float start = 0.9f - r * t;
            if (start > 1.0f)
                start = 1.0f;
            float inv = 1.0f / r;
            FUN_4088f0(0x24, FUN_449460_f((1.0f - start) * inv));
            FUN_4088f0(0x25, FUN_449460_f(inv * start));
            FUN_4088f0(0x23, 3);
        }
        break;
    }
}

void FUN_40d840(int idx)
{
    if ((g_79fcca & 3) == 2 && idx != -1)
    {
        FUN_40d870(idx);
        FUN_40dd70(idx);
        FUN_40db80(idx);
    }
}
KEEP_FUNCTION(FUN_40d840)
