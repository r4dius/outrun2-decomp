// Game functions of the m7 share (twentieth batch).
#include "matching.h"

struct Vec3_m7t
{
    float x, y, z;
};

void FUN_409f90(void *);
void FUN_40a010();

// ---------------------------------------------------------------- 517a40

struct Body_517a40
{
    char pad[0x10];
    char matrix[0xcc];
    float lift;
};

struct Pts_517a40
{
    int count;
    Vec3_m7t in[26];
    Vec3_m7t out[26];
};

void FUN_40a8a0(Vec3_m7t *, const Vec3_m7t *);
float FUN_40efd0(const Vec3_m7t *, const Vec3_m7t *);

// NONMATCHING: 0.995: EXE stores the contact index after computing total + w; our build hoists the index store above the float add (store order variants do not move it)
int FUN_517a40(Body_517a40 *b, const Vec3_m7t *at, Pts_517a40 *p, unsigned int mask, Vec3_m7t *out)
{
    float total;
    float w;
    Vec3_m7t d;
    Vec3_m7t lp;
    struct
    {
        float wt[26];
        int idx[26];
    } c;
    FUN_409f90(b->matrix);
    FUN_40a8a0(&lp, at);
    FUN_40a010();
    total = 0.0f;
    int n = 0;
    mask <<= 1;
    for (int i = 0; i < p->count; i++)
    {
        mask >>= 1;
        if (mask & 1)
        {
            d = p->in[i];
            d.y = d.y + b->lift;
            w = FUN_40efd0(&lp, &d);
            if (-0.001f > w)
            {
                total += w;
                c.idx[n] = i;
                c.wt[n] = w;
                n++;
            }
        }
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if (n == 0)
        return 0;
    for (int k = 0; k < n; k++)
    {
        int j = c.idx[k];
        float f = c.wt[k];
        out->x += p->out[j].x * f;
        out->y += p->out[j].y * f;
        out->z += p->out[j].z * f;
    }
    float inv = 1.0f / total;
    out->x *= inv;
    out->y *= inv;
    out->z *= inv;
    return 1;
}
KEEP_FUNCTION(FUN_517a40)
