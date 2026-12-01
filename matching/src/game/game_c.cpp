// Game functions (third translation unit, keeps game_b.cpp unchanged).
#include "matching.h"
extern const float g_5b3a28;
extern const float g_628268;
extern const float g_5a29dc;
extern const float g_62818c;
extern const float g_5a29ec;
extern const float g_5b3a18;
extern const float g_5b3a14;
extern const float g_6280ec;

struct Vec3_40f480
{
    float x, y, z;
};
struct Vec3_40f1f0;
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40f0e0(const Vec3_40f480 *v);
void FUN_40f1f0(Vec3_40f1f0 *out, const Vec3_40f1f0 *a, const Vec3_40f1f0 *dir);
struct Car_475f70
{
    char pad0[0x14];
    Vec3_40f480 pos;
    Vec3_40f480 dir;
    char pad2c[0x2f8];
    int kind;
};

// NONMATCHING: first draft (the EXE keeps the kind compare blocks separate)
int FUN_475f70(Car_475f70 *a, Car_475f70 *b)
{
    Vec3_40f480 d;
    Vec3_40f480 e;
    Vec3_40f480 f;
    d.x = a->dir.x - b->dir.x;
    d.y = a->dir.y - b->dir.y;
    d.z = a->dir.z - b->dir.z;
    FUN_40efa0(&e, &b->pos, &a->pos);
    FUN_40f1f0((Vec3_40f1f0 *)&f, (Vec3_40f1f0 *)&d, (Vec3_40f1f0 *)&e);
    float len = FUN_40f0e0(&f);
    int k = b->kind;
    if (0.3691399f >= len)
        return (k == 0 || k == 1 || k == 2) ? 0x13 : 0x10;
    return (k == 0 || k == 1 || k == 2) ? 0x12 : 0x11;
}
KEEP_FUNCTION(FUN_475f70)

void FUN_40f050(Vec3_40f480 *out, const Vec3_40f480 *v, float s);
void FUN_40ef40(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_40f080(Vec3_40f480 *out, const Vec3_40f480 *v, float length);
// opaque aliases: the EXE treats these callees as clobbering every scratch register
void FUN_40f1f0_opaque(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *dir);
void FUN_40f080_opaque(Vec3_40f480 *out, const Vec3_40f480 *v, float length);
float FUN_449390(float x);
extern const float g_62806c;

struct Wheel_502270
{
    char pad0[0x4c];
    Vec3_40f480 f4c;
    Vec3_40f480 f58;
    Vec3_40f480 f64;
    char pad70[0xc];
    Vec3_40f480 f7c;
    Vec3_40f480 f88;
    char pad94[0xc];
    Vec3_40f480 fa0;
    float fac;
    char padb0[4];
    float fb4;
    float fb8;
    float fbc;
};
struct Body_502270
{
    char pad0[0x248];
    Wheel_502270 *wheels[4];
    char pad258[0xe0];
    float f338;
    char pad33c[0xf0];
    float f42c;
    char pad430[0xf0];
    float f520;
    char pad524[0xf0];
    float f614;
};
struct Tune_502270
{
    char pad0[0x20a8];
    float grip;
};
struct Car_502270
{
    char pad0[0x50];
    float f50;
    float f54;
    char pad58[0x25c];
    Tune_502270 *tune;
    char pad2b8[0xa7e];
    signed char fd36;
};

void FUN_502270(Car_502270 *car, Body_502270 *body)
{
    float r = g_62806c - car->fd36 * 0.083333336f;
    if (r < 0.0f)
        r = 0.0f;
    else if (r > g_62806c)
        r = g_62806c;
    float g = car->tune->grip * r;
    Wheel_502270 **wp = body->wheels;
    for (int n = 4; n; n--, wp++)
    {
        Wheel_502270 *w = *wp;
        float t = w->fb4;
        Vec3_40f480 a;
        Vec3_40f480 b;
        Vec3_40f480 c;
        Vec3_40f480 d;
        FUN_40f050(&w->f7c, &w->f58, w->fbc + w->fb8);
        FUN_40f050(&w->f88, &w->f64, t);
        FUN_40f050(&a, &w->f4c, w->fac);
        FUN_40f1f0_opaque(&b, &a, &w->f58);
        FUN_40efa0(&c, &a, &b);
        FUN_40f050(&b, &b, g);
        FUN_40ef40(&d, &c, &b);
        FUN_40f080_opaque(&d, &d, FUN_449390(w->fac));
        FUN_40efa0(&w->fa0, &d, &a);
    }
    car->f50 = (body->f42c + body->f338) * 0.5f;
    car->f54 = (body->f614 + body->f520) * 0.5f;
}
KEEP_FUNCTION(FUN_502270)

struct Sprite_465860
{
    int id;
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha,
                    int shared);
};
struct Sound_465970
{
    void FUN_465970();
};
struct Sprite_465310
{
    void FUN_4653c0(float x, float y, float time, int next);
};
struct Result_4fc830
{
    char pad0[0x5828];
    char rank[0xa0];
    char laps[0xa0];
    char title[0xa0];

    void FUN_4fc830(int kind);
};

void Result_4fc830::FUN_4fc830(int kind)
{
    Sprite_465860 *s1 = (Sprite_465860 *)title;
    s1->FUN_465860(0, -1, -1, 2, 3, 170.0f, -70.0f, 1.0f, 1.0f, 0.6f, 0);
    Sprite_465860 *s2 = (Sprite_465860 *)laps;
    s2->FUN_465860(0, -1, -1, 3, 3, 170.0f, -70.0f, 1.0f, 1.0f, 0.6f, 0);
    Sprite_465860 *s3 = (Sprite_465860 *)rank;
    s3->FUN_465860(0, -1, -1, 4, 3, -500.0f, -90.0f, 1.0f, 1.0f, 3.0f, 0);
    s1->id = (kind <= 3) + 0x2b001e;
    switch (kind)
    {
    case 0:
        s2->id = 0x2b0031;
        s3->id = 0x2c0086;
        break;
    case 1:
        s2->id = 0x2b0030;
        s3->id = 0x2c0085;
        break;
    case 2:
        s2->id = 0x2b002f;
        s3->id = 0x2c0084;
        break;
    case 3:
        s2->id = 0x2b002e;
        s3->id = 0x2c0083;
        break;
    case 4:
        s2->id = 0x2b002d;
        s3->id = 0x2c0080;
        break;
    case 5:
        s2->id = 0x2b002c;
        s3->id = 0x2c0081;
        break;
    case 6:
        s2->id = 0x2b002b;
        s3->id = 0x2c0082;
        break;
    }
    ((Sound_465970 *)s1)->FUN_465970();
    ((Sound_465970 *)s2)->FUN_465970();
    ((Sprite_465310 *)s3)->FUN_4653c0(30.0f, -90.0f, 0.8f, 0);
    ((Sound_465970 *)s3)->FUN_465970();
}
KEEP_METHOD(void, Result_4fc830, FUN_4fc830, (int))

struct Color4_46bd30
{
    float r, g, b, a;
};
struct Entry_899b98
{
    int f0;
    int f4;
    Color4_46bd30 diffuse;
    Color4_46bd30 specular;
    Color4_46bd30 ambient;
};
struct Global_7f9460
{
    int FUN_55a930();
};
struct Car_46bd30
{
    char pad0[0x11];
    signed char b11;
    char pad12[0x58 - 0x12];
    float fade;
    char pad5c[0xb0 - 0x5c];
    char fb0[0xd10 - 0xb0];
    int fd10;
    int pad_d14;
    int fd18;
};
Entry_899b98 *FUN_4082b0(int a, int kind, int b);
Entry_899b98 *FUN_4082b0_o(int a, int kind, int b);
extern Global_7f9460 g_7f9460;
extern Color4_46bd30 g_7f944c;
extern Color4_46bd30 g_7f943c;
extern Color4_46bd30 g_7f942c;
extern float g_7f9428;
extern float g_7f9424;
extern const float g_62806c;
extern const float g_5a91bc;
extern int g_78026c;
float FUN_449360(float x);
char FUN_43f9c0();
int FUN_46c550();
void FUN_469600_c(Car_46bd30 *car, int a, int b);
void FUN_409f90(void *);
void FUN_40d840(int);
void FUN_410740();
void FUN_4107a0(Entry_899b98 *l);
void FUN_40a410(float);
void FUN_40a440(float);
void FUN_40a290(float, float, float);
void FUN_40a010();

// NONMATCHING: the EXE saves ebp only around the FUN_55a930 block (specular pointer); copy register order differs
void FUN_46bd30(Car_46bd30 *car)
{
    Entry_899b98 *l = FUN_4082b0(2, 0, 0);
    Color4_46bd30 *dif = &l->diffuse;
    g_7f944c = *dif;
    float fade = car->fade;
    int restore = 0;
    if (g_7f9460.FUN_55a930())
    {
        g_7f944c = *dif;
        Color4_46bd30 *spec = &l->specular;
        g_7f943c = *spec;
        g_7f942c = l->ambient;
        if (car->fd10 == 1)
        {
            restore = 1;
            if (!FUN_43f9c0())
                g_7f9428 += 0.18849552f;
            float v = FUN_449360(g_7f9428);
            float w = v * 0.0f;
            dif->r = v;
            dif->g = w;
            dif->b = w;
            spec->r = v;
            spec->g = w;
            spec->b = w;
            l->ambient.r = v;
            l->ambient.g = w;
            l->ambient.b = w;
            FUN_410740();
            FUN_4107a0(l);
        }
    }
    dif->r *= fade;
    dif->g *= fade;
    dif->b *= fade;
    FUN_40d840(2);
    FUN_409f90(car->fb0);
    if (FUN_46c550())
    {
        if (car->fd18 > 0)
        {
            float t = g_7f9424;
            if (g_78026c == 16)
            {
                t += g_62806c;
                g_7f9424 = t;
            }
            float a = FUN_449360(t * g_628268 * g_5a29dc) * g_5b3a28;
            FUN_40a410(a);
            FUN_40a440(a);
            FUN_40a290(0.0f, (float)car->fd18 * g_5a91bc, 0.0f);
        }
        else
            g_7f9424 = 0.0f;
    }
    FUN_469600_c(car, car->b11, 0);
    FUN_40a010();
    *dif = g_7f944c;
    FUN_40d840(2);
    if (restore)
    {
        Entry_899b98 *FUN_4082b0_o(int a, int kind, int b);
        l = FUN_4082b0_o(2, 0, 0);
        l->diffuse = g_7f944c;
        l->specular = g_7f943c;
        l->ambient = g_7f942c;
    }
}
KEEP_FUNCTION(FUN_46bd30)

struct Rec_4965a0
{
    int f0;
    int f4;
    char pad8[0xc];
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    float f28;
    char pad2c[0x44 - 0x2c];
};
struct Node_44d720;
struct Table_4f1210;
struct Res_m3gs;
struct Dict_m3gs;
int FUN_44d720(const char *name, void *a2, int *a3, int id, int single, int a6, int shuffle, Node_44d720 *preset, int count, int a10);
int FUN_4f1210(char *key, Table_4f1210 *t);
int FUN_4f12a0(const char *path, Res_m3gs *r, int async, int lock);
int FUN_4f1a90(const char *name, Dict_m3gs *d);
unsigned int FUN_4f1ba0(const char *name, Dict_m3gs *d);
void FUN_44bf80(int *a, unsigned int n, unsigned short seed);
void FUN_44d6c0(int key, int id);
char FUN_456d60();
int FUN_4961f0();
void FUN_47cf40(int a, int b);
void FUN_43f950_opaque(int value);
int FUN_4f1210_opaque(char *key, Table_4f1210 *t);
extern Rec_4965a0 *g_83637c_r;
extern int g_836384;
extern int g_780258;
extern char g_836350[];
extern int g_836388;
extern int g_8363a0;
extern int g_83639c;
extern int g_67e6a4;
extern int g_67e6a8;
extern int g_67e6b4;
extern unsigned char g_7c25b7[][5];
extern const char g_5a4330[];
extern const char g_5a433c[];
extern const char g_5a434c[];
extern const char g_5a4360[];
extern const char g_5c1de8[];
extern const char g_5c1dd4[];
extern const char g_5c1dc4[];
extern const char g_5c1dac[];
extern const char g_5c1d6c[];
extern const char g_5c1734[];
extern const char g_5c16bc[];
extern const char g_5c16f0[];
extern const char g_5c1678[];
extern const char g_5c179c[];
extern const char g_5c1790[];
extern const char g_5c177c[];
extern const char g_5c1768[];
extern const char g_6255d5[];
extern const char *g_67e748[];

static __forceinline int load_4965a0(const char *dir, const char *file)
{
    return FUN_44d720(dir, (void *)file, (int *)g_836350, 0, 0, 1, 0, 0, 0, 0);
}

// NONMATCHING: register choice of the table loads and fill loops (EXE keeps the index in eax, loads in ecx/edx)
char FUN_4965a0()
{
    int ids[60];
    if (g_780258 == 4)
    {
        switch (g_836384)
        {
        case 0:
            g_836384 = 3;
        case 3:
        {
            bool ok;
            switch (g_83637c_r->f14)
            {
            case 0:
                if (g_83637c_r->f0 == 0)
                {
                    ok = load_4965a0(g_5a4330, g_5c1de8) != 0;
                    FUN_43f950_opaque(1);
                }
                else
                {
                    ok = load_4965a0(g_5a433c, g_5c1dd4) != 0;
                    FUN_43f950_opaque(0);
                }
                break;
            case 3:
                switch (g_83637c_r->f0)
                {
                case 0:
                    ok = load_4965a0(g_5a4360, g_5c1734) != 0;
                    FUN_43f950_opaque(3);
                    break;
                case 1:
                    ok = load_4965a0(g_5a434c, g_5c16bc) != 0;
                    FUN_43f950_opaque(2);
                    break;
                case 2:
                    ok = load_4965a0(g_5a4360, g_5c16f0) != 0;
                    FUN_43f950_opaque(3);
                    break;
                case 3:
                    ok = load_4965a0(g_5a434c, g_5c1678) != 0;
                    FUN_43f950_opaque(2);
                    break;
                default:
                    return 0;
                }
                break;
            case 5:
            {
                unsigned int i = g_83637c_r->f0;
                if (i < 5)
                {
                    ok = load_4965a0(g_5c179c, g_67e748[i]) != 0;
                    FUN_43f950_opaque(1);
                }
                else if (i < 10)
                {
                    ok = load_4965a0(g_5c1790, g_67e748[i - 5]) != 0;
                    FUN_43f950_opaque(0);
                }
                else if (i < 15)
                {
                    ok = load_4965a0(g_5c177c, g_67e748[i - 10]) != 0;
                    FUN_43f950_opaque(1);
                }
                else
                {
                    ok = load_4965a0(g_5c1768, g_67e748[i - 15]) != 0;
                    FUN_43f950_opaque(0);
                }
                break;
            }
            default:
                return 0;
            }
            if (!ok)
                return 0;
            Rec_4965a0 *r2 = g_83637c_r;
            if (r2->f14 == 4)
            {
                int i;
                switch (r2->f0)
                {
                case 0:
                    for (i = 0; i < 60; i++)
                        ids[i] = i;
                    FUN_44bf80(ids, 60, 25);
                case 1:
                    for (i = 0; i < 15; i++)
                        ids[i] = i;
                    for (i = 0; i < 15; i++)
                        ids[i + 15] = i + 30;
                    FUN_44bf80(ids, 30, 0x49);
                case 2:
                    for (i = 0; i < 15; i++)
                        ids[i] = i + 15;
                    for (i = 0; i < 15; i++)
                        ids[i + 15] = i + 45;
                    FUN_44bf80(ids, 30, 0x2a);
                }
                for (i = 0; i < 15; i++)
                    FUN_44d6c0(i, ids[i]);
                r2 = g_83637c_r;
            }
            if (r2->f20 == 6 || r2->f20 == 1)
            {
                int t;
                if (g_780258 == 4)
                    t = 300 / (unsigned char)FUN_456d60() * 60;
                else
                    t = (int)(r2->f28 * 6e+01f);
                g_836388 = t;
                g_8363a0 = t;
            }
            g_836384 = 4;
        }
        case 4:
            return 1;
        }
        return 0;
    }
    switch (g_836384)
    {
    case 0:
    {
        if (!FUN_4f12a0(g_5c1dac, (Res_m3gs *)g_836350, 1, 0))
            return 0;
        Rec_4965a0 *tab = (Rec_4965a0 *)FUN_4f1a90(g_5c1d6c, (Dict_m3gs *)g_836350);
        unsigned int n = FUN_4f1ba0(g_5c1d6c, (Dict_m3gs *)g_836350);
        for (unsigned int i = 0; i < n; i++)
        {
            if (tab[i].f0 == g_67e6a4 && tab[i].f4 == g_67e6a8)
            {
                Rec_4965a0 *r = &tab[i];
                g_83637c_r = r;
                if (r->f4 == 1)
                    g_83639c = 0;
                if (r->f20 == 6 || r->f20 == 1)
                    g_836388 = FUN_4961f0();
                g_836384 = 3;
                return 0;
            }
        }
        return 0;
    }
    case 3:
    {
        int v = FUN_4f1210_opaque((char *)g_83637c_r->f18, (Table_4f1210 *)g_836350);
        Rec_4965a0 *r = g_83637c_r;
        int kind = r ? r->f14 : 0;
        if (!FUN_44d720(g_5c1dc4, (void *)g_6255d5, (int *)g_836350, 0, 0, 1, kind == 4, (Node_44d720 *)r->f18, v, 0))
            return 0;
        g_67e6b4 = g_7c25b7[g_67e6a4][g_67e6a8];
        r = g_83637c_r;
        if (!r || r->f20 != 4)
            FUN_47cf40(r->f1c, 0);
        g_836384 = 4;
    }
    case 4:
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4965a0)

struct Node_479ba0
{
    short x;
    short z;
    short y;
};
struct RouteA_804480
{
    short magic;
    short pad;
    Node_479ba0 nodes[(0x1030 - 4) / 6];
};
struct RouteB_80a670
{
    short magic;
    short pad;
    Node_479ba0 nodes[(0x70c - 4) / 6];
};
struct Obj_479ba0
{
    int type;
    int f4;
    short idx;
};
struct Vec4_479ba0
{
    float x, y, z, w, v;
};
extern RouteA_804480 g_804480[][6];
extern RouteB_80a670 g_80a670[][12];
extern const float g_59943c;
void FUN_40a7d0_v(Vec4_479ba0 *out, const Vec4_479ba0 *v);
void FUN_46ffc0(Node_479ba0 *n, Vec4_479ba0 *out);
char *FUN_44bed0(int sel);
float FUN_449380(float x);

float FUN_479ba0(Obj_479ba0 *o, Vec3_40f480 *pt, unsigned char a, unsigned char b)
{
    FUN_409f90((void *)FUN_44bed0(o->type));
    int t = o->type;
    int ib = b;
    int ia = a;
    short *r;
    if (t == 0)
        r = ib >= 6 ? 0 : &g_804480[ia][ib].magic;
    else
        r = &g_80a670[ia][ib].magic;
    if (*r == 0x4f53)
    {
        Node_479ba0 *n = &((Node_479ba0 *)(r + 2))[o->idx];
        Vec4_479ba0 v;
        v.x = g_5a29ec * (g_62818c * (float)n->x);
        short sy = n->y;
        sy <<= 1;
        sy >>= 1;
        v.y = g_5a29ec * (g_62818c * (float)sy);
        v.z = g_5a29ec * (g_62818c * (float)n->z);
        v.w = (n->y & 0x8000) ? (-3.691162f) : 1.3840332f;
        *(int *)&v.v = 0;
        if (!(v.w <= 1.1920929e-07f))
        {
            FUN_40a7d0_v(&v, &v);
            Vec4_479ba0 u;
            FUN_46ffc0(&((Node_479ba0 *)(r + 2))[o->idx + 1], &u);
            if (!(u.w <= 1.1920929e-07f))
            {
                FUN_40a7d0_v(&u, &u);
                float dx = u.x - v.x;
                float dz = u.z - v.z;
                float cross = (pt->x - v.x) * dz - (pt->z - v.z) * dx;
                float len = FUN_449380(dz * dz + dx * dx);
                if (len > 0.0f)
                {
                    FUN_40a010();
                    return -(cross / len);
                }
            }
        }
    }
    FUN_40a010();
    return g_59943c;
}
KEEP_FUNCTION(FUN_479ba0)

struct Info_4866c0
{
    char pad0[0x1c];
    int f1c;
};
struct Car_46f350
{
    unsigned char id;
    char pad1[0x11 - 1];
    signed char model;
};
struct Vec3_46f350
{
    float x, y, z;
};
struct Zero15_46f350
{
    int a, b, c;
    short d;
    char e;
};
Info_4866c0 *FUN_4866c0(int m);

#define F32(o) (*(float *)((char *)car + (o)))
#define U32(o) (*(unsigned int *)((char *)car + (o)))
#define U16(o) (*(unsigned short *)((char *)car + (o)))
#define U8(o) (*(unsigned char *)((char *)car + (o)))

// NONMATCHING: first draft (store scheduling)
void FUN_46f350(Car_46f350 *car)
{
    unsigned int fl = U32(0x2f0);
    F32(0x2c8) = 0.0f;
    F32(0x2d0) = g_59943c;
    F32(0x2d8) = 0.0f;
    F32(0x2dc) = 0.0f;
    F32(0x2e0) = 0.0f;
    F32(0x2e4) = 0.0f;
    F32(0x2e8) = 0.0f;
    F32(0x2ec) = 0.0f;
    F32(0x2f8) = 0.0f;
    U32(0x4) = 0;
    U32(0x8) = 0;
    U32(0xc) = 0;
    F32(0x2d4) = g_62806c;
    U32(0x2f0) = (fl & 0xfffffc04) | 4;
    F32(0x300) = (-3.4028235e+38f);
    U8(0x329) = 0x7f;
    U32(0x30c) = FUN_4866c0(car->model)->f1c;
    U32(0x314) = 0;
    U32(0x318) = 0;
    F32(0x58) = g_62806c;
    U8(0xd22) = 0;
    U8(0xd23) = 0;
    F32(0xd24) = 0.0f;
    U32(0xae8) = 0x19a;
    U32(0xc60) = 0x19a;
    U32(0xdd4) = 0x19a;
    U32(0xda0) = 0x19a;
    U32(0xda8) = 0x19a;
    U32(0xe74) = 0x19a;
    U32(0xc5c) &= 0xff3fffff;
    *(Zero15_46f350 *)((char *)car + 0x100c) = Zero15_46f350();
    *(Zero15_46f350 *)((char *)car + 0x101b) = Zero15_46f350();
    U16(0xb4c) = 0;
    U16(0xb4e) = 0;
    *(Vec3_46f350 *)((char *)car + 0xaf4) = *(Vec3_46f350 *)((char *)car + 0x14);
    F32(0xb00) = 0.0f;
    F32(0xb04) = 0.0f;
    F32(0xb08) = 0.0f;
    F32(0xb0c) = 0.0f;
    F32(0xb10) = 0.0f;
    F32(0xb68) = 0.0f;
    F32(0xbb0) = 0.0f;
    U8(0xb52) = 0;
    U32(0xb58) = 0;
    U32(0xb5c) = 0;
    U16(0xb60) = 0;
    U8(0xb53) = 0;
    U16(0xb62) = 0;
    U16(0xb64) = 0;
    U8(0xb6c) = 0;
    U16(0xb66) = 0;
    U16(0xb72) = 0;
    F32(0xb54) = 1e+05f;
    U8(0xc30) = 2;
    U8(0xc32) = 0xff;
    U8(0xc31) = 0xff;
    F32(0xbb8) = 0.0f;
    F32(0xbbc) = 0.0f;
    F32(0xb78) = 0.0f;
    F32(0xb7c) = 0.0f;
    F32(0xb80) = 0.0f;
    F32(0xb84) = 0.0f;
    F32(0xb88) = 0.0f;
    F32(0xb8c) = 0.0f;
    F32(0xb90) = 0.0f;
    F32(0xb94) = 0.0f;
    F32(0xb98) = 0.0f;
    F32(0xb9c) = 0.0f;
    F32(0xba0) = 0.0f;
    F32(0xba4) = 0.0f;
    F32(0xba8) = 0.0f;
    F32(0xbac) = 0.0f;
    F32(0xbc8) = 0.0f;
    F32(0xbe4) = 0.0f;
    F32(0xbec) = 0.0f;
    F32(0xbd0) = 0.0f;
    F32(0xbd4) = 0.0f;
    F32(0xbd8) = 0.0f;
    U8(0xc36) = 0;
    U8(0xc37) = 0;
    U32(0xc20) = 0;
    U16(0xc24) = 0;
    U16(0xc2c) = 0;
    U16(0xc2e) = 0;
    U16(0xc26) = 0;
    U8(0xc33) = 0;
    U32(0xc48) = 0;
    U16(0xc2a) = 0;
    U32(0xc58) = 0;
    U16(0xc28) = 0;
    U8(0xc42) = 0;
    F32(0xbb4) = 1e+05f;
    F32(0xbc0) = g_62806c;
    F32(0xbe0) = g_62806c;
    F32(0xbe8) = g_62806c;
    U8(0xc38) = 0xff;
    U8(0xc34) = car->id + 2;
    F32(0x1d4) = 0.0f;
    F32(0x1d0) = 0.0f;
    U32(0x1d8) = 1;
    F32(0xbf0) = (-3.4028235e+38f);
    F32(0xbf4) = (-3.4028235e+38f);
    F32(0xbf8) = (-3.4028235e+38f);
    F32(0xbfc) = (-3.4028235e+38f);
    F32(0xc00) = (-3.4028235e+38f);
    F32(0xc04) = (-3.4028235e+38f);
    F32(0xc08) = g_59943c;
    F32(0xc0c) = g_59943c;
    F32(0xc10) = g_59943c;
    F32(0xc14) = g_59943c;
    F32(0xc18) = g_59943c;
    F32(0xc1c) = g_59943c;
    U32(0xb18) = 0xb4;
}
KEEP_FUNCTION(FUN_46f350)
#undef F32
#undef U32
#undef U16
#undef U8

struct Rank_477510
{
    char pad0[0x3c];
    int seg;
    float frac;
    char pad44[4];
    int rel;
    int car;
    char pad50[4];
    int active;
    char pad58[0x74 - 0x58];
    unsigned char place;
    char pad75[0xa0 - 0x75];
};
struct Order_80fb1c
{
    int seg;
    float frac;
    float sum;
    int rel;
    int who;
};
struct Racer5_m3gs;
struct Car_477510
{
    char pad0[0x260];
    unsigned short seg;
    char pad262[0xbc4 - 0x262];
    float sum;
    char padbc8[0xbdc - 0xbc8];
    float frac;
    char padbe0[0xc20 - 0xbe0];
    int rel;
    char padc24[0xc36 - 0xc24];
    unsigned char place;
    unsigned char prev;
};
struct CarSlot_477510
{
    Car_477510 *car;
    char pad[0x38];
};
extern Rank_477510 *g_80fb00_o;
extern int g_80fb04;
extern Order_80fb1c *g_80fb1c;
extern char g_80fb18;
extern int g_80fb2c;
extern int g_64e190;
extern int g_64e194;
extern int g_8037b8;
extern Car_477510 *g_799d18_o;
extern CarSlot_477510 g_799b38_o[];
unsigned int FUN_44ff10();
float FUN_4a6cf0(Racer5_m3gs *c);
int __cdecl FUN_4772d0(const void *a, const void *b);
void FUN_580cb0(void *base, unsigned int n, unsigned int size, int(__cdecl *cmp)(const void *, const void *));

static __forceinline void set_477510(Car_477510 *c, int place, Order_80fb1c *o)
{
    c->prev = c->place;
    c->place = (unsigned char)place;
    c->rel = o->rel;
    c->sum = o->sum;
    c->frac = o->frac;
}

// NONMATCHING: first draft
void FUN_477510()
{
    if (FUN_44ff10() || !g_80fb00_o)
        return;
    Order_80fb1c *list = g_80fb1c;
    if (!list)
        return;
    int n = 0;
    Car_477510 *me = g_799d18_o;
    Order_80fb1c *o;
    if (g_80fb18)
    {
        for (int k = 0; k < g_80fb04; k++)
        {
            Rank_477510 *r = &g_80fb00_o[k];
            if (!r->active)
                continue;
            o = &list[r->place];
            o->seg = r->seg;
            o->frac = r->frac;
            if (0.0f > o->frac)
                o->frac = 0.0f;
            o->frac -= (float)(int)o->frac;
            o->sum = (float)o->seg + o->frac;
            o->rel = o->seg - me->seg;
            o->who = k;
            n++;
        }
        o = &list[me->place];
        o->frac = FUN_4a6cf0((Racer5_m3gs *)me);
        if (0.0f > o->frac)
            o->frac = 0.0f;
        o->frac -= (float)(int)o->frac;
        o->sum = (float)me->seg + o->frac;
    }
    else
    {
        o = list;
        for (int k = g_80fb04 - 1; k >= 0; k--)
        {
            Rank_477510 *r = &g_80fb00_o[k];
            if (!r->active)
                continue;
            o->seg = r->seg;
            o->frac = r->frac;
            if (0.0f > o->frac)
                o->frac = 0.0f;
            o->frac -= (float)(int)o->frac;
            o->sum = (float)o->seg + o->frac;
            o->rel = o->seg - me->seg;
            o->who = k;
            o++;
            n++;
        }
        o->frac = FUN_4a6cf0((Racer5_m3gs *)me);
        if (0.0f > o->frac)
            o->frac = 0.0f;
        o->frac -= (float)(int)o->frac;
        o->sum = (float)me->seg + o->frac;
        g_80fb18 = 1;
    }
    o->seg = me->seg;
    n++;
    o->rel = 0;
    o->who = -1;
    if (n > 1)
        FUN_580cb0(g_80fb1c, n, sizeof(Order_80fb1c), FUN_4772d0);
    list = g_80fb1c;
    g_64e190 = list[0].who;
    g_64e194 = list[n - 1].who;
    Rank_477510 *ranks = g_80fb00_o;
    g_80fb2c = n;
    for (int i = 0; i < n; i++)
    {
        o = &list[i];
        if (o->who < 0)
            set_477510(me, i, o);
        else
        {
            ranks[o->who].place = (unsigned char)i;
            ranks[o->who].rel = o->rel;
            if (ranks[o->who].car >= 0)
                set_477510(g_799b38_o[ranks[o->who].car].car, i, o);
        }
    }
    g_8037b8 = 0;
    if ((!ranks || g_64e190 < 0 || !&ranks[g_64e190]) && n >= 2 && g_80fb1c[1].rel < -25)
        g_8037b8 = 1;
}
KEEP_FUNCTION(FUN_477510)

struct Vec3;
struct Shadow_m3gz;
struct Vec3_m3gz;
struct Pos_469ff0
{
    float x, y, z;
};
struct Part_469ff0
{
    int model;
    Pos_469ff0 pos;
};
struct Wheel_469ff0
{
    int m0;
    int m1;
    int m2;
    int m3;
    Pos_469ff0 pos;
    float ang;
};
struct Desc_469ff0
{
    int body;
    int f4;
    int shadow0;
    int fc;
    int shadow1;
    int f14;
    int f18;
    Pos_469ff0 p1c;
    Part_469ff0 parts[2];
    int f48;
    Pos_469ff0 p4c;
    float a58;
    int pad5c;
    int f60;
    int f64;
    Pos_469ff0 p68;
    float f74;
    float f78;
    int f7c;
    int f80;
    int f84;
    Wheel_469ff0 wheels[4];
};
struct Car_469ff0
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char model;
    unsigned char paint;
    char pad13[0x32 - 0x13];
    short s32;
    char pad34[0x38 - 0x34];
    int f38;
    int pad3c;
    short s40[4];
    char pad48[0x164 - 0x48];
    short s164[2];
    char pad168[0x1c4 - 0x168];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    unsigned int f1f4;
    char pad1f8[0x2bc - 0x1f8];
    Shadow_m3gz *sh0;
    char pad2c0[4];
    Shadow_m3gz *sh1;
    char pad2c8[0x2fc - 0x2c8];
    float wing;
};
extern Desc_469ff0 *g_5b2f68[];
extern int g_64d120[];
extern const float g_628254;
extern const float g_5a460c;
float __fastcall FUN_4493a0(int v);
void FUN_422550(Shadow_m3gz *sh, const Vec3_m3gz *light);
void FUN_422740(int a);
void FUN_40a2d0(const Vec3 *v);
void FUN_4052b0();
void FUN_4052c0();
void FUN_409ef0();
void FUN_405360(int, int, int, int, int, int);
void FUN_40a3e0(float);

static __forceinline float rot_469ff0(short v)
{
    return FUN_4493a0(v) * g_628254;
}

static __forceinline float rot_469ff0i(int v)
{
    return FUN_4493a0(v) * g_628254;
}

#define DRAW_469ff0(m) FUN_405360((m), 1, 0, g_64d120[car->model], car->paint, 0)
#define PLAIN_469ff0(m) FUN_405360((m), 1, 0, 0, -1, 0)

// NONMATCHING: the EXE keeps -1 in ebp and spills f38 to the type argument slot
void FUN_469ff0(Car_469ff0 *car, int type)
{
    Desc_469ff0 *d = g_5b2f68[type];
    float wa[4];
    float wb[4];
    wa[0] = rot_469ff0(car->s40[0]);
    wa[1] = rot_469ff0(car->s40[1]);
    wa[2] = rot_469ff0(car->s40[2]);
    wa[3] = rot_469ff0(car->s40[3]);
    wb[0] = rot_469ff0(car->s32);
    wb[1] = rot_469ff0(car->s32);
    int f38 = car->f38;
    wb[2] = 0.0f;
    wb[3] = 0.0f;
    unsigned int f1f4 = car->f1f4;
    if (d->f64 == -1)
        car->flags |= 0x800;
    else
        car->flags &= ~0x800;
    if (d->shadow0 != -1)
        FUN_422550(car->sh0, (const Vec3_m3gz *)((char *)FUN_4082b0(1, 0, 0) + 0x44));
    FUN_4052b0();
    for (int k = 0; k < 2; k++)
    {
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->parts[k].pos);
        FUN_40a410(rot_469ff0(car->s164[k]));
        DRAW_469ff0(d->parts[k].model);
        FUN_40a010();
    }
    if (d->f14 != -1)
        DRAW_469ff0(d->f14);
    FUN_4052c0();
    if (d->shadow1 != -1)
        FUN_422550(car->sh1, (const Vec3_m3gz *)((char *)FUN_4082b0(1, 0, 0) + 0x44));
    FUN_422740((int)car->sh0);
    FUN_4052b0();
    DRAW_469ff0(d->body);
    FUN_409ef0();
    FUN_40a2d0((const Vec3 *)&d->p4c);
    FUN_40a3e0(d->a58);
    PLAIN_469ff0(d->f48);
    FUN_40a010();
    if (d->f18 != -1)
    {
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p1c);
        if (car->model == 5)
        {
            float s = car->speed * g_5a460c * 0.7291667f;
            if (3e+02f >= s)
            {
                car->wing = (-0.30543262f) * (0.0033333334f * s);
            }
            else
            {
                float v = (g_5b3a14 - s) * g_6280ec * g_5b3a18;
                car->wing = v;
                if (v > 0.0f)
                    car->wing = 0.0f;
            }
            FUN_40a3e0(car->wing);
            DRAW_469ff0(d->f18);
        }
        else
            PLAIN_469ff0(d->f18);
        FUN_40a010();
    }
    if (d->f64 != -1)
    {
        if (car->flags & 0x100)
        {
            if (d->f78 > car->wing)
            {
                car->wing = d->f78 / d->f74 + car->wing;
                if (car->wing > d->f78)
                    car->wing = d->f78;
            }
            else
                car->flags |= 0x800;
        }
        else if (car->wing > 0.0f)
        {
            car->wing -= d->f78 / d->f74;
            if (0.0f > car->wing)
                car->wing = 0.0f;
        }
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p68);
        FUN_40a3e0(car->wing);
        DRAW_469ff0(d->f64);
        FUN_40a010();
    }
    PLAIN_469ff0(d->fc);
    if (d->f60 != -1 && (car->flags & 0x100) && (car->flags & 0x800))
        PLAIN_469ff0(d->f60);
    if (!f38)
    {
        if (!(car->flags & 0x300))
            PLAIN_469ff0(d->f7c);
        else
            PLAIN_469ff0(d->f80);
    }
    else
    {
        PLAIN_469ff0(d->f84);
        if (car->model == 5)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->p1c);
            FUN_40a3e0(car->wing);
            PLAIN_469ff0(0x4001a);
            FUN_40a010();
        }
    }
    for (int w = 0; w < 4; w++)
    {
        Wheel_469ff0 *wh = &d->wheels[w];
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&wh->pos);
        if (wh->ang != 0.0f)
            FUN_40a440(wh->ang);
        if (wb[w] != 0.0f)
            FUN_40a410(wb[w]);
        if (wh->m1 != -1)
            PLAIN_469ff0(wh->m1);
        if (wa[w] != 0.0f)
            FUN_40a3e0(wa[w]);
        PLAIN_469ff0(wh->m0);
        if (wh->m2 != -1)
        {
            int m = wh->m2;
            if (f38 > 200 && f1f4 > 0)
                m = wh->m3;
            PLAIN_469ff0(m);
        }
        FUN_40a010();
    }
    FUN_4052c0();
}
KEEP_FUNCTION(FUN_469ff0)
#undef DRAW_469ff0
#undef PLAIN_469ff0

struct Car_46d180;
struct Target_46d180;
struct Vec3_449800;
struct Car_46d250
{
    int key;
    char pad4[0x14 - 4];
    Vec3_40f480 pos;
    char pad20[0x64 - 0x20];
    short s64;
    char pad66[0x314 - 0x66];
    Car_46d250 *next;
    char pad318[0x320 - 0x318];
    int f320;
    char pad324[0xc5c - 0x324];
    unsigned int fc5c;
};
struct CarSlot_46d250
{
    Car_46d250 *car;
    char pad[0x38];
};
struct Pair_800af8
{
    int a;
    int b;
    Vec3_40f480 pa;
    Vec3_40f480 pb;
    Vec3_40f480 dir;
    float dist;
    float level;
    signed char c34;
    signed char c35;
    signed char c36;
    char pad37;
};
extern Pair_800af8 g_800af8[10];
extern unsigned char g_79fb48[];
extern CarSlot_46d250 g_799b38_p[];
extern Car_46d250 *g_799d18_p;
extern float g_802af0[];
extern signed char g_5b3db0[][4];
extern short g_8037b0;
extern float g_804384;
extern const float g_62813c;
int FUN_45c440();
short FUN_45c450();
short FUN_45c460();
char FUN_46d180(Car_46d180 *c, Target_46d180 *t);
float FUN_449470(float a);
void FUN_449800(Vec3_449800 *out, const Vec3_449800 *v);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
int __stdcall FUN_4493b0(float x);
extern "C" double __cdecl fabs(double);
#pragma intrinsic(fabs)

static __forceinline Car_46d250 *car_46d250(int i)
{
    return (g_79fb48[i] & 3) == 2 ? g_799b38_p[i].car : 0;
}

static __forceinline signed char level_46d250(float d)
{
    if (4.0f >= d)
        return 6;
    if (6.4f >= d)
        return 5;
    if (8.8f >= d)
        return 4;
    if (11.2f >= d)
        return 3;
    if (13.6f >= d)
        return 2;
    if (16.0f >= d)
        return 1;
    return 0;
}

static __forceinline void link_46d250(Pair_800af8 *p, Car_46d250 *a, Car_46d250 *b)
{
    p->pa = a->pos;
    p->pa.y += g_62806c;
    p->pb = b->pos;
    p->pb.y += g_62806c;
    Vec3_40f480 d;
    FUN_40efa0(&d, &a->pos, &b->pos);
    FUN_449800((Vec3_449800 *)&p->dir, (Vec3_449800 *)&d);
}

// NONMATCHING: first draft
void FUN_46d250()
{
    Car_46d250 *me = g_799d18_p;
    signed char budget = 10;
    for (int pi = 0; pi < 10; pi++)
    {
        Pair_800af8 *p = &g_800af8[pi];
        if (p->a == 0x19a && p->b == 0x19a)
            continue;
        Car_46d250 *ca = car_46d250(p->a);
        Car_46d250 *cb = car_46d250(p->b);
        if (!ca || !cb)
        {
            if (ca)
                ca->fc5c &= 0xffff7fff;
            else if (cb)
                cb->fc5c &= 0xffff7fff;
            p->a = 0x19a;
            p->b = 0x19a;
            continue;
        }
        float dist = g_802af0[ca->key * 24 + cb->key];
        if (FUN_45c440() != 9)
        {
            ca->fc5c &= 0xffff7fff;
            cb->fc5c &= 0xffff7fff;
            p->a = 0x19a;
            p->b = 0x19a;
            continue;
        }
        if (dist > 8e+01f)
        {
            ca->fc5c &= 0xffff7fff;
            cb->fc5c &= 0xffff7fff;
            p->a = 0x19a;
            p->b = 0x19a;
            continue;
        }
        link_46d250(p, ca, cb);
        p->dist = dist;
        p->c35 = level_46d250(dist);
        p->c36 = FUN_46d180((Car_46d180 *)me, (Target_46d180 *)&p->dir);
        float t = (float)(p->c34 + p->c35 + p->c36) * 0.33333334f;
        if (fabs(t - p->level) > g_62813c)
        {
            if (t > p->level)
                p->level += g_62813c;
            else
                p->level -= g_62813c;
        }
        else
            p->level = t;
        budget--;
    }
    if (FUN_45c440() != 9)
        return;
    short lo = FUN_45c450();
    short hi = FUN_45c460();
    for (Car_46d250 *c = me->next; budget && c; c = c->next)
    {
        if (!(2.5e+02f > g_802af0[me->key * 24 + c->key]))
            break;
        if (c->s64 < lo || c->s64 > hi || (c->fc5c & 0x18000))
            continue;
        float best = g_59943c;
        int bj = 0x19a;
        for (int j = 9; j < 32; j++)
        {
            if (j == c->key || (g_79fb48[j] & 3) != 2)
                continue;
            float dj = g_802af0[c->key * 24 + j];
            if (dj > 8e+01f || dj >= best)
                continue;
            Car_46d250 *cj = g_799b38_p[j].car;
            if (cj->s64 < lo || cj->s64 > hi || (((unsigned char *)&cj->fc5c)[2] & 1))
                continue;
            bj = j;
            best = dj;
        }
        if (bj == 0x19a)
            continue;
        Car_46d250 *cj = g_799b38_p[bj].car;
        cj->fc5c |= 0x8000;
        c->fc5c |= 0x8000;
        Pair_800af8 *p;
        for (p = g_800af8; p < &g_800af8[10]; p++)
        {
            if (p->a == 0x19a && p->b == 0x19a)
                break;
        }
        if (p >= &g_800af8[10])
            continue;
        p->a = c->key;
        p->b = cj->key;
        link_46d250(p, c, cj);
        p->dist = best;
        p->c35 = level_46d250(best);
        p->c34 = g_5b3db0[c->f320][cj->f320];
        p->c36 = FUN_46d180((Car_46d180 *)me, (Target_46d180 *)&p->dir);
        p->level = (float)(p->c34 + p->c35 + p->c36) * 0.33333334f;
        budget--;
    }
    g_8037b0 += (short)FUN_4493b0(545.06665f);
    g_804384 = FUN_449470(FUN_4493a0(g_8037b0) * g_628254 * 0.33333f + g_804384);
}
KEEP_FUNCTION(FUN_46d250)

struct __declspec(align(16)) D3DXMATRIX_469600
{
    float m[16];
};
struct Car_469600
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char model;
    unsigned char paint;
    char pad13[0x14 - 0x13];
    Pos_469ff0 pos;
    char pad20[0x2e - 0x20];
    short s2e;
    char pad30[0x38 - 0x30];
    int f38;
    char pad3c[0xb0 - 0x3c];
    char mb0[0x30];
    float fe0;
    float fe4;
    float fe8;
    char padec[4];
    D3DXMATRIX_469600 mf0;
    Pos_469ff0 wheelpos[4];
    char pad160[0x1c4 - 0x160];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    unsigned int f1f4;
    char pad1f8[0x204 - 0x1f8];
    short s204;
    char pad206[0x2bc - 0x206];
    Shadow_m3gz *sh0;
    char pad2c0[4];
    Shadow_m3gz *sh1;
    float rpm;
    char pad2cc[0x2d8 - 0x2cc];
    Pos_469ff0 f2d8;
    char pad2e4[4];
    float f2e8;
    char pad2ec[0x2fc - 0x2ec];
    float wing;
    char pad300[0xe9c - 0x300];
    float fe9c;
};
extern short g_82ea78[];
extern short g_82eb6c[];
extern short g_82ec60[];
extern short g_82ed54[];
extern int g_78026c;
void *FUN_40a060_m(D3DXMATRIX_469600 *m);
void FUN_409fd0_m(D3DXMATRIX_469600 *m);
void FUN_4056d0_f(int id, float t, int paint, int b);
void FUN_4044f0(int i, int a, int b, int c, unsigned int flags);
void FUN_405350();
void FUN_404540();
void FUN_409f30();
char FUN_4872f0();
void FUN_49a650_d(int id, Pos_469ff0 *p, int n, float s);
void FUN_449640_a(Pos_469ff0 *out, void *m);
void FUN_40a440(float);
void FUN_40a410(float);

#define DRAW_469600(m) FUN_405360((m), 1, 0, paint, car->paint, 0)
#define PLAIN_469600(m) FUN_405360((m), 1, 0, 0, -1, 0)

// NONMATCHING: first draft
void FUN_469600(Car_469600 *car, int type, int sub)
{
    Desc_469ff0 *d = g_5b2f68[type + sub];
    float wa[4];
    float wb[4];
    int f38;
    unsigned int f1f4;
    int mode;
    int flag;
    int paint;
    D3DXMATRIX_469600 mat;
    if (!car)
    {
        wa[3] = wa[2] = wa[1] = wa[0] = 0.0f;
        wb[3] = wb[2] = wb[1] = wb[0] = 0.0f;
        f38 = 0;
        f1f4 = 0;
        mode = 1;
        flag = 0;
        FUN_40a060_m(&mat);
        paint = 0;
    }
    else
    {
        wa[0] = rot_469ff0(g_82ea78[0]);
        wa[1] = rot_469ff0(g_82eb6c[0]);
        wa[2] = rot_469ff0(g_82ec60[0]);
        wa[3] = rot_469ff0(g_82ed54[0]);
        wb[0] = rot_469ff0(g_82ea78[1]);
        wb[1] = rot_469ff0(g_82eb6c[1]);
        wb[2] = rot_469ff0(g_82ec60[1]);
        wb[3] = rot_469ff0(g_82ed54[1]);
        f38 = car->f38;
        f1f4 = car->f1f4;
        if (d->f64 == -1)
            car->flags |= 0x800;
        else
            car->flags &= ~0x800;
        mode = (car->flags >> 14) & 3;
        if (mode == 2 && g_62806c > car->fe9c)
        {
            flag = 1;
            FUN_40a060_m(&mat);
        }
        else
        {
            flag = 0;
            if (mode == 1)
                mat = car->mf0;
            else
                FUN_40a060_m(&mat);
        }
        paint = g_64d120[car->model];
    }
    FUN_409fd0_m(&mat);
    if (mode == 1 && car && d->shadow0 != -1)
        FUN_422550(car->sh0, (const Vec3_m3gz *)((char *)FUN_4082b0(mode, 0, 0) + 0x44));
    FUN_4052b0();
    if (mode == 1)
    {
        for (int k = 0; k < 2; k++)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->parts[k].pos);
            DRAW_469600(d->parts[k].model);
            FUN_40a010();
        }
        if (d->f14 != -1)
            DRAW_469600(d->f14);
    }
    FUN_4052c0();
    if (mode == 1 && car)
    {
        if (d->shadow1 != -1)
            FUN_422550(car->sh1, (const Vec3_m3gz *)((char *)FUN_4082b0(1, 0, 0) + 0x44));
        if (car->sh0)
            FUN_422740((int)car->sh0);
    }
    FUN_4052b0();
    if (mode == 1)
    {
        DRAW_469600(d->body);
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p4c);
        FUN_40a3e0(d->a58);
        FUN_40a440(rot_469ff0i(-car->s204) * 0.41666666f);
        PLAIN_469600(d->f48);
        FUN_40a010();
        if (d->f18 != -1)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->p1c);
            if (car->model == 5)
            {
                float s = car->speed * g_5a460c * 0.7291667f;
                if (3e+02f >= s)
                    car->wing = (-0.30543262f) * (0.0033333334f * s);
                else
                {
                    float v = (g_5b3a14 - s) * g_6280ec * g_5b3a18;
                    car->wing = v;
                    if (v > 0.0f)
                        car->wing = 0.0f;
                }
                FUN_40a3e0(car->wing);
                DRAW_469600(d->f18);
            }
            else
                PLAIN_469600(d->f18);
            FUN_40a010();
        }
    }
    else if (mode == 2)
    {
        if (flag)
            FUN_4056d0_f(d->f4, car->fe9c, paint, car->paint);
        else
            DRAW_469600(d->f4);
    }
    if (d->f64 != -1)
    {
        float w = 0.0f;
        if (car)
        {
            if (!(car->flags & 0x500))
            {
                if (car->wing > 0.0f)
                {
                    car->wing -= d->f78 / d->f74;
                    if (0.0f > car->wing)
                        car->wing = 0.0f;
                }
                car->flags &= ~0x800;
            }
            else if (d->f78 > car->wing)
            {
                car->wing = d->f78 / d->f74 + car->wing;
                if (car->wing > d->f78)
                    car->wing = d->f78;
            }
            else
                car->flags |= 0x800;
            w = car->wing;
        }
        if (!mode)
            goto parts_done;
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p68);
        FUN_40a3e0(w);
        if (flag)
            FUN_4056d0_f(d->f64, car->fe9c, paint, car->paint);
        else
            DRAW_469600(d->f64);
        FUN_40a010();
    }
    if (mode && d->f60 != -1 && car && (car->flags & 0x100) && (car->flags & 0x800))
        PLAIN_469600(d->f60);
parts_done:
    if (mode == 1)
    {
        if (!car)
            PLAIN_469600(d->f7c);
        else if (!f38)
        {
            if (!(car->flags & 0x300))
                PLAIN_469600(d->f7c);
            else
                PLAIN_469600(d->f80);
        }
        else
        {
            if (d->f84 != -1)
                PLAIN_469600(d->f84);
            if (car->model == 5)
            {
                FUN_409ef0();
                FUN_40a2d0((const Vec3 *)&d->p1c);
                FUN_40a3e0(car->wing);
                PLAIN_469600(0x4001a);
                FUN_40a010();
            }
        }
    }
    if (flag)
    {
        FUN_4044f0(0, 0, 0, 8, 0x10000000);
        FUN_4044f0(1, 0, 0, 8, 0);
        FUN_405350();
        FUN_4044f0(0, 1, 0, 8, 7);
        FUN_4044f0(1, 1, 0, 8, 7);
    }
    FUN_4052c0();
    if (flag)
        FUN_404540();
    FUN_40a010();
    if (mode != 1)
        return;
    if (car && d->fc != -1)
    {
        FUN_409f30();
        Pos_469ff0 p;
        float s;
        if (car->flags & 0x800000)
        {
            Pos_469ff0 a = car->f2d8;
            FUN_40a2d0((const Vec3 *)&car->pos);
            FUN_40a410(rot_469ff0(car->s2e));
            a.y = 0.0f;
            FUN_40a2d0((const Vec3 *)&a);
            if (FUN_4872f0() == 6 || FUN_4872f0() == 15)
            {
                Pos_469ff0 ang;
                FUN_449640_a(&ang, car->mb0);
                FUN_40a410(ang.y);
            }
            else
                FUN_40a410(car->f2e8);
            s = g_62806c;
        }
        else
        {
            p.x = car->fe0;
            p.y = car->fe4;
            p.z = car->fe8;
            FUN_40a2d0((const Vec3 *)&p);
            FUN_40a410(rot_469ff0(car->s2e));
            if (car->rpm > 0.0f)
            {
                FUN_40a410(car->f2e8);
                s = (0.5f - car->f2d8.y) * 2.0f;
                if (1.1920929e-07f >= s)
                    s = 1.1920929e-07f;
            }
            else
                s = g_62806c;
            p.z = 0.0f;
            p.x = 0.0f;
        }
        p.y = (g_78026c == 10 || g_78026c == 32) ? 0.0f : car->pos.y;
        FUN_49a650_d(d->fc, &p, 1, s);
        FUN_40a010();
    }
    FUN_4052b0();
    for (int w = 0; w < 4; w++)
    {
        Wheel_469ff0 *wh = &d->wheels[w];
        FUN_409ef0();
        if (!car)
            FUN_40a2d0((const Vec3 *)&wh->pos);
        else
            FUN_40a2d0((const Vec3 *)&car->wheelpos[w]);
        if (wh->ang != 0.0f)
            FUN_40a440(wh->ang);
        if (wb[w] != 0.0f)
            FUN_40a410(wb[w]);
        if (wh->m1 != -1)
            PLAIN_469600(wh->m1);
        if (wa[w] != 0.0f)
            FUN_40a3e0(wa[w]);
        PLAIN_469600(wh->m0);
        if (wh->m2 != -1)
            PLAIN_469600(f38 > 200 && f1f4 > 0 ? wh->m3 : wh->m2);
        FUN_40a010();
    }
    FUN_4052c0();
}
KEEP_FUNCTION(FUN_469600)
#undef DRAW_469600
#undef PLAIN_469600

#define DRAW_46a560(m) FUN_405360((m), 1, 0, g_64d120[car->model], car->paint, 0)
#define PLAIN_46a560(m) FUN_405360((m), 1, 0, 0, -1, 0)

// NONMATCHING: first draft
void FUN_46a560(Car_469600 *car, int type, int sub)
{
    Desc_469ff0 *d = g_5b2f68[type + sub];
    float wa[4];
    float wb[4];
    int f38;
    unsigned int f1f4;
    int mode;
    D3DXMATRIX_469600 mat;
    if (!car)
    {
        wa[3] = wa[2] = wa[1] = wa[0] = 0.0f;
        wb[3] = wb[2] = wb[1] = wb[0] = 0.0f;
        f38 = 0;
        f1f4 = 0;
        mode = 1;
        FUN_40a060_m(&mat);
    }
    else
    {
        wa[0] = rot_469ff0(g_82ea78[0]);
        wa[1] = rot_469ff0(g_82eb6c[0]);
        wa[2] = rot_469ff0(g_82ec60[0]);
        wa[3] = rot_469ff0(g_82ed54[0]);
        wb[0] = rot_469ff0(g_82ea78[1]);
        wb[1] = rot_469ff0(g_82eb6c[1]);
        wb[2] = rot_469ff0(g_82ec60[1]);
        wb[3] = rot_469ff0(g_82ed54[1]);
        f38 = car->f38;
        f1f4 = car->f1f4;
        if (d->f64 == -1)
            car->flags |= 0x800;
        else
            car->flags &= ~0x800;
        mode = (car->flags >> 14) & 3;
        if (mode == 1)
            mat = car->mf0;
        else
            FUN_40a060_m(&mat);
    }
    FUN_409fd0_m(&mat);
    if (mode == 1 && car && d->shadow0 != -1)
        FUN_422550(car->sh0, (const Vec3_m3gz *)((char *)FUN_4082b0(mode, 0, 0) + 0x44));
    FUN_4044f0(0, 0, 0, 0x80, 0x1000000f);
    FUN_4044f0(1, 1, 0, 8, 0xf);
    FUN_4052b0();
    if (mode == 1)
    {
        for (int k = 0; k < 2; k++)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->parts[k].pos);
            DRAW_46a560(d->parts[k].model);
            FUN_40a010();
        }
        if (d->f14 != -1)
            DRAW_46a560(d->f14);
    }
    FUN_4052c0();
    if (mode == 1 && car && d->shadow1 != -1)
        FUN_422550(car->sh1, (const Vec3_m3gz *)((char *)FUN_4082b0(1, 0, 0) + 0x44));
    FUN_4044f0(0, 0, 0, 0x80, 0x1000000f);
    FUN_4044f0(1, 1, 0, 8, 0xf);
    FUN_4052b0();
    if (mode == 1)
    {
        DRAW_46a560(d->body);
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p4c);
        FUN_40a3e0(d->a58);
        FUN_40a440(rot_469ff0i(-car->s204) * 0.41666666f);
        PLAIN_46a560(d->f48);
        FUN_40a010();
        if (d->f18 != -1)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->p1c);
            if (car->model == 5)
            {
                float s = car->speed * g_5a460c * 0.7291667f;
                if (3e+02f >= s)
                    car->wing = (-0.30543262f) * (0.0033333334f * s);
                else
                {
                    float v = (g_5b3a14 - s) * g_6280ec * g_5b3a18;
                    car->wing = v;
                    if (v > 0.0f)
                        car->wing = 0.0f;
                }
                FUN_40a3e0(car->wing);
                DRAW_46a560(d->f18);
            }
            else
                PLAIN_46a560(d->f18);
            FUN_40a010();
        }
    }
    else if (mode == 2)
        DRAW_46a560(d->f4);
    if (d->f64 != -1)
    {
        float w = 0.0f;
        if (car)
        {
            if (!(car->flags & 0x500))
            {
                if (car->wing > 0.0f)
                {
                    car->wing -= d->f78 / d->f74;
                    if (0.0f > car->wing)
                        car->wing = 0.0f;
                }
                car->flags &= ~0x800;
            }
            else if (d->f78 > car->wing)
            {
                car->wing = d->f78 / d->f74 + car->wing;
                if (car->wing > d->f78)
                    car->wing = d->f78;
            }
            else
                car->flags |= 0x800;
            w = car->wing;
        }
        if (!mode)
            goto parts_done;
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p68);
        FUN_40a3e0(w);
        DRAW_46a560(d->f64);
        FUN_40a010();
    }
    if (mode && d->f60 != -1 && car && (car->flags & 0x100) && (car->flags & 0x800))
        PLAIN_46a560(d->f60);
parts_done:
    if (mode == 1)
    {
        if (!car)
            PLAIN_46a560(d->f7c);
        else if (!f38)
        {
            if (!(car->flags & 0x300))
                PLAIN_46a560(d->f7c);
            else
                PLAIN_46a560(d->f80);
        }
        else
        {
            if (d->f84 != -1)
                PLAIN_46a560(d->f84);
            if (car->model == 5)
            {
                FUN_409ef0();
                FUN_40a2d0((const Vec3 *)&d->p1c);
                FUN_40a3e0(car->wing);
                PLAIN_46a560(0x4001a);
                FUN_40a010();
            }
        }
    }
    FUN_4052c0();
    FUN_40a010();
    if (mode == 1 && car && d->fc != -1)
    {
        FUN_409f30();
        FUN_40a2d0((const Vec3 *)&car->pos);
        FUN_40a410(rot_469ff0(car->s2e));
        float s = g_62806c;
        if (car->flags & 0x800000)
        {
            Pos_469ff0 a = car->f2d8;
            a.y = 0.0f;
            FUN_40a2d0((const Vec3 *)&a);
            if (FUN_4872f0() == 6 || FUN_4872f0() == 15)
            {
                Pos_469ff0 ang;
                FUN_449640_a(&ang, car->mb0);
                FUN_40a410(ang.y);
            }
            else
                FUN_40a410(car->f2e8);
        }
        else if (car->rpm > 0.0f)
        {
            FUN_40a410(car->f2e8);
            s = (0.5f - car->f2d8.y) * 2.0f;
            if (1.1920929e-07f >= s)
                s = 1.1920929e-07f;
        }
        Pos_469ff0 p;
        p.z = 0.0f;
        p.x = 0.0f;
        p.y = (g_78026c == 10 || g_78026c == 32) ? 0.0f : car->pos.y;
        FUN_49a650_d(d->fc, &p, 1, s);
        FUN_40a010();
    }
    FUN_4044f0(0, 0, 0, 0x80, 0x1000000f);
    FUN_4044f0(1, 1, 0, 8, 0xf);
    if (mode != 1)
    {
        FUN_404540();
        return;
    }
    FUN_4052b0();
    for (int w = 0; w < 4; w++)
    {
        Wheel_469ff0 *wh = &d->wheels[w];
        FUN_409ef0();
        if (!car)
            FUN_40a2d0((const Vec3 *)&wh->pos);
        else
            FUN_40a2d0((const Vec3 *)&car->wheelpos[w]);
        if (wh->ang != 0.0f)
            FUN_40a440(wh->ang);
        if (wb[w] != 0.0f)
            FUN_40a410(wb[w]);
        if (wh->m1 != -1)
            PLAIN_46a560(wh->m1);
        if (wa[w] != 0.0f)
            FUN_40a3e0(wa[w]);
        PLAIN_46a560(wh->m0);
        if (wh->m2 != -1)
            PLAIN_46a560(f38 > 200 && f1f4 > 0 ? wh->m3 : wh->m2);
        FUN_40a010();
    }
    FUN_4052c0();
    FUN_404540();
}
KEEP_FUNCTION(FUN_46a560)
#undef DRAW_46a560
#undef PLAIN_46a560

extern int g_64d198;
void FUN_4056d0_i(int id, float t, int paint, int b);

#define DRAW_46ae70(m)                                                     \
    do                                                                     \
    {                                                                      \
        if (alpha)                                                         \
            FUN_4056d0_i((m), fade, g_64d120[car->model], car->paint);     \
        else                                                               \
            FUN_405360((m), 1, 0, g_64d120[car->model], car->paint, 0);    \
    } while (0)
#define PLAIN_46ae70(m)                                                    \
    do                                                                     \
    {                                                                      \
        if (alpha == 1)                                                    \
            FUN_4056d0_i((m), fade, 0, -1);                                \
        else                                                               \
            FUN_405360((m), 1, 0, 0, -1, 0);                               \
    } while (0)

static __forceinline void env_46ae70()
{
    FUN_4044f0(0, 0, 0, 0x80, 0x1000000f);
    FUN_4044f0(1, 1, 0, 8, 0xf);
}

static __forceinline void fade_46ae70()
{
    FUN_4044f0(0, 0, 0, 8, 0x10000000);
    FUN_4044f0(1, 0, 0, 8, 0);
    FUN_405350();
    FUN_4044f0(0, 1, 0, 8, 7);
    FUN_4044f0(1, 1, 0, 8, 7);
}

// NONMATCHING: first draft
void FUN_46ae70(Car_469600 *car, int type, int sub)
{
    Desc_469ff0 *d = g_5b2f68[type + sub];
    float fade = *(float *)((char *)car + 0xb68);
    float wa[4];
    float wb[4];
    wa[0] = rot_469ff0(g_82ea78[0]);
    wa[1] = rot_469ff0(g_82eb6c[0]);
    wa[2] = rot_469ff0(g_82ec60[0]);
    wa[3] = rot_469ff0(g_82ed54[0]);
    wb[0] = rot_469ff0(g_82ea78[1]);
    wb[1] = rot_469ff0(g_82eb6c[1]);
    wb[2] = rot_469ff0(g_82ec60[1]);
    wb[3] = rot_469ff0(g_82ed54[1]);
    unsigned int f1f4 = car->f1f4;
    int f38 = car->f38;
    if (d->f64 == -1)
        car->flags |= 0x800;
    else
        car->flags &= ~0x800;
    int mode = (car->flags >> 14) & 3;
    int alpha = (car->flags >> 6) & 1;
    D3DXMATRIX_469600 mat;
    if (mode == 1)
        mat = car->mf0;
    else
        FUN_40a060_m(&mat);
    if (g_64d198 >= 0)
        alpha = g_64d198;
    FUN_409fd0_m(&mat);
    env_46ae70();
    if (alpha == 1)
        FUN_404540();
    env_46ae70();
    FUN_4052b0();
    if (mode == 1)
    {
        for (int k = 0; k < 2; k++)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->parts[k].pos);
            DRAW_46ae70(d->parts[k].model);
            FUN_40a010();
        }
        if (d->f14 != -1)
            DRAW_46ae70(d->f14);
        DRAW_46ae70(d->body);
        FUN_409ef0();
        FUN_40a2d0((const Vec3 *)&d->p4c);
        FUN_40a3e0(d->a58);
        FUN_40a440(rot_469ff0i(-car->s204) * 0.41666666f);
        PLAIN_46ae70(d->f48);
        FUN_40a010();
        if (d->f18 != -1)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->p1c);
            if (car->model == 5)
            {
                float s = car->speed * g_5a460c * 0.7291667f;
                if (3e+02f >= s)
                    car->wing = (-0.30543262f) * (0.0033333334f * s);
                else
                {
                    float v = (g_5b3a14 - s) * g_6280ec * g_5b3a18;
                    car->wing = v;
                    if (v > 0.0f)
                        car->wing = 0.0f;
                }
                FUN_40a3e0(car->wing);
                DRAW_46ae70(d->f18);
            }
            else
                PLAIN_46ae70(d->f18);
            FUN_40a010();
        }
    }
    else if (mode == 2)
        DRAW_46ae70(d->f4);
    if (d->f64 != -1)
    {
        if (!(car->flags & 0x500))
        {
            if (car->wing > 0.0f)
            {
                car->wing -= d->f78 / d->f74;
                if (0.0f > car->wing)
                    car->wing = 0.0f;
            }
        }
        else if (d->f78 > car->wing)
        {
            car->wing = d->f78 / d->f74 + car->wing;
            if (car->wing > d->f78)
                car->wing = d->f78;
        }
        else
            car->flags |= 0x800;
        float w = car->wing;
        if (mode)
        {
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&d->p68);
            FUN_40a3e0(w);
            DRAW_46ae70(d->f64);
            FUN_40a010();
        }
    }
    if (d->f60 != -1 && (car->flags & 0x100) && (car->flags & 0x800))
        PLAIN_46ae70(d->f60);
    if (mode == 1)
    {
        if (!f38)
        {
            if (!(car->flags & 0x300))
                PLAIN_46ae70(d->f7c);
            else
                PLAIN_46ae70(d->f80);
        }
        else
        {
            PLAIN_46ae70(d->f84);
            if (car->model == 5)
            {
                FUN_409ef0();
                FUN_40a2d0((const Vec3 *)&d->p1c);
                FUN_40a3e0(car->wing);
                PLAIN_46ae70(0x4001a);
                FUN_40a010();
            }
        }
    }
    if (alpha == 1)
        fade_46ae70();
    FUN_4052c0();
    if (alpha == 1)
        FUN_404540();
    FUN_40a010();
    if (!alpha && mode == 1 && d->fc != -1)
    {
        FUN_409f30();
        FUN_40a2d0((const Vec3 *)&car->pos);
        FUN_40a410(rot_469ff0(car->s2e));
        float s = g_62806c;
        if (car->flags & 0x800000)
        {
            Pos_469ff0 a = car->f2d8;
            a.y = 0.0f;
            FUN_40a2d0((const Vec3 *)&a);
            if (FUN_4872f0() == 6 || FUN_4872f0() == 15)
            {
                Pos_469ff0 ang;
                FUN_449640_a(&ang, car->mb0);
                FUN_40a410(ang.y);
            }
            else
                FUN_40a410(car->f2e8);
        }
        else if (car->rpm > 0.0f)
        {
            FUN_40a410(car->f2e8);
            s = (0.5f - car->f2d8.y) * 2.0f;
            if (1.1920929e-07f >= s)
                s = 1.1920929e-07f;
        }
        Pos_469ff0 p;
        p.z = 0.0f;
        p.x = 0.0f;
        p.y = (g_78026c == 10 || g_78026c == 32) ? 0.0f : car->pos.y;
        FUN_49a650_d(d->fc, &p, 1, s);
        FUN_40a010();
    }
    env_46ae70();
    if (mode == 1)
    {
        FUN_4052b0();
        for (int w = 0; w < 4; w++)
        {
            Wheel_469ff0 *wh = &d->wheels[w];
            FUN_409ef0();
            FUN_40a2d0((const Vec3 *)&car->wheelpos[w]);
            if (wh->ang != 0.0f)
                FUN_40a440(wh->ang);
            if (wb[w] != 0.0f)
                FUN_40a410(wb[w]);
            if (wh->m1 != -1)
                PLAIN_46ae70(wh->m1);
            if (wa[w] != 0.0f)
                FUN_40a3e0(wa[w]);
            PLAIN_46ae70(wh->m0);
            if (wh->m2 != -1)
            {
                if (f38 > 200 && f1f4 > 0)
                    PLAIN_46ae70(wh->m3);
                else
                    PLAIN_46ae70(wh->m2);
            }
            FUN_40a010();
            if (alpha == 1)
                fade_46ae70();
        }
        FUN_4052c0();
        if (alpha == 1)
            FUN_404540();
    }
    FUN_404540();
}
KEEP_FUNCTION(FUN_46ae70)
#undef DRAW_46ae70
#undef PLAIN_46ae70

struct Key_480220
{
    Pos_469ff0 pos;
    Pos_469ff0 vel;
    float speed;
    int model;
    short r[3];
    short a[3];
    unsigned short seg;
    signed char lane;
    char pad2f;
};
struct Hdr_480220
{
    int magic;
    int f4;
    int f8;
    int count;
    char pad10[0x2f - 0x10];
    signed char course;
    char pad30[2];
    char b32;
    signed char rate;
    unsigned char data[1];
};
struct Rec_80fb48
{
    Key_480220 a;
    Key_480220 b;
    Key_480220 c;
    Hdr_480220 *hdr;
    int frame;
    int count;
    int pad9c;
    int done;
};
struct Car_480220
{
    int key;
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char model;
    char pad12[2];
    Pos_469ff0 pos;
    char pad20[0x2c - 0x20];
    short r[3];
    short s32;
    char pad34[0x38 - 0x34];
    int lane;
    short s3c;
    short pad3e;
    short s40;
    short pad42;
    short s44;
    char pad46[0x64 - 0x46];
    short s64;
    char pad66[0x16c - 0x66];
    Pos_469ff0 prevpos;
    char pad178[4];
    short prevr[3];
    char pad182[0x25e - 0x182];
    short s25e;
    short s260;
    short s262;
    char pad264[0x2c8 - 0x264];
    float speed;
    char pad2cc[0x2d8 - 0x2cc];
    Pos_469ff0 vel;
    Pos_469ff0 ang;
    char pad2f0[0xc2c - 0x2f0];
    short sc2c;
    short sc2e;
    char padc30[0x1034 - 0xc30];
    Pos_469ff0 v1034;
    Pos_469ff0 v1040;
};
struct D3DXVECTOR3
{
    float x, y, z;
};
void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);
extern char g_813748;
struct GhostPose_47f930;
struct Block44;
struct FVec3_43f370;
extern Rec_80fb48 g_80fb48[];
extern Car_480220 *g_799d18_g8;
extern char g_81044c;
extern const float g_62813c;
unsigned int FUN_450130();
void FUN_47ed00(int i);
// Angle triple interpolated from a to b (16-bit wrap-around difference).
// NONMATCHING: LTCG passes a in eax and b in edx; the EXE has them the other way round (0.39)
void FUN_4800f0(short *out, const short *a, const short *b, float t)
{
    for (int i = 0; i < 3; i++)
        out[i] = (short)((int)((float)(short)((unsigned short)b[i] - (unsigned short)a[i]) * t) + (unsigned short)a[i]);
}
void FUN_47f0e0(int a, int b, float t, short *out);
int FUN_47f930(int pos, const unsigned char *base, GhostPose_47f930 *out, const GhostPose_47f930 *prev);
Block44 *FUN_4866c0_b(int i);
short FUN_43f370(const FVec3_43f370 *v);
float FUN_40f140(const Vec3_40f480 *a, const Vec3_40f480 *b);
int FUN_4961f0();

static __forceinline void key_480220(Key_480220 *k, Pos_469ff0 *p, short *ang)
{
    FUN_409f90((void *)FUN_44bed0(k->model));
    FUN_40a7d0((D3DXVECTOR3 *)p, (D3DXVECTOR3 *)&k->pos);
    FUN_40a410(rot_469ff0(k->r[1]));
    FUN_40a3e0(rot_469ff0(k->r[0]));
    FUN_40a440(rot_469ff0(k->r[2]));
    Pos_469ff0 e;
    FUN_449640_a(&e, 0);
    FUN_40a010();
    ang[0] = (short)FUN_4493b0(e.x * 10430.378f);
    ang[1] = (short)FUN_4493b0(e.y * 10430.378f);
    ang[2] = (short)FUN_4493b0(e.z * 10430.378f);
}

void FUN_47ef90(float t, Pos_469ff0 *out, const Pos_469ff0 *cur, const Pos_469ff0 *next, const Pos_469ff0 *prev);

int __stdcall FUN_4493b0_o(float x);
// NONMATCHING: first draft (register-convention helpers 47ef90/4800f0/47f930)
int FUN_480220(Car_480220 *car, int slot, unsigned int frame)
{
    Rec_80fb48 *r = &g_80fb48[slot];
    Car_480220 *me = g_799d18_g8;
    if (!r->hdr || r->hdr->magic != 0x544f4851 || r->hdr->count <= 0)
        return 1;
    if (!r->hdr->b32 && FUN_450130() && r->hdr->course != me->key)
    {
        FUN_47ed00(slot);
        return 1;
    }
    if (!frame)
        r->frame = 0;
    car->prevpos = car->pos;
    car->prevr[0] = car->r[0];
    car->prevr[1] = car->r[1];
    car->prevr[2] = car->r[2];
    car->v1040 = car->vel;
    car->v1034 = car->ang;
    car->sc2e = car->sc2c;
    if (r->hdr->b32 && g_81044c != 1)
        return 1;
    car->flags ^= (car->flags ^ me->flags) & 0x3000000;
    g_813748 = 1;
    if (r->hdr->course == me->key && !r->done && frame % r->hdr->rate)
    {
        float t = (float)(frame % r->hdr->rate) / (float)r->hdr->rate;
        Pos_469ff0 pc;
        Pos_469ff0 pb;
        Pos_469ff0 pa;
        short ac[3];
        short ab[3];
        key_480220(&r->c, &pc, ac);
        key_480220(&r->b, &pb, ab);
        FUN_409f90((void *)FUN_44bed0(r->a.model));
        FUN_40a7d0((D3DXVECTOR3 *)&pa, (D3DXVECTOR3 *)&r->a.pos);
        FUN_40a010();
        FUN_47ef90(t, &car->pos, &pb, &pc, &pa);
        FUN_4800f0(car->r, ab, ac, t);
        FUN_47f0e0(r->b.seg, r->c.seg, t, &car->s32);
        car->speed = (g_62806c - t) * r->b.speed + r->c.speed * t;
        if (g_62813c > car->speed)
            car->speed = 0.0f;
        FUN_47ef90(t, &car->vel, &r->b.vel, &r->c.vel, &r->a.vel);
        short av[3];
        FUN_4800f0(av, r->b.a, r->c.a, t);
        car->ang.x = rot_469ff0(av[0]);
        car->ang.y = rot_469ff0(av[1]);
        car->ang.z = rot_469ff0(av[2]);
        car->lane = r->b.lane;
    }
    else
    {
        r->a = r->b;
        int next = FUN_47f930(r->frame, r->hdr->data, (GhostPose_47f930 *)&r->b, r->frame ? (GhostPose_47f930 *)r : 0);
        if (r->frame <= 0)
            r->a = r->b;
        FUN_409f90((void *)FUN_44bed0(r->b.model));
        FUN_40a7d0((D3DXVECTOR3 *)&car->pos, (D3DXVECTOR3 *)&r->b.pos);
        FUN_40a410(rot_469ff0(r->b.r[1]));
        FUN_40a3e0(rot_469ff0(r->b.r[0]));
        FUN_40a440(rot_469ff0(r->b.r[2]));
        Pos_469ff0 e;
        FUN_449640_a(&e, 0);
        FUN_40a010();
        car->r[0] = (short)FUN_4493b0_o(e.x * 10430.378f);
        car->r[1] = (short)FUN_4493b0_o(e.y * 10430.378f);
        car->r[2] = (short)FUN_4493b0_o(e.z * 10430.378f);
        car->speed = r->b.speed;
        car->lane = r->b.lane;
        if (car->speed > 0.0f)
        {
            car->vel = r->b.vel;
            car->ang.x = rot_469ff0(r->b.a[0]);
            car->ang.y = rot_469ff0(r->b.a[1]);
            car->ang.z = rot_469ff0(r->b.a[2]);
        }
        if (!r->done)
        {
            int f = r->frame + next;
            if (f >= r->hdr->count)
                r->done = 1;
            else if (r->hdr->course == me->key && r->frame < r->hdr->count)
            {
                r->frame = f;
                FUN_47f930(next, r->hdr->data, (GhostPose_47f930 *)&r->c, (GhostPose_47f930 *)&r->b);
            }
        }
    }
    float d = FUN_40f140((const Vec3_40f480 *)&car->pos, (const Vec3_40f480 *)&car->prevpos);
    float *info = (float *)FUN_4866c0_b(car->model);
    car->s40 += (short)FUN_4493b0_o(d / info[2] * 10430.378f);
    car->s44 += (short)FUN_4493b0_o(d / info[2] * 10430.378f);
    car->flags &= 0x7fffffff;
    if (car->speed > 0.0f)
        car->flags |= 0x80000000;
    short s = FUN_43f370((const FVec3_43f370 *)&car->pos);
    car->s262 = car->s260;
    car->s64 = s;
    car->s260 = me->s25e + s;
    if (r->hdr->b32)
        r->count++;
    return 1;
}
KEEP_FUNCTION(FUN_480220)
