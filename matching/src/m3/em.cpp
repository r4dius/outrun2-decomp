// Game functions of the m3 share (batch em).
#include "matching.h"
#include <stdlib.h>

struct Vec3_m3em
{
    float x, y, z;
};

struct Key_m3em
{
    int set;
    int mask;
    short id;
    int extra;
};

struct Info_m3em
{
    char pad0[0x24];
    Vec3_m3em corner[4];
    char pad54[0x10];
};

struct Car_m3em
{
    char pad0[0x40];
    Vec3_m3em pos;
    char pad4c[0x58];
    Vec3_m3em prev;
    Vec3_m3em vel;
};

struct Slot_m3em
{
    Car_m3em *car;
    char pad4[0x38];
};

struct Goal_m3em
{
    char pad0[0x28];
    int state;
    int kind;
    int arg;
};

extern Goal_m3em g_84cea0[40];
extern Slot_m3em g_79e368[40];
extern unsigned char g_79fc7c[];

void FUN_4f07f0(short, Goal_m3em *, int);
void FUN_43e570(Info_m3em *out, Key_m3em *key, int flags);
unsigned short FUN_43f370(Vec3_m3em *);
void FUN_40efa0(Vec3_m3em *, const Vec3_m3em *, const Vec3_m3em *);
void *FUN_44bea0();
void FUN_409f90(void *);
void FUN_40a820(Vec3_m3em *, const Vec3_m3em *);
void FUN_40a010();
float FUN_40eeb0(Vec3_m3em *);
int FUN_417f70();
float FUN_46f040(Vec3_m3em *, Vec3_m3em *, Vec3_m3em *);
void FUN_40f050(Vec3_m3em *, const Vec3_m3em *, float);
void FUN_40ef10(Vec3_m3em *, const Vec3_m3em *);
void FUN_4aacd0(Car_m3em *);
void FUN_4aba80(Car_m3em *);
void FUN_4a9bd0(Car_m3em *);

void FUN_4f0920()
{
    int i;
    for (i = 0; i < 40; i++)
    {
        switch (g_84cea0[i].state)
        {
        case 1:
            if ((g_79fc7c[i] & 3) == 2)
            {
                FUN_4f07f0(i + 0x134, &g_84cea0[i], g_84cea0[i].arg);
                switch (g_84cea0[i].kind)
                {
                case 0x4d:
                    FUN_4a9bd0(g_79e368[i].car);
                    break;
                case 0x5d:
                    FUN_4aba80(g_79e368[i].car);
                    break;
                case 0x61:
                {
                    Car_m3em *car = g_79e368[i].car;
                    Vec3_m3em dir;
                    float h;
                    Key_m3em key;
                    Info_m3em a;
                    Info_m3em b;
                    car->prev = car->pos;
                    key.set = 0;
                    key.mask = 0;
                    key.id = FUN_43f370(&car->pos);
                    FUN_43e570(&a, &key, -1);
                    key.id++;
                    FUN_43e570(&b, &key, -1);
                    FUN_40efa0(&dir, &a.corner[0], &a.corner[1]);
                    FUN_409f90(FUN_44bea0());
                    FUN_40a820(&dir, &dir);
                    FUN_40a010();
                    dir.y = 0.0f;
                    FUN_40eeb0(&dir);
                    dir.y = -0.5f;
                    srand(FUN_417f70());
                    dir.y -= rand() * (1.0f / 32767.0f);
                    h = FUN_46f040(&a.corner[2], &a.corner[0], &b.corner[0]);
                    if (h > 0.0f || (h == 0.0f && rand() < 0x3fff))
                    {
                        dir.x *= -1.0f;
                        dir.z *= -1.0f;
                    }
                    FUN_40eeb0(&dir);
                    FUN_40f050(&car->vel, &dir, 3.0f);
                    FUN_40f050(&dir, &dir, -100.0f);
                    FUN_40ef10(&car->pos, &dir);
                    FUN_4aacd0(car);
                    break;
                }
                }
                g_84cea0[i].state = 2;
            }
            break;
        case 2:
            if ((g_79fc7c[i] & 3) != 2)
                g_84cea0[i].state = 0;
            break;
        }
    }
}
KEEP_FUNCTION(FUN_4f0920)
