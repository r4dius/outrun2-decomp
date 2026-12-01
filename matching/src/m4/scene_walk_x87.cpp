// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <math.h>
// Scene-graph walk: culls each node against the view frustum, picks its level
// of detail and queues the visible meshes with their world matrix.

struct Vec3_404d10
{
    float x;
    float y;
    float z;
};

struct Matrix_404d10
{
    float m[16];
};

struct Plane_404d10
{
    float a;
    float b;
    float c;
    float d;
};

struct Node_404d10
{
    unsigned int flags;
    Vec3_404d10 center;
    float radius;
    int lodBias;
    char pad18[0x4];
    int matrix;
    int child;
    int sibling;
    int mesh[4];
};

struct Model_404d10
{
    char pad0[0x10];
    Matrix_404d10 *matrices;
    char pad14[0x8];
    Node_404d10 *nodes;
    char *meshes;
};

struct Item_404d10
{
    float depth;
    Matrix_404d10 *world;
    int matrixMode;
    char padc[0x8];
    Model_404d10 *model;
    Node_404d10 *node;
    char *mesh;
    char pad20[0x1c];
};

struct Queue_404d10
{
    int count;
    int max;
    int matrixCount;
    int matrixMax;
    Item_404d10 **list;
    Item_404d10 *items;
    Matrix_404d10 *matrices;
};

struct Walk_404d10
{
    Item_404d10 item;
    Queue_404d10 *queue;
    int matrixDirty;
};

struct Camera_404d10
{
    char pad0[0xf8];
    Vec3_404d10 target;
    Vec3_404d10 eye;
};

extern Matrix_404d10 *g_89b564;
extern int g_89b568;
extern int g_89b56c;
extern Matrix_404d10 g_95d860;
extern int g_8999b8;
extern int g_8999a0;
extern int g_899560[];
extern float g_95bf4c;
extern float g_95bf50;
extern float g_95bf54;
extern float g_95bf70;
extern float g_95bf68;
extern float g_95bf60;
extern float g_95bf58;
extern float g_95bf7c;
extern float g_95bf80;
extern float g_95bf8c;
extern float g_95bf90;
extern const Vec3_404d10 g_624be0;
extern const Vec3_404d10 g_624bec;
extern const Vec3_404d10 g_624bf8;
extern Camera_404d10 *g_79f574;

Vec3_404d10 *__stdcall FUN_43939a(Vec3_404d10 *out, const Vec3_404d10 *v, const Matrix_404d10 *m);
Vec3_404d10 *__stdcall FUN_4393e2(Vec3_404d10 *out, const Vec3_404d10 *v, const Matrix_404d10 *m);
Matrix_404d10 *__stdcall FUN_439394(Matrix_404d10 *out, const Matrix_404d10 *a, const Matrix_404d10 *b);
void FUN_40a580(const Vec3_404d10 *axis, float s, float c);

static inline Vec3_404d10 *Cross(Vec3_404d10 *out, const Vec3_404d10 *a, const Vec3_404d10 *b)
{
    Vec3_404d10 v;
    v.x = a->y * b->z - a->z * b->y;
    v.y = a->z * b->x - a->x * b->z;
    v.z = a->x * b->y - a->y * b->x;
    *out = v;
    return out;
}

static inline float Dot(const Vec3_404d10 *a, const Vec3_404d10 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static inline float LengthSq(const Vec3_404d10 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

static __forceinline void RotateTo(const Vec3_404d10 *b, const Vec3_404d10 *a)
{
    Vec3_404d10 axis;
    Vec3_404d10 t;
    t.x = a->z * b->y - b->z * a->y;
    t.y = b->z * a->x - a->z * b->x;
    t.z = b->x * a->y - a->x * b->y;
    axis = t;
    float dot = b->x * a->x + b->z * a->z + b->y * a->y;
    float sq = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
    if (fabs(sq) >= 1.1920929e-07f)
    {
        float s = (float)sqrt(sq);
        if (s > 0.0001)
        {
            float inv = 1.0f / s;
            axis.x *= inv;
            axis.y *= inv;
            axis.z *= inv;
        }
        FUN_40a580(&axis, s, dot);
    }
    else if (dot < 0.0f)
        FUN_40a580(&g_624be0, 0.0f, -1.0f);
}

static inline void PushMultiply(const Matrix_404d10 *m)
{
    if (++g_89b568 < g_89b56c)
    {
        FUN_439394(g_89b564 + 1, m, g_89b564);
        g_89b564++;
    }
}

static inline void PopMatrix()
{
    if (--g_89b568 >= 0)
        g_89b564--;
}

Matrix_404d10 *FUN_404a80(Walk_404d10 *w)
{
    Queue_404d10 *q = w->queue;
    if (w->matrixDirty)
    {
        w->matrixDirty = 0;
        if (q->matrixCount >= q->matrixMax)
            q->matrixCount = q->matrixMax - 1;
        Matrix_404d10 *m;
        if (w->item.matrixMode == 1)
        {
            m = &q->matrices[q->matrixCount];
            q->matrixCount++;
        }
        else
        {
            m = &q->matrices[q->matrixCount - w->item.matrixMode];
            w->item.matrixMode = 1;
        }
        if (m)
            *m = *g_89b564;
        return m;
    }
    return &q->matrices[q->matrixCount - w->item.matrixMode];
}

// NONMATCHING: the EXE evaluates the z term of the first two plane tests first; ours starts with the x term whatever the source order
int FUN_404b00(Vec3_404d10 *pos, Node_404d10 *node, int *lod)
{
    int visible = 0;
    int level = 0;
    FUN_43939a(pos, &node->center, g_89b564);
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        *g_89b564 = g_95d860;
    }
    FUN_43939a(pos, pos, g_89b564);
    PopMatrix();
    Vec3_404d10 v;
    v.x = 0.57735026f;
    v.y = 0.57735026f;
    v.z = 0.57735026f;
    FUN_4393e2(&v, &v, g_89b564);
    float r = (float)sqrt(v.z * v.z + v.y * v.y + v.x * v.x) * node->radius;
    if (-g_95bf50 < pos->z - r)
        goto done;
    if (g_95bf70 * pos->z + g_95bf68 * pos->x > r)
        goto done;
    if (g_95bf60 * pos->z + g_95bf58 * pos->x > r)
        goto done;
    if (g_95bf80 * pos->z + g_95bf7c * pos->y > r)
        goto done;
    if (g_95bf90 * pos->z + g_95bf8c * pos->y > r)
        goto done;
    if (-g_95bf54 > r + pos->z)
        goto done;
    {
        int e = -126;
        if (pos->z != 0.0f)
        {
            float s = (-1.0f / g_95bf4c) / pos->z * g_95bf50 * r;
            e = 0x7f - ((*(unsigned int *)&s >> 23) & 0xff);
            if (e >= g_8999b8)
                goto done;
        }
        if (node->flags & 0x10)
        {
            level = e - node->lodBias - 1;
            if (level > 3)
                level = 3;
            else if (level < 0)
                level = 0;
        }
        visible = 1;
    }
done:
    *lod = level;
    return visible;
}

// NONMATCHING: 0.91: x87 operand order of the cross and dot products (our build swaps memory operands) and scheduling of the view copy
void FUN_404d10(Walk_404d10 *w, int index)
{
    Model_404d10 *model = w->item.model;
    Node_404d10 *node = &model->nodes[index];
    int next;
    do
    {
        g_899560[g_8999a0++] = g_8999b8;
        unsigned int flags = node->flags;
        int pushed = 0;
        if (flags & 0x40)
            g_8999b8 = 7;
        if (node->matrix >= 0)
        {
            Matrix_404d10 *m = &model->matrices[node->matrix];
            if (flags & 0x800)
            {
                Camera_404d10 *cam = g_79f574;
                Vec3_404d10 front;
                Vec3_404d10 origin;
                Vec3_404d10 view;
                Vec3_404d10 eye;
                FUN_43939a(&front, &g_624bec, g_89b564);
                FUN_43939a(&origin, &g_624bf8, g_89b564);
                front.x -= origin.x;
                front.y = 0.0f;
                front.z -= origin.z;
                view = cam->target;
                eye = cam->eye;
                view.x -= eye.x;
                view.y = 0.0f;
                view.z -= eye.z;
                float len = (float)sqrt(view.z * view.z + view.x * view.x);
                if (len > 0.0001)
                {
                    float inv = 1.0f / len;
                    view.x *= inv;
                    view.y *= inv;
                    view.z *= inv;
                }
                PushMultiply(m);
                RotateTo(&front, &view);
            }
            else
                PushMultiply(m);
            w->matrixDirty = 1;
            pushed = 1;
        }
        int level;
        Vec3_404d10 pos;
        if (FUN_404b00(&pos, node, &level))
        {
            int mesh = node->mesh[level];
            if (mesh >= 0)
            {
                w->item.mesh = model->meshes + mesh * 8;
                w->item.depth = pos.z;
                w->item.node = node;
                Queue_404d10 *q = w->queue;
                Item_404d10 *rec = &q->items[q->count];
                if (q->count < q->max)
                {
                    q->list[q->count] = rec;
                    q->count++;
                    w->item.world = FUN_404a80(w);
                    *rec = w->item;
                }
            }
            if (node->child >= 0 && node->child != index)
                FUN_404d10(w, node->child);
        }
        next = node->sibling;
        node = &model->nodes[next];
        if (pushed)
        {
            PopMatrix();
            w->matrixDirty = 1;
        }
        g_8999b8 = g_899560[--g_8999a0];
    } while (next >= 0);
}
KEEP_FUNCTION(FUN_404d10)
