// Ghost record interpolation helper (called by 480220 in game_c.cpp).
#include "matching.h"

struct Vec3_40f480;
struct Pos_469ff0
{
    float x, y, z;
};
extern const float g_62806c;
float FUN_40f140(const Vec3_40f480 *a, const Vec3_40f480 *b);

// Quadratic Bezier from cur to next; the control point leans along next - prev (midpoint when
// prev and cur coincide). EXE: cur in esi, next in edi, prev in ebx.
// NONMATCHING: LTCG gives the three points other registers than the EXE (esi/edi/ebx) (0.51)
void FUN_47ef90(float t, Pos_469ff0 *out, const Pos_469ff0 *cur, const Pos_469ff0 *next, const Pos_469ff0 *prev)
{
    float mx, my, mz;
    if (FUN_40f140((const Vec3_40f480 *)prev, (const Vec3_40f480 *)cur) > 0.0001f)
    {
        mx = ((cur->x - prev->x + next->x) - cur->x) * 0.25f + cur->x;
        my = ((cur->y - prev->y + next->y) - cur->y) * 0.25f + cur->y;
        mz = ((cur->z - prev->z + next->z) - cur->z) * 0.25f + cur->z;
    }
    else
    {
        mx = (cur->x + next->x) * 0.5f;
        my = (cur->y + next->y) * 0.5f;
        mz = (next->z + cur->z) * 0.5f;
    }
    float u = g_62806c - t;
    out->x = (cur->x * u + mx * t * 2.0f) * u + next->x * t * t;
    out->y = (u * cur->y + my * t * 2.0f) * u + t * t * next->y;
    out->z = (u * cur->z + mz * t * 2.0f) * u + next->z * t * t;
}

