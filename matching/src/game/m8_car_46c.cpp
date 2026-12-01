// Car handling state updates.
#include "matching.h"
#include <math.h>
#include <string.h>

extern "C" int __cdecl abs(int);
#pragma intrinsic(abs)

struct Vec3_46e250
{
    float x;
    float y;
    float z;
};

struct DVec3_4a61f0
{
    float x;
    float y;
    float z;
    DVec3_4a61f0()
    {
    }
    DVec3_4a61f0(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
};

struct Params_4a69f0
{
    float mass;
    char pad4[0x48];
    float f4c;
    char pad50[0x48];
    float f98;
    char pad9c[0x48];
    float fe4;
    char pade8[0x48];
    float f130;
    char pad134[0x48];
    float f17c;
    char pad180[0x48];
    float f1c8;
    char pad1cc[0x48];
    float f214;
    char pad218[0x48];
    float f260;
    char pad264[0x12c];
    float f390;
    char pad394[0x48];
    float f3dc;
    char pad3e0[0x178];
    float f558;
    char pad55c[0x48];
    float f5a4;
    char pad5a8[0x5a0];
    float fb48;
    char padb4c[0x48];
    float fb94;
    char padb98[0xdf0];
    float f1988;
    char pad198c[0x48];
    float f19d4;
    char pad19d8[0xe0];
    float f1ab8;
    char pad1abc[0x48];
    float f1b04;
    char pad1b08[0x48];
    float f1b50;
    char pad1b54[0x48];
    float f1b9c;
    char pad1ba0[0x48];
    float f1be8;
};

struct Wheel_4a69f0
{
    int f0;
    Vec3_46e250 pos;
    char pad10[0x14];
    float f24;
    float f28;
    char pad2c[0x4];
    short spin;
    short f32;
    float f34;
    float f38;
    char pad3c[0x4];
    DVec3_4a61f0 dir;
    char pad4c[0x88];
    float fd4;
    float fd8;
    char paddc[0x8];
    float fe4;
    char pade8[0xc];
};

struct Body_4a69f0
{
    int f0;
    char pad4[0xc];
    float f10[4];
    char pad20[0x20];
    DVec3_4a61f0 pos;
    char pad4c[0x10];
    DVec3_4a61f0 vel;
    DVec3_4a61f0 f68;
    DVec3_4a61f0 f74;
    char pad80[0x18];
    float f98;
    float invMass;
    float fa0;
    float fa4;
    float fa8;
    float fac;
    float fb0;
    float fb4;
    char padb8[0x8];
    DVec3_4a61f0 fc0;
    DVec3_4a61f0 fcc;
    char padd8[0x108];
    float f1e0[16];
    float f220;
    float f224;
    float f228;
    DVec3_4a61f0 f22c;
    DVec3_4a61f0 f238;
    char pad244[0x4];
    Wheel_4a69f0 *wheels[4];
    Wheel_4a69f0 w[4];
    Vec3_46e250 f628;
    char pad634[0x40];
    float f674;
    float f678;
    float f67c;
    float f680;
    float f684;
    float f688;
    int f68c;
    Vec3_46e250 corners[4];
    char pad6c0[0x240];
};

struct Contact_4f69f0
{
    int active;
    int kind;
    char pad8[0x2c];
};

struct Side_4f69f0
{
    char pad0[0x4];
    Contact_4f69f0 c[4];
};

struct Group_4f69f0
{
    char pad0[0x2c];
    Side_4f69f0 side[2];
    char pad1d4[0x18];
};

struct Car_46c6e0
{
    int id;
    unsigned fl0 : 1;
    unsigned fl1 : 1;
    unsigned fl2 : 1;
    unsigned fl3 : 1;
    unsigned fl4 : 1;
    unsigned fl5 : 1;
    unsigned fl6 : 1;
    unsigned fl7 : 10;
    unsigned fl17 : 1;
    unsigned fl18 : 6;
    unsigned fl24 : 1;
    unsigned fl25 : 1;
    unsigned fl26 : 6;
    union { int f8; struct { unsigned b8_0 : 16; unsigned b8_16 : 1; unsigned b8_17 : 15; }; };
    unsigned flags0 : 9;
    unsigned b9 : 1;
    unsigned b10 : 1;
    unsigned b11 : 1;
    unsigned b12 : 2;
    unsigned b14 : 2;
    unsigned b16 : 1;
    unsigned b17 : 3;
    unsigned b20 : 1;
    unsigned b21 : 4;
    unsigned b25 : 1;
    unsigned b26 : 1;
    unsigned b27 : 1;
    unsigned b28 : 4;
    unsigned char slot;
    char pad11[0x2];
    unsigned char b13;
    Vec3_46e250 pos;
    Vec3_46e250 vel;
    short rotX;
    short rotY;
    short rotZ;
    short s32;
    int f34;
    int f38;
    char pad3c[0x4];
    short s40;
    short s42;
    short s44;
    short s46;
    char pad48[0x4];
    short s4c;
    short s4e;
    char pad50[0xc];
    int track;
    int f60;
    short seg;
    signed char lane;
    char pad67;
    int f68;
    char pad6c[0x4];
    float f70[16];
    char padb0[0x40];
    float ff0[16];
    char pad130[0x30];
    short s160;
    short s162;
    char pad164[0x8];
    Vec3_46e250 prevPos;
    float prevSpeed;
    short prevRotX;
    short prevRotY;
    short prevRotZ;
    short pad182;
    int prevRank[4];
    char pad194[0x2c];
    int f1c0;
    float f1c4;
    char pad1c8[0x10];
    unsigned f1d8;
    char pad1dc[0x20];
    short s1fc;
    short s1fe;
    short s200;
    char pad202[0x6];
    unsigned f208;
    char pad20c[0x18];
    float f224;
    char pad228[0x8];
    int f230;
    char pad234[0x28];
    unsigned char b25c;
    char pad25d[0x3];
    unsigned short u260;
    char pad262[0x2];
    float f264;
    float f268;
    char pad26c[0x14];
    signed char f280;
    char pad281[0x1];
    unsigned char b282;
    unsigned char b283;
    unsigned char b284;
    char pad285[0xb];
    int f290;
    char pad294[0x20];
    Params_4a69f0 *params;
    char pad2b8[0x20];
    Vec3_46e250 f2d8;
    Vec3_46e250 f2e4;
    unsigned f2f0;
    char pad2f4[0xc];
    float f300;
    char pad304[0x18];
    int f31c;
    int f320;
    int kind;
    char pad328[0xd];
    unsigned char b335;
    char pad336[0x42];
    char f378[0x19c];
    int f514;
    int f518;
    int f51c;
    int f520;
    char pad524[0x5dc];
    float fb00;
    float fb04;
    float fb08;
    char padb0c[0x8];
    int fb14;
    int fb18;
    char padb1c[0x32];
    short sb4e;
    short sb50;
    char padb52[0x16];
    float fb68;
    char padb6c[0x4c];
    float fbb8;
    float fbbc;
    char padbc0[0x8];
    float fbc8;
    char padbcc[0x4];
    float steer;
    float outA;
    float outB;
    char padbdc[0x4a];
    unsigned short timer;
    char padc28[0x4];
    short slide;
    short prevSlide;
    char padc30[0x6];
    unsigned char gear;
    char padc37[0x25];
    unsigned c5c0 : 9;
    unsigned c5c9 : 1;
    unsigned c5c10 : 1;
    unsigned c5c11 : 2;
    unsigned c5c13 : 1;
    unsigned c5c14 : 18;
    char padc60[0xb4];
    int fd14;
    char padd18[0x8];
    unsigned char d20;
    char pad_d21;
    signed char bd22;
    signed char bd23;
    float fd24;
    Vec3_46e250 fd28;
    short sd34;
    signed char bd36;
    char padd37[0xf];
    short sd46;
    char padd48[0x48];
    int fd90;
    int fd94;
    char padd98[0xc];
    signed char bda4;
    char padda5[0xf];
    float fdb4;
    char paddb8[0x34];
    int fdec;
    int fdf0;
    int fdf4;
    int fdf8;
    char paddfc[0x8];
    float fe04;
    char pade08[0x64];
    float fe6c;
    char pade70[0x1c4];
    Vec3_46e250 f1034;
    Vec3_46e250 f1040;
    char pad104c[0x28];
    Vec3_46e250 f1074;
};

struct Mask_46c7e0
{
    char pad0[0xb];
    unsigned char bits;
};

struct Table_473460
{
    char pad0[0xe];
    short vals[1];
};

struct Ai_4764d0
{
    char pad0[0x3c];
    int target;
    float best;
    char pad44[0x30];
    unsigned char gear;
};

struct Gap_471380
{
    char pad0[0x8];
    short gap;
};

struct Grip_474990
{
    unsigned short start;
    unsigned short end;
    int track;
    float f8;
    float fc;
    float f10;
    float f14;
    float f18;
    float f1c;
};

struct GripList_474990
{
    int key;
    Grip_474990 *grips;
};

struct Course_474990
{
    char pad0[0x44];
    GripList_474990 **grips;
};

struct Hit_474e70
{
    Vec3_46e250 pos;
    float w;
    int f10;
};

struct Node_474e70
{
    int bone;
    char pad4[0x6];
    signed char lane;
};

struct Gear_474f10
{
    char pad0[0x64];
    float speed;
};

struct Wheel_4f6ac0
{
    int active;
    char pad4[0x8];
    Vec3_46e250 contact;
    Vec3_46e250 from;
    Vec3_46e250 to;
    int pad30;
};

struct Wheels_4f6ac0
{
    char pad0[0x8];
    Wheel_4f6ac0 w[4];
};

struct Slot_479360
{
    Car_46c6e0 *car;
    char pad4[0x38];
};

struct Rank_4755c0
{
    int track;
    int f60;
    short seg;
    signed char lane;
    char pad7;
    int f68;
};

struct Global_7f9460
{
    int FUN_55a930();
};

struct Surface_4f65d0
{
    char pad0[0x11];
    char kind;
};

struct Wheel_4f6640
{
    int id;
    float load;
    char pad8[0x2c];
};

struct Side_4f6640
{
    Wheel_4f6640 w[4];
    int pad;
};

struct Curve_4a3260
{
    float value;
    char pad4[0x48];
};

float FUN_449390(float x);
float __fastcall FUN_4493a0(int v);
void FUN_46c5b0(float steer, int gear, int bit, int *a, int *b, int *c, float *d, int *e, float *f);
extern int g_80fb14;
extern float *g_64def0;
float FUN_46e250(Car_46c6e0 *target, Car_46c6e0 *car);
int FUN_44dc50(int key);
int FUN_44dc50_opaque(int key);
void FUN_40f050(Vec3_46e250 *out, const Vec3_46e250 *v, float s);
int FUN_44f0f0(int type, unsigned short code);
int FUN_46c4e0(unsigned int i);
extern int g_7f95fc;
extern int g_804350;
extern unsigned short g_800d2c_counts[6];
extern short g_804388;
void *FUN_44bec0();
void FUN_409f90(const void *m);
void FUN_40a240();
void FUN_40a7d0(Vec3_46e250 *out, const Vec3_46e250 *v);
void FUN_40a010();
extern Car_46c6e0 *g_799d18;
int FUN_44fdf0();
void FUN_502420(Car_46c6e0 *car);
extern int g_6a4e2c[];
extern Course_474990 *g_80fb0c;
float FUN_40eeb0(Vec3_46e250 *v);
void FUN_40ef10(Vec3_46e250 *a, const Vec3_46e250 *b);
bool FUN_470120(int, int, int, int, Hit_474e70 *);
void *FUN_44bed0(int);
void FUN_40ef00(Vec3_46e250 *v);
float FUN_449380(float x);
void FUN_40efa0(Vec3_46e250 *out, const Vec3_46e250 *a, const Vec3_46e250 *b);
float FUN_40f0e0(const Vec3_46e250 *v);
void FUN_40f1f0(Vec3_46e250 *out, const Vec3_46e250 *a, const Vec3_46e250 *dir);
int FUN_43eb60(int flags, Vec3_46e250 *pos, int *index, int a, int b);
extern short *g_780228[];
extern unsigned short g_5b3de4_sizes[];
extern Slot_479360 g_799b38_slots[];
float FUN_40f140(const Vec3_46e250 *a, const Vec3_46e250 *b);
void FUN_409f30();
void FUN_40a820(Vec3_46e250 *out, const Vec3_46e250 *v);
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
float FUN_40efd0(const Vec3_46e250 *a, const Vec3_46e250 *b);
int FUN_46f990(int *a, int *b);
int FUN_4a3f80(Car_46c6e0 *car, int v);
void FUN_43d390(int i, int bone, Vec3_46e250 *out);
float FUN_449330(float y, float x);
int __stdcall FUN_4493b0(float x);
extern const Vec3_46e250 g_5b4420;
void FUN_504e70(Car_46c6e0 *car);
int FUN_46e4b0(Car_46c6e0 *car);
void FUN_4a2650(Car_46c6e0 *car);
void FUN_4a2910(Car_46c6e0 *car);
void FUN_4a4710(Car_46c6e0 *car);
extern Global_7f9460 g_7f9460;
extern unsigned int g_5e0a78[][4];
void FUN_424940(unsigned int id);
void FUN_40a170(void *m);
void FUN_40a220(void *m);
void FUN_517010(Body_4a69f0 *b, void *force, void *point, int mode);
extern float g_5c35f0[];
extern float g_7162c4;
void FUN_5180b0(Body_4a69f0 *b);
void FUN_518010(Body_4a69f0 *b);
void FUN_409ef0();
void FUN_516e10(Body_4a69f0 *b);
void FUN_40a020();
void FUN_40a0d0(void *m);
void FUN_40a270(const Vec3_46e250 *v);
extern Body_4a69f0 g_82e7f0;
void FUN_4a5830();
void FUN_519300(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_47f260(int, int, int, void *);
extern char g_83db70[];
int FUN_44c2c0();
int FUN_480220(Car_46c6e0 *car, int, int);
extern int g_841f70[];
void FUN_4f6e40(Car_46c6e0 *car);
void FUN_46ba20(Car_46c6e0 *car);
void FUN_46bbc0(Car_46c6e0 *car);
void FUN_4a2ee0(Car_46c6e0 *car);
float FUN_449360(float x);
extern int g_841f90[];
void FUN_4401d0(int id);
void FUN_449800(float *out, const Vec3_46e250 *v);
void *FUN_40a060(void *m);
int FUN_44c940(int key);
extern int g_680bd4[];
unsigned char FUN_456d60();
void FUN_4a0320(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_4a08f0(Body_4a69f0 *b, Car_46c6e0 *car);
void FUN_4a0200(Body_4a69f0 *b, Car_46c6e0 *car);
void FUN_40f280(void *out, const void *a, const void *b);
extern int g_78026c;
int FUN_49eed0();
short FUN_49b2d0();
short FUN_49b2d0_opaque();
extern int g_841b40_tbl[];
int FUN_480990(Car_46c6e0 *car, int slot, int n);
extern Vec3_46e250 g_82ee18;
void FUN_40a0a0();
void FUN_40a100(void *m);
void FUN_487740(Car_46c6e0 *car);
void FUN_502c90(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_4a4010(Car_46c6e0 *car);
void FUN_5170d0(Body_4a69f0 *b);
void FUN_519830(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_4a1b70(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_4a1a90(Car_46c6e0 *car, Body_4a69f0 *b);
void FUN_4a63c0(Body_4a69f0 *b, Car_46c6e0 *car);
void FUN_4a65c0(Body_4a69f0 *b, Car_46c6e0 *car);
void FUN_4a1140(Body_4a69f0 *b, Car_46c6e0 *car);
void FUN_4a1680(Body_4a69f0 *b, Car_46c6e0 *car);
void FUN_40eff0(Vec3_46e250 *out, const Vec3_46e250 *a, const Vec3_46e250 *b);
void FUN_40a8a0(Vec3_46e250 *out, const Vec3_46e250 *v);
float FUN_449370(float x);
extern const float g_628254;
void FUN_4a2400(Car_46c6e0 *car);
void FUN_4a25f0(Car_46c6e0 *car);
void FUN_4a45f0(Car_46c6e0 *car);
void FUN_4a7690(Car_46c6e0 *car, int slot, int mode);

void FUN_46c6e0(Car_46c6e0 *car)
{
    struct
    {
        float d;
        int b;
        int a;
        int e;
        int c;
        float f;
    } o;
    FUN_46c5b0(car->steer, car->gear, car->b25, &o.a, &o.b, &o.c, &o.d, &o.e, &o.f);
    car->outA = o.d;
    car->b9 = o.c;
    car->b10 = o.e;
    car->b12 = o.a;
    car->b16 = o.b;
    car->outB = o.f;
}

void FUN_46c780(Car_46c6e0 *car, int index, float scale)
{
    if (car->fl5 && g_80fb14)
    {
        float v = g_64def0[index] * scale + car->steer;
        if (v > 1.0f)
            v = 1.0f;
        else if (0.0f > v)
            v = 0.0f;
        car->steer = v;
        FUN_46c6e0(car);
    }
}
KEEP_FUNCTION(FUN_46c780)

inline
int FUN_46c7e0(Car_46c6e0 *car, Mask_46c7e0 *m, char bit)
{
    if (car && g_80fb14 && car->fl5)
        return 0;
    return (1 << bit) & m->bits;
}

// NONMATCHING: register-convention callee (ebx car, edi/esi outputs): code matches, registers wait for callers 473d10/478b90
void FUN_46d0c0(Car_46c6e0 *car, char *mode, char *next)
{
    if (car->track)
    {
        if (car->f60 == 100)
            goto clear;
    }
    else
    {
        if (!FUN_44f0f0(FUN_44dc50(car->f68), car->seg))
        {
            *mode = 0;
            *next = 5;
            return;
        }
        if (car->lane < 3)
        {
        clear:
            *mode = 0;
            *next = 2;
            return;
        }
    }
    *mode = 3;
    *next = 5;
}

void FUN_473460(Table_473460 *t, Car_46c6e0 *car)
{
    car->f38 = 0;
    car->f1c4 = (float)t->vals[car->kind] * 0.00461424887f;
    if (g_7f95fc)
        car->f1c4 = (float)FUN_46c4e0(car->id - 8) * 0.00461424887f + car->f1c4;
}

void FUN_470a30(Car_46c6e0 *car, int v, Mask_46c7e0 *m)
{
    if (!(1.0f > car->fb08))
    {
        if (!FUN_46c7e0(car, m, car->lane))
            return;
    }
    car->c5c10 = 0;
    car->c5c9 = 1;
    car->fb14 = v;
    car->fb18 = v;
    car->sb50 = 0;
    g_804350 = 0;
}

void FUN_470ab0(Car_46c6e0 *car, int v, Mask_46c7e0 *m)
{
    if (!(car->fb08 > -1.0f))
    {
        if (!FUN_46c7e0(car, m, car->lane))
            return;
    }
    car->c5c9 = 0;
    car->c5c10 = 1;
    car->fb14 = v;
    car->fb18 = v;
    car->sb50 = 0;
    g_804350 = 0;
}

char FUN_4734c0(char n)
{
    int ahead = 0;
    char i;
    for (i = n; i < 6; i++)
        ahead += g_800d2c_counts[i];
    float a = (float)ahead / (float)(6 - n);
    int behind = 0;
    for (i = n; i >= 0; i--)
        behind += g_800d2c_counts[i];
    float b = (float)behind / (float)(n + 1);
    if (a > b)
        return -1;
    return 1;
}

void FUN_4764d0(Ai_4764d0 *ai, Car_46c6e0 *car, float x)
{
    float v = x - 10.0f - 1.0f - (float)(ai->gear - car->gear) * 0.0f;
    if (v > 0.0f && ai->best > v)
    {
        if (g_804388 > 0)
        {
            short h = g_804388 >> 1;
            if (!(ai->best - v < (float)h))
                return;
        }
        ai->best = v;
        ai->target = (unsigned short)v;
    }
}

// NONMATCHING: EXE keeps the track/lane loads after the flags and f60 stores; our build hoists them above (same code otherwise)
void FUN_470930(Car_46c6e0 *car)
{
    car->fl24 = 0;
    car->fl25 = 1;
    if (!car->track)
        return;
    if (car->seg <= 7 && !car->fl17 && car->f280 >= 0)
        return;
    Vec3_46e250 local;
    FUN_409f90(FUN_44bec0());
    FUN_40a240();
    FUN_40a7d0(&local, &car->pos);
    FUN_40a010();
    if (0.0f >= local.x)
    {
        car->fl24 = 0;
        car->fl25 = 0;
        car->f60 = 100;
        if (car->lane >= 0 && car->lane <= 2)
            return;
        if (car->lane >= 6 && car->lane <= 8)
            return;
        if (car->fl5 && g_80fb14)
            return;
        car->lane = 2;
    }
    else
    {
        car->fl25 = 0;
        car->fl24 = 1;
        car->f60 = 101;
        if (car->lane >= 3 && car->lane <= 5)
            return;
        if (car->lane >= 9 && car->lane <= 11)
            return;
        if (car->fl5 && g_80fb14)
            return;
        car->lane = 3;
    }
    car->fb08 = 0.0f;
    car->fb00 = 0.0f;
    car->fb04 = 0.0f;
}

int FUN_471380(Car_46c6e0 *car, char lane, Gap_471380 *g)
{
    float x = (float)lane * 4.0f;
    if (car->track && car->lane >= 3 && 20.0f > car->f268 - car->f264)
        x -= 12.0f;
    Car_46c6e0 *p = g_799d18;
    if (p->lane < 0)
        return 1;
    if ((int)(fabs(x - p->f268) * 0.25f) > 1)
        return 1;
    if (!(fabs(x - p->f268) < fabs(car->f268 - p->f268)))
        return 1;
    float d = FUN_46e250(p, car);
    float lim = (float)g->gap;
    if (car->fl5 && g_80fb14)
        lim = 8.0f;
    if (d > 4.0f && lim > d)
        return 0;
    return 1;
}

char FUN_4714d0(Car_46c6e0 *other, Car_46c6e0 *car, char lo, char hi)
{
    char lane = car->lane;
    if ((int)(fabs(car->f268 - other->f268) * 0.25f) == 0)
    {
        Car_46c6e0 *p = g_799d18;
        if ((int)(fabs(car->f268 - p->f268) * 0.25f) == 0)
        {
            if (lane > (lo + hi) / 2)
                lane--;
            else
                lane++;
        }
        else if (car->f268 > p->f268)
        {
            if (lane >= hi)
                lane--;
            else
                lane++;
        }
        else
        {
            if (lane > lo)
                lane--;
            else
                lane++;
        }
    }
    else if (car->f268 > other->f268)
    {
        if (lane < hi)
            lane++;
    }
    else
    {
        if (lane > lo)
            lane--;
    }
    return lane;
}

static inline int random_474d30()
{
    g_6a4e2c[0] = (unsigned short)(g_6a4e2c[0] * 0x5e5 + 0x29);
    return g_6a4e2c[0];
}

// NONMATCHING: two left: s -= (short)(c * 500.0f) always becomes add of c*-500 here (EXE sub with +500 const, extern const puts the constant first), and the last max-select uses cmov where the EXE branches
void FUN_474990(Car_46c6e0 *car)
{
    float a = 1.0f;
    float b = 1.0f;
    float c = 1.0f;
    float e = 1.0f;
    float d = 1.0f;
    float f = 0.0f;
    if ((car->f8 & 0x80000000) && car->b27 && g_80fb0c && g_80fb0c->grips)
    {
        GripList_474990 *list = *g_80fb0c->grips;
        if (list)
        {
            Grip_474990 *found = 0;
            for (; !found && list->key >= 0; list++)
            {
                if (list->key == FUN_44dc50_opaque(car->f68))
                {
                    Grip_474990 *g = list->grips;
                    for (; g->start != 0xffff; g++)
                    {
                        if (g->track == car->track && car->seg >= g->start && car->seg <= g->end)
                        {
                            found = g;
                            break;
                        }
                    }
                }
            }
            if (found)
            {
                if (found->f8 != 0.0f)
                    a = found->f8;
                if (found->fc != 0.0f)
                    b = found->fc;
                if (found->f10 != 0.0f)
                    d = found->f10;
                if (found->f14 != 0.0f)
                    c = found->f14;
                if (found->f18 != 0.0f)
                    e = found->f18;
                if (found->f1c != 0.0f)
                    f = found->f1c;
            }
        }
    }
    if ((car->f8 & 0x80000000) && car->b27)
    {
        short v1 = (short)((float)car->s162 * b);
        short m = abs(v1);
        float k = FUN_449390(car->fbbc) * car->f1c4;
        float sign = 0.0f > car->fbbc ? -1.0f : 1.0f;
        short v2 = (short)((float)(short)(f * 1152.0f) * sign * k);
        short m2 = abs(v2);
        k = FUN_449390(car->fbb8) * car->f1c4;
        sign = 0.0f > car->fbb8 ? -1.0f : 1.0f;
        short v3 = (short)(sign * k);
        short m3 = abs(v3);
        if (m3 > m2)
        {
            v2 = v3;
            m2 = m3;
        }
        if (m2 > m)
            m = m2;
        else
            v2 = v1;
        if (m > (short)(a * 2048.0f))
        {
            short lim = -m - (short)(e * -12288.0f);
            short s = car->slide;
            if (v2 > 0)
            {
                lim = -lim;
                if (s < lim)
                    car->slide = lim;
                else
                {
                    s -= (short)(c * 500.0f);
                    car->slide = s;
                    if (s < lim)
                        car->slide = lim;
                }
            }
            else
            {
                if (s > lim)
                    car->slide = lim;
                else
                {
                    s -= (short)(c * -500.0f);
                    car->slide = s;
                    if (s > lim)
                        car->slide = lim;
                }
            }
            goto done;
        }
    }
    {
        short step = (short)(d * 200.0f);
        short s = car->slide;
        if (s != 0)
        {
            if (s < 0)
            {
                s += step;
                car->slide = s;
                if (s > 0)
                    car->slide = 0;
            }
            else
            {
                s -= step;
                car->slide = s;
                if (s < 0)
                    car->slide = 0;
            }
        }
    }
done:
    if (car->slide != 0 || FUN_449390(FUN_4493a0(car->s162) * 0.00549316406f) > 25.0f)
        car->b20 = 1;
    else
        car->b20 = 0;
}

// NONMATCHING: register choice only (rand temp in ecx, f208 copy in edx); caller 47e4a0 not written yet
void FUN_474d30(Car_46c6e0 *car)
{
    if (car->timer > 0)
    {
        car->timer--;
        FUN_474990(car);
        return;
    }
    if (car->f208 > car->f1d8 && (unsigned int)FUN_44fdf0() > 900)
    {
        if (car->fbc8 > (float)random_474d30() * 1.52590219e-05f && !car->b8_16)
        {
            car->timer = 120;
            FUN_474990(car);
            return;
        }
    }
    car->f1d8 = car->f208;
    FUN_502420(car);
    FUN_474990(car);
}

void FUN_474dd0(Vec3_46e250 *from, Vec3_46e250 *to, float *outX, float *outZ, float dist)
{
    Vec3_46e250 side;
    side.x = from->z - to->z;
    side.y = 0.0f;
    side.z = to->x - from->x;
    if (FUN_40eeb0(&side) == 0.0f)
        side.x = dist;
    else
        FUN_40f050(&side, &side, dist);
    FUN_40ef10(&side, to);
    *outX = side.x;
    *outZ = side.z;
}

void FUN_474e70(Vec3_46e250 *out, Car_46c6e0 *car, float dist, Node_474e70 *n)
{
    float x;
    float z;
    Hit_474e70 hit;
    if (1.1920929e-07f > FUN_449390(dist))
        return;
    if (!FUN_470120(car->track, car->d20, n->lane, car->seg, &hit))
        return;
    FUN_409f90(FUN_44bed0(n->bone));
    FUN_40a7d0(&hit.pos, &hit.pos);
    FUN_40a010();
    FUN_474dd0(&hit.pos, out, &x, &z, dist);
    out->x = x;
    out->z = z;
}

int FUN_474f10(Gear_474f10 *g, Car_46c6e0 *car)
{
    float a = FUN_449390(g->speed);
    if (0.18456995f > car->f1c4)
        return 2;
    if (0.36913991f > car->f1c4)
        return 3;
    if (0.73827982f > car->f1c4)
        return 4;
    if (1.29198968f > car->f1c4)
        return 5;
    float t = ((car->f1c4 - 1.29198968f) * 216.720001f) * 0.2f;
    float k;
    if (180.0f >= a)
        k = 1.0f;
    else if (a >= 280.0f)
        k = 0.0f;
    else
        k = (100.0f - (a - 180.0f)) * 0.01f;
    return (unsigned int)(k * t) + 5;
}

void FUN_4f6820(Car_46c6e0 *car)
{
    if (car->fl0 && (car->f2f0 & 1) && (car->f2f0 & 0x7c) == 0x1c && !(1.38427460f >= car->f1c4))
    {
        Vec3_46e250 v;
        v.x = car->vel.x;
        v.y = car->vel.y;
        v.z = car->vel.z;
        FUN_40ef00(&v);
        FUN_40f050(&v, &v, 1.38427460f);
        car->vel.x = v.x;
        car->vel.y = v.y;
        car->vel.z = v.z;
        car->f1c4 = FUN_449380(v.x * v.x + v.y * v.y + v.z * v.z);
    }
}

float FUN_4f68f0(Car_46c6e0 *a, Car_46c6e0 *b)
{
    Vec3_46e250 dv;
    Vec3_46e250 dp;
    Vec3_46e250 proj;
    dv.x = a->vel.x - b->vel.x;
    dv.y = a->vel.y - b->vel.y;
    dv.z = a->vel.z - b->vel.z;
    FUN_40efa0(&dp, &b->pos, &a->pos);
    FUN_40f1f0(&proj, &dv, &dp);
    return FUN_40f0e0(&proj);
}

void FUN_4f6960(Car_46c6e0 *a, Car_46c6e0 *b, float *along, float *across)
{
    Vec3_46e250 v;
    Vec3_46e250 d;
    v.x = a->vel.x;
    v.z = a->vel.z;
    FUN_40efa0(&d, &b->pos, &a->pos);
    FUN_40eeb0(&v);
    FUN_40eeb0(&d);
    *along = d.x * v.x + d.z * v.z;
    *across = d.x * v.z - d.z * v.x;
}

// NONMATCHING: loop over the four wheels: EXE keeps the counter in memory and the pointer on the 'to' field; pointer and index loops tried
int FUN_4f6ac0(Wheels_4f6ac0 *ws, Vec3_46e250 *out, Vec3_46e250 *contact)
{
    int found = 0;
    Vec3_46e250 d;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
    Wheel_4f6ac0 *w = ws->w;
    for (int n = 4; n; n--, w++)
    {
        if (!w->active)
            continue;
        if (!found)
        {
            FUN_40efa0(out, &w->from, &w->to);
            found = 1;
        }
        else
        {
            FUN_40efa0(&d, &w->from, &w->to);
            if (!(FUN_40f0e0(&d) > FUN_40f0e0(out)))
                continue;
            *out = d;
        }
        *contact = w->contact;
    }
    return found;
}

void FUN_4f69f0(Car_46c6e0 *car)
{
    if (car->fl1)
        return;
    int old = car->track;
    int t = FUN_43eb60(0x100, &car->pos, &car->f230, 0, 0);
    car->track = t;
    short seg;
    if (car->f230 == -1)
        seg = 0;
    else
        seg = g_780228[t][car->f230];
    car->seg = seg;
    if (t != old)
        car->f60 = t ? 100 : 0;
    if (car->sb4e == 0)
    {
        Group_4f69f0 *groups = (Group_4f69f0 *)car->f378;
        for (int i = 0; i < car->b335; i++)
        {
            for (unsigned char j = 0; j < 4; j++)
            {
                if (groups[i].side[0].c[j].active && groups[i].side[0].c[j].kind == 3)
                    car->sb4e = 60;
                if (groups[i].side[1].c[j].active && groups[i].side[1].c[j].kind == 3)
                    car->sb4e = 60;
            }
        }
    }
}

// Signed distance from car to target along car's heading.
// NONMATCHING: only the final fmul is scheduled before the add esp,0x14 (EXE after); d*=, t*d, d*t, extra temps all give the same
float FUN_46e250(Car_46c6e0 *target, Car_46c6e0 *car)
{
    float d = FUN_40f140(&car->pos, &target->pos);
    d -= (float)(g_5b3de4_sizes[car->kind] - 1) * 20.0f;
    if (0.1f > d)
        return d;
    Vec3_46e250 fwd;
    fwd.y = 0.0f;
    fwd.x = 0.0f;
    fwd.z = -1.0f;
    FUN_409f30();
    FUN_40a410(FUN_4493a0(car->rotY) * 9.58738019e-05f);
    FUN_40a3e0(FUN_4493a0(car->rotX) * 9.58738019e-05f);
    FUN_40a440(FUN_4493a0(car->rotZ) * 9.58738019e-05f);
    FUN_40a820(&fwd, &fwd);
    FUN_40a010();
    Vec3_46e250 dir;
    FUN_40efa0(&dir, &car->pos, &target->pos);
    FUN_40f050(&dir, &dir, 1.0f / d);
    d *= FUN_40efd0(&fwd, &dir);
    return d;
}

int __cdecl FUN_479360(const void *pa, const void *pb)
{
    Car_46c6e0 *a = g_799b38_slots[*(const int *)pa].car;
    Car_46c6e0 *b = g_799b38_slots[*(const int *)pb].car;
    int r = FUN_46f990(&a->track, &b->track);
    int ret;
    if (r < 0)
        ret = 1;
    else if (r > 0)
        ret = -1;
    else if (0.0f > FUN_46e250(b, a))
        ret = 1;
    else
        ret = -1;
    return ret;
}
KEEP_FUNCTION(FUN_479360)

void FUN_4755c0(Car_46c6e0 *car)
{
    car->prevPos = car->pos;
    car->prevSpeed = car->f1c4;
    car->prevRotX = car->rotX;
    car->prevRotY = car->rotY;
    car->prevRotZ = car->rotZ;
    *(Rank_4755c0 *)car->prevRank = *(Rank_4755c0 *)&car->track;
    car->f1040 = car->f2d8;
    car->f1034 = car->f2e4;
    car->prevSlide = car->slide;
}

void FUN_46e740(Car_46c6e0 *car)
{
    if (!FUN_4a3f80(car, car->f1c0))
        return;
    FUN_43d390(car->f230, car->track, &car->f1074);
    FUN_409f30();
    FUN_40a410(FUN_4493a0(-(car->rotY + car->slide)) * 9.58738019e-05f);
    Vec3_46e250 v;
    FUN_40a820(&v, &car->f1074);
    FUN_40a010();
    car->rotX = FUN_4493b0(FUN_449330(v.z, FUN_449380(v.x * v.x + v.y * v.y)) * 10430.3779f);
    float a = -FUN_449330(v.x, v.y);
    car->rotZ = FUN_4493b0(a * 10430.3779f);
}

void FUN_475670(Car_46c6e0 *car)
{
    car->pos = g_5b4420;
    car->prevPos = g_5b4420;
    car->prevRotY = car->rotY;
    car->rotY += 100;
    car->fl17 = 0;
    FUN_504e70(car);
    if (car->track || (!(car->f300 >= -100.0f) && car->f320 != 0 && car->f320 != 1) || !FUN_46e4b0(car))
        FUN_46e740(car);
    FUN_4a2650(car);
    FUN_4a2910(car);
    FUN_4a4710(car);
}
KEEP_FUNCTION(FUN_475670)

void FUN_4754f0(Car_46c6e0 *car)
{
    if (car->f2f0 & 2)
    {
        car->fd24 = 0.0f;
        return;
    }
    if (car->f1c4 >= 1.29198968f)
    {
        float a = FUN_449390(FUN_4493a0(car->sd34) * 0.00549316406f);
        float lim = 5.0f;
        if (!(a >= 5.0f))
            lim = a;
        float d = lim * 0.240000010f - car->fd24;
        if (d > 0.01f)
            d = 0.01f;
        else if (-0.01f > d)
            d = -0.01f;
        float v = car->fd24 + d;
        car->fd24 = v;
        if (v > 1.5f)
            car->fd24 = 1.5f;
        else if (0.0f > v)
            car->fd24 = 0.0f;
    }
}

void FUN_4f65d0(Surface_4f65d0 *s, Car_46c6e0 *car, int sound)
{
    int k;
    if (s->kind != 0x1f)
    {
        if (s->kind > 0x26 && s->kind <= 0x2b)
            k = 1;
        else
            k = 0;
    }
    else
        k = 2;
    if (g_7f9460.FUN_55a930() && (car->fd14 == 3 || car->fd14 == 2))
        return;
    if (car->bd22 > 0)
        return;
    FUN_424940(g_5e0a78[sound][k]);
    car->bd22 = 60;
}

void FUN_4f67a0(Car_46c6e0 *car, int sound)
{
    if (car->bd22 > 0)
        return;
    if (-100.0f > car->f300)
        return;
    int k;
    switch (car->f31c)
    {
    case 1:
        k = 2;
        break;
    case 2:
        k = 1;
        break;
    default:
        k = 0;
        break;
    }
    if (g_7f9460.FUN_55a930() && (car->fd14 == 3 || car->fd14 == 2))
        return;
    FUN_424940(g_5e0a78[sound][k]);
    car->bd22 = 60;
}

#define SIDES_4f6640(car) ((Side_4f6640 *)(car)->f378)

// NONMATCHING: code matches; LTCG puts the first output in ebx and the second on the stack, the EXE the reverse; callers 4f6fe0/4f76e0 not written yet
void FUN_4f6640(Car_46c6e0 *car, char *b, char *a, char *c)
{
    if (car->f514 || car->f518)
    {
        *a = -1;
        *b = -1;
        *c = car->f514 ? 1 : -1;
        return;
    }
    if (car->f51c || car->f520)
    {
        *a = 1;
        *b = 1;
        *c = car->f520 ? 1 : -1;
        return;
    }
    int side;
    int j;
    for (side = 0; side < 2; side++)
    {
        for (j = 0; j < 4; j++)
        {
            if (SIDES_4f6640(car)[side].w[j].id != -1)
                goto found;
        }
    }
    *a = 0;
    *b = 1;
    *c = 1;
    return;
found:
    if (SIDES_4f6640(car)[side].w[j].id == 0)
    {
        *a = -1;
        *b = -1;
        if (0.5f >= SIDES_4f6640(car)[side].w[j].load)
            *c = 1;
        else
            *c = -1;
    }
    else if (SIDES_4f6640(car)[side].w[j].id == 2)
    {
        *a = 1;
        *b = 1;
        if (0.5f >= SIDES_4f6640(car)[side].w[j].load)
            *c = 1;
        else
            *c = -1;
    }
    else
    {
        *a = 0;
        if (0.5f >= SIDES_4f6640(car)[side].w[j].load)
            *b = -1;
        else
            *b = 1;
        *c = SIDES_4f6640(car)[side].w[j].id == 3 ? 1 : -1;
    }
}

void FUN_49fd50(Body_4a69f0 *b, Car_46c6e0 *car)
{
    FUN_40a170(b->f10);
    FUN_40a220(b->f1e0);
    Wheel_4a69f0 **w = b->wheels;
    for (int n = 4; n; n--, w++)
    {
        Wheel_4a69f0 *e = *w;
        Vec3_46e250 p;
        FUN_40a7d0(&p, &e->pos);
        Vec3_46e250 f;
        f.z = 0.0f;
        f.x = 0.0f;
        f.y = e->f24;
        if (car->b283 > 0 && 0.0f > f.y)
            f.y = 0.0f;
        FUN_40a820(&f, &f);
        FUN_517010(b, &f, &p, 3);
    }
}

void FUN_49fe00(Car_46c6e0 *car, Body_4a69f0 *b)
{
    car->f224 = 1.0f;
    Vec3_46e250 v = *(Vec3_46e250 *)&b->vel;
    float s = FUN_40eeb0(&v);
    float k = (((((s * s) * car->params->f19d4) * car->params->f1988) * 0.0600224324f) * (1.0f - car->fe6c));
    if (k > 0.0f)
    {
        Vec3_46e250 p = *(Vec3_46e250 *)&b->pos;
        FUN_40f050(&v, &v, 0.0f - k);
        FUN_517010(b, &v, &p, 1);
    }
}

// NONMATCHING: the two vector scalings: the EXE multiplies the scale register by the stack copy (movaps xmm1,xmm0; mulss xmm1,[v.x]), every form here loads v.x first
void FUN_49fed0(Body_4a69f0 *b, Car_46c6e0 *car)
{
    float k = 0.0f;
    if (car->b282 > 0)
    {
        unsigned char n = car->b282--;
        if (n > 4)
            n = 4;
        k = g_5c35f0[n] * car->params->mass * 4.0f;
    }
    float f = g_7162c4;
    Vec3_46e250 v = *(Vec3_46e250 *)&b->vel;
    v.x = f * v.x;
    v.y = f * v.y;
    v.z = f * v.z;
    float len = FUN_40f0e0(&v);
    float m = 0.138427466f > len ? 0.138427466f : len;
    float s = 0.0f - k / m;
    Vec3_46e250 p = *(Vec3_46e250 *)&b->pos;
    v.x = s * v.x;
    v.y = s * v.y;
    v.z = s * v.z;
    FUN_517010(b, &v, &p, 1);
}

// NONMATCHING: car argument: the EXE passes it on the stack, LTCG gives it ecx here; callers 4a7690/4a8100 not written yet
void FUN_4a61f0(Body_4a69f0 *b, Car_46c6e0 *car)
{
    DVec3_4a61f0 zero(0.0f, 0.0f, 0.0f);
    b->f74 = zero;
    b->f68 = zero;
    FUN_49fd50(b, car);
    FUN_49fe00(car, b);
    FUN_49fed0(b, car);
    DVec3_4a61f0 p = b->pos;
    DVec3_4a61f0 g;
    g.z = 0.0f;
    g.x = 0.0f;
    g.y = 0.0f - b->f98;
    FUN_517010(b, &g, &p, 3);
    FUN_518010(b);
    FUN_5180b0(b);
    b->f22c = b->f74;
    b->f238 = b->f68;
}

void FUN_4a1fc0(Body_4a69f0 *b)
{
    int *n = &b->f68c;
    *n = 4;
    Vec3_46e250 *c = b->corners;
    c[0].x = b->f674 - b->f220;
    c[0].y = b->f67c - b->f224;
    c[0].z = b->f684 - b->f228;
    c[1].x = b->f678 - b->f220;
    c[1].y = b->f67c - b->f224;
    c[1].z = b->f684 - b->f228;
    c[2].x = b->f674 - b->f220;
    c[2].y = b->f67c - b->f224;
    c[2].z = b->f688 - b->f228;
    c[3].x = b->f678 - b->f220;
    c[3].y = b->f67c - b->f224;
    c[3].z = b->f688 - b->f228;
}

void FUN_4a1e80(Car_46c6e0 *car, Body_4a69f0 *b)
{
    float x = b->f220;
    float y = b->f224;
    float z = 0.0899999738f - b->f228;
    b->w[0].pos.x = car->params->f17c * -0.5f - x;
    b->w[1].pos.x = car->params->f17c * 0.5f - x;
    b->w[2].pos.x = car->params->f1c8 * -0.5f - x;
    b->w[3].pos.x = car->params->f1c8 * 0.5f - x;
    b->w[0].pos.y = b->w[1].pos.y = car->params->f390 - y;
    b->w[2].pos.y = b->w[3].pos.y = car->params->f3dc - y;
    b->w[0].pos.z = b->w[1].pos.z = z - car->params->f130 * 0.5f;
    b->w[2].pos.z = b->w[3].pos.z = car->params->f130 * 0.5f + z;
}

void FUN_4a6840(Car_46c6e0 *car, Body_4a69f0 *b)
{
    b->f98 = car->params->mass;
    b->fa0 = b->f98 * car->params->f4c;
    b->fa4 = b->f98 * car->params->f98;
    b->fa8 = b->f98 * car->params->fe4;
    b->invMass = 1.0f / car->params->mass;
    b->fac = b->invMass / car->params->f4c;
    b->fb0 = b->invMass / car->params->f98;
    b->fb4 = b->invMass / car->params->fe4;
    Params_4a69f0 *p = car->params;
    float z = p->f130 / (p->f214 + 1.0f) - p->f130 * 0.5f + 0.0899999738f;
    b->f220 = 0.0f;
    b->f224 = car->params->f260;
    b->f228 = z;
    FUN_4a1e80(car, b);
    float w = FUN_449390(car->params->f1ab8);
    b->f678 = w;
    b->f674 = -w;
    b->f67c = car->params->f1b04;
    b->f680 = car->params->f1b50;
    b->f684 = car->params->f1b9c;
    b->f688 = car->params->f1be8;
}

void FUN_4a69f0(Car_46c6e0 *car, Body_4a69f0 *b)
{
    FUN_409ef0();
    for (char *p = (char *)b; p < (char *)(b + 1); p++)
        *p = 0;
    FUN_516e10(b);
    b->w[0].f0 = 0;
    b->w[1].f0 = 0;
    b->w[2].f0 = 0;
    b->w[3].f0 = 0;
    b->wheels[0] = &b->w[0];
    b->wheels[1] = &b->w[1];
    b->wheels[2] = &b->w[2];
    b->wheels[3] = &b->w[3];
    float ratio = car->params->f214;
    float front = car->params->mass / (1.0f / ratio + 1.0f) * 0.5f;
    b->w[1].f24 = front;
    b->w[1].f34 = front;
    b->w[1].f38 = front;
    b->w[0].f24 = front;
    b->w[0].f34 = front;
    b->w[0].f38 = front;
    float rear = car->params->mass / (ratio + 1.0f) * 0.5f;
    b->w[3].f24 = rear;
    b->w[3].f34 = rear;
    b->w[3].f38 = rear;
    b->w[2].f24 = rear;
    b->w[2].f34 = rear;
    b->w[2].f38 = rear;
    float spin = car->f1c4 * 60.2000008f;
    b->w[3].fd4 = spin;
    b->w[2].fd4 = spin;
    b->w[1].fd4 = spin;
    b->w[0].fd4 = spin;
    spin = car->f1c4 / car->params->fb48 * 60.2000008f;
    b->w[1].fd8 = spin;
    b->w[0].fd8 = spin;
    spin = car->f1c4 / car->params->fb94 * 60.2000008f;
    b->w[3].fd8 = spin;
    b->w[2].fd8 = spin;
    DVec3_4a61f0 dir(0.0f, 0.0f, -1.0f);
    b->w[3].fe4 = 1.0f;
    b->w[2].fe4 = 1.0f;
    b->w[1].fe4 = 1.0f;
    b->w[0].fe4 = 1.0f;
    b->w[0].dir = dir;
    b->w[1].dir = dir;
    b->w[2].dir = dir;
    b->w[3].dir = dir;
    FUN_4a6840(car, b);
    FUN_4a1fc0(b);
    car->pos.y = 0.0f;
    FUN_43eb60(0x100, &car->pos, 0, 0, 0);
    FUN_40a020();
    FUN_40a410(FUN_4493a0(car->rotY) * 9.58738019e-05f);
    FUN_40a3e0(FUN_4493a0(car->rotX) * 9.58738019e-05f);
    FUN_40a440(FUN_4493a0(car->rotZ) * 9.58738019e-05f);
    FUN_40a0d0(car->f70);
    FUN_40a270(&car->pos);
    FUN_40a0d0(b->f10);
    FUN_40a020();
    FUN_40a0d0(b->f1e0);
    FUN_40a010();
}

// NONMATCHING: only the argument load: the EXE reads car into esi between push esi and push edi, ours after both pushes
void FUN_4a75f0(Car_46c6e0 *car)
{
    memset(&g_82e7f0, 0, sizeof(g_82e7f0));
    FUN_4a5830();
    FUN_4a69f0(car, &g_82e7f0);
    FUN_519300(car, &g_82e7f0);
    FUN_47f260(8, 0, 0, g_83db70);
    car->b13 = 0;
    car->f68 = FUN_44c2c0();
    FUN_480220(car, 0, g_841f70[car->id]++);
    car->fd28 = car->pos;
    FUN_4f6e40(car);
    FUN_46ba20(car);
    FUN_46bbc0(car);
    FUN_4a2ee0(car);
}
KEEP_FUNCTION(FUN_4a75f0)

float FUN_4a3260(Car_46c6e0 *car, int i)
{
    float v = ((Curve_4a3260 *)car->params)[i + 0x32].value + 2.0f;
    if (car->bd36 > 0)
    {
        float c = (float)car->fd94 * 0.110741965f;
        if (0.0f > c)
            c = 0.0f;
        else if (c > 20.0f)
            c = 20.0f;
        float u = c + ((Curve_4a3260 *)car->params)[i + 0x36].value;
        v = (u - v) * FUN_449390(FUN_449360(FUN_4493a0(car->sd46) * 9.58738019e-05f)) + v;
    }
    return v;
}

// NONMATCHING: calls 4a7690 whose register convention (ecx car, eax slot) is not reproduced yet
void FUN_4a7df0(Car_46c6e0 *car)
{
    if (car->id == 8)
    {
        FUN_4a7690(car, car->slot, 0);
        return;
    }
    int n = g_841f90[car->slot]++;
    if (!FUN_480220(car, car->slot, n))
        FUN_4401d0(car->id);
    Vec3_46e250 d;
    float angle[3];
    FUN_40efa0(&d, &car->prevPos, &car->pos);
    FUN_449800(angle, &d);
    car->s160 = FUN_4493b0(angle[0] * 10430.3779f);
    car->s162 = car->s160 - car->rotY;
    FUN_4a2650(car);
    FUN_40a060(car->ff0);
    FUN_4a2ee0(car);
}
KEEP_FUNCTION(FUN_4a7df0)

// NONMATCHING: the divisor sits in ebx (pushed mid-function) and the table value in edx in the EXE; ours divides with ecx and compares memory
void FUN_4a4830(Car_46c6e0 *car)
{
    if (car->fdec > 0 && --car->fdec == 0)
        car->fdf0++;
    int level = car->fdf0 / (FUN_44c940(car->f68) + 1);
    int idx = car->fdf4;
    if (g_680bd4[idx] <= level)
    {
        int n = idx + 1;
        if (n < 0)
            n = 0;
        else if (n > 7)
            n = 7;
        car->fdf4 = n;
    }
    float t = (float)car->fdf4 * 0.142857149f;
    unsigned char mode = FUN_456d60();
    car->fdf8 = 0;
    if (mode <= 1)
    {
        car->fdb4 = 0.0f;
        return;
    }
    if (car->fdb4 >= 0.5f && car->fe04 * 0.142857149f + t >= 0.5f)
        car->fdf8 = 1;
}

// NONMATCHING: register params (ebx body, edi car) and callees 4a0200/4a0320/4a08f0 not written yet
void FUN_4a62e0(Body_4a69f0 *b, Car_46c6e0 *car)
{
    if (!(car->b283 > 0))
    {
        if (car->b284 > 0)
            car->b284--;
        return;
    }
    FUN_409ef0();
    switch (car->f290)
    {
    case 1:
        FUN_4a0320(car, b);
        break;
    case 2:
        FUN_4a08f0(b, car);
        break;
    default:
        FUN_4a0200(b, car);
        break;
    }
    car->s4e = 0;
    car->s4c = 0;
    if (--car->b283 == 0)
        car->fd90 = 60;
    DVec3_4a61f0 zero(0.0f, 0.0f, 0.0f);
    b->fc0 = zero;
    b->fcc = zero;
    FUN_40f280(&b->f68, &b->f68, &b->f628);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4a62e0)

// NONMATCHING: the EXE passes car in esi (callers 4a7690/4a8100); the vectors live in the matrix rows
void FUN_4a1680(Body_4a69f0 *b, Car_46c6e0 *car)
{
    __declspec(align(16)) float m[16];
    Vec3_46e250 &side = *(Vec3_46e250 *)&m[0];
    Vec3_46e250 &up = *(Vec3_46e250 *)&m[4];
    Vec3_46e250 &fwd = *(Vec3_46e250 *)&m[8];
    Vec3_46e250 &dir = *(Vec3_46e250 *)&m[12];
    Vec3_46e250 nv;
    FUN_40a020();
    FUN_40a0d0(m);
    up = b->f628;
    fwd = *(Vec3_46e250 *)&car->f70[8];
    float d = FUN_40efd0(&fwd, &up);
    fwd.x -= up.x * d;
    fwd.y -= up.y * d;
    fwd.z -= up.z * d;
    FUN_40ef00(&fwd);
    FUN_40eff0(&side, &up, &fwd);
    dir = *(Vec3_46e250 *)&car->f70[8];
    nv.x = 0.0f - car->vel.x;
    nv.y = 0.0f - car->vel.y;
    nv.z = 0.0f - car->vel.z;
    float k = FUN_40efd0(&nv, &dir);
    nv.x -= dir.x * k;
    nv.y -= dir.y * k;
    nv.z -= dir.z * k;
    float s = 0.015f - FUN_40f0e0(&nv);
    if (0.0f > s)
        s = 0.0f;
    float k2 = FUN_40efd0(&dir, &up);
    dir.x -= up.x * k2;
    dir.y -= up.y * k2;
    dir.z -= up.z * k2;
    FUN_40ef00(&dir);
    fwd.x += dir.x * s;
    fwd.y += dir.y * s;
    fwd.z += dir.z * s;
    FUN_40ef00(&fwd);
    FUN_40eff0(&side, &up, &fwd);
    FUN_40a170(&side);
    Vec3_46e250 &t = up;
    t = *(Vec3_46e250 *)&car->f70[8];
    FUN_40a8a0(&t, &t);
    short yaw = (short)FUN_4493b0(FUN_449330(t.x, t.z) * 10430.378f);
    short a = (short)abs(yaw);
    short sg = yaw >= 0 ? 1 : -1;
    short h = (short)(a * sg / 2);
    FUN_40a410(FUN_4493a0(h) * g_628254);
    FUN_40a0d0(m);
    car->s1fe = (short)FUN_4493b0(FUN_449330(m[8], m[10]) * 10430.378f);
    car->s200 = (short)FUN_4493b0(FUN_449330(m[1], m[5]) * 10430.378f);
    float sn = FUN_449360(FUN_4493a0(car->s200) * g_628254);
    float cs = FUN_449370(FUN_4493a0(car->s200) * g_628254);
    float r;
    if (!(fabs(cs) > 0.707f))
        r = m[1] / sn;
    else
        r = m[5] / cs;
    car->s1fc = (short)FUN_4493b0(FUN_449330(0.0f - m[9], r) * 10430.378f);
    car->s162 = car->s160 - car->rotY;
}


// NONMATCHING: 3077-style movaps copy for the inv * vel scaling (EXE movaps xmm1,xmm0; mulss xmm1,[esi+0x20]); LTCG also passes car/slot in esi/ebx here where the EXE uses ecx/eax
void FUN_4a63c0_s(Body_4a69f0 *b, Car_46c6e0 *c);
void FUN_4a65c0_s(Body_4a69f0 *b, Car_46c6e0 *c);
void FUN_4a1140_s(Body_4a69f0 *b, Car_46c6e0 *c);

// NONMATCHING: calls its 4a63c0/4a65c0/4a1140 helpers through stubs (direct calls drop it to 0.62)
void FUN_4a7690(Car_46c6e0 *car, int slot, int mode)
{
    car->prevPos = car->pos;
    car->prevRotX = car->rotX;
    car->prevRotY = car->rotY;
    car->prevRotZ = car->rotZ;
    *(Rank_4755c0 *)car->prevRank = *(Rank_4755c0 *)&car->track;
    car->f2f0 &= ~1;
    FUN_409ef0();
    car->f38 = 0;
    if ((g_78026c == 3 && FUN_49eed0() == 4 && car->slot) || FUN_49b2d0() < 60 || g_841b40_tbl[slot])
    {
        if (!mode)
            FUN_480220(car, slot, g_841f90[slot]++);
        else
            FUN_480990(car, slot, g_841f90[slot]++);
    }
    car->rotX = car->prevRotX;
    car->rotZ = car->prevRotZ;
    Vec3_46e250 d;
    Vec3_46e250 v;
    Vec3_46e250 n;
    FUN_40efa0(&d, &car->pos, &car->prevPos);
    n = g_82ee18;
    v.x = car->vel.x;
    v.y = car->vel.y;
    v.z = car->vel.z;
    FUN_40f280(&d, &d, &n);
    FUN_40f1f0(&v, &v, &n);
    FUN_40ef10(&d, &v);
    car->vel.x = d.x;
    car->vel.y = d.y;
    car->vel.z = d.z;
    car->pos = car->prevPos;
    FUN_40a0a0();
    FUN_40a410(FUN_4493a0(car->rotY) * 9.58738019e-05f);
    FUN_40a3e0(FUN_4493a0(car->rotX) * 9.58738019e-05f);
    FUN_40a440(FUN_4493a0(car->rotZ) * 9.58738019e-05f);
    FUN_40a100(car->f70);
    FUN_487740(car);
    FUN_40a270(&car->pos);
    FUN_40a7d0(&n, (Vec3_46e250 *)&g_82e7f0.f220);
    FUN_40a270(&n);
    FUN_40a0d0(g_82e7f0.f10);
    float inv = 1.0f / g_7162c4;
    g_82e7f0.vel.x = car->vel.x * inv;
    g_82e7f0.vel.y = car->vel.y * inv;
    g_82e7f0.vel.z = car->vel.z * inv;
    short s = car->s32;
    car->f34 = 0xff;
    FUN_502c90(car, &g_82e7f0);
    car->b283 = 0;
    car->s32 = s;
    g_82e7f0.w[0].f32 = s;
    g_82e7f0.w[1].f32 = s;
    int m = g_78026c;
    short t = FUN_49b2d0_opaque();
    if (m == 13 || (m == 16 && t > 60))
    {
        car->fl3 = 1;
        g_82e7f0.f0 = 0;
    }
    else
    {
        car->fl3 = 0;
        g_82e7f0.f0 = 1;
    }
    FUN_4a4010(car);
    FUN_4a61f0(&g_82e7f0, car);
    FUN_5170d0(&g_82e7f0);
    g_82e7f0.wheels[0]->f28 = g_82e7f0.wheels[0]->pos.y - car->params->f558;
    g_82e7f0.wheels[1]->f28 = g_82e7f0.wheels[1]->pos.y - car->params->f558;
    g_82e7f0.wheels[2]->f28 = g_82e7f0.wheels[2]->pos.y - car->params->f5a4;
    g_82e7f0.wheels[3]->f28 = g_82e7f0.wheels[3]->pos.y - car->params->f5a4;
    FUN_519830(car, &g_82e7f0);
    if (FUN_49eed0() != 2)
        car->b25c &= 0x7f;
    FUN_4a1b70(car, &g_82e7f0);
    FUN_4a1a90(car, &g_82e7f0);
    FUN_4a63c0_s(&g_82e7f0, car);
    FUN_4a65c0_s(&g_82e7f0, car);
    FUN_4a1140_s(&g_82e7f0, car);
    FUN_4a1680(&g_82e7f0, car);
    car->s1fc = car->rotX;
    if (!(g_78026c == 3 && FUN_49eed0() == 4))
        FUN_4a2400(car);
    FUN_4a25f0(car);
    FUN_4a2650(car);
    FUN_4a2910(car);
    FUN_4a45f0(car);
    FUN_4a4710(car);
    car->s40 = g_82e7f0.w[0].spin;
    car->s42 = g_82e7f0.w[1].spin;
    car->s44 = g_82e7f0.w[2].spin;
    car->s46 = g_82e7f0.w[3].spin;
    if (car->bda4 > 0)
        car->bda4--;
    if (car->fd90 > 0)
        car->fd90--;
    if (car->bd22 > 0)
        car->bd22--;
    if (car->bd23 > 0)
        car->bd23--;
    FUN_4a2ee0(car);
    FUN_40a010();
}

// ---- car body helpers moved from m3/carsim.cpp (they share 4a7690's register conventions) ----

typedef Vec3_46e250 Vec3_m3cv;

struct Mat_m3cv
{
    float m[16];
};

struct Key_m3cv
{
    int k0;
    int k1;
    short seg;
    short pad;
    int k3;
};

struct Tune_m3cv
{
    float mass;
    char pad4[0x130 - 0x4];
    float base;
    char pad134[0x214 - 0x134];
    float f214;
    char pad218[0x4c0 - 0x218];
    float f4c0;
    char pad4c4[0x50c - 0x4c4];
    float f50c;
    char pad510[0x558 - 0x510];
    float f558;
    char pad55c[0x5a4 - 0x55c];
    float f5a4;
    char pad5a8[0xed8 - 0x5a8];
    float fed8;
    char padedc[0xf24 - 0xedc];
    float ff24;
    char padf28[0x10a0 - 0xf28];
    unsigned int top;
    char pad10a4[0x1db0 - 0x10a4];
    float lo0;
    char pad1db4[0x1dfc - 0x1db4];
    float lo1;
    char pad1e00[0x1e48 - 0x1e00];
    float hi0;
    char pad1e4c[0x1e94 - 0x1e4c];
    float hi1;
    char pad1e98[0x1ee0 - 0x1e98];
    float lo2;
    char pad1ee4[0x1f2c - 0x1ee4];
    float lo3;
    char pad1f30[0x1f78 - 0x1f30];
    float hi2;
    char pad1f7c[0x1fc4 - 0x1f7c];
    float hi3;
    char pad1fc8[0x2010 - 0x1fc8];
    float f2010;
    char pad2014[0x205c - 0x2014];
    float f205c;
    char pad2060[0x20a8 - 0x2060];
    float f20a8;
    char pad20ac[0x22bc - 0x20ac];
    float f22bc;
    char pad22c0[0x2308 - 0x22c0];
    float f2308;
    char pad230c[0x2354 - 0x230c];
    float f2354;
    char pad2358[0x23a0 - 0x2358];
    float f23a0;
    char pad23a4[0x23ec - 0x23a4];
    float f23ec;
    char pad23f0[0x2438 - 0x23f0];
    float f2438;
};

struct Wheel_m3cv
{
    unsigned char flags;
    char pad1[0x4 - 0x1];
    float x;
    float y;
    float z;
    int f10;
    int f14;
    char pad18[0x28 - 0x18];
    float f28;
    float f2c;
    short spin;
    char pad32[0x7c - 0x32];
    Vec3_m3cv f7c;
    Vec3_m3cv f88;
    Vec3_m3cv f94;
    Vec3_m3cv fa0;
    char padac[0xf4 - 0xac];
};

struct Body_m3cv
{
    char pad0[0x10];
    Mat_m3cv m10;
    Vec3_m3cv f50;
    Vec3_m3cv vel;
    Vec3_m3cv f68;
    Vec3_m3cv f74;
    char pad80[0xc0 - 0x80];
    Vec3_m3cv force;
    Vec3_m3cv torque;
    char padd8[0x100 - 0xd8];
    Mat_m3cv m100;
    char pad140[0x144 - 0x140];
    float f144;
    char pad148[0x14c - 0x148];
    Vec3_m3cv f14c;
    char pad158[0x1e0 - 0x158];
    Mat_m3cv m1e0;
    Vec3_m3cv f220;
    Vec3_m3cv f22c;
    Vec3_m3cv f238;
    char pad244[0x248 - 0x244];
    Wheel_m3cv *wheels[4];
    Wheel_m3cv w[4];
    Vec3_m3cv up;
    char pad634[0x640 - 0x634];
    Vec3_m3cv f640;
    char pad64c[0x700 - 0x64c];
};

struct Car_m3cv
{
    int id;
    unsigned int f4;
    unsigned int f8;
    char padc[0x11 - 0xc];
    signed char b11;
    char pad12[0x14 - 0x12];
    Vec3_m3cv pos;
    Vec3_m3cv vel;
    short rotX;
    short rotY;
    short rotZ;
    short s32;
    char pad34[0x40 - 0x34];
    short s40;
    short s42;
    short s44;
    short s46;
    char pad48[0x4e - 0x48];
    short steer;
    char pad50[0x5c - 0x50];
    Key_m3cv key;
    char pad6c[0x70 - 0x6c];
    Mat_m3cv f70;
    char padb0[0x134 - 0xb0];
    float h0;
    char pad138[0x140 - 0x138];
    float h1;
    char pad144[0x14c - 0x144];
    float h2;
    char pad150[0x158 - 0x150];
    float h3;
    char pad15c[0x160 - 0x15c];
    short s160;
    char pad162[0x178 - 0x162];
    float f178;
    char pad17c[0x1c0 - 0x17c];
    int lane;
    float speed;
    float f1c8;
    float f1cc;
    char pad1d0[0x1f4 - 0x1d0];
    unsigned int f1f4;
    float f1f8;
    char pad1fc[0x202 - 0x1fc];
    short s202;
    char pad204[0x208 - 0x204];
    unsigned int gear;
    char pad20c[0x234 - 0x20c];
    int wa[4];
    unsigned int f244;
    char pad248[0x24c - 0x248];
    int wb[4];
    char pad25c[0x260 - 0x25c];
    unsigned short w260;
    unsigned short w262;
    float f264;
    float f268;
    float f26c;
    char pad270[0x283 - 0x270];
    unsigned char b283;
    char pad284[0x286 - 0x284];
    short s286;
    short s288;
    char pad28a[0x28c - 0x28a];
    float f28c;
    int f290;
    short s294;
    char pad296[0x2a0 - 0x296];
    float f2a0;
    char pad2a4[0x2ac - 0x2a4];
    float f2ac;
    float f2b0;
    Tune_m3cv *tune;
    char pad2b8[0x2c8 - 0x2b8];
    float f2c8;
    char pad2cc[0x2f0 - 0x2cc];
    unsigned int f2f0;
    char pad2f4[0x2f8 - 0x2f4];
    float f2f8;
    char pad2fc[0xd22 - 0x2fc];
    signed char bd22;
    char padd23[0xd36 - 0xd23];
    signed char aggr;
    char padd37[0xd38 - 0xd37];
    float fd38;
    float fd3c;
    float fd40;
    short wd44;
    short wd46;
    short wd48;
    short wd4a;
    short heading;
    short target;
    unsigned short wd50;
    char padd52[0xd54 - 0xd52];
    float fd54;
    char padd58[0xd5c - 0xd58];
    Vec3_m3cv vd5c;
    short wd68;
    short wd6a;
    Vec3_m3cv vd6c;
    short wd78;
    char padd7a[0xd7c - 0xd7a];
    Key_m3cv kd7c;
    char padd8c[0xd90 - 0xd8c];
    int fd90;
    char padd94[0xda4 - 0xd94];
    signed char bda4;
    char padda5[0xdbc - 0xda5];
    float dt;
    float fdc0;
    float fdc4;
    char paddc8[0xdfc - 0xdc8];
    int fdfc;
    int fe00;
    float fe04;
    char pade08[0xe0c - 0xe08];
    float fe0c;
    char pade10[0xe88 - 0xe10];
    int fe88;
    int fe8c;
    int fe90;
    float fe94;
    float fe98;
    char pade9c[0xea0 - 0xe9c];
};

extern const float g_62806c;
extern const float g_628244;
void FUN_40a550(const Vec3_m3cv *axis, float a);
void FUN_4a0f90(Mat_m3cv *m, Vec3_m3cv *v);
extern const float g_5a460c;
extern const float g_5b3a1c;
// NONMATCHING: written with its callers (body in ebx), not compared in detail yet
void FUN_4a63c0(Body_4a69f0 *b0, Car_46c6e0 *c0)
{
    Body_m3cv *b = (Body_m3cv *)b0;
    Car_m3cv *c = (Car_m3cv *)c0;
    __declspec(align(16)) Mat_m3cv m;
    __declspec(align(16)) Mat_m3cv r;
    FUN_40a170(&b->m10);
    FUN_40a0d0(&m);
    Vec3_m3cv d, u, w, e;
    d.x = b->f640.x - m.m[12];
    d.y = b->f640.y - m.m[13];
    d.z = b->f640.z - m.m[14];
    u = b->up;
    float k = FUN_40efd0(&d, &u);
    w.x = u.x * k;
    w.y = u.y * k;
    w.z = u.z * k;
    FUN_40a8a0(&w, &w);
    e.x = 0.0f - m.m[12];
    e.y = 0.0f - m.m[13];
    e.z = 0.0f - m.m[14];
    float k2 = FUN_40efd0(&e, &u);
    e.x -= u.x * k2;
    e.y -= u.y * k2;
    e.z -= u.z * k2;
    FUN_40ef00(&e);
    FUN_40a8a0(&e, &e);
    FUN_40a8a0(&u, &u);
    FUN_4a0f90(&r, &w);
    FUN_40a0d0(&b->m1e0);
    b->m1e0.m[12] = w.x;
    b->m1e0.m[13] = e.y;
    b->m1e0.m[14] = e.z;
}

// NONMATCHING: written with its callers (body in eax), not compared in detail yet
void FUN_4a65c0(Body_4a69f0 *b0, Car_46c6e0 *c0)
{
    Body_m3cv *b = (Body_m3cv *)b0;
    Car_m3cv *c = (Car_m3cv *)c0;
    int r = 0;
    FUN_40a170(&b->m10);
    Vec3_m3cv v = b->vel;
    float l = FUN_40f0e0(&v);
    if (l > 166.66667f)
    {
        float s = 166.66667f / l;
        v.x *= s;
        v.y *= s;
        v.z *= s;
        b->vel = v;
        r = 1;
    }
    v = b->f50;
    l = FUN_40f0e0(&v);
    if (l > 60.2f)
    {
        float s = 60.2f / l;
        v.x *= s;
        v.y *= s;
        v.z *= s;
        b->f50 = v;
        r = 1;
    }
    Vec3_m3cv y, loc, ax;
    y.x = 0.0f;
    y.z = 0.0f;
    y.y = g_62806c;
    FUN_40a8a0(&loc, &b->up);
    float co = loc.y;
    if (co > g_62806c)
        co = g_62806c;
    short ang = FUN_4493b0(FUN_449330(FUN_449380(g_62806c - co * co), co) * 10430.378f) - 0x900;
    if (ang > 0)
    {
        FUN_40eff0(&ax, &y, &loc);
        FUN_40ef00(&ax);
        FUN_40a550(&ax, FUN_4493a0(ang) * g_628254);
        FUN_40a0d0(&b->m10);
        FUN_409ef0();
        FUN_4a63c0(b0, c0);
        FUN_40a010();
        r = 1;
    }
    float lim = b->f640.y + g_628244;
    if (b->m10.m[13] > lim)
    {
        float vy = b->vel.y;
        if (vy > 0.0f)
            vy = 0.0f;
        b->m10.m[13] = lim;
        b->vel.y = vy;
        r = 1;
    }
    (void)r;
}

// NONMATCHING: written with its callers (car in esi, body in edi), not compared in detail yet
void FUN_4a1140(Body_4a69f0 *b0, Car_46c6e0 *c0)
{
    Body_m3cv *b = (Body_m3cv *)b0;
    Car_m3cv *c = (Car_m3cv *)c0;
    __declspec(align(16)) Mat_m3cv m;
    Vec3_m3cv p, v, d;
    int frozen = (c->f4 & 8) != 0;
    FUN_40a170(&b->m10);
    if (frozen)
    {
        FUN_40a0a0();
        FUN_40a410(FUN_4493a0(c->rotY) * g_628254);
        FUN_40a3e0(FUN_4493a0(c->rotX) * g_628254);
        FUN_40a440(FUN_4493a0(c->rotZ) * g_628254);
    }
    FUN_40a100(&c->f70);
    FUN_40a0d0(&m);
    if (!frozen)
    {
        FUN_40a820(&p, &b->f220);
        c->pos.x = m.m[12] - p.x;
        c->pos.y = m.m[13] - p.y;
        c->pos.z = m.m[14] - p.z;
        c->rotX = FUN_4493b0(FUN_449330(0.0f - m.m[9], g_62806c) * 10430.378f);
        c->rotY = FUN_4493b0(FUN_449330(m.m[8], m.m[10]) * 10430.378f);
        c->rotZ = FUN_4493b0(FUN_449330(m.m[1], m.m[5]) * 10430.378f);
    }
    v = b->vel;
    if (frozen)
    {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        b->vel = v;
    }
    c->vel.x = g_7162c4 * v.x;
    c->vel.y = g_7162c4 * v.y;
    c->vel.z = g_7162c4 * v.z;
    Vec3_m3cv u = b->up;
    Vec3_m3cv cv = c->vel;
    float k = FUN_40efd0(&cv, &u);
    d.x = cv.x - u.x * k;
    d.y = cv.y - u.y * k;
    d.z = cv.z - u.z * k;
    float sp = FUN_40f0e0(&d);
    c->f1c8 = sp - c->speed;
    c->f178 = c->speed;
    c->speed = sp;
    c->f1f4 = (int)(sp * g_5a460c);
    float r = c->tune->f2438 * sp * g_5a460c;
    c->f1f8 = r;
    if (!(0.0f > c->tune->f20a8) && g_5b3a1c > r)
    {
        r *= 1.010101f;
        c->f1f8 = r;
        if (0.0f > r)
            r = 0.0f;
        else if (r > g_5b3a1c)
            r = g_5b3a1c;
        c->f1f8 = r;
    }
    float t = sp * 0.001f;
    c->f2ac += t;
    c->f2b0 += t;
    short yaw;
    if (frozen)
        yaw = c->rotY;
    else
    {
        if (!(0.018456995f > sp))
        {
            d.x = 0.0f - m.m[8];
            d.y = 0.0f - m.m[9];
            d.z = 0.0f - m.m[10];
        }
        FUN_40ef00(&d);
        yaw = FUN_4493b0(FUN_449330(0.0f - d.x, 0.0f - d.z) * 10430.378f);
    }
    c->s160 = yaw;
    float h = b->wheels[0]->y - c->tune->f4c0;
    if (h > b->wheels[0]->f28)
        h = b->wheels[0]->f28;
    c->h0 = b->f220.y + h;
    h = b->wheels[1]->y - c->tune->f4c0;
    if (h > b->wheels[1]->f28)
        h = b->wheels[1]->f28;
    c->h1 = b->f220.y + h;
    h = b->wheels[2]->y - c->tune->f50c;
    if (h > b->wheels[2]->f28)
        h = b->wheels[2]->f28;
    c->h2 = b->f220.y + h;
    h = b->wheels[3]->y - c->tune->f50c;
    if (h > b->wheels[3]->f28)
        h = b->wheels[3]->f28;
    c->h3 = b->f220.y + h;
    int f = b->wheels[3]->f14 | b->wheels[0]->f14 | b->wheels[2]->f14 | b->wheels[1]->f14;
    for (int i = 0; i < 4; i++)
    {
        c->wa[i] = b->w[i].f10;
        c->wb[i] = b->w[i].f14;
    }
    c->f244 = f;
}


// NONMATCHING: follows 4a7690's register convention (ecx car, eax slot)
void FUN_4a7b30(Car_46c6e0 *car)
{
    FUN_4a7690(car, 0, 0);
}
KEEP_FUNCTION(FUN_4a7b30)

int FUN_440b80();
void FUN_47f1e0(int);
extern int g_680c10;
void FUN_49a650(...);

struct Rec_4a7b40
{
    char pad0[0xfd4];
};

extern Rec_4a7b40 g_83db70_recs[];

// NONMATCHING: calls 4a7690 (convention not reproduced: EXE ecx car, eax slot)
void FUN_4a7b40(Car_46c6e0 *car)
{
    int slot = FUN_440b80() - 8;
    FUN_47f1e0(0);
    FUN_49a650(&g_83db70_recs[slot], g_680c10);
    FUN_47f260(8, 0, 0, &g_83db70_recs[slot]);
    g_841f90[slot] = 0;
    memset(&g_82e7f0, 0, sizeof(g_82e7f0));
    FUN_4a5830();
    FUN_4a69f0(car, &g_82e7f0);
    FUN_519300(car, &g_82e7f0);
    car->b13 = 0;
    car->f68 = FUN_44c2c0();
    FUN_480220(car, 0, g_841f90[slot]++);
    car->fd28 = car->pos;
    FUN_4f6e40(car);
    FUN_46ba20(car);
    FUN_46bbc0(car);
    FUN_4a2ee0(car);
    unsigned int *count = (unsigned int *)&g_841b40_tbl[slot];
    if (*count)
    {
        for (unsigned int i = 1; i <= *count; i++)
            FUN_4a7690(car, 0, 0);
        *count = 0;
    }
}
KEEP_FUNCTION(FUN_4a7b40)

// NONMATCHING: calls 4a7690 (convention not reproduced: EXE ecx car, eax slot)
void FUN_4a7c50(Car_46c6e0 *car)
{
    int slot = car->id - 8;
    if (car->id == 8)
    {
        FUN_4a7690(car, 0, 1);
        return;
    }
    Car_46c6e0 *p = g_799d18;
    if (FUN_49b2d0() > 60)
    {
        car->c5c13 = 0;
        car->fb68 = 0.0f;
        return;
    }
    if (FUN_49b2d0() == 60)
        car->c5c13 = 1;
    if (!FUN_480220(car, slot, g_841f90[slot]++))
        FUN_4401d0(car->id);
    FUN_4a2650(car);
    FUN_40a060(car->ff0);
    if (!(car->u260 - p->u260 > 2))
    {
        if (car->fb68 > 0.1f)
            car->fb68 = car->fb68 - 0.00664451811f;
        else
            car->fb68 = 0.1f;
    }
    else
    {
        if (0.5f > car->fb68)
            car->fb68 = car->fb68 + 0.00664451811f;
        else
            car->fb68 = 0.5f;
    }
}
KEEP_FUNCTION(FUN_4a7c50)
