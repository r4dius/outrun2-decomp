#include "matching.h"
// Car update while hidden or replayed: keeps the world matrix and snaps the
// four wheels onto the road surface.

struct Car_46c6e0;

struct Vec3_475720
{
    float x;
    float y;
    float z;
};

struct Matrix_475720
{
    float m[16];
};

struct Wheel_475720
{
    char pad0[0x10];
    int segment;
    char pad14[0x28];
    float height;
    char pad40[0x30];
    Vec3_475720 ground;
    char pad7c[0x64];
    float fe0;
    float fe4;
    char pade8[0x6];
    short wee;
};

struct Car_475720
{
    char pad0[0x4];
    unsigned int flags;
    char pad8[0x54];
    int track;
    char pad60[0x50];
    Matrix_475720 world;
    Matrix_475720 view;
    Vec3_475720 wheels[4];
    char pad160[0xec];
    int wheelHit[4];
};

extern Wheel_475720 *g_82ea38[4];

void FUN_4755c0(Car_46c6e0 *car);
unsigned char FUN_4872f0();
void FUN_4a2650(Car_475720 *car);
void FUN_409f30();
void FUN_40a0d0(Matrix_475720 *m);
void FUN_40a010();
void FUN_4a2ee0(Car_475720 *car);
void FUN_4a4710(Car_475720 *car);
void FUN_4a8330(Car_475720 *car);
void FUN_409f90(Matrix_475720 *m);
void FUN_40a7d0(Vec3_475720 *out, const Vec3_475720 *v);
void FUN_43eb60_w(int mode, Vec3_475720 *pos, int *segment, int a, int *hit);
Vec3_475720 *FUN_46bbf0(Car_475720 *car, int i);
void FUN_43d390(int segment, int track, Vec3_475720 *out);

void FUN_475720(Car_475720 *car)
{
    FUN_4755c0((Car_46c6e0 *)car);
    car->flags |= 0x800000;
    unsigned char mode = FUN_4872f0();
    if (mode != 0 && (mode <= 7 || mode > 14))
    {
        FUN_4a2650(car);
        FUN_409f30();
        FUN_40a0d0(&car->view);
        FUN_40a010();
        FUN_4a2ee0(car);
        FUN_4a4710(car);
    }
    else
        FUN_4a8330(car);
    FUN_409f90(&car->world);
    for (int i = 0; i < 4; i++)
    {
        Wheel_475720 *w = g_82ea38[i];
        Vec3_475720 pos;
        FUN_40a7d0(&pos, &car->wheels[i]);
        Vec3_475720 start = pos;
        int hit;
        FUN_43eb60_w(0x400, &pos, &w->segment, 0, &hit);
        if (hit == 1)
            continue;
        if (i == 0)
            car->wheelHit[0] = hit;
        else if (i == 1)
            car->wheelHit[1] = hit;
        else if (i == 2)
            car->wheelHit[2] = hit;
        else if (i == 3)
            car->wheelHit[3] = hit;
        w->height = pos.y;
        w->fe0 = 0.0f;
        w->wee = 0;
        w->fe4 = 1.0f;
        pos.y += FUN_46bbf0(car, i)->y;
        car->wheels[i].y = pos.y - start.y + car->wheels[i].y;
        FUN_43d390(w->segment, car->track, &w->ground);
    }
    FUN_40a010();
}
KEEP_FUNCTION(FUN_475720)
