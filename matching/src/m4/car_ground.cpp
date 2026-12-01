#include "matching.h"
// Places a car on the road: probes the ground under three body points and
// derives its height, pitch and roll from them.

struct Vec3_46e4b0
{
    float x;
    float y;
    float z;
};

struct __declspec(align(16)) Matrix_46e4b0
{
    float m[4][4];
};

struct Body_46e4b0
{
    char pad0[0x3c];
    Vec3_46e4b0 front;
    char pad48[0x14];
    Vec3_46e4b0 left;
    char pad68[0x4];
    Vec3_46e4b0 right;
};

struct Model_46e4b0
{
    Body_46e4b0 ***body;
};

struct Car_46e4b0
{
    char pad0[0x11];
    signed char slot;
    char pad12[0x2];
    Vec3_46e4b0 pos;
    char pad20[0xc];
    short rotX;
    short rotY;
    short rotZ;
    char pad32[0xbfa];
    short steer;
};

Model_46e4b0 *FUN_4866c0(int slot);
void FUN_409f30();
void FUN_40a2d0(const Vec3_46e4b0 *v);
float __fastcall FUN_4493a0(int v);
void FUN_40a410(float angle);
void FUN_40a7d0(Vec3_46e4b0 *out, const Vec3_46e4b0 *v);
void FUN_43eb60_g(int mode, Vec3_46e4b0 *pos, int *segment, int a, int *hit);
void FUN_40a010();
void FUN_40efa0(Vec3_46e4b0 *out, const Vec3_46e4b0 *a, const Vec3_46e4b0 *b);
void FUN_40f180(Vec3_46e4b0 *out, const Vec3_46e4b0 *a, float s, const Vec3_46e4b0 *b, float t);
void FUN_40ef70(Vec3_46e4b0 *a, const Vec3_46e4b0 *b);
float FUN_40eeb0(Vec3_46e4b0 *v);
void FUN_40eff0(Vec3_46e4b0 *out, const Vec3_46e4b0 *a, const Vec3_46e4b0 *b);
void FUN_449640(Vec3_46e4b0 *out, const Matrix_46e4b0 *m);
int __stdcall FUN_4493b0(float x);

int __stdcall FUN_4493b0_o(float x);
Model_46e4b0 *FUN_4866c0_o(int slot);
// NONMATCHING: same code, but the EXE lays out the locals differently (points at +0x18, matrix at +0x70)
int FUN_46e4b0(Car_46e4b0 *car)
{
    Vec3_46e4b0 pts[3];
    int hit;
    Vec3_46e4b0 side;
    Vec3_46e4b0 up;
    Vec3_46e4b0 fwd;
    Vec3_46e4b0 angles;
    Matrix_46e4b0 m;
    Body_46e4b0 *body = **FUN_4866c0_o(car->slot)->body;
    pts[0] = body->front;
    pts[0].x = 0.0f;
    pts[1] = body->left;
    pts[2] = body->right;
    FUN_409f30();
    FUN_40a2d0(&car->pos);
    FUN_40a410(FUN_4493a0(car->steer + car->rotY) * 9.58738019e-05f);
    int i;
    for (i = 0; i < 3; i++)
    {
        FUN_40a7d0(&pts[i], &pts[i]);
        FUN_43eb60_g(0x400, &pts[i], 0, 0, &hit);
        if (hit == 1)
            break;
    }
    FUN_40a010();
    if (i < 3)
        return 0;
    car->pos.y = ((pts[2].y + pts[1].y) * 0.5f + pts[0].y) * 0.5f;
    FUN_40efa0(&side, &pts[2], &pts[1]);
    FUN_40f180(&fwd, &pts[1], 0.5f, &pts[2], 0.5f);
    FUN_40ef70(&fwd, &pts[0]);
    FUN_40eeb0(&side);
    FUN_40eeb0(&fwd);
    FUN_40eff0(&up, &fwd, &side);
    m.m[0][0] = side.x;
    m.m[0][1] = side.y;
    m.m[0][2] = side.z;
    m.m[1][0] = up.x;
    m.m[1][1] = up.y;
    m.m[1][2] = up.z;
    m.m[2][0] = fwd.x;
    m.m[2][1] = fwd.y;
    m.m[2][2] = fwd.z;
    FUN_449640(&angles, &m);
    car->rotX = FUN_4493b0_o(angles.x * 10430.378f);
    car->rotZ = FUN_4493b0_o(angles.y * 10430.378f);
    return 1;
}
KEEP_FUNCTION(FUN_46e4b0)
