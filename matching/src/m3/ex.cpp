// Game functions of the m3 share (batch ex).
#include "matching.h"

struct Fit_m3ex
{
    float a;
    float b;
    float c;
    float v0;
    int t0;
    int count;
    float v2;
    float v1;
    int t2;
    int t1;
};

// NONMATCHING: cubic fit through the last three samples: same arithmetic, but register and spill allocation differ (the EXE uses a 0x30 frame and reuses the argument slots for x0 and x1^3)
void FUN_4f6290(Fit_m3ex *f, float v, int t)
{
    if (f->count)
    {
        float x2 = (float)(f->t2 - t);
        float x1 = (float)(f->t1 - t);
        float x0 = (float)(f->t0 - t);
        float x1_2 = x1 * x1;
        float x1_3 = x1_2 * x1;
        float x0_2 = x0 * x0;
        float x0_3 = x0_2 * x0;
        float y2 = f->v2 - v;
        float y1 = f->v1 - v;
        float y0 = f->v0 - v;
        float x2_2 = x2 * x2;
        float x2_3 = x2_2 * x2;
        float det = x1_3 * x2_2 * x0 - x1_2 * x2_3 * x0 + x0_3 * x1_2 * x2 + x0_2 * x2_3 * x1 - x0_3 * x2_2 * x1 - x0_2 * x1_3 * x2;
        float inv = 1.0f / det;
        f->a = ((x0_2 * y2 - x2_2 * y0) * x1 - x1_2 * x0 * y2 + x1_2 * x2 * y0 + x2_2 * x0 * y1 - x0_2 * x2 * y1) * inv;
        f->b = ((x1 * y0 - x0 * y1) * x2_3 + x0_3 * x2 * y1 + x1_3 * x0 * y2 - x0_3 * x1 * y2 - x1_3 * x2 * y0) * inv;
        f->c = (x1_3 * x2_2 * y0 - x1_2 * x2_3 * y0 + x0_3 * x1_2 * y2 - x0_3 * x2_2 * y1 + x0_2 * x2_3 * y1 - x0_2 * x1_3 * y2) * inv;
    }
    f->v2 = f->v1;
    f->v1 = f->v0;
    f->t2 = f->t1;
    f->t1 = f->t0;
    f->v0 = v;
    f->t0 = t;
    f->count++;
}
KEEP_FUNCTION(FUN_4f6290)
