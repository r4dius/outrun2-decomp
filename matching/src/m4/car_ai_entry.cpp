#include "matching.h"
// Car AI entry points: course checks before the AI step.

struct Car_47e780
{
    int id;
    unsigned int f4;
    unsigned int f8;
    unsigned int c0 : 15;
    unsigned int noSkid : 1;
    unsigned int c16 : 2;
    unsigned int airborne : 1;
    unsigned int c19 : 7;
    unsigned int offTurn : 1;
    unsigned int c27 : 5;
    char pad10[0x1];
    signed char slot;
    char pad12[0x1a];
    short rotX;
    short rotY;
    short rotZ;
    char pad32[0x2];
    int f34;
    char pad38[0x8];
    short s40;
    char pad42[0x2];
    short s44;
    char pad46[0x2];
    unsigned int speedLimit;
    char pad4c[0x10];
    int track;
    char pad60[0x4];
    short seg;
    char pad66[0x2];
    int f68;
    char pad6c[0x4];
    float matrix[16];
    char padb0[0x114];
    float speed;
    char pad1c8[0x2c];
    unsigned int speedUnits;
    char pad1f8[0x12c];
    int kind;
    char pad328[0x83a];
    short sb62;
    short sb64;
    char padb66[0xd0];
    unsigned char gear;
    char padc37[0x25];
    unsigned int fc5c;
    char padc60[0xc2];
    signed char bd22;
    signed char bd23;
    char padd24[0x84];
    int fda8;
    int fdac;
    char paddb0[0x330];
    float f10e0;
};

struct Slot_47e780
{
    Car_47e780 *car;
    char pad4[0x38];
};

struct Table_47e780
{
    float scale;
    char pad4[0x10];
};

struct Inner_47e780
{
    int f0;
    int f4;
};

struct Model_47e780
{
    Inner_47e780 **inner;
    unsigned int f4;
    float f8;
};

extern Slot_47e780 g_799d18[];
extern int g_780258;

extern int g_80fb14;

short FUN_49b2d0();
int FUN_46c3b0();
int FUN_45b510();
int FUN_45d820();
unsigned short FUN_43d470(int track);
void FUN_470930();
void FUN_47e4a0(Car_47e780 *car);

struct Pose_47bc00
{
    char bytes[0x10];
};

struct Span_47bc00
{
    char bytes[0x14];
};

int FUN_47b600(Car_47e780 *car, Pose_47bc00 *pose, Span_47bc00 *a, Span_47bc00 *b);
void FUN_475040(Car_47e780 *car, Span_47bc00 *a, Span_47bc00 *b);
void FUN_47ba30(Car_47e780 *car, Pose_47bc00 *pose);

static inline int LeftBehind(Car_47e780 *car)
{
    if ((car->f4 & 0x40) && (car->f4 & 0x20))
    {
        Car_47e780 *lead = g_799d18[0].car;
        if (car->f68 != lead->f68)
            return 1;
        if (car->track != lead->track)
            return 1;
        if (car->track == 0 && car->seg >= FUN_43d470(0))
            return 1;
    }
    return 0;
}

// NONMATCHING: the EXE passes the car in eax; our LTCG keeps it in esi from the caller
int FUN_47bc00(Car_47e780 *car)
{
    Pose_47bc00 pose;
    Span_47bc00 a;
    Span_47bc00 b;
    if (LeftBehind(car))
        return 1;
    if (!FUN_47b600(car, &pose, &b, &a))
        return 0;
    FUN_475040(car, &b, &a);
    FUN_47ba30(car, &pose);
    return 1;
}
KEEP_FUNCTION(FUN_47bc00)

// NONMATCHING: the EXE passes the car in eax; our LTCG keeps it in esi from the caller
void FUN_47e6c0(Car_47e780 *car)
{
    if (g_80fb14 && FUN_49b2d0() > 60 && (car->f4 & 0x20))
        return;
    if (g_780258 == 5)
    {
        if ((car->fc5c & 0x40000) && !FUN_46c3b0())
            return;
    }
    else if (g_780258 == 2)
    {
        if (car->kind == 6 && !FUN_45b510())
            return;
        if ((car->fc5c & 0x40000) && !FUN_45d820())
            return;
    }
    if (LeftBehind(car))
        return;
    FUN_470930();
    FUN_47e4a0(car);
}
KEEP_FUNCTION(FUN_47e6c0)

