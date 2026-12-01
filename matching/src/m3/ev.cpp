// Game functions of the m3 share (batch ev).
#include "matching.h"

struct Vec3_m3ev
{
    float x, y, z;
};

struct Spec_m3ev
{
    char pad0[0xb48];
    float gear1;
    char padb4c[0x48];
    float gear2;
    char padb98[0x1084 - 0xb98];
    int f10a0_pad[7];
    int torque;
    char pad10a4[0x1644 - 0x10a4];
    float rpm;
};

struct Car_m3ev
{
    char pad0[0x20];
    Vec3_m3ev vel;
    char pad2c[2];
    short heading;
    char pad30[0xc];
    int alpha;
    char pad40[8];
    int f48;
    char pad4c[0x178 - 0x4c];
    float minSpeed;
    char pad17c[0x48];
    float speed;
    char pad1c8[0x2c];
    unsigned int moving;
    char pad1f8[0x10];
    int torque;
    int f20c;
    int f210;
    char pad214[8];
    float rpm;
    char pad220[0x94];
    Spec_m3ev *spec;
};

struct Wheels_m3ev
{
    char pad0[0x32c];
    float f32c;
    float f330;
    char pad334[0xec];
    float f420;
    float f424;
    char pad428[0xec];
    float f514;
    float f518;
    char pad51c[0xec];
    float f608;
    float f60c;
};

struct Race_m3ev
{
    char pad0[0x184];
    float dt;
    char pad188[0x7668 - 0x188];
    int boost;
    int boostTime;
    float glow;
    float fade;

    void FUN_4fb870(Car_m3ev *car, Wheels_m3ev *w);
};

float FUN_40eeb0(Vec3_m3ev *);
void FUN_40f050(Vec3_m3ev *, const Vec3_m3ev *, float);
float __fastcall FUN_4493a0(unsigned int);
float FUN_449360(float);
float FUN_449370(float);

void Race_m3ev::FUN_4fb870(Car_m3ev *car, Wheels_m3ev *w)
{
    if (0.0f >= glow)
        return;
    if (boost && boostTime > 0)
    {
        car->speed += 0.004614248871803284f;
        if (--boostTime == 0)
            boost = 0;
    }
    if (fade > glow)
    {
        glow += dt * 4.0f;
        if (glow >= fade)
            glow = fade;
    }
    else if (glow > 0.0f)
    {
        float d = dt * 0.55f;
        glow -= d;
        fade -= d;
        if (0.0f > fade)
            fade = 0.0f;
        if (0.0f > glow)
            glow = 0.0f;
    }
    if (car->minSpeed > car->speed)
        car->speed = car->minSpeed;
    if (car->moving > 0)
    {
        Vec3_m3ev v;
        v.x = car->vel.x;
        v.y = car->vel.y;
        v.z = car->vel.z;
        FUN_40eeb0(&v);
        FUN_40f050(&v, &v, car->speed);
        car->vel.x = v.x;
        car->vel.y = v.y;
        car->vel.z = v.z;
    }
    else
    {
        car->vel.x = -FUN_449360(FUN_4493a0((unsigned int)car->heading) * 9.58738019107841e-05f) * car->speed;
        car->vel.y = 0.0f;
        car->vel.z = -FUN_449370(FUN_4493a0((unsigned int)car->heading) * 9.58738019107841e-05f) * car->speed;
    }
    car->torque = car->spec->torque;
    car->rpm = car->spec->rpm;
    car->alpha = 0xff;
    unsigned int r = (unsigned int)(car->rpm * 9.549296379089355f);
    car->f20c = r;
    car->f210 = r;
    car->f48 = r;
    float s = car->speed * 60.2f;
    w->f608 = s;
    w->f514 = s;
    w->f420 = s;
    w->f32c = s;
    s = car->speed / car->spec->gear1 * 60.2f;
    w->f424 = s;
    w->f330 = s;
    s = car->speed / car->spec->gear2 * 60.2f;
    w->f60c = s;
    w->f518 = s;
}
KEEP_METHOD(void, Race_m3ev, FUN_4fb870, (Car_m3ev *, Wheels_m3ev *))
