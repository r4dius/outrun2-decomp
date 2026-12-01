// flags: /O2 /Ob1 /Gy
#include "matching.h"
// Matrix stack helpers, compiled without whole program optimisation.

struct D3DXMATRIX
{
    float m[16];
};
struct D3DXVECTOR3
{
    float x, y, z;
};
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3TransformCoord(D3DXVECTOR3 *, const D3DXVECTOR3 *, const D3DXMATRIX *);
extern "C" D3DXVECTOR3 *__stdcall D3DXVec3TransformNormal(D3DXVECTOR3 *, const D3DXVECTOR3 *, const D3DXMATRIX *);
struct __declspec(align(16)) Matrix16
{
    float m[16];
};
struct Vec3
{
    float x, y, z;
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixPerspectiveOffCenterRH(D3DXMATRIX *, float, float, float, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationX(D3DXMATRIX *, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationY(D3DXMATRIX *, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixInverse(D3DXMATRIX *, float *, const D3DXMATRIX *);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixScaling(D3DXMATRIX *, float, float, float);
extern D3DXMATRIX *g_89b564;
extern int g_89b568;
extern int g_89b56c;

void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v)
{
    D3DXVec3TransformCoord(out, v, g_89b564);
}

void FUN_40a820(D3DXVECTOR3 *out, const D3DXVECTOR3 *v)
{
    D3DXVec3TransformNormal(out, v, g_89b564);
}

void FUN_409f90(const D3DXMATRIX *m)
{
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        *g_89b564 = *m;
    }
}

void FUN_40a010()
{
    if (--g_89b568 >= 0)
        g_89b564--;
}

void FUN_40a170(const D3DXMATRIX *m)
{
    *g_89b564 = *m;
}

void FUN_40a220(const D3DXMATRIX *m)
{
    D3DXMatrixMultiply(g_89b564, m, g_89b564);
}

void FUN_40a240()
{
    D3DXMatrixInverse(g_89b564, 0, g_89b564);
}

void FUN_40a290(float x, float y, float z)
{
    Matrix16 m;
    D3DXMatrixTranslation((D3DXMATRIX *)&m, x, y, z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a360(float x, float y, float z)
{
    Matrix16 m;
    D3DXMatrixScaling((D3DXMATRIX *)&m, x, y, z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a3e0(float angle)
{
    Matrix16 m;
    D3DXMatrixRotationX((D3DXMATRIX *)&m, angle);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a410(float angle)
{
    Matrix16 m;
    D3DXMatrixRotationY((D3DXMATRIX *)&m, angle);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a920(float l, float r, float b, float t, float zn, float zf)
{
    D3DXMatrixPerspectiveOffCenterRH(g_89b564, l, r, b, t, zn, zf);
}

KEEP_FUNCTION(FUN_409f90)
KEEP_FUNCTION(FUN_40a170)
KEEP_FUNCTION(FUN_40a220)
KEEP_FUNCTION(FUN_40a290)
KEEP_FUNCTION(FUN_40a360)
KEEP_FUNCTION(FUN_40a3e0)
KEEP_FUNCTION(FUN_40a410)
KEEP_FUNCTION(FUN_40a920)

void FUN_40a310(const Vec3 *v)
{
    Matrix16 m;
    D3DXMatrixTranslation((D3DXMATRIX *)&m, -v->x, -v->y, -v->z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

KEEP_FUNCTION(FUN_40a310)

void FUN_40a2d0(const Vec3 *v)
{
    Matrix16 m;
    D3DXMatrixTranslation((D3DXMATRIX *)&m, v->x, v->y, v->z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a3a0(const Vec3 *v)
{
    Matrix16 m;
    D3DXMatrixScaling((D3DXMATRIX *)&m, v->x, v->y, v->z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

inline D3DXMATRIX *MatrixIdentity(D3DXMATRIX *pOut)
{
    pOut->m[1] = pOut->m[2] = pOut->m[3] =
    pOut->m[4] = pOut->m[6] = pOut->m[7] =
    pOut->m[8] = pOut->m[9] = pOut->m[11] =
    pOut->m[12] = pOut->m[13] = pOut->m[14] = 0.0f;
    pOut->m[0] = pOut->m[5] = pOut->m[10] = pOut->m[15] = 1.0f;
    return pOut;
}

D3DXMATRIX *FUN_40a060(D3DXMATRIX *m)
{
    return MatrixIdentity(m);
}

void FUN_40a020()
{
    MatrixIdentity(g_89b564);
}

// NONMATCHING: stack pointer store placed before the identity stores (scheduling)
void FUN_409f30()
{
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        MatrixIdentity(g_89b564);
    }
}

struct Saved_956490
{
    int a;
    int b;
};

struct Stack_956468
{
    float f[10];
    Saved_956490 pairs[10];
    float cur_f;
    int cur_a;
    int cur_b;
    int count;
};
extern Stack_956468 g_956468_stack;

void FUN_4291d0()
{
    if (g_956468_stack.count > 0)
    {
        int n = --g_956468_stack.count;
        g_956468_stack.cur_f = g_956468_stack.f[n];
        g_956468_stack.cur_a = g_956468_stack.pairs[n].a;
        g_956468_stack.cur_b = g_956468_stack.pairs[n].b;
        if (--g_89b568 >= 0)
            g_89b564--;
    }
}

// NONMATCHING: load order of the saved pair (value before index)
void FUN_429150()
{
    if (g_956468_stack.count >= 9)
        return;
    if (++g_89b568 < g_89b56c)
    {
        D3DXMATRIX *m = g_89b564;
        m[1] = m[0];
        g_89b564 = m + 1;
    }
    g_956468_stack.f[g_956468_stack.count] = g_956468_stack.cur_f;
    int a = g_956468_stack.cur_a;
    g_956468_stack.pairs[g_956468_stack.count].a = a;
    int b = g_956468_stack.cur_b;
    g_956468_stack.pairs[g_956468_stack.count].b = b;
    g_956468_stack.count++;
}

void FUN_40a8a0(Vec3 *out, const Vec3 *v)
{
    float x = v->x;
    float y = v->y;
    float z = v->z;
    const float *m = g_89b564->m;
    out->x = z * m[2] + y * m[1] + x * m[0];
    out->y = z * m[6] + y * m[5] + x * m[4];
    out->z = z * m[10] + y * m[9] + x * m[8];
}
KEEP_FUNCTION(FUN_40a8a0)

void FUN_40a250(D3DXVECTOR3 *out)
{
    D3DXMATRIX *m = g_89b564;
    out->x = m->m[12];
    out->y = m->m[13];
    out->z = m->m[14];
}
KEEP_FUNCTION(FUN_40a250)

extern "C" D3DXMATRIX *__stdcall D3DXMatrixLookAtRH(D3DXMATRIX *, const D3DXVECTOR3 *, const D3DXVECTOR3 *, const D3DXVECTOR3 *);

void FUN_40a900(const D3DXVECTOR3 *eye, const D3DXVECTOR3 *at, const D3DXVECTOR3 *up)
{
    D3DXMatrixLookAtRH(g_89b564, eye, at, up);
}
KEEP_FUNCTION(FUN_40a900)

// NONMATCHING: eax/ecx swapped for the vector and the matrix
void FUN_40a270(const D3DXVECTOR3 *v)
{
    float x = v->x;
    D3DXMATRIX *m = g_89b564;
    m->m[12] = x;
    m->m[13] = v->y;
    m->m[14] = v->z;
}
KEEP_FUNCTION(FUN_40a270)

extern "C" D3DXMATRIX *__stdcall D3DXMatrixPerspectiveFovRH(D3DXMATRIX *, float, float, float, float);

void FUN_40a950(float fov, float aspect, float zn, float zf)
{
    D3DXMatrixPerspectiveFovRH(g_89b564, fov, aspect, zn, zf);
}
KEEP_FUNCTION(FUN_40a950)

D3DXMATRIX *FUN_40a0d0(D3DXMATRIX *out)
{
    if (!out)
        return g_89b564;
    *out = *g_89b564;
    return out;
}
KEEP_FUNCTION(FUN_40a0d0)

void FUN_40a0a0()
{
    float *m = g_89b564->m;
    m[0] = m[5] = m[10] = 1.0f;
    m[8] = m[9] = m[4] = m[6] = m[1] = m[2] = 0.0f;
}
KEEP_FUNCTION(FUN_40a0a0)

extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationZ(D3DXMATRIX *, float);

void FUN_40a440(float angle)
{
    Matrix16 m;
    D3DXMatrixRotationZ((D3DXMATRIX *)&m, angle);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}
KEEP_FUNCTION(FUN_40a440)

void FUN_404310(D3DXMATRIX *, int, int, int, int, int, int);

void FUN_40a980(int a, int b, int c, int d, int e, int f)
{
    FUN_404310(g_89b564, a, b, c, d, e, f);
}
KEEP_FUNCTION(FUN_40a980)

void FUN_40a7f0(D3DXVECTOR3 *out, const D3DXVECTOR3 *in, int n)
{
    while (--n >= 0)
        D3DXVec3TransformCoord(out++, in++, g_89b564);
}
KEEP_FUNCTION(FUN_40a7f0)

extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationAxis(D3DXMATRIX *, const D3DXVECTOR3 *, float);

void FUN_40a550(const D3DXVECTOR3 *axis, float angle)
{
    Matrix16 m;
    D3DXMatrixRotationAxis((D3DXMATRIX *)&m, axis, angle);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_409ef0()
{
    if (++g_89b568 < g_89b56c)
    {
        D3DXMATRIX *m = g_89b564;
        m[1] = m[0];
        g_89b564 = m + 1;
    }
}

void FUN_409fd0(const D3DXMATRIX *m)
{
    if (++g_89b568 < g_89b56c)
    {
        D3DXMatrixMultiply(g_89b564 + 1, m, g_89b564);
        g_89b564++;
    }
}

struct Matrix33_40a100
{
    float m[3][3];
};

// NONMATCHING: pointer-walk copy of the 3x3 part, schedule differs
void FUN_40a100(Matrix33_40a100 *out)
{
    const int *s = (const int *)g_89b564;
    int *d = (int *)out;
    *d++ = *s++;
    *d++ = *s++;
    *d++ = *s++;
    s++;
    *d++ = *s++;
    *d++ = *s++;
    *d++ = *s++;
    s++;
    *d++ = *s++;
    *d++ = *s++;
    *d = *s;
}

void FUN_40a470(float x, float y, float z)
{
    Matrix16 m;
    D3DXMatrixRotationZ((D3DXMATRIX *)&m, z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixRotationY((D3DXMATRIX *)&m, y);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixRotationX((D3DXMATRIX *)&m, x);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a4e0(const D3DXVECTOR3 *v)
{
    Matrix16 m;
    D3DXMatrixRotationZ((D3DXMATRIX *)&m, v->z);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixRotationY((D3DXMATRIX *)&m, v->y);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
    D3DXMatrixRotationX((D3DXMATRIX *)&m, v->x);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40a9b0(float s, float c)
{
    Matrix16 m;
    m.m[0] = c;
    m.m[2] = -s;
    m.m[8] = s;
    m.m[1] = m.m[3] = m.m[4] = m.m[6] = m.m[7] = m.m[9] = m.m[11] = m.m[12] = m.m[13] = m.m[14] = 0.0f;
    m.m[5] = m.m[15] = 1.0f;
    m.m[10] = c;
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}

void FUN_40aa50(float s, float c)
{
    Matrix16 m;
    m.m[0] = c;
    m.m[4] = -s;
    m.m[1] = s;
    m.m[2] = m.m[3] = m.m[6] = m.m[7] = m.m[8] = m.m[9] = m.m[11] = m.m[12] = m.m[13] = m.m[14] = 0.0f;
    m.m[10] = m.m[15] = 1.0f;
    m.m[5] = c;
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&m, g_89b564);
}
