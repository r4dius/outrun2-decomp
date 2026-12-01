#include "matching.h"
// Picks the two nearest scene point lights in front of the camera and loads them into both passes.

struct Vec3_44a1d0
{
    float x;
    float y;
    float z;
};

struct Light_44a1d0
{
    float colour[3];
    float type;
    Vec3_44a1d0 pos;
    float radius;
    float atten[3];
};

struct View_44a1d0
{
    char pad0[0xf8];
    Vec3_44a1d0 eye;
    Vec3_44a1d0 at;
};

struct Best_44a1d0
{
    float dist;
    int index;
};

extern View_44a1d0 *g_79f574;
extern Best_44a1d0 g_7d2d58[3];
extern const float g_59943c;
extern const float g_628324;
extern const float g_5a29f4;
extern const float g_5a29f0;
extern const float g_6281f0;

Light_44a1d0 **FUN_449fb0_s();
void FUN_40efa0(Vec3_44a1d0 *out, const Vec3_44a1d0 *a, const Vec3_44a1d0 *b);
float FUN_40f140(const Vec3_44a1d0 *a, const Vec3_44a1d0 *b);
float FUN_40efd0(const Vec3_44a1d0 *a, const Vec3_44a1d0 *b);
void FUN_407c30(int pass, int kind, int index, int on);
void FUN_407cf0(int pass, int kind, int index, float r, float g, float b);
void FUN_407eb0(int pass, int kind, int index, float x, float y, float z);
void FUN_4080a0(int pass, int kind, int index, float range);
void FUN_408130(int pass, int kind, int index, float a0, float a1, float a2);
void FUN_407d60(int pass, int kind, int index, float type);

// NONMATCHING: register allocation of the light index (edi) and the list pointer (stack copy)
void FUN_44a1d0()
{
    Vec3_44a1d0 eye = g_79f574->eye;
    Vec3_44a1d0 dir;
    FUN_40efa0(&dir, &g_79f574->at, &eye);
    g_7d2d58[0].dist = g_59943c;
    g_7d2d58[1].dist = g_59943c;
    Light_44a1d0 *lights = *FUN_449fb0_s();
    if (lights)
    {
        for (int i = 0;; i++)
        {
            Light_44a1d0 *l = &lights[i];
            if (l->type == g_628324)
                continue;
            if (l->type == g_5a29f4)
                break;
            Vec3_44a1d0 d;
            FUN_40efa0(&d, &l->pos, &eye);
            float dist = FUN_40f140(&eye, &l->pos);
            if (dist >= g_5a29f0)
                continue;
            if (dist >= g_7d2d58[1].dist)
                continue;
            if (FUN_40efd0(&dir, &d) < g_6281f0 && dist > l->radius)
                continue;
            int k;
            for (k = 0; k < 2; k++)
            {
                if (g_7d2d58[k].dist > dist)
                {
                    for (int n = 1; n >= k; n--)
                        g_7d2d58[n + 1] = g_7d2d58[n];
                    g_7d2d58[k].dist = dist;
                    g_7d2d58[k].index = i;
                    break;
                }
            }
        }
    }
    for (int b = 0; b < 2; b++)
    {
        if (g_7d2d58[b].dist != g_59943c)
        {
            Light_44a1d0 l = lights[g_7d2d58[b].index];
            for (int pass = 1; pass <= 2; pass++)
            {
                FUN_407c30(pass, 2, b, 1);
                FUN_407cf0(pass, 2, b, l.colour[0], l.colour[1], l.colour[2]);
                FUN_407eb0(pass, 2, b, l.pos.x, l.pos.y, l.pos.z);
                FUN_4080a0(pass, 2, b, l.radius);
                FUN_408130(pass, 2, b, l.atten[0], l.atten[1], l.atten[2]);
                FUN_407d60(pass, 2, b, l.type);
            }
        }
        else
        {
            FUN_407c30(1, 2, b, 0);
            FUN_407c30(2, 2, b, 0);
        }
    }
}
KEEP_FUNCTION(FUN_44a1d0)
