// flags: /O2 /Ob2 /GL /Gy
// Render cluster 40bd80: matrix stack, texture stages and shader binding helpers.
#include "matching.h"
#include "d3d9_min.h"

struct Mat_r1
{
    float m[16];
};

struct Op_r1
{
    int color;
    int alpha;
    int color2;
    int alpha2;
    char pad10[0x10];
};

struct Stage_r1
{
    int count;
    int count2;
    Op_r1 ops[9];
};

extern IDirect3DDevice9 *g_89bd60_device;
extern Stage_r1 g_89b638_s[];
extern int g_89b5e4[];
extern int g_89bc00;
extern float g_89bd44;
extern int g_95dc30[4];
extern Mat_r1 g_95d860[];
extern Mat_r1 *g_89b564;
extern int g_89b568;
extern int g_89b56c;
void FUN_4056d0(int a, float b, int c, int d);

void FUN_40c980(int id, float scale)
{
    FUN_4056d0(id, g_89bd44 * scale, 0, -1);
}

void FUN_410710(const int *v)
{
    g_95dc30[0] = v[0];
    g_95dc30[1] = v[1];
    g_95dc30[2] = v[2];
    g_95dc30[3] = v[3];
}

void FUN_409ea0(int i)
{
    Mat_r1 *src = &g_95d860[i];
    if (++g_89b568 < g_89b56c)
    {
        Mat_r1 *top = g_89b564;
        top[1] = top[0];
        top[0] = *src;
        g_89b564 = top + 1;
    }
}

void FUN_40b710(int s, int a, int b)
{
    if (g_89b638_s[s].ops[0].color == a && g_89b638_s[s].ops[0].alpha == b && g_89b638_s[s].count == 1)
        return;
    g_89b638_s[s].count = 1;
    g_89bc00 = 1;
    g_89b5e4[s] = 0x1b;
    g_89b638_s[s].ops[0].color = a;
    g_89b638_s[s].ops[0].alpha = b;
}

struct Shader_r1
{
    void *vs;
    void *decl;
    int ps;
    char padc[0x18 - 0xc];
};

struct Info_r1
{
    char pad0[0x2c];
    int count;
};

struct Mesh_r1
{
    char pad0[0xc];
    Shader_r1 *shaders;
    char pad10[0x18 - 0x10];
    Info_r1 *info;
};

extern int g_89edd0;
extern int g_89ede8;
extern int g_89ede0;

void FUN_410680(Mesh_r1 *m, int sub, int lod)
{
    Shader_r1 *s = &m->shaders[m->info->count * lod + sub];
    if (!s->ps)
    {
        g_89bd60_device->SetVertexDeclaration(s->decl);
        g_89bd60_device->SetVertexShader(s->vs);
        g_89ede8 = 0;
        int cur = g_89edd0;
        int ps = s->ps;
        g_89ede0 = 0;
        if (cur != ps)
            g_89edd0 = ps;
    }
    else
    {
        g_89bd60_device->SetVertexDeclaration(s->decl);
        g_89bd60_device->SetVertexShader(s->vs);
    }
}

struct Node_r1
{
    char pad0[0x1c];
    int mat;
    int child;
    int next;
    int list;
    char pad2c[0x38 - 0x2c];
};

struct List_r1
{
    int first;
    int count;
};

struct Batch_r1
{
    int fmt;
    int start[2];
    int count[2];
};

struct Draw_r1
{
    int base;
    int sub;
    int range;
    int nranges;
    char pad10[0x20 - 0x10];
};

struct Range_r1
{
    int type;
    int start;
    int prims;
    int padc;
};

struct Stream_r1
{
    void *vb[4];
};

struct Fmt_r1
{
    unsigned int frames;
    int ioff;
    int voff;
    char padc[0x1c - 0xc];
    unsigned int bytes;
    char pad20[4];
    unsigned int stride;
    char pad28[4];
};

struct Model_r1
{
    char pad0[4];
    void **ibufs;
    Stream_r1 *streams;
    char padc[4];
    Mat_r1 *mats;
    char *data;
    char pad18[4];
    Node_r1 *nodes;
    List_r1 *lists;
    Batch_r1 *batches;
    Draw_r1 *draws;
    Range_r1 *ranges;
    Fmt_r1 *fmts;
    struct Mtl_r1 *mtls;
};

struct Query_r1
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

struct Set_r1
{
    char pad0[0xc];
    unsigned int count;
    char pad10[0x20 - 0x10];
    Model_r1 **models;
};

struct Pending_r1
{
    unsigned int id;
    int f4;
    int f8;
    int fc;
    Mat_r1 mat;
};

extern Query_r1 *g_89f680_q;
extern unsigned int g_89f66c;
extern Pending_r1 g_89f690[];
extern Mat_r1 g_95d9e0;
struct D3DXMATRIX;
void FUN_411060(const D3DXMATRIX *world);
void FUN_411560();
void FUN_4116a0();
void FUN_4115c0();
Mat_r1 *__stdcall FUN_439394(Mat_r1 *out, const Mat_r1 *a, const Mat_r1 *b);
struct Block48;
Block48 *FUN_448810(int i);

inline void SetWorld_r1(const Mat_r1 *m)
{
    g_95d9e0 = *m;
    FUN_411060((const D3DXMATRIX *)m);
}

void FUN_4117d0(Model_r1 *m, List_r1 *l)
{
    Batch_r1 *b = &m->batches[l->first];
    for (int i = 0; i < l->count; i++, b++)
    {
        Fmt_r1 *f = &m->fmts[b->fmt];
        void *ib = m->ibufs[b->fmt];
        g_89bd60_device->SetStreamSource(0, m->streams[b->fmt].vb[0], 0, f->stride);
        for (int k = 0; k < 2; k++)
        {
            Draw_r1 *d = &m->draws[b->start[k]];
            for (int j = 0; j < b->count[k]; j++, d++)
            {
                FUN_410680((Mesh_r1 *)m, d->sub, b->fmt);
                g_89bd60_device->SetIndices(ib);
                Range_r1 *r = &m->ranges[d->range];
                g_89bd60_device->DrawIndexedPrimitive(r->type, 0, 0, f->bytes / f->stride - d->base, r->start, r->prims);
            }
        }
    }
    g_89bd60_device->SetIndices(0);
    g_89bd60_device->SetStreamSource(0, 0, 0, 0);
}

void FUN_4116f0(Set_r1 *set, Model_r1 *m, Node_r1 *n)
{
    for (;;)
    {
        if (n->mat >= 0)
        {
            if (++g_89b568 < g_89b56c)
            {
                FUN_439394(g_89b564 + 1, &m->mats[n->mat], g_89b564);
                g_89b564++;
            }
            SetWorld_r1(g_89b564);
        }
        FUN_4117d0(m, &m->lists[n->list]);
        if (n->child >= 0)
            FUN_4116f0(set, m, &m->nodes[n->child]);
        if (n->mat >= 0)
        {
            if (--g_89b568 >= 0)
                g_89b564--;
            SetWorld_r1(g_89b564);
        }
        if (n->next < 0)
            break;
        n = &m->nodes[n->next];
    }
}

// NONMATCHING: first pass
void FUN_4114e0(unsigned int id)
{
    int done;
    if (g_89f680_q->GetData(&done, 4, 0) == 1)
        return;
    g_89f680_q->Issue(2);
    unsigned int idx = id & 0xffff;
    Set_r1 *set = (Set_r1 *)FUN_448810(id >> 16);
    if (idx < set->count)
    {
        Model_r1 *m = (Model_r1 *)((char *)*set->models + idx * 0x3c);
        FUN_4116f0(set, m, *(Node_r1 **)((char *)m + 0x1c));
        g_89bd60_device->SetPixelShader(0);
    }
    g_89f680_q->Issue(1);
}

// NONMATCHING: first pass
void FUN_411420()
{
    if (!g_89f66c)
        return;
    FUN_411560();
    FUN_4116a0();
    SetWorld_r1(g_89b564);
    if (++g_89b568 < g_89b56c)
    {
        g_89b564[1] = g_89b564[0];
        g_89b564++;
    }
    for (unsigned int i = 0; i < g_89f66c; i++)
    {
        *g_89b564 = g_89f690[i].mat;
        FUN_4114e0(g_89f690[i].id);
    }
    if (--g_89b568 >= 0)
        g_89b564--;
    g_89f66c = 0;
    FUN_4115c0();
}
KEEP_FUNCTION(FUN_411420)

struct Obj_418490
{
    unsigned int kind;
    int f4;
    int arg;
    char padc[0x84 - 0xc];
};

typedef int (*Handler_418490)(int arg, Obj_418490 *o);

extern Obj_418490 g_8a8d18[];
extern int g_8a8cec[];
extern Handler_418490 g_74e99c[];
extern Handler_418490 g_95af4c;
void FUN_408880();
void FUN_409f30();

void FUN_418490()
{
    Obj_418490 *o = g_8a8d18;
    FUN_408880();
    FUN_409f30();
    SetWorld_r1(g_89b564);
    g_89bd60_device->SetTransform(0x100, g_89b564);
    for (int i = 0; i < 11; i++, o++)
    {
        if (o->kind & 0x80000000)
        {
            g_95af4c = g_74e99c[o->kind & 7];
            if (g_95af4c)
                g_8a8cec[i] = g_95af4c(o->arg, o);
        }
    }
    if (--g_89b568 >= 0)
        g_89b564--;
    FUN_408880();
}

struct Unknown_408bb0
{
    virtual int __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Tex_408bb0
{
    int on;
    int pad[3];
};

extern int g_89a4fc[4];
extern Tex_408bb0 g_89b5fc[];
extern Unknown_408bb0 *g_89a51c;
extern unsigned long g_89a54c;

void FUN_408bb0()
{
    unsigned long cur;
    for (int i = 0; i < 3; i++)
    {
        if (g_89a4fc[i] >= 0)
        {
            g_89bd60_device->SetTexture(i, 0);
            if (g_89b5fc[i].on)
            {
                g_89b5fc[i].on = 0;
                g_89bc00 = 1;
            }
        }
    }
    if (g_89a4fc[3] >= 0)
        g_89bd60_device->SetTexture(3, g_89a51c);
    if (g_89a51c)
    {
        g_89a51c->Release();
        g_89a51c = 0;
    }
    unsigned long want = g_89a54c;
    g_89bd60_device->GetRenderState(0x1c, &cur);
    if (want != cur)
        g_89bd60_device->SetRenderState(0x1c, want);
    g_89bd60_device->SetPixelShader(0);
}
KEEP_FUNCTION(FUN_408bb0)

struct Light_40bd80
{
    unsigned int flags;
    char pad4[0xc];
    char f10[0xb0 - 0x10];
    char fb0[0x130 - 0xb0];
    char f130[4];
};

extern unsigned char g_79fccb;
extern Light_40bd80 *g_79f5ec;
extern int g_73e2a4;
extern int g_73e2a8;
extern int g_89edd4;
extern int g_89edd8;
extern int g_89eddc;
extern int g_78026c;
struct Light10_40bf10;
void FUN_40bf10(int n, Light10_40bf10 *p);
struct Mat16_r1;
void FUN_40c1b0(int s, const Mat16_r1 *m);
struct Light130_40c550;
void FUN_40c550(int s, const Light130_40c550 *p);
void FUN_422820(void *p);

void FUN_40bd80(int mode)
{
    if (!(g_79fccb & 3))
        return;
    Light_40bd80 *l = g_79f5ec;
    g_73e2a8 = g_73e2a4 = -1;
    if (mode != 2)
    {
        if (mode <= 4 || mode > 8)
            return;
        unsigned int f = l->flags;
        g_89edd4 = 1;
        g_89edd8 = 0;
        g_89eddc = 0;
        if (f & 4)
            g_89eddc = 1;
        if (f & 8)
        {
            g_89eddc = 2;
            g_89edd8 = 1;
        }
        if (l->flags & 1)
            FUN_40bf10(2, (Light10_40bf10 *)l->f10);
        if ((l->flags & 4) && (mode != 7 || g_78026c != 0x18))
            FUN_40c1b0(3, (const Mat16_r1 *)l->fb0);
        if ((l->flags & 8) && mode != 8 && mode != 7)
            FUN_40c550(3, (const Light130_40c550 *)l->f130);
        return;
    }
    if (l->flags & 4)
        FUN_422820(l->fb0);
}
KEEP_FUNCTION(FUN_40bd80)

struct TexSet_40bf10
{
    int kind;
    int f4;
    void **textures;
    char padc[0x2c - 0xc];
};

struct Light10_40bf10
{
    char pad0[0x30];
    Mat_r1 mat;
    unsigned int key;
};

extern TexSet_40bf10 g_956d88[];
extern int g_95ded4[];
extern int g_89bd30[];
Mat_r1 *__stdcall FUN_43938e(Mat_r1 *out, float *det, const Mat_r1 *in);
void FUN_410f90(const D3DXMATRIX *m, unsigned idx);
void FUN_411230(int mode, int s);
void FUN_40b800(int mode, int s);

// NONMATCHING: first pass
void FUN_40bf10(int s, Light10_40bf10 *p)
{
    unsigned int key = p->key;
    int set = ((int)key >> 16) & 0xffff;
    if (set < 0 || set >= 0x4b)
        return;
    TexSet_40bf10 *t = &g_956d88[set];
    if (t->kind != 2)
        return;
    void *tex = t->textures[key & 0xffff];
    if (!tex)
        return;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        *g_89b564 = g_95d860[0];
    }
    FUN_439394(g_89b564, &p->mat, g_89b564);
    FUN_43938e(g_89b564, 0, g_89b564);
    FUN_410f90((const D3DXMATRIX *)g_89b564, s + 2);
    if (--g_89b568 >= 0)
        g_89b564--;
    unsigned long v;
    g_89bd60_device->GetSamplerState(s, 1, &v);
    if (v != 1)
        g_89bd60_device->SetSamplerState(s, 1, 1);
    g_89bd60_device->GetSamplerState(s, 2, &v);
    if (v != 1)
        g_89bd60_device->SetSamplerState(s, 2, 1);
    g_89bd60_device->GetSamplerState(s, 5, &v);
    if (v != 2)
        g_89bd60_device->SetSamplerState(s, 5, 2);
    g_89bd60_device->GetSamplerState(s, 6, &v);
    if (v != 2)
        g_89bd60_device->SetSamplerState(s, 6, 2);
    g_89bd60_device->GetSamplerState(s, 7, &v);
    if (v != 1)
        g_89bd60_device->SetSamplerState(s, 7, 1);
    g_95ded4[s] = 0x20000;
    FUN_411230(2, s);
    g_89bd60_device->SetTexture(s, tex);
    FUN_40b800(0xd, s);
    if (g_89bd30[s] != 3)
    {
        Stage_r1 *st = &g_89b638_s[s];
        st->ops[0].alpha2 = 0xc0;
        g_89bd30[s] = 3;
        g_89bc00 = 1;
        st->ops[0].color2 = (((s != 0) * 8 + 4) << 24) | 0x10301010;
        st->count2 = 1;
    }
    if (g_89b5fc[s].on != 1)
    {
        g_89b5fc[s].on = 1;
        g_89bc00 = 1;
    }
    g_73e2a4 = 1;
}

extern Unknown_408bb0 *g_95afd4;
extern Unknown_408bb0 *g_95afd8;
extern char g_955a44[];
extern Mat_r1 g_95d8a0;
void FUN_410ff0(const float *m);

void FUN_422f20()
{
    unsigned long v;
    g_89bd60_device->GetRenderState(0xa8, &v);
    if (v != 0xf)
        g_89bd60_device->SetRenderState(0xa8, 0xf);
    g_89bd60_device->SetRenderTarget(0, g_95afd4);
    g_89bd60_device->SetDepthStencilSurface(g_95afd8);
    if (g_95afd4)
    {
        g_95afd4->Release();
        g_95afd4 = 0;
    }
    if (g_95afd8)
    {
        g_95afd8->Release();
        g_95afd8 = 0;
    }
    g_89bd60_device->SetViewport(g_955a44);
    if (--g_89b568 >= 0)
    {
        g_89b564--;
        g_95d8a0 = *g_89b564;
        *g_89b564 = g_89b564[1];
    }
    if (--g_89b568 >= 0)
    {
        g_89b564--;
        g_95d860[0] = *g_89b564;
        FUN_410ff0(g_89b564->m);
        *g_89b564 = g_89b564[1];
    }
    FUN_408880();
}


struct Mtl_r1
{
    char pad[0x58];
};

struct Anim_405cf0
{
    unsigned int flags;
    char pad4[0x18 - 4];
    unsigned int id;
};

struct Inst_405cf0
{
    char pad0[0x14];
    Model_r1 *model;
    Anim_405cf0 *anim;
    List_r1 *list;
    int half;
    char pad24[0x2c - 0x24];
    Model_r1 *morph;
    char pad30[4];
    unsigned int flags;

    void FUN_408c80(Mtl_r1 *m);
};

struct Queue_405cf0
{
    float depth;
    Batch_r1 *batch;
    Draw_r1 *draw;
};

extern Queue_405cf0 g_864f18[];
extern int g_8999b4;
extern unsigned int g_89bdb4_r;
void FUN_40ecc0(unsigned int id);
void FUN_406490();

struct Vec3_405f00
{
    float x;
    float y;
    float z;
};

Vec3_405f00 *__stdcall FUN_43939a(Vec3_405f00 *out, const Vec3_405f00 *v, const Mat_r1 *m);

// NONMATCHING: first pass
void FUN_405f00(Inst_405cf0 *inst)
{
    g_8999b4 = 0;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564[1] = g_89b564[0];
        g_89b564++;
    }
    FUN_439394(g_89b564, g_89b564, &g_95d860[0]);
    Model_r1 *m = inst->model;
    List_r1 *l = inst->list;
    int k = inst->half;
    Batch_r1 *b = &m->batches[l->first];
    for (int i = 0; i < l->count; i++, b++)
    {
        Fmt_r1 *f = &m->fmts[b->fmt];
        Draw_r1 *d = &m->draws[b->start[k]];
        for (int j = 0; j < b->count[k]; j++, d++)
        {
            if (g_8999b4 > 0x80)
                break;
            int stride = f->stride;
            char *vb = m->data + d->base * stride + f->voff;
            char *ib = m->data + f->ioff;
            Range_r1 *r = &m->ranges[d->range];
            int n = 0;
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            for (int q = d->nranges; q > 0; q--, r++)
            {
                unsigned short *p = (unsigned short *)(ib + r->start * 2);
                unsigned int c;
                float *v;
                switch (r->type)
                {
                case 4:
                    c = r->prims;
                    if (c > 0)
                    {
                        n += c * 3;
                        do
                        {
                            v = (float *)(vb + p[0] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + p[1] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + p[2] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            p += 3;
                        } while (--c);
                    }
                    break;
                case 5:
                    c = r->prims;
                    if (c > 0)
                    {
                        n += c * 3;
                        do
                        {
                            int e = p[0];
                            v = (float *)(vb + e * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + (e + 1) * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + (e + 2) * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            p++;
                        } while (--c);
                    }
                    break;
                case 6:
                {
                    v = (float *)(vb + p[0] * stride);
                    p++;
                    n++;
                    x += v[0];
                    y += v[1];
                    z += v[2];
                    if (!r->prims)
                        break;
                    int e = p[0];
                    float *v0 = (float *)(vb + e * stride);
                    float *v1 = (float *)(vb + (e + 1) * stride);
                    n += r->prims * 2;
                    for (c = r->prims; c; c--)
                    {
                        x += v0[0];
                        y += v0[1];
                        z += v0[2];
                        x += v1[0];
                        y += v1[1];
                        z += v1[2];
                    }
                    break;
                }
                case 8:
                    c = r->prims;
                    if (c > 0)
                    {
                        n += c * 4;
                        do
                        {
                            v = (float *)(vb + p[0] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + p[1] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + p[2] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + p[3] * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            p += 4;
                        } while (--c);
                    }
                    break;
                case 9:
                    c = r->prims;
                    if (c > 0)
                    {
                        n += c * 4;
                        do
                        {
                            int e = p[0];
                            v = (float *)(vb + e * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + (e + 1) * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + (e + 2) * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            v = (float *)(vb + (e + 3) * stride);
                            x += v[0];
                            y += v[1];
                            z += v[2];
                            p += 2;
                        } while (--c);
                    }
                    break;
                }
            }
            if (n)
            {
                Vec3_405f00 c;
                float inv = 1.0f / (float)n;
                c.x = inv * x;
                c.y = inv * y;
                c.z = inv * z;
                FUN_43939a(&c, &c, g_89b564);
                Queue_405cf0 *e = &g_864f18[g_8999b4];
                e->depth = c.z;
                e->batch = b;
                e->draw = d;
                g_8999b4++;
            }
        }
    }
    if (--g_89b568 >= 0)
        g_89b564--;
}

// NONMATCHING: first pass
void FUN_405cf0(Inst_405cf0 *inst)
{
    Model_r1 *m = inst->model;
    if (inst->anim->flags & 0x20)
        FUN_40ecc0(inst->anim->id);
    FUN_405f00(inst);
    FUN_406490();
    void *vb2 = 0;
    Fmt_r1 *prev = 0;
    for (int i = 0; i < g_8999b4; i++)
    {
        Draw_r1 *d = g_864f18[i].draw;
        Batch_r1 *b = g_864f18[i].batch;
        Fmt_r1 *f = &m->fmts[b->fmt];
        if (f != prev)
        {
            if (inst->morph)
            {
                vb2 = inst->morph->streams[b->fmt].vb[0];
                g_89bd60_device->SetStreamSource(0, m->streams[b->fmt].vb[0], 0, f->stride);
                g_89bd60_device->SetStreamSource(1, vb2, 0, f->stride);
            }
            else if (f->frames <= 1)
                g_89bd60_device->SetStreamSource(0, m->streams[b->fmt].vb[0], 0, f->stride);
            else
            {
                unsigned int fr = g_89bdb4_r;
                if (fr >= f->frames)
                    fr %= f->frames;
                unsigned int next = fr + 1;
                if (next >= f->frames)
                    next = 0;
                vb2 = m->streams[b->fmt].vb[next];
                g_89bd60_device->SetStreamSource(0, m->streams[b->fmt].vb[fr], 0, f->stride);
                g_89bd60_device->SetStreamSource(1, vb2, 0, f->stride);
            }
            prev = f;
        }
        FUN_410680((Mesh_r1 *)m, d->sub, b->fmt);
        g_89bd60_device->SetIndices(m->ibufs[b->fmt]);
        inst->FUN_408c80(&m->mtls[d->sub]);
        Range_r1 *r = &m->ranges[d->range];
        g_89bd60_device->DrawIndexedPrimitive(r->type, d->base, 0, 0, r->start, r->prims);
    }
}
KEEP_FUNCTION(FUN_405cf0)

struct Element_404700
{
    unsigned short stream;
    unsigned short offset;
    unsigned char type;
    unsigned char method;
    unsigned char usage;
    unsigned char index;
};

struct Decl_404700
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual int __stdcall GetDeclaration(Element_404700 *e, unsigned int *n);
};

struct Shader_404700
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual int __stdcall GetFunction(void *data, unsigned int *size);
};

struct Buffer_404700
{
    virtual void v0();
    virtual void v1();
    virtual unsigned long __stdcall Release();
    virtual void *__stdcall GetBufferPointer();
};

inline void SetRS_r1(unsigned long state, unsigned long value)
{
    unsigned long v;
    g_89bd60_device->GetRenderState(state, &v);
    if (value != v)
        g_89bd60_device->SetRenderState(state, value);
}

long __stdcall FUN_439382(const unsigned int *tokens, int colorCode, const char *comments, Buffer_404700 **out);

// NONMATCHING: first pass
void FUN_404700(Inst_405cf0 *inst)
{
    unsigned int size;
    Buffer_404700 *text;
    unsigned int n;
    Element_404700 elems[12];
    unsigned int code[0x1fc];
    int half = inst->half;
    List_r1 *l = inst->list;
    Model_r1 *m = inst->model;
    int count = l->count;
    if (inst->flags & 1)
        SetRS_r1(0x16, 3);
    Batch_r1 *b = &m->batches[l->first];
    if (count > 0)
    {
        int left = count;
        do
        {
            int fmt = b->fmt;
            Fmt_r1 *f = &m->fmts[fmt];
            void *ib = m->ibufs[fmt];
            void *vb2;
            if (inst->morph)
            {
                vb2 = inst->morph->streams[fmt].vb[0];
                g_89bd60_device->SetStreamSource(0, m->streams[fmt].vb[0], 0, f->stride);
                g_89bd60_device->SetStreamSource(1, vb2, 0, f->stride);
            }
            else if (f->frames <= 1)
                g_89bd60_device->SetStreamSource(0, m->streams[fmt].vb[0], 0, f->stride);
            else
            {
                unsigned int fr = g_89bdb4_r;
                if (fr >= f->frames)
                    fr %= f->frames;
                unsigned int next = fr + 1;
                if (next >= f->frames)
                    next = 0;
                vb2 = m->streams[fmt].vb[next];
                g_89bd60_device->SetStreamSource(0, m->streams[fmt].vb[fr], 0, f->stride);
                g_89bd60_device->SetStreamSource(1, vb2, 0, f->stride);
            }
            Draw_r1 *d = &m->draws[b->start[half]];
            for (int j = b->count[half]; j > 0; j--, d++)
            {
                n = 0;
                Shader_r1 *sh = &((Shader_r1 *)((Mesh_r1 *)m)->shaders)[((Mesh_r1 *)m)->info->count * fmt + d->sub];
                ((Decl_404700 *)sh->decl)->GetDeclaration(elems, &n);
                unsigned int end = elems[n - 2].offset;
                switch (elems[n - 2].type)
                {
                case 0:
                    end += 4;
                    break;
                case 1:
                    end += 8;
                    break;
                case 2:
                case 4:
                    end += 0xc;
                    break;
                }
                FUN_410680((Mesh_r1 *)m, d->sub, fmt);
                g_89bd60_device->SetIndices(ib);
                inst->FUN_408c80(&m->mtls[d->sub]);
                Range_r1 *r = &m->ranges[d->range];
                unsigned int stride = f->stride;
                if (stride == end)
                {
                    if (g_89bd60_device->DrawIndexedPrimitive(5, d->base, 0, f->bytes / stride - d->base, r->start, r->prims))
                    {
                        Shader_404700 *vs = (Shader_404700 *)((Shader_r1 *)((Mesh_r1 *)m)->shaders)[((Mesh_r1 *)m)->info->count * fmt + d->sub].vs;
                        vs->GetFunction(0, &size);
                        vs->GetFunction(code, &size);
                        text = 0;
                        FUN_439382(code, 0, 0, &text);
                        text->GetBufferPointer();
                        text->Release();
                    }
                }
            }
            b++;
        } while (--left);
    }
    if (inst->flags & 1)
        SetRS_r1(0x16, 2);
}
KEEP_FUNCTION(FUN_404700)
