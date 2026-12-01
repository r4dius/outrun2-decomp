// Course polygon lookups: height on a road triangle, nearest polygon search
// and the recent-polygon ring.
#include "matching.h"

struct Vec3_43cc90
{
    float x;
    float y;
    float z;
};

struct Tri_43cc90
{
    Vec3_43cc90 a;
    Vec3_43cc90 b;
    Vec3_43cc90 c;
};

struct Quad_43de80
{
    Vec3_43cc90 v[4];
};

void FUN_40ef70(Vec3_43cc90 *v, const Vec3_43cc90 *s);
void FUN_40eff0(Vec3_43cc90 *out, const Vec3_43cc90 *a, const Vec3_43cc90 *b);

extern int g_780240;
extern int g_7801a8_ring[16];
extern int g_78023c;

void FUN_43cbc0(int v)
{
    int n = 0;
    g_780240 = (g_780240 + 1) & 0xf;
    g_7801a8_ring[g_780240] = v;
    for (int i = 0; i < 15; i++)
    {
        if (g_7801a8_ring[i])
            n++;
    }
    g_78023c = n >= 8;
}

// NONMATCHING: plane height: register order of the final dot product differs (EXE n.z*dz in xmm2 first, result built in xmm0)
float FUN_43cc90(Tri_43cc90 *t, float x, float z)
{
    Vec3_43cc90 a = t->a;
    Vec3_43cc90 b = t->b;
    Vec3_43cc90 c = t->c;
    Vec3_43cc90 n;
    FUN_40ef70(&b, &a);
    FUN_40ef70(&c, &a);
    FUN_40eff0(&n, &b, &c);
    return a.y - ((z - a.z) * n.z + (x - a.x) * n.x) / n.y;
}

static inline float side_43de80(const Vec3_43cc90 *a, const Vec3_43cc90 *b, float x, float z)
{
    return (b->x - a->x) * (z - a->z) - (b->z - a->z) * (x - a->x);
}

// NONMATCHING: EXE evaluates (v2.x-v0.x) before (z-v0.z) whatever the operand order, and keeps two add esp after the call
float FUN_43de80(Quad_43de80 *q, float x, float z)
{
    Tri_43cc90 *t = (Tri_43cc90 *)q;
    Quad_43de80 other;
    if (!((q->v[2].x - q->v[0].x) * (z - q->v[0].z) - (x - q->v[0].x) * (q->v[2].z - q->v[0].z) >= 0.0f))
    {
        other.v[0] = q->v[0];
        other.v[1] = q->v[2];
        other.v[2] = q->v[3];
        t = (Tri_43cc90 *)&other;
    }
    return FUN_43cc90(t, x, z);
}

struct Quad_43e7e0
{
    Vec3_43cc90 v[4];
    char pad30[0xc];
    unsigned short flags;
    short pad3e;
};
struct Plane_43e7e0
{
    char b[0x30];
};
extern Quad_43e7e0 *g_780110[];
extern unsigned short *g_7801f8[];
extern Plane_43e7e0 *g_780120[];
extern const float g_59943c;
int FUN_43df20(int *out, int poly, int kind);
int FUN_43e0d0(int *out, int poly, int kind);
int FUN_43e250(int *out, int poly, int kind);
int FUN_43e300(int *out, int poly, int kind);
float FUN_449390(float x);

extern const float g_599434;
extern const double g_628090;
extern const float g_599430;
extern const float g_59942c;
extern const float g_599428;
extern const float g_599424;
extern const float g_62806c;
float FUN_449380(float x);
float FUN_4953f0(Vec3_43cc90 *pt, float u, float v, Quad_43e7e0 *q, Plane_43e7e0 *p, Quad_43e7e0 *b, Quad_43e7e0 *a, Quad_43e7e0 *c, Quad_43e7e0 *d);

// NONMATCHING: first draft; q arrives in esi in the EXE
float FUN_43cd50(Quad_43e7e0 *q, float x, float z, Plane_43e7e0 *p, Quad_43e7e0 *nb, Quad_43e7e0 *na, Quad_43e7e0 *nc, Quad_43e7e0 *nd)
{
    float cbx = q->v[2].x - q->v[1].x;
    float cbz = q->v[2].z - q->v[1].z;
    float dax = q->v[3].x - q->v[0].x;
    float daz = q->v[3].z - q->v[0].z;
    float v = 0.5f;
    float u = 0.5f;
    float ex = q->v[0].x - x;
    float ez = q->v[0].z - z;
    float fx = q->v[1].x - x;
    float fz = q->v[1].z - z;
    float qa = cbx * daz - cbz * dax;
    float qc = fx * ez - fz * ex;
    float qb = ez * cbx + fx * daz - (ex * cbz + fz * dax);
    float t;
    if (FUN_449390(qa) > g_599434)
    {
        float a2 = qa * 2.0f;
        float sq = FUN_449380(qb * qb - qc * 2.0f * a2);
        if (qb > g_628090)
            t = (0.0f - qb - sq) / a2;
        else
            t = (sq - qb) / a2;
        float t2 = qc / (t * qa);
        if (FUN_449390(t - 0.5f) >= FUN_449390(t2 - 0.5f))
            t = t2;
        if (g_599430 > t || t > g_59942c)
            goto done;
        if (0.0f > t)
            t = 0.0f;
        else if (t > g_62806c)
            t = g_62806c;
    }
    else
    {
        if (qb == 0.0f)
            goto done;
        t = 0.0f - qc / qb;
        if (g_599428 >= t || t >= g_599424)
            goto done;
        if (0.0f > t)
            t = 0.0f;
        else if (t > g_62806c)
            t = g_62806c;
    }
    {
        float bax = q->v[1].x - q->v[0].x;
        float baz = q->v[1].z - q->v[0].z;
        float px = (q->v[2].x - q->v[3].x - bax) * t + bax;
        float pz = (q->v[2].z - q->v[3].z - baz) * t + baz;
        float s;
        if (FUN_449390(pz) < FUN_449390(px))
        {
            s = 0.0f - (t * dax + ex);
            if (s != 0.0f)
                s /= px;
        }
        else
        {
            s = 0.0f - (t * daz + ez);
            if (s != 0.0f)
                s /= pz;
        }
        if (0.0f > s)
            s = 0.0f;
        else if (s > g_62806c)
            s = g_62806c;
        v = s;
        u = t;
    }
done:
    Vec3_43cc90 pt;
    pt.x = x;
    pt.y = 0.0f;
    pt.z = z;
    return FUN_4953f0(&pt, v, u, q, p, nb, na, nc, nd);
}

// NONMATCHING: float register allocation of the edge tests and the neighbour block differs
void FUN_43e7e0(unsigned short id, int mode, float x, float *height, float z, int *outIdx, short *outFlags, int kind)
{
    float best = g_59943c;
    int bestIdx = -1;
    int bestFlags = 0;
    unsigned short *list = &g_7801f8[kind][id];
    int n = *list++;
    if (n > 0)
    {
        do
        {
            int poly = *list++;
            Quad_43e7e0 *q = &g_780110[kind][poly];
            int flags = q->flags;
            float x0 = q->v[0].x;
            float z0 = q->v[0].z;
            float x1 = q->v[1].x;
            float z1 = q->v[1].z;
            if ((z1 - z0) * (x - x0) > (x1 - x0) * (z - z0))
                continue;
            float x2 = q->v[2].x;
            float z2 = q->v[2].z;
            if ((z2 - z1) * (x - x1) > (x2 - x1) * (z - z1))
                continue;
            if (flags & 1)
            {
                if ((z0 - z2) * (x - x2) > (x0 - x2) * (z - z2))
                    continue;
            }
            else
            {
                float x3 = q->v[3].x;
                float z3 = q->v[3].z;
                if ((z3 - z2) * (x - x2) > (x3 - x2) * (z - z2))
                    continue;
                if ((z0 - z3) * (x - x3) > (x0 - x3) * (z - z3))
                    continue;
            }
            float h;
            if (mode == 0x100)
            {
                if (flags & 2)
                    h = FUN_43de80((Quad_43de80 *)q, x, z);
                else
                    h = FUN_43cc90((Tri_43cc90 *)q, x, z);
            }
            else if (mode == 0x400)
            {
                int n1, n2, n3, n4;
                Quad_43e7e0 *p1 = FUN_43df20(&n1, poly, kind) ? &g_780110[kind][n1] : 0;
                Quad_43e7e0 *p2 = FUN_43e0d0(&n2, poly, kind) ? &g_780110[kind][n2] : 0;
                Quad_43e7e0 *p3 = FUN_43e250(&n3, poly, kind) ? &g_780110[kind][n3] : 0;
                Quad_43e7e0 *p4 = FUN_43e300(&n4, poly, kind) ? &g_780110[kind][n4] : 0;
                h = FUN_43cd50(q, x, z, &g_780120[kind][poly], p2, p1, p3, p4);
            }
            else
                h = q->v[0].y;
            if (flags & 4)
            {
                best = h;
                bestIdx = poly;
                bestFlags = flags;
                break;
            }
            if (FUN_449390(best - *height) > FUN_449390(h - *height))
            {
                best = h;
                bestIdx = poly;
                bestFlags = flags;
            }
        } while (--n > 0);
    }
    *height = best;
    *outIdx = bestIdx;
    *outFlags = (short)bestFlags;
}

struct Vec3_40f480
{
    float x;
    float y;
    float z;
};
struct D3DXVECTOR3
{
    float x, y, z;
};
int FUN_450380(int);
int FUN_44c940(int);
int FUN_451350(int);
void FUN_409ef0();
int FUN_44bec0();
int FUN_44bea0();
void FUN_40a170(void *);
void FUN_40a840(Vec3_40f480 *out, const Vec3_40f480 *v);
int FUN_43cb40(float a, float b);
void FUN_43e7e0(unsigned short id, int mode, float x, float *height, float z, int *outIdx, short *outFlags, int kind);
void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);
void FUN_40a010();
extern short *g_7801e8[];
extern char *g_780100[];
extern const float g_599440;
extern int g_78023c;

static __forceinline bool probe_43eb60(int kind, int a, Vec3_40f480 *pos, Vec3_40f480 *v, int *idx, short *id)
{
    if (!g_7801e8[kind])
        return false;
    FUN_40a170((void *)(kind ? FUN_44bec0() : FUN_44bea0()));
    FUN_40a840(v, pos);
    *id = g_7801e8[kind][FUN_43cb40(v->x, v->z)];
    short flags;
    FUN_43e7e0(*id, a, v->x, &v->y, v->z, idx, &flags, kind);
    return *idx >= 0 && *id;
}

static __forceinline bool probe_43eb60b(int kind, bool alt, int a, Vec3_40f480 *pos, Vec3_40f480 *v, int *idx, short *id)
{
    if (!g_7801e8[kind])
        return false;
    FUN_40a170((void *)(alt ? FUN_44bec0() : FUN_44bea0()));
    FUN_40a840(v, pos);
    *id = g_7801e8[kind][FUN_43cb40(v->x, v->z)];
    short flags;
    FUN_43e7e0(*id, a, v->x, &v->y, v->z, idx, &flags, kind);
    return *idx >= 0 && *id;
}

static __forceinline int found_43eb60(int kind, int idx, Vec3_40f480 *v, Vec3_40f480 *pos, int *outIdx, int *outIdx2, int *outMask, bool ring = true)
{
    if (ring)
        FUN_43cbc0(kind);
    int mask = 1 << g_780100[kind][idx];
    if (outIdx)
        *outIdx = idx;
    if (outMask)
        *outMask = mask;
    if (outIdx2 && (mask & 0xf00002))
        *outIdx2 = idx;
    D3DXVECTOR3 r;
    FUN_40a7d0(&r, (D3DXVECTOR3 *)v);
    pos->y = r.y;
    FUN_40a010();
    return kind;
}

static __forceinline int none_43eb60(int kind, Vec3_40f480 *pos, int *outIdx, int *outMask)
{
    pos->y = g_599440;
    FUN_40a010();
    if (outIdx)
        *outIdx = -1;
    if (outMask)
        *outMask = 1;
    return kind;
}

// NONMATCHING: 43e7e0 receives id in eax in the EXE (same probe as 43eb60)
int FUN_43ed20(int kind, int a, Vec3_40f480 *pos, int *outIdx, int *outIdx2, int *outMask)
{
    FUN_409ef0();
    Vec3_40f480 v;
    int idx;
    short id;
    if (probe_43eb60(kind, a, pos, &v, &idx, &id))
        goto found;
    kind = kind == 0;
    if (!probe_43eb60(kind, a, pos, &v, &idx, &id))
        return none_43eb60(kind, pos, outIdx, outMask);
found:
    return found_43eb60(kind, idx, &v, pos, outIdx, outIdx2, outMask, false);
}
KEEP_FUNCTION(FUN_43ed20)

// NONMATCHING: 43e7e0 receives id in eax in the EXE; v stays at esp+0x18 while our frame differs
int FUN_43eb60(int a, Vec3_40f480 *pos, int *outIdx, int *outIdx2, int *outMask)
{
    int kind = g_78023c;
    FUN_409ef0();
    Vec3_40f480 v;
    int idx;
    short id;
    if (probe_43eb60(kind, a, pos, &v, &idx, &id))
        goto found;
    kind = kind == 0;
    if (!probe_43eb60(kind, a, pos, &v, &idx, &id))
        return none_43eb60(kind, pos, outIdx, outMask);
found:
    return found_43eb60(kind, idx, &v, pos, outIdx, outIdx2, outMask);
}
KEEP_FUNCTION(FUN_43eb60)

// NONMATCHING: same as 43eb60 (shared probe; 43e7e0 id in eax)
int FUN_43f110(int a0, int a1, Vec3_40f480 *pos, int *outIdx, int *outIdx2, int *outMask)
{
    int mode = FUN_451350(FUN_44c940(FUN_450380(8)));
    if (mode == 2)
        return FUN_43eb60(a1, pos, outIdx, outIdx2, outMask);
    int kind = mode == 1 ? 3 : 2;
    FUN_409ef0();
    Vec3_40f480 v;
    int idx;
    short id;
    if (probe_43eb60b(kind, true, a1, pos, &v, &idx, &id))
        goto found;
    kind = 0;
    if (!probe_43eb60b(kind, false, a1, pos, &v, &idx, &id))
        return none_43eb60(kind, pos, outIdx, outMask);
found:
    return found_43eb60(kind, idx, &v, pos, outIdx, outIdx2, outMask);
}
KEEP_FUNCTION(FUN_43f110)

struct Car_43eee0
{
    char pad0[0x5c];
    int f5c;
};
extern Car_43eee0 *g_799d18_cr;
extern int g_780258;
bool FUN_4957f0();
char FUN_48b310();
bool FUN_495490();

// NONMATCHING: same probe as 43eb60 (43e7e0 id in eax in the EXE)
int FUN_43eee0(int a0, int a1, Vec3_40f480 *pos, int *outIdx, int *outIdx2, int *outMask)
{
    int flag = g_78023c;
    int mode = FUN_451350(FUN_44c940(FUN_450380(8)));
    if (g_780258 == 4)
        flag = g_799d18_cr->f5c;
    if (!flag || mode == 2 ||
        (g_780258 != 3 && g_780258 != 4 && !FUN_4957f0() && !FUN_48b310() && !FUN_495490()))
        return FUN_43eb60(a1, pos, outIdx, outIdx2, outMask);
    int kind = mode == 1 ? 3 : 2;
    FUN_409ef0();
    Vec3_40f480 v;
    int idx;
    short id;
    if (probe_43eb60b(kind, true, a1, pos, &v, &idx, &id))
        goto found;
    kind = 0;
    if (!probe_43eb60b(kind, false, a1, pos, &v, &idx, &id))
        return none_43eb60(kind, pos, outIdx, outMask);
found:
    return found_43eb60(kind, idx, &v, pos, outIdx, outIdx2, outMask);
}
KEEP_FUNCTION(FUN_43eee0)
