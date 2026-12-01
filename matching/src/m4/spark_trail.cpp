// flags: /O2 /Ob1 /Gy
#include "matching.h"
#include <math.h>
// Trail spark update: killed behind the camera, far away or when its life ends, faded near the camera.

struct Vec3_41f2f0
{
    float x;
    float y;
    float z;

    Vec3_41f2f0()
    {
    }
    Vec3_41f2f0(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_41f2f0 operator-(const Vec3_41f2f0 &v) const
    {
        return Vec3_41f2f0(x - v.x, y - v.y, z - v.z);
    }
    float Length() const
    {
        return (float)sqrt(x * x + y * y + z * z);
    }
    float Dot(const Vec3_41f2f0 &v) const
    {
        return x * v.x + y * v.y + z * v.z;
    }
    Vec3_41f2f0 &operator+=(const Vec3_41f2f0 &v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
};

struct View_41f2f0
{
    char pad0[0xd4];
    Vec3_41f2f0 pos;
    char padE0[0x18];
    Vec3_41f2f0 eye;
    Vec3_41f2f0 at;
};

struct Spark_41f2f0
{
    int flags;
    Vec3_41f2f0 pos;
    Vec3_41f2f0 vel;
    void (*update)();
    float angle;
    unsigned int colors[4];
    char pad34[0x10];
    int life;
    int pad48;
    float fade;
};

extern View_41f2f0 *g_79f574;
extern float g_750028;
extern float g_75002c;
extern float g_750048;
extern float g_75004c;
extern float g_750050;
extern const float g_619a34;

static inline void Kill_41f2f0(Spark_41f2f0 *s)
{
    s->flags = 0;
    s->update = 0;
    *(int *)&s->pos.z = 0;
    *(int *)&s->pos.y = 0;
    *(int *)&s->pos.x = 0;
}

void FUN_41f2f0(Spark_41f2f0 *s)
{
    float &ang = s->angle;
    View_41f2f0 *v = g_79f574;
    ang += g_750028;
    Vec3_41f2f0 &p = s->pos;
    p += s->vel;
    if ((s->pos - v->eye).Dot(v->at - v->eye) < g_619a34)
        Kill_41f2f0(s);
    if ((v->pos - s->pos).Length() > g_75002c)
        Kill_41f2f0(s);
    if (--s->life == 0)
        Kill_41f2f0(s);
    float d = (v->eye - s->pos).Length();
    float f = s->fade;
    float a;
    if (d < g_750050)
        a = d / g_750050;
    else
        a = (f - d) / (f - g_750050);
    a *= g_75004c;
    if (a > g_750048)
        a = g_750048;
    if (a > 1.0f)
        a = 1.0f;
    unsigned int alpha = (int)(a * 255.0f) << 24;
    unsigned int *c = s->colors;
    int n = 4;
    do
    {
        *c = (*c & 0xffffff) | alpha;
        c++;
    } while (--n);
}
KEEP_FUNCTION(FUN_41f2f0)
