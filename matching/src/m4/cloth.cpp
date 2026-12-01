// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <math.h>
// Spring rope simulation: node integration and distance constraints (x87 code).

struct Vec3_40f480
{
    float x, y, z;

    Vec3_40f480()
    {
    }
    Vec3_40f480(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_40f480 &operator+=(const Vec3_40f480 &v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    Vec3_40f480 operator-(const Vec3_40f480 &v) const
    {
        return Vec3_40f480(x - v.x, y - v.y, z - v.z);
    }
    Vec3_40f480 operator*(float f) const
    {
        return Vec3_40f480(x * f, y * f, z * f);
    }
    Vec3_40f480 &operator*=(float f)
    {
        x *= f;
        y *= f;
        z *= f;
        return *this;
    }
};

static inline void Cross_40f2c0(Vec3_40f480 *out, const Vec3_40f480 *v1, const Vec3_40f480 *v2)
{
    Vec3_40f480 v;
    v.x = v1->y * v2->z - v1->z * v2->y;
    v.y = v1->z * v2->x - v1->x * v2->z;
    v.z = v1->x * v2->y - v1->y * v2->x;
    *out = v;
}

struct Vertex_401990
{
    Vec3_40f480 pos;
    Vec3_40f480 normal;
    unsigned color;
    float pad1c;
    float t0;
    float t1;
};

struct Matrix_401490
{
    float m[16];
};

struct Node_401490
{
    unsigned flags;
    Vec3_40f480 pos;
    Vec3_40f480 up;
    Vec3_40f480 vel;
    Vec3_40f480 base;
    Vec3_40f480 prev;
    Vec3_40f480 dir;
    float len0;
    float len1;
    float len2;
    float len3;
};

struct Rope_401490
{
    int pad0;
    int count;
    int iterations;
    Node_401490 nodes[1];
};

struct Sim_401530
{
    char pad0[4];
    int stride;
    char pad8[0xca4];
    float strength;
};

extern Matrix_401490 *g_89b564;
extern Vec3_40f480 g_95aeb8;
extern float g_73771c;
extern float g_737720;
extern float g_737724;
extern float g_95aeac;

Vec3_40f480 *__stdcall FUN_43939a(Vec3_40f480 *out, const Vec3_40f480 *in, const Matrix_401490 *m);
Vec3_40f480 *__stdcall FUN_4393e2(Vec3_40f480 *out, const Vec3_40f480 *in, const Matrix_401490 *m);
void FUN_401790(Vec3_40f480 *a, const Vec3_40f480 *b, float len);

void FUN_401720(Vec3_40f480 *p, Vec3_40f480 *a, Vec3_40f480 *b, float len)
{
    Vec3_40f480 d = *a - *b;
    float s = -(g_73771c / len * d.y);
    *p += d * s;
    FUN_401790(p, a, len);
}

void FUN_4015e0(Vec3_40f480 *out, Node_401490 *n, Vec3_40f480 *force, int stride, float strength)
{
    Vec3_40f480 start = n->pos;
    *out = start;
    Vec3_40f480 dir;
    FUN_4393e2(&dir, &n->dir, g_89b564);
    *out += dir * strength;
    *out += n->vel;
    *out += *force;
    if (n->flags & 2)
        FUN_401720(out, &n[stride].pos, &start, n->len1);
    if (n->flags & 4)
        FUN_401720(out, &n[-1].pos, &start, g_95aeac + n->len2);
    if (n->flags & 8)
        FUN_401720(out, &n[1].pos, &start, g_95aeac + n->len3);
    FUN_401720(out, &n[-stride].pos, &start, n->len0);
}

void FUN_401530(Sim_401530 *sim, Node_401490 *n)
{
    Vec3_40f480 old = n->pos;
    Vec3_40f480 next = n->pos;
    FUN_4015e0(&next, n, &g_95aeb8, sim->stride, sim->strength);
    n->vel.x = (next.x - old.x) * g_737724;
    n->vel.y = (next.y - old.y) * g_737724 - g_73771c * g_737720;
    n->pos = next;
    n->vel.z = (next.z - old.z) * g_737724;
}

void FUN_401490(Rope_401490 *r)
{
    Node_401490 *n = r->nodes;
    for (int i = 0; i < r->count; n++, i++)
        FUN_43939a(&n->pos, &n->base, g_89b564);
    for (int it = 1; it < r->iterations; it++)
    {
        for (int k = 0; k < r->count; n++, k++)
        {
            n->prev = n->pos;
            FUN_401530((Sim_401530 *)r, n);
        }
    }
}


// NONMATCHING: x87 operand order of the second cross product term differs
int FUN_40f2c0(Vec3_40f480 *a, Vec3_40f480 *b, Vec3_40f480 *c, Vec3_40f480 *out)
{
    Vec3_40f480 d1 = *a - *b;
    Vec3_40f480 d2 = *c - *a;
    Cross_40f2c0(out, &d1, &d2);
    float len = out->x * out->x + out->y * out->y + out->z * out->z;
    if (len == 0.0f)
        return 0;
    *out *= 1.0f / (float)sqrt(len);
    return 1;
}

// NONMATCHING: EXE walks the normal loop with a pointer on the normal field
void FUN_401990(Vertex_401990 *v, Node_401490 *nodes, int rows, int cols)
{
    int r;
    int c;
    for (r = 0; r < rows; r++)
    {
        for (c = 0; c < cols; c++)
            v[r * cols + c].pos = nodes[r * cols + c].pos;
    }
    for (r = 0; r < rows - 1; r++)
    {
        for (c = 0; c < cols - 1; c++)
            FUN_40f2c0(&v[r * cols + c].pos, &v[r * cols + c + 1].pos, &v[(r + 1) * cols + c].pos, &v[r * cols + c].normal);
        v[r * cols + c].normal = v[r * cols + c - 1].normal;
    }
    for (c = 0; c < cols - 1; c++)
        v[r * cols + c].normal = v[(r - 1) * cols + c].normal;
    v[r * cols + c].normal = v[r * cols + c - 1].normal;
}

extern Rope_401490 g_95b270;
extern Vertex_401990 g_860040[];

void FUN_402140()
{
    FUN_401490(&g_95b270);
    FUN_401990(g_860040, g_95b270.nodes, 7, 5);
}
KEEP_FUNCTION(FUN_402140)

static inline double Length_401080(const Vec3_40f480 *v)
{
    return sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

static inline void SetLength_401080(Vec3_40f480 *v, float len)
{
    float cur = (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (cur > 0.0)
        *v *= len / cur;
}

// NONMATCHING: EXE recomputes the length for the step scale and unrolls the first row loop
void __stdcall FUN_401080(Vec3_40f480 *a, Vec3_40f480 *b, Rope_401490 *r, int w, int h)
{
    Vec3_40f480 step = *b - *a;
    Vec3_40f480 p = *a;
    Vec3_40f480 up(0.0f, 0.0f, 1.0f);
    Vec3_40f480 zero(0.0f, 0.0f, 0.0f);
    float seg = Length_401080(&step) / (w - 1);
    SetLength_401080(&step, seg);
    r->pad0 |= 3;
    r->count = w;
    r->iterations = h;
    int i;
    for (i = 0; i < h; i++)
    {
        for (int k = 0; k < w; k++)
        {
            Node_401490 n;
            n.pos = p;
            n.up = up;
            n.vel = zero;
            n.base = p;
            n.dir = zero;
            n.len0 = seg;
            n.len1 = seg;
            n.len2 = seg;
            n.len3 = seg;
            unsigned f = 0;
            if (i != 0)
                f = 1;
            if (i != h - 1)
                f |= 2;
            if (k != 0)
                f |= 4;
            if (k != w - 1)
                f |= 8;
            n.flags = f;
            r->nodes[i * 5 + k] = n;
        }
    }
    for (int j = 0; j < w; j++)
    {
        r->nodes[j].pos = p;
        r->nodes[j].base = p;
        p += step;
    }
}

void FUN_401830(unsigned short *idx, Vertex_401990 *v, int w, int rows)
{
    int n = 0;
    int r;
    int c;
    for (r = 0; r < rows - 1; r++)
    {
        idx[n++] = r * w;
        idx[n++] = (r + 1) * w;
        for (c = 0; c < w - 1; c++)
        {
            idx[n++] = r * w + c + 1;
            idx[n++] = (r + 1) * w + c + 1;
        }
        idx[n++] = (r + 1) * w + c;
        idx[n++] = (r + 1) * w;
    }
    for (r = 0; r < rows; r++)
    {
        for (c = 0; c < w; c++)
        {
            Vertex_401990 *p = &v[r * w + c];
            p->pos.x = c - (w - 1.0f) * 0.5f;
            p->pos.y = 0.0f;
            p->pos.z = r - (rows - 1.0f) * 0.5f;
            p->normal.x = 0.0f;
            p->normal.y = 1.0f;
            p->normal.z = 0.0f;
            p->color = 0xffffffff;
            p->pad1c = 0.0f;
            p->t1 = c / (float)(w - 1);
            p->t0 = (float)r / (rows - 1);
        }
    }
}

extern Vec3_40f480 g_73772c;
extern Vec3_40f480 g_737738;
extern unsigned short g_85ff20[];

void FUN_402100()
{
    g_95b270.pad0 &= ~1;
    FUN_401080(&g_73772c, &g_737738, &g_95b270, 5, 7);
    FUN_401830(g_85ff20, g_860040, 5, 7);
}

extern const float g_619a34;

// NONMATCHING: x87 operand order of the second cross product term differs
int FUN_40f3a0(Vec3_40f480 *out, Vec3_40f480 *a, Vec3_40f480 *b, Vec3_40f480 *c)
{
    Vec3_40f480 d1 = *b - *a;
    Vec3_40f480 d2 = *c - *b;
    Cross_40f2c0(out, &d2, &d1);
    float len = out->x * out->x + out->y * out->y + out->z * out->z;
    if (len == g_619a34)
        return 0;
    *out *= 1.0f / (float)sqrt(len);
    return 1;
}
KEEP_FUNCTION(FUN_40f3a0)
