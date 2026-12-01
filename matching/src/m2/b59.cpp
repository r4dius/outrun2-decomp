#include "matching.h"

struct Vec3_46eb80
{
    float x, y, z;
};

struct Model_46eb80
{
    int f0;
    int visible;
};

struct Body_46eb80
{
    Model_46eb80 *model;
};

struct Info_46eb80
{
    Body_46eb80 *body;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
};

struct Car_46eb80
{
    int key;
    char pad4[0x11 - 4];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_46eb80 pos;
    Vec3_46eb80 vel;
    short rx;
    short ry;
    short rz;
    char pad32[0x64 - 0x32];
    short line;
    char pad66[0x160 - 0x66];
    short w160;
    short w162;
    char pad164[0x1c4 - 0x164];
    float speed;
    char pad1c8[0x1f4 - 0x1c8];
    int kmh;
    char pad1f8[0x25e - 0x1f8];
    short lines_left;
    short lines;
    char pad262[0x31c - 0x262];
    int f31c;
    int f320;
    int f324;
    char pad328[0xb14 - 0x328];
    int fb14;
    char padb18[0xb50 - 0xb18];
    short wb50;
    char padb52[0xc5c - 0xb52];
    int fc5c;
    char padc60[0xc70 - 0xc60];
    float mat[16];
    char padcb0[0xd20 - 0xcb0];
    char fd20;
};

void FUN_4874f0(Car_46eb80 *, int);
int FUN_440b30(Car_46eb80 *);
float FUN_40f0e0(Vec3_46eb80 *);
Info_46eb80 *FUN_4866c0(int);
void FUN_409f30();
void FUN_40a2d0(const Vec3_46eb80 *v);
float __fastcall FUN_4493a0(int);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a290(float, float, float);
void FUN_40a250(float *);
void FUN_40a010();
int FUN_43eb60(int, float *, int, int, int);
void FUN_4f6e40(Car_46eb80 *);

void FUN_46eb80(Car_46eb80 *car)
{
    FUN_4874f0(car, 1);
    car->key = FUN_440b30(car);
    car->lines_left = car->lines - car->line;
    Vec3_46eb80 v;
    v.x = car->vel.x;
    v.y = car->vel.y;
    v.z = car->vel.z;
    car->speed = FUN_40f0e0(&v);
    car->kmh = (int)(car->speed * 216.72f);
    car->f31c = FUN_4866c0(car->course)->fc;
    car->f320 = FUN_4866c0(car->course)->f10;
    car->f324 = FUN_4866c0(car->course)->f14;
    car->fb14 = 0;
    car->wb50 = 0;
    car->fc5c = 2;
    car->w160 = car->ry;
    car->w162 = 0;
    if (FUN_4866c0(car->course)->body->model->visible)
    {
        FUN_409f30();
        FUN_40a2d0(&car->pos);
        FUN_40a410(FUN_4493a0(car->ry) * 9.58738019e-05f);
        FUN_40a3e0(FUN_4493a0(car->rx) * 9.58738019e-05f);
        FUN_40a440(FUN_4493a0(car->rz) * 9.58738019e-05f);
        FUN_40a290(0.0f, 0.0f, 12.0f);
        FUN_40a250(car->mat);
        FUN_40a010();
        FUN_43eb60(0x100, car->mat, 0, 0, 0);
    }
    car->fd20 = 0;
    FUN_4f6e40(car);
}

KEEP_FUNCTION(FUN_46eb80)

struct Pair_44a690
{
    float x, y;
};


struct Player_44a690
{
    char pad0[0x34a];
    char lane;
    char next_lane;
    char pad34c[0x364 - 0x34c];
    float blend;
};

struct Me_44a690
{
    char pad0[0x5c];
    int ghost;
};

inline Pair_44a690 Lerp_44a690(Pair_44a690 a, Pair_44a690 b, float t)
{
    Pair_44a690 r;
    float u = 1.0f - t;
    r.x = a.x * u + b.x * t;
    r.y = a.y * u + b.y * t;
    return r;
}

extern Player_44a690 *g_79f574;
extern Me_44a690 *g_799d18_me;
extern Pair_44a690 g_7d2938_p[][2];
extern int g_7d28c8;
extern int g_7d2d74;
extern short g_7d2934;
extern float g_7d28d8;
extern float g_62806c;
int FUN_450380(int);
int FUN_44dc50(int);
int FUN_44c830();

// NONMATCHING: register allocation of the pair values differs
void FUN_44a690(Pair_44a690 *out)
{
    Player_44a690 *pl = g_79f574;
    int side = pl->lane < 2;
    Me_44a690 *me = g_799d18_me;
    int a = FUN_44dc50(FUN_450380(8));
    Pair_44a690 to = g_7d2938_p[a][side];
    Pair_44a690 r;
    if (!me->ghost)
    {
        r = g_7d2938_p[a][side];
        g_7d2d74 = 0;
    }
    else
    {
        int b = FUN_44dc50(FUN_44c830());
        Pair_44a690 from = g_7d2938_p[b][side];
        switch (g_7d28c8)
        {
        case 0:
        case 1:
            g_7d2d74 = 1;
            r = to;
            break;
        case 2:
            r = Lerp_44a690(from, to, (float)g_7d2934 / g_7d28d8);
            break;
        default:
            if (g_7d2d74)
                r = g_7d2938_p[b][side];
            else
                r = to;
            break;
        }
    }
    float t = pl->blend;
    if (t > 0.0f)
    {
        int other = pl->next_lane < 2;
        if (side != other)
        {
            r = Lerp_44a690(r, g_7d2938_p[a][other], t);
        }
    }
    *out = r;
}

KEEP_FUNCTION(FUN_44a690)
