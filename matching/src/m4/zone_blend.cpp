#include "matching.h"
// Course zone blending: for each fog/light channel, finds the zone the
// player's segment lies in and blends the zone's start and end settings by
// the player's progress through it.

struct Vec3_44b020
{
    float x;
    float y;
    float z;
};

struct Color_44b020
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

struct Angles_44b020
{
    float pitch;
    float yaw;
};

struct Light_44b020
{
    Vec3_44b020 v0;
    Vec3_44b020 v1;
    Vec3_44b020 v2;
    Vec3_44b020 v3;
    Angles_44b020 angles;
    float c;
    float d;
};

struct Fog_44b020
{
    int mode;
    float a;
    float b;
    float c;
    char pad44[0x4];
    Color_44b020 color;
    char pad4b[0x9];
    float a2;
    float b2;
    float c2;
    char pad60[0x4];
    Color_44b020 color2;
};

struct Zone_44b020
{
    unsigned short start;
    char pad2[0x2];
    Vec3_44b020 pos;
    unsigned short end;
    char pad12[0xe];
    float scale;
    Vec3_44b020 dir;
    union
    {
        struct
        {
            char pad30[0x4];
            Fog_44b020 fog;
        };
        struct
        {
            Light_44b020 from;
            Light_44b020 to;
        };
    };
};

struct Car_44b020
{
    char pad0[0x14];
    Vec3_44b020 pos;
    char pad20[0x44];
    short seg;
};

struct Slot_44b020
{
    Car_44b020 *car;
};

extern int g_7d28c8;
extern int g_7d28b0[2][3];
extern Slot_44b020 g_799d18;
extern const float g_59943c;
extern const float g_6281f0;
extern const float g_6281c4;

void FUN_44ab10(Zone_44b020 **sets, int kind);
void *FUN_44bea0();
void FUN_409f90(const void *m);
struct Gate_44a520;
void FUN_44a520(Gate_44a520 *g);
void FUN_40efa0(Vec3_44b020 *out, const Vec3_44b020 *a, const Vec3_44b020 *b);
float FUN_40eeb0(Vec3_44b020 *v);
float FUN_40efd0(const Vec3_44b020 *a, const Vec3_44b020 *b);
void FUN_409f30();
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a820(Vec3_44b020 *out, const Vec3_44b020 *v);
void FUN_40a010();
void FUN_44a480(const Vec3_44b020 *dir, float *pitch, float *yaw);
void FUN_407f40(int a, int kind, int b, float pitch, float yaw);
void FUN_408030(int a, int kind, int b, float v);
void FUN_407cf0(int a, int kind, int b, float x, float y, float z);
void FUN_407dd0(int a, int kind, int b, float x, float y, float z);
void FUN_407d60(int a, int kind, int b, float v);
void FUN_408390(int i, float x, float y, float z);
void FUN_4083c0(int i, float x, float y, float z);
void FUN_451840(int i, unsigned char r, unsigned char g, unsigned char b);
void FUN_451800(int i, int mode, float a, float b, float c);

static __forceinline void Blend_44b020(Zone_44b020 **sets, int kind)
{
    Car_44b020 *car = g_799d18.car;
    FUN_409f90(FUN_44bea0());
    Vec3_44b020 v0;
    Vec3_44b020 v1;
    Vec3_44b020 v2;
    Vec3_44b020 v3;
    Angles_44b020 ang;
    float lc;
    float ld;
    float fa;
    float fb;
    float fc;
    Color_44b020 col;
    for (int i = 0; i < 3; i++)
    {
        Zone_44b020 *z = sets[i];
        if (!z)
            continue;
        for (;; z++)
        {
            if (z->start == 0xfffe)
                continue;
            if (z->start == 0xffff)
                goto next;
            if (!(z->start > car->seg || z->end < car->seg) || g_7d28b0[kind][i])
                break;
        }
        g_7d28b0[kind][i] = 0;
        if (z->start == z->end)
        {
            switch (kind)
            {
            case 0:
                fa = z->fog.a;
                fb = z->fog.b;
                col = z->fog.color;
                fc = z->fog.c;
                break;
            case 1:
                v0 = z->from.v0;
                v1 = z->from.v1;
                v2 = z->from.v2;
                v3 = z->from.v3;
                ang = z->from.angles;
                lc = z->from.c;
                ld = z->from.d;
                break;
            }
        }
        else
        {
            if (z->pos.y == g_59943c)
                FUN_44a520((Gate_44a520 *)z);
            Vec3_44b020 d;
            FUN_40efa0(&d, &z->pos, &car->pos);
            float len = FUN_40eeb0(&d);
            float t;
            if (len <= g_6281f0)
                t = 0.0f;
            else
            {
                float dot = FUN_40efd0(&z->dir, &d);
                if (dot <= g_6281f0)
                    t = 0.0f;
                else
                {
                    t = z->scale * (dot * len);
                    if (t >= 1.0f)
                        t = 1.0f;
                }
            }
            float u = 1.0f - t;
            switch (kind)
            {
            case 0:
                col.r = (unsigned char)(z->fog.color.r * u + z->fog.color2.r * t);
                col.g = (unsigned char)(z->fog.color.g * u + z->fog.color2.g * t);
                col.b = (unsigned char)(z->fog.color.b * u + z->fog.color2.b * t);
                fa = z->fog.a * u + z->fog.a2 * t;
                fb = z->fog.b * u + z->fog.b2 * t;
                fc = z->fog.c * u + z->fog.c2 * t;
                break;
            case 1:
                v0.x = z->from.v0.x * u + z->to.v0.x * t;
                v0.y = z->from.v0.y * u + z->to.v0.y * t;
                v0.z = z->from.v0.z * u + z->to.v0.z * t;
                v1.x = z->from.v1.x * u + z->to.v1.x * t;
                v1.y = z->from.v1.y * u + z->to.v1.y * t;
                v1.z = z->from.v1.z * u + z->to.v1.z * t;
                v2.x = z->from.v2.x * u + z->to.v2.x * t;
                v2.y = z->from.v2.y * u + z->to.v2.y * t;
                v2.z = z->from.v2.z * u + z->to.v2.z * t;
                v3.x = z->from.v3.x * u + z->to.v3.x * t;
                v3.y = z->from.v3.y * u + z->to.v3.y * t;
                v3.z = z->from.v3.z * u + z->to.v3.z * t;
                ang.pitch = z->from.angles.pitch * u + z->to.angles.pitch * t;
                ang.yaw = z->from.angles.yaw * u + z->to.angles.yaw * t;
                lc = z->from.c * u + z->to.c * t;
                ld = z->from.d * u + z->to.d * t;
                break;
            }
        }
        switch (kind)
        {
        case 0:
            FUN_451840(i, col.r, col.g, col.b);
            FUN_451800(i, z->fog.mode, fa, fb, fc);
            break;
        case 1:
        {
            FUN_409f30();
            FUN_40a410(ang.yaw * g_6281c4);
            FUN_40a3e0(ang.pitch * g_6281c4);
            Vec3_44b020 dir;
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = -1.0f;
            FUN_40a820(&dir, &dir);
            FUN_40a010();
            FUN_40a820(&dir, &dir);
            FUN_44a480(&dir, &ang.pitch, &ang.yaw);
            FUN_407f40(i, 0, 0, ang.pitch, ang.yaw);
            FUN_408030(i, 0, 0, lc);
            FUN_407cf0(i, 0, 0, v0.x, v0.y, v0.z);
            FUN_407dd0(i, 0, 0, v1.x, v1.y, v1.z);
            FUN_407d60(i, 0, 0, ld);
            FUN_408390(i, v2.x, v2.y, v2.z);
            FUN_4083c0(i, v3.x, v3.y, v3.z);
            break;
        }
        }
    next:;
    }
    FUN_40a010();
}

// NONMATCHING: 0.987: scheduling only; the EXE loads the light c value earlier in the constant-zone copy and orders a few end-value loads differently in the light blend
void FUN_44b020(Zone_44b020 **sets, int kind)
{
    if (g_7d28c8 != 3)
        FUN_44ab10(sets, kind);
    else
        Blend_44b020(sets, kind);
}
KEEP_FUNCTION(FUN_44b020)
