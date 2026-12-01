// Game functions from 0x482f20 upwards (twenty-fifth batch).
#include "matching.h"
#include <string.h>

struct Vec3;
struct D3DXMATRIX;
struct Body_516e10;
struct Obj_4acd50;
struct Obj_m3bz;
struct Shape_4a8ea0;

void FUN_409ef0();
void FUN_516e10(Body_516e10 *);
void FUN_40a020();
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
D3DXMATRIX *FUN_40a0d0(D3DXMATRIX *);
void FUN_40a010();
void FUN_409f30();
void FUN_40a2d0(const Vec3 *);
Obj_m3bz *FUN_4f0660();
int FUN_440b80();
void FUN_4acd50(Obj_4acd50 *);
void FUN_4a8ea0(Shape_4a8ea0 *s, float r);

struct V3_4a90b0
{
    float x;
    float y;
    float z;
};
int FUN_43eb60(int, V3_4a90b0 *, int *, int *, int *);

struct Params_4a90b0
{
    float mass;
    V3_4a90b0 inertia;
    int f10;
    int f14;
};

struct Blob_4a90b0
{
    int w[0x9d];
};

struct Body_4a90b0
{
    int f0;
    char pad4[0x10 - 4];
    char f10[0x40 - 0x10];
    V3_4a90b0 f40;
    char pad4c[0x98 - 0x4c];
    float f98;
    float f9c;
    V3_4a90b0 fa0;
    float fac;
    float fb0;
    float fb4;
    int fb8;
    int fbc;
    char padc0[0xdc - 0xc0];
    float fdc;
    char pade0[0xf0 - 0xe0];
    Blob_4a90b0 ff0;
};

struct Car_4a90b0
{
    char pad0[0x34];
    float f34;
    char pad38[0x40 - 0x38];
    V3_4a90b0 f40;
    char pad4c[0x50 - 0x4c];
    float f50;
    unsigned char f54;
    char pad55[0x5c - 0x55];
    int f5c;
    int f60;
    int f64;
    V3_4a90b0 f68;
    char pad74[0x80 - 0x74];
    Body_4a90b0 body;
    char padbody[0x3f0 - 0x80 - sizeof(Body_4a90b0)];
    int f3f0;
    int f3f4;
    int f3f8;
    int f3fc;
    int f400;
    V3_4a90b0 f404;
    V3_4a90b0 f410;
};

extern float g_62806c;

void FUN_4a90b0(Car_4a90b0 *c, const Params_4a90b0 *p, const Blob_4a90b0 *src, float yoff)
{
    Body_4a90b0 *b = &c->body;
    FUN_409ef0();
    FUN_516e10((Body_516e10 *)b);
    b->f0 = 0;
    FUN_40a020();
    FUN_40a410(c->f68.y);
    FUN_40a3e0(c->f68.x);
    FUN_40a440(c->f68.z);
    FUN_40a0d0((D3DXMATRIX *)b->f10);
    if (c->f40.y != 0.0f && c->f40.y != 1e+03f)
    {
        b->f40.x = c->f40.x;
        b->f40.y = c->f40.y;
        b->f40.z = c->f40.z;
    }
    else
    {
        int i;
        int j;
        int k;
        V3_4a90b0 v = c->f40;
        FUN_43eb60(0x100, &v, &k, &j, &i);
        b->f40.x = v.x;
        b->f40.y = v.y;
        b->f40.z = v.z;
    }
    b->f40.y += yoff;
    b->f98 = p->mass;
    float one = g_62806c;
    b->f9c = one / p->mass;
    b->fa0 = p->inertia;
    b->fac = one / p->inertia.x;
    b->fb0 = one / p->inertia.y;
    b->fb4 = one / p->inertia.z;
    b->fb8 = p->f10;
    b->fbc = p->f14;
    if (c->f5c == 0xe || c->f5c == 0x16)
        b->fdc = (-2.2f);
    b->ff0 = *src;
    FUN_40a010();
}

extern Params_4a90b0 g_5c3f94;
extern Blob_4a90b0 g_681548;

struct Slot_799b38
{
    Car_4a90b0 *car;
    char pad4[0x38];
};
extern Slot_799b38 g_799b38[];

void FUN_4ab9b0()
{
    FUN_4f0660();
    Car_4a90b0 *c = g_799b38[FUN_440b80()].car;
    c->f404 = c->f40;
    c->f410 = c->f68;
    if (c->f64 == 0x1ee000d)
    {
        FUN_4a8ea0((Shape_4a8ea0 *)&g_681548, 1.5f);
        c->f3f4 = 0;
        c->f3f8 = 0;
        c->f3fc = -1;
        c->f400 = 0;
        c->f60 = 0x1ee000d;
        c->f34 -= g_62806c;
        FUN_4a90b0(c, &g_5c3f94, &g_681548, 0.0f);
        c->f50 = g_62806c;
        c->f3f0 = 0;
        c->f400 = 0;
    }
}
KEEP_FUNCTION(FUN_4ab9b0)

void FUN_4acde0(Car_4a90b0 *c)
{
    if (c->f54 & 1)
    {
        FUN_409f30();
        FUN_40a2d0((const Vec3 *)&c->f40);
        FUN_40a3e0(c->f68.x);
        FUN_40a440(c->f68.z);
        FUN_40a410(c->f68.y);
        FUN_40a0d0((D3DXMATRIX *)c);
        FUN_40a010();
        FUN_4a90b0(c, &g_5c3f94, &g_681548, 0.0f);
        FUN_4acd50((Obj_4acd50 *)c);
    }
}
KEEP_FUNCTION(FUN_4acde0)

extern Params_4a90b0 g_5c3f1c;
extern Params_4a90b0 g_5c3f34;
extern Params_4a90b0 g_5c3f4c;
extern Params_4a90b0 g_5c3f64;
extern Params_4a90b0 g_5c3f7c;
extern Blob_4a90b0 g_5c37b8;
extern Blob_4a90b0 g_5c3a30;
extern Blob_4a90b0 g_5c3ca8;
extern Blob_4a90b0 g_6812d0;

// NONMATCHING: the EXE zeroes edi at entry and keeps separate blocks for cases 0x57001a/0x57001c and 0x570023/0x570024; 3052 merges them
void FUN_4aba80(Car_4a90b0 *c)
{
    int k = 0;
    const Params_4a90b0 *p;
    const Blob_4a90b0 *src;
    float y;
    switch (c->f64)
    {
    case 0x57001a:
    case 0x57001c:
        y = 0.3f;
        p = &g_5c3f1c;
        src = &g_5c37b8;
        c->f3f4 = 0x4e;
        c->f60 = c->f64;
        c->f3fc = -1;
        c->f400 = 1;
        break;
    case 0:
        y = 0.45f;
        p = &g_5c3f34;
        src = &g_5c3a30;
        c->f3fc = -1;
        c->f60 = -1;
        c->f400 = 1;
        break;
    case 0x570023:
    case 0x570024:
        y = 0.3f;
        p = &g_5c3f1c;
        src = &g_5c37b8;
        c->f3f4 = 0x4e;
        c->f60 = c->f64;
        c->f3fc = -1;
        c->f400 = 1;
        break;
    case 0x57002a:
        p = &g_5c3f4c;
        src = &g_5c3ca8;
        c->f3f4 = 0x4e;
        c->f60 = 0x57002a;
        y = 0.0f;
        c->f3fc = -1;
        c->f400 = 1;
        break;
    case 0x570039:
        y = 0.3f;
        p = &g_5c3f1c;
        src = &g_5c37b8;
        c->f3f4 = 0x50;
        c->f60 = 0x570039;
        c->f3fc = -1;
        c->f400 = 1;
        break;
    case 0x57002b:
        p = &g_5c3f4c;
        src = &g_5c3ca8;
        c->f3f4 = 0x4e;
        c->f60 = 0x57002b;
        y = 0.0f;
        c->f3fc = -1;
        c->f400 = 1;
        break;
    case 0x1ee0001:
        FUN_4a8ea0((Shape_4a8ea0 *)&g_681548, 2.0f);
        y = 0.0f;
        c->f34 += 1.5f;
        p = &g_5c3f7c;
        src = &g_681548;
        c->f3f4 = 0x187;
        c->f3fc = -1;
        c->f60 = 0x1ee0001;
        c->f400 = k;
        break;
    case 0x1ee0004:
        FUN_4a8ea0((Shape_4a8ea0 *)&g_681548, 3.0f);
        p = &g_5c3f64;
        src = &g_6812d0;
        c->f3f4 = 0x50;
        c->f60 = 0x1ee0004;
        y = 0.0f;
        c->f3fc = -1;
        c->f400 = 1;
        break;
    default:
        y = 0.3f;
        p = &g_5c3f1c;
        src = &g_5c37b8;
        c->f3f4 = 0x50;
        c->f3fc = -1;
        c->f60 = -1;
        c->f400 = 1;
        break;
    }
    c->f3f8 = k;
    FUN_4a90b0(c, p, src, y);
    c->f3f0 = k;
    c->f50 = g_62806c;
}
KEEP_FUNCTION(FUN_4aba80)
