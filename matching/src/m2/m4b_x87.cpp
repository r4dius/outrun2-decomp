// flags: /O2 /Ob1 /GL /Gy
// Render and scene helpers from the former Matching 4 clusters (x87).
#include "matching.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "d3d9_min.h"

struct Vec3_m4b
{
    float x;
    float y;
    float z;
};

struct __declspec(align(16)) Mat_m4b
{
    float m[16];
};

extern IDirect3DDevice9 *g_89bd60_device;
extern Mat_m4b *g_89b564_m4b;
extern int g_89b568_m4b;
extern int g_89b56c_m4b;
void FUN_409f30();
Mat_m4b *__stdcall FUN_439394(Mat_m4b *out, const Mat_m4b *a, const Mat_m4b *b);
Mat_m4b *__stdcall FUN_4393be(Mat_m4b *out, float angle);
Vec3_m4b *__stdcall FUN_4393e2(Vec3_m4b *out, const Vec3_m4b *v, const Mat_m4b *m);
float *__stdcall FUN_4393e8(float *out, const float *in);

struct SkyVertex_417550
{
    float x;
    float y;
    float z;
    unsigned int color;
    float u;
    float v;
};

struct Strip_417550
{
    float v0;
    float v1;
    float z0;
    float z1;
    float x0;
    float x1;
};

// NONMATCHING: register allocation and block order differ (0.77)
SkyVertex_417550 *FUN_417550(SkyVertex_417550 *out, const Strip_417550 *q)
{
    out[0].u = 1.0f;
    out[0].color = 0x80808080;
    out[0].v = q->v0 * 0.85000002f;
    out[0].x = q->x0;
    out[0].y = 0.0f;
    out[0].z = -q->z0;
    out[1].u = 1.0f;
    out[1].color = 0x80808080;
    out[1].v = q->v1 * 0.85000002f;
    out[1].x = q->x1;
    out[1].y = 0.0f;
    out[1].z = -q->z1;
    out[2].u = 0.83333331f;
    out[2].color = 0x80808080;
    out[2].v = q->v0 * 0.85000002f;
    out[2].y = 0.0f;
    out[2].x = q->x0 * 0.66666663f;
    out[2].z = -q->z0;
    out[3].u = 0.83333331f;
    out[3].color = 0x80808080;
    out[3].v = q->v1 * 0.85000002f;
    out[3].y = 0.0f;
    out[3].x = q->x1 * 0.66666663f;
    out[3].z = -q->z1;
    out[4].u = 0.66666663f;
    out[4].color = 0x80808080;
    out[4].v = q->v0 * 0.85000002f;
    out[4].y = 0.0f;
    out[4].x = q->x0 * 0.33333331f;
    out[4].z = -q->z0;
    out[5].u = 0.66666663f;
    out[5].color = 0x80808080;
    out[5].v = q->v1 * 0.85000002f;
    out[5].y = 0.0f;
    out[5].x = q->x1 * 0.33333331f;
    out[5].z = -q->z1;
    out[6].u = 0.5f;
    out[6].color = 0x80808080;
    out[6].v = q->v0 * 0.85000002f;
    out[6].y = 0.0f;
    out[6].x = q->x0 * -2.9802322e-08f;
    out[6].z = -q->z0;
    out[7].u = 0.5f;
    out[7].color = 0x80808080;
    out[7].v = q->v1 * 0.85000002f;
    out[7].y = 0.0f;
    out[7].x = q->x1 * -2.9802322e-08f;
    out[7].z = -q->z1;
    return out + 8;
}

extern float g_746b20;
extern float g_746b1c;
extern float g_746b18;
extern float g_746b10;
extern float g_746b0c;
extern float g_746b14;

// NONMATCHING: register allocation and block order differ (0.43)
void FUN_4171f0(SkyVertex_417550 *out)
{
    Vec3_m4b a;
    Vec3_m4b b;
    Vec3_m4b c;
    Mat_m4b m;
    a.y = 0.0f;
    a.z = 0.0f;
    b.x = 0.0f;
    b.z = 0.0f;
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 1.0f;
    a.x = -(float)tan(g_746b20);
    b.y = -(float)tan(g_746b1c);
    FUN_409f30();
    FUN_4393be(&m, -g_746b18);
    FUN_439394(g_89b564_m4b, &m, g_89b564_m4b);
    FUN_4393e2(&a, &a, g_89b564_m4b);
    FUN_4393e2(&b, &b, g_89b564_m4b);
    FUN_4393e2(&c, &c, g_89b564_m4b);
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    for (int j = 0; j < 10; j++)
    {
        float f1 = (float)(j + 1) * 0.1f;
        float f0 = (float)j * 0.1f;
        Vec3_m4b p1;
        Vec3_m4b p2;
        p1.x = b.x * f1 + a.x + c.x;
        p1.y = b.y * f1 + a.y + c.y;
        p1.z = b.z * f1 + a.z + c.z;
        p2.x = b.x * f0 + a.x + c.x;
        p2.y = b.y * f0 + a.y + c.y;
        p2.z = b.z * f0 + a.z + c.z;
        float k1 = g_746b10 / p1.y;
        Vec3_m4b s1;
        s1.x = p1.x * k1;
        s1.y = p1.y * k1;
        s1.z = p1.z * k1;
        Vec3_m4b d1;
        d1.y = s1.y - g_746b10;
        d1.z = s1.z - g_746b14;
        d1.x = s1.x - g_746b0c;
        float k2 = g_746b10 / p2.y;
        Vec3_m4b s2;
        s2.x = p2.x * k2;
        s2.y = p2.y * k2;
        s2.z = p2.z * k2;
        Vec3_m4b d2;
        d2.y = s2.y - g_746b10;
        d2.z = s2.z - g_746b14;
        d2.x = s2.x - g_746b0c;
        Strip_417550 q;
        q.v1 = f0;
        q.z0 = d1.z;
        q.z1 = d2.z;
        q.x0 = d1.x;
        q.x1 = d2.x;
        q.v0 = f1;
        out = FUN_417550(out, &q);
        Strip_417550 r = q;
        r.x0 = r.x0 * -1.0f;
        r.x1 = r.x1 * -1.0f;
        out = FUN_417550(out, &r);
    }
}

struct VB_416a40
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual HRESULT __stdcall Lock(unsigned int offset, unsigned int size, void **data, DWORD flags) = 0;
    virtual HRESULT __stdcall Unlock() = 0;
};

extern VB_416a40 *g_8a8c84;

void FUN_416a40()
{
    g_89bd60_device->CreateVertexBuffer(0xf00, 0, 0x142, 1, (void **)&g_8a8c84, 0);
    void *p = 0;
    g_8a8c84->Lock(0, 0, &p, 0);
    FUN_4171f0((SkyVertex_417550 *)p);
    g_8a8c84->Unlock();
}

struct Edge_421680
{
    int a;
    int b;
    Vec3_m4b normal[2];
    signed char faces;
    char pad21[3];
};

extern "C" int __cdecl memcmp(const void *a, const void *b, unsigned int n);
#pragma intrinsic(memcmp)

// NONMATCHING: register allocation and block order differ (0.60)
int FUN_421680(int count, int start, Edge_421680 *list, const float *verts, int a, int b, const Vec3_m4b *n)
{
    Edge_421680 *e;
    for (int i = start; i < count; i++)
    {
        e = &list[i];
        if (!memcmp(&verts[e->a], &verts[b], 12) && !memcmp(&verts[e->b], &verts[a], 12))
        {
            signed char f = e->faces + 1;
            if (f > 1)
                break;
            e->faces = f;
            list[i].normal[f] = *n;
            return count;
        }
    }
    e = &list[count];
    e->a = a;
    e->faces = 0;
    e->b = b;
    count++;
    e->normal[0] = *n;
    return count;
}

struct Buf_4211f0
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual HRESULT __stdcall Lock(unsigned int offset, unsigned int size, void **data, DWORD flags) = 0;
    virtual HRESULT __stdcall Unlock() = 0;
};

struct Stream_4211f0
{
    Buf_4211f0 *vb;
    char pad4[0xc];
};

struct Shader_4211f0
{
    char pad0[0x24];
    unsigned int stride;
    char pad28[4];
};

struct Range_4211f0
{
    int type;
    int start;
    int count;
    int pad;
};

struct Draw_4211f0
{
    int base;
    int pad4;
    int range;
    int ranges;
    char pad10[0x10];
};

struct Batch_4211f0
{
    int desc;
    int draw;
    int pad8;
    int draws;
    int pad10;
};

struct List_4211f0
{
    int first;
    int count;
};

struct Node_4211f0
{
    char pad0[0x28];
    int list;
};

struct Model_4211f0
{
    char pad0[4];
    Buf_4211f0 **ibufs;
    Stream_4211f0 *streams;
    char padc[0x1c - 0xc];
    Node_4211f0 *node;
    List_4211f0 *lists;
    Batch_4211f0 *batches;
    Draw_4211f0 *draws;
    Range_4211f0 *ranges;
    Shader_4211f0 *shaders;
};

struct Span_4211f0
{
    int start;
    int count;
};

struct Shadow_4211f0
{
    char pad0[0xc];
    Edge_421680 *edges;
    char pad10[4];
    Span_4211f0 *spans;
    char pad18[4];
    Model_4211f0 *model;
};

static __forceinline void Face_4211f0(const float *v, int a, int b, int c, Vec3_m4b *n)
{
    float e1x = v[b] - v[c];
    float e1y = v[b + 1] - v[c + 1];
    float e1z = v[b + 2] - v[c + 2];
    float e2x = v[a] - v[c];
    float e2y = v[a + 1] - v[c + 1];
    float e2z = v[a + 2] - v[c + 2];
    n->x = e2z * e1y - e1z * e2y;
    n->y = e1z * e2x - e2z * e1x;
    n->z = e1x * e2y - e2x * e1y;
    FUN_4393e8((float *)n, (const float *)n);
}

// NONMATCHING: register allocation and block order differ (0.31)
int FUN_4211f0(Shadow_4211f0 *obj)
{
    Model_4211f0 *m = obj->model;
    Edge_421680 *edges = obj->edges;
    List_4211f0 *list = &m->lists[m->node->list];
    Batch_4211f0 *batch = &m->batches[list->first];
    int count = 0;
    for (int b = 0; b < list->count; b++, batch++)
    {
        unsigned short *ip;
        float *vp;
        Shader_4211f0 *sh = &m->shaders[batch->desc];
        m->ibufs[batch->desc]->Lock(0, 0, (void **)&ip, 0);
        m->streams[batch->desc].vb->Lock(0, 0, (void **)&vp, 0x10);
        unsigned int stride = sh->stride >> 2;
        Draw_4211f0 *draw = &m->draws[batch->draw];
        int start = count;
        for (int d = 0; d < batch->draws; d++, draw++)
        {
            int base = draw->base;
            Range_4211f0 *r = &m->ranges[draw->range];
            for (int k = 0; k < draw->ranges; k++, r++)
            {
                Vec3_m4b n;
                switch (r->type)
                {
                case 4:
                {
                    int end = base + r->start + r->count * 3;
                    for (int i = base + r->start; i < end; i += 3)
                    {
                        int a = (ip[i] + base) * stride;
                        int c = (ip[i + 1] + base) * stride;
                        int e = (ip[i + 2] + base) * stride;
                        Face_4211f0(vp, a, e, c, &n);
                        count = FUN_421680(count, start, edges, vp, a, c, &n);
                        count = FUN_421680(count, start, edges, vp, c, e, &n);
                        count = FUN_421680(count, start, edges, vp, e, a, &n);
                    }
                    break;
                }
                case 5:
                {
                    int end = base + r->start + r->count;
                    int odd = 0;
                    for (int i = base + r->start; i < end; i++, odd++)
                    {
                        int a = (ip[i] + base) * stride;
                        int c;
                        int e;
                        if (odd & 1)
                        {
                            c = (ip[i + 2] + base) * stride;
                            e = (ip[i + 1] + base) * stride;
                        }
                        else
                        {
                            c = (ip[i + 1] + base) * stride;
                            e = (ip[i + 2] + base) * stride;
                        }
                        if (a == c || c == e || e == a)
                            continue;
                        Face_4211f0(vp, a, e, c, &n);
                        count = FUN_421680(count, start, edges, vp, a, c, &n);
                        count = FUN_421680(count, start, edges, vp, c, e, &n);
                        count = FUN_421680(count, start, edges, vp, e, a, &n);
                    }
                    break;
                }
                }
            }
        }
        obj->spans[b].start = start;
        obj->spans[b].count = count;
    }
    return 0;
}

struct Block48
{
    char pad0[0xc];
    unsigned int count;
    char pad10[0x10];
    char **models;
};

struct Pos_420e50
{
    float x;
    float y;
    float z;
    float w;
};

struct Light_420e50
{
    Pos_420e50 pos;
    float range;
};

struct Pool_420e50
{
    char *mem;
    int used;
};

struct Shadow_420e50
{
    char pad0[4];
    int f4;
    int f8;
    Edge_421680 *edges;
    float *verts;
    Span_4211f0 *spans;
    char pad18[4];
    Model_4211f0 *model;
    Light_420e50 light[6];
    Pool_420e50 *pool;
};

extern float g_740c94;
extern float g_740c98;
extern Pos_420e50 g_77ff30[6];
Block48 *FUN_448810(int i);
void FUN_440d10(int v);
int FUN_440d30();
void FUN_440d50(int v);
int FUN_440d70();
void *FUN_580253(unsigned int n);
void FUN_49a650_s(Pool_420e50 *p);

// NONMATCHING: register allocation and block order differ (0.70)
int FUN_420e50(int id, void *self, int kind)
{
    Shadow_420e50 *obj = (Shadow_420e50 *)self;
    FUN_440d50(0);
    Model_4211f0 *model = 0;
    if (id != -1)
    {
        Block48 *b = FUN_448810(id >> 16);
        if ((unsigned int)(id & 0xffff) < b->count)
            model = (Model_4211f0 *)(*b->models + (id & 0xffff) * 0x3c);
    }
    obj->model = model;
    if (!model)
        return 1;
    List_4211f0 *list = &model->lists[model->node->list];
    int n = list->count;
    int faces = 0;
    int verts = 0;
    Batch_4211f0 *batch = &model->batches[list->first];
    for (int i = n; i > 0; i--, batch++)
    {
        Draw_4211f0 *draw = &model->draws[batch->draw];
        Range_4211f0 *r = &model->ranges[draw->range];
        for (int k = 0; k < draw->ranges; k++, r++)
        {
            if (r->type == 6)
                r->type = 5;
            int mul = (r->type == 4 || r->type == 5) ? 3 : 0;
            faces += r->count * mul;
            verts += r->count * mul * 4;
        }
    }
    unsigned int edgeBytes = (faces * 9 * 4 + 0x1f) & ~0x1f;
    unsigned int spanBytes = (n * 8 + 0x1f) & ~0x1f;
    unsigned int vertBytes = (verts * 3 * 4 + 0x1f) & ~0x1f;
    unsigned int total = vertBytes + spanBytes + edgeBytes;
    obj->f8 = kind;
    obj->f4 = 0;
    FUN_440d10(0);
    FUN_440d50(0);
    char *mem = (char *)FUN_580253(total + 8);
    Pool_420e50 *pool = (Pool_420e50 *)(mem + total);
    pool->mem = mem;
    pool->used = 0;
    obj->pool = pool;
    FUN_440d30();
    FUN_440d70();
    FUN_49a650_s(obj->pool);
    FUN_49a650_s(obj->pool);
    if (!obj->pool->mem)
        return 0x8876017c;
    obj->edges = (Edge_421680 *)obj->pool->mem;
    obj->spans = (Span_4211f0 *)(obj->pool->mem + edgeBytes);
    obj->verts = (float *)(obj->pool->mem + edgeBytes + spanBytes);
    obj->light[0].pos = g_77ff30[0];
    *(unsigned int *)&obj->light[0].range = 0x5f000000;
    obj->light[0].pos.x = g_740c94 * obj->light[0].pos.x;
    obj->light[0].pos.y = g_740c98 * obj->light[0].pos.y;
    obj->light[1].pos = g_77ff30[1];
    *(unsigned int *)&obj->light[1].range = 0x5f000000;
    obj->light[1].pos.x = g_740c94 * obj->light[1].pos.x;
    obj->light[1].pos.y = g_740c98 * obj->light[1].pos.y;
    obj->light[2].pos = g_77ff30[2];
    *(unsigned int *)&obj->light[2].range = 0x5f000000;
    obj->light[2].pos.x = g_740c94 * obj->light[2].pos.x;
    obj->light[2].pos.y = g_740c98 * obj->light[2].pos.y;
    obj->light[3].pos = g_77ff30[3];
    *(unsigned int *)&obj->light[3].range = 0x5f000000;
    obj->light[3].pos.x = g_740c94 * obj->light[3].pos.x;
    obj->light[3].pos.y = g_740c98 * obj->light[3].pos.y;
    obj->light[4].pos = g_77ff30[4];
    *(unsigned int *)&obj->light[4].range = 0;
    obj->light[4].pos.x = g_740c94 * obj->light[4].pos.x;
    obj->light[4].pos.y = g_740c98 * obj->light[4].pos.y;
    obj->light[5].pos = g_77ff30[5];
    *(unsigned int *)&obj->light[5].range = 0;
    obj->light[5].pos.x = g_740c94 * obj->light[5].pos.x;
    obj->light[5].pos.y = g_740c98 * obj->light[5].pos.y;
    FUN_4211f0((Shadow_4211f0 *)obj);
    FUN_440d70();
    return 0;
}
KEEP_FUNCTION(FUN_420e50)

struct Frame_4862c0;
void FUN_4862c0(const Frame_4862c0 *src, int id);

struct TrailVertex_41fdd0
{
    float x;
    float y;
    float z;
    unsigned int color;
    float u;
    float v;
};

struct Edge_41fdd0
{
    Vec3_m4b a;
    Vec3_m4b b;
};

extern float g_5a91b8;
extern float g_750078;
extern float g_750070;
extern float g_750074;

// NONMATCHING: register allocation and block order differ (0.24)
float FUN_41fdd0(const Edge_41fdd0 *cur, const Edge_41fdd0 *last, float len, float alphaA, float alphaB, int mode)
{
    TrailVertex_41fdd0 v[6];
    float dx = cur->a.x - last->a.x;
    float dy = cur->a.y - last->a.y;
    float dz = cur->a.z - last->a.z;
    float d = (float)sqrt(dx * dx + dy * dy + dz * dz) * 0.5f + len;
    unsigned int ca = ((int)(alphaA * g_5a91b8) << 24) | 0xffffff;
    unsigned int cb = ((int)(alphaB * g_5a91b8) << 24) | 0xffffff;
    v[0].x = cur->a.x;
    v[0].y = g_750078 + cur->a.y;
    v[0].z = cur->a.z;
    v[0].color = ca;
    v[0].u = 0.0f;
    v[0].v = len;
    v[1].x = cur->b.x;
    v[1].y = g_750078 + cur->b.y;
    v[1].z = cur->b.z;
    v[1].color = ca;
    v[1].u = 1.0f;
    v[1].v = len;
    v[2].x = last->b.x;
    v[2].y = g_750078 + last->b.y;
    v[2].z = last->b.z;
    v[2].color = cb;
    v[2].u = 1.0f;
    v[2].v = d;
    v[3] = v[0];
    v[4] = v[2];
    v[5].x = last->a.x;
    v[5].y = g_750078 + last->a.y;
    v[5].z = last->a.z;
    v[5].color = cb;
    v[5].u = 0.0f;
    v[5].v = d;
    FUN_4862c0((const Frame_4862c0 *)v, mode);
    return d - (float)(int)d;
}

struct Trail_9174d8
{
    int active;
    float len;
    int alpha;
    Edge_41fdd0 edge;
    int mode;
};

struct Wheel_93444c
{
    Vec3_m4b pos;
    Vec3_m4b normal;
    char pad18[4];
    Vec3_m4b axle;
    char pad2c[0x3c - 0x2c];
    unsigned int flags;
    char pad40[0x5c - 0x40];
};

struct Params_41fb50
{
    char pad0[0xbe0];
    struct
    {
        float width;
        char pad4[0x48];
    } axle[2];
};

struct Car_41fb50
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x2b4 - 8];
    Params_41fb50 *params;
};

struct Slot_41fb50
{
    Car_41fb50 *car;
    char pad4[0x38];
};

extern Slot_41fb50 g_799d18_41fb50[];
extern Trail_9174d8 g_9174d8[4];
extern Wheel_93444c g_93444c[4];
extern unsigned int g_95afa8;

// NONMATCHING: register allocation and block order differ (0.47)
void FUN_41fb50()
{
    Car_41fb50 *lead = g_799d18_41fb50[0].car;
    for (int w = 0; w < 4; w++)
    {
        Trail_9174d8 *tr = &g_9174d8[w];
        Wheel_93444c *wh = &g_93444c[w];
        float dx = tr->edge.a.x - wh->pos.x;
        float dy = tr->edge.a.y - wh->pos.y;
        float dz = tr->edge.a.z - wh->pos.z;
        float dist = (float)sqrt(dx * dx + dy * dy + dz * dz);
        float ex = wh->pos.x - wh->axle.x;
        float ey = wh->pos.y - wh->axle.y;
        float ez = wh->pos.z - wh->axle.z;
        Vec3_m4b c;
        c.x = ey * wh->normal.z - ez * wh->normal.y;
        c.y = ez * wh->normal.x - ex * wh->normal.z;
        c.z = ex * wh->normal.y - ey * wh->normal.x;
        float len = (float)sqrt(c.z * c.z + c.y * c.y + c.x * c.x);
        if (len > 0.0001)
        {
            float s = lead->params->axle[w >> 1].width * 0.5f / len;
            c.x *= s;
            c.y *= s;
            c.z *= s;
        }
        Edge_41fdd0 e;
        e.a.x = c.x + wh->pos.x;
        e.a.y = c.y + wh->pos.y;
        e.a.z = c.z + wh->pos.z;
        e.b.x = wh->pos.x - c.x;
        e.b.y = wh->pos.y - c.y;
        e.b.z = wh->pos.z - c.z;
        if (!(dist > g_750070))
            continue;
        int type = 0;
        unsigned int on = 0;
        unsigned int fl = wh->flags;
        if (fl & 0xc02)
            on = (1 << w) & g_95afa8;
        else if (fl & 0x8004)
        {
            on = 1;
            type = 1;
        }
        else if (fl & 0x18)
        {
            type = 2;
            on = 1;
        }
        if ((lead->flags & 0xc000) && on && type == tr->mode)
        {
            if (tr->active)
            {
                dist = FUN_41fdd0(&e, &tr->edge, tr->len, *(float *)&g_750074, *(float *)&tr->alpha, on);
                tr->alpha = *(int *)&g_750074;
            }
            else
            {
                tr->active = 1;
                tr->alpha = 0;
            }
        }
        else
        {
            if (tr->active)
                dist = FUN_41fdd0(&e, &tr->edge, tr->len, 0.0f, *(float *)&tr->alpha, tr->mode);
            tr->active = 0;
            tr->alpha = 0;
        }
        tr->mode = type;
        tr->len = dist;
        tr->edge = e;
    }
    g_95afa8 = 0;
}

struct LightEnt_407940
{
    int type;
    int kind;
    float diffuse[7];
    float f24[5];
    char pad38[0x44 - 0x38];
    Vec3_m4b dir;
    char pad50[0x84 - 0x50];
    float yaw;
    float pitch;
    float range;
    float f90;
    float f94[3];
};

struct Point_407940
{
    int type;
    int kind;
    char pad8[0x18 - 8];
    float f18[8];
    char pad38[0x50 - 0x38];
    float f50;
    char pad54[4];
    float att0;
    float att1;
    float att2;
    char pad64[0x90 - 0x64];
    float f90;
    float f94[3];
};

struct Spot_407940
{
    int type;
    char pad4[0x44 - 4];
    Vec3_m4b dir;
    char pad50[0x84 - 0x50];
    float yaw;
    float pitch;
    char pad8c[4];
    float f90;
    float f94[3];
};

struct Vec3_44a430;
extern LightEnt_407940 g_899b98[3];
extern Point_407940 g_899d78[6];
extern Spot_407940 g_89a138[6];
extern float g_899c04[6];
extern float g_899ca4[6];
extern float g_899d44[6];
void FUN_44a430(float yaw, float pitch, Vec3_44a430 *v);
void FUN_449f80();

// NONMATCHING: register allocation and block order differ (0.66)
void FUN_407940()
{
    int i;
    for (int pass = 0; pass < 1; pass++)
    {
        for (i = 0; i < 3; i++)
        {
            LightEnt_407940 *l = &g_899b98[i];
            Vec3_m4b v;
            if (pass == 0)
                l->type = 1;
            else
                l->type = 0;
            l->yaw = 0.78539819f;
            l->pitch = -2.3561945f;
            l->kind = 3;
            FUN_44a430(0.78539819f, -2.3561945f, (Vec3_44a430 *)&v);
            l->range = 300.0f;
            l->diffuse[0] = 1.0f;
            l->diffuse[1] = 1.0f;
            l->diffuse[2] = 1.0f;
            l->diffuse[3] = 1.0f;
            l->diffuse[4] = 1.0f;
            l->diffuse[5] = 1.0f;
            l->diffuse[6] = 1.0f;
            l->f24[0] = 0.0f;
            l->f24[1] = 0.0f;
            l->f24[2] = 0.0f;
            l->f24[3] = 0.0f;
            l->f24[4] = 0.0f;
            l->f90 = 1.0f;
            l->f94[0] = 0.0f;
            l->f94[1] = 0.0f;
            l->f94[2] = 0.0f;
            l->dir = v;
        }
    }
    double a = fabs(1.0);
    double b = fabs(0.0);
    for (i = 0; i < 2; i++)
    for (int k = 0; k < 3; k++)
    {
        Point_407940 *p = &g_899d78[i + k * 2];
        p->kind = 1;
        p->f50 = 1.0f;
        p->att0 = 1.0f;
        p->att1 = 1.0f;
        p->att2 = 0.0f;
        p->type = 0;
        if (a < 1.1920929e-07f)
            *(unsigned int *)&p->att0 = 0x34000000;
        if (a < 1.1920929e-07f)
            *(unsigned int *)&p->att1 = 0x34000000;
        if (b < 1.1920929e-07f)
            *(unsigned int *)&p->att2 = 0x34000000;
        p->f18[1] = 0.0f;
        p->f18[2] = 0.0f;
        p->f18[3] = 0.0f;
        p->f18[4] = 0.0f;
        p->f18[5] = 0.0f;
        p->f18[6] = 0.0f;
        p->f18[7] = 0.0f;
        p->f90 = 1.0f;
        p->f94[0] = 0.0f;
        p->f94[1] = 0.0f;
        p->f94[2] = 0.0f;
        p->f18[0] = 0.0f;
    }
    for (i = 0; i < 2; i++)
    for (int k = 0; k < 3; k++)
    {
        Spot_407940 *s = &g_89a138[i + k * 2];
        Vec3_m4b v;
        s->yaw = 1.5707964f;
        s->pitch = 0.0f;
        s->type = 0;
        FUN_44a430(1.5707964f, 0.0f, (Vec3_44a430 *)&v);
        s->f90 = 1.0f;
        s->f94[0] = 0.0f;
        s->f94[1] = 0.0f;
        s->f94[2] = 0.0f;
        s->dir = v;
    }
    g_899c04[0] = 1.0f;
    g_899c04[1] = 1.0f;
    g_899c04[2] = 1.0f;
    g_899c04[3] = 1.0f;
    g_899c04[4] = 1.0f;
    g_899c04[5] = 1.0f;
    g_899ca4[0] = 1.0f;
    g_899ca4[1] = 1.0f;
    g_899ca4[2] = 1.0f;
    g_899ca4[3] = 1.0f;
    g_899ca4[4] = 1.0f;
    g_899ca4[5] = 1.0f;
    g_899d44[0] = 1.0f;
    g_899d44[1] = 1.0f;
    g_899d44[2] = 1.0f;
    g_899d44[3] = 1.0f;
    g_899d44[4] = 1.0f;
    g_899d44[5] = 1.0f;
    g_89bd60_device->SetRenderState(0x89, 1);
    FUN_449f80();
}
KEEP_FUNCTION(FUN_407940)

struct PsCache_40b200
{
    unsigned int key;
    void *shader;
    PsCache_40b200 *next;
};

struct PsPick_40b200
{
    int a;
    int b;
    const unsigned int *tokens;
};

struct Buffer_404700
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual void *__stdcall GetBufferPointer() = 0;
};

extern int g_89bc28[];
extern int g_89bc9c[];
extern int g_89bcc0[];
extern int g_89bcf0[];
extern unsigned int g_89bd14;
extern int g_89bd18;
extern char g_740c9c;
extern void *g_95aee8;
extern PsCache_40b200 *g_95aeec;
extern PsCache_40b200 *g_95aef0;
extern const unsigned int g_61e9c8[];
extern const unsigned int g_61edc8[];
extern const unsigned int g_61f21c[];
extern PsPick_40b200 g_61f560[9];
extern PsPick_40b200 g_61f5d0[9];
extern PsPick_40b200 g_61f320[0x18];
extern PsPick_40b200 g_61f440[0x18];
extern PsPick_40b200 g_61f240[9];
extern PsPick_40b200 g_61f2b0[9];
unsigned int FUN_43a6f0(int seed, const void *data, int size);
void *FUN_5802cf(unsigned int n);
long __stdcall FUN_439382(const unsigned int *tokens, int colorCode, const char *comments, Buffer_404700 **out);

static __forceinline unsigned int *Append_40b200(unsigned int *p, const unsigned int *src)
{
    for (src++; *src != 0xffff; src++)
        *p++ = *src;
    return p;
}

// NONMATCHING: register allocation and block order differ (0.54)
void FUN_40b200()
{
    unsigned int buf[0x66];
    unsigned int key = FUN_43a6f0(1, g_89bc28, 0x108);
    PsCache_40b200 *c;
    for (c = g_95aeec; c; c = c->next)
    {
        if (c->key == key)
        {
            g_95aee8 = c->shader;
            return;
        }
    }
    char alt = g_740c9c;
    buf[0] = alt ? 0xffff0104 : 0xffff0101;
    unsigned int *p = &buf[1];
    PsPick_40b200 *sel;
    int i;
    if (!alt)
    {
        const unsigned int *src = g_61e9c8;
        do
            *p++ = *src++;
        while (*src != 0xffff);
        sel = g_61f560;
    }
    else
        sel = g_61f5d0;
    for (i = 0; i < 9; i++)
    {
        if (sel[i].a == g_89bd18)
        {
            p = Append_40b200(p, sel[i].tokens);
            break;
        }
    }
    int n = g_89bd14 & 0xf;
    for (int s = 0; s < n; s++)
    {
        PsPick_40b200 *t1 = alt ? g_61f440 : g_61f320;
        int v = g_89bcf0[s];
        if ((v & 0xf0) == 0x50)
            continue;
        for (i = 0; i < 0x18; i++)
        {
            if (t1[i].a == g_89bcc0[s] && t1[i].b == v)
            {
                p = Append_40b200(p, t1[i].tokens);
                break;
            }
        }
        PsPick_40b200 *t2 = g_740c9c ? g_61f2b0 : g_61f240;
        for (i = 0; i < 9; i++)
        {
            if (t2[i].a == g_89bc28[s] && t2[i].b == g_89bc9c[s])
            {
                p = Append_40b200(p, t2[i].tokens);
                break;
            }
        }
        alt = g_740c9c;
    }
    const unsigned int *tail = alt ? g_61f21c : g_61edc8;
    unsigned int t;
    do
    {
        t = *tail++;
        *p++ = t;
    } while (t != 0xffff);
    c = (PsCache_40b200 *)FUN_5802cf(0xc);
    c->key = key;
    c->next = 0;
    if (g_89bd60_device->CreatePixelShader((const DWORD *)buf, &c->shader))
    {
        Buffer_404700 *dump = 0;
        FUN_439382(buf, 0, 0, &dump);
        dump->GetBufferPointer();
        dump->Release();
    }
    g_95aee8 = c->shader;
    if (!g_95aeec)
    {
        g_95aeec = c;
        g_95aef0 = c;
    }
    else
    {
        g_95aef0->next = c;
        g_95aef0 = c;
    }
}

struct Wheel_934448
{
    float dist;
    Vec3_m4b pos;
    Vec3_m4b normal;
    Vec3_m4b prev;
    Vec3_m4b ground;
    float height;
    float grip;
    float slide;
    unsigned int flags;
    unsigned int prevFlags;
    short timer;
    char pad4a[2];
    int f4c;
    char pad50[0x5c - 0x50];
};

struct CarWheels_934448
{
    Wheel_934448 w[4];
};

struct Model_4866c0
{
    char ***inner;
};

struct Car_41c190
{
    char pad0[0x11];
    signed char model;
    char pad12[0xb0 - 0x12];
    Mat_m4b mat;
    char padf0[0x324 - 0xf0];
    int kind;
    char pad328[0xd34 - 0x328];
    short wd34;
};

struct Slot_41c190
{
    Car_41c190 *car;
    char pad4[0x38];
};

extern CarWheels_934448 g_934448[];
extern Slot_41c190 g_799d18_41c190[];
extern unsigned char g_79fb50[];
Model_4866c0 *FUN_4866c0(int i);
Vec3_m4b *__stdcall FUN_43939a(Vec3_m4b *out, const Vec3_m4b *v, const Mat_m4b *m);
float __fastcall FUN_4493a0(int v);
float FUN_449390(float x);

// NONMATCHING: register allocation and block order differ (0.63)
void FUN_41c190()
{
    for (int i = 1; i < 0x18; i++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        Car_41c190 *car = g_799d18_41c190[i].car;
        Wheel_934448 *w = g_934448[i].w;
        int k;
        for (k = 0; k < 4; k++)
        {
            w[k].prevFlags = w[k].flags;
            w[k].prev = w[k].pos;
        }
        char *m = **FUN_4866c0(car->model)->inner;
        if (++g_89b568_m4b < g_89b56c_m4b)
        {
            g_89b564_m4b++;
            *g_89b564_m4b = car->mat;
        }
        FUN_43939a(&w[0].pos, (const Vec3_m4b *)(m + 0x3c), g_89b564_m4b);
        FUN_43939a(&w[1].pos, (const Vec3_m4b *)(m + 0x4c), g_89b564_m4b);
        FUN_43939a(&w[2].pos, (const Vec3_m4b *)(m + 0x5c), g_89b564_m4b);
        FUN_43939a(&w[3].pos, (const Vec3_m4b *)(m + 0x6c), g_89b564_m4b);
        if (--g_89b568_m4b >= 0)
            g_89b564_m4b--;
        for (k = 0; k < 4; k++)
        {
            Wheel_934448 *e = &w[k];
            e->height = e->pos.y;
            float dx = e->prev.x - e->pos.x;
            float dy = e->prev.y - e->pos.y;
            float dz = e->prev.z - e->pos.z;
            e->normal.x = 0.0f;
            e->normal.y = 1.0f;
            e->normal.z = 0.0f;
            e->timer = 0;
            e->dist = (float)sqrt(dz * dz + dy * dy + dx * dx);
            if (car->kind == 5 || car->kind == 6)
            {
                if (FUN_449390(FUN_4493a0(car->wd34) * 0.0054931641f) < 10.0f)
                {
                    e->grip = 0.0f;
                    e->slide = 1.0f;
                }
                else
                {
                    e->grip = 1.0f;
                    e->slide = 0.0f;
                }
            }
            else
            {
                e->grip = 0.0f;
                e->slide = 1.0f;
            }
            e->ground = *(Vec3_m4b *)&car->mat.m[8];
            e->f4c = 0;
        }
        w[0].flags = 2;
        w[1].flags = 2;
        w[2].flags = 2;
        w[3].flags = 2;
    }
}

struct Rect_420b80
{
    int pitch;
    void *bits;
};

struct Surface_420b80
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual HRESULT __stdcall GetContainer(void *, void **) = 0;
    virtual HRESULT __stdcall GetDesc(void *) = 0;
    virtual HRESULT __stdcall LockRect(Rect_420b80 *rect, const void *area, DWORD flags) = 0;
    virtual HRESULT __stdcall UnlockRect() = 0;
};

struct Cube_420b80
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual DWORD __stdcall SetLOD(DWORD) = 0;
    virtual DWORD __stdcall GetLOD() = 0;
    virtual DWORD __stdcall GetLevelCount() = 0;
    virtual HRESULT __stdcall SetAutoGenFilterType(int) = 0;
    virtual int __stdcall GetAutoGenFilterType() = 0;
    virtual void __stdcall GenerateMipSubLevels() = 0;
    virtual HRESULT __stdcall GetLevelDesc(unsigned int, void *) = 0;
    virtual HRESULT __stdcall GetCubeMapSurface(int face, unsigned int level, Surface_420b80 **out) = 0;
};

struct Alloc_440cd0
{
    void *mem;
    int kind;
};

void FUN_440cd0(Alloc_440cd0 **pp);
void FUN_49a650_t(Alloc_440cd0 *p);

// NONMATCHING: register allocation and block order differ (0.79)
int FUN_420b80(unsigned int size, void **cube)
{
    Cube_420b80 **out = (Cube_420b80 **)cube;
    if (g_89bd60_device->CreateCubeTexture(size, 1, 0, 0x16, 1, cube, 0) < 0)
        return 0x80004005;
    FUN_440d10(0);
    FUN_440d50(1);
    unsigned int bytes = size * size * 4;
    char *mem = (char *)FUN_580253(bytes + 8);
    Alloc_440cd0 *pool = (Alloc_440cd0 *)(mem + bytes);
    pool->mem = mem;
    pool->kind = 4;
    FUN_440d30();
    FUN_440d70();
    FUN_49a650_t(pool);
    FUN_49a650_t(pool);
    unsigned int *data = (unsigned int *)pool->mem;
    for (unsigned int face = 0; face < 6; face++)
    {
        Surface_420b80 *surf;
        (*out)->GetCubeMapSurface(face, 0, &surf);
        unsigned int *p = data;
        for (unsigned int y = 0; y < size; y++)
        {
            float fy = (float)y / (float)(size - 1) * 2.0f - 1.0f;
            for (unsigned int x = 0; x < size; x++)
            {
                float fx = (float)x / (float)(size - 1) * 2.0f - 1.0f;
                Vec3_m4b v;
                switch (face)
                {
                case 0:
                    v.x = 1.0f;
                    v.y = -fy;
                    v.z = -fx;
                    break;
                case 1:
                    v.x = -1.0f;
                    v.y = -fy;
                    v.z = fx;
                    break;
                case 2:
                    v.x = fx;
                    v.y = 1.0f;
                    v.z = fy;
                    break;
                case 3:
                    v.x = fx;
                    v.y = -1.0f;
                    v.z = -fy;
                    break;
                case 4:
                    v.x = fx;
                    v.z = 1.0f;
                    v.y = -fy;
                    break;
                case 5:
                    v.z = -1.0f;
                    v.x = -fx;
                    v.y = -fy;
                    break;
                }
                FUN_4393e8((float *)&v, (const float *)&v);
                unsigned int c = (int)((v.x + 1.0f) * 127.5f) | 0xffffff00;
                c = (c << 8) | (int)((v.y + 1.0f) * 127.5f);
                c = (c << 8) | (int)((v.z + 1.0f) * 127.5f);
                *p++ = c;
            }
        }
        Rect_420b80 rect;
        surf->LockRect(&rect, 0, 0);
        memcpy(rect.bits, data, bytes);
        surf->UnlockRect();
        surf->Release();
    }
    FUN_440cd0(&pool);
    return 0;
}

struct Obj_424bf0
{
    char pad0[0x5c];
    int block;
    int kind;
    short line;
    char pad66[2];
    int key;
};

struct Obj_424b50;
struct Obj_424b90;
struct Object_424c60;
struct Slot_424c80
{
    Obj_424bf0 *car;
    char pad4[0x38];
};

extern Slot_424c80 g_799d18_424c80[];
extern int g_78026c;
extern int g_956114;
extern int g_95611c;
extern int g_956120;
extern int g_95b208;
extern int g_95b20c;
int FUN_424bf0(const Obj_424bf0 *o);
int FUN_424b50(const Obj_424b50 *o);
int FUN_424b90(Obj_424b90 *o);
int FUN_424c60(Object_424c60 *o);
int FUN_450570();
int FUN_44b800();
short FUN_44dd90(int key, int which);
short FUN_44dd60(int key, int which);
bool FUN_44b7b0(int v);
int FUN_44c940(int key);

// NONMATCHING: register allocation and block order differ (0.78)
void FUN_424c80()
{
    if ((g_79fb50[0] & 3) != 2)
        return;
    Obj_424bf0 *car = g_799d18_424c80[0].car;
    switch (g_78026c)
    {
    case 13:
        if (FUN_424bf0(car))
        {
            if (!g_956114)
            {
                g_956114 = 1;
                g_95b208 = 0x7f;
                g_95b20c = 0x50;
            }
        }
        else
        {
            g_95b208 = 0;
            g_95b20c = 0;
        }
        return;
    case 16:
    {
        int vol = 0;
        int pan = 0;
        if (!FUN_44c940(car->key))
        {
            if (FUN_424bf0(car))
            {
                pan = 0x50;
                if (car->block == 0 && car->line < 0x50)
                {
                    int n = FUN_450570();
                    int v = (int)((80.0f - (float)car->line) * 1.5875f);
                    vol = v;
                    if (n > 0x4b0 && n < 0x5dc)
                        vol = (int)((float)(0x5dc - n) * 0.0033333334f * (float)v);
                }
                else if (FUN_44b800() && car->block == 1)
                {
                    int m = FUN_44dd90(car->key, 1) - 0x14;
                    int line = car->line;
                    if (m < line)
                        vol = (int)((float)(line - m) * 0.050000001f * 127.0f);
                }
            }
        }
        else if (FUN_44b7b0(0) && car->block == 0)
        {
            if (!FUN_424b50((const Obj_424b50 *)car))
            {
                pan = 0x50;
                int m = FUN_44dd60(car->key, 0) - 0x32;
                int line = car->line;
                if (m < line)
                    vol = (int)((float)(line - m) * 0.02f * 127.0f);
            }
        }
        else if (FUN_424c60((Object_424c60 *)car))
        {
            pan = 0x50;
            if (car->block == 0)
            {
                int m = FUN_44dd60(car->key, 0) - 10;
                int line = car->line;
                if (m < line)
                    vol = (int)((float)(line - m) * 0.1f * 127.0f);
            }
            else if (car->line < 5)
                vol = (int)((5.0f - (float)car->line) * 0.2f * 127.0f);
        }
        g_95b208 = vol;
        g_95b20c = pan;
        return;
    }
    case 19:
        if (!g_95611c)
        {
            g_95611c = 1;
            if (FUN_424b50((const Obj_424b50 *)car))
            {
                g_95b208 = 0;
                g_95b20c = 0;
            }
            else
            {
                g_95b208 = 0x7f;
                g_95b20c = 0x50;
            }
        }
        return;
    case 24:
        if (!g_956120)
        {
            g_956120 = 1;
            if (FUN_424b90((Obj_424b90 *)car))
            {
                g_95b208 = 0;
                g_95b20c = 0;
            }
            else
            {
                g_95b208 = 0x3f;
                g_95b20c = 0x50;
            }
        }
        return;
    }
}
KEEP_FUNCTION(FUN_424c80)

struct Tex_4152e0
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual DWORD __stdcall SetLOD(DWORD) = 0;
    virtual DWORD __stdcall GetLOD() = 0;
    virtual DWORD __stdcall GetLevelCount() = 0;
    virtual HRESULT __stdcall SetAutoGenFilterType(int) = 0;
    virtual int __stdcall GetAutoGenFilterType() = 0;
    virtual void __stdcall GenerateMipSubLevels() = 0;
    virtual HRESULT __stdcall GetLevelDesc(unsigned int, void *) = 0;
    virtual HRESULT __stdcall GetSurfaceLevel(unsigned int level, Surface_420b80 **out) = 0;
};

struct Vec4_4152e0
{
    float x;
    float y;
    float z;
    float w;
};

struct StateSave_893d20
{
    DWORD saved[0x18e];
    char dirty[0x100];
};

extern float g_8a8c20;
extern float g_8a8c24;
extern float g_8a8c28;
extern float g_8a8c2c;
extern float g_8a8c30;
extern float g_8a8c34;
extern float g_8a8c38;
extern float g_8a8c3c;
extern Tex_4152e0 *g_8a8c10;
extern Tex_4152e0 *g_8a8c08;
extern Tex_4152e0 *g_8a8c68;
extern Tex_4152e0 *g_8a8c68_a[2];
extern void *g_8a8c14;
extern void *g_8a8c70;
extern StateSave_893d20 *g_893d20;
extern char g_6236b0[];
int FUN_406a70(void *target, void *depth);
void FUN_406870(DWORD state);
int FUN_406af0();

static __forceinline void Zero_4152e0(DWORD state, DWORD *v)
{
    g_89bd60_device->GetRenderState(state, v);
    if (*v)
        g_89bd60_device->SetRenderState(state, 0);
    g_893d20->saved[state] = *v;
    g_893d20->dirty[state] = 1;
}

// NONMATCHING: register allocation and block order differ (0.95)
void FUN_4152e0()
{
    Surface_420b80 *surf;
    DWORD v;
    Vec3_m4b n;
    Vec4_4152e0 a;
    Vec4_4152e0 c;
    Vec4_4152e0 d;
    Vec4_4152e0 e;
    Vec4_4152e0 f;
    float sat = g_8a8c20 * 0.125f;
    n.x = g_8a8c24;
    n.y = g_8a8c28;
    a.x = g_8a8c24 * sat + 0.5f;
    e.x = 0.0f;
    e.y = 0.0f;
    a.y = g_8a8c28 * sat + 0.5f;
    e.z = 0.0f;
    e.w = 0.0f;
    f.x = 1.0f;
    f.y = 1.0f;
    f.z = 1.0f;
    f.w = 0.5f;
    a.w = 1.0f;
    a.z = g_8a8c2c * sat + 0.5f;
    n.z = g_8a8c2c;
    FUN_4393e8((float *)&n, (const float *)&n);
    c.x = (n.x + 1.0f) * 0.5f;
    c.w = 1.0f;
    d.w = 0.0f;
    c.y = (n.y + 1.0f) * 0.5f;
    c.z = (n.z + 1.0f) * 0.5f;
    d.x = g_8a8c34 * g_8a8c30 * 0.25f;
    d.y = g_8a8c38 * g_8a8c30 * 0.25f;
    d.z = g_8a8c3c * g_8a8c30 * 0.25f;
    g_8a8c10->GetSurfaceLevel(0, &surf);
    FUN_406a70(surf, 0);
    Zero_4152e0(0x1b, &v);
    Zero_4152e0(0xf, &v);
    g_89bd60_device->SetTexture(0, g_8a8c14);
    g_89bd60_device->SetFVF(0x144);
    g_89bd60_device->SetPixelShader(g_8a8c70);
    g_89bd60_device->SetPixelShaderConstantF(0, &a.x, 1);
    g_89bd60_device->SetPixelShaderConstantF(1, &c.x, 1);
    g_89bd60_device->SetPixelShaderConstantF(2, &d.x, 1);
    g_89bd60_device->SetPixelShaderConstantF(6, &e.x, 1);
    g_89bd60_device->SetPixelShaderConstantF(7, &f.x, 1);
    g_89bd60_device->DrawPrimitiveUP(5, 2, g_6236b0, 0x1c);
    g_89bd60_device->SetPixelShader(0);
    g_89bd60_device->SetTexture(0, 0);
    FUN_406870(0xf);
    FUN_406870(0x1b);
    FUN_406af0();
    Surface_420b80 *dst;
    g_8a8c68->GetSurfaceLevel(0, &dst);
    g_89bd60_device->StretchRect(surf, 0, dst, 0, 0);
    dst->Release();
    surf->Release();
    g_8a8c08 = g_8a8c10;
}


struct BlurQuad_415630
{
    float v[4][13];
};

extern float g_8a8c40_f;
extern int g_8a8c40;
extern float g_8a8c44;
extern float g_8a8c48;
extern float g_8a8c4c;
extern float g_740c8c;
extern void *g_8a8c64;
extern BlurQuad_415630 g_623720;
void FUN_449a60(void *dst, const void *src, unsigned int n);

static __forceinline void Push_415630(DWORD state, DWORD value)
{
    DWORD v;
    g_89bd60_device->GetRenderState(state, &v);
    if (v != value)
        g_89bd60_device->SetRenderState(state, value);
    g_893d20->saved[state] = v;
    g_893d20->dirty[state] = 1;
}

static __forceinline void Pop_415630(DWORD state)
{
    DWORD v;
    DWORD old = g_893d20->saved[state];
    g_89bd60_device->GetRenderState(state, &v);
    if (old != v)
        g_89bd60_device->SetRenderState(state, old);
    g_893d20->dirty[state] = 0;
}

static __forceinline void Shift_415630(float *uv, float d)
{
    uv[0] -= d;
    uv[1] -= d;
    uv[2] += d;
    uv[3] -= d;
    uv[4] += d;
    uv[5] += d;
    uv[6] -= d;
    uv[7] += d;
}

// NONMATCHING: register allocation and block order differ (0.65)
void FUN_415630()
{
    void *rt;
    void *ds;
    char vp[0x18];
    Surface_420b80 *surf[2];
    BlurQuad_415630 quad;
    DWORD v;
    g_89bd60_device->GetRenderTarget(0, &rt);
    g_89bd60_device->GetDepthStencilSurface(&ds);
    g_89bd60_device->GetViewport(vp);
    g_8a8c68_a[0]->GetSurfaceLevel(0, &surf[0]);
    g_8a8c68_a[1]->GetSurfaceLevel(0, &surf[1]);
    IDirect3DDevice9 *dev = g_89bd60_device;
    FUN_449a60(&quad, &g_623720, 0xd0);
    Push_415630(0x1b, 1);
    Push_415630(0xab, 1);
    Push_415630(0x13, 2);
    Push_415630(0x14, 0xe);
    Push_415630(0xc1, 0);
    DWORD s;
    for (s = 0; s < 4; s++)
    {
        g_89bd60_device->GetSamplerState(s, 1, &v);
        if (v != 3)
            g_89bd60_device->SetSamplerState(s, 1, 3);
        g_89bd60_device->GetSamplerState(s, 2, &v);
        if (v != 3)
            g_89bd60_device->SetSamplerState(s, 2, 3);
        g_89bd60_device->GetTextureStageState(s, 0xb, &v);
        if (s != v)
            g_89bd60_device->SetTextureStageState(s, 0xb, s);
        g_89bd60_device->GetTextureStageState(s, 0x18, &v);
        if (v)
            g_89bd60_device->SetTextureStageState(s, 0x18, 0);
    }
    g_89bd60_device->SetFVF(0x444);
    g_89bd60_device->SetPixelShader(g_8a8c64);
    float step = g_8a8c44 / g_740c8c;
    int cur = 0;
    if (g_8a8c40 > 1)
    {
        unsigned int gray = (int)(g_8a8c4c * g_5a91b8) & 0xff;
        gray = (((gray << 8) | gray) << 8) | gray;
        for (int k = 1; k < g_8a8c40; k++)
        {
            g_89bd60_device->SetTexture(0, g_8a8c68_a[cur]);
            g_89bd60_device->SetTexture(1, g_8a8c68_a[cur]);
            g_89bd60_device->SetTexture(2, g_8a8c68_a[cur]);
            g_89bd60_device->SetTexture(3, g_8a8c68_a[cur]);
            cur ^= 1;
            g_89bd60_device->SetRenderTarget(0, surf[cur]);
            g_89bd60_device->SetDepthStencilSurface(0);
            float w[4];
            w[0] = 0.25f;
            w[1] = 0.25f;
            w[2] = 0.25f;
            w[3] = 0.25f;
            g_89bd60_device->SetPixelShaderConstantF(7, w, 1);
            Shift_415630(&quad.v[0][6], step);
            Shift_415630(&quad.v[1][6], step);
            Shift_415630(&quad.v[2][6], step);
            Shift_415630(&quad.v[3][6], step);
            dev->DrawPrimitiveUP(5, 2, &quad, 0x34);
            step = g_8a8c48 / g_740c8c + step;
            g_89bd60_device->GetRenderState(0xc1, &v);
            if (gray != v)
                g_89bd60_device->SetRenderState(0xc1, gray);
        }
    }
    g_89bd60_device->SetPixelShader(0);
    g_89bd60_device->SetTexture(0, 0);
    g_89bd60_device->SetTexture(1, 0);
    g_89bd60_device->SetTexture(2, 0);
    g_89bd60_device->SetTexture(3, 0);
    Pop_415630(0x1b);
    Pop_415630(0xab);
    Pop_415630(0x13);
    Pop_415630(0x14);
    Pop_415630(0xc1);
    g_89bd60_device->SetRenderTarget(0, rt);
    g_89bd60_device->SetDepthStencilSurface(ds);
    g_89bd60_device->SetViewport(vp);
    ((Surface_420b80 *)rt)->Release();
    ((Surface_420b80 *)ds)->Release();
    surf[0]->Release();
    surf[1]->Release();
    g_8a8c08 = g_8a8c68_a[cur];
}

struct Pad_8606d4
{
    char pad0[5];
    char present;
    char pad6[0x4c - 6];
    unsigned int mask;
    unsigned int down;
    char pad54[0xb0 - 0x54];
    int analog[14];
    char pade8[0x1b0 - 0xe8];
    int axis[4];
};

extern int g_95aec4;
extern int g_7398d4;
extern Pad_8606d4 *g_8606d4[];

static __forceinline unsigned int Axis_407070(int x, unsigned int prev, unsigned int pos, unsigned int neg)
{
    unsigned int r = 0;
    if (x)
    {
        if (prev & pos)
        {
            if ((float)x < 12287.625f)
                r = 0;
            else
                r = pos;
        }
        else if ((float)x > 24575.25f)
            r = pos;
    }
    unsigned int s;
    if (prev & neg)
        s = (float)x > -12287.625f ? 0 : neg;
    else
        s = (float)x < -24575.25f ? neg : 0;
    return r | s;
}

// NONMATCHING: register allocation and block order differ (0.65)
unsigned int FUN_407070(unsigned int prev)
{
    unsigned int r = 0;
    for (int j = 0; j < g_95aec4; j++)
    {
        if (j != g_7398d4 && j != g_95aec4 - 1)
            continue;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x100)
            r |= 0x40;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x200)
            r |= 0x20;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x400)
            r |= 0x100;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x800)
            r |= 0x80;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x1000)
            r |= 1;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x2000)
            r |= 0x200;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x4000)
            r |= 0x100000;
        if (((*g_8606d4[j]).down & (*g_8606d4[j]).mask) & 0x8000)
            r |= 0x8000000;
        r |= Axis_407070((*g_8606d4[j]).axis[0], prev, 0x40000, 0x80000);
        r |= Axis_407070((*g_8606d4[j]).axis[1], prev, 0x10000, 0x20000);
        r |= Axis_407070((*g_8606d4[j]).axis[2], prev, 0x2000000, 0x4000000);
        r |= Axis_407070((*g_8606d4[j]).axis[3], prev, 0x800000, 0x1000000);
        r |= Axis_407070((*g_8606d4[j]).axis[3], prev, 2, 4);
        if ((*g_8606d4[j]).analog[0] > 0x1e)
            r |= 2;
        if ((*g_8606d4[j]).analog[1] > 0x1e)
            r |= 4;
        if ((*g_8606d4[j]).analog[2] > 0x1e)
            r |= 8;
        if ((*g_8606d4[j]).analog[3] > 0x1e)
            r |= 0x10;
        if ((*g_8606d4[j]).analog[4] > 0x1e)
            r |= 0x800;
        if ((*g_8606d4[j]).analog[5] > 0x1e)
            r |= 0x400;
        if ((*g_8606d4[j]).analog[6] > 0x1e)
            r |= 0x1000;
        if ((*g_8606d4[j]).analog[7] > 0x1e)
            r |= 0x2000;
    }
    return r;
}

extern unsigned int g_8999c4;
extern unsigned int g_8999c8;
extern unsigned int g_8999cc;
extern unsigned int g_8999d0;
extern unsigned int g_8999d4;
extern unsigned short g_899a54[26];

static __forceinline unsigned short Max_407430(unsigned short cur, int v)
{
    if ((int)cur > v)
        v = cur;
    return (unsigned short)v;
}

static __forceinline void AbsMax_407430(unsigned short *cur, int v)
{
    if (abs((int)*cur) < abs(v))
        *cur = (unsigned short)v;
}

// NONMATCHING: register allocation and block order differ (0.63)
void FUN_407430()
{
    unsigned int prev = g_8999c4;
    unsigned int cur = FUN_407070(prev);
    g_8999d4 = cur;
    g_8999c4 = cur;
    unsigned int pressed = ~prev & cur;
    g_8999cc = ~cur & prev;
    for (int k = 0; k < 13; k++)
        ((unsigned int *)g_899a54)[k] = 0;
    g_8999c8 = pressed;
    g_8999d0 ^= pressed;
    for (int j = 0; j < g_95aec4; j++)
    {
        Pad_8606d4 *d = g_8606d4[j];
        if (!d->present)
            continue;
        g_899a54[1] = Max_407430(g_899a54[1], d->analog[0]);
        g_899a54[2] = Max_407430(g_899a54[2], d->analog[1]);
        g_899a54[3] = Max_407430(g_899a54[3], d->analog[2]);
        g_899a54[4] = Max_407430(g_899a54[4], d->analog[3]);
        g_899a54[11] = Max_407430(g_899a54[11], d->analog[4]);
        g_899a54[10] = Max_407430(g_899a54[10], d->analog[5]);
        g_899a54[12] = Max_407430(g_899a54[12], d->analog[6]);
        g_899a54[13] = Max_407430(g_899a54[13], d->analog[7]);
        g_899a54[6] = Max_407430(g_899a54[6], d->analog[8]);
        g_899a54[5] = Max_407430(g_899a54[5], d->analog[9]);
        g_899a54[8] = Max_407430(g_899a54[8], d->analog[10]);
        g_899a54[7] = Max_407430(g_899a54[7], d->analog[11]);
        g_899a54[0] = Max_407430(g_899a54[0], d->analog[12]);
        g_899a54[9] = Max_407430(g_899a54[9], d->analog[13]);
        AbsMax_407430(&g_899a54[14], d->axis[0]);
        AbsMax_407430(&g_899a54[15], d->axis[1]);
        AbsMax_407430(&g_899a54[21], d->axis[2]);
        AbsMax_407430(&g_899a54[22], d->axis[3]);
        if (d->axis[3] > 0)
        {
            unsigned short v = (unsigned short)(int)((float)d->axis[3] * 3.0518509e-05f * g_5a91b8);
            if (g_899a54[1] > v)
                v = g_899a54[1];
            g_899a54[1] = v;
            v = (unsigned short)(int)((float)d->axis[3] * 3.0518509e-05f * g_5a91b8);
            if (g_899a54[23] > v)
                v = g_899a54[23];
            g_899a54[23] = v;
        }
        if (d->axis[3] < 0)
        {
            unsigned short v = (unsigned short)(int)((float)-d->axis[3] * 3.0517578e-05f * g_5a91b8);
            if (g_899a54[2] > v)
                v = g_899a54[2];
            g_899a54[2] = v;
            v = (unsigned short)(int)((float)-d->axis[3] * 3.0517578e-05f * g_5a91b8);
            if (g_899a54[24] > v)
                v = g_899a54[24];
            g_899a54[24] = v;
        }
    }
}

struct Particle_418910
{
    int state;
    Vec3_m4b pos;
    char pad10[0x38 - 0x10];
    unsigned int color;
    float size;
    char pad40[0x50 - 0x40];
};

struct Emitter_418910
{
    char pad0[4];
    unsigned int count;
    char pad8[0x44 - 8];
    float scale;
    char pad48[0x50 - 0x48];
    void *tex;
    char pad54[0x70 - 0x54];
    DWORD src;
    DWORD dst;
};

struct Sprite_74f708
{
    float x;
    float y;
    float z;
    float rhw;
    unsigned int color;
    float u;
    float v;
};

extern Mat_m4b g_95d8a0_m4b;
extern Mat_m4b g_95d860_m4b;
extern float g_740c8c;
extern float g_740c90;
extern float g_74f7bc;
extern float g_74f7c0;
extern Sprite_74f708 g_74f708[4];
Vec3_m4b *__stdcall FUN_4393b2(float *out, const float *v, const Mat_m4b *m);

static __forceinline void SetRS_m4b(DWORD state, DWORD value)
{
    DWORD v;
    g_89bd60_device->GetRenderState(state, &v);
    if (v != value)
        g_89bd60_device->SetRenderState(state, value);
}

// NONMATCHING: register allocation and block order differ (0.95)
int FUN_418910(Particle_418910 *p, Emitter_418910 *em)
{
    void *tex = em->tex;
    float v[4];
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    v[3] = 1.0f;
    int count = 0;
    if (++g_89b568_m4b < g_89b56c_m4b)
    {
        g_89b564_m4b++;
        *g_89b564_m4b = g_95d8a0_m4b;
    }
    FUN_4393b2(v, v, g_89b564_m4b);
    float scale = v[0];
    FUN_439394(g_89b564_m4b, &g_95d860_m4b, g_89b564_m4b);
    FUN_439394(g_89b564_m4b, g_89b564_m4b - 1, g_89b564_m4b);
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x144);
    g_89bd60_device->SetTexture(0, tex);
    SetRS_m4b(0x16, 1);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(0x13, em->src);
    SetRS_m4b(0x14, em->dst);
    SetRS_m4b(7, 1);
    SetRS_m4b(0xe, 0);
    for (unsigned int i = 0; i < em->count; i++, p++)
    {
        if (p->state >= 0)
            continue;
        v[0] = p->pos.x;
        v[1] = p->pos.y;
        v[2] = p->pos.z;
        v[3] = 1.0f;
        FUN_4393b2(v, v, g_89b564_m4b);
        if (!(v[3] > 0.0f))
            continue;
        float iw = 1.0f / v[3];
        float sx = g_740c8c * v[0] * iw + g_740c8c;
        float sy = -(g_740c90 * v[1]) * iw + g_740c90;
        float s = p->size * em->scale * g_740c8c * iw * scale;
        if (s > g_74f7bc)
            s = (s - g_74f7bc) * g_74f7c0 + g_74f7bc;
        unsigned int color = p->color;
        float z = iw * v[2];
        g_74f708[3].z = z;
        g_74f708[3].color = color;
        g_74f708[2].z = z;
        g_74f708[2].color = color;
        g_74f708[1].z = z;
        g_74f708[1].color = color;
        g_74f708[0].z = z;
        g_74f708[0].color = color;
        g_74f708[0].x = sx - s;
        g_74f708[0].y = sy - s;
        g_74f708[1].x = sx + s;
        g_74f708[1].y = sy - s;
        g_74f708[2].x = sx + s;
        g_74f708[2].y = sy + s;
        g_74f708[3].y = sy + s;
        g_74f708[3].x = sx - s;
        g_89bd60_device->DrawPrimitiveUP(5, 2, g_74f708, 0x1c);
        count++;
    }
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    g_89bd60_device->SetTexture(0, 0);
    return count;
}
KEEP_FUNCTION(FUN_418910)

struct Particle_418cf0
{
    int state;
    Vec3_m4b pos;
    char pad10[0x38 - 0x10];
    unsigned int color;
    float size;
    float u0;
    float v0;
    float u1;
    float v1;
};

extern Sprite_74f708 g_8bc2f8[];
extern Sprite_74f708 g_8d1378[];

// NONMATCHING: register allocation and block order differ (0.70)
int FUN_418cf0(Particle_418cf0 *p, Emitter_418910 *em)
{
    void *tex = em->tex;
    float v[4];
    v[3] = 1.0f;
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    int count = 0;
    if (++g_89b568_m4b < g_89b56c_m4b)
    {
        g_89b564_m4b++;
        *g_89b564_m4b = g_95d8a0_m4b;
    }
    FUN_4393b2(v, v, g_89b564_m4b);
    float scale = v[0];
    FUN_439394(g_89b564_m4b, &g_95d860_m4b, g_89b564_m4b);
    FUN_439394(g_89b564_m4b, g_89b564_m4b - 1, g_89b564_m4b);
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x144);
    g_89bd60_device->SetTexture(0, tex);
    SetRS_m4b(0x16, 1);
    SetRS_m4b(0x18, 0x80);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(0x13, em->src);
    SetRS_m4b(0x14, em->dst);
    SetRS_m4b(7, 1);
    SetRS_m4b(0xe, 1);
    SetRS_m4b(0xa8, 7);
    Sprite_74f708 *out = g_8bc2f8;
    for (unsigned int i = 0; i < em->count; i++, p++)
    {
        if (p->state >= 0)
            continue;
        v[0] = p->pos.x;
        v[1] = p->pos.y;
        v[2] = p->pos.z;
        v[3] = 1.0f;
        FUN_4393b2(v, v, g_89b564_m4b);
        if (!(v[3] > 0.0f))
            continue;
        float iw = 1.0f / v[3];
        float sx = g_740c8c * v[0] * iw + g_740c8c;
        float sy = -(g_740c90 * v[1]) * iw + g_740c90;
        float s = p->size * em->scale * g_740c8c * iw * scale;
        if (s > g_74f7bc)
            s = (s - g_74f7bc) * g_74f7c0 + g_74f7bc;
        unsigned int color = p->color;
        float z = iw * v[2];
        for (int k = 5; k >= 0; k--)
        {
            out[k].color = color;
            out[k].z = z;
            out[k].rhw = 1.0f;
        }
        out[0].x = sx - s;
        out[0].y = sy - s;
        out[0].u = p->u0;
        out[0].v = p->v0;
        out[4].y = sy + s;
        out[1].x = sx - s;
        out[4].x = sx - s;
        out[1].y = sy + s;
        out[1].u = p->u1;
        out[4].u = p->u1;
        out[1].v = p->v0;
        out[4].v = p->v0;
        out[3].x = sx + s;
        out[2].y = sy - s;
        out[3].y = sy - s;
        out[2].x = sx + s;
        out[2].u = p->u0;
        out[3].u = p->u0;
        out[2].v = p->v1;
        out[3].v = p->v1;
        out[5].x = sx + s;
        out[5].y = sy + s;
        out[5].u = p->u1;
        out[5].v = p->v1;
        out += 6;
        count++;
        if (out == g_8d1378)
            break;
    }
    if (count)
        g_89bd60_device->DrawPrimitiveUP(4, count * 2, g_8bc2f8, 0x1c);
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    SetRS_m4b(0xa8, 0xf);
    SetRS_m4b(0xf, 1);
    g_89bd60_device->SetTexture(0, 0);
    return count;
}
KEEP_FUNCTION(FUN_418cf0)

struct Particle_419210
{
    int state;
    Vec3_m4b pos;
    char pad10[0x20 - 0x10];
    float size;
    unsigned int color[4];
    float u0;
    float v0;
    float u1;
    float v1;
    char pad44[0x5c - 0x44];
};

struct Emitter_419210
{
    char pad0[4];
    unsigned int count;
    char pad8[0x44 - 8];
    float scale;
    char pad48[0x50 - 0x48];
    void *tex;
    char pad54[0x70 - 0x54];
    DWORD src;
    DWORD dst;
    int shader;
};

struct Quad_8a92f0
{
    float x;
    float y;
    float z;
    unsigned int color;
    float u;
    float v;
};

extern int g_74f7c4;
extern int g_74f7b8;
extern Quad_8a92f0 g_8a92f0[];
void FUN_41b550();
int FUN_4197d0(Particle_419210 *p, Emitter_419210 *em);
int FUN_419dc0(Particle_419210 *p, Emitter_419210 *em);

static __forceinline void Sampler_419210(DWORD s, DWORD type, DWORD value)
{
    DWORD v;
    g_89bd60_device->GetSamplerState(s, type, &v);
    if (v != value)
        g_89bd60_device->SetSamplerState(s, type, value);
}

static __forceinline void Stage_419210(DWORD s, DWORD type, DWORD value)
{
    DWORD v;
    g_89bd60_device->GetTextureStageState(s, type, &v);
    if (v != value)
        g_89bd60_device->SetTextureStageState(s, type, value);
}

// NONMATCHING: register allocation and block order differ (0.71)
int FUN_419210(Particle_419210 *p, Emitter_419210 *em)
{
    if (g_74f7c4 == 1)
        return FUN_4197d0(p, em);
    if (g_74f7c4 >= 2)
        return FUN_419dc0(p, em);
    if (em->shader && g_74f7b8)
        FUN_41b550();
    else
    {
        SetRS_m4b(0x13, em->src);
        SetRS_m4b(0x14, em->dst);
    }
    void *tex = em->tex;
    Sampler_419210(0, 5, 2);
    Sampler_419210(0, 6, 2);
    Sampler_419210(0, 7, 0);
    Sampler_419210(0, 1, 3);
    Sampler_419210(0, 2, 3);
    Stage_419210(0, 0xb, 0);
    Stage_419210(0, 0x18, 0);
    SetRS_m4b(0x89, 0);
    SetRS_m4b(0x1c, 0);
    SetRS_m4b(0x1b, 0);
    SetRS_m4b(0xab, 1);
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x142);
    g_89bd60_device->SetTexture(0, tex);
    SetRS_m4b(0x16, 1);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(7, 1);
    SetRS_m4b(0xe, 0);
    int count = 0;
    unsigned int n = em->count;
    if (n >= 0x200)
        n = 0x200;
    Quad_8a92f0 *q = g_8a92f0;
    for (unsigned int i = n; i; i--, p++)
    {
        if (p->state >= 0)
            continue;
        float s = em->scale * p->size;
        float z = p->pos.z;
        float x = p->pos.x;
        float y = p->pos.y;
        count++;
        q[3].z = z;
        q[2].z = z;
        q[1].z = z;
        q[0].z = z;
        q[0].x = x - s;
        q[0].y = y - s;
        q[0].u = p->u0;
        q[0].v = p->v0;
        q[0].color = p->color[0];
        q[3].x = s + x;
        q[1].x = s + x;
        q[3].y = y - s;
        q[1].y = y - s;
        q[3].u = p->u1;
        q[1].u = p->u1;
        q[3].v = p->v0;
        q[1].v = p->v0;
        q[3].color = p->color[1];
        q[1].color = p->color[1];
        q[4].x = s + x;
        q[2].x = s + x;
        q[4].y = s + y;
        q[2].y = s + y;
        q[4].u = p->u1;
        q[2].u = p->u1;
        q[4].v = p->v1;
        q[2].v = p->v1;
        q[4].color = p->color[2];
        q[2].color = p->color[2];
        q[5].x = x - s;
        q[5].y = s + y;
        q[5].color = p->color[3];
        q[5].u = p->u0;
        q[5].v = p->v1;
        q += 4;
    }
    if (n)
        g_89bd60_device->DrawPrimitiveUP(4, n * 2, g_8a92f0, 0x18);
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    g_89bd60_device->SetTexture(0, 0);
    if (em->shader && g_74f7b8)
        g_89bd60_device->SetPixelShader(0);
    return count;
}
KEEP_FUNCTION(FUN_419210)

struct Emitter_4197d0
{
    char pad0[4];
    unsigned int count;
    char pad8[0x44 - 8];
    float scaleX;
    float scaleY;
    char pad4c[4];
    void *tex;
    char pad54[0x70 - 0x54];
    DWORD src;
    DWORD dst;
    int shader;
};

extern Sprite_74f708 *g_8bb2f0[];
extern Sprite_74f708 g_8de320[];
int __cdecl FUN_4197a0(const void *a, const void *b);
extern "C" void __cdecl qsort(void *base, unsigned int n, unsigned int size, int(__cdecl *cmp)(const void *, const void *));

static __forceinline float Clamp_4197d0(float s)
{
    if (s > g_74f7bc)
        s = (s - g_74f7bc) * g_74f7c0 + g_74f7bc;
    return s;
}

// NONMATCHING: register allocation and block order differ (0.75)
int FUN_4197d0(Particle_419210 *p, Emitter_419210 *self)
{
    Emitter_4197d0 *em = (Emitter_4197d0 *)self;
    float v[4];
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    v[3] = 1.0f;
    Sprite_74f708 **list = g_8bb2f0;
    int count = 0;
    if (em->shader && g_74f7b8)
        FUN_41b550();
    else
    {
        SetRS_m4b(0xab, 1);
        SetRS_m4b(0x13, em->src);
        SetRS_m4b(0x14, em->dst);
    }
    if (++g_89b568_m4b < g_89b56c_m4b)
    {
        g_89b564_m4b++;
        *g_89b564_m4b = g_95d8a0_m4b;
    }
    FUN_4393b2(v, v, g_89b564_m4b);
    float scale = v[0];
    FUN_439394(g_89b564_m4b, &g_95d860_m4b, g_89b564_m4b);
    FUN_439394(g_89b564_m4b, g_89b564_m4b - 1, g_89b564_m4b);
    Sprite_74f708 *q = g_8de320;
    for (unsigned int i = 0; i < em->count; i++, p++)
    {
        if (p->state >= 0)
            continue;
        v[0] = p->pos.x;
        v[1] = p->pos.y;
        v[2] = p->pos.z;
        v[3] = 1.0f;
        FUN_4393b2(v, v, g_89b564_m4b);
        if (!(v[3] > 0.0f))
            continue;
        float iw = 1.0f / v[3];
        float sx = g_740c8c * v[0] * iw + g_740c8c;
        float sy = -(g_740c90 * v[1]) * iw + g_740c90;
        float hx = Clamp_4197d0(g_740c8c * em->scaleX * iw * scale * p->size);
        float hy = Clamp_4197d0(g_740c8c * em->scaleY * iw * scale * p->size);
        float z = iw * v[2];
        q[3].rhw = iw;
        q[0].rhw = iw;
        q[3].z = z;
        q[2].z = z;
        q[1].rhw = iw;
        q[1].z = z;
        q[2].rhw = iw;
        q[0].z = z;
        q[0].x = sx - hx;
        q[0].y = sy - hy;
        q[0].u = p->u0;
        q[0].v = p->v0;
        q[0].color = p->color[0];
        q[1].x = hx + sx;
        q[1].y = sy - hy;
        q[1].u = p->u1;
        q[1].v = p->v0;
        q[1].color = p->color[1];
        q[2].x = sx - hx;
        q[2].y = hy + sy;
        q[2].u = p->u1;
        q[2].v = p->v1;
        q[2].color = p->color[2];
        q[3].x = hx + sx;
        q[3].y = hy + sy;
        q[3].u = p->u0;
        q[3].v = p->v1;
        q[3].color = p->color[3];
        *list++ = q;
        q += 4;
        count++;
    }
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    qsort(g_8bb2f0, count, 4, FUN_4197a0);
    void *tex = em->tex;
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x144);
    g_89bd60_device->SetTexture(0, tex);
    SetRS_m4b(0x16, 1);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(7, 1);
    SetRS_m4b(0xe, 0);
    Sampler_419210(0, 5, 2);
    Sampler_419210(0, 6, 2);
    Sampler_419210(0, 7, 2);
    for (int k = 0; k < count; k++)
        g_89bd60_device->DrawPrimitiveUP(5, 2, g_8bb2f0[k], 0x1c);
    if (em->shader && g_74f7b8)
        g_89bd60_device->SetPixelShader(0);
    g_89bd60_device->SetTexture(0, 0);
    g_89bd60_device->SetTexture(1, 0);
    g_89bd60_device->SetTexture(2, 0);
    g_89bd60_device->SetTexture(3, 0);
    return count;
}

struct Sort_8d1318
{
    Particle_419210 *p;
    char pad4[0x10];
};

struct Emitter_419dc0
{
    char pad0[4];
    unsigned int count;
    char pad8[0x44 - 8];
    float scale;
    char pad48[0x50 - 0x48];
    void *tex;
    char pad54[0x70 - 0x54];
    DWORD src;
    DWORD dst;
    int shader;
    int additive;
};

extern Sort_8d1318 g_8d1318[];
char *FUN_483ec0();

// NONMATCHING: register allocation and block order differ (0.70)
int FUN_419dc0(Particle_419210 *p, Emitter_419210 *self)
{
    Emitter_419dc0 *em = (Emitter_419dc0 *)self;
    float v[4];
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    v[3] = 1.0f;
    int count = 0;
    if (em->shader && g_74f7b8)
        FUN_41b550();
    else
    {
        SetRS_m4b(0x13, em->src);
        SetRS_m4b(0x14, em->dst);
    }
    void *tex = em->tex;
    if (++g_89b568_m4b < g_89b56c_m4b)
    {
        g_89b564_m4b++;
        *g_89b564_m4b = g_95d8a0_m4b;
    }
    FUN_4393b2(v, v, g_89b564_m4b);
    FUN_439394(g_89b564_m4b, &g_95d860_m4b, g_89b564_m4b);
    FUN_439394(g_89b564_m4b, g_89b564_m4b - 1, g_89b564_m4b);
    Sampler_419210(0, 5, 2);
    Sampler_419210(0, 6, 2);
    Sampler_419210(0, 7, 0);
    Sampler_419210(0, 1, 3);
    Sampler_419210(0, 2, 3);
    Stage_419210(0, 0xb, 0);
    Stage_419210(0, 0x18, 0);
    SetRS_m4b(0x89, 0);
    SetRS_m4b(0x1c, 0);
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x142);
    g_89bd60_device->SetTexture(0, tex);
    SetRS_m4b(0x16, 1);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(0xab, 1);
    if (em->additive)
        SetRS_m4b(7, 1);
    else
        SetRS_m4b(7, 0);
    SetRS_m4b(0xe, 0);
    Sort_8d1318 *s = g_8d1318;
    for (unsigned int i = 0; i < em->count; i++, p++)
    {
        if (p->state < 0)
        {
            count++;
            s->p = p;
            s++;
        }
    }
    float *m = (float *)FUN_483ec0();
    if (count >= 0x200)
        count = 0x200;
    Quad_8a92f0 *q = g_8a92f0;
    s = g_8d1318;
    for (int k = count; k; k--, s++, q += 6)
    {
        Particle_419210 *e = s->p;
        float sz = e->size * em->scale;
        float rx = m[0] * sz;
        float ry = m[4] * sz;
        float rz = m[8] * sz;
        float ux = m[1] * sz;
        float uy = m[5] * sz;
        float uz = m[9] * sz;
        q[0].x = e->pos.x - rx - ux;
        q[0].y = e->pos.y - ry - uy;
        q[0].z = e->pos.z - rz - uz;
        q[0].u = e->u0;
        q[0].v = e->v0;
        q[0].color = e->color[0];
        q[4].x = q[1].x = ux + (e->pos.x - rx);
        q[4].y = q[1].y = uy + (e->pos.y - ry);
        q[4].z = q[1].z = e->pos.z - rz + uz;
        q[4].u = q[1].u = e->u0;
        q[4].v = q[1].v = e->v1;
        q[4].color = q[1].color = e->color[1];
        q[3].x = q[2].x = rx + e->pos.x - ux;
        q[3].y = q[2].y = ry + e->pos.y - uy;
        q[3].z = q[2].z = rz + e->pos.z - uz;
        q[3].u = q[2].u = e->u1;
        q[3].v = q[2].v = e->v0;
        q[3].color = q[2].color = e->color[2];
        q[5].x = rx + e->pos.x + ux;
        q[5].y = ry + e->pos.y + uy;
        q[5].z = rz + e->pos.z + uz;
        q[5].u = e->u1;
        q[5].v = e->v1;
        q[5].color = e->color[3];
    }
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    if (count)
        g_89bd60_device->DrawPrimitiveUP(4, count * 2, g_8a92f0, 0x18);
    g_89bd60_device->SetTexture(0, 0);
    if (em->shader && g_74f7b8)
        g_89bd60_device->SetPixelShader(0);
    return count;
}

struct Line_41a520
{
    float x;
    float y;
    float z;
    unsigned int color;
};

struct Spark_41a520
{
    int state;
    Vec3_m4b pos;
    Vec3_m4b vel;
    char pad1c[0x38 - 0x1c];
    unsigned int color;
    char pad3c[0x50 - 0x3c];
};

extern float g_74f7c8;

// NONMATCHING: register allocation and block order differ (0.98)
int FUN_41a520(Spark_41a520 *p, Emitter_418910 *em)
{
    unsigned int color = p->color;
    void *tex = em->tex;
    int count = 0;
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x42);
    g_89bd60_device->SetTexture(0, tex);
    SetRS_m4b(0x16, 1);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(0x13, 5);
    SetRS_m4b(0x14, 6);
    for (unsigned int i = 0; i < em->count; i++, p++)
    {
        if (p->state >= 0)
            continue;
        Line_41a520 l[2];
        l[0].x = p->pos.x;
        l[0].y = p->pos.y;
        l[0].z = p->pos.z;
        l[0].color = color;
        l[1].x = g_74f7c8 * p->vel.x + p->pos.x;
        l[1].y = g_74f7c8 * p->vel.y + p->pos.y;
        l[1].z = g_74f7c8 * p->vel.z + p->pos.z;
        l[1].color = color;
        g_89bd60_device->DrawPrimitiveUP(2, 1, l, 0x10);
        count++;
    }
    return count;
}
KEEP_FUNCTION(FUN_41a520)

struct Emitter_41a6f0
{
    char pad0[4];
    unsigned int count;
    char pad8[0x48 - 8];
    float size;
    unsigned int color;
    void *tex;
    char pad54[0x70 - 0x54];
    DWORD src;
    DWORD dst;
};

struct Point_8d6308
{
    float x;
    float y;
    float z;
    unsigned int color;
};

extern float g_74f7cc;
extern DWORD g_74f7d0;
extern DWORD g_74f7d4;
extern Point_8d6308 g_8d6308[];
extern Point_8d6308 g_8de30c_p[];

// NONMATCHING: register allocation and block order differ (0.95)
int FUN_41a6f0(Particle_418910 *p, Emitter_41a6f0 *em)
{
    float v[4];
    unsigned int color = em->color;
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    v[3] = 1.0f;
    int count = 0;
    if (++g_89b568_m4b < g_89b56c_m4b)
    {
        g_89b564_m4b++;
        *g_89b564_m4b = g_95d8a0_m4b;
    }
    FUN_4393b2(v, v, g_89b564_m4b);
    float size = em->size / g_740c90 * g_74f7cc * v[0];
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    void *tex = em->tex;
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x42);
    g_89bd60_device->SetTexture(0, tex);
    Stage_419210(0, 1, 4);
    Stage_419210(0, 2, 0);
    Stage_419210(0, 3, 2);
    Stage_419210(0, 4, 4);
    Stage_419210(0, 5, 2);
    Stage_419210(0, 6, 3);
    Sampler_419210(0, 1, 3);
    Sampler_419210(0, 2, 3);
    SetRS_m4b(0x9c, 1);
    SetRS_m4b(0x9d, 1);
    SetRS_m4b(0x9a, *(DWORD *)&size);
    SetRS_m4b(0x9b, g_74f7d0);
    SetRS_m4b(0xa6, g_74f7d4);
    SetRS_m4b(0x9e, 0);
    SetRS_m4b(0x9f, 0);
    SetRS_m4b(0xa0, 0x3f800000);
    SetRS_m4b(0x1d, 0);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(0x13, em->src);
    SetRS_m4b(0x14, em->dst);
    SetRS_m4b(7, 1);
    SetRS_m4b(0xe, 0);
    SetRS_m4b(0xa8, 7);
    Point_8d6308 *out = g_8d6308;
    for (unsigned int i = 0; i < em->count; i++, p++)
    {
        if (p->state >= 0)
            continue;
        out->x = p->pos.x;
        out->y = p->pos.y;
        out->z = p->pos.z;
        out->color = color;
        count++;
        if (++out >= g_8de30c_p)
            break;
    }
    if (count)
        g_89bd60_device->DrawPrimitiveUP(1, count, g_8d6308, 0x10);
    g_89bd60_device->SetTexture(3, 0);
    Stage_419210(3, 1, 1);
    SetRS_m4b(0x9c, 0);
    SetRS_m4b(0x9d, 0);
    SetRS_m4b(0x1b, 0);
    SetRS_m4b(0x1d, 1);
    SetRS_m4b(0xa8, 0xf);
    return count;
}
KEEP_FUNCTION(FUN_41a6f0)

struct Dust_41ae40
{
    int state;
    Vec3_m4b pos;
    char pad10[0x26 - 0x10];
    short tex;
};

struct Emitter_41ae40
{
    char pad0[4];
    unsigned int count;
    char pad8[0x48 - 8];
    float size;
    unsigned int color;
    char pad50[4];
    void **texs;
    int ntex;
    char pad5c[0x70 - 0x5c];
    DWORD src;
    DWORD dst;
};

// NONMATCHING: register allocation and block order differ (0.81)
int FUN_41ae40(Dust_41ae40 *dust, Emitter_41ae40 *em)
{
    float size = em->size * 0.5f;
    unsigned int color = em->color;
    float lo = 2.0f;
    float hi = 64.0f;
    int count = 0;
    g_89bd60_device->SetVertexShader(0);
    g_89bd60_device->SetFVF(0x42);
    Stage_419210(0, 1, 4);
    Stage_419210(0, 2, 0);
    Stage_419210(0, 3, 2);
    Stage_419210(0, 4, 4);
    Stage_419210(0, 5, 2);
    Stage_419210(0, 6, 3);
    Sampler_419210(0, 1, 3);
    Sampler_419210(0, 2, 3);
    SetRS_m4b(0x9c, 1);
    SetRS_m4b(0x9d, 1);
    SetRS_m4b(0x9a, *(DWORD *)&size);
    SetRS_m4b(0x9b, *(DWORD *)&lo);
    SetRS_m4b(0xa6, *(DWORD *)&hi);
    SetRS_m4b(0x9e, 0);
    SetRS_m4b(0x9f, 0);
    SetRS_m4b(0xa0, 0x3f800000);
    SetRS_m4b(0x1d, 0);
    SetRS_m4b(0x18, 0);
    SetRS_m4b(0x1b, 1);
    SetRS_m4b(0x13, em->src);
    SetRS_m4b(0x14, em->dst);
    SetRS_m4b(7, 1);
    SetRS_m4b(0xe, 0);
    SetRS_m4b(0xa8, 7);
    for (int t = 0; t < em->ntex; t++)
    {
        g_89bd60_device->SetTexture(0, em->texs[t]);
        count = 0;
        Point_8d6308 *out = g_8d6308;
        Dust_41ae40 *p = dust;
        for (unsigned int i = 0; i < em->count; i++, p = (Dust_41ae40 *)((char *)p + 0x28))
        {
            if (p->tex != t || p->state >= 0)
                continue;
            out->x = p->pos.x;
            out->y = p->pos.y;
            out->z = p->pos.z;
            out->color = color;
            count++;
            if (++out >= g_8de30c_p)
                break;
        }
        if (count)
            g_89bd60_device->DrawPrimitiveUP(1, count, g_8d6308, 0x10);
    }
    g_89bd60_device->SetTexture(3, 0);
    Stage_419210(3, 1, 1);
    SetRS_m4b(0x9c, 0);
    SetRS_m4b(0x9d, 0);
    SetRS_m4b(0x1b, 0);
    SetRS_m4b(0x1d, 1);
    SetRS_m4b(0xa8, 0xf);
    return count;
}
KEEP_FUNCTION(FUN_41ae40)

struct Scene_41bd50
{
    char pad0[0x14];
    Vec3_m4b pos;
    char pad20[0x34 - 0x20];
    float f34;
    char pad38[0x48 - 0x38];
    float f48;
    char pad4c[0x5c - 0x4c];
    int f5c;
    char pad60[4];
    short f64;
    char pad66[2];
    short f68;
    char pad6a[0xb0 - 0x6a];
    Mat_m4b mat;
    char padf0[0x40];
    Vec3_m4b src[4];
    char pad160[2];
    short f162;
    char pad164[0x24c - 0x164];
    int kind[4];
    char pad25c[0x296 - 0x25c];
    char f296;
    char pad297[0xd9c - 0x297];
    int fade;
};

struct Lamp_41bd50
{
    float dist;
    Vec3_m4b pos;
    Vec3_m4b dir;
    Vec3_m4b prev;
    Vec3_m4b col;
    float y;
    float a;
    float b;
    int kind;
    int prevKind;
    short id;
    char pad4a[2];
    int mask;
    float facing;
    char pad54[8];
};

struct Source_41bd50
{
    char pad0[0x3c];
    float y;
    Vec3_m4b col;
    char pad4c[0x70 - 0x4c];
    Vec3_m4b dir;
    char pad7c[0xe0 - 0x7c];
    float a;
    float b;
    char pade8[6];
    short id;
};

struct View_41bd50
{
    Vec3_m4b pos;
    float a;
    float prev;
    float b;
    char c;
};

extern unsigned char g_79fb50_m4b;
extern int g_78026c_m4b;
extern Scene_41bd50 *g_799d18_m4b;
extern View_41bd50 g_915228_m4b;
extern Source_41bd50 *g_82ea38_m4b[4];
extern unsigned int g_82ee60_m4b;
extern Lamp_41bd50 g_934448_m4b[4];
extern const Vec3_m4b g_623894_m4b[4];
extern int g_98abcc_m4b;
extern unsigned short g_78024c_m4b;
extern unsigned short g_780258_m4b;
Mat_m4b *__stdcall FUN_4393dc(Mat_m4b *out, float angle);
short FUN_43d470(int i);
void FUN_49a650_41bd50(unsigned int, unsigned int, short, int, float);

// NONMATCHING: register allocation and block order differ (0.46)
void FUN_41bd50()
{
    Scene_41bd50 *s = g_799d18_m4b;
    int mode = g_78026c_m4b;
    if ((g_79fb50_m4b & 3) != 2)
        return;
    if (++g_89b568_m4b < g_89b56c_m4b)
    {
        g_89b564_m4b++;
        *g_89b564_m4b = s->mat;
    }
    g_915228_m4b.pos = s->pos;
    g_915228_m4b.prev = g_915228_m4b.a;
    g_915228_m4b.a = s->f34;
    g_915228_m4b.b = s->f48;
    g_915228_m4b.c = s->f296;
    for (int i = 0; i < 4; i++)
    {
        Source_41bd50 *o = g_82ea38_m4b[i];
        Lamp_41bd50 *l = &g_934448_m4b[i];
        if (!o)
            continue;
        l->prevKind = l->kind;
        l->prev = l->pos;
        FUN_43939a(&l->pos, &s->src[i], g_89b564_m4b);
        l->y = l->pos.y;
        l->pos.y = o->y;
        float dx = l->prev.x - l->pos.x;
        float dy = l->prev.y - l->pos.y;
        float dz = l->prev.z - l->pos.z;
        l->dist = sqrtf(dx * dx + dy * dy + dz * dz);
        l->dir = o->dir;
        l->id = o->id;
        l->a = o->a;
        l->b = o->b;
        l->col = o->col;
        l->mask = g_82ee60_m4b & (1 << (31 - i));
    }
    int fade = s->fade;
    if (fade > 0)
    {
        g_934448_m4b[2].b -= fade * 0.0166112948f;
        g_934448_m4b[3].b = g_934448_m4b[2].b;
        g_934448_m4b[3].a = g_934448_m4b[2].a = 1.0f - g_934448_m4b[2].b;
    }
    g_934448_m4b[0].kind = s->kind[0];
    g_934448_m4b[1].kind = s->kind[1];
    g_934448_m4b[2].kind = s->kind[2];
    g_934448_m4b[3].kind = s->kind[3];
    if (mode == 0x13)
    {
        for (int i = 0; i < 4; i++)
        {
            g_934448_m4b[i].id = 0;
            g_934448_m4b[i].a = 0.0f;
            g_934448_m4b[i].b = 1.0f;
            g_934448_m4b[i].kind = 2;
            g_934448_m4b[i].mask = 0;
        }
    }
    for (int i = 0; i < 4; i++)
    {
        Vec3_m4b fwd;
        Vec3_m4b v;
        Mat_m4b r;
        Mat_m4b *m = g_89b564_m4b;
        fwd.x = 0.0f;
        fwd.y = 0.0f;
        fwd.z = -1.0f;
        m->m[1] = m->m[2] = m->m[3] = m->m[4] = m->m[6] = m->m[7] = m->m[8] = m->m[9] = m->m[11] = m->m[12] = m->m[13] = m->m[14] = 0.0f;
        m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
        FUN_4393dc(&r, FUN_4493a0(s->f162) * 9.58738019e-05f);
        FUN_439394(g_89b564_m4b, &r, g_89b564_m4b);
        FUN_4393e2(&v, &fwd, g_89b564_m4b);
        g_934448_m4b[i].facing = v.x * g_623894_m4b[i].x + v.y * g_623894_m4b[i].y + v.z * g_623894_m4b[i].z;
    }
    if (--g_89b568_m4b >= 0)
        g_89b564_m4b--;
    if (mode != 0x10)
        return;
    if (!((g_934448_m4b[0].kind | g_934448_m4b[1].kind | g_934448_m4b[2].kind | g_934448_m4b[3].kind) & 0xf03f02))
    {
        if (!g_98abcc_m4b)
        {
            int t = s->f5c;
            short w = s->f68;
            float num = (float)s->f64;
            unsigned short den = (unsigned short)FUN_43d470(t);
            FUN_49a650_41bd50(g_780258_m4b, g_78024c_m4b, w, t == 0, num / den * 100.0f);
            g_98abcc_m4b = 1;
        }
    }
    else
        g_98abcc_m4b = 0;
}

struct MatU_42a3a0
{
    float m[16];
};

Vec3_m4b *__stdcall FUN_4393b2(float *out, const float *v, const float *m);
float *__stdcall FUN_43938e(float *out, float *det, const float *in);

struct Desc_42a3a0
{
    DWORD format;
    DWORD type;
    DWORD usage;
    DWORD pool;
    DWORD multiSample;
    DWORD quality;
    unsigned int width;
    unsigned int height;
};

struct Uv_42a3a0
{
    float u;
    float v;
};

struct Quad_42a3a0
{
    char pad0[4];
    DWORD color;
    unsigned int mode;
    Tex_4152e0 *tex;
    char pad10[4];
    MatU_42a3a0 mat;
    Vec3_m4b corner[4];
    Uv_42a3a0 uv[4];
    char pada4[8];
    DWORD addressU;
    DWORD addressV;
};

struct TlVertex_42a3a0
{
    float x;
    float y;
    float z;
    float rhw;
    DWORD color;
    float u;
    float v;
};

extern TlVertex_42a3a0 g_98b868[4];
void FUN_42a2b0(unsigned int mode);

// NONMATCHING: register allocation and block order differ (0.73)
void FUN_42a3a0(Quad_42a3a0 *q)
{
    Tex_4152e0 *tex = q->tex;
    if (!tex)
        return;
    DWORD color = q->color;
    unsigned int mode = q->mode;
    FUN_42a2b0(mode);
    g_89bd60_device->SetTexture(0, tex);
    Desc_42a3a0 desc;
    tex->GetLevelDesc(0, &desc);
    float du = 0.50999999f / desc.width;
    float dv = 0.50999999f / desc.height;
    float ndu = -du;
    float ndv = -dv;
    if (mode & 0x18000)
    {
        Desc_42a3a0 d2;
        tex->GetLevelDesc(0, &d2);
        ndu = (float)d2.height;
        Sampler_419210(0, 1, 3);
        Sampler_419210(0, 2, 3);
        Sampler_419210(0, 3, 3);
    }
    else
    {
        Sampler_419210(0, 1, q->addressU);
        Sampler_419210(0, 2, q->addressV);
    }
    MatU_42a3a0 m = q->mat;
    Vec4_4152e0 v;
    v.x = q->corner[0].x;
    v.y = q->corner[0].y;
    v.z = q->corner[0].z;
    v.w = 1.0f;
    FUN_4393b2(&v.x, &v.x, m.m);
    g_98b868[0].z = v.z;
    g_98b868[0].x = g_740c94 * v.x + 0.5f;
    g_98b868[0].y = g_740c98 * v.y + 0.5f;
    g_98b868[0].u = du + q->uv[3].u;
    g_98b868[0].v = ndv + q->uv[3].v;
    g_98b868[0].rhw = 1.0f;
    g_98b868[0].color = color;
    v.x = q->corner[1].x;
    v.y = q->corner[1].y;
    v.z = q->corner[1].z;
    v.w = 1.0f;
    FUN_4393b2(&v.x, &v.x, m.m);
    g_98b868[1].z = v.z;
    g_98b868[1].x = g_740c94 * v.x + 0.5f;
    g_98b868[1].y = g_740c98 * v.y + 0.5f;
    g_98b868[1].u = du + q->uv[2].u;
    g_98b868[1].v = dv + q->uv[2].v;
    g_98b868[1].rhw = 1.0f;
    g_98b868[1].color = color;
    v.x = q->corner[2].x;
    v.y = q->corner[2].y;
    v.z = q->corner[2].z;
    v.w = 1.0f;
    FUN_4393b2(&v.x, &v.x, m.m);
    g_98b868[2].z = v.z;
    g_98b868[2].x = g_740c94 * v.x + 0.5f;
    g_98b868[2].y = g_740c98 * v.y + 0.5f;
    g_98b868[2].u = ndu + q->uv[0].u;
    g_98b868[2].v = ndv + q->uv[0].v;
    g_98b868[2].rhw = 1.0f;
    g_98b868[2].color = color;
    v.x = q->corner[3].x;
    v.y = q->corner[3].y;
    v.z = q->corner[3].z;
    v.w = 1.0f;
    FUN_4393b2(&v.x, &v.x, m.m);
    g_98b868[3].z = v.z;
    g_98b868[3].x = g_740c94 * v.x + 0.5f;
    g_98b868[3].y = g_740c98 * v.y + 0.5f;
    g_98b868[3].u = ndu + q->uv[1].u;
    g_98b868[3].v = dv + q->uv[1].v;
    g_98b868[3].rhw = 1.0f;
    g_98b868[3].color = color;
    g_89bd60_device->DrawPrimitiveUP(5, 2, g_98b868, 0x1c);
}
KEEP_FUNCTION(FUN_42a3a0)

struct Cache_42a800
{
    DWORD renderState[210];
    DWORD stageState[4][33];
    DWORD samplerState[4][14];
    unsigned char renderSaved[210];
    unsigned char stageSaved[4][33];
    unsigned char samplerSaved[4][14];
};

struct Layer_42a800
{
    char pad0[4];
    DWORD color;
    unsigned int mode;
    Tex_4152e0 *tex;
    char pad10[4];
    MatU_42a3a0 mat;
    Vec3_m4b corner[4];
    Uv_42a3a0 uv[4];
    char pada4[8];
    DWORD addressU;
    DWORD addressV;
    Layer_42a800 *next;
};
struct Vtx2_42a800
{
    float x;
    float y;
    float z;
    float rhw;
    DWORD color;
    Uv_42a3a0 uv[2];
};
struct Vtx3_42a800
{
    float x;
    float y;
    float z;
    float rhw;
    DWORD color;
    Uv_42a3a0 uv[3];
};
struct Vtx4_42a800
{
    float x;
    float y;
    float z;
    float rhw;
    DWORD color;
    Uv_42a3a0 uv[4];
};
extern Cache_42a800 *g_893d20_42a800;
extern const int g_626470[4];
void FUN_406990(DWORD stage, DWORD type);

static __forceinline void SaveSampler_42a800(DWORD s, DWORD type, DWORD value)
{
    DWORD old;
    g_89bd60_device->GetSamplerState(s, type, &old);
    if (old != value)
        g_89bd60_device->SetSamplerState(s, type, value);
    Cache_42a800 *c = g_893d20_42a800;
    c->samplerState[s][type] = old;
    c->samplerSaved[s][type] = 1;
}

static __forceinline void SaveStage_42a800(DWORD s, DWORD type, DWORD value)
{
    DWORD old;
    g_89bd60_device->GetTextureStageState(s, type, &old);
    if (old != value)
        g_89bd60_device->SetTextureStageState(s, type, value);
    Cache_42a800 *c = g_893d20_42a800;
    c->stageState[s][type] = old;
    c->stageSaved[s][type] = 1;
}

static __forceinline void RestoreSampler_42a800(DWORD s, DWORD type)
{
    DWORD saved = g_893d20_42a800->samplerState[s][type];
    DWORD cur;
    g_89bd60_device->GetSamplerState(s, type, &cur);
    if (saved != cur)
        g_89bd60_device->SetSamplerState(s, type, saved);
    g_893d20_42a800->samplerSaved[s][type] = 0;
}

static __forceinline void RestoreStage_42a800(DWORD s, DWORD type)
{
    DWORD saved = g_893d20_42a800->stageState[s][type];
    DWORD cur;
    g_89bd60_device->GetTextureStageState(s, type, &cur);
    if (saved != cur)
        g_89bd60_device->SetTextureStageState(s, type, saved);
    g_893d20_42a800->stageSaved[s][type] = 0;
}

// NONMATCHING: register allocation and block order differ (0.50)
void FUN_42a800(Layer_42a800 *q)
{
    Tex_4152e0 *tex = q->tex;
    if (!tex)
        return;
    DWORD color = q->color;
    unsigned int mode = q->mode;
    int layers = 0;
    FUN_42a2b0(mode);
    MatU_42a3a0 m = q->mat;
    Vec4_4152e0 pts[4];
    for (int k = 0; k < 4; k++)
    {
        pts[k].x = q->corner[k].x;
        pts[k].y = q->corner[k].y;
        pts[k].z = q->corner[k].z;
        pts[k].w = 1.0f;
        FUN_4393b2(&pts[k].x, &pts[k].x, m.m);
    }
    float du[4];
    float dv[4];
    float ndu[4];
    float ndv[4];
    Uv_42a3a0 uv[4][4];
    int stage = 0;
    Layer_42a800 *node = q;
    int i = 0;
    do
    {
        g_89bd60_device->SetTexture(stage, node->tex);
        Desc_42a3a0 desc;
        node->tex->GetLevelDesc(0, &desc);
        du[i] = 0.50999999f / desc.width;
        dv[i] = 0.50999999f / desc.height;
        ndu[i] = -du[i];
        ndv[i] = -dv[i];
        if (!(i >= 1))
        {
            uv[0][0] = q->uv[0];
            uv[0][1] = q->uv[1];
            uv[0][2] = q->uv[2];
            uv[0][3] = q->uv[3];
        }
        else
        {
            float u0 = node->uv[3].u;
            float v0 = node->uv[0].v;
            float su = (node->uv[1].u - u0) / (node->corner[2].x - node->corner[0].x);
            float sv = (node->uv[1].v - v0) / (node->corner[1].y - node->corner[0].y);
            MatU_42a3a0 inv;
            FUN_43938e(inv.m, 0, node->mat.m);
            for (int k = 0; k < 4; k++)
            {
                Vec4_4152e0 p;
                p.x = pts[k].x;
                p.y = pts[k].y;
                p.z = pts[k].z;
                p.w = 1.0f;
                FUN_4393b2(&p.x, &p.x, inv.m);
                uv[i][g_626470[k]].u = p.x * su + u0;
                uv[i][g_626470[k]].v = p.y * sv + v0;
            }
        }
        layers++;
        color &= node->color;
        stage++;
        i++;
        node = node->next;
    } while (node);
    if (!(mode & 0x18000))
    {
        Sampler_419210(0, 1, q->addressU);
        Sampler_419210(0, 2, q->addressV);
    }
    else
    {
        Desc_42a3a0 d2;
        tex->GetLevelDesc(0, &d2);
        Sampler_419210(0, 1, 3);
        Sampler_419210(0, 2, 3);
        Sampler_419210(0, 3, 3);
    }
    unsigned int border = mode & 0x80000;
    if (border)
    {
        SaveSampler_42a800(1, 1, 4);
        SaveSampler_42a800(1, 2, 4);
        SaveSampler_42a800(1, 4, 0);
        SaveStage_42a800(0, 5, 1);
        SaveStage_42a800(0, 6, 2);
        SaveStage_42a800(0, 4, 4);
        SaveStage_42a800(1, 2, 2);
        SaveStage_42a800(1, 5, 1);
        SaveStage_42a800(1, 6, 2);
        SaveStage_42a800(1, 1, 2);
        SaveStage_42a800(1, 4, 4);
    }
    if (layers == 2)
    {
        Vtx2_42a800 v[4];
        v[0].z = pts[0].z;
        v[0].rhw = 1.0f;
        v[0].color = color;
        v[0].uv[0].u = uv[0][3].u + du[0];
        v[0].uv[0].v = uv[0][3].v + ndv[0];
        v[0].uv[1].u = uv[1][3].u + du[1];
        v[0].uv[1].v = uv[1][3].v + ndv[1];
        v[0].x = (pts[0].x + 0.5f) * g_740c94;
        v[0].y = (pts[0].y + 0.5f) * g_740c98;
        v[1].z = pts[1].z;
        v[1].rhw = 1.0f;
        v[1].color = color;
        v[1].uv[0].u = uv[0][2].u + du[0];
        v[1].uv[0].v = uv[0][2].v + dv[0];
        v[1].uv[1].u = uv[1][2].u + du[1];
        v[1].uv[1].v = uv[1][2].v + dv[1];
        v[1].x = (pts[1].x + 0.5f) * g_740c94;
        v[1].y = (pts[1].y + 0.5f) * g_740c98;
        v[2].z = pts[2].z;
        v[2].rhw = 1.0f;
        v[2].color = color;
        v[2].uv[0].u = uv[0][0].u + ndu[0];
        v[2].uv[0].v = uv[0][0].v + ndv[0];
        v[2].uv[1].u = uv[1][0].u + ndu[1];
        v[2].uv[1].v = uv[1][0].v + ndv[1];
        v[2].x = (pts[2].x + 0.5f) * g_740c94;
        v[2].y = (pts[2].y + 0.5f) * g_740c98;
        v[3].z = pts[3].z;
        v[3].rhw = 1.0f;
        v[3].color = color;
        v[3].uv[0].u = uv[0][1].u + ndu[0];
        v[3].uv[0].v = uv[0][1].v + dv[0];
        v[3].uv[1].u = uv[1][1].u + ndu[1];
        v[3].uv[1].v = uv[1][1].v + dv[1];
        v[3].x = (pts[3].x + 0.5f) * g_740c94;
        v[3].y = (pts[3].y + 0.5f) * g_740c98;
        SaveStage_42a800(1, 0xb, 1);
        g_89bd60_device->SetVertexShader(0);
        g_89bd60_device->SetFVF(0x244);
        g_89bd60_device->DrawPrimitiveUP(5, 2, v, sizeof(v[0]));
        RestoreStage_42a800(1, 0xb);
    }
    else if (layers == 3)
    {
        Vtx3_42a800 v[4];
        v[0].z = pts[0].z;
        v[0].rhw = 1.0f;
        v[0].color = color;
        v[0].uv[0].u = uv[0][3].u + du[0];
        v[0].uv[0].v = uv[0][3].v + ndv[0];
        v[0].uv[1].u = uv[1][3].u + du[1];
        v[0].uv[1].v = uv[1][3].v + ndv[1];
        v[0].uv[2].u = uv[2][3].u + du[2];
        v[0].uv[2].v = uv[2][3].v + ndv[2];
        v[0].x = (pts[0].x + 0.5f) * g_740c94;
        v[0].y = (pts[0].y + 0.5f) * g_740c98;
        v[1].z = pts[1].z;
        v[1].rhw = 1.0f;
        v[1].color = color;
        v[1].uv[0].u = uv[0][2].u + du[0];
        v[1].uv[0].v = uv[0][2].v + dv[0];
        v[1].uv[1].u = uv[1][2].u + du[1];
        v[1].uv[1].v = uv[1][2].v + dv[1];
        v[1].uv[2].u = uv[2][2].u + du[2];
        v[1].uv[2].v = uv[2][2].v + dv[2];
        v[1].x = (pts[1].x + 0.5f) * g_740c94;
        v[1].y = (pts[1].y + 0.5f) * g_740c98;
        v[2].z = pts[2].z;
        v[2].rhw = 1.0f;
        v[2].color = color;
        v[2].uv[0].u = uv[0][0].u + ndu[0];
        v[2].uv[0].v = uv[0][0].v + ndv[0];
        v[2].uv[1].u = uv[1][0].u + ndu[1];
        v[2].uv[1].v = uv[1][0].v + ndv[1];
        v[2].uv[2].u = uv[2][0].u + ndu[2];
        v[2].uv[2].v = uv[2][0].v + ndv[2];
        v[2].x = (pts[2].x + 0.5f) * g_740c94;
        v[2].y = (pts[2].y + 0.5f) * g_740c98;
        v[3].z = pts[3].z;
        v[3].rhw = 1.0f;
        v[3].color = color;
        v[3].uv[0].u = uv[0][1].u + ndu[0];
        v[3].uv[0].v = uv[0][1].v + dv[0];
        v[3].uv[1].u = uv[1][1].u + ndu[1];
        v[3].uv[1].v = uv[1][1].v + dv[1];
        v[3].uv[2].u = uv[2][1].u + ndu[2];
        v[3].uv[2].v = uv[2][1].v + dv[2];
        v[3].x = (pts[3].x + 0.5f) * g_740c94;
        v[3].y = (pts[3].y + 0.5f) * g_740c98;
        SaveStage_42a800(1, 0xb, 1);
        SaveStage_42a800(2, 0xb, 2);
        g_89bd60_device->SetVertexShader(0);
        g_89bd60_device->SetFVF(0x344);
        g_89bd60_device->DrawPrimitiveUP(5, 2, v, sizeof(v[0]));
        RestoreStage_42a800(1, 0xb);
        RestoreStage_42a800(2, 0xb);
    }
    else if (layers == 4)
    {
        Vtx4_42a800 v[4];
        v[0].z = pts[0].z;
        v[0].rhw = 1.0f;
        v[0].color = color;
        v[0].uv[0].u = uv[0][3].u + du[0];
        v[0].uv[0].v = uv[0][3].v + ndv[0];
        v[0].uv[1].u = uv[1][3].u + du[1];
        v[0].uv[1].v = uv[1][3].v + ndv[1];
        v[0].uv[2].u = uv[2][3].u + du[2];
        v[0].uv[2].v = uv[2][3].v + ndv[2];
        v[0].uv[3].u = uv[3][3].u + du[3];
        v[0].uv[3].v = uv[3][3].v + ndv[3];
        v[0].x = (pts[0].x + 0.5f) * g_740c94;
        v[0].y = (pts[0].y + 0.5f) * g_740c98;
        v[1].z = pts[1].z;
        v[1].rhw = 1.0f;
        v[1].color = color;
        v[1].uv[0].u = uv[0][2].u + du[0];
        v[1].uv[0].v = uv[0][2].v + dv[0];
        v[1].uv[1].u = uv[1][2].u + du[1];
        v[1].uv[1].v = uv[1][2].v + dv[1];
        v[1].uv[2].u = uv[2][2].u + du[2];
        v[1].uv[2].v = uv[2][2].v + dv[2];
        v[1].uv[3].u = uv[3][2].u + du[3];
        v[1].uv[3].v = uv[3][2].v + dv[3];
        v[1].x = (pts[1].x + 0.5f) * g_740c94;
        v[1].y = (pts[1].y + 0.5f) * g_740c98;
        v[2].z = pts[2].z;
        v[2].rhw = 1.0f;
        v[2].color = color;
        v[2].uv[0].u = uv[0][0].u + ndu[0];
        v[2].uv[0].v = uv[0][0].v + ndv[0];
        v[2].uv[1].u = uv[1][0].u + ndu[1];
        v[2].uv[1].v = uv[1][0].v + ndv[1];
        v[2].uv[2].u = uv[2][0].u + ndu[2];
        v[2].uv[2].v = uv[2][0].v + ndv[2];
        v[2].uv[3].u = uv[3][0].u + ndu[3];
        v[2].uv[3].v = uv[3][0].v + ndv[3];
        v[2].x = (pts[2].x + 0.5f) * g_740c94;
        v[2].y = (pts[2].y + 0.5f) * g_740c98;
        v[3].z = pts[3].z;
        v[3].rhw = 1.0f;
        v[3].color = color;
        v[3].uv[0].u = uv[0][1].u + ndu[0];
        v[3].uv[0].v = uv[0][1].v + dv[0];
        v[3].uv[1].u = uv[1][1].u + ndu[1];
        v[3].uv[1].v = uv[1][1].v + dv[1];
        v[3].uv[2].u = uv[2][1].u + ndu[2];
        v[3].uv[2].v = uv[2][1].v + dv[2];
        v[3].uv[3].u = uv[3][1].u + ndu[3];
        v[3].uv[3].v = uv[3][1].v + dv[3];
        v[3].x = (pts[3].x + 0.5f) * g_740c94;
        v[3].y = (pts[3].y + 0.5f) * g_740c98;
        SaveStage_42a800(1, 0xb, 1);
        SaveStage_42a800(2, 0xb, 2);
        SaveStage_42a800(3, 0xb, 3);
        g_89bd60_device->SetVertexShader(0);
        g_89bd60_device->SetFVF(0x444);
        g_89bd60_device->DrawPrimitiveUP(5, 2, v, sizeof(v[0]));
        FUN_406990(1, 0xb);
        FUN_406990(2, 0xb);
        FUN_406990(3, 0xb);
    }
    if (border)
    {
        RestoreSampler_42a800(1, 1);
        RestoreSampler_42a800(1, 2);
        RestoreSampler_42a800(1, 4);
        RestoreStage_42a800(0, 5);
        RestoreStage_42a800(0, 6);
        RestoreStage_42a800(0, 4);
        RestoreStage_42a800(1, 2);
        RestoreStage_42a800(1, 5);
        RestoreStage_42a800(1, 6);
        RestoreStage_42a800(1, 1);
        RestoreStage_42a800(1, 4);
    }
    for (int t = 0; t < layers; t++)
        g_89bd60_device->SetTexture(t, 0);
}
KEEP_FUNCTION(FUN_42a800)
