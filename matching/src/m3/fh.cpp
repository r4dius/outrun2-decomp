// Game functions of the m3 share (batch fh).
#include "matching.h"

struct Vec3_m3fh
{
    float x, y, z;

    Vec3_m3fh() {}
    Vec3_m3fh(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    Vec3_m3fh &operator+=(const Vec3_m3fh &v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    Vec3_m3fh operator+(Vec3_m3fh v) const
    {
        return Vec3_m3fh(x + v.x, y + v.y, z + v.z);
    }
    Vec3_m3fh operator*(float f) const
    {
        return Vec3_m3fh(x * f, y * f, z * f);
    }
    Vec3_m3fh operator/(float f) const
    {
        float inv = 1.0f / f;
        return Vec3_m3fh(x * inv, y * inv, z * inv);
    }
    friend Vec3_m3fh operator*(float f, const Vec3_m3fh &v)
    {
        return Vec3_m3fh(f * v.x, f * v.y, f * v.z);
    }
};

struct Body_m3fh
{
    int active;
    char pad4[0xc];
    float mat[12];
    Vec3_m3fh pos;
    char pad4c[4];
    Vec3_m3fh angVel;
    Vec3_m3fh vel;
    Vec3_m3fh torque;
    Vec3_m3fh force;
    Vec3_m3fh angMom;
    Vec3_m3fh mom;
    float mass;
    float forceScale;
    Vec3_m3fh inertia;
    Vec3_m3fh invInertia;
    char padb8[8];
    Vec3_m3fh impulse;
    Vec3_m3fh angImpulse;
};

extern float g_7162c4;

float FUN_40f0e0(const Vec3_m3fh *);
void FUN_409f90(void *);
void FUN_40a550(const Vec3_m3fh *, float);
void FUN_40a0d0(void *);
void FUN_40a010();

// NONMATCHING: rigid-body integrator: the EXE keeps g_7162c4 in a register as the left operand of each scale, re-reads forceScale per component and copies both impulse vectors whole before use
void FUN_517410(Body_m3fh *b, float dt)
{
    if (!b->active)
        return;
    float sdt = dt;
    if (dt > 1.25f)
        sdt = 1.25f;
    float s = b->forceScale;
    float fx = b->force.x * s;
    float fy = b->force.y * s;
    float fz = b->force.z * s;
    Vec3_m3fh imp = b->impulse;
    b->vel.x += g_7162c4 * (fx + imp.x);
    b->vel.y += g_7162c4 * (fy + imp.y);
    b->vel.z += g_7162c4 * (fz + imp.z);
    float tx = b->invInertia.x * b->torque.x;
    float ty = b->invInertia.y * b->torque.y;
    float tz = b->invInertia.z * b->torque.z;
    b->pos.x += b->vel.x * g_7162c4 * dt;
    b->pos.y += b->vel.y * g_7162c4 * dt;
    b->pos.z += b->vel.z * g_7162c4 * dt;
    b->mom.x = b->vel.x * b->mass;
    b->mom.y = b->vel.y * b->mass;
    b->mom.z = b->vel.z * b->mass;
    Vec3_m3fh aimp = b->angImpulse;
    b->angVel.x += g_7162c4 * (tx + aimp.x);
    b->angVel.y += g_7162c4 * (ty + aimp.y);
    b->angVel.z += g_7162c4 * (tz + aimp.z);
    float len = FUN_40f0e0(&b->angVel);
    if (len > 9.99999993922529e-09f)
    {
        Vec3_m3fh axis = b->angVel / len;
        FUN_409f90(b->mat);
        FUN_40a550(&axis, g_7162c4 * len * sdt);
        FUN_40a0d0(b->mat);
        FUN_40a010();
    }
    b->angMom = Vec3_m3fh(b->inertia.x * b->angVel.x, b->inertia.y * b->angVel.y, b->inertia.z * b->angVel.z);
    b->torque = b->force = b->angImpulse = b->impulse = Vec3_m3fh(0.0f, 0.0f, 0.0f);
}
KEEP_FUNCTION(FUN_517410)
