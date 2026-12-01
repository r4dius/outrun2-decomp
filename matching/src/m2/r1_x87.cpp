// flags: /O2 /Ob2 /GL /Gy
// Render cluster 40bd80: axis rotations applied to the matrix stack (x87).
#include "matching.h"
#include <math.h>
#include "d3d9_min.h"

struct Vec3_404d10
{
    float x;
    float y;
    float z;
};

struct MatBase_r1
{
    float m[16];
};

struct __declspec(align(16)) Mat16_r1 : MatBase_r1
{
    Mat16_r1()
    {
    }
    Mat16_r1(const MatBase_r1 &o) : MatBase_r1(o)
    {
    }
};

extern Mat16_r1 *g_89b564_x;
Mat16_r1 *__stdcall FUN_439394(Mat16_r1 *out, const Mat16_r1 *a, const Mat16_r1 *b);
Mat16_r1 *__stdcall FUN_4393b8(Mat16_r1 *out, float angle);
Vec3_404d10 *__stdcall FUN_4393e8(Vec3_404d10 *out, const Vec3_404d10 *in);
float FUN_40eeb0(Vec3_404d10 *v);

void FUN_40a580(const Vec3_404d10 *axis, float s, float c)
{
    Mat16_r1 m;
    float t = 1.0f - c;
    float x = axis->x;
    float y = axis->y;
    float z = axis->z;
    m.m[14] = 0.0f;
    m.m[13] = 0.0f;
    m.m[12] = 0.0f;
    m.m[11] = 0.0f;
    m.m[7] = 0.0f;
    m.m[3] = 0.0f;
    float xyt = y * x * t;
    float yzt = z * y * t;
    float xzt = z * x * t;
    float xs = s * x;
    float ys = y * s;
    float zs = z * s;
    x = x * x;
    y = y * y;
    z = z * z;
    m.m[0] = (1.0f - x) * c + x;
    m.m[1] = zs + xyt;
    m.m[2] = xzt - ys;
    m.m[4] = xyt - zs;
    m.m[5] = (1.0f - y) * c + y;
    m.m[6] = xs + yzt;
    m.m[8] = ys + xzt;
    m.m[9] = yzt - xs;
    m.m[10] = (1.0f - z) * c + z;
    m.m[15] = 1.0f;
    FUN_439394(g_89b564_x, &m, g_89b564_x);
}


void FUN_40a6d0(const Vec3_404d10 *b, const Vec3_404d10 *a)
{
    Vec3_404d10 axis;
    Vec3_404d10 t;
    t.x = a->z * b->y - b->z * a->y;
    t.y = b->z * a->x - a->z * b->x;
    t.z = b->x * a->y - a->x * b->y;
    axis = t;
    float dot = b->x * a->x + b->z * a->z + b->y * a->y;
    if (fabs(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z) >= 1.1920929e-07f)
    {
        float len = FUN_40eeb0(&axis);
        FUN_40a580(&axis, len, dot);
        return;
    }
    if (dot < 0.0f)
    {
        axis.x = b->y;
        axis.y = b->z;
        axis.z = b->x;
        FUN_40a580(&axis, 0.0f, -1.0f);
    }
}

struct Cam_40cae0
{
    float x;
    float y;
    float z;
};

// NONMATCHING: the EXE schedules the second square before the matrix push (0.97)
void FUN_40cae0(const Cam_40cae0 *p)
{
    Mat16_r1 m;
    Vec3_404d10 up;
    Vec3_404d10 dir;
    dir.x = p->x;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 1.0f;
    dir.y = 0.0f;
    dir.z = p->z;
    FUN_4393e8(&dir, &dir);
    FUN_40a6d0(&up, &dir);
    dir.z = (float)sqrt(p->x * p->x + p->z * p->z);
    dir.x = p->y;
    dir.y = 0.0f;
    FUN_4393b8(&m, 1.5707964f);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    FUN_4393e8(&dir, &dir);
    FUN_40a6d0(&up, &dir);
    FUN_4393b8(&m, 4.712389f);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
}


struct Anim_40ecc0
{
    int start;
    int count;
    float *vals;
};

extern IDirect3DDevice9 *g_89bd60_device;
extern Anim_40ecc0 g_89bdb8[];
extern unsigned int g_89edb8;
extern int g_89bdb4;

void FUN_40ecc0(unsigned int id)
{
    if (id >= 0x400)
        return;
    Anim_40ecc0 *a = &g_89bdb8[id];
    float v = 0.0f;
    if (a->count > 0)
        v = a->vals[(a->start + g_89edb8) % a->count];
    int i = (int)v;
    float frac = v - (float)(unsigned int)i;
    float c[4];
    c[0] = 1.0f - frac;
    c[3] = 0.0f;
    c[2] = 0.0f;
    c[1] = frac;
    g_89bd60_device->SetVertexShaderConstantF(7, c, 1);
    g_89bdb4 = i;
}

struct Op_40b4b0
{
    int color;
    int alpha;
    int color2;
    int alpha2;
    unsigned int c0;
    unsigned int c1;
    char pad18[0x20 - 0x18];
};

struct Stage_40b4b0
{
    int count;
    int count2;
    Op_40b4b0 ops[9];
};

extern Stage_40b4b0 g_89b638_x[];
extern unsigned int g_89b9cc;
extern int g_89bc00_x;

void FUN_40b4b0(int s, unsigned int a, unsigned int b)
{
    float c[4];
    Op_40b4b0 *st = &g_89b638_x[s].ops[0];
    if (s == 4)
    {
        if (g_89b9cc == b)
            return;
        g_89b9cc = b;
        g_89bc00_x = 1;
        c[3] = (float)(b >> 24) * 0.003921569f;
        c[0] = (float)((b >> 16) & 0xff) * 0.003921569f;
        c[1] = (float)((b >> 8) & 0xff) * 0.003921569f;
        c[2] = (float)(b & 0xff) * 0.003921569f;
        g_89bd60_device->SetPixelShaderConstantF(7, c, 1);
        return;
    }
    if (st->c0 == a && st->c1 == b)
        return;
    st->c0 = a;
    st->c1 = b;
    g_89bc00_x = 1;
    c[3] = (float)(a >> 24) * 0.003921569f;
    c[0] = (float)((a >> 16) & 0xff) * 0.003921569f;
    c[1] = (float)((a >> 8) & 0xff) * 0.003921569f;
    c[2] = (float)(a & 0xff) * 0.003921569f;
    g_89bd60_device->SetPixelShaderConstantF(s * 2, c, 1);
    c[3] = (float)(b >> 24) * 0.003921569f;
    c[0] = (float)((b >> 16) & 0xff) * 0.003921569f;
    c[1] = (float)((b >> 8) & 0xff) * 0.003921569f;
    c[2] = (float)(b & 0xff) * 0.003921569f;
    g_89bd60_device->SetPixelShaderConstantF(s * 2 + 1, c, 1);
}

extern Mat16_r1 g_95d860_x[];
extern int g_89b568_x;
extern int g_89b56c_x;
extern char g_740c9c;
extern int g_73e2a8_x;
extern int g_95aefc;
Mat16_r1 *__stdcall FUN_43938e(Mat16_r1 *out, float *det, const Mat16_r1 *in);
struct D3DXMATRIX;
void FUN_410f90(const D3DXMATRIX *m, unsigned idx);

inline void Identity_r1(Mat16_r1 *m)
{
    m->m[1] = m->m[2] = m->m[3] = m->m[4] = m->m[6] = m->m[7] = m->m[8] = m->m[9] = m->m[11] = m->m[12] = m->m[13] = m->m[14] = 0.0f;
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
}

inline void SetSampler_r1(int s, unsigned long state, unsigned long value)
{
    unsigned long v;
    g_89bd60_device->GetSamplerState(s, state, &v);
    if (v != value)
        g_89bd60_device->SetSamplerState(s, state, value);
}

void FUN_40c1b0(int s, const Mat16_r1 *m)
{
    if (++g_89b568_x < g_89b56c_x)
    {
        g_89b564_x[1] = g_89b564_x[0];
        g_89b564_x++;
    }
    Mat16_r1 *top = g_89b564_x;
    Mat16_r1 inv;
    inv = g_95d860_x[0];
    *top = inv;
    FUN_43938e(top, 0, top);
    inv = *g_89b564_x;
    top = g_89b564_x;
    Identity_r1(top);
    Mat16_r1 sc = *top;
    sc.m[0] = 256.0f;
    sc.m[5] = -256.0f;
    sc.m[10] = 16777215.0f;
    sc.m[12] = 256.5f;
    sc.m[13] = 256.5f;
    *top = sc;
    FUN_439394(top, m, top);
    FUN_439394(g_89b564_x, &inv, g_89b564_x);
    FUN_410f90((const D3DXMATRIX *)g_89b564_x, s + 2);
    if (--g_89b568_x >= 0)
        g_89b564_x--;
    if (!g_740c9c)
    {
        SetSampler_r1(s, 1, 4);
        SetSampler_r1(s, 2, 4);
        SetSampler_r1(s, 3, 4);
    }
    else
    {
        SetSampler_r1(s, 1, 1);
        SetSampler_r1(s, 2, 1);
        SetSampler_r1(s, 3, 1);
    }
    SetSampler_r1(s, 5, 2);
    SetSampler_r1(s, 6, 2);
    FUN_40b4b0(s, 0x80a0a0a0, 0);
    g_89bd60_device->SetTexture(s, 0);
    g_73e2a8_x = 1;
    g_95aefc = s;
}

struct Light130_40c550
{
    char pad0[0x40];
    Mat16_r1 mat;
    unsigned int key;
};

struct Car_40c550
{
    char pad0[0x2c8];
    float f2c8;
};

struct TexSet_40c550
{
    int kind;
    int f4;
    void **textures;
    char padc[0x2c - 0xc];
};

struct Tex_40c550
{
    int on;
    int pad[3];
};

extern Car_40c550 *g_799d18_x;
extern int g_89b5e4_x[];
extern int g_89bd30_x[];
extern Tex_40c550 g_89b5fc_x[];
extern int g_95ded4_x[];
extern TexSet_40c550 g_956d88_x[];
void FUN_411230(int mode, int s);

// NONMATCHING: first pass
void FUN_40c550(int s, const Light130_40c550 *p)
{
    Car_40c550 *car = g_799d18_x;
    if (++g_89b568_x < g_89b56c_x)
    {
        g_89b564_x[1] = g_89b564_x[0];
        g_89b564_x++;
    }
    Mat16_r1 *top = g_89b564_x;
    Mat16_r1 inv;
    inv = g_95d860_x[0];
    *top = inv;
    FUN_43938e(top, 0, top);
    inv = *g_89b564_x;
    top = g_89b564_x;
    Identity_r1(top);
    Mat16_r1 sc = *top;
    sc.m[0] = 0.5f;
    sc.m[5] = 0.5f;
    sc.m[8] = 0.5f;
    sc.m[9] = 0.5f;
    *top = sc;
    FUN_439394(top, &p->mat, top);
    FUN_439394(g_89b564_x, &inv, g_89b564_x);
    FUN_410f90((const D3DXMATRIX *)g_89b564_x, s + 2);
    if (--g_89b568_x >= 0)
        g_89b564_x--;
    SetSampler_r1(s, 1, 4);
    SetSampler_r1(s, 2, 4);
    SetSampler_r1(s, 3, 4);
    SetSampler_r1(s, 5, 2);
    SetSampler_r1(s, 6, 2);
    FUN_40b4b0(s, 0x80808080, 0);
    Stage_40b4b0 *stage = &g_89b638_x[s];
    Op_40b4b0 *st = &stage->ops[0];
    int col = ((s + 8) << 8) | 0xc200001;
    if (st->color != col || st->alpha != 0xc00 || stage->count != 1)
    {
        stage->count = 1;
        g_89bc00_x = 1;
        g_89b5e4_x[s] = 0x1b;
        st->color = col;
        st->alpha = 0xc00;
    }
    if (st->color2 != 0x1c301010 || st->alpha2 != 0xc0 || stage->count2 != 1)
    {
        stage->count2 = 1;
        g_89bc00_x = 1;
        g_89bd30_x[s] = 0x1b;
        st->color2 = 0x1c301010;
        st->alpha2 = 0xc0;
    }
    if (g_89b5fc_x[s].on != 1)
    {
        g_89b5fc_x[s].on = 1;
        g_89bc00_x = 1;
    }
    g_95ded4_x[s] = 0x20000;
    FUN_411230(0x103, s);
    if (car->f2c8 > 0.0f)
    {
        g_89bd60_device->SetTexture(s, 0);
        return;
    }
    unsigned int key = p->key;
    int set = ((int)key >> 16) & 0xffff;
    void *tex;
    if (set >= 0 && set < 0x4b && g_956d88_x[set].kind == 2)
        tex = g_956d88_x[set].textures[key & 0xffff];
    else
        tex = 0;
    g_89bd60_device->SetTexture(s, tex);
}

struct Params_410dd0
{
    float ambient[4];
    float diffuse[4];
    float scale[4];
    float spec[4];
    float w;
    float fade;
};

struct LightDir_410dd0
{
    float x;
    float y;
    float z;
    char padc[0x68 - 0xc];
};

extern int g_95dc68[];
extern LightDir_410dd0 g_95de30[];
extern float g_95dc80[3];
extern float g_95dc40[3];
extern float g_89bc18;
extern float g_5a91b8;

// NONMATCHING: first pass
void FUN_410dd0(const Params_410dd0 *p, int full)
{
    float c[4];
    float a[4];
    float b[4];
    g_89bd60_device->SetVertexShaderConstantF(0x12, p->ambient, 1);
    g_89bd60_device->SetVertexShaderConstantF(0x13, p->diffuse, 1);
    g_89bd60_device->SetVertexShaderConstantF(0x14, p->spec, 1);
    c[3] = p->w;
    for (int i = 4; i >= 0; i--)
    {
        if (g_95dc68[i])
        {
            c[0] = g_95de30[i].x * p->scale[0];
            c[1] = p->scale[1] * g_95de30[i].y;
            c[2] = g_95de30[i].z * p->scale[2];
            g_89bd60_device->SetVertexShaderConstantF(i + 0x20, c, 1);
        }
    }
    if (full)
    {
        a[0] = g_95dc80[0] * p->ambient[0];
        a[3] = p->ambient[3];
        a[1] = g_95dc80[1] * p->ambient[1];
        b[3] = 0.0f;
        a[2] = g_95dc80[2] * p->ambient[2];
        b[0] = g_95dc40[0] * p->diffuse[0] + p->spec[0];
        b[1] = g_95dc40[1] * p->diffuse[1] + p->spec[1];
        b[2] = g_95dc40[2] * p->diffuse[2] + p->spec[2];
        g_89bd60_device->SetPixelShaderConstantF(0, a, 1);
        g_89bd60_device->SetPixelShaderConstantF(1, b, 1);
        g_89bd60_device->SetPixelShaderConstantF(2, c, 1);
    }
    unsigned int alpha = (int)((p->fade + 1.0f) * 0.25f * g_89bc18 * g_5a91b8);
    if (alpha < 1)
        alpha = 1;
    else if (alpha > 0xff)
        alpha = 0xff;
    FUN_40b4b0(4, 0, alpha << 24);
}
KEEP_FUNCTION(FUN_410dd0)

struct MatP_r1
{
    float m[16];
};

extern MatP_r1 *g_89b564_p;
extern int g_89b568_p;
extern int g_89b56c_p;
extern MatP_r1 g_95d8a0_p;
extern MatP_r1 g_95d860_p[];
extern MatP_r1 g_95d9e0_p;
void FUN_410ff0(const float *m);
void FUN_411060(const D3DXMATRIX *world);
MatP_r1 *__stdcall FUN_439394(MatP_r1 *out, const MatP_r1 *a, const MatP_r1 *b);

extern MatP_r1 g_89a560[64];
extern MatP_r1 *g_89b560;
extern MatP_r1 g_95d8e0;
extern MatP_r1 g_95d920;
extern MatP_r1 g_95d960;
extern MatP_r1 g_95d9a0;
extern MatP_r1 g_95da20;
extern MatP_r1 g_95da60;
extern MatP_r1 g_95daa0;
extern MatP_r1 g_95dbe0;
void FUN_404310(MatP_r1 *m, float fov, float aspect, float zn, float zf, int a, int b);
MatP_r1 *__stdcall FUN_4393d0(MatP_r1 *out, const MatP_r1 *in);

inline void IdentityP_r1(MatP_r1 *m)
{
    m->m[1] = m->m[2] = m->m[3] = m->m[4] = m->m[6] = m->m[7] = m->m[8] = m->m[9] = m->m[11] = m->m[12] = m->m[13] = m->m[14] = 0.0f;
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
}

void FUN_409bb0()
{
    MatP_r1 t;
    for (int i = 0; i < 64; i++)
        IdentityP_r1(&g_89a560[i]);
    g_89b560 = g_89a560;
    g_89b56c_p = 0x40;
    g_89b568_p = 1;
    g_89a560[1] = g_89a560[0];
    g_89b564_p = &g_89a560[1];
    FUN_404310(&g_89a560[1], 0.87266463f, 1.3333334f, 0.1f, 5000.0f, 0, 0);
    MatP_r1 *top = g_89b564_p;
    g_95d8a0_p = *top;
    IdentityP_r1(top);
    g_95d860_p[0] = *top;
    FUN_410ff0(top->m);
    g_95d8e0 = *g_89b564_p;
    g_95d920 = *g_89b564_p;
    g_95d960 = *g_89b564_p;
    g_95d9a0 = *g_89b564_p;
    g_95d9e0_p = *g_89b564_p;
    FUN_411060((const D3DXMATRIX *)g_89b564_p);
    g_95da20 = *g_89b564_p;
    FUN_439394(&t, g_89b564_p, &g_95dbe0);
    FUN_4393d0(&t, &t);
    g_89bd60_device->SetVertexShaderConstantF(0x54, t.m, 4);
    g_95da60 = *g_89b564_p;
    FUN_439394(&t, g_89b564_p, &g_95dbe0);
    FUN_4393d0(&t, &t);
    g_89bd60_device->SetVertexShaderConstantF(0x58, t.m, 4);
    g_95daa0 = *g_89b564_p;
    FUN_439394(&t, g_89b564_p, &g_95dbe0);
    FUN_4393d0(&t, &t);
    g_89bd60_device->SetVertexShaderConstantF(0x5c, t.m, 4);
    if (--g_89b568_p >= 0)
        g_89b564_p--;
}

struct Light_4a8d80
{
    float f0;
    float f4;
    float color[3];
    char pad14[0x44 - 0x14];
    Vec3_404d10 dir;
    char pad50[0x6c - 0x50];
    float extra[6];
    char pad84[0xa0 - 0x84];
};

struct Sky_414050
{
    unsigned int flags;
    char pad4[0x9c - 4];
    int tex;
};

extern Light_4a8d80 g_899c38;
extern float g_8a8bd8;
extern float g_8a8bd4;
extern float g_8a8bdc;
extern float g_8a8be0;
extern float g_8a8bec;
extern float g_8a8bf0;
extern Vec3_404d10 g_624bec;
extern Sky_414050 *g_79f5ec_x;
extern Mat16_r1 g_95dba0;
extern int g_897d30[12];
void FUN_410740();
void FUN_4107a0(Light_4a8d80 *l);
void FUN_44cd30(int);
void FUN_405830(int);
void FUN_404540();
void FUN_451c20();
void FUN_4056d0(int a, int b, int c, int d);
Mat16_r1 *__stdcall FUN_4393a6(Mat16_r1 *out, float yaw, float pitch, float roll);
Mat16_r1 *__stdcall FUN_4393ca(Mat16_r1 *out, float sx, float sy, float sz);

void FUN_414050()
{
    Mat16_r1 m;
    float v[4];
    if (++g_89b568_x < g_89b56c_x)
    {
        g_89b564_x[1] = g_89b564_x[0];
        g_89b564_x++;
    }
    g_89bd60_device->Clear(0, 0, 7, ((int)(255.0f * g_8a8bd8) << 24) | 0x808080, 1.0f, 0);
    Light_4a8d80 l = g_899c38;
    l.color[0] *= g_8a8bd4;
    l.color[1] *= g_8a8bd4;
    l.color[2] *= g_8a8bd4;
    l.extra[0] *= g_8a8bd4;
    l.extra[1] *= g_8a8bd4;
    l.extra[2] *= g_8a8bd4;
    l.extra[3] *= g_8a8bd4;
    l.extra[4] *= g_8a8bd4;
    l.extra[5] *= g_8a8bd4;
    FUN_410740();
    FUN_4107a0(&l);
    g_897d30[0] = 1;
    g_897d30[4] = 1;
    g_897d30[5] = 7;
    g_897d30[1] = 0;
    g_897d30[2] = 0;
    g_897d30[3] = 0x80;
    g_897d30[6] = 1;
    g_897d30[10] = 0;
    g_897d30[11] = 7;
    g_897d30[7] = 1;
    g_897d30[8] = 0;
    g_897d30[9] = 8;
    FUN_44cd30(0);
    FUN_405830(0);
    FUN_4107a0(&g_899c38);
    FUN_404540();
    v[2] = g_8a8bdc;
    v[1] = g_8a8bdc;
    v[0] = g_8a8bdc;
    v[3] = g_8a8be0;
    g_89bd60_device->SetVertexShaderConstantF(0xa, v, 1);
    FUN_451c20();
    Sky_414050 *sky = g_79f5ec_x;
    if (sky->flags & 2)
    {
        if (++g_89b568_x < g_89b56c_x)
        {
            g_89b564_x++;
            *g_89b564_x = g_95dba0;
        }
        Mat16_r1 *top = g_89b564_x;
        top->m[0] = top->m[5] = top->m[10] = 1.0f;
        top->m[8] = top->m[9] = top->m[4] = top->m[6] = top->m[1] = top->m[2] = 0.0f;
        FUN_40a6d0(&g_624bec, &l.dir);
        FUN_4393a6(&m, 0.0f, 0.0f, -g_8a8bec);
        FUN_439394(g_89b564_x, &m, g_89b564_x);
        FUN_4393ca(&m, g_8a8bf0, g_8a8bf0, g_8a8bf0);
        FUN_439394(g_89b564_x, &m, g_89b564_x);
        FUN_4056d0(0x57000f, sky->tex, 0, -1);
        if (--g_89b568_x >= 0)
            g_89b564_x--;
    }
    if (--g_89b568_x >= 0)
        g_89b564_x--;
}
KEEP_FUNCTION(FUN_414050)

struct Surface_414340
{
    virtual int __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Cube_414340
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
    virtual int __stdcall GetCubeMapSurface(int face, unsigned int level, Surface_414340 **out);
};

struct Car_414340
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x5c - 8];
    int f5c;
    char pad60[0xb0 - 0x60];
    MatBase_r1 mat;
};

struct Cam_414340
{
    char pad0[0xa0];
    float fov;
    char pada4[0xb8 - 0xa4];
    float aspect;
    float zn;
    float zf;
    int a;
    int b;
};

extern unsigned char g_79fb50_x;
extern Cam_414340 *g_79f574_x;
extern Car_414340 *g_799d18_c414340;
extern Cube_414340 *g_8a89f4;
extern Vec3_404d10 g_8a8a44;
extern MatBase_r1 g_8a8a50[6];
extern Surface_414340 *g_8a89f8;
extern Surface_414340 *g_8a89fc;
extern Surface_414340 *g_8a8a00;
extern unsigned int g_8a89f0;
extern float g_8a8bf8;
extern float g_8a8bf4;
extern int g_8a8bd0;
extern MatBase_r1 g_95d8a0_x;
extern MatBase_r1 g_95d9e0_x;
char FUN_44b7b0(int);
void FUN_409ea0(int i);
Vec3_404d10 *__stdcall FUN_43939a(Vec3_404d10 *out, const Vec3_404d10 *v, const MatBase_r1 *m);
void FUN_404310(MatBase_r1 *m, float fov, float aspect, float zn, float zf, int a, int b);
float FUN_449df0();
void FUN_413fc0();

// NONMATCHING: first pass
void FUN_414340()
{
    Mat16_r1 rot;
    Vec3_404d10 pos;
    if ((g_79fb50_x & 3) != 2)
        return;
    Cam_414340 *cam = g_79f574_x;
    Car_414340 *car = g_799d18_c414340;
    if (FUN_44b7b0(0) && car->f5c != 0)
        return;
    Cube_414340 *cube = g_8a89f4;
    FUN_409ea0(1);
    FUN_409ea0(0);
    if (++g_89b568_x < g_89b56c_x)
    {
        g_89b564_x[1] = g_89b564_x[0];
        g_89b564_x++;
    }
    *(MatBase_r1 *)g_89b564_x = car->mat;
    FUN_43939a(&pos, &g_8a8a44, g_89b564_x);
    FUN_404310(g_89b564_x, 1.5707964f, 1.0f, 0.1f, 2000.0f, 0, 0);
    g_95d8a0_x = *g_89b564_x;
    if ((g_79fb50_x & 3) == 2)
    {
        g_89bd60_device->GetRenderTarget(0, (void **)&g_8a89f8);
        g_89bd60_device->GetDepthStencilSurface((void **)&g_8a89fc);
        g_8a89f0 |= 2;
    }
    int faces;
    if ((car->flags & 0xc000) == 0x8000)
        faces = 3;
    else
        faces = g_8a8bf8 < 1.4f ? 3 : 2;
    int face = g_8a8bd0;
    for (int k = faces; k > 0; k--)
    {
        *(MatBase_r1 *)g_89b564_x = g_8a8a50[face];
        FUN_4393a6(&rot, -pos.x, -pos.y, -pos.z);
        FUN_439394(g_89b564_x, &rot, g_89b564_x);
        g_95d860_x[0] = *g_89b564_x;
        FUN_410ff0(g_89b564_x->m);
        Mat16_r1 *top = g_89b564_x;
        top->m[0] = top->m[5] = top->m[10] = top->m[15] = 1.0f;
        top->m[1] = top->m[2] = top->m[3] = top->m[4] = top->m[6] = top->m[7] = top->m[8] = top->m[9] = top->m[11] = top->m[12] = top->m[13] = top->m[14] = 0.0f;
        g_95d9e0_x = *top;
        FUN_411060((const D3DXMATRIX *)top);
        Surface_414340 *surf = 0;
        if ((g_79fb50_x & 3) == 2)
        {
            cube->GetCubeMapSurface(face, 0, &surf);
            g_89bd60_device->SetDepthStencilSurface(g_8a8a00);
            g_89bd60_device->SetRenderTarget(0, surf);
            if (surf)
                surf->Release();
        }
        float t0 = FUN_449df0();
        FUN_414050();
        g_8a8bf4 += FUN_449df0() - t0;
        if (++face >= 6)
        {
            face = 0;
            g_8a8bf8 = g_8a8bf4;
            g_8a8bf4 = 0.0f;
        }
    }
    g_8a8bd0 = face;
    FUN_413fc0();
    FUN_404310(g_89b564_x, cam->fov, cam->aspect, cam->zn, cam->zf, cam->a, cam->b);
    g_95d8a0_x = *g_89b564_x;
    if (--g_89b568_x >= 0)
        g_89b564_x--;
    if (--g_89b568_x >= 0)
    {
        g_89b564_x--;
        g_95d860_x[0] = *g_89b564_x;
        FUN_410ff0(g_89b564_x->m);
        *g_89b564_x = g_89b564_x[1];
    }
    if (--g_89b568_x >= 0)
    {
        g_89b564_x--;
        g_95d8a0_x = *g_89b564_x;
        *g_89b564_x = g_89b564_x[1];
    }
}
KEEP_FUNCTION(FUN_414340)

struct Mtl_408f90
{
    char pad0[0x54];
    int tex;
};

struct Set_408f90
{
    char pad0[0x24];
    void ***textures;
};

extern unsigned long g_89a54c_x;
extern unsigned int g_89a530;
extern unsigned long g_61e784[];
extern unsigned long g_61e7b0[];
extern void *g_89a51c_x;
extern void *g_89a548;
extern unsigned long g_89a52c;
extern int g_89a4fc_x;
extern int g_89a500;
extern int g_89a504;
extern int g_89a508;
extern int g_89a534;
extern int g_89bc20;
extern int g_95ded8;
extern MatBase_r1 g_95bf98;
extern MatBase_r1 g_95d920_x;
extern float g_8a8a04[];
unsigned long FUN_408960(unsigned long sampler, unsigned long type, unsigned long value);

inline void SetRS_r1(unsigned long state, unsigned long value)
{
    unsigned long v;
    g_89bd60_device->GetRenderState(state, &v);
    if (value != v)
        g_89bd60_device->SetRenderState(state, value);
}

// NONMATCHING: first pass
void FUN_408f90(int a, int b, int c, int d, int e)
{
    unsigned int mask = a;
    unsigned int st = b;
    unsigned int lo = mask & 0xff;
    unsigned int hi = mask;
    if (lo)
    {
        unsigned int f = st & 0xff;
        hi = mask & 0xffffff00;
        if (lo & 1)
            SetRS_r1(0x1d, f & 1);
        if (lo & 2)
            SetRS_r1(0x16, (f & 2) ? 1 : (e != 0) + 2);
        if (lo & 8)
        {
            float bias;
            if (f & 8)
                bias = -((float)((st >> 23) & 0xf) * 1.3333333e-06f);
            else
                bias = 0.0f;
            SetRS_r1(0xc3, *(unsigned long *)&bias);
        }
        if (lo & 0x10)
            SetRS_r1(0x1c, (f & 0x10) ? 0 : g_89a54c_x);
    }
    if (!hi)
        return;
    if (hi & 0xf00)
        SetRS_r1(0x13, g_61e784[(st >> 8) & 0xf]);
    if (hi & 0xf000)
        SetRS_r1(0x14, g_61e784[(st >> 12) & 0xf]);
    if (hi & 0x70000)
        SetRS_r1(0xab, g_61e7b0[(st >> 16) & 7]);
    if (hi & 0x780000)
    {
        switch ((g_89a530 >> 19) & 0xf)
        {
        case 5:
            FUN_411230(0, 1);
            g_89bd60_device->SetTexture(3, g_89a51c_x);
            FUN_408960(3, 1, g_89a52c);
            FUN_408960(3, 2, g_89a52c);
            FUN_408960(3, 5, 2);
            g_89a4fc_x = -2;
            g_89a500 = -2;
            g_89a508 = -2;
            break;
        case 4:
            g_89bd60_device->SetTexture(3, g_89a51c_x);
            FUN_408960(3, 1, g_89a52c);
            FUN_408960(3, 2, g_89a52c);
            g_89a504 = -2;
            g_89a4fc_x = -2;
            g_89a500 = -2;
            g_89a508 = -2;
            break;
        }
        unsigned int mode = (st >> 19) & 0xf;
        switch (mode)
        {
        case 5:
            g_95d920_x = g_95bf98;
            g_89bc20 = 5;
            g_95ded8 = 0x30000;
            FUN_411230(3, 1);
            g_89bd60_device->SetTexture(3, ((Set_408f90 *)c)->textures[0][((Mtl_408f90 *)d)->tex]);
            FUN_408960(3, 1, 3);
            FUN_408960(3, 2, 3);
            FUN_408960(3, 6, 2);
            FUN_408960(3, 5, 2);
            g_89a500 = -1;
            g_89a508 = 0x7fffffff;
            break;
        case 4:
            g_89bc20 = 4;
            g_89bd60_device->SetTexture(2, g_89a548);
            g_89bd60_device->SetTexture(3, g_89a548);
            FUN_408960(2, 1, 3);
            FUN_408960(2, 2, 3);
            FUN_408960(3, 1, 3);
            FUN_408960(3, 2, 3);
            g_89a504 = -1;
            g_89a534 = -2;
            g_89a508 = 0x7fffffff;
            break;
        default:
            g_89bc20 = mode;
            break;
        }
    }
    if (hi & 0x18000000)
        g_89bd60_device->SetVertexShaderConstantF(9, &g_8a8a04[((st >> 27) & 3) * 4], 1);
}
KEEP_FUNCTION(FUN_408f90)

struct Extra_409430
{
    char pad0[0xc];
    unsigned long bump;
};

extern int g_61e750[];
extern MatBase_r1 g_61e710;
extern char g_95af0a;
extern char g_95af0b;
void FUN_40b800(int mode, int s);
void FUN_40b710(int s, int a, int b);
void FUN_40b760(int i, int a, int b);
void FUN_40b7b0(int stage, int op, int arg);
unsigned long FUN_408920(unsigned long stage, unsigned long type, unsigned long value);

// NONMATCHING: first pass
void FUN_409430(int a, int s, int v_, int w)
{
    unsigned int mask = a;
    unsigned int v = v_;
    unsigned int uv = v;
    unsigned int lo = mask & 0x3ff;
    unsigned int bits = mask;
    unsigned int hi = mask;
    Stage_40b4b0 *st = &g_89b638_x[s];
    if (lo)
    {
        unsigned int nv = v & 0x3ff;
        bits = ~nv & lo;
        hi = mask & 0xfffffc00;
        if (bits & 0x20)
        {
            FUN_40b800(g_61e750[(v >> 21) & 0x1f], s);
            if (g_89bd30_x[s] != 4)
            {
                g_89bd30_x[s] = 4;
                st->ops[0].alpha2 = 0xc0;
                g_89bc00_x = 1;
                st->ops[0].color2 = (((s != 0) * 8 + 4) << 16) | ((s + 8) << 24) | 0x10101010;
                st->count2 = 1;
            }
        }
        if (bits & 1)
            FUN_40b800(g_61e750[(v >> 21) & 0x1f], s);
        if (bits & 0x8e)
        {
            FUN_40b800(g_61e750[(v >> 21) & 0x1f], s);
            if (g_89bd30_x[s] != 4)
            {
                g_89bd30_x[s] = 4;
                st->ops[0].alpha2 = 0xc0;
                g_89bc00_x = 1;
                st->ops[0].color2 = (((s != 0) * 8 + 4) << 16) | ((s + 8) << 24) | 0x10101010;
                st->count2 = 1;
            }
            g_95ded4_x[s] = 0;
            FUN_411230(0, s);
        }
        if (nv & 4)
        {
            FUN_410f90((const D3DXMATRIX *)&g_61e710, s + 2);
            g_95ded4_x[s] = 0x10000;
            FUN_411230(2, s);
            FUN_40b800(0xd, s);
            if (g_89bd30_x[s] != 3)
            {
                st->ops[0].alpha2 = 0xc0;
                g_89bd30_x[s] = 3;
                g_89bc00_x = 1;
                st->ops[0].color2 = (((s != 0) * 8 + 4) << 24) | 0x10301010;
                st->count2 = 1;
            }
        }
        if (nv & 8)
        {
            FUN_410f90((const D3DXMATRIX *)&g_95bf98, s + 2);
            g_95ded4_x[s] = 0x30000;
            FUN_411230(3, s);
            FUN_40b800(0xd, s);
            if (g_89bd30_x[s] != 3)
            {
                st->ops[0].alpha2 = 0xc0;
                g_89bd30_x[s] = 3;
                g_89bc00_x = 1;
                st->ops[0].color2 = (((s != 0) * 8 + 4) << 24) | 0x10301010;
                st->count2 = 1;
            }
        }
        if (nv & 0x80)
        {
            FUN_410f90((const D3DXMATRIX *)&g_95bf98, s + 2);
            g_95ded4_x[s] = 0x30000;
            FUN_411230(3, s);
            FUN_40b710(s, (s + 8) | 0x15203510, 0xd00);
            int n = st->count++;
            Op_40b4b0 *op = &st->ops[n];
            g_89bc00_x = 1;
            g_89b5e4_x[s] = 0x1b;
            op->alpha = 0xc00;
            op->color = (((s != 0) * 8 + 4) << 8) | ((s + 8) << 24) | 0xd0020;
            if (s > 0)
            {
                FUN_40b760(s, 0x5080000, 0x50);
                FUN_40b760(s, 0x5380000, 0x20050);
                FUN_40b7b0(s, 0x14301010, 0xc0);
            }
            else
            {
                FUN_40b760(s, 0, 0x50);
                if (g_89bd30_x[s] != 3)
                {
                    st->ops[0].alpha2 = 0xc0;
                    g_89bd30_x[s] = 3;
                    g_89bc00_x = 1;
                    st->ops[0].color2 = (((s != 0) * 8 + 4) << 24) | 0x10301010;
                    st->count2 = 1;
                }
            }
        }
        if (nv & 2)
        {
            FUN_410f90((const D3DXMATRIX *)&g_95bf98, s + 2);
            g_95ded4_x[s] = 0x30000;
            FUN_411230(3, s);
            int x = (s != 0) * 8 + 4;
            FUN_40b710(s, ((((x << 16) | x | 0x2010)) << 8) | (s + 8), 0xc00);
            if (g_89bd30_x[s] != 2)
            {
                g_89bd30_x[s] = 2;
                st->ops[0].color2 = ((s + 8) << 24) | 0x10301010;
                st->ops[0].alpha2 = 0xc0;
                g_89bc00_x = 1;
                st->count2 = 1;
            }
        }
        if (nv & 1)
        {
            FUN_40b710(s, ((s + 8) << 24) | 0x50000, 0x50);
            if (g_89bd30_x[s] != 4)
            {
                st->ops[0].alpha2 = 0xc0;
                g_89bd30_x[s] = 4;
                g_89bc00_x = 1;
                st->ops[0].color2 = (((s != 0) * 8 + 4) << 16) | ((s + 8) << 24) | 0x10101010;
                st->count2 = 1;
            }
        }
        if ((nv & 0x20) && w)
        {
            unsigned long t = ((Extra_409430 *)w)->bump;
            FUN_408920(s, 7, t);
            FUN_408920(s, 8, 0);
            FUN_408920(s, 9, 0);
            FUN_408920(s, 0xa, t);
        }
        bits = hi;
    }
    if (!bits)
        return;
    if ((bits & 0x3e00000) && !(v & 0xaf))
    {
        FUN_40b800(g_61e750[(v >> 21) & 0x1f], s);
        if (g_89bd30_x[s] != 4)
        {
            g_89bd30_x[s] = 4;
            st->ops[0].alpha2 = 0xc0;
            g_89bc00_x = 1;
            st->ops[0].color2 = (((s != 0) * 8 + 4) << 16) | ((s + 8) << 24) | 0x10101010;
            st->count2 = 1;
        }
    }
    if (bits & 0x1c00)
    {
        if ((uv & 0x1c00) == 0x1400)
            uv = (uv & 0xffffebff) | 0x800;
        SetSampler_r1(s, 1, (uv >> 10) & 7);
    }
    if (bits & 0xe000)
    {
        if ((uv & 0xe000) == 0xa000)
            uv = (uv & 0xffff5fff) | 0x4000;
        SetSampler_r1(s, 2, (uv >> 13) & 7);
    }
    if (bits & 0x70000)
    {
        unsigned int f = (uv >> 16) & 7;
        if (f >= 3)
        {
            FUN_408960(s, 5, g_95af0b ? 3 : 2);
            FUN_408960(s, 6, g_95af0a ? 3 : 2);
        }
        else
        {
            FUN_408960(s, 5, f);
            FUN_408960(s, 6, f);
        }
    }
    if (bits & 0x180000)
    {
        if ((uv & 0x180000) > 0x100000)
            uv = (uv & 0xffefffff) | 0x80000;
        SetSampler_r1(s, 7, (uv >> 19) & 3);
    }
    if ((bits & 0xf0000000) && !(uv & 0x8e))
        g_95ded4_x[s] = 0;
}
KEEP_FUNCTION(FUN_409430)

struct Flare_40cbc0
{
    char pad0[0xc];
    float scale;
    short blink;
    short hold;
};

struct Cam_40cbc0
{
    char pad0[0xa0];
    float fov;
    char pada4[0xb0 - 0xa4];
    float sw;
    float sh;
    char padb8[0xd4 - 0xb8];
    Vec3_404d10 pos0;
    char pade0[0xf8 - 0xe0];
    Vec3_404d10 eye;
    Vec3_404d10 at;
    char pad110[0x140 - 0x110];
    MatBase_r1 view;
    char pad180[0x1c0 - 0x180];
    MatBase_r1 proj;
    char pad200[0x358 - 0x200];
    float zoom;
    float zoom0;
    char pad360[0x3a8 - 0x360];
    Vec3_404d10 pos1;
};

struct Query_40cbc0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual int __stdcall Issue(int flags);
    virtual int __stdcall GetData(void *data, int size, int flags);
};

extern Cam_40cbc0 *g_79f574_c40cbc0;
extern float g_899c70;
extern float g_899c74;
extern float g_899c78;
extern float g_89bd48;
extern float g_89bd4c;
extern float g_89bd50;
extern float g_899ccc;
extern float g_899cd0;
extern float g_899cd4;
extern float g_899cc4;
extern Vec3_404d10 g_899c7c_v;
extern float g_899c10[3];
extern float g_899d50[3];
extern float g_740c94;
extern float g_740c98;
extern Query_40cbc0 *g_89f680_c;
extern unsigned int g_89f684;
extern unsigned int g_73e2ac;
extern char g_73e2b0;
extern float g_95aef8;
extern int g_8999b0_c40cbc0;
extern int g_897d30[12];
int FUN_450380_s(int);
int FUN_44dc50_s(int);
float FUN_449390_s(float);
void FUN_44a480_s(const Vec3_404d10 *d, float *yaw, float *pitch);
void FUN_44a690_s(int, float *off);
void FUN_44a430_s(float yaw, float pitch, Vec3_404d10 *out);
float FUN_4493e0_s();
void FUN_449940_s(float sx, float sy, const Vec3_404d10 *p, Vec3_404d10 *out);
char FUN_43f9c0_s();
void FUN_40efa0_s(Vec3_404d10 *out, const Vec3_404d10 *a, const Vec3_404d10 *b);
void FUN_409f90_s(const MatBase_r1 *m);
void FUN_409ef0_s();
void FUN_40a2d0_s(const Vec3_404d10 *v);
void FUN_40a360_s(float x, float y, float z);
void FUN_40a010_s();
void FUN_406810_s();
void FUN_406870_s();
Vec3_404d10 *FUN_40f050_s(Vec3_404d10 *out, const Vec3_404d10 *in, float s);
float FUN_40f0e0_s(const Vec3_404d10 *v);
void FUN_4113e0_s(int id, int a);
void FUN_4052c0_s();
void FUN_404540_s();
void FUN_40c9a0_s(int id, float x, float y, float a);
void FUN_410740();
extern Light_4a8d80 g_899cd8;
extern float g_89bd44;
void FUN_410710(const int *v);
void FUN_40c980(int id, float scale);
void FUN_411420_s();

// NONMATCHING: the EXE takes the flare in eax (its caller 40be70 is built with /arch:SSE here) and keeps the blended sun x in a register (0.76)
void FUN_40cbc0(void *p)
{
    Flare_40cbc0 *fl = (Flare_40cbc0 *)p;
    Vec3_404d10 d;
    float yaw;
    float pitch;
    float off[2];
    int mode = FUN_44dc50_s(FUN_450380_s(8));
    Cam_40cbc0 *cam = g_79f574_c40cbc0;
    g_89bd44 = fl->scale;
    if (FUN_449390_s(cam->zoom - cam->zoom0) > 1.1920929e-07f || FUN_449390_s(g_899c70 - g_89bd48) > 1.1920929e-07f || FUN_449390_s(g_899c74 - g_89bd4c) > 1.1920929e-07f || FUN_449390_s(g_899c78 - g_89bd50) > 1.1920929e-07f || FUN_449390_s(g_899ccc) > 1.1920929e-07f || FUN_449390_s(g_899cd0) > 1.1920929e-07f || FUN_449390_s(g_899cd4) > 1.1920929e-07f)
    {
        d = g_899c7c_v;
        FUN_44a480_s(&d, &yaw, &pitch);
        if (mode >= 0xf)
        {
            FUN_44a690_s(0, off);
            yaw += off[0];
            pitch += off[1];
        }
        else
            yaw *= cam->zoom;
        FUN_44a430_s(yaw, pitch, &d);
        g_899ccc = -(g_899cc4 * d.x);
        g_899cd0 = -(g_899cc4 * d.y);
        g_899cd4 = -(g_899cc4 * d.z);
    }
    g_89bd50 = g_899c78;
    g_89bd48 = g_899c70;
    g_89bd4c = g_899c74;
    float t = FUN_4493e0_s();
    float u = 1.0f - t;
    float glow = 0.65f;
    Vec3_404d10 a;
    Vec3_404d10 b;
    a.x = t * cam->pos0.x;
    a.y = t * cam->pos0.y;
    a.z = t * cam->pos0.z;
    b.x = u * cam->pos1.x;
    b.y = u * cam->pos1.y;
    b.z = u * cam->pos1.z;
    Vec3_404d10 q;
    q.z = b.z + a.z;
    q.x = b.x + a.x;
    q.y = b.y + a.y;
    Vec3_404d10 sun;
    sun.z = g_899cd4 + q.z;
    sun.x = g_899ccc + q.x;
    sun.y = g_899cd0 + q.y;
    float fovk = cam->fov * 57.29578f * 0.01f;
    float fov2 = fovk * 0.13f;
    if (++g_89b568_x < g_89b56c_x)
    {
        g_89b564_x++;
        *(MatBase_r1 *)g_89b564_x = cam->view;
    }
    Vec3_404d10 v;
    FUN_43939a(&v, &sun, g_89b564_x);
    if (fl->hold > 0 && !FUN_43f9c0_s())
        fl->hold--;
    if (v.z < 0.0f)
    {
        Vec3_404d10 scr;
        if (++g_89b568_x < g_89b56c_x)
        {
            g_89b564_x++;
            *(MatBase_r1 *)g_89b564_x = cam->view;
        }
        FUN_449940_s(cam->sw, cam->sh, &sun, &scr);
        if (--g_89b568_x >= 0)
            g_89b564_x--;
        scr.x /= g_740c94;
        scr.y /= g_740c98;
        if (scr.x > -470.0f && scr.x < 470.0f && scr.y > -440.0f && scr.y < 440.0f)
        {
            float c[4];
            c[0] = g_899c10[0];
            c[1] = g_899c10[1];
            c[2] = g_899c10[2];
            c[3] = 1.0f;
            FUN_410710((const int *)c);
            FUN_410740();
            FUN_4107a0(&g_899cd8);
            Vec3_404d10 w;
            Vec3_404d10 r;
            FUN_40efa0_s(&w, &cam->at, &cam->eye);
            FUN_40efa0_s(&r, &sun, &cam->eye);
            Vec3_404d10 z;
            z.z = -0.2f;
            z.x = 0.0f;
            z.y = 0.0f;
            float k = 0.99f;
            float dist = 1300.0f;
            if (mode != 0x17)
                dist = 2500.0f;
            if (scr.x < -100.0f)
                k = (scr.x + 470.0f) * 0.0027027028f;
            else if (scr.x > 100.0f)
                k = (470.0f - scr.x) * 0.0027027028f;
            if (scr.y < -100.0f)
                k = (scr.y + 520.0f) * k * 0.0029411765f;
            else if (scr.y > 100.0f)
                k = (520.0f - scr.y) * k * 0.0029411765f;
            float kpre = k;
            if (fl->blink > 0)
            {
                if (!FUN_43f9c0_s())
                    fl->blink--;
                if (fl->blink & 1)
                {
                    glow = 0.0f;
                    k = 0.0f;
                }
            }
            glow = k * glow;
            FUN_4393e8(&w, &w);
            FUN_4393e8(&r, &r);
            float dot = w.x * r.x + w.y * r.y + w.z * r.z;
            unsigned int cnt = 0;
            if (g_89f680_c->GetData(&cnt, 4, 0) == 1)
                cnt = g_89f684;
            else
                g_89f684 = cnt;
            g_95aef8 = (float)cnt / (float)g_73e2ac;
            if (g_95aef8 > 0.22f)
            {
                if (g_73e2b0)
                {
                    g_73e2b0 = 0;
                    g_95aef8 = 0.22f;
                }
                else
                {
                    unsigned int e = (int)((g_95aef8 - 0.22f) * 5000.0f);
                    if (e > 10000)
                        g_73e2ac += 10000;
                    else if (e > 500)
                        g_73e2ac += e;
                    else
                        g_73e2ac += 500;
                    g_95aef8 = 0.22f;
                }
            }
            else if (g_95aef8 < 0.0f)
                g_95aef8 = 0.0f;
            float inv = 1.0f / v.z;
            Vec3_404d10 p1;
            Vec3_404d10 p2;
            p1.z = -1.0f;
            p2.z = -1.0f;
            p1.x = p2.x = v.x * inv * -1.0f;
            p1.y = p2.y = v.y * inv * -1.0f;
            Vec3_404d10 x;
            FUN_40efa0_s(&x, &z, &p2);
            FUN_409f90_s(&cam->proj);
            if (scr.y > 0.0f)
            {
                g_897d30[9] = 2;
                g_897d30[6] = 1;
                g_897d30[10] = 0;
                g_897d30[11] = 7;
                g_897d30[7] = 1;
                g_897d30[8] = 0;
                FUN_409ef0_s();
                FUN_40a2d0_s(&p1);
                float s = g_95aef8 * 0.1f;
                FUN_40a360_s(s, s, s);
                FUN_406810_s();
                FUN_40c980(0x570002, g_95aef8);
                FUN_406870_s();
                FUN_40a010_s();
                g_8999b0_c40cbc0 = 0;
                FUN_409ef0_s();
                FUN_40f050_s(&p2, &p2, dist);
                FUN_40a2d0_s(&p2);
                float s2 = dist * fov2;
                FUN_40a360_s(s2, s2, s2);
                FUN_409ef0_s();
                FUN_40a360_s(0.25f, 0.25f, 0.25f);
                FUN_4113e0_s(0x570010, 0);
                FUN_40a010_s();
                FUN_411420_s();
                FUN_40c980(0x570010, 1.0f);
                FUN_40c980(0x57000f, 1.0f);
                FUN_40a010_s();
                FUN_4052c0_s();
            }
            FUN_406810_s();
            g_897d30[9] = 4;
            g_897d30[6] = 1;
            g_897d30[10] = 0;
            g_897d30[11] = 7;
            g_897d30[7] = 1;
            g_897d30[8] = 0;
            FUN_40a2d0_s(&z);
            FUN_409ef0_s();
            float s3 = k * 0.1f;
            FUN_40a360_s(s3, s3, s3);
            FUN_40c980(0x570006, k * g_95aef8);
            FUN_40a010_s();
            FUN_40cae0((const Cam_40cae0 *)&x);
            float len = FUN_40f0e0_s(&x);
            float sz;
            if (mode == 0x1a || mode == 0x19 || mode == 0x14)
                sz = kpre > 0.999f ? 0.999f : kpre;
            else
            {
                sz = kpre < 0.4f ? kpre : 0.4f;
                if (dot > 0.92f && sz != 0.0f)
                    sz += (dot - 0.92f) * 6.8f;
                if (sz > 0.999f)
                    sz = 0.999f;
            }
            float L = len * dot * 0.4f;
            float F = fovk * 0.4f;
            glow *= g_95aef8;
            float K = k * g_95aef8;
            float S = sz * g_95aef8;
            FUN_40c9a0_s(0x57000e, L * -1.7f, F * 0.18f, glow);
            float f15 = F * 0.15f;
            FUN_40c9a0_s(0x570003, L * -0.52f, f15, glow);
            FUN_40c9a0_s(0x570004, L * -0.47f, f15, glow);
            FUN_40c9a0_s(0x570005, L * -0.15f, f15, glow);
            FUN_40c9a0_s(0x570007, L * 0.12f, F * 0.1f, K);
            FUN_40c9a0_s(0x570008, L * 0.16f, F * 0.09f, glow);
            FUN_40c9a0_s(0x57000a, L * 0.17f, F * 0.06f, glow);
            FUN_40c9a0_s(0x570009, L * 0.18f, F * 0.11f, glow);
            FUN_40c9a0_s(0x57000b, L * 0.21f, F * 0.12f, glow);
            FUN_40c9a0_s(0x57000c, L * 0.27f, F * 0.05f, glow);
            FUN_40c9a0_s(0x57000d, L * 0.3f, F * 0.03f, glow);
            FUN_4052c0_s();
            FUN_40c9a0_s(0x570008, -0.003f, 1.5f, S);
            FUN_404540_s();
            FUN_406870_s();
            FUN_40a010_s();
            c[0] = g_899d50[0];
            c[1] = g_899d50[1];
            c[2] = g_899d50[2];
            c[3] = 1.0f;
            FUN_410710((const int *)c);
            FUN_410740();
            FUN_4107a0(&g_899cd8);
        }
        else
            fl->blink = 0;
    }
    if (--g_89b568_x >= 0)
        g_89b564_x--;
}

struct Light_m3gz
{
    float dist;
    float scale;
    float h;
    float w;
    float zn;
    float zf;
    Vec3_404d10 pos;
    unsigned short ax;
    unsigned short ay;
    unsigned short az;
    char pad2a[0x2c - 0x2a];
};

extern float g_899c7c_f;
extern float g_899c80;
extern float g_899c84;
extern float g_95afdc;
extern Mat16_r1 g_95d860_x[];
extern MatBase_r1 g_95d8a0_x;
void FUN_409f30();
float __fastcall FUN_4493a0(int v);
float FUN_449390(float);
void FUN_44a480(const Vec3_404d10 *d, float *yaw, float *pitch);
Mat16_r1 *__stdcall FUN_4393ac(Mat16_r1 *out, float l, float r, float b, float t, float zn, float zf);
Mat16_r1 *__stdcall FUN_4393be(Mat16_r1 *out, float angle);
Mat16_r1 *__stdcall FUN_4393dc(Mat16_r1 *out, float angle);
Mat16_r1 *__stdcall FUN_4393c4(Mat16_r1 *out, const Vec3_404d10 *eye, const Vec3_404d10 *at, const Vec3_404d10 *up);

// NONMATCHING: stack slots of the vectors and angle temporaries differ (0.90)
void FUN_422ac0(int arg, Light_m3gz *l)
{
    Vec3_404d10 tgt;
    Vec3_404d10 at;
    Vec3_404d10 eye;
    Vec3_404d10 up;
    float yaw;
    float pitch;
    Mat16_r1 m;
    Mat16_r1 base;
    Mat16_r1 view;
    at.z = 0.0f;
    at.x = 0.0f;
    at.y = 0.0f;
    eye.x = -(g_899c7c_f * l->scale);
    tgt.x = 0.0f;
    tgt.y = 0.0f;
    tgt.z = l->dist;
    up.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    eye.y = -(g_899c80 * l->scale);
    eye.z = -(g_899c84 * l->scale);
    FUN_409f30();
    FUN_4393ac(g_89b564_x, -l->w, l->w, l->h, -l->h, l->zn, l->zf);
    FUN_44a480((const Vec3_404d10 *)&g_899c7c_f, &yaw, &pitch);
    float ayaw = FUN_449390(yaw * 57.29578f);
    float pd = pitch * 57.29578f;
    float md = FUN_449390((float)fmod((double)pd, 45.0));
    float sel;
    if ((int)(FUN_449390(pd) * 0.022222223f) % 2 == 1)
        sel = 45.0f - md;
    else
        sel = md;
    float h = sel * (1.0f - log10(ayaw * 0.1f + 1.0f));
    if (pitch >= 1.5707964f || (pitch < 0.0f && pitch >= -1.5707964f))
        g_95afdc = pitch * 57.29578f - h;
    else
        g_95afdc = pitch * 57.29578f + h;
    g_95afdc = g_95afdc - FUN_4493a0(l->ay) * 0.0054931641f;
    FUN_4393b8(&m, g_95afdc * 0.017453292f);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    g_95d8a0_x = *g_89b564_x;
    base = *g_89b564_x;
    Identity_r1(g_89b564_x);
    FUN_4393a6(&m, l->pos.x, l->pos.y, l->pos.z);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    FUN_409f30();
    float a = FUN_4493a0(l->ay) * 9.58738e-05f;
    FUN_4393dc(&m, a);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    a = FUN_4493a0(l->ax) * 9.58738e-05f;
    FUN_4393be(&m, a);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    a = FUN_4493a0(l->az) * 9.58738e-05f;
    FUN_4393b8(&m, a);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    FUN_43939a(&tgt, &tgt, g_89b564_x);
    if (--g_89b568_x >= 0)
        g_89b564_x--;
    FUN_4393a6(&m, tgt.x, tgt.y, tgt.z);
    FUN_439394(g_89b564_x, &m, g_89b564_x);
    FUN_43939a(&eye, &eye, g_89b564_x);
    FUN_43939a(&at, &at, g_89b564_x);
    FUN_4393c4(g_89b564_x, &eye, &at, &up);
    g_95d860_x[0] = *g_89b564_x;
    FUN_410ff0((const float *)g_89b564_x);
    view = *g_89b564_x;
    Identity_r1(g_89b564_x);
    FUN_439394(g_89b564_x, &base, g_89b564_x);
    FUN_439394(g_89b564_x, &view, g_89b564_x);
    if (arg)
        *(MatBase_r1 *)arg = *g_89b564_x;
    if (--g_89b568_x >= 0)
        g_89b564_x--;
}

struct Shadow_m3gz
{
    char pad0[4];
    int frame;
    int frames;
    void *edges;
    char *out;
    void *ranges;
    int count;
    void *model;
};

inline void SetTSS_r1(unsigned long s, unsigned long type, unsigned long value)
{
    unsigned long v;
    g_89bd60_device->GetTextureStageState(s, type, &v);
    if (value != v)
        g_89bd60_device->SetTextureStageState(s, type, value);
}

extern void *g_955a40;
extern int g_89ede0;
extern int g_89ede8;
void FUN_408880();

int FUN_421a90(Shadow_m3gz *sh)
{
    if (sh->count <= 0)
        return 0;
    FUN_408880();
    SetRS_r1(0xe, 0);
    SetRS_r1(0x34, 1);
    SetRS_r1(9, 1);
    SetRS_r1(0x38, 8);
    SetRS_r1(0x36, 1);
    SetRS_r1(0x35, 1);
    SetRS_r1(0x39, 1);
    SetRS_r1(0x3a, 0xff);
    SetRS_r1(0x3b, 0xff);
    SetRS_r1(0xf, 0);
    SetRS_r1(0xa8, 0);
    SetRS_r1(0x13, 2);
    SetRS_r1(0x14, 1);
    for (int i = 0; i < 4; i++)
    {
        g_89bd60_device->SetTexture(i, 0);
        SetTSS_r1(i, 3, 1);
        SetTSS_r1(i, 1, 3);
        SetTSS_r1(i, 6, 1);
        SetTSS_r1(i, 4, 3);
        SetTSS_r1(i, 0x1c, 1);
    }
    g_89bd60_device->SetPixelShader(0);
    g_89bd60_device->SetFVF(2);
    g_95d9e0_x = *g_89b564_x;
    FUN_411060((const D3DXMATRIX *)g_89b564_x);
    g_89bd60_device->SetVertexShader(g_955a40);
    SetRS_r1(0x16, 3);
    SetRS_r1(0x37, 4);
    g_89bd60_device->DrawPrimitiveUP(4, sh->count / 2, sh->out, 0xc);
    SetRS_r1(0x16, 2);
    SetRS_r1(0x37, 5);
    g_89bd60_device->DrawPrimitiveUP(4, sh->count / 2, sh->out, 0xc);
    g_89bd60_device->SetStreamSource(0, 0, 0, 0);
    SetRS_r1(9, 2);
    SetRS_r1(0xe, 1);
    SetRS_r1(0xa8, 0xf);
    SetRS_r1(0xf, 1);
    SetRS_r1(0x16, 2);
    SetRS_r1(0x34, 1);
    SetRS_r1(0x38, 8);
    SetRS_r1(0x37, 2);
    g_89ede0 = 0;
    g_89ede8 = 0;
    return 0;
}
KEEP_FUNCTION(FUN_421a90)

struct Sky_416aa0
{
    char pad0[0x24];
    void *tex;
};

extern int g_956e0c;
extern Sky_416aa0 *g_956e14;
extern void *g_8a8c84;

void FUN_416aa0()
{
    if (g_956e0c != 2)
        return;
    void *tex = g_956e14->tex;
    if (!tex)
        return;
    g_95d9e0_x = *g_89b564_x;
    FUN_411060((const D3DXMATRIX *)g_89b564_x);
    g_89bd60_device->SetTransform(0x100, g_89b564_x);
    g_89bd60_device->SetTexture(0, tex);
    g_89bd60_device->SetTexture(1, 0);
    g_89bd60_device->SetTexture(2, 0);
    g_89bd60_device->SetTexture(3, 0);
    unsigned long saved[9];
    g_89bd60_device->GetRenderState(7, &saved[0]);
    g_89bd60_device->GetRenderState(0xe, &saved[1]);
    g_89bd60_device->GetRenderState(0x18, &saved[2]);
    g_89bd60_device->GetRenderState(0x19, &saved[3]);
    g_89bd60_device->GetRenderState(0x1b, &saved[4]);
    g_89bd60_device->GetRenderState(0x14, &saved[5]);
    g_89bd60_device->GetRenderState(0x13, &saved[6]);
    g_89bd60_device->GetRenderState(0xab, &saved[7]);
    g_89bd60_device->GetRenderState(0x16, &saved[8]);
    SetRS_r1(7, 0);
    SetRS_r1(0xe, 0);
    SetRS_r1(0x18, 1);
    SetRS_r1(0x19, 7);
    SetRS_r1(0x1b, 1);
    SetRS_r1(0x14, 2);
    SetRS_r1(0x13, 5);
    SetRS_r1(0xab, 1);
    SetRS_r1(0x16, 1);
    SetSampler_r1(0, 1, 2);
    SetSampler_r1(0, 1, 2);
    SetSampler_r1(0, 6, 2);
    SetSampler_r1(0, 5, 2);
    SetSampler_r1(0, 7, 2);
    SetTSS_r1(0, 2, 2);
    SetTSS_r1(0, 3, 0);
    SetTSS_r1(0, 1, 4);
    SetTSS_r1(0, 5, 2);
    SetTSS_r1(0, 6, 0);
    SetTSS_r1(0, 4, 4);
    g_89bd60_device->SetFVF(0x142);
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetStreamSource(0, g_8a8c84, 0, 0x18);
    for (int i = 0; i < 0xa0; i += 8)
        g_89bd60_device->DrawPrimitive(5, i, 6);
    SetRS_r1(7, saved[0]);
    SetRS_r1(0xe, saved[1]);
    SetRS_r1(0x18, saved[2]);
    SetRS_r1(0x19, saved[3]);
    SetRS_r1(0x1b, saved[4]);
    SetRS_r1(0x14, saved[5]);
    SetRS_r1(0x13, saved[6]);
    SetRS_r1(0xab, saved[7]);
    SetRS_r1(0x16, saved[8]);
    g_89bd60_device->SetTexture(0, 0);
}
