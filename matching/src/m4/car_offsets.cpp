#include "matching.h"

struct D3DXVECTOR3 { float x, y, z; };

float FUN_449370(float x);
float FUN_449360(float x);
void FUN_409f30();
void FUN_40a010();
void FUN_40a2d0(void *);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);

struct Model_46bc30
{
    char pad0[0x4c];
    D3DXVECTOR3 pos;
    float angle;
    float radius;
};
extern Model_46bc30 *g_5b2f68[];
extern float g_64d19c;

struct Car_46bc30
{
    char pad0[0x11];
    signed char model;
};

void FUN_46bc30(Car_46bc30 *c, float angle, D3DXVECTOR3 *a, D3DXVECTOR3 *b)
{
    Model_46bc30 *m = g_5b2f68[c->model];
    float r = g_64d19c + m->radius;
    a->x = FUN_449370(0.31415927f) * r;
    a->y = FUN_449360(0.31415927f) * r;
    a->z = 0.0f;
    b->x = FUN_449370(2.8274336f) * r;
    b->y = FUN_449360(2.8274336f) * r;
    b->z = 0.0f;
    FUN_409f30();
    D3DXVECTOR3 p = m->pos;
    p.z = p.z + 0.05f;
    FUN_40a2d0(&p);
    FUN_40a3e0(m->angle);
    FUN_40a440(angle);
    FUN_40a7d0(a, a);
    FUN_40a7d0(b, b);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_46bc30)
