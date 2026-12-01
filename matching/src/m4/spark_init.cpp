// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <stdlib.h>
#include <math.h>
// Spark particle start states.

struct SparkLook_41f870
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
};

struct Spark_41f870
{
    int flags;
    char pad4[0x18];
    void (*update)();
    SparkLook_41f870 look;
    char pad34[0x10];
    int f44;
    int f48;
    int life;
};

struct Spark_41f9f0;
void FUN_41f9f0(Spark_41f9f0 *s);
extern SparkLook_41f870 g_75005c;
extern const float g_628150;

// NONMATCHING: EXE loads the look globals after the first two stores
void FUN_41f870(Spark_41f870 *s)
{
    s->flags = 0x80000000;
    s->update = (void (*)())FUN_41f9f0;
    s->look.f4 = g_75005c.f4;
    s->look.f8 = g_75005c.f8;
    s->look.fc = g_75005c.fc;
    s->look.f0 = g_75005c.f0;
    s->look.f10 = g_75005c.f10;
    s->f44 = 0;
    s->f48 = 1;
    s->life = 8 - (int)(g_628150 * ((rand() & 0x7fff) * 3.05175781e-05f));
}
KEEP_FUNCTION(FUN_41f870)

// NONMATCHING: EXE loads the look globals after the first two stores
void FUN_41f8f0(Spark_41f870 *s)
{
    s->flags = 0x80000000;
    s->update = (void (*)())FUN_41f9f0;
    s->look.f4 = g_75005c.f4;
    s->look.f8 = g_75005c.f8;
    s->look.fc = g_75005c.fc;
    s->look.f0 = g_75005c.f0;
    s->look.f10 = g_75005c.f10;
    s->f44 = 1;
    s->f48 = 0;
    s->life = 8 - (int)(g_628150 * ((rand() & 0x7fff) * 3.05175781e-05f));
}
KEEP_FUNCTION(FUN_41f8f0)

// NONMATCHING: EXE loads the look globals after the first two stores
void FUN_41f970(Spark_41f870 *s)
{
    s->flags = 0x80000000;
    s->update = (void (*)())FUN_41f9f0;
    s->look.f4 = g_75005c.f4;
    s->look.f8 = g_75005c.f8;
    s->look.fc = g_75005c.fc;
    s->look.f0 = g_75005c.f0;
    s->look.f10 = g_75005c.f10;
    s->f44 = 1;
    s->f48 = 1;
    s->life = 8 - (int)(g_628150 * ((rand() & 0x7fff) * 3.05175781e-05f));
}
KEEP_FUNCTION(FUN_41f970)

struct Vec3_41f9f0
{
    float x;
    float y;
    float z;
};

struct Matrix_41f9f0
{
    float m[16];
};

struct Car_41f9f0
{
    char pad0[0x11];
    signed char side;
    char pad12[0x9e];
    Matrix_41f9f0 body;
    Matrix_41f9f0 world;
};

struct Spark_41f9f0
{
    unsigned int flags;
    Vec3_41f9f0 pos;
    char pad10[0xc];
    void (*update)();
    char pad20[0x14];
    float sx;
    float sy;
    float f3c;
    int f40;
    int slot;
    int mirror;
    int life;
};

extern Car_41f9f0 *g_799d18;
extern Vec3_41f9f0 g_6238c8[];
extern Matrix_41f9f0 *g_89b564;
extern int g_89b568;
extern int g_89b56c;
Matrix_41f9f0 *__stdcall FUN_439394(Matrix_41f9f0 *out, const Matrix_41f9f0 *a, const Matrix_41f9f0 *b);
Vec3_41f9f0 *__stdcall FUN_43939a(Vec3_41f9f0 *out, const Vec3_41f9f0 *v, const Matrix_41f9f0 *m);

static inline Matrix_41f9f0 *LoadMatrix_41f9f0(const Matrix_41f9f0 *m)
{
    Matrix_41f9f0 *top;
    if (++g_89b568 < g_89b56c)
    {
        top = g_89b564 + 1;
        g_89b564 = top;
        *top = *m;
    }
    else
    {
        top = g_89b564;
    }
    return top;
}

void FUN_41f9f0(Spark_41f9f0 *s)
{
    Car_41f9f0 *car = g_799d18;
    Vec3_41f9f0 v = g_6238c8[s->slot + car->side * 2];
    s->flags = s->life > 8 ? s->flags & 0x7fffffff : s->flags | 0x80000000;
    Matrix_41f9f0 *top = LoadMatrix_41f9f0(&car->body);
    FUN_439394(top, &car->world, top);
    if (s->mirror)
        v.x = -v.x;
    FUN_43939a(&s->pos, &v, g_89b564);
    if (--g_89b568 >= 0)
        g_89b564--;
    int life = s->life;
    s->sx = life * 0.125f;
    s->sy = 1.0f;
    s->f40 = 0;
    s->life = life - 1;
    s->f3c = (life - 1) * 0.125f;
    if (life - 1 <= 0)
    {
        s->flags = 0;
        s->update = 0;
        *(int *)&s->pos.z = 0;
        *(int *)&s->pos.y = 0;
        *(int *)&s->pos.x = 0;
    }
}
KEEP_FUNCTION(FUN_41f9f0)

struct Vec3_41f180
{
    float x;
    float y;
    float z;

    Vec3_41f180()
    {
    }
    Vec3_41f180(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_41f180 operator-(const Vec3_41f180 &v) const
    {
        return Vec3_41f180(x - v.x, y - v.y, z - v.z);
    }
    float Length() const
    {
        return (float)sqrt(x * x + z * z + y * y);
    }
};

struct View_41f180
{
    char pad0[0xf8];
    Vec3_41f180 eye;
};

struct Spark_41f180
{
    int flags;
    Vec3_41f180 pos;
    Vec3_41f180 vel;
    void (*update)();
    float angle;
    unsigned int colors[4];
    float f34;
    float f38;
    float f3c;
    float f40;
    int life;
    int life0;
    float fade;
    Vec3_41f180 origin;
};

struct Spark_41f2f0;
void FUN_41f2f0(Spark_41f2f0 *s);
unsigned int FUN_41ff70(unsigned int color, float a, float r, float g, float b);
extern View_41f180 *g_79f574;
extern float g_750044;
extern int g_750030;
extern unsigned int g_75000c[4];
extern float g_899c40;
extern float g_899c44;
extern float g_899c48;
extern const float g_62827c;
extern const float g_6282b4;

// NONMATCHING: angle load scheduling and the x87 order of the distance sum
void FUN_41f180(Spark_41f180 *s)
{
    View_41f180 *v = g_79f574;
    s->flags = 0x80000000;
    s->update = (void (*)())FUN_41f2f0;
    s->angle = g_750044;
    s->life = s->life0 = g_750030 - (int)(rand() * g_62827c * g_6282b4);
    for (int i = 0; i < 4; i++)
    {
        float r = g_899c40;
        float g = g_899c44;
        float b = g_899c48;
        if (g_899c40 > 1.0f)
            r = 1.0f;
        if (g_899c44 > 1.0f)
            g = 1.0f;
        if (g_899c48 > 1.0f)
            b = 1.0f;
        s->colors[i] = FUN_41ff70(g_75000c[i], 1.0f, r, g, b) | 0xff000000;
    }
    s->f34 = s->f38 = 1.0f;
    s->f3c = s->f40 = 0.0f;
    s->origin = s->pos;
    s->fade = (v->eye - s->pos).Length();
}
KEEP_FUNCTION(FUN_41f180)
