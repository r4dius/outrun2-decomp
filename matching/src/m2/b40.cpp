#include "matching.h"

struct Pt_449c40
{
    float x;
    float y;
};

struct Seg_449c40
{
    Pt_449c40 a;
    Pt_449c40 b;
};

int FUN_449c40(const Seg_449c40 *seg, const Pt_449c40 *pt)
{
    Pt_449c40 v[3];
    v[2] = *pt;
    v[0] = seg->a;
    v[1] = seg->b;
    float d = (v[0].y - v[1].y) * v[2].x + ((v[2].y - v[0].y) * v[1].x + (v[1].y - v[2].y) * v[0].x);
    if (d > 0.0f)
        return 1;
    if (0.0f > d)
        return -1;
    return 0;
}

int FUN_449cd0(const Seg_449c40 *seg, const Pt_449c40 *p, const Pt_449c40 *q)
{
    return FUN_449c40(seg, p) * FUN_449c40(seg, q) <= 0;
}

int FUN_449d00(const Seg_449c40 *s, const Seg_449c40 *t)
{
    float lo = s->b.x > s->a.x ? s->a.x : s->b.x;
    float hi = t->a.x > t->b.x ? t->a.x : t->b.x;
    if (lo > hi)
        goto fail;
    lo = s->b.y > s->a.y ? s->a.y : s->b.y;
    hi = t->a.y > t->b.y ? t->a.y : t->b.y;
    if (lo > hi)
        goto fail;
    lo = t->b.x > t->a.x ? t->a.x : t->b.x;
    hi = s->a.x > s->b.x ? s->a.x : s->b.x;
    if (lo > hi)
        goto fail;
    lo = t->b.y > t->a.y ? t->a.y : t->b.y;
    hi = s->a.y > s->b.y ? s->a.y : s->b.y;
    if (lo > hi)
        goto fail;
    if (!FUN_449cd0(s, &t->a, &t->b))
        goto fail;
    if (FUN_449cd0(t, &s->a, &s->b))
        return 1;
fail:
    return 0;
}

KEEP_FUNCTION(FUN_449d00)
