// Game functions of the m7 share (tenth batch).
#include "matching.h"

struct Vec3_m7j
{
    float x, y, z;
};

// ---------------------------------------------------------------- 513840

int FUN_448cd0(const char *);
extern const char g_5e64c0[];
extern const char g_5e64ac[];
extern const char g_5e65c8[];
extern const char g_5e65b4[];
extern const char g_5e65a0[];
extern const char g_5e658c[];
extern const char g_5e6574[];
extern const char g_5e655c[];
extern const char g_5e654c[];
extern const char g_5e653c[];
extern const char g_5e652c[];
extern const char g_5e651c[];
extern const char g_5e650c[];
extern const char g_5e64fc[];
extern const char g_5e64e8[];
extern const char g_5e64d4[];

struct Icon_513840
{
    char pad[0x58];
    int a;
    int b;

    void FUN_513840(int id);
};

void Icon_513840::FUN_513840(int id)
{
    switch (id)
    {
    case 16:
        a = FUN_448cd0(g_5e64c0);
        b = FUN_448cd0(g_5e64ac);
        return;
    case 13:
        a = FUN_448cd0(g_5e65c8);
        b = FUN_448cd0(g_5e65b4);
        return;
    case 14:
        a = FUN_448cd0(g_5e65a0);
        b = FUN_448cd0(g_5e658c);
        return;
    case 15:
        a = FUN_448cd0(g_5e6574);
        b = FUN_448cd0(g_5e655c);
        return;
    case 11:
        a = 0xbe0016;
        b = 0xbe0018;
        return;
    case 17:
        a = 0x1eb0017;
        b = 0x1eb0019;
        return;
    case 18:
        a = 0x1ec001e;
        b = 0x1ec0020;
        return;
    case 12:
        a = FUN_448cd0(g_5e654c);
        b = FUN_448cd0(g_5e653c);
        return;
    case 9:
        a = 0xbf001b;
        b = 0xbf001d;
        return;
    case 10:
        a = FUN_448cd0(g_5e652c);
        b = FUN_448cd0(g_5e651c);
        return;
    case 5:
        a = 0xc40020;
        b = 0xc40022;
        return;
    case 6:
        a = 0xca0021;
        b = 0xca0023;
        return;
    case 19:
        a = 0x1ed001e;
        b = 0x1ed001f;
        return;
    case 7:
        a = FUN_448cd0(g_5e650c);
        b = FUN_448cd0(g_5e64fc);
        return;
    case 8:
        a = FUN_448cd0(g_5e64e8);
        b = FUN_448cd0(g_5e64d4);
        return;
    }
    a = -1;
    b = -1;
}
KEEP_METHOD(void, Icon_513840, FUN_513840, (int))

// ---------------------------------------------------------------- 505ca0

struct Car_505ca0
{
    char pad[0x64];
    short time;
};

struct Course_505ca0
{
    int id;
};

struct Opt_505ca0
{
    char pad[0x14];
    Course_505ca0 *course;
};

extern Car_505ca0 *g_799d18_car;
extern Opt_505ca0 *g_7d3188;

void FUN_4052b0();
void FUN_4052c0();
void FUN_409ef0();
void FUN_40a010();
void FUN_40a020();
void *FUN_44bea0();
void FUN_40a170(void *);
void FUN_40a290(float, float, float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a360(float, float, float);
void FUN_405360(void *, int, int, int, int, int);
int FUN_44f0f0(int, int);
int FUN_44ddc0(int, int);

struct Track_505ca0
{
    char pad[0x190];
    float lift;

    int FUN_55a930();
    void FUN_4fb090(int id, int set, Vec3_m7j *pos, Vec3_m7j *rot, int lane);
    void FUN_505ca0(int id, void *model, float dy, float sx, float sy);
};

void Track_505ca0::FUN_505ca0(int id, void *model, float dy, float sx, float sy)
{
    float lift = 0.0f;
    if (FUN_55a930())
        lift = this->lift;
    int now = g_799d18_car->time;
    if (now >= id + 2 || now <= id - 50)
        return;
    Vec3_m7j pos;
    Vec3_m7j rot;
    FUN_4fb090(id, 0, &pos, &rot, -1);
    pos.y = pos.y + dy + 4.0f;
    FUN_4052b0();
    FUN_409ef0();
    FUN_40a170(FUN_44bea0());
    FUN_40a290(pos.x, pos.y + lift, pos.z);
    FUN_40a410(rot.y);
    FUN_40a3e0(rot.x);
    FUN_40a440(rot.z);
    FUN_40a360(sx, sy, 1.0f);
    FUN_405360(model, 0, 0, 0, -1, 0);
    if (FUN_44f0f0(g_7d3188->course->id, id))
    {
        FUN_4fb090(id, 0, &pos, &rot, FUN_44ddc0(g_7d3188->course->id, id));
        pos.y = pos.y + dy + 4.0f;
        FUN_40a020();
        FUN_40a170(FUN_44bea0());
        FUN_40a290(pos.x, pos.y + lift, pos.z);
        FUN_40a410(rot.y);
        FUN_40a3e0(rot.x);
        FUN_40a440(rot.z);
        FUN_40a360(sx, sy, 1.0f);
        FUN_405360(model, 0, 0, 0, -1, 0);
    }
    FUN_40a010();
    FUN_4052c0();
}
KEEP_METHOD(void, Track_505ca0, FUN_505ca0, (int, void *, float, float, float))
