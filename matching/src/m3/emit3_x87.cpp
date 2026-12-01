// flags: /O2 /Ob1 /GL /Gy
// Wheel particle emitters run every frame (smoke, sparks, dust); x87 build like the rest of the emitters.
#include "matching.h"
#include <math.h>
extern const float g_6281ec;
extern const float g_62827c;
extern const float g_5b005c;

struct Vec3_m3e3
{
    float x, y, z;
};

struct Pool_m3e3
{
    unsigned int flags;
    int count;
    void *items;
    void (*init)();
    int f10;
    Vec3_m3e3 pos;
    Vec3_m3e3 vel;
    Vec3_m3e3 size;
    Vec3_m3e3 grow;
    float f44;
    float f48;
    unsigned int color;
    void *texture;
    int f54;
    int f58;
    void *src;
    void *idle;
    int idleCount;
    int stride;
    int f6c;
    int f70;
    int f74;
    int f78;
    int f7c;
    float f80;
};

struct Track_m3e3
{
    float life;
    Vec3_m3e3 pos;
    Vec3_m3e3 n;
    Vec3_m3e3 prev;
    Vec3_m3e3 vel;
    char pad34[0x40 - 0x34];
    unsigned int flags;
    char pad44[0x5c - 0x44];
};

struct Mat_m3e3
{
    float m[16];
};

struct Car_m3e3
{
    char pad0[0x20];
    Vec3_m3e3 vel;
    char pad2c[0xb0 - 0x2c];
    Mat_m3e3 mat;
    char padf0[0x2f0 - 0xf0];
    unsigned int f2f0;
};

struct Particle_m3e3;

extern Pool_m3e3 g_8a8d18[11];
extern Track_m3e3 g_934448[4];
extern float g_899c40;
extern float g_899c44;
extern float g_899c48;
extern Car_m3e3 *g_799d18;
extern int g_74ffa8;
extern int g_74ffc4;
extern int g_74ffe4;
extern int g_74ffcc;
extern int g_74ffe8;
extern int g_9154c8[4];
extern unsigned char g_95af0c;
extern float g_95afb4;
extern float g_74ff90;
extern float g_74ff94;
extern float g_74ff9c;
extern float g_74ffa0;
extern float g_74ffa4;
extern float g_74ffb0;
extern float g_74ffb4;
extern float g_74ffb8;
extern float g_74ffbc;
extern float g_74ffc0;
extern float g_74ffdc;
extern float g_74ffe0;
extern float g_74ffec;
extern float g_74fff0;
extern int g_89b564;
extern int g_89b568;
extern int g_89b56c;
extern const float g_62806c;
extern const float g_62813c;

unsigned int FUN_41ff70(unsigned int color, float a, float r, float g, float b);
Particle_m3e3 *FUN_418420(int pool);
void FUN_418350(Particle_m3e3 *p);

static inline unsigned int Tint_m3e3()
{
    float r = g_899c40;
    float g = g_899c44;
    float b = g_899c48;
    if (g_899c40 > g_62806c)
        r = 1.0f;
    if (g_899c44 > g_62806c)
        g = 1.0f;
    if (g_899c48 > g_62806c)
        b = 1.0f;
    return FUN_41ff70(0xffffffff, 1.0f, r, g, b);
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_41df00()
{
    Pool_m3e3 *p = &g_8a8d18[1];
    g_8a8d18[2].color = Tint_m3e3();
    for (int k = 0; k < g_74ffa8; k++)
    {
        for (Track_m3e3 *t = &g_934448[2]; t < &g_934448[4]; t++)
        {
            if (!(t->flags & 0x200010))
                continue;
            if (!(t->life > 0.01))
                continue;
            p->src = &t->life;
            float vx = t->vel.x * (-0.5f);
            float vy = t->vel.y * (-0.5f);
            float vz = t->vel.z * (-0.5f);
            p->pos.x = t->pos.x + vx;
            p->pos.y = t->pos.y + vy + g_62813c;
            p->pos.z = t->pos.z + vz;
            p->size.x = 0.15f;
            p->size.y = 0.01f;
            p->size.z = 0.15f;
            float s = g_74ff90 - g_74ff94 * t->life;
            p->vel.x = (t->pos.x - t->prev.x) * s;
            p->vel.y = (t->pos.y - t->prev.y) * s;
            p->vel.z = (t->pos.z - t->prev.z) * s;
            float w = g_74ffa4 * t->life * g_74ff9c;
            p->grow.x = w * t->vel.x;
            p->grow.z = w * t->vel.z;
            p->grow.y = g_74ffa0 * t->life + g_74ffa4;
            FUN_418350(FUN_418420(1));
        }
    }
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_41e440()
{
    Car_m3e3 *c = g_799d18;
    Pool_m3e3 *p = &g_8a8d18[2];
    int skid = 0;
    p->color = Tint_m3e3();
    if (++g_89b568 < g_89b56c)
    {
        g_89b564 += 0x40;
        *(Mat_m3e3 *)g_89b564 = c->mat;
    }
    if (c->f2f0 & 2)
    {
        unsigned int m = (c->f2f0 >> 2) & 0x1f;
        if (m == 2 || m == 5 || m == 0xf || m == 0xc || m == 0x11 || m == 0x12 || m == 0x13 || m == 0xd)
            skid = 1;
    }
    for (int k = 0; k < g_74ffc4; k++)
    {
        for (Track_m3e3 *t = &g_934448[0]; t < &g_934448[2]; t++)
        {
            if (!(t->life > 0.01))
                continue;
            if (!(t->flags & 4))
                continue;
            float l = -(t->life + 0.5f);
            p->size.x = 0.03f;
            p->size.y = 0.0f;
            p->pos.x = t->pos.x + l * t->vel.x;
            p->pos.y = t->pos.y + g_62813c + l * t->vel.y;
            p->pos.z = t->pos.z + l * t->vel.z;
            p->size.z = 0.03f;
            float vx = (t->pos.x - t->prev.x) * g_74ffb0;
            float vy = (t->pos.y - t->prev.y) * g_74ffb0;
            float vz = (t->pos.z - t->prev.z) * g_74ffb0;
            float up = skid ? g_74ffc0 : g_74ffb8 * t->life + g_74ffbc;
            p->vel.z = vz;
            p->vel.x = vx;
            p->vel.y = vy + up;
            p->src = &t->life;
            float g = g_74ffb4 * t->life;
            p->grow.x = g;
            p->grow.z = g;
            p->grow.y = g_74ffb4 * (vy + up);
            FUN_418350(FUN_418420(2));
        }
    }
    if (--g_89b568 >= 0)
        g_89b564 -= 0x40;
}

// NONMATCHING: written from the EXE flow, not compared in detail yet
void FUN_41e9f0()
{
    Car_m3e3 *c = g_799d18;
    Pool_m3e3 *p = &g_8a8d18[5];
    for (int i = 0; i < 4; i++)
    {
        if (g_934448[i].flags & 0x400080)
            g_9154c8[i] = g_74ffe8;
    }
    p->color = g_74ffcc;
    p->src = &g_934448[2];
    if (g_95af0c & 3)
        return;
    for (int i = 2; i < 4; i++)
    {
        Track_m3e3 *t = &g_934448[i];
        if (!(t->life > 0.01))
            continue;
        if (g_9154c8[i] > 0)
        {
            float bx = g_74ffdc * c->vel.x;
            float by = g_74ffdc * c->vel.y + g_95afb4;
            float bz = g_74ffdc * c->vel.z;
            Vec3_m3e3 d, s;
            d.x = t->pos.x - t->prev.x;
            d.y = t->pos.y - t->prev.y;
            d.z = t->pos.z - t->prev.z;
            s.x = d.y * t->n.z - d.z * t->n.y;
            s.y = d.z * t->n.x - d.x * t->n.z;
            s.z = d.x * t->n.y - d.y * t->n.x;
            float len = (float)sqrt(s.x * s.x + s.y * s.y + s.z * s.z);
            if (len > 1e-5)
            {
                float f = g_74ffec / len;
                s.x *= f;
                s.y *= f;
                s.z *= f;
            }
            if (!(i & 1))
            {
                s.x *= (-1.0f);
                s.y *= (-1.0f);
                s.z *= (-1.0f);
            }
            p->vel.y = s.y + by;
            p->vel.z = s.z + bz;
            p->grow.x = g_74ffe0;
            p->grow.y = g_74ffe0;
            p->grow.z = g_74ffe0;
            p->vel.x = s.x + bx;
            float inv = g_62806c / (float)g_74ffe4;
            Vec3_m3e3 q = t->prev;
            d.x *= inv;
            d.y *= inv;
            d.z *= inv;
            q.y += g_74fff0;
            for (int n = 0; n < g_74ffe4; n++)
            {
                p->size.x = 0.01f;
                p->size.y = 0.01f;
                p->size.z = 0.01f;
                p->pos = q;
                FUN_418350(FUN_418420(5));
                q.y += d.y;
                q.z += d.z;
                q.x += d.x;
            }
        }
        if (--g_9154c8[i] < 0)
            g_9154c8[i] = 0;
    }
}

struct CarX_m3e3
{
    char pad0[4];
    unsigned int f4;
    char pad8[0x5c - 8];
    int track;
    char pad60[0x64 - 0x60];
    short seg;
    char pad66[0x1c0 - 0x66];
    int lane;
    char pad1c4[0x2a8 - 0x1c4];
    unsigned int f2a8;
    char pad2ac[0x2ec - 0x2ac];
    float f2ec;
};

struct Slot_m3e3
{
    CarX_m3e3 *car;
    char pad4[0x3c - 4];
};

struct Cam_m3e3
{
    char pad0[0xb0];
    int fb0;
    int fb4;
    char padb8[0xd4 - 0xb8];
    Vec3_m3e3 eye;
    char pade0[0xf8 - 0xe0];
    Vec3_m3e3 at;
    Vec3_m3e3 up;
    char pad110[0x140 - 0x110];
    Mat_m3e3 m140;
    char pad180[0x1c0 - 0x180];
    Mat_m3e3 m1c0;
    char pad200[0x34a - 0x200];
    unsigned char mode;
};

struct Res_m3e3
{
    Vec3_m3e3 v0;
    char padc[0x20 - 0xc];
    Vec3_m3e3 pos;
    char pad2c[0x64 - 0x2c];
};

struct Key_m3e3
{
    int k0;
    int k1;
    unsigned short seg;
    short pad;
    int k3;
};

struct Sound_m3e3
{
    int used;
    char pad4[0x24 - 4];
    int playing;
    char pad28[0x7c - 0x28];
};

struct Slot2_m3e3
{
    struct Table
    {
        int pad[2];
        unsigned int count;
    } *table;
    char pad4[0x20];
    int **values;
};

extern Track_m3e3 g_9345b8[];
extern Slot_m3e3 g_799d54[];
extern unsigned char g_79fb50[];
extern unsigned char g_79fcd5;
extern int g_95afa8;
extern int g_95afac;
extern int g_74ff44[];
extern int g_74ff70[];
extern float g_74fea0;
extern float g_74fea4;
extern float g_74fea8;
extern float g_74fe90;
extern float g_74fe94;
extern int g_74fe88;
extern float g_74feac[];
extern int g_74feb8;
extern int g_74febc;
extern int g_74fec0;
extern unsigned int g_74fed4[4];
extern float g_899ce0;
extern float g_899ce4;
extern float g_899ce8;
extern float g_899d44;
extern float g_899d48;
extern float g_899d4c;
extern float g_74ff60;
extern float g_74ff64;
extern int g_74ff68;
extern int g_74ff6c;
extern float g_74ff80;
extern Vec3_m3e3 g_92e818[];
extern int g_9366c8[];
extern int g_8fa32c[];
extern Sound_m3e3 g_95e028[];
extern int g_956558[];
extern int g_956500[];
extern Cam_m3e3 *g_79f574;
extern int g_750054;
extern int g_750038;
extern int g_750034;
extern float g_75002c;
extern float g_75003c;
extern float g_750040;
extern int g_75001c;
extern int g_95afb8;
extern void *g_8a903c;
extern int g_78026c;
extern int g_9406d8[6];
extern unsigned int g_623b98[6];

int FUN_41d180(Track_m3e3 *t);
void FUN_41d1e0();
void FUN_41d270();
void FUN_41f180();
int FUN_4872e0();
int FUN_487300();
int FUN_487480();
int FUN_450380(int);
int FUN_4503a0(int);
int FUN_44dc50(int);
short __stdcall FUN_4493b0(float v);
unsigned short FUN_43d470(int track);
void FUN_43e3b0(Res_m3e3 *out, Key_m3e3 *k, int lane);
void FUN_40f2c0(Vec3_m3e3 *out, Vec3_m3e3 *a, Vec3_m3e3 *b);
void FUN_40f050(Vec3_m3e3 *out, const Vec3_m3e3 *v, float s);
void FUN_40efa0(Vec3_m3e3 *out, const Vec3_m3e3 *a, const Vec3_m3e3 *b);
float FUN_40f140(const Vec3_m3e3 *a, const Vec3_m3e3 *b);
int FUN_580f40();
void FUN_418230(int pool, Vec3_m3e3 *a, Vec3_m3e3 *b);
void FUN_418270(int pool, int *a, int *b);
void FUN_4393e2(Vec3_m3e3 *out, float *v, int m);
void FUN_43939a(Vec3_m3e3 *out, Vec3_m3e3 *v, int m);
void FUN_4393a6(float *out, int, float, int);
float FUN_449940(int, int, Vec3_m3e3 *, Vec3_m3e3 *);
int FUN_428320(int, int, int);
void FUN_4287b0(int, float *);
Slot2_m3e3 *FUN_448810(int);

static inline unsigned int TintK_m3e3(float k, int i, unsigned int c)
{
    float r = g_899ce0 * k + g_899d44;
    float g = g_899ce4 * k + g_899d48;
    float b = g_899ce8 * k + g_899d4c;
    if (r > g_62806c)
        r = 1.0f;
    if (g > g_62806c)
        g = 1.0f;
    if (b > g_62806c)
        b = 1.0f;
    return FUN_41ff70(c, 1.0f, r, g, b);
}

// NONMATCHING: written with its callers (track in eax), loose draft
void FUN_41ced0(Track_m3e3 *t, float a)
{
    Pool_m3e3 *p = &g_8a8d18[4];
    float k = (g_62806c - a) * 0.5f + a;
    Vec3_m3e3 z1, z2;
    z1.x = 0.0f;
    z1.y = 0.0f;
    z1.z = 0.0f;
    z2 = z1;
    float step = (FUN_4872e0() && FUN_487480() != 1) ? 0.5f : g_74fea4;
    int n;
    if (step > t->life)
        n = 1;
    else
        n = (int)(t->life / step);
    p->f7c = 0x7fff;
    Vec3_m3e3 q = t->prev;
    float inv = g_62806c / (float)n;
    Vec3_m3e3 d;
    d.x = (t->prev.x - t->pos.x) * inv;
    d.y = (t->prev.y - t->pos.y) * inv;
    d.z = (t->prev.z - t->pos.z) * inv;
    q.y = t->pos.y;
    for (int i = 0; i < 4; i++)
        g_74fed4[i] = TintK_m3e3(k, i, ((unsigned int *)t->pad44)[5 + i]);
    p->grow = z1;
    p->size = z2;
    for (; n > 0; n--)
    {
        p->pos = q;
        p->vel = z1;
        p->init = FUN_41d270;
        FUN_418350(FUN_418420(4));
        q.x += d.x;
        q.y += d.y;
        q.z += d.z;
    }
}

// NONMATCHING: written with its caller FUN_41c570 (track in eax), loose draft
void FUN_41cb30(Track_m3e3 *t, float a)
{
    CarX_m3e3 *c = (CarX_m3e3 *)g_799d18;
    float k = (g_62806c - a) * 0.5f + a;
    Vec3_m3e3 sz;
    sz.x = 0.01f;
    sz.y = 0.01f;
    sz.z = 0.01f;
    float f = t->life / g_74fea4;
    int n;
    if (t->life > g_74fea4)
    {
        float s = g_74fea8 * f * 0.01f;
        sz.x = s;
        sz.y = s;
        sz.z = s;
        n = (int)f;
    }
    else
        n = 1;
    g_8a8d18[4].f7c = 0x7fff;
    Vec3_m3e3 q = t->prev;
    float inv = g_62806c / (float)n;
    Vec3_m3e3 d;
    d.x = (t->prev.x - t->pos.x) * inv;
    d.y = (t->prev.y - t->pos.y) * inv;
    d.z = (t->prev.z - t->pos.z) * inv;
    q.y = t->pos.y;
    for (int i = 0; i < 4; i++)
        g_74fed4[i] = TintK_m3e3(k, i, ((unsigned int *)t->pad44)[5 + i]);
    g_8a8d18[4].f80 = *(float *)&g_74fe88;
    g_8a8d18[4].f6c = g_74fe88;
    g_8a8d18[4].src = g_934448;
    Vec3_m3e3 v;
    int kind = ((int *)t->pad44)[4];
    FUN_4393e2(&v, g_74feac, g_89b564);
    v.x *= g_74fea0;
    v.y *= g_74fea0;
    v.z *= g_74fea0;
    if (kind && kind != 3 && kind != 5)
    {
        Vec3_m3e3 *cv = (Vec3_m3e3 *)((char *)c + 0x20);
        v.x += cv->x;
        v.y += g_74fe94 + cv->y;
        v.z += cv->z;
    }
    else
    {
        Vec3_m3e3 *cv = (Vec3_m3e3 *)((char *)c + 0x20);
        v.x += g_74fe90 * cv->x;
        v.y += g_74fe90 * cv->y + g_74fe94;
        v.z += g_74fe90 * cv->z;
    }
    g_8a8d18[4].vel = v;
    *(int *)&g_8a8d18[4].grow.x = g_74feb8;
    *(int *)&g_8a8d18[4].grow.y = g_74febc;
    *(int *)&g_8a8d18[4].grow.z = g_74fec0;
    for (; n > 0; n--)
    {
        g_8a8d18[4].pos = q;
        g_8a8d18[4].size = sz;
        g_8a8d18[4].init = FUN_41d1e0;
        FUN_418350(FUN_418420(4));
        q.x += d.x;
        q.y += d.y;
        q.z += d.z;
    }
}

// NONMATCHING: written from the EXE flow, loose draft
void FUN_41c570()
{
    CarX_m3e3 *c = (CarX_m3e3 *)g_799d18;
    unsigned int m = (((Car_m3e3 *)c)->f2f0 >> 2) & 0x1f;
    int skid = m == 2 || m == 5 || m == 0xf || m == 0xc || m == 0x11 || m == 0x12 || m == 0x13 || m == 0xd;
    int lane = c->lane;
    unsigned int pad = g_95af0c;
    int surf = FUN_44dc50(FUN_450380(8));
    int kind = 0;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564 += 0x40;
        *(Mat_m3e3 *)g_89b564 = ((Car_m3e3 *)c)->mat;
    }
    int on = g_95afa8;
    int keep = g_95afac;
    if (FUN_4872e0())
    {
        int f = 0;
        if (FUN_487300() & 1)
            f = 3;
        if (FUN_487300() & 2)
            f |= 0xc;
        keep |= f;
        on = keep;
        g_95afac = keep;
        g_95afa8 = on;
        if (keep)
            skid = 0;
    }
    Track_m3e3 *t = g_934448;
    for (int i = 0; t < g_934448 + 4; i++, t++)
    {
        if (((Car_m3e3 *)c)->f2f0 & 2)
        {
            if (skid)
            {
                on |= 1 << i;
                keep = on;
            }
        }
        else if (t->flags & 0xd02)
        {
            if (FUN_41d180(t))
            {
                kind = 0;
                if (pad & 1)
                    on |= 1 << i;
                else
                    on |= 1 << ((1 - (i & 1)) | (i & 2));
                keep = on;
            }
            else if (!c->track && (surf == 9 || surf == 0xc) && (pad & 1) && t->life > 0.15f)
            {
                kind = 3;
                on |= 1 << i;
                keep = on;
            }
        }
        else if (t->flags & 0x800000)
        {
            kind = FUN_41d180(t) ? 0 : 5;
            if ((pad & 1) && t->life > 0.15f)
            {
                on |= 1 << i;
                keep = on;
            }
        }
        else if (t->flags & 0x2000000)
        {
            kind = 4;
            if (t->life > 0.15f)
            {
                on |= 1 << i;
                keep = on;
            }
        }
        else if (t->flags & 0x10)
        {
            kind = 1;
            if (t->life > 0.15f)
            {
                on |= 1 << i;
                keep = on;
            }
        }
        else if (t->flags & 8)
        {
            kind = 2;
            if ((surf != 0xf || c->seg <= 0xe6 || c->seg >= 0x177 || (pad & 1)) && t->life > 0.15f)
            {
                on |= 1 << i;
                keep = on;
            }
        }
        ((int *)t->pad44)[4] = kind;
        ((int *)t->pad44)[5] = g_74ff44[kind];
    }
    c->f4 &= ~0x8000000;
    g_95afa8 = on;
    g_95afac = keep;
    t = g_934448;
    for (int i = 0; t < g_934448 + 4; i++, t++)
    {
        if (*(float *)((char *)t + 0x50) > 0.70710677f)
        {
            keep &= ~(1 << i);
            g_95afac = keep;
        }
        if (!(keep & (1 << i)))
            continue;
        if (FUN_4872e0() && FUN_487480())
            FUN_41ced0(t, 1.0f);
        else
            FUN_41cb30(t, *(float *)&lane);
        c->f4 |= 0x8000000;
        int k = kind < 0 ? 0 : (kind > 5 ? 5 : kind);
        c->f4 ^= ((k << 28) ^ c->f4) & 0x70000000;
        keep = g_95afac;
    }
    g_95afac = 0;
    if (--g_89b568 >= 0)
        g_89b564 -= 0x40;
}

// NONMATCHING: written from the EXE flow, loose draft
void FUN_41c940()
{
    Track_m3e3 *base = g_9345b8;
    Slot_m3e3 *s = g_799d54;
    for (int car = 1; car < 0x18; car++, s++, base += 4)
    {
        if ((g_79fb50[car] & 3) != 2)
            continue;
        CarX_m3e3 *c = s->car;
        unsigned int m = (((Car_m3e3 *)c)->f2f0 >> 2) & 0x1f;
        int skid = m == 2 || m == 5 || m == 0xf || m == 0xc || m == 0x11 || m == 0x12 || m == 0x13 || m == 0xd;
        if (++g_89b568 < g_89b56c)
        {
            g_89b564 += 0x40;
            *(Mat_m3e3 *)g_89b564 = ((Car_m3e3 *)c)->mat;
        }
        int on = 0;
        for (int i = 2; i < 4; i++)
        {
            int kind = 0;
            if (c->f4 & 0x8000000)
            {
                kind = (c->f4 >> 28) & 7;
                on |= 1 << i;
            }
            else if (((Car_m3e3 *)c)->f2f0 & 2)
            {
                if (skid)
                {
                    short a = FUN_4493b0(c->f2ec * 10430.378f);
                    if (i == 2)
                    {
                        if (a > -0x2000 && a < 0x7fff)
                            on = g_95afa8 |= 4;
                    }
                    else if (a <= 0x2000)
                        on = g_95afa8 |= 1 << i;
                }
            }
            else if ((base[i].flags & 0xd02) && FUN_41d180(&base[i]) && base[i].life > g_62813c)
                on |= 1 << i;
            if (on & (1 << i))
            {
                ((int *)base[i].pad44)[4] = kind;
                ((int *)base[i].pad44)[5] = g_74ff44[kind];
                FUN_41ced0(&base[i], 1.0f);
            }
        }
        if (--g_89b568 >= 0)
            g_89b564 -= 0x40;
    }
}

// NONMATCHING: written from the EXE flow, loose draft
void FUN_41d810()
{
    CarX_m3e3 *c = (CarX_m3e3 *)g_799d18;
    Cam_m3e3 *cam = g_79f574;
    Pool_m3e3 *p = &g_8a8d18[3];
    Vec3_m3e3 sz;
    sz.x = 0.01f;
    sz.y = 0.01f;
    sz.z = 0.01f;
    Track_m3e3 *t = &g_934448[0];
    for (int i = 0; i < 4; i++, t++)
    {
        int lit = 0;
        Vec3_m3e3 *g = &g_92e818[i];
        if (*(int *)((char *)t + 0x4c) && (c->f2a8 & 0x10f0020))
        {
            g->x = g_74ff64;
            g->z = g_74ff64;
            g->y = g_74ff64 * 3.0f;
            lit = 1;
        }
        else
        {
            int idx = g_74ff70[i];
            if (*(int *)((char *)c + 0x514 + idx * 4) || *(int *)((char *)c + 0x700 + idx * 4))
            {
                g->y = g_74ff64;
                g->x = g_74ff64 * 3.0f;
                g->z = g->x;
                lit = 1;
            }
        }
        if (lit)
            g_9366c8[i] = g_74ff6c;
        int snd = g_8fa32c[i];
        if (snd >= 0 && g_95e028[(snd / 64) * 64 + snd % 64].used != 1)
        {
            g_95e028[(snd / 64) * 64 + snd % 64].playing = 0;
            if (g_956558[snd / 64] > 0)
                g_956558[snd / 64]--;
            g_956500[snd / 64] = snd % 64;
            g_8fa32c[i] = -1;
        }
        if (lit && g_8fa32c[i] < 0 && t->life > 0.01f && cam->mode == 2)
        {
            if (++g_89b568 < g_89b56c)
            {
                g_89b564 += 0x40;
                *(Mat_m3e3 *)g_89b564 = cam->m140;
            }
            Vec3_m3e3 v = t->pos;
            v.y += g < &g_92e818[2] ? 0.5f : 0.75f;
            FUN_449940(cam->fb0, cam->fb4, &v, &v);
            if (--g_89b568 >= 0)
                g_89b564 -= 0x40;
            if (!(v.z > 0.0f))
            {
                float pan[4];
                FUN_4393a6(pan, (int)v.x, -v.y, 0);
                g_8fa32c[i] = FUN_428320(0x2c0001, 5, 1);
                FUN_4287b0(g_8fa32c[i], pan);
            }
        }
    }
    t = &g_934448[0];
    for (int i = 0; i < 4; i++, t++)
    {
        if (g_9366c8[i] <= 0)
            continue;
        if (--g_9366c8[i] < 0)
            g_9366c8[i] = 0;
        if (!(t->life > 0.01f))
            continue;
        Vec3_m3e3 *cv = (Vec3_m3e3 *)((char *)c + 0x20);
        p->vel.x = g_74ff60 * cv->x;
        p->vel.y = g_74ff60 * cv->y + g_74ff80;
        p->vel.z = g_74ff60 * cv->z;
        p->grow = g_92e818[i];
        p->src = &t->life;
        p->idleCount = -1;
        Vec3_m3e3 q = t->prev;
        float inv = g_62806c / (float)g_74ff68;
        Vec3_m3e3 d;
        d.x = (t->pos.x - t->prev.x) * inv;
        d.y = (t->pos.y - t->prev.y) * inv;
        d.z = (t->pos.z - t->prev.z) * inv;
        q.y = t->pos.y + 0.7f;
        for (int n = 0; n < g_74ff68; n++)
        {
            p->pos = q;
            p->size = sz;
            FUN_418350(FUN_418420(3));
            q.x += d.x;
            q.y += d.y;
            q.z += d.z;
        }
    }
}

// NONMATCHING: written from the EXE flow, loose draft
void FUN_41ef00()
{
    Cam_m3e3 *cam = g_79f574;
    CarX_m3e3 *c = (CarX_m3e3 *)g_799d18;
    Vec3_m3e3 vel;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    unsigned short seg = (unsigned short)FUN_4503a0(8);
    int lane = c->lane;
    unsigned short last = *(unsigned short *)((char *)c + 0x18c);
    if (!g_750054 || FUN_44dc50(FUN_450380(8)) != 7)
        return;
    if (seg % g_750038 || seg <= last || c->track)
        return;
    seg += g_750034;
    if (seg >= FUN_43d470(0))
        return;
    Key_m3e3 k;
    Res_m3e3 r1, r2;
    k.k0 = 0;
    k.k1 = 0;
    k.seg = seg;
    FUN_43e3b0(&r1, &k, lane);
    Vec3_m3e3 p = r1.pos;
    p.y += g_750040;
    k.seg = seg - 1;
    FUN_43e3b0(&r2, &k, lane);
    Vec3_m3e3 dir;
    FUN_40f2c0(&dir, &r1.pos, &r2.pos);
    float rnd = (float)(FUN_580f40() & 0x7fff) * 3.0517578e-05f - 0.5f;
    FUN_40f050(&dir, &dir, rnd * g_75003c);
    p.x += dir.x;
    p.y += dir.y;
    p.z += dir.z;
    Vec3_m3e3 a, b;
    FUN_40efa0(&a, &cam->up, &cam->at);
    FUN_40efa0(&b, &p, &cam->at);
    if (!(a.z * b.z + a.y * b.y + a.x * b.x > 0.0f))
        return;
    if (!(g_75002c > FUN_40f140(&cam->eye, &p)))
        return;
    Particle_m3e3 *q = FUN_418420(6);
    if (!q)
        return;
    FUN_418230(6, &p, &vel);
    FUN_418270(6, &g_75001c, &g_95afb8);
    g_8a903c = (void *)FUN_41f180;
    FUN_418350(q);
}

// NONMATCHING: written from the EXE flow, loose draft
void FUN_420560()
{
    Cam_m3e3 *cam = g_79f574;
    if ((g_79fcd5 & 3) != 2)
        return;
    if (g_78026c != 0x18)
    {
        if (g_9406d8[0])
        {
            for (int i = 0; i < 6; i++)
                g_9406d8[i] = 0;
        }
        return;
    }
    if (!g_9406d8[0])
    {
        for (int i = 0; i < 6; i++)
        {
            unsigned int v = g_623b98[i];
            Slot2_m3e3 *s = FUN_448810(v >> 16);
            unsigned int idx = v & 0xffff;
            if (idx < s->table->count)
                g_9406d8[i] = (*s->values)[idx];
            else
                g_9406d8[i] = 0;
        }
    }
    Pool_m3e3 *p = &g_8a8d18[9];
    p->f7c = 0;
    p->f80 = *(float *)&g_9406d8;
    *(int *)((char *)p + 0x84) = 6;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564 += 0x40;
        *(Mat_m3e3 *)g_89b564 = cam->m1c0;
    }
    for (int n = 12; n; n--)
    {
        Vec3_m3e3 v, w;
        v.x = 0.0f;
        v.y = -3.0f;
        v.z = g_5b005c - (float)FUN_580f40() * g_62827c * g_6281ec;
        FUN_43939a(&v, &v, g_89b564);
        p->pos = v;
        p->size.x = 1.0f;
        p->size.y = 0.0f;
        p->size.z = 1.0f;
        w.x = 0.0f;
        w.y = -0.005f;
        w.z = 0.0f;
        float g[3];
        g[0] = w.x;
        g[1] = w.y;
        g[2] = w.z;
        FUN_4393e2(&w, g, g_89b564);
        p->vel = w;
        p->grow.x = 0.003f;
        p->grow.y = 0.0f;
        p->grow.z = 0.003f;
        FUN_418350(FUN_418420(10));
    }
    if (--g_89b568 >= 0)
        g_89b564 -= 0x40;
}
