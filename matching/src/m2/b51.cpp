#include "matching.h"

struct Vec3_465790
{
    float x, y, z;
};

struct Sprite_465790
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    int f2c;
    char pad30[0x40 - 0x30];
    Vec3_465790 pos;
    Vec3_465790 pos0;
    char pad58[0x64 - 0x58];
    Vec3_465790 scale;
    Vec3_465790 scale0;
    char pad7c[0x88 - 0x7c];
    int f88;
    int f8c;
    int f90;
    int f94;
    int f98;
    int f9c;

    void FUN_465790();
};

void FUN_4285a0(int);

void Sprite_465790::FUN_465790()
{
    f0 = 0;
    f4 = 0;
    if (f8 != -1)
    {
        if (!f24)
            FUN_4285a0(f8);
        f8 = -1;
        f2c = 0;
        f28 = 0;
    }
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    pos0 = pos;
    scale.x = 1.0f;
    scale.y = 1.0f;
    scale.z = 1.0f;
    f1c = 0;
    f20 = 0;
    f24 = 0;
    f28 = 0;
    scale0 = scale;
    f8c = 0;
    f88 = 0;
    f90 = 0;
    f94 = 0;
    f98 = 0;
    f9c = 0;
    f8 = -1;
    fc = -1;
    f10 = -1;
    f18 = 1;
}

KEEP_METHOD(void, Sprite_465790, FUN_465790, ())

struct Row_446510
{
    int image[4];
    int text[4];
};

struct Pos_59dc84
{
    float x;
    float y;
};

struct Panel_446510
{
    char pad[8];
    Row_446510 rows[0x20];
    int row;

    void FUN_446510(int i);
};

extern Pos_59dc84 g_59dc84[];
extern int g_59dca4[];
extern char g_626468[];
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *, ...);
char *FUN_465eb0(int);

// NONMATCHING: the EXE loads the width table entry before the y position
void Panel_446510::FUN_446510(int i)
{
    if (rows[row].image[i] == -1 || rows[row].text[i] == -1)
        return;
    FUN_42ca60(9);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42ccb0(0xe);
    FUN_42cca0(-1);
    int x;
    if (i > 1)
    {
        FUN_42c360(10);
        x = (int)g_59dc84[i].x - 20;
    }
    else
    {
        FUN_42c360(9);
        x = (int)g_59dc84[i].x + 17;
    }
    x -= g_59dca4[i];
    FUN_42cc00(x + 320, (int)g_59dc84[i].y + 240);
    FUN_42cdd0(g_626468, FUN_465eb0(rows[row].text[i]));
}

KEEP_METHOD(void, Panel_446510, FUN_446510, (int))

struct Vec3_40f480
{
    float x, y, z;
};

float FUN_449390(float);
void FUN_40efa0(Vec3_40f480 *, const Vec3_40f480 *, const Vec3_40f480 *);
float FUN_40efd0(const Vec3_40f480 *, const Vec3_40f480 *);
float FUN_40f110(const Vec3_40f480 *);
void FUN_40f180(Vec3_40f480 *, const Vec3_40f480 *, float, const Vec3_40f480 *, float);

float FUN_449860(Vec3_40f480 *out, const Vec3_40f480 *p, const Vec3_40f480 *o, const Vec3_40f480 *dir)
{
    float r;
    if (1.1920929e-07f > FUN_449390(dir->x) && 1.1920929e-07f > FUN_449390(dir->y) && 1.1920929e-07f > FUN_449390(dir->z))
    {
        r = 0.0f;
        if (out)
            *out = *o;
    }
    else
    {
        Vec3_40f480 d;
        FUN_40efa0(&d, p, o);
        float t = FUN_40efd0(&d, dir);
        r = t / FUN_40f110(dir);
        if (out)
            FUN_40f180(out, o, 1.0f, dir, r);
    }
    return r;
}

KEEP_FUNCTION(FUN_449860)
