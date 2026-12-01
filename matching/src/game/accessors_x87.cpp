// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"

float FUN_46c570(int i, float scale);

float FUN_449320(float x);
float FUN_449350(float x);

float __fastcall FUN_4493a0(int v);
float FUN_4493e0();

float FUN_449360(float x);
// Float accessors and math wrappers (x87 code).
#include <math.h>
#include <string.h>
#include <stdlib.h>

extern float g_7d3184;
extern float g_7d3888;
extern float g_7f8abc;
extern float g_800aac;
extern float g_800ad0;
extern float g_842110;
extern float g_842114;

float FUN_44c670()
{
    return g_7d3184;
}

float FUN_4505e0()
{
    return g_7d3888;
}

float FUN_45d0e0()
{
    return g_7f8abc;
}

float FUN_46c470()
{
    return g_800aac;
}

float FUN_46c480()
{
    return g_800ad0;
}

float FUN_4af500()
{
    return g_842110;
}

float FUN_4af510()
{
    return g_842114;
}

float FUN_4af540()
{
    return 6e+01f;
}

float FUN_518110()
{
    return 5.0f;
}



float FUN_449340(float x)
{
    return (float)acos(x);
}

float FUN_449330(float y, float x)
{
    return (float)atan2(y, x);
}

struct Obj_4ad1e0
{
    char pad[0xb68];
    float value;
};

float FUN_4ad1e0(Obj_4ad1e0 *o)
{
    return o->value;
}

extern float g_7d3838[];

float FUN_4505f0(int i)
{
    return g_7d3838[i];
}

KEEP_FUNCTION(FUN_4ad1e0)
KEEP_FUNCTION(FUN_4505f0)

extern float g_8514a4[];

float FUN_505360(int i)
{
    return g_8514a4[i];
}


struct Obj_48cad0
{
    char pad[0x1280];
    float a;
    float b;

    float FUN_48cad0();
    float FUN_48cae0();
    float placeholder_48cae0();
};

float Obj_48cad0::FUN_48cad0()
{
    return a + 17.0f;
}

float Obj_48cad0::placeholder_48cae0()
{
    return b + 38.0f;
}

KEEP_FUNCTION(FUN_505360)
KEEP_METHOD(float, Obj_48cad0, FUN_48cad0, ())
KEEP_METHOD(float, Obj_48cad0, placeholder_48cae0, ())

struct IntFloat
{
    int i;
    float f;
};
extern IntFloat g_5e08e8[];
extern IntFloat g_5e61d0[];

float FUN_4f6580(signed char i)
{
    return g_5e08e8[i].f;
}

float FUN_513740(signed char i)
{
    return g_5e61d0[i].f;
}

struct Entry_7de418
{
    char pad0[0x20];
    float f20;
    char pad24[0x48];
};
extern Entry_7de418 g_7de418_entries[];

float FUN_457a30(int i)
{
    return g_7de418_entries[i].f20;
}

KEEP_FUNCTION(FUN_4f6580)
KEEP_FUNCTION(FUN_513740)
KEEP_FUNCTION(FUN_457a30)

struct D3DXMATRIX;
struct Vec3
{
    float x, y, z;
};
struct __declspec(align(16)) Matrix16
{
    float m[16];
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);
extern D3DXMATRIX *g_89b564;


struct Entry_5a4744
{
    int a;
    int b[3];
    float f;
    int pad;
};
extern Entry_5a4744 g_5a4744[];
extern int g_638e9c;

float FUN_4523b0()
{
    return g_5a4744[g_638e9c].f;
}

struct Entry_5e0988
{
    float f;
    int pad;
    char c;
    char pad2[3];
};
extern Entry_5e0988 g_5e0988[];

float placeholder_4f6590(signed char i)
{
    return g_5e0988[i].f;
}

extern float g_8a8c18[];

float FUN_4162b0(int i)
{
    return g_8a8c18[i] * 0.25f;
}

KEEP_FUNCTION(placeholder_4f6590)
KEEP_FUNCTION(FUN_4162b0)

extern float g_842114;
extern float g_842118;

struct Obj_48bd20
{
    int pad;
    float a;
    float b;
};
extern void **g_9568b8[];
Obj_48bd20 *FUN_48bd20(void *);

void FUN_429780(unsigned int id, int *outA, int *outB)
{
    int hi = id >> 16;
    int lo = id & 0xffff;
    if (hi >= 0x20 && hi < 0x4b && hi >= 0 && g_9568b8[hi] && g_9568b8[hi][lo])
    {
        Obj_48bd20 *o = FUN_48bd20(g_9568b8[hi][lo]);
        if (outA)
            *outA = (int)o->a;
        if (outB)
            *outB = (int)o->b - 1;
    }
}

struct Pair_42c410
{
    signed char a;
    signed char b;
};

struct Obj_42c410
{
    int pad;
    Pair_42c410 *pairs;
    int offset;
    char pad2[0x14];
    short stride;
    char pad3[2];
    float scale;
    char pad4[0xc];
    int base;
    char pad5[4];
    float bias;
};

int FUN_42c410(Obj_42c410 *o, int x, const signed char *data)
{
    int v;
    if (o->offset && data)
    {
        int i = x - o->base;
        v = o->pairs[i].b - data[o->stride * i - o->base + o->offset];
        return (int)(v * o->scale);
    }
    v = o->pairs[x - o->base].b;
    return (int)((v + o->bias) * o->scale);
}

KEEP_FUNCTION(FUN_429780)

struct Releasable
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

extern Releasable *g_8a8a00;
extern Releasable *g_8a89f4;
extern int g_8a89f0;
extern int g_8a89f8;
extern int g_8a89fc;
extern int g_8a8bd0;
extern float g_8a8bf8;
extern float g_8a8bf4;

void FUN_413f50()
{
    if (g_8a8a00)
    {
        g_8a8a00->Release();
        g_8a8a00 = 0;
    }
    if (g_8a89f4)
        g_8a89f4->Release();
    g_8a89f0 = 0;
    g_8a89f4 = 0;
    g_8a89f8 = 0;
    g_8a89fc = 0;
    g_8a8a00 = 0;
    g_8a8bd0 = 1;
    g_8a8bf8 = 0.0f;
    g_8a8bf4 = 0.0f;
}


extern int g_6a4e2c[];


struct FVec3
{
    float x, y, z;
};
void FUN_43eb60(int, FVec3 *, void *, int, int);

float FUN_43f2f0(const FVec3 *v)
{
    FVec3 t = *v;
    FUN_43eb60(0x100, &t, 0, 0, 0);
    return t.y;
}

extern __int64 g_7d2690;
extern __int64 g_7d26a0;
extern double g_7d2688;

double FUN_449e30()
{
    return (double)(g_7d2690 - g_7d26a0) * g_7d2688 * 1000.0;
}

KEEP_FUNCTION(FUN_43f2f0)

extern float g_956bc4;
extern float g_956bc8;

void FUN_42cc60(float a, float b)
{
    if (a != 0.0f)
        g_956bc4 = a;
    if (b != 0.0f)
        g_956bc8 = b;
}

KEEP_FUNCTION(FUN_42cc60)

int FUN_43f330(const FVec3 *v)
{
    FVec3 t = *v;
    int out;
    FUN_43eb60(0x100, &t, &out, 0, 0);
    return out;
}

KEEP_FUNCTION(FUN_43f330)

extern int g_8421c0;
extern char g_8421c4;
extern float g_686274[];

struct Obj_799d18f
{
    char pad[0x1c4];
    float f1c4;
};
extern Obj_799d18f *g_799d18_f;

float FUN_4b01a0(float v, int i)
{
    if (g_8421c0 != 5)
        return 0.0f;
    if (g_8421c4)
        return (g_686274[i] + 0.95f) * g_799d18_f->f1c4;
    return v;
}

extern unsigned char g_7c27d4;
extern unsigned int g_84bcf4;
extern int g_84bcf8;
extern float g_7c2404;

// NONMATCHING: store scheduling around the fstp.
void FUN_4ef510()
{
    g_7c27d4 |= 2;
    g_7c2404 = (float)g_84bcf4 + g_7c2404;
    g_84bcf4 = 0;
    g_84bcf8 = 0;
}

void FUN_40f280(FVec3 *out, const FVec3 *a, const FVec3 *b)
{
    float d = a->y * b->y + a->x * b->x + b->z * a->z;
    out->x = a->x - d * b->x;
    out->y = a->y - d * b->y;
    out->z = a->z - d * b->z;
}

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *);

double FUN_449df0()
{
    __int64 now;
    QueryPerformanceCounter(&now);
    return (double)(now - g_7d2690) * g_7d2688 * 1000.0;
}

KEEP_FUNCTION(FUN_4b01a0)
KEEP_FUNCTION(FUN_40f280)

unsigned int FUN_431ba0(char *dst, const char *src, unsigned int size)
{
    unsigned int len = strlen(src);
    if (size)
    {
        unsigned int n = len >= size - 1 ? size - 1 : len;
        memcpy(dst, src, n);
        dst[n] = 0;
    }
    return len;
}

KEEP_FUNCTION(FUN_431ba0)



struct Vec3_40f480
{
    float x, y, z;
};
float FUN_40f110(const Vec3_40f480 *v);
void FUN_40f050(Vec3_40f480 *out, const Vec3_40f480 *v, float s);
float FUN_449580(float a, float b, float t);

void FUN_40f480(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b, float t)
{
    out->x = FUN_449580(a->x, b->x, t);
    out->y = FUN_449580(a->y, b->y, t);
    out->z = FUN_449580(a->z, b->z, t);
}
KEEP_FUNCTION(FUN_40f480)

float FUN_40eeb0(Vec3_40f480 *v)
{
    float len = (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0.0001)
    {
        float inv = 1.0f / len;
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
    return len;
}
KEEP_FUNCTION(FUN_40eeb0)

void FUN_40f080(Vec3_40f480 *out, const Vec3_40f480 *v, float length)
{
    float len = (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0.0001)
    {
        float k = length / len;
        out->x = k * v->x;
        out->y = k * v->y;
        out->z = k * v->z;
    }
}
KEEP_FUNCTION(FUN_40f080)

struct Style_956ba0
{
    int f0;
    char pad4[0x18];
    short w1c;
    short w1e;
    int pad20;
    float f24;
    float f28;
    unsigned int color;
    int f30;
};
extern Style_956ba0 g_956ba0_style;


void FUN_40eff0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b)
{
    Vec3_40f480 v;
    v.x = a->y * b->z - a->z * b->y;
    v.y = a->z * b->x - a->x * b->z;
    v.z = a->x * b->y - a->y * b->x;
    *out = v;
}
KEEP_FUNCTION(FUN_40eff0)

float FUN_40efd0(const Vec3_40f480 *a, const Vec3_40f480 *b)
{
    return a->z * b->z + a->y * b->y + a->x * b->x;
}
KEEP_FUNCTION(FUN_40efd0)

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(__int64 *);

void FUN_449410()
{
    __int64 freq;
    QueryPerformanceFrequency(&freq);
    g_7d2688 = 1.0 / (double)freq;
}
KEEP_FUNCTION(FUN_449410)

void FUN_40ef10(Vec3_40f480 *a, const Vec3_40f480 *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}
KEEP_FUNCTION(FUN_40ef10)

void FUN_40ef70(Vec3_40f480 *a, const Vec3_40f480 *b)
{
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}
KEEP_FUNCTION(FUN_40ef70)

int FUN_4872e0();
int FUN_4b5fd0();
extern float g_634b34;


extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *);

void FUN_449430()
{
    g_7d26a0 = g_7d2690;
    QueryPerformanceCounter(&g_7d2690);
}
KEEP_FUNCTION(FUN_449430)

float placeholder_40f110(const Vec3_40f480 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}
KEEP_FUNCTION(placeholder_40f110)

struct Item_4197a0
{
    char pad0[0xc];
    float value;
};

int __cdecl FUN_4197a0(const void *pa, const void *pb)
{
    if ((*(Item_4197a0 *const *)pa)->value > (*(Item_4197a0 *const *)pb)->value)
        return 1;
    return -1;
}
KEEP_FUNCTION(FUN_4197a0)

struct Sel_46d220
{
    char pad0[0x34];
    signed char a;
    signed char b;
    signed char c;
};

float FUN_46d220(const Sel_46d220 *s)
{
    return (float)(s->c + s->b + s->a) * (1.0f / 3.0f);
}
KEEP_FUNCTION(FUN_46d220)

struct Style_42a070
{
    int f0[5];
    float f14;
    float f18;
    int f1c[4];
    int f2c;
    int f30[6];
};

void FUN_42a070(Style_42a070 *s)
{
    memset(s, 0, sizeof(Style_42a070));
    s->f14 = 1.0f;
    s->f18 = 1.0f;
    s->f2c = -1;
}
KEEP_FUNCTION(FUN_42a070)

void FUN_40ef40(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}
KEEP_FUNCTION(FUN_40ef40)

void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}
KEEP_FUNCTION(FUN_40efa0)

void placeholder_40f050(Vec3_40f480 *out, const Vec3_40f480 *v, float s)
{
    out->x = s * v->x;
    out->y = s * v->y;
    out->z = s * v->z;
}
KEEP_FUNCTION(placeholder_40f050)

float FUN_40f0e0(const Vec3_40f480 *v)
{
    return (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}
KEEP_FUNCTION(FUN_40f0e0)

extern float g_5e9df0[256];

float FUN_520960(int i)
{
    if (i < 0)
        i = 0;
    else if (i > 255)
        i = 255;
    return g_5e9df0[i];
}
KEEP_FUNCTION(FUN_520960)

void *FUN_4082b0(int a, int kind, int b);

void FUN_408100(int a, int kind, int b, float v)
{
    if (v >= 0.0f)
        ((float *)FUN_4082b0(a, kind, b))[0x15] = v;
}
KEEP_FUNCTION(FUN_408100)

// NONMATCHING: 3052 x87 stack picks dy before dx
float FUN_40f140(const Vec3_40f480 *a, const Vec3_40f480 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}
KEEP_FUNCTION(FUN_40f140)

struct Matrix_40a840
{
    float m[16];
};
extern Matrix_40a840 *g_89b564_x;

void FUN_40a840(Vec3_40f480 *out, const Vec3_40f480 *v)
{
    Matrix_40a840 *m = g_89b564_x;
    float dx = v->x - m->m[12];
    float dy = v->y - m->m[13];
    float dz = v->z - m->m[14];
    out->x = dx * m->m[0] + dy * m->m[1] + dz * m->m[2];
    out->y = dx * m->m[4] + dy * m->m[5] + dz * m->m[6];
    out->z = dx * m->m[8] + dy * m->m[9] + dz * m->m[10];
}
KEEP_FUNCTION(FUN_40a840)

extern short g_956bb4;
extern short g_956bb6;
extern short g_956bb8;
extern short g_956bba;
extern short g_956bbc;
extern short g_956bbe;
extern float g_956bc4;
extern float g_956bc8;

// NONMATCHING: 3052 caches the scale in edi
void FUN_42cb90(int scale)
{
    unsigned short w = (unsigned short)(int)(g_956bbc * g_956bc4);
    g_956bb8 = w * scale;
    short h = (short)((int)(g_956bbe * g_956bc8) * scale);
    g_956bb4 = w * scale;
    g_956bba = h;
    g_956bb6 = h;
}

void FUN_40f180(Vec3_40f480 *out, const Vec3_40f480 *a, float s, const Vec3_40f480 *b, float t)
{
    Vec3_40f480 v[2];
    v[0].x = s * a->x;
    v[0].y = s * a->y;
    v[0].z = s * a->z;
    v[1].x = t * b->x;
    v[1].y = t * b->y;
    v[1].z = t * b->z;
    out->x = v[0].x + v[1].x;
    out->y = v[0].y + v[1].y;
    out->z = v[0].z + v[1].z;
}
KEEP_FUNCTION(FUN_40f180)

struct Stats_452d20
{
    char pad0[0xa0];
    unsigned int values[1];
};
extern Stats_452d20 *g_63960c_s;
extern unsigned int g_7d675c;
extern int g_7d6724;

void FUN_452d20(unsigned short i, unsigned int extra)
{
    g_7d6724 = (int)((((float)g_7d675c - 1.0f) * (float)g_63960c_s->values[i] + (float)extra) / (float)g_7d675c);
}
KEEP_FUNCTION(FUN_452d20)

short *FUN_48bd20_w(void *);

int FUN_4294c0(unsigned int id, float *x, float *y)
{
    int hi = id >> 16;
    int lo = id & 0xffff;
    if (hi < 0)
        return -1;
    if (hi >= 0x4b)
        return -1;
    if (!g_9568b8[hi])
        return -1;
    if (!g_9568b8[hi][lo])
        return -1;
    short *p = FUN_48bd20_w(g_9568b8[hi][lo]);
    *x = p[0] * 0.5f;
    *y = p[1] * 0.5f;
    return 0;
}
KEEP_FUNCTION(FUN_4294c0)

struct Spark_420110
{
    int flags;
    char pad4[0x18];
    void (*update)();
    int life;
    short w24;
    short w26;
};
void FUN_420180();
extern int g_75007c;


void FUN_420110(Spark_420110 *s)
{
    s->flags = 0x80000000;
    s->update = FUN_420180;
    s->life = g_75007c - (int)((-3e+01f) * (rand() * 3.05185094e-05f)) + 30;
    s->w24 = (short)(1 - (int)(rand() * -0.000244148076f));
    s->w26 = 0;
}
KEEP_FUNCTION(FUN_420110)

extern unsigned char g_79fcc7;
extern float g_9560f0;
extern const float g_624224[];
extern const float g_6242a8[];

float FUN_427aa0(int i)
{
    float v = (g_79fcc7 & 3) == 2 ? g_9560f0 : 0.899999976f;
    if (i >= 0x22 && i <= 0x30)
        v += g_624224[i];
    else if (i >= 1 && i <= 15)
        v += g_6242a8[i];
    if (v < 0.0f)
        return 0.0f;
    if (v > 1.0f)
        return 1.0f;
    return v;
}
KEEP_FUNCTION(FUN_427aa0)

struct Stats_452e60
{
    unsigned int values[1];
};
extern Stats_452e60 *g_63960c_v;
extern unsigned int g_7d6760;
extern int g_7d6768;

void FUN_452e60(unsigned short a, unsigned short b, unsigned int extra)
{
    g_7d6768 = (int)((((float)g_7d6760 - 1.0f) * (float)g_63960c_v->values[a + (b + 2) * 12] + (float)extra) / (float)g_7d6760);
}
KEEP_FUNCTION(FUN_452e60)

void FUN_401790(Vec3_40f480 *a, const Vec3_40f480 *b, float len)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    float d2 = dx * dx + dy * dy + dz * dz;
    if (d2 > len * len)
    {
        float k = len / (float)sqrt(d2);
        a->x = k * dx + b->x;
        a->y = k * dy + b->y;
        a->z = k * dz + b->z;
    }
}
KEEP_FUNCTION(FUN_401790)

struct Limit_420180
{
    int pad0;
    float floor;
};
struct Ctx_420180
{
    char pad0[0x5c];
    Limit_420180 *limit;
};

struct Spark_420180
{
    int flags;
    float x, y, z;
    float vx, vy, vz;
    int f1c;
    int life;
    short w24;
    short w26;
};

// NONMATCHING: 3052 orders the x87 adds and keeps y on the stack
void FUN_420180(Spark_420180 *s, Ctx_420180 *c)
{
    Limit_420180 *lim = c->limit;
    s->x += s->vx;
    s->y = s->vy + s->y;
    s->z = s->vz + s->z;
    int life = s->life;
    if (life % s->w24 == 0)
    {
        if (++s->w26 >= 6)
            s->w26 = 0;
    }
    s->life = life - 1;
    if (life - 1 <= 0 || s->y < lim->floor)
    {
        s->flags = 0;
        s->f1c = 0;
        *(int *)&s->z = 0;
        *(int *)&s->y = 0;
        *(int *)&s->x = 0;
    }
}

struct Spark_41f7f0
{
    int flags;
    char pad4[0x18];
    void (*update)();
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    char pad34[0x10];
    int f44;
    int f48;
    int life;
};
void FUN_41f9f0();
extern int g_75005c;
extern int g_750060;
extern int g_750064;
extern int g_750068;
extern int g_75006c;

// NONMATCHING: load order of the five spark globals
void FUN_41f7f0(Spark_41f7f0 *s)
{
    s->flags = 0x80000000;
    s->update = FUN_41f9f0;
    s->f24 = g_750060;
    s->f28 = g_750064;
    s->f2c = g_750068;
    s->f30 = g_75006c;
    s->f20 = g_75005c;
    s->f44 = 0;
    s->f48 = 0;
    s->life = 8 - (int)((-1e+01f) * ((rand() & 0x7fff) * 3.05175781e-05f));
}
KEEP_FUNCTION(FUN_41f7f0)

extern "C" D3DXMATRIX *__stdcall D3DXMatrixInverse(D3DXMATRIX *, float *, const D3DXMATRIX *);
extern float g_95bf98_m[16];
extern float g_95bfd8_m[16];
extern float g_95c018_m[16];
extern float g_95d8a0_m[16];
extern float g_95dae0_m[16];
extern float g_95dba0_m[16];
extern float g_95dc50_v[3];
D3DXMATRIX *FUN_44bea0();

static void FUN_408a80(const float *a, const float *b)
{
    D3DXMatrixMultiply((D3DXMATRIX *)g_95bf98_m, (const D3DXMATRIX *)a, (const D3DXMATRIX *)b);
    g_95bf98_m[2] = g_95bf98_m[2] * -1.0f;
    g_95bf98_m[12] = 0.0f;
    g_95bf98_m[13] = 0.0f;
    g_95bf98_m[14] = 0.0f;
    g_95bf98_m[6] = g_95bf98_m[6] * -1.0f;
    g_95bf98_m[10] = g_95bf98_m[10] * -1.0f;
}

void FUN_4089a0(int mode)
{
    switch (mode)
    {
    case 1:
        D3DXMatrixInverse((D3DXMATRIX *)g_95c018_m, 0, FUN_44bea0());
        FUN_408a80(g_95bfd8_m, g_95c018_m);
        break;
    default:
        float *o = g_95c018_m;
        o[1] = o[2] = o[3] = o[4] = o[6] = o[7] = o[8] = o[9] = o[11] = o[12] = o[13] = o[14] = 0.0f;
        o[0] = o[5] = o[10] = o[15] = 1.0f;
        FUN_408a80(g_95bfd8_m, g_95c018_m);
        break;
    }
}
KEEP_FUNCTION(FUN_4089a0)

struct Plain16_410ff0
{
    float m[16];
};

// NONMATCHING: two translation stores scheduled after the matrix copy
void FUN_410ff0(const float *m)
{
    D3DXMatrixMultiply((D3DXMATRIX *)g_95dae0_m, (const D3DXMATRIX *)m, (const D3DXMATRIX *)g_95d8a0_m);
    D3DXMatrixInverse((D3DXMATRIX *)g_95dba0_m, 0, (const D3DXMATRIX *)m);
    g_95dc50_v[0] = g_95dba0_m[12];
    g_95dc50_v[1] = g_95dba0_m[13];
    g_95dc50_v[2] = g_95dba0_m[14];
    *(Plain16_410ff0 *)g_95bfd8_m = *(const Plain16_410ff0 *)g_95dba0_m;
    FUN_408a80(g_95bfd8_m, g_95c018_m);
}


struct Info_42c2f0
{
    int id;
    int w14;
    int w16;
    int w18;
    int w1a;
};
void FUN_42c2f0(Info_42c2f0 *out, int handle);

struct Draw_42d280
{
    Info_42c2f0 info;
    float sx;
    float sy;
    char pad1c[8];
    float x;
    float y;
    int extra;
    int pad30;
    int flags;
    char pad38[0x10];
};
void FUN_42cfe0(Draw_42d280 *d, float scale);

void FUN_42d280(int id, int x, int y, unsigned char flags, float scale, int extra)
{
    Draw_42d280 d;
    memset(&d, 0, sizeof(d));
    d.sx = 1.0f;
    d.sy = 1.0f;
    FUN_42c2f0(&d.info, id);
    d.x = (float)x;
    d.extra = extra;
    d.y = (float)y;
    if (flags & 1)
        d.flags |= 1;
    if (flags & 2)
        d.flags |= 2;
    FUN_42cfe0(&d, scale);
}
KEEP_FUNCTION(FUN_42d280)

void FUN_42d200(int id, int x, int y, float sx, unsigned char flags, float scale, int extra)
{
    Draw_42d280 d;
    memset(&d, 0, sizeof(d));
    d.sy = 1.0f;
    FUN_42c2f0(&d.info, id);
    d.sx = sx;
    d.x = (float)x;
    d.extra = extra;
    d.y = (float)y;
    if (flags & 1)
        d.flags |= 1;
    if (flags & 2)
        d.flags |= 2;
    FUN_42cfe0(&d, scale);
}
KEEP_FUNCTION(FUN_42d200)

extern float g_899b98_f[];

void FUN_408310()
{
    float *e = &g_899b98_f[40];
    e[14] = -(e[17] * e[35]);
    e[15] = -(e[18] * e[35]);
    e[16] = -(e[19] * e[35]);
    e = &g_899b98_f[80];
    e[14] = -(e[17] * e[35]);
    e[15] = -(e[18] * e[35]);
    e[16] = -(e[19] * e[35]);
}
KEEP_FUNCTION(FUN_408310)

struct Budget_447460
{
    char pad0[0x24];
    float budget;
    unsigned char bits[0x20];

    char FUN_447460(int bit, unsigned int cost);
};

// NONMATCHING: register allocation (this in edi)
char Budget_447460::FUN_447460(int bit, unsigned int cost)
{
    int n = bit % 8;
    unsigned char *p = &bits[bit / 8];
    unsigned char b = *p;
    if ((b & (1 << n)))
        return 0;
    if ((unsigned int)(int)budget < cost)
        return 0;
    *p = (unsigned char)(1 << n) | b;
    budget = budget - (float)cost;
    return 1;
}
KEEP_METHOD(char, Budget_447460, FUN_447460, (int, unsigned int))

struct Spark_41ed00
{
    int flags;
    char pad4[0x18];
    void (*update)();
    int f20;
    unsigned int color[4];
    float sy;
    float sx;
    int f3c;
    int f40;
    int pad44;
    int life;
};
void FUN_41ed80();
extern unsigned int g_74fff4[4];
extern int g_74ffd0;
extern int g_750004;

// NONMATCHING: 3052 unrolls the four colour copies
void FUN_41ed00(Spark_41ed00 *s)
{
    s->flags = 0x80000000;
    s->update = FUN_41ed80;
    for (int i = 0; i < 4; i++)
        s->color[i] = g_74fff4[i] | 0xff000000;
    s->f20 = g_74ffd0;
    int r = (int)((-3e+01f) * (rand() * 3.05185094e-05f));
    s->sx = 1.0f;
    s->sy = 1.0f;
    s->life = g_750004 - r;
    s->f40 = 0;
    s->f3c = 0;
}
KEEP_FUNCTION(FUN_41ed00)

struct Spark_41d1e0
{
    int flags;
    char pad4[0x18];
    void (*update)();
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    float sy;
    float sx;
    int f3c;
    int f40;
    int f44;
    int f48;
    int pad4c;
    int f50;
};
void FUN_41d330();
extern int g_74fe88;
extern float g_74fe80;
extern unsigned char g_74fed7;
extern int g_74fed4;
extern int g_74fed8;
extern int g_74fedc;
extern int g_74fee0;

// NONMATCHING: store schedule of the copied globals
void FUN_41d1e0(Spark_41d1e0 *s)
{
    int v = g_74fe88;
    s->flags = 0x80000000;
    s->update = FUN_41d330;
    s->f20 = v;
    int life = (int)(g_74fe80 * (rand() * 3.05185094e-05f)) + 5;
    s->f44 = life;
    s->f48 = life;
    s->f50 = g_74fed7;
    s->f24 = g_74fed4;
    s->f28 = g_74fed8;
    s->f2c = g_74fedc;
    s->f30 = g_74fee0;
    s->sx = 1.0f;
    s->sy = 1.0f;
    s->f40 = 0;
    s->f3c = 0;
}
KEEP_FUNCTION(FUN_41d1e0)

void FUN_4203e0();

void FUN_420350(Spark_420110 *s)
{
    s->flags = 0x80000000;
    s->update = FUN_4203e0;
    s->life = 0x82 - (int)((-3e+01f) * (rand() * 3.05185094e-05f));
    s->w24 = (short)(4 - (int)(rand() * -0.000244148076f));
    short v = (short)(int)(rand() * 0.00109866634f);
    s->w26 = v;
    if (v >= 24)
        s->w26 = v % 6;
}
KEEP_FUNCTION(FUN_420350)

struct Spark_41e780
{
    int flags;
    char pad4[0x18];
    void (*update)();
    int life;
    char pad24[0x14];
    int f38;
    float f3c;
    float f40;
    float f44;
    float f48;
    float f4c;
};
struct Src_41e780
{
    char pad0[0x4c];
    int f4c;
};
void FUN_41e820();

void FUN_41e780(Spark_41e780 *s, const Src_41e780 *src)
{
    s->flags = 0x80000000;
    s->update = FUN_41e820;
    s->f38 = src->f4c;
    s->f3c = 1.0f;
    s->life = 0x5a - (int)((-3e+01f) * (rand() * 3.05185094e-05f));
    s->f48 = ((rand() >> 13) & 3) * 0.25f;
    float v = ((rand() >> 13) & 3) * 0.25f;
    s->f4c = v;
    s->f40 = s->f48 + 0.25f;
    s->f44 = v + 0.25f;
}
KEEP_FUNCTION(FUN_41e780)

void FUN_41e230();
extern int g_74ffac;

void FUN_41e190(Spark_41e780 *s, const Src_41e780 *src)
{
    s->flags = 0x80000000;
    s->update = FUN_41e230;
    s->f38 = src->f4c;
    s->f3c = 1.0f;
    s->life = g_74ffac - (int)((-3e+01f) * (rand() * 3.05185094e-05f)) + 30;
    s->f48 = ((rand() >> 13) & 3) * 0.25f;
    float v = ((rand() >> 13) & 3) * 0.25f;
    s->f4c = v;
    s->f40 = s->f48 + 0.25f;
    s->f44 = v + 0.25f;
}
KEEP_FUNCTION(FUN_41e190)

struct Entry_408130
{
    char pad[0xa0];
};
extern Entry_408130 g_899b98_e[];
extern Entry_408130 g_89a138_e[][2];
extern Entry_408130 g_899d78_e[][2];

inline Entry_408130 *entry_408130(int a, int kind, int b)
{
    if (!kind)
        return &g_899b98_e[b + a];
    if (kind == 1)
        return &g_89a138_e[a][b];
    return &g_899d78_e[a][b];
}

inline Entry_408130 *entry_408130_r(int a, int kind, int b)
{
    if (!kind)
        return g_899b98_e + b + a;
    if (kind == 1)
        return &g_89a138_e[a][b];
    return &g_899d78_e[a][b];
}

// NONMATCHING: index operands loaded in the other order
void FUN_408130(int a, int kind, int b, float x, float y, float z)
{
    int *e = (int *)entry_408130_r(a, kind, b);
    e[0x16] = *(int *)&x;
    e[0x17] = *(int *)&y;
    e[0x18] = *(int *)&z;
    if (fabs(x) < 1.1920929e-07f)
        e[0x16] = 0x34000000;
    if (fabs(y) < 1.1920929e-07f)
        e[0x17] = 0x34000000;
    if (fabs(z) < 1.1920929e-07f)
        e[0x18] = 0x34000000;
}
KEEP_FUNCTION(FUN_408130)

void FUN_4081f0(int a, int kind, int b, float lo, float hi)
{
    float *e = (float *)entry_408130(a, kind, b);
    if (e[0x1a] >= 0.0f)
    {
        if (3.14159274f > hi)
            e[0x1a] = hi;
        else
            *(int *)&e[0x1a] = 0x40490fdb;
    }
    if (e[0x19] >= 0.0f)
    {
        if (e[0x1a] > lo)
            e[0x19] = lo;
        else
            e[0x19] = e[0x1a] - 1.0f;
    }
}
KEEP_FUNCTION(FUN_4081f0)

extern float g_74ff5c;

struct Obj_41d180
{
    char pad0[0x38];
    float f38;
    float f3c;

    int FUN_41d180();
};

int Obj_41d180::FUN_41d180()
{
    int res = 0;
    float r = f38;
    if (r < 0.0f)
        r = (float)sqrt(-r);
    else
        r = r * 0.6f;
    if (f3c < 0.999f)
        r += (1.0f - f3c) * 0.8f;
    else
        r = 0.0f;
    if (r > g_74ff5c)
        res = 1;
    return res;
}
KEEP_METHOD(int, Obj_41d180, FUN_41d180, ())

