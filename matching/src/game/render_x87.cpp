// flags: /O2 /Ob1 /GL /Gy
// Transform and shader-constant setup (x87 module).
#include "matching.h"
#include "d3d9_min.h"
#include <string.h>
extern const float g_628088;
extern const float g_6280c0;

extern IDirect3DDevice9 *g_89bd60_device;

struct D3DXMATRIX
{
    float m[16];
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranspose(D3DXMATRIX *, const D3DXMATRIX *);
extern D3DXMATRIX g_95dbe0;
void FUN_4111c0(const D3DXMATRIX *world, int bone);

struct D3DXVECTOR3
{
    float x, y, z;
};
struct D3DXVECTOR4
{
    float x, y, z, w;
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixInverse(D3DXMATRIX *, float *, const D3DXMATRIX *);
extern "C" D3DXVECTOR4 *__stdcall D3DXVec3Transform(D3DXVECTOR4 *, const D3DXVECTOR3 *, const D3DXMATRIX *);
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3TransformNormal(D3DXVECTOR3 *, const D3DXVECTOR3 *, const D3DXMATRIX *);
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3Normalize(D3DXVECTOR3 *, const D3DXVECTOR3 *);

struct Light_95dc7c
{
    int type;
    char pad4[0x30];
    D3DXVECTOR3 position;
    D3DXVECTOR3 direction;
    char pad4c[0x1c];
};

extern D3DXMATRIX g_95d860[10];
extern D3DXMATRIX g_95dae0;
extern D3DXMATRIX g_95db20;
extern D3DXMATRIX g_95db60;
extern D3DXVECTOR3 g_95dc50;
extern int g_95dc68[5];
extern Light_95dc7c g_95dc7c[5];
extern int g_95dee4[4];
extern int g_95def4[4];
extern D3DXMATRIX *g_89b564;

void FUN_410ff0(const float *m);

extern D3DXMATRIX g_95d8e0[4];
extern int g_95ded4[4];

void FUN_411230(int mode, int i)
{
    D3DXMATRIX t;
    g_95dee4[i] = mode;
    g_95def4[i] = 0;
    if (!mode)
    {
        float *o = t.m;
        o[1] = o[2] = o[3] = o[4] = o[6] = o[7] = o[8] = o[9] = o[11] = o[12] = o[13] = o[14] = 0.0f;
        o[0] = o[5] = o[10] = o[15] = 1.0f;
    }
    else
    {
        switch (g_95ded4[i])
        {
        case 0x10000:
        case 0x30000:
        {
            D3DXMATRIX view = g_95db20;
            view.m[12] = 0.0f;
            view.m[13] = 0.0f;
            view.m[14] = 0.0f;
            D3DXMatrixMultiply(&t, &view, &g_95d8e0[i]);
            g_95def4[i] = 1;
            break;
        }
        case 0x20000:
            D3DXMatrixMultiply(&t, &g_95db20, &g_95d8e0[i]);
            g_95def4[i] = 1;
            break;
        default:
            t = g_95d8e0[i];
            break;
        }
        D3DXMatrixTranspose(&t, &t);
    }
    g_89bd60_device->SetVertexShaderConstantF(i * 4 + 0x44, t.m, 4);
}

void FUN_411060(const D3DXMATRIX *world)
{
    D3DXVECTOR4 dir;
    D3DXVECTOR4 eye;
    D3DXVECTOR4 pos;
    D3DXMATRIX m;
    pos.w = 0.0f;
    dir.w = 0.0f;
    eye.w = 0.0f;
    D3DXMatrixMultiply(&g_95db20, world, &g_95d860[0]);
    D3DXMatrixMultiply(&g_95db60, world, &g_95dae0);
    D3DXMatrixTranspose(&m, &g_95db60);
    g_89bd60_device->SetVertexShaderConstantF(0x40, m.m, 4);
    D3DXMatrixInverse(&g_95dbe0, 0, world);
    D3DXVec3Transform(&eye, &g_95dc50, &g_95dbe0);
    g_89bd60_device->SetVertexShaderConstantF(0x11, &eye.x, 1);
    int reg = 0x27;
    for (int i = 0; i < 5; i++, reg++)
    {
        if (!g_95dc68[i])
            continue;
        if (g_95dc7c[i].type != 1)
        {
            D3DXVec3TransformNormal((D3DXVECTOR3 *)&dir, &g_95dc7c[i].direction, &g_95dbe0);
            D3DXVec3Normalize((D3DXVECTOR3 *)&dir, (D3DXVECTOR3 *)&dir);
            g_89bd60_device->SetVertexShaderConstantF(reg - 2, &dir.x, 1);
        }
        if (g_95dc7c[i].type != 3)
        {
            D3DXVec3Transform(&pos, &g_95dc7c[i].position, &g_95dbe0);
            g_89bd60_device->SetVertexShaderConstantF(reg, &pos.x, 1);
        }
    }
    for (int j = 0; j < 4; j++)
    {
        if (g_95def4[j])
            FUN_411230(g_95dee4[j], j);
    }
}

void FUN_410f90(const D3DXMATRIX *m, unsigned idx)
{
    g_95d860[idx] = *m;
    switch (idx)
    {
    case 0:
        FUN_410ff0(m->m);
        break;
    case 6:
        FUN_411060(m);
        break;
    case 7:
    case 8:
    case 9:
        FUN_4111c0(m, idx);
        break;
    }
}

// NONMATCHING: the EXE loads the matrix pointer before the index
void FUN_409df0(int idx)
{
    FUN_410f90(g_89b564, idx);
}
KEEP_FUNCTION(FUN_409df0)

struct Stage_89b63c
{
    int dirty;
    char pad4[8];
    int op;
    int arg;
    char pad14[0x114];
};
extern Stage_89b63c g_89b63c[8];
extern int g_89bd30[8];
extern int g_89bc00;

void FUN_40b7b0(int stage, int op, int arg)
{
    if (g_89b63c[stage].op != op || g_89b63c[stage].arg != arg || g_89b63c[stage].dirty != 1)
    {
        g_89b63c[stage].dirty = 1;
        g_89bc00 = 1;
        g_89bd30[stage] = 0x1b;
        g_89b63c[stage].op = op;
        g_89b63c[stage].arg = arg;
    }
}

extern float g_8a8c1c;
extern int g_89bc04;
extern int g_89bc08;
extern int g_89bc0c;
extern unsigned g_89bc10;
extern int g_89bc14;
extern float g_89bc18;
extern int g_89bc1c;

void FUN_40ae80(int enable, int flags, unsigned size)
{
    g_89bc04 = enable;
    g_89bc08 = flags & ~8;
    g_89bc0c = flags;
    g_89bc10 = size;
    g_89bc14 = 1;
    g_89bc18 = g_6280c0 * (g_628088 * g_8a8c1c);
    g_89bc1c = 0xc;
    if (enable)
    {
        if (size >= 0x80)
            FUN_40b7b0(4, 0x10101230, 0x4c00);
        else
            FUN_40b7b0(4, 0x1c301010, 0xc0);
    }
    else if (g_89bd30[4] != 3)
    {
        g_89bd30[4] = 3;
        g_89bc00 = 1;
        g_89b63c[4].op = 0x1c301010;
        g_89b63c[4].arg = 0xc0;
        g_89b63c[4].dirty = 1;
    }
}

struct Blend_897d30
{
    int used;
    DWORD alphaRef;
    int enable;
    DWORD zenable;
    DWORD zfunc;
    DWORD flags;
};
extern Blend_897d30 g_897d30[];

static inline void render_state_404600(DWORD state, DWORD value)
{
    DWORD current;
    g_89bd60_device->GetRenderState(state, &current);
    if (value != current)
        g_89bd60_device->SetRenderState(state, value);
}

int FUN_404600(int idx)
{
    Blend_897d30 *e = &g_897d30[idx];
    if (!e->used)
        return 0;
    render_state_404600(0x1b, e->alphaRef);
    render_state_404600(0xe, e->zfunc);
    render_state_404600(0xa8, e->flags);
    render_state_404600(0x18, e->zenable);
    FUN_40ae80(e->enable, e->flags, e->zenable);
    return 1;
}

void FUN_4041e0();
void FUN_404540();
void FUN_40f6b0();
void FUN_405160();
void FUN_4083f0();
void FUN_4227c0();
extern int g_8999a0;
extern int g_8999a4;
extern int g_8999a8;
extern int g_8999ac;
extern char g_8606f0[];
extern char *g_860eb8;
extern char *g_893d20;
extern char g_860d28[0xd2];
extern char g_860dfa[0x84];
extern char g_860e7e[0x38];

void FUN_404250()
{
    g_89bd60_device->SetRenderState(7, 1);
    g_89bd60_device->SetRenderState(0x8e, 1);
    g_89bd60_device->SetRenderState(0x8d, 1);
    FUN_4041e0();
    FUN_404540();
    FUN_404600(0);
    FUN_40f6b0();
    FUN_405160();
    FUN_4083f0();
    g_8999a0 = 0;
    g_8999a4 = 0;
    FUN_4227c0();
    g_893d20 = g_860eb8 = g_8606f0;
    memset(g_860d28, 0, sizeof(g_860d28));
    memset(g_860dfa, 0, sizeof(g_860dfa));
    memset(g_860e7e, 0, sizeof(g_860e7e));
    g_8999ac = 0;
    g_8999a8 = 0;
}
KEEP_FUNCTION(FUN_404250)

// SSE builds keep the zeros in xmm registers; this x87 object stores immediates.
void FUN_4041e0()
{
    g_89bd60_device->SetRenderState(0xf, 1);
    g_89bd60_device->SetRenderState(0x19, 7);
    float c[4];
    c[3] = 0.0f;
    c[0] = 0.0f;
    c[1] = 0.0f;
    c[2] = 0.0f;
    g_89bd60_device->SetPixelShaderConstantF(3, c, 1);
}
KEEP_FUNCTION(FUN_4041e0)

