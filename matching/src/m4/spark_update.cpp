// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <stdlib.h>
#include <math.h>
// Spark particle updates and the fading spark start state.

struct Limit_420820
{
    int pad0;
    float floor;
};

struct Ctx_420820
{
    char pad0[0x5c];
    Limit_420820 *limit;
};

struct Vec3_420820
{
    float x;
    float y;
    float z;

    Vec3_420820()
    {
    }
    Vec3_420820(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_420820 operator-(const Vec3_420820 &v) const
    {
        return Vec3_420820(x - v.x, y - v.y, z - v.z);
    }
    Vec3_420820 operator*(float f) const
    {
        return Vec3_420820(x * f, y * f, z * f);
    }
    float Dot2(const Vec3_420820 &v) const
    {
        return z * v.z + y * v.y + x * v.x;
    }
    float Dot(const Vec3_420820 &v) const
    {
        return x * v.x + y * v.y + z * v.z;
    }
    float Length() const
    {
        return (float)sqrt(x * x + y * y + z * z);
    }
    Vec3_420820 &operator+=(const Vec3_420820 &v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
};

struct Spark_420820
{
    int flags;
    Vec3_420820 pos;
    Vec3_420820 vel;
    void (*update)();
    int life;
    short step;
    short frame;
};

// NONMATCHING: EXE adds the x velocity with the position loaded first
void FUN_420820(Spark_420820 *s, Ctx_420820 *c)
{
    Vec3_420820 &p = s->pos;
    Limit_420820 *lim = c->limit;
    p += s->vel;
    s->frame += s->step;
    while (s->frame >= 6)
        s->frame -= 6;
    if (--s->life <= 0 || s->pos.y < lim->floor)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
}
KEEP_FUNCTION(FUN_420820)

void FUN_4203e0(Spark_420820 *s, Ctx_420820 *c)
{
    Limit_420820 *lim = c->limit;
    Vec3_420820 &p = s->pos;
    p += s->vel;
    int life = s->life;
    if (life % s->step == 0)
    {
        short f = ++s->frame;
        if (f % 6 == 0)
            s->frame = f - 6;
    }
    s->life = life - 1;
    if (life - 1 <= 0 || s->pos.y < lim->floor)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
}
KEEP_FUNCTION(FUN_4203e0)

struct Fade_4209d0
{
    int flags;
    Vec3_420820 pos;
    Vec3_420820 vel;
    void (*update)();
    int f20;
    unsigned int colors[4];
    float sy;
    float sx;
    int f3c;
    int f40;
    int life;
    int lifeMax;
    int pad4c;
    float alpha;
};

void FUN_420a70(Fade_4209d0 *s);
extern int g_74fe88;
extern float g_74fe80;
extern unsigned char g_74fed7;
extern unsigned int g_74fed4[4];
extern float g_5a91b8;

// NONMATCHING: register rotation of the copied colors is off by one
void FUN_4209d0(Fade_4209d0 *s)
{
    int v = g_74fe88;
    s->flags = 0x80000000;
    s->update = (void (*)())FUN_420a70;
    s->f20 = v;
    s->lifeMax = s->life = (int)(g_74fe80 * (rand() * 3.05185094e-05f)) + 5;
    s->alpha = g_74fed7 * 0.00392156886f;
    s->colors[0] = g_74fed4[0];
    s->colors[1] = g_74fed4[1];
    s->colors[2] = g_74fed4[2];
    s->colors[3] = g_74fed4[3];
    s->sx = 1.0f;
    s->sy = 1.0f;
    s->f40 = 0;
    s->f3c = 0;
}
KEEP_FUNCTION(FUN_4209d0)

void FUN_420a70(Fade_4209d0 *s)
{
    Vec3_420820 &p = s->pos;
    p += s->vel;
    int life = --s->life;
    if (life <= 0)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
    float t = life * s->alpha / s->lifeMax;
    if (t > 1.0f)
        t = 1.0f;
    int a = (int)(t * 255.0f) << 24;
    unsigned int *c = s->colors;
    for (int i = 4; i; i--, c++)
        *c = (*c & 0xffffff) | a;
}
KEEP_FUNCTION(FUN_420a70)

struct Glow_41d270
{
    int flags;
    Vec3_420820 pos;
    Vec3_420820 vel;
    void (*update)();
    float size;
    unsigned int colors[4];
    float sy;
    float sx;
    int f3c;
    int f40;
};

struct Glow_41d270;
void FUN_41d5c0(Glow_41d270 *s);
extern float g_74fec8;
extern float g_74fecc;
extern float g_74fed0;

void FUN_41d270(Glow_41d270 *s)
{
    s->flags = 0x80000000;
    s->update = (void (*)())FUN_41d5c0;
    float size = (4.0f * (rand() * 3.05185094e-05f) + 1.0f) * g_74fec8;
    s->size = size;
    float t = (1.0f - (size - g_74fec8) / (g_74fecc - g_74fec8)) * g_74fed0;
    if (t > 1.0f)
        t = 1.0f;
    int a = (int)(t * 255.0f) << 24;
    int i = 0;
    do
    {
        s->colors[i] = (g_74fed4[i] & 0xffffff) | a;
        i++;
    } while (i < 4);
    s->sx = 1.0f;
    s->sy = 1.0f;
    s->f40 = 0;
    s->f3c = 0;
}
KEEP_FUNCTION(FUN_41d270)

struct Camera_41d5c0
{
    char pad0[0xd4];
    Vec3_420820 pos;
};

extern Camera_41d5c0 *g_79f574;
extern float g_74fec4;
extern float g_95afb0;
extern const float g_619a34;

// NONMATCHING: x87 order of the distance sum and the camera pointer load
void FUN_41d5c0(Glow_41d270 *s)
{
    Camera_41d5c0 *cam = g_79f574;
    float range = g_74fecc - g_74fec8;
    g_95afb0 = range / g_74fec4;
    s->size += g_95afb0;
    float t = (1.0f - (s->size - g_74fec8) / range) * g_74fed0;
    if (t > 1.0f)
        t = 1.0f;
    else if (t < g_619a34)
        goto kill;
    Vec3_420820 d = cam->pos - s->pos;
    if (!(d.Length() > 400.0f))
    {
        int a = (int)(t * 255.0f) << 24;
        for (int i = 4, *c = (int *)s->colors; i; i--, c++)
            *c = (*c & 0xffffff) | a;
        return;
    }
kill:
    s->flags = 0;
    s->update = 0;
    *(int *)&s->pos.z = 0;
    *(int *)&s->pos.y = 0;
    *(int *)&s->pos.x = 0;
}
KEEP_FUNCTION(FUN_41d5c0)

struct Plane_41dcc0
{
    int pad0;
    Vec3_420820 point;
    Vec3_420820 normal;
};

struct BounceCtx_41dcc0
{
    char pad0[0x5c];
    Plane_41dcc0 *plane;
};

struct Bounce_41dcc0
{
    int flags;
    Vec3_420820 pos;
    Vec3_420820 vel;
    void (*update)();
    int f20;
    int life;
};

static inline float Dot2_41dcc0(const Vec3_420820 &a, const Vec3_420820 &b)
{
    return a.z * b.z + a.y * b.y + a.x * b.x;
}

static inline float Dot_41dcc0(const Vec3_420820 &a, const Vec3_420820 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

struct TexTable_41dcc0
{
    int pad0;
    int pad4;
    unsigned int count;
};

struct TexSlot_41dcc0
{
    TexTable_41dcc0 *table;
    char pad4[0x20];
    void ***values;
};

TexSlot_41dcc0 *FUN_448810(int i);

static inline void *Texture_41dcc0(TexSlot_41dcc0 *s, unsigned int i)
{
    if (i >= s->table->count)
        return 0;
    return (*s->values)[i];
}

struct PoolTex_41dcc0
{
    char pad0[0x50];
    void *texture;
    int f54;
    int f58;
};

extern float g_74ff8c;
extern PoolTex_41dcc0 g_8a8ea4;

// NONMATCHING: x87 operand order of the bounce dot product
void FUN_41dcc0(Bounce_41dcc0 *s, BounceCtx_41dcc0 *c)
{
    Plane_41dcc0 *plane = c->plane;
    Vec3_420820 &p = s->pos;
    p += s->vel;
    s->vel.x = g_74ff8c * s->vel.x;
    s->vel.z = g_74ff8c * s->vel.z;
    Vec3_420820 d = s->pos - plane->point;
    if (d.z * plane->normal.z + d.y * plane->normal.y + d.x * plane->normal.x < g_619a34)
    {
        float t = (s->vel * -1.0f).Dot(plane->normal);
        t += t;
        s->vel += plane->normal * t;
    }
    s->vel.y -= 2.705999417230487e-3f;
    int life = --s->life;
    if (life <= 0)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
    void *tex;
    if (life % 2 == 0)
        tex = Texture_41dcc0(FUN_448810(0x57), 20);
    else
        tex = Texture_41dcc0(FUN_448810(0x57), 19);
    g_8a8ea4.f54 = 0;
    g_8a8ea4.f58 = 0;
    g_8a8ea4.texture = tex;
}
KEEP_FUNCTION(FUN_41dcc0)
