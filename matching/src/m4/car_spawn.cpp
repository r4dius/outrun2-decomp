#include "matching.h"
// Car spawn: sets identity, position, orientation and speed of a car and
// links it to its start slot.

struct Vec3_46e830
{
    float x;
    float y;
    float z;
};

struct Start_46e830
{
    int track;
    int f4;
    short seg;
    char lane;
    char pad0b;
    int key;
};

struct Body_46e830
{
    char pad0[0x4];
    int dynamic;
};

struct Model_46e830
{
    Body_46e830 **body;
    char pad4[0x8];
    int fc;
    int f10;
    int f14;
};

struct Car_46e830
{
    int id;
    char pad4[0xd];
    signed char slot;
    unsigned char team;
    char pad13;
    Vec3_46e830 pos;
    Vec3_46e830 vel;
    short rotX;
    short rotY;
    short rotZ;
    char pad32[0x2a];
    Start_46e830 start;
    char pad6c[0xf4];
    short s160;
    short s162;
    char pad164[0x60];
    float speed;
    char pad1c8[0x2c];
    unsigned int speedUnits;
    char pad1f8[0x66];
    short w25e;
    short w260;
    char pad262[0xba];
    int f31c;
    int f320;
    int f324;
    char pad328[0x7ec];
    int fb14;
    char padb18[0x38];
    short wb50;
    char padb52[0x10a];
    int fc5c;
    char padc60[0x10];
    Vec3_46e830 fc70;
    char padc7c[0xa4];
    char bd20;
    char bd21;
    char padd22[0xa6];
    char bdc8;
    char bdc9;
    char paddca[0x2];
    int fdcc;
    unsigned short wdd0;
};

extern unsigned char g_804450_b[];
extern float g_5a460c;
extern float g_6282c0;

void FUN_4874f0_s(Car_46e830 *c, int clear);
Model_46e830 *FUN_4866c0(int slot);
int __stdcall FUN_4493b0(float x);
float __fastcall FUN_4493a0(int v);
void FUN_409f30();
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a820(Vec3_46e830 *out, const Vec3_46e830 *v);
void FUN_40a010();
void FUN_40f050(Vec3_46e830 *out, const Vec3_46e830 *v, float s);
int FUN_46e4b0_s(Car_46e830 *car);
void FUN_40a2d0(const Vec3_46e830 *v);
void FUN_40a290(float x, float y, float z);
void FUN_40a250(Vec3_46e830 *out);
void FUN_43eb60_c(int mode, Vec3_46e830 *pos, int *segment, int a, int *hit);
int FUN_455c10();
void FUN_4f6e40(Car_46e830 *car);
void FUN_4a4010(Car_46e830 *car);

// NONMATCHING: 0.58: the EXE keeps zero in ebp and the car position address in edi for the whole function; register allocation differs throughout
void FUN_46e830(Car_46e830 *car, int id, signed char slot, signed char team, Vec3_46e830 pos, Vec3_46e830 rot,
                float speed, Start_46e830 *start, char gridPos, short seg, int clear)
{
    FUN_4874f0_s(car, clear);
    car->id = id;
    car->slot = slot;
    car->team = team;
    car->f31c = FUN_4866c0(car->slot)->fc;
    car->f320 = FUN_4866c0(car->slot)->f10;
    car->f324 = FUN_4866c0(car->slot)->f14;
    car->pos = pos;
    car->fb14 = 0;
    car->wb50 = 0;
    car->fc5c = 2;
    car->rotX = FUN_4493b0(rot.x * g_6282c0);
    car->rotY = FUN_4493b0(rot.y * g_6282c0);
    car->rotZ = FUN_4493b0(rot.z * g_6282c0);
    car->s160 = car->rotY;
    car->s162 = 0;
    car->speed = speed;
    double t = speed;
    car->speedUnits = (unsigned int)(t * g_5a460c);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = -1.0f;
    FUN_409f30();
    FUN_40a410(rot.y);
    FUN_40a3e0(rot.x);
    FUN_40a820(&pos, &pos);
    FUN_40a010();
    Vec3_46e830 vel;
    FUN_40f050(&vel, &pos, speed);
    car->vel.x = vel.x;
    car->vel.y = vel.y;
    car->vel.z = vel.z;
    FUN_46e4b0_s(car);
    if ((*FUN_4866c0(car->slot)->body)->dynamic)
    {
        FUN_409f30();
        FUN_40a2d0(&car->pos);
        FUN_40a410(FUN_4493a0(car->rotY) * 9.58738019e-05f);
        FUN_40a3e0(FUN_4493a0(car->rotX) * 9.58738019e-05f);
        FUN_40a440(FUN_4493a0(car->rotZ) * 9.58738019e-05f);
        FUN_40a290(0.0f, 0.0f, 12.0f);
        FUN_40a250(&car->fc70);
        FUN_40a010();
        FUN_43eb60_c(0x100, &car->fc70, 0, 0, 0);
    }
    car->w260 = seg;
    car->w25e = seg - start->seg;
    car->start = *start;
    car->bd20 = gridPos;
    car->bd21 = start->lane;
    char r = FUN_455c10() - 1;
    car->bdc8 = r;
    car->bdc9 = r;
    car->fdcc = 0;
    car->wdd0 = (((((((unsigned short)(unsigned char)r << 5) | ((unsigned char)slot & 0x1f)) << 2) |
                   (short)(signed char)(team & 3))
                  << 4) |
                 (unsigned short)(unsigned char)(car->bd21 & 0xf))
                    << 3 |
                (unsigned short)(unsigned char)(g_804450_b[slot] & 7);
    FUN_4f6e40(car);
    FUN_4a4010(car);
}
KEEP_FUNCTION(FUN_46e830)
