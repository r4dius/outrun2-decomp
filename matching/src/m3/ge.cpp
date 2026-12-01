#include "matching.h"
#include <math.h>

struct Vec3_m3ge
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_m3ge
{
    float m[16];
};

struct Track_m3ge
{
    char pad0[0x24];
    short count;
    char pad26[0x1a];
    float value;
    char pad44[4];
};

struct Chan_m3ge
{
    Track_m3ge trk[3];
};

struct Node_m3ge
{
    float mat[16];
    char pad40[4];
    char type;
    char kind;
    char billboard;
    char nchild;
    Chan_m3ge ch[3];
    Vec3_m3ge ofs;
    Vec3_m3ge pos;
    Vec3_m3ge rot;
    Vec3_m3ge scale;
    Vec3_m3ge ofs_out;
    Vec3_m3ge pos_out;
    Vec3_m3ge rot_out;
    Vec3_m3ge scale_out;
    Node_m3ge **child;
    char pad334[4];
    int space;
    int ikmode;
    Vec3_m3ge ikpos;
};

extern int g_85b2e8;
extern int g_85b2e0;
extern float g_85b2bc;

void FUN_409f30();
void FUN_40a010();
void FUN_40a0a0();
float *FUN_40a0d0(float *dst);
void FUN_40a2d0(const Vec3_m3ge *v);
void FUN_40a360(float x, float y, float z);
void FUN_40a470(float, float, float);
void FUN_519920(void *keys, Vec3_m3ge *out, int time);
void FUN_519ce0(float *, float *);
void FUN_409ef0();
void FUN_40a170(const float *m);
void FUN_40a220(const Mat_m3ge *m);
void FUN_40a240();
void FUN_40a7d0(Vec3_m3ge *out, const Vec3_m3ge *v);
void FUN_40a9b0(float s, float c);
void FUN_40aa50(float s, float c);

// NONMATCHING: SSE register colouring differs (EXE: t in xmm4, x column in xmm6/xmm7/xmm5, 1-t in xmm3)
void FUN_519970(float *out, const float *a, const float *b, float t)
{
    float s = 1.0f - t;
    Vec3_m3ge x;
    Vec3_m3ge y;
    Vec3_m3ge z;
    x.x = a[0] * t + b[0] * s;
    out[0] = x.x;
    x.y = b[4] * s + a[4] * t;
    out[4] = x.y;
    x.z = b[8] * s + a[8] * t;
    out[8] = x.z;
    float len = (float)sqrt(x.x * x.x + x.y * x.y + x.z * x.z);
    if (len > 0.01f)
    {
        float inv = 1.0f / len;
        out[0] = x.x * inv;
        out[4] = x.y * inv;
        out[8] = x.z * inv;
    }
    y.x = b[1] * s + a[1] * t;
    y.y = b[5] * s + a[5] * t;
    y.z = b[9] * s + a[9] * t;
    z.x = x.y * y.z - x.z * y.y;
    z.y = x.z * y.x - x.x * y.z;
    z.z = x.x * y.y - x.y * y.x;
    y.x = z.y * x.z - z.z * x.y;
    y.y = z.z * x.x - z.x * x.z;
    y.z = z.x * x.y - z.y * x.x;
    len = (float)sqrt(y.x * y.x + y.y * y.y + y.z * y.z);
    if (len > 0.01f)
    {
        float inv = 1.0f / len;
        out[1] = y.x * inv;
        out[5] = y.y * inv;
        out[9] = y.z * inv;
    }
    len = (float)sqrt(z.x * z.x + z.y * z.y + z.z * z.z);
    if (len > 0.01f)
    {
        float inv = 1.0f / len;
        out[2] = z.x * inv;
        out[6] = z.y * inv;
        out[10] = z.z * inv;
    }
}

// NONMATCHING: follows FUN_519970: t is passed in xmm7 instead of xmm4
void FUN_519dd0(Vec3_m3ge *a, Vec3_m3ge *b, float t)
{
    Mat_m3ge m[3];
    FUN_409f30();
    FUN_40a470(a->x, a->y, a->z);
    FUN_40a0d0(m[0].m);
    FUN_409f30();
    FUN_40a470(b->x, b->y, b->z);
    FUN_40a0d0(m[1].m);
    FUN_40a010();
    FUN_40a010();
    FUN_519970(m[2].m, m[0].m, m[1].m, t);
    FUN_519ce0(&a->x, m[2].m);
}

static inline float Lerp1_m3ge(float a, float b, float t)
{
    return (a - b) * t + b;
}

static inline void Lerp_m3ge(Vec3_m3ge *v, const Vec3_m3ge *to)
{
    v->x = (v->x - to->x) * g_85b2bc + to->x;
    v->y = (v->y - to->y) * g_85b2bc + to->y;
    v->z = (v->z - to->z) * g_85b2bc + to->z;
}

// NONMATCHING: the space==e0 path (extra y lerp) is merged into the common lerp tail; the EXE keeps it separate, forwarding the new y and keeping both y stores
void FUN_51a3a0(Node_m3ge *n, int mode)
{
    switch (mode)
    {
    case 1:
        if (n->space == g_85b2e0)
        {
            n->pos.y = Lerp1_m3ge(n->pos.y, n->pos_out.y, g_85b2bc);
            Lerp_m3ge(&n->pos, &n->pos_out);
        }
        else
            Lerp_m3ge(&n->pos, &n->pos_out);
        break;
    case 2:
        FUN_519dd0(&n->rot, &n->rot_out, g_85b2bc);
        break;
    case 4:
        Lerp_m3ge(&n->scale, &n->scale_out);
        break;
    case 8:
        Lerp_m3ge(&n->ofs, &n->ofs_out);
        break;
    }
}

static __forceinline void ApplyScale_m3ge(Node_m3ge *n)
{
    if (fabs(1.0f - n->scale.x) > 0.01f || fabs(1.0f - n->scale.y) > 0.01f || fabs(1.0f - n->scale.z) > 0.01f)
        FUN_40a360(n->scale.x, n->scale.y, n->scale.z);
}

void FUN_51a5f0(Node_m3ge *n, int time)
{
    FUN_519920(&n->ch[0], &n->pos, time);
    FUN_519920(&n->ch[1], &n->rot, time);
    FUN_519920(&n->ch[2], &n->scale, time);
    if (g_85b2e8 & 2)
    {
        FUN_51a3a0(n, 1);
        FUN_519dd0(&n->rot, &n->rot_out, g_85b2bc);
        Lerp_m3ge(&n->scale, &n->scale_out);
    }
    FUN_40a2d0(&n->pos);
    if (n->billboard)
        FUN_40a0a0();
    FUN_40a470(n->rot.x, n->rot.y, n->rot.z);
    ApplyScale_m3ge(n);
}

KEEP_FUNCTION(FUN_51a5f0)

static __forceinline bool Idle_m3ge(Node_m3ge *n)
{
    return n->ch[0].trk[0].count == 0 && n->ch[0].trk[1].count == 0 && n->ch[0].trk[2].count == 0;
}

static __forceinline void TrackPos_m3ge(Node_m3ge *n)
{
    Track_m3ge *t = n->ch[0].trk;
    n->pos.x = t[0].value;
    n->pos.y = t[1].value;
    n->pos.z = t[2].value;
    FUN_40a2d0(&n->pos);
}

static __forceinline void TrackScale_m3ge(Node_m3ge *n, int time)
{
    FUN_519920(&n->ch[2], &n->scale, time);
    if (g_85b2e8 & 2)
        Lerp_m3ge(&n->scale, &n->scale_out);
    ApplyScale_m3ge(n);
}

static __forceinline void Target_m3ge(Node_m3ge *c, Vec3_m3ge *target, int flags)
{
    if (flags & 1)
    {
        Vec3_m3ge v;
        FUN_40a7d0(&v, target);
        c->ofs.x = v.x;
        c->ofs.y = v.y;
        c->ofs.z = v.z;
        if (g_85b2e8 & 2)
            Lerp_m3ge(&c->ofs, &c->ofs_out);
        target->x = c->ofs.x;
        target->y = c->ofs.y;
        target->z = c->ofs.z;
        FUN_409ef0();
        FUN_40a240();
        FUN_40a7d0(target, target);
        FUN_40a010();
    }
    else
    {
        c->ofs.x = target->x;
        c->ofs.y = target->y;
        c->ofs.z = target->z;
        FUN_409f30();
        FUN_40a7d0(target, target);
        FUN_40a010();
        if (g_85b2e8 & 2)
            Lerp_m3ge(&c->ofs, &c->ofs_out);
        target->x = c->ofs.x;
        target->y = c->ofs.y;
        target->z = c->ofs.z;
        FUN_409ef0();
        FUN_40a240();
        FUN_40a7d0(target, target);
        FUN_40a010();
    }
}

void FUN_519870(Vec3_m3ge *v)
{
    float x = v->x;
    float y = v->y;
    float z = v->z;
    float sum = y * y + x * x;
    float inv = (float)(1.0f / sqrt(sum));
    FUN_40aa50(inv * y, inv * x);
    float r = inv * sum;
    float inv2 = (float)(1.0f / sqrt(z * z + sum));
    FUN_40a9b0(0.0f - inv2 * z, r * inv2);
}

// NONMATCHING: the second law-of-cosines block computes 1 - kind late; the EXE hoists the movsx/sub to the top of the block
void FUN_51a770(Node_m3ge *n, int time, int flags)
{
    float cs;
    float sn;
    float dist = 0.0f;
    Vec3_m3ge target;
    Mat_m3ge m;
    switch (n->kind)
    {
    case 1:
    {
        Node_m3ge *a = n->child[0];
        Node_m3ge *c = a->child[0];
        if (Idle_m3ge(c))
            FUN_51a5f0(a, time);
        else
        {
            TrackPos_m3ge(a);
            FUN_519920(&c->ch[0], &target, time);
            Target_m3ge(c, &target, flags);
            FUN_409f30();
            FUN_519870(&target);
            FUN_40a010();
            FUN_519870(&target);
            TrackScale_m3ge(a, time);
        }
        FUN_40a0d0(a->mat);
        return;
    }
    case 2:
    {
        Node_m3ge *a = n->child[0];
        Node_m3ge *b = a->child[0];
        Node_m3ge *c = b->child[0];
        if (Idle_m3ge(c))
            FUN_51a5f0(a, time);
        else
        {
            TrackPos_m3ge(a);
            if (c->ikmode == 1)
            {
                target.x = c->ikpos.x;
                target.y = c->ikpos.y;
                target.z = c->ikpos.z;
                c->ikmode = 0;
            }
            else if (c->ikmode == 2)
            {
                FUN_519920(&c->ch[0], &target, time);
                if (target.y >= c->ikpos.y)
                    target.y = c->ikpos.y;
            }
            else
                FUN_519920(&c->ch[0], &target, time);
            c->ikmode = 0;
            Target_m3ge(c, &target, flags);
            dist = (float)sqrt(target.x * target.x + target.y * target.y + target.z * target.z);
            FUN_409f30();
            FUN_519870(&target);
            float l1 = b->ch[0].trk[0].value;
            float l2 = c->ch[0].trk[0].value;
            int side = b->kind;
            cs = (l1 * l1 + dist * dist - l2 * l2) / (l1 * dist * 2.0f);
            if (cs > 1.0f)
                cs = 1.0f;
            else if (cs < -1.0f)
                cs = -1.0f;
            sn = (float)(side == 0 ? -sqrt(1.0f - cs * cs) : sqrt(1.0f - cs * cs));
            FUN_40aa50(sn, cs);
            FUN_40a0d0(m.m);
            FUN_40a010();
            FUN_40a220(&m);
            TrackScale_m3ge(a, time);
        }
        FUN_40a0d0(a->mat);
        if (Idle_m3ge(c))
            FUN_51a5f0(b, time);
        else
        {
            TrackPos_m3ge(b);
            FUN_409f30();
            float l2 = c->ch[0].trk[0].value;
            float l1 = b->ch[0].trk[0].value;
            int side = b->kind;
            cs = (l1 * l1 + l2 * l2 - dist * dist) / (l1 * l2 * 2.0f);
            if (cs > 1.0f)
                cs = 1.0f;
            else if (cs < -1.0f)
                cs = -1.0f;
            sn = (float)(1 - side == 0 ? -sqrt(1.0f - cs * cs) : sqrt(1.0f - cs * cs));
            FUN_40a010();
            FUN_40aa50(sn, 0.0f - cs);
            TrackScale_m3ge(b, time);
        }
        FUN_40a0d0(b->mat);
        return;
    }
    }
}

void FUN_51b420(Node_m3ge *n, int time, int flags)
{
    FUN_409ef0();
    switch (n->type)
    {
    case 0:
    case 1:
        FUN_51a5f0(n, time);
        break;
    case 2:
        FUN_51a5f0(n, time);
        FUN_409ef0();
        FUN_51a770(n, time, flags);
        FUN_40a010();
        break;
    case 3:
        FUN_40a170(n->mat);
        break;
    case 4:
        TrackPos_m3ge(n);
        if (n->billboard)
            FUN_40a0a0();
        FUN_519920(&n->ch[1], &n->rot, time);
        if (g_85b2e8 & 2)
            FUN_519dd0(&n->rot, &n->rot_out, g_85b2bc);
        FUN_40a470(n->rot.x, n->rot.y, n->rot.z);
        TrackScale_m3ge(n, time);
        break;
    }
    FUN_40a0d0(n->mat);
    for (int i = 0; i < n->nchild; i++)
        FUN_51b420(n->child[i], time, flags);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_51b420)
