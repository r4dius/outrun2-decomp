// flags: /O2 /Ob1 /Gy
#include "matching.h"
#include <math.h>
// Bouncing spark update, killed behind the clip plane or far from the camera.

struct Vec3_41e820
{
    float x;
    float y;
    float z;

    Vec3_41e820()
    {
    }
    Vec3_41e820(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_41e820 operator-(const Vec3_41e820 &v) const
    {
        return Vec3_41e820(x - v.x, y - v.y, z - v.z);
    }
    Vec3_41e820 operator*(float f) const
    {
        return Vec3_41e820(x * f, y * f, z * f);
    }
    float Length() const
    {
        return (float)sqrt(x * x + y * y + z * z);
    }
    float Dot(const Vec3_41e820 &v) const
    {
        return x * v.x + y * v.y + z * v.z;
    }
    Vec3_41e820 &operator+=(const Vec3_41e820 &v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
};

struct Plane_41e820
{
    int pad0;
    Vec3_41e820 point;
    Vec3_41e820 normal;
};

struct Ctx_41e820
{
    char pad0[0x5c];
    Plane_41e820 *plane;
};

struct Camera_41e820
{
    char pad0[0x14];
    Vec3_41e820 pos;
};

struct Spark_41e820
{
    int flags;
    Vec3_41e820 pos;
    Vec3_41e820 vel;
    void (*update)();
    int life;
};

extern Camera_41e820 *g_799d18;
extern float g_74ffc8;
extern const float g_628294;
extern const float g_619a34;
extern const float g_628244;

void FUN_41e820(Spark_41e820 *s, Ctx_41e820 *c)
{
    Plane_41e820 *pl = c->plane;
    Camera_41e820 *cam = g_799d18;
    Vec3_41e820 &p = s->pos;
    p += s->vel;
    s->vel.x *= g_74ffc8;
    float vy = (s->vel.y - g_628294) * g_74ffc8;
    s->vel.y = vy;
    s->vel.z *= g_74ffc8;
    if (s->pos.y < cam->pos.y)
        s->vel.y = (float)fabs(vy) - g_628294;
    if ((s->pos - pl->point).Dot(pl->normal) < g_619a34 || (cam->pos - s->pos).Length() > g_628244)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
}
KEEP_FUNCTION(FUN_41e820)

extern const float g_6282b8;

void FUN_41e230(Spark_41e820 *s, Ctx_41e820 *c)
{
    Plane_41e820 *pl = c->plane;
    Camera_41e820 *cam = g_799d18;
    Vec3_41e820 &p = s->pos;
    p += s->vel;
    if ((s->pos - pl->point).Dot(pl->normal) < g_619a34)
    {
        float t = (s->vel * -1.0f).Dot(pl->normal);
        t += t;
        s->vel += pl->normal * t;
    }
    s->vel.y -= g_628294;
    if (--s->life <= 0 || (cam->pos - s->pos).Length() > g_6282b8)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
}
KEEP_FUNCTION(FUN_41e230)

struct Plane_41d330
{
    Vec3_41e820 n;
    float d;
};

struct Floor_41d330
{
    int pad0;
    Vec3_41e820 point;
    Vec3_41e820 normal;
    char pad1c[0x38];
    int type;
};

struct Ctx_41d330
{
    char pad0[0x44];
    float sink;
    char pad48[0x14];
    Floor_41d330 *floor;
};

struct View_41d330
{
    char pad0[0xd4];
    Vec3_41e820 pos;
    char pade0[0x18];
    Vec3_41e820 eye;
    Vec3_41e820 at;
};

struct Leaf_41d330
{
    int flags;
    Vec3_41e820 pos;
    Vec3_41e820 vel;
    void (*update)();
    float angle;
    unsigned int colors[4];
    char pad34[0x10];
    int life;
    int lifeMax;
    int pad4c;
    int alpha;
};

extern View_41d330 *g_79f574;
extern float g_74fe98;
extern float g_74fe9c;
extern float g_74fe84;
extern const float g_628100;

static inline void Kill_41d330(Leaf_41d330 *s)
{
    s->flags = 0;
    s->update = 0;
    *(int *)&s->pos.z = 0;
    *(int *)&s->pos.y = 0;
    *(int *)&s->pos.x = 0;
}

// NONMATCHING: the EXE keeps the position pointer in esi and loads one plane term in the other order
void FUN_41d330(Leaf_41d330 *s, Ctx_41d330 *c)
{
    Floor_41d330 *fl = c->floor;
    View_41d330 *v = g_79f574;
    Vec3_41e820 *pp = &s->pos;
    *pp += s->vel;
    Vec3_41e820 &p = *pp;
    float k;
    if (fl->type == 0 || fl->type == 3 || fl->type == 5)
    {
        s->vel.x *= g_74fe98;
        k = g_74fe98;
    }
    else
    {
        s->vel.x *= g_74fe9c;
        k = g_74fe9c;
    }
    s->vel.z *= k;
    s->life--;
    float angle = s->angle + g_74fe84;
    s->angle = angle;
    if (s->life == 0)
        Kill_41d330(s);
    int alpha = s->alpha * s->life / s->lifeMax;
    if ((p - v->eye).Dot(v->at - v->eye) < g_619a34)
        Kill_41d330(s);
    if ((v->pos - p).Length() > g_628100)
        Kill_41d330(s);
    Vec3_41e820 q = p;
    q.y -= angle * c->sink;
    if ((q - fl->point).Dot(fl->normal) < g_619a34)
    {
        float pd = -(fl->normal.z * fl->point.z + fl->normal.y * fl->point.y + fl->point.x * fl->normal.x);
        float d = (float)fabs(q.Dot(fl->normal) + pd) / fl->normal.Length();
        p += fl->normal * d;
    }
    unsigned int a = alpha << 24;
    for (int i = 0; i < 4; i++)
        s->colors[i] = (s->colors[i] & 0xffffff) | a;
}
KEEP_FUNCTION(FUN_41d330)
