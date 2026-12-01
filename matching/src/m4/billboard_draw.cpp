// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Draws a model at the transformed origin of an object, scaled in x and y.

struct Vec3_40c9a0
{
    float x;
    float y;
    float z;
};

struct __declspec(align(16)) Matrix_40c9a0
{
    float m[16];
};

struct Obj_40c9a0
{
    char pad0[0x140];
    Matrix_40c9a0 local;
    char pad180[0x40];
    Matrix_40c9a0 world;
};

extern Matrix_40c9a0 *g_89b564;
extern int g_89b568;
extern int g_89b56c;
extern float g_89bd44;

Matrix_40c9a0 *__stdcall FUN_4393a6(Matrix_40c9a0 *out, float x, float y, float z);
Matrix_40c9a0 *__stdcall FUN_4393ca(Matrix_40c9a0 *out, float x, float y, float z);
Matrix_40c9a0 *__stdcall FUN_439394(Matrix_40c9a0 *out, const Matrix_40c9a0 *a, const Matrix_40c9a0 *b);
Vec3_40c9a0 *__stdcall FUN_43939a(Vec3_40c9a0 *out, const Vec3_40c9a0 *v, const Matrix_40c9a0 *m);
void FUN_4056d0(int model, float frame, int a, int b);

static inline void PushMatrix_40c9a0()
{
    if (++g_89b568 < g_89b56c)
    {
        Matrix_40c9a0 *top = g_89b564;
        Matrix_40c9a0 *next = top + 1;
        *next = *top;
        g_89b564 = next;
    }
}

static inline void PopMatrix_40c9a0()
{
    if (--g_89b568 >= 0)
        g_89b564--;
}

void FUN_40c9a0(Obj_40c9a0 *obj, int model, float z, float scale, float frame)
{
    Matrix_40c9a0 m;
    Vec3_40c9a0 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    PushMatrix_40c9a0();
    FUN_4393a6(&m, 0.0f, 0.0f, z);
    FUN_439394(g_89b564, &m, g_89b564);
    FUN_43939a(&v, &v, g_89b564);
    Matrix_40c9a0 *top = g_89b564;
    *top = obj->local;
    FUN_43939a(&v, &v, top);
    *g_89b564 = obj->world;
    FUN_4393a6(&m, v.x, v.y, v.z);
    FUN_439394(g_89b564, &m, g_89b564);
    FUN_4393ca(&m, scale, scale, 1.0f);
    FUN_439394(g_89b564, &m, g_89b564);
    FUN_4056d0(model, g_89bd44 * frame, 0, -1);
    PopMatrix_40c9a0();
}
