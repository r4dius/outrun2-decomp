// Game functions of the m3 share (batch fk).
#include "matching.h"

struct Vec3_m3fk
{
    float x, y, z;

    Vec3_m3fk() {}
    Vec3_m3fk(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_m3fk &operator+=(const Vec3_m3fk &v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    Vec3_m3fk operator+(Vec3_m3fk v) const
    {
        return Vec3_m3fk(x + v.x, y + v.y, z + v.z);
    }
    Vec3_m3fk operator*(float f) const
    {
        return Vec3_m3fk(x * f, y * f, z * f);
    }
    Vec3_m3fk operator/(float f) const
    {
        float inv = 1.0f / f;
        return Vec3_m3fk(x * inv, y * inv, z * inv);
    }
    friend Vec3_m3fk operator*(float f, const Vec3_m3fk &v)
    {
        return Vec3_m3fk(f * v.x, f * v.y, f * v.z);
    }
};

struct Body_m3fk
{
    int active;
    char pad4[0xc];
    float mat[12];
    Vec3_m3fk pos;
    char pad4c[4];
    Vec3_m3fk angVel;
    Vec3_m3fk vel;
    Vec3_m3fk torque;
    Vec3_m3fk force;
    Vec3_m3fk angMom;
    Vec3_m3fk mom;
    float mass;
    float forceScale;
    Vec3_m3fk inertia;
    Vec3_m3fk invInertia;
    char padb8[8];
    Vec3_m3fk impulse;
    Vec3_m3fk angImpulse;
    Vec3_m3fk pivot;
};

extern float g_7162c4;

float FUN_40f0e0(const Vec3_m3fk *);
void FUN_409f90(void *);
void FUN_40a290(float, float, float);
void FUN_40a550(const Vec3_m3fk *, float);
void FUN_40a2d0(const Vec3_m3fk *);
void FUN_40a0d0(void *);
void FUN_40a010();

// NONMATCHING: same integrator shape as 517410 (no dt): the EXE loads g_7162c4 into a register as left operand and interleaves the per-component stores
void FUN_5170d0(Body_m3fk *b)
{
    if (!b->active)
        return;
    float fx = b->force.x * b->forceScale;
    float fy = b->force.y * b->forceScale;
    float fz = b->force.z * b->forceScale;
    Vec3_m3fk imp = b->impulse;
    b->vel.x += g_7162c4 * (fx + imp.x);
    b->vel.y += g_7162c4 * (fy + imp.y);
    b->vel.z += g_7162c4 * (fz + imp.z);
    b->pos.x += g_7162c4 * b->vel.x;
    b->pos.y += b->vel.y * g_7162c4;
    b->pos.z += b->vel.z * g_7162c4;
    float tx = b->invInertia.x * b->torque.x;
    float ty = b->invInertia.y * b->torque.y;
    float tz = b->invInertia.z * b->torque.z;
    b->mom.x = b->mass * b->vel.x;
    b->mom.y = b->mass * b->vel.y;
    b->mom.z = b->vel.z * b->mass;
    Vec3_m3fk aimp = b->angImpulse;
    b->angVel.x += g_7162c4 * (tx + aimp.x);
    b->angVel.y += g_7162c4 * (ty + aimp.y);
    b->angVel.z += g_7162c4 * (tz + aimp.z);
    float len = FUN_40f0e0(&b->angVel);
    if (len > 9.99999993922529e-09f)
    {
        Vec3_m3fk axis = b->angVel / len;
        FUN_409f90(b->mat);
        FUN_40a290(0.0f - b->pivot.x, 0.0f - b->pivot.y, 0.0f - b->pivot.z);
        FUN_40a550(&axis, g_7162c4 * len);
        FUN_40a2d0(&b->pivot);
        FUN_40a0d0(b->mat);
        FUN_40a010();
    }
    b->angMom = Vec3_m3fk(b->inertia.x * b->angVel.x, b->inertia.y * b->angVel.y, b->inertia.z * b->angVel.z);
    b->torque = b->force = b->angImpulse = b->impulse = Vec3_m3fk(0.0f, 0.0f, 0.0f);
}
KEEP_FUNCTION(FUN_5170d0)
