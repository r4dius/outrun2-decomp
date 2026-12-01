// flags: /O2 /Ob2 /GL /Gy
// m3 functions built without /arch:SSE (x87).
#include "matching.h"
#include <string.h>

struct Vec3_m3gz
{
    float x;
    float y;
    float z;
};

struct Mat_m3gz
{
    float m[16];
};

struct Edge_m3gz
{
    int i0;
    int i1;
    Vec3_m3gz n0;
    Vec3_m3gz n1;
    char twin;
    char pad21[3];
};

struct Range_m3gz
{
    int start;
    int end;
};

struct Group_m3gz
{
    int first;
    int count;
};

struct VB_m3gz;

struct VBVt_m3gz
{
    char pad0[0x2c];
    long(__stdcall *Lock)(VB_m3gz *self, unsigned int ofs, unsigned int size, void **data, unsigned int flags);
};

struct VB_m3gz
{
    VBVt_m3gz *vt;
};

struct Part_m3gz
{
    char pad0[0x28];
    int group;
};

struct Model_m3gz
{
    char pad0[8];
    char *buffers;
    char padc[0x1c - 0xc];
    Part_m3gz *part;
    Group_m3gz *groups;
    char *records;
};

struct Shadow_m3gz
{
    char pad0[4];
    int frame;
    int frames;
    Edge_m3gz *edges;
    char *out;
    Range_m3gz *ranges;
    int count;
    Model_m3gz *model;
};

struct Tex_m3gz;

struct TexVt_m3gz
{
    char pad0[8];
    unsigned long(__stdcall *Release)(Tex_m3gz *self);
};

struct Tex_m3gz
{
    TexVt_m3gz *vt;
};

struct Dev_m3gz;

struct DevVt_m3gz
{
    char pad0[0x100];
    long(__stdcall *GetTexture)(Dev_m3gz *self, unsigned int stage, Tex_m3gz **tex);
    long(__stdcall *SetTexture)(Dev_m3gz *self, unsigned int stage, Tex_m3gz *tex);
    char pad108[0x190 - 0x108];
    long(__stdcall *Stream)(Dev_m3gz *self, unsigned int a, unsigned int b, unsigned int c, unsigned int d);
};

struct Dev_m3gz
{
    DevVt_m3gz *vt;
};

extern int g_89b568;
extern int g_89b56c;
extern Mat_m3gz *g_89b564;
extern Dev_m3gz *g_89bd60_gz;
extern Tex_m3gz *g_955a30[4];

void FUN_40a100(Mat_m3gz *m);
int FUN_421a90(Shadow_m3gz *sh);
void FUN_408880();

#define DOT_M3GZ(n) ((n).x * l->x + ((n).y * l->y + (n).z * l->z))

// NONMATCHING: non-twin failure returns the 0 kept in ebx; 3052 folds it to a constant return
int FUN_421850(const float *verts, const Vec3_m3gz *l, Vec3_m3gz *out, Edge_m3gz *e)
{
    int ret = 0;
    const Vec3_m3gz *a;
    const Vec3_m3gz *b;
    if (!e->twin)
    {
        if (DOT_M3GZ(e->n0) >= 0.0f)
        {
            a = (const Vec3_m3gz *)&verts[e->i0];
            b = (const Vec3_m3gz *)&verts[e->i1];
            *out++ = *a;
            *out++ = *b;
            out->x = a->x - l->x;
            out->y = a->y - l->y;
            out->z = a->z - l->z;
            out++;
            *out++ = *b;
            out->x = b->x - l->x;
            out->y = b->y - l->y;
            out->z = b->z - l->z;
            goto tail;
        }
        return ret;
    }
    {
        int back = 0;
        ret = -1;
        if (DOT_M3GZ(e->n0) >= 0.0f)
            ret = 0;
        if (DOT_M3GZ(e->n1) >= 0.0f)
        {
            ret++;
            back = 1;
        }
        if (!ret)
        {
            a = (const Vec3_m3gz *)&verts[e->i0];
            b = (const Vec3_m3gz *)&verts[e->i1];
            if (!back)
            {
                *out++ = *a;
                *out++ = *b;
                out->x = a->x - l->x;
                out->y = a->y - l->y;
                out->z = a->z - l->z;
                out++;
                *out++ = *b;
                out->x = b->x - l->x;
                out->y = b->y - l->y;
                out->z = b->z - l->z;
            }
            else
            {
                *out++ = *b;
                *out++ = *a;
                out->x = b->x - l->x;
                out->y = b->y - l->y;
                out->z = b->z - l->z;
                out++;
                out->x = b->x - l->x;
                out->y = b->y - l->y;
                out->z = b->z - l->z;
                out++;
                *out = *a;
            }
            goto tail;
        }
        return 0;
    }
tail:
    out[1].x = a->x - l->x;
    out[1].y = a->y - l->y;
    out[1].z = a->z - l->z;
    return 1;
}

int FUN_421740(Shadow_m3gz *sh, const Vec3_m3gz *l)
{
    float *verts;
    Model_m3gz *m = sh->model;
    Group_m3gz *g = &m->groups[m->part->group];
    char *rec = m->records + g->first * 20;
    Range_m3gz *r = sh->ranges;
    char *out = sh->out;
    int n = 0;
    for (int k = 0; k < g->count; r++, k++, rec += 20)
    {
        VB_m3gz *vb = *(VB_m3gz **)(m->buffers + *(int *)rec * 16);
        vb->vt->Lock(vb, 0, 0, (void **)&verts, 0x10);
        Edge_m3gz *e = &sh->edges[r->start];
        for (int i = r->start; i < r->end; i++, e++)
        {
            if (FUN_421850(verts, l, (Vec3_m3gz *)out, e))
            {
                out += 0x48;
                n += 4;
            }
        }
    }
    sh->count = n;
    return 0;
}

// NONMATCHING: EXE keeps two light components on the x87 stack across FUN_40a100 (needs a /GL FUN_40a100 with IPA; the tree builds it in matrix_nogl.cpp)
void FUN_422550(Shadow_m3gz *sh, const Vec3_m3gz *light)
{
    __declspec(align(16)) Mat_m3gz inv;
    Vec3_m3gz t;
    if (!sh->model)
        return;
    float lx = light->x * -25.0f;
    float ly = light->y * -25.0f;
    float lz = light->z * -25.0f;
    Mat_m3gz *top;
    if (++g_89b568 < g_89b56c)
    {
        top = g_89b564 + 1;
        *top = *g_89b564;
        g_89b564 = top;
    }
    else
        top = g_89b564;
    FUN_40a100(&inv);
    inv.m[15] = 0.0f;
    inv.m[11] = 0.0f;
    inv.m[7] = 0.0f;
    inv.m[3] = 0.0f;
    inv.m[14] = 0.0f;
    inv.m[13] = 0.0f;
    inv.m[12] = 0.0f;
    *top = inv;
    t.x = lz * top->m[2] + ly * top->m[1] + lx * top->m[0];
    t.y = lz * top->m[6] + lx * top->m[4] + ly * top->m[5];
    t.z = lz * top->m[10] + lx * top->m[8] + ly * top->m[9];
    if (--g_89b568 >= 0)
        g_89b564 = top - 1;
    FUN_421740(sh, &t);
    for (int i = 0; i < 4; i++)
        g_89bd60_gz->vt->GetTexture(g_89bd60_gz, i, &g_955a30[i]);
    g_89bd60_gz->vt->Stream(g_89bd60_gz, 0, 0, 0, 0);
    g_89bd60_gz->vt->Stream(g_89bd60_gz, 1, 0, 0, 0);
    FUN_421a90(sh);
    for (int j = 0; j < 4; j++)
    {
        g_89bd60_gz->vt->SetTexture(g_89bd60_gz, j, g_955a30[j]);
        if (g_955a30[j])
        {
            g_955a30[j]->vt->Release(g_955a30[j]);
            g_955a30[j] = 0;
        }
    }
    FUN_408880();
    if (++sh->frame >= sh->frames)
        sh->frame = 0;
}

KEEP_FUNCTION(FUN_422550)

struct Viewport_m3gz
{
    unsigned int x;
    unsigned int y;
    unsigned int w;
    unsigned int h;
    float zmin;
    float zmax;
};

struct Dev2_m3gz;

struct Dev2Vt_m3gz
{
    char pad0[0x94];
    long(__stdcall *SetRenderTarget)(Dev2_m3gz *d, unsigned int i, void *s);
    long(__stdcall *GetRenderTarget)(Dev2_m3gz *d, unsigned int i, void **s);
    long(__stdcall *SetDepthStencil)(Dev2_m3gz *d, void *s);
    long(__stdcall *GetDepthStencil)(Dev2_m3gz *d, void **s);
    char pada4[0xac - 0xa4];
    long(__stdcall *Clear)(Dev2_m3gz *d, unsigned int n, const void *rects, unsigned int flags, unsigned int colour, float z, unsigned int stencil);
    char padb0[0xbc - 0xb0];
    long(__stdcall *SetViewport)(Dev2_m3gz *d, const Viewport_m3gz *vp);
    long(__stdcall *GetViewport)(Dev2_m3gz *d, Viewport_m3gz *vp);
    char padc4[0xe4 - 0xc4];
    long(__stdcall *SetRenderState)(Dev2_m3gz *d, unsigned int state, unsigned int value);
    long(__stdcall *GetRenderState)(Dev2_m3gz *d, unsigned int state, unsigned int *value);
};

struct Dev2_m3gz
{
    Dev2Vt_m3gz *vt;
};

struct Light_m3gz
{
    char pad0[0x18];
    Vec3_m3gz pos;
    short ax;
    short ay;
    short az;
    char pad2a[0x2c - 0x2a];
};

struct Car_m3gz
{
    char pad0[0x14];
    Vec3_m3gz pos;
    char pad20[0x2c - 0x20];
    short ax;
    short ay;
    short az;
};

extern Dev2_m3gz *g_89bd60_gz2;
extern Viewport_m3gz g_955a44;
extern void *g_95afd4;
extern void *g_95afd8;
extern void *g_95afc4;
extern void *g_95afcc;
extern Mat_m3gz g_95d860;
extern Mat_m3gz g_95d8a0;
extern int g_78026c;
extern Car_m3gz *g_799d18_gz;
extern Light_m3gz g_751b2c;
extern Light_m3gz g_751b58;
extern char g_79f010[];
extern char g_79f04c[];
extern int g_751b94;
extern float g_751b98;

void FUN_487be0(void *where, void *p, int key);
void FUN_422ac0(int arg, Light_m3gz *l);

static __forceinline void PushSet_m3gz(const Mat_m3gz *m)
{
    if (++g_89b568 < g_89b56c)
    {
        Mat_m3gz *top = g_89b564;
        top[1] = *top;
        *top = *m;
        g_89b564 = top + 1;
    }
}

// NONMATCHING: EXE keeps the matrix stack globals (89b564/89b568/89b56c) in registers across the copies and zero in ebx
void FUN_422820(int arg)
{
    Viewport_m3gz vp;
    Light_m3gz lt;
    Vec3_m3gz a;
    Vec3_m3gz b;
    unsigned int v;
    g_89bd60_gz2->vt->GetViewport(g_89bd60_gz2, &g_955a44);
    g_89bd60_gz2->vt->GetRenderTarget(g_89bd60_gz2, 0, &g_95afd4);
    g_89bd60_gz2->vt->GetDepthStencil(g_89bd60_gz2, &g_95afd8);
    PushSet_m3gz(&g_95d860);
    PushSet_m3gz(&g_95d8a0);
    vp.w = 0x200;
    vp.h = 0x200;
    vp.x = 0;
    vp.y = 0;
    vp.zmin = 0.0f;
    vp.zmax = 1.0f;
    g_89bd60_gz2->vt->SetRenderTarget(g_89bd60_gz2, 0, g_95afc4);
    g_89bd60_gz2->vt->SetDepthStencil(g_89bd60_gz2, g_95afcc);
    g_89bd60_gz2->vt->Clear(g_89bd60_gz2, 0, 0, 7, 0, 1.0f, 0);
    g_89bd60_gz2->vt->SetViewport(g_89bd60_gz2, &vp);
    FUN_408880();
    if (g_78026c != 0x18)
    {
        Car_m3gz *c = g_799d18_gz;
        lt = g_751b2c;
        lt.pos = c->pos;
        lt.ax = c->ax;
        lt.ay = c->ay;
        lt.az = c->az;
    }
    else
    {
        FUN_487be0(&a, g_79f010, 15);
        FUN_487be0(&b, g_79f04c, 15);
        lt = g_751b58;
        lt.pos.x = (b.x + a.x) * 0.5f;
        lt.pos.y = (b.y + a.y) * 0.5f;
        lt.pos.z = (b.z + a.z) * 0.5f;
    }
    FUN_422ac0(arg, &lt);
    g_751b94 = 0;
    g_751b98 = 0.5f;
    g_89bd60_gz2->vt->GetRenderState(g_89bd60_gz2, 0xa8, &v);
    if (v)
        g_89bd60_gz2->vt->SetRenderState(g_89bd60_gz2, 0xa8, 0);
    g_89bd60_gz2->vt->GetRenderState(g_89bd60_gz2, 0x16, &v);
    if (v != 2)
        g_89bd60_gz2->vt->SetRenderState(g_89bd60_gz2, 0x16, 2);
}

KEEP_FUNCTION(FUN_422820)

struct __declspec(align(16)) MatA_m3gz
{
    float m[4][4];
};

struct Quad_m3gz
{
    int f0;
    int f4;
    int f8;
    void *tex;
    int f10;
    Mat_m3gz world;
    float pos[4][3];
    float uv[4][2];
    char pada4[8];
    int blendSrc;
    int blendDst;
    int fb4;
};

struct Info_m3gz
{
    int id;
    int u0;
    int v0;
    int u1;
    int v1;
    int rest[13];
};

struct Page_m3gz
{
    int type;
    int f4;
    void **items;
    char padc[0x2c - 0xc];
};

extern Page_m3gz g_956d88[];

void FUN_42c2f0(Info_m3gz *out, int handle);
void FUN_42d0c0(Quad_m3gz *q, float depth);

// NONMATCHING: EXE pushes the FUN_42d0c0 arguments before the x87 quad stores (scheduling)
void FUN_42d300(int mode, int handle, int x, int y, float w, float h, int unused, float depth, int f4)
{
    Info_m3gz info;
    MatA_m3gz m;
    Quad_m3gz q;
    memset(&info, 0, sizeof(info));
    FUN_42c2f0(&info, handle);
    m.m[0][0] = 1.0f;
    m.m[0][1] = 0.0f;
    m.m[0][2] = 0.0f;
    m.m[0][3] = 0.0f;
    m.m[1][0] = 0.0f;
    m.m[1][1] = 1.0f;
    m.m[1][2] = 0.0f;
    m.m[1][3] = 0.0f;
    m.m[2][0] = 0.0f;
    m.m[2][1] = 0.0f;
    m.m[2][2] = 1.0f;
    m.m[2][3] = 0.0f;
    m.m[3][0] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][2] = 0.0f;
    m.m[3][3] = 1.0f;
    q.f4 = f4;
    q.fb4 = 0;
    q.f8 = 0x45;
    int hi = (info.id >> 16) & 0xffff;
    void *tex;
    if (!(hi >= 0 && hi < 0x4b && g_956d88[hi].type == 2))
        tex = 0;
    else
        tex = g_956d88[hi].items[info.id & 0xffff];
    q.f0 = info.id;
    q.tex = tex;
    q.blendSrc = 3;
    q.blendDst = 3;
    q.f10 = 1;
    q.world = *(Mat_m3gz *)&m;
    int u = info.u0;
    int v;
    switch (mode)
    {
    case 0:
        u = info.u1;
        v = info.v1;
        break;
    case 1:
        v = info.v1;
        break;
    case 2:
        info.v0 = info.v1;
        u = info.u1;
        v = info.v1;
        break;
    case 3:
        info.u0 += 3;
        info.v0 += 3;
        u = info.u0;
        v = info.v0;
        break;
    default:
        u = info.u1;
        v = info.v1;
        break;
    }
    q.pos[0][2] = 0.0f;
    q.pos[1][2] = 0.0f;
    q.uv[0][0] = u * 0.0077821012f;
    q.pos[2][2] = 0.0f;
    q.uv[0][1] = 1.0f - info.v0 * 0.015503876f;
    q.pos[3][2] = 0.0f;
    q.uv[1][0] = u * 0.0077821012f;
    q.uv[1][1] = 1.0f - v * 0.015503876f;
    q.uv[2][0] = info.u0 * 0.0077821012f;
    q.uv[2][1] = 1.0f - v * 0.015503876f;
    q.uv[3][0] = info.u0 * 0.0077821012f;
    q.uv[3][1] = 1.0f - info.v0 * 0.015503876f;
    float fx = (float)x;
    float fy = (float)y;
    q.pos[0][0] = fx;
    q.pos[1][0] = fx;
    q.pos[0][1] = fy;
    q.pos[1][1] = h + fy;
    q.pos[2][0] = fx + w;
    q.pos[2][1] = fy;
    q.pos[3][0] = fx + w;
    q.pos[3][1] = h + fy;
    FUN_42d0c0(&q, depth);
}

KEEP_FUNCTION(FUN_42d300)
