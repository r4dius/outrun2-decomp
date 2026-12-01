#include "matching.h"
#include <string.h>
// Car reset at the start grid (garage and replay starts).

struct Car_46c6e0;
struct Body_4a69f0;
struct Car_45abc0;

struct Vec3_4a7270
{
    float x;
    float y;
    float z;
};

struct Car_4a7270
{
    int id;
    unsigned int flags;
    char pad8[0x8];
    unsigned char grid;
    unsigned char slot;
    unsigned char team;
    unsigned char local;
    Vec3_4a7270 pos;
    char pad20[0xc];
    short rotX;
    short rotY;
    short rotZ;
    char pad32[0x2a];
    int track;
    char pad60[0x4];
    short seg;
    unsigned char lane;
    char pad67;
    int f68;
    char pad6c[0xf4];
    short s160;
    short s162;
    char pad164[0x14];
    float f178;
    char pad17c[0x2];
    short s17e;
    char pad180[0x44];
    float speed;
    char pad1c8[0x138];
    float f300;
    char pad304[0x20];
    int kind;
    unsigned char b328;
    unsigned char b329;
    char pad32a[0x838];
    short sb62;
    short sb64;
    char padb66[0x2];
    float grip;
    char padb6c[0xf0];
    unsigned int fc5c;
    char padc60[0xb0];
    int fd10;
    int fd14;
    int fd18;
    char padd1c[0x8];
    float fd24;
    Vec3_4a7270 fd28;
    char padd34[0x320];
    int f1054;
    int f1058;
};

extern Body_4a69f0 g_82e7f0;
extern Vec3_4a7270 g_5c2560;
extern Vec3_4a7270 g_5c24d0[];
extern short g_841fa0;

void FUN_4a5830(Car_46c6e0 *car);
void FUN_449f50();
void FUN_4a69f0(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_519300(Car_46c6e0 *car, Body_4a69f0 *b);
char FUN_48b180();
unsigned char FUN_456d60();
unsigned char FUN_45a2b0(int);
int FUN_44c2c0();
void FUN_4f6e40(Car_45abc0 *);
void FUN_49a650(Car_4a7270 *car);
void FUN_4a2ee0(Car_46c6e0 *car);

void FUN_4a7270(Car_4a7270 *car)
{
    FUN_4a5830((Car_46c6e0 *)car);
    FUN_449f50();
    FUN_4a69f0((Car_46c6e0 *)car, &g_82e7f0);
    FUN_519300((Car_46c6e0 *)car, &g_82e7f0);
    car->local = FUN_48b180() == 1;
    car->rotX = 0;
    car->rotY = 0;
    car->rotZ = 0;
    if (FUN_456d60() <= 1)
        car->pos = g_5c2560;
    else
        car->pos = g_5c24d0[FUN_45a2b0(car->grid)];
    car->fd28 = car->pos;
    car->f178 = 0.0f;
    car->speed = 0.0f;
    FUN_4f6e40((Car_45abc0 *)car);
    FUN_49a650(car);
    FUN_4a2ee0((Car_46c6e0 *)car);
    short heading = g_841fa0;
    car->rotY = heading;
    car->s17e = heading;
    car->s160 = heading;
    car->flags = (car->flags & ~2) | 0xa1;
    car->track = 1;
    car->lane = 3;
    car->pos.x = 0.0f;
    car->pos.y = 0.0f;
    car->pos.z = 0.0f;
    car->rotX = 0;
    car->rotZ = 0;
    car->s162 = 0;
    car->f300 = 10000.0f;
    car->b329 = 0xff;
    car->fd24 = 0.0f;
    if (!(car->flags & 0x40))
    {
        car->fc5c &= ~0x2000;
        car->grip = 1.0f;
    }
    else
    {
        car->fc5c |= 0x2000;
        car->grip = 0.25f;
    }
    car->sb62 = 0;
    car->sb64 = 0;
    car->fd10 = 0;
    car->fd14 = 0;
    car->fd18 = 0;
    car->fd28 = car->pos;
    car->f68 = 14;
}
KEEP_FUNCTION(FUN_4a7270)

struct Start_4a8870
{
    int id;
    unsigned int flags;
    char slot;
    char pad9[0x3];
    char grid;
    char team;
    char pade[0x2];
};

struct Rec_83db70;

extern Start_4a8870 g_841ac0[];
extern char g_841bc8;
extern unsigned int g_841b40[];
extern int g_841f90[];
extern char g_83db70[];

int FUN_440b30(Car_4a7270 *car);
void FUN_47f260(int kind, int grid, int a, Rec_83db70 *rec);
int FUN_480220(Car_46c6e0 *car, int grid, int n);
void FUN_46ba20(Car_46c6e0 *car);
void FUN_46bbc0(Car_4a7270 *car);
void FUN_4a7690(Car_46c6e0 *car, int slot, int mode);
void FUN_4704a0(Car_4a7270 *car);
void FUN_4a7df0(Car_46c6e0 *car);

// NONMATCHING: FUN_4a7690 takes the car in ecx and the slot in eax in the EXE (register choice of M1's callee differs here)
void FUN_4a8870(Car_4a7270 *car)
{
    int kind = FUN_440b30(car);
    if (kind == 8)
    {
        memset(&g_82e7f0, 0, 0x900);
        FUN_4a5830((Car_46c6e0 *)car);
        FUN_4a69f0((Car_46c6e0 *)car, &g_82e7f0);
        FUN_519300((Car_46c6e0 *)car, &g_82e7f0);
        FUN_47f260(8, car->grid, 0, (Rec_83db70 *)&g_83db70[car->grid * 0xfd4]);
        g_841f90[car->grid] = 0;
        car->local = 0;
        car->f68 = FUN_44c2c0();
        FUN_480220((Car_46c6e0 *)car, car->grid, g_841f90[car->grid]++);
        car->fd28 = car->pos;
        FUN_4f6e40((Car_45abc0 *)car);
        FUN_46ba20((Car_46c6e0 *)car);
        FUN_46bbc0(car);
        FUN_4a2ee0((Car_46c6e0 *)car);
        if (g_841b40[car->grid])
        {
            for (unsigned int i = 1; i <= g_841b40[car->grid]; i++)
                FUN_4a7690((Car_46c6e0 *)car, car->grid, 0);
            g_841b40[car->grid] = 0;
        }
    }
    else
    {
        FUN_4704a0(car);
        char n = g_841bc8;
        car->id = g_841ac0[n].id;
        car->flags = g_841ac0[n].flags;
        car->grid = g_841ac0[n].grid;
        car->slot = g_841ac0[n].slot;
        car->team = g_841ac0[n].team;
        g_841bc8 = n + 1;
        FUN_47f260(kind, car->grid, 0, (Rec_83db70 *)&g_83db70[car->grid * 0xfd4]);
        g_841f90[car->grid] = 0;
        car->kind = 5;
        car->b328 = 0;
        FUN_4f6e40((Car_45abc0 *)car);
        if (g_841b40[car->grid])
        {
            for (unsigned int i = 1; i <= g_841b40[car->grid]; i++)
                FUN_4a7df0((Car_46c6e0 *)car);
            g_841b40[car->grid] = 0;
        }
    }
}
KEEP_FUNCTION(FUN_4a8870)

extern int g_78026c;
extern const float g_5c1c70;

void FUN_46f350(Car_4a7270 *car);
int FUN_49eed0();
char FUN_49eee0();

void FUN_4a7080(Car_4a7270 *car)
{
    FUN_4a5830((Car_46c6e0 *)car);
    FUN_449f50();
    FUN_4a69f0((Car_46c6e0 *)car, &g_82e7f0);
    FUN_519300((Car_46c6e0 *)car, &g_82e7f0);
    car->local = FUN_48b180() == 1;
    car->rotX = 0;
    car->rotY = 0;
    car->rotZ = 0;
    if (FUN_456d60() <= 1)
        car->pos = g_5c2560;
    else
        car->pos = g_5c24d0[FUN_45a2b0(car->grid)];
    car->fd28 = car->pos;
    car->f178 = 0.0f;
    car->speed = 0.0f;
    FUN_4f6e40((Car_45abc0 *)car);
    FUN_46ba20((Car_46c6e0 *)car);
    FUN_49a650(car);
    FUN_4a2ee0((Car_46c6e0 *)car);
    FUN_46f350(car);
    car->track = 1;
    car->lane = 3;
    if (g_78026c == 3 && (FUN_49eed0() == 2 || FUN_49eed0() == 3 || FUN_49eed0() == 4))
    {
        if (!FUN_49eee0())
            car->pos.x = 0.0f;
        else
        {
            car->pos.x = 2.0f;
            car->pos.y = 0.0f;
            car->pos.z = g_5c1c70;
        }
    }
    else
    {
        car->pos.y = 0.0f;
        car->pos.z = 0.0f;
        car->pos.x = 0.0f;
    }
    car->rotY = -31500;
    car->s160 = -31500;
    car->flags = (car->flags & ~0x42) | 0xa1;
    car->f300 = 10000.0f;
    car->rotX = 0;
    car->rotZ = 0;
    car->s162 = 0;
    car->sb62 = 0;
    car->sb64 = 0;
    car->fd10 = 0;
    car->fd14 = 0;
    car->fd18 = 0;
    car->b329 = 0xff;
    car->fd24 = 0.0f;
    car->fd28 = car->pos;
    car->f68 = 14;
}
KEEP_FUNCTION(FUN_4a7080)

extern int g_680c14[];

void FUN_49a650_s(Rec_83db70 *rec, int v);
void FUN_4ad1f0(Car_4a7270 *car);
void FUN_4a7c50(Car_46c6e0 *car);

// NONMATCHING: FUN_4a7690 register choice differs; register allocation of the start-slot index
void FUN_4a8720(Car_4a7270 *car)
{
    int kind = FUN_440b30(car);
    int g = kind - 8;
    Rec_83db70 *rec = (Rec_83db70 *)&g_83db70[g * 0xfd4];
    FUN_49a650_s(rec, g_680c14[g]);
    FUN_47f260(kind, g, 0, rec);
    g_841f90[g] = 0;
    if (kind == 8)
    {
        memset(&g_82e7f0, 0, 0x900);
        FUN_4a5830((Car_46c6e0 *)car);
        FUN_4a69f0((Car_46c6e0 *)car, &g_82e7f0);
        FUN_519300((Car_46c6e0 *)car, &g_82e7f0);
        car->local = 0;
        car->f68 = FUN_44c2c0();
        FUN_480220((Car_46c6e0 *)car, 0, g_841f90[g]++);
        car->fd28 = car->pos;
        FUN_4f6e40((Car_45abc0 *)car);
        FUN_46ba20((Car_46c6e0 *)car);
        FUN_46bbc0(car);
        FUN_4a2ee0((Car_46c6e0 *)car);
        unsigned int *count = &g_841b40[g];
        if (*count)
        {
            for (unsigned int i = 1; i <= *count; i++)
                FUN_4a7690((Car_46c6e0 *)car, 0, 1);
            *count = 0;
        }
    }
    else
    {
        FUN_4ad1f0(car);
        unsigned int *count = &g_841b40[g];
        if (*count)
        {
            for (unsigned int i = 1; i <= *count; i++)
                FUN_4a7c50((Car_46c6e0 *)car);
            *count = 0;
        }
    }
}
KEEP_FUNCTION(FUN_4a8720)

extern int g_5c3604;
extern int g_841b50;
extern int g_680bd0;
extern int g_780258;
extern int g_78024c;
extern Vec3_4a7270 g_5c2500[];

int FUN_4963b0();
int FUN_456e00(int i);
void FUN_43f730(Vec3_4a7270 *pos, int *track, int v);

// NONMATCHING: 0.99: the EXE clears ebx before the first global store
void FUN_4a6ed0(Car_4a7270 *car)
{
    g_841b50 = g_5c3604;
    int grid = car->f1054;
    g_680bd0 = 1;
    car->f1058 = 0;
    FUN_4a5830((Car_46c6e0 *)car);
    car->seg = 0;
    car->f1054 = grid;
    FUN_4a69f0((Car_46c6e0 *)car, &g_82e7f0);
    FUN_519300((Car_46c6e0 *)car, &g_82e7f0);
    car->local = FUN_48b180() == 1;
    car->rotX = 0;
    car->rotY = 0;
    car->rotZ = 0;
    if (g_780258 == 4)
    {
        if (!FUN_4963b0())
            car->pos = g_5c2500[0];
        else
            car->pos = g_5c2500[FUN_456e00(car->f1054)];
        if (g_78024c == 0 || g_78024c == 2)
            car->pos.x = -car->pos.x;
        FUN_43f730(&car->pos, &car->track, car->track);
    }
    else if (FUN_456d60() <= 1 && g_780258 != 4)
        car->pos = g_5c2560;
    else
        car->pos = g_5c24d0[FUN_45a2b0(car->f1054)];
    car->fd28 = car->pos;
    car->f178 = 0.0f;
    car->speed = 0.0f;
    FUN_4f6e40((Car_45abc0 *)car);
    FUN_46ba20((Car_46c6e0 *)car);
    FUN_46bbc0(car);
    FUN_4a2ee0((Car_46c6e0 *)car);
}
KEEP_FUNCTION(FUN_4a6ed0)
