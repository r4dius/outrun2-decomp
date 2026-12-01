// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Small x87 updates.

struct Plane_41ed80
{
    int pad0;
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
};

struct Owner_41ed80
{
    char pad0[0x5c];
    Plane_41ed80 *ground;
};

struct Particle_41ed80
{
    int alive;
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    int life;
    float spin;
    char pad24[0x24];
    int frames;
};

struct Timer_41ed80
{
    char pad0[0x1c4];
    float step;
};
extern Timer_41ed80 *g_799d18_t;
extern float g_750008;
extern float g_74ffd4;

// NONMATCHING: x87 operand order of the position update and the plane test differs
void FUN_41ed80(Particle_41ed80 *p, Owner_41ed80 *o)
{
    Timer_41ed80 *t = g_799d18_t;
    p->x = p->x + p->vx;
    p->y += p->vy;
    p->z += p->vz;
    p->vx *= g_750008;
    p->vz *= g_750008;
    if ((p->x - o->ground->x) * o->ground->nx + ((p->y - o->ground->y) * o->ground->ny + (p->z - o->ground->z) * o->ground->nz) < 0.0f)
        p->x = p->y = p->z = p->life = p->alive = 0;
    p->vy -= 0.0027059994f;
    p->spin += g_74ffd4 * t->step;
    if (--p->frames <= 0)
        p->x = p->y = p->z = p->life = p->alive = 0;
}
KEEP_FUNCTION(FUN_41ed80)
