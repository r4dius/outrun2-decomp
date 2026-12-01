// flags: /O2 /Ob1 /GL /Gy
// Off-centre perspective projection and its view frustum planes.
#include "matching.h"

struct Vec3_404310
{
    float x;
    float y;
    float z;
};

struct Plane_404310
{
    float a;
    float b;
    float c;
    float d;
};

struct Matrix_404310
{
    float m[4][4];
};

float FUN_449320_s(float x);
Matrix_404310 *__stdcall FUN_43937c(Matrix_404310 *out, float l, float r, float b, float t, float zn, float zf);
Plane_404310 *__stdcall FUN_439388(Plane_404310 *out, const Vec3_404310 *p1, const Vec3_404310 *p2, const Vec3_404310 *p3);

extern float g_95bf40;
extern float g_95bf44;
extern float g_95bf48;
extern float g_95bf4c;
extern float g_95bf50;
extern float g_95bf54;
extern Plane_404310 g_95bf58;
extern Plane_404310 g_95bf68;
extern Plane_404310 g_95bf78;
extern Plane_404310 g_95bf88;

// NONMATCHING: the EXE keeps the negated half extents and the offsets apart (x87 order, frame size)
void FUN_404310(Matrix_404310 *out, float fov, float aspect, float zn, float zf, float offX, float offY)
{
    float h = FUN_449320_s(fov * 0.5f) * zn;
    g_95bf50 = zn;
    float w = aspect * h;
    float l = -w + w * offX;
    float r = w + w * offX;
    float b = -h + h * offY;
    float t = h + h * offY;
    g_95bf4c = t;
    g_95bf48 = b;
    g_95bf54 = zf;
    g_95bf40 = l;
    g_95bf44 = r;
    FUN_43937c(out, l, r, b, t, zn, zf);
    Vec3_404310 o;
    o.x = 0.0f;
    o.y = 0.0f;
    o.z = 0.0f;
    Vec3_404310 lt;
    lt.x = -l;
    lt.y = -t;
    lt.z = zn;
    Vec3_404310 rt;
    rt.x = -r;
    rt.y = -t;
    rt.z = zn;
    Vec3_404310 rb;
    rb.x = -r;
    rb.y = -b;
    rb.z = zn;
    Vec3_404310 lb;
    lb.x = -l;
    lb.y = -b;
    lb.z = zn;
    FUN_439388(&g_95bf58, &o, &lt, &lb);
    FUN_439388(&g_95bf68, &o, &rb, &rt);
    FUN_439388(&g_95bf78, &o, &lb, &rb);
    FUN_439388(&g_95bf88, &o, &rt, &lt);
}
