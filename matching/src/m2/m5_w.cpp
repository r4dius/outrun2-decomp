// Game functions from 0x482f20 upwards (twenty-first batch).
#include "matching.h"

struct Cam_4aafc0
{
    char pad0[0x14];
    int f14;
    float f18;
    int f1c;
};
extern Cam_4aafc0 *g_799d18_cam;

struct Scene_4aafc0
{
    char pad0[0xb0];
    int fb0;
    int fb4;
    char padb8[0x140 - 0xb8];
    char f140[0x40];
};
extern Scene_4aafc0 *g_79f574;

struct Vec3_4aafc0
{
    float x;
    float y;
    float z;
};

struct Obj_4aafc0
{
    char pad0[0x40];
    int f40;
    float f44;
    int f48;
    char pad4c[4];
    float f50;
    unsigned char f54;
    char pad55[0x13];
    float f68;
    float f6c;
    float f70;
    float f74;
    char pad78[4];
    int f7c;
    int f80;
    char pad84[0x10];
    int f94;
    int f98;
    char pad9c[4];
    int fa0;
};
void FUN_409f30();
void FUN_40a2d0(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a360(float, float, float);
void FUN_40a0d0(void *);
void FUN_40a010();
void FUN_409f90(void *);
float FUN_449940(int, int, void *, Vec3_4aafc0 *);
void FUN_429530(int, float, float, int, int);

void FUN_4aafc0(Obj_4aafc0 *o)
{
    Cam_4aafc0 *cam = g_799d18_cam;
    Scene_4aafc0 *sc = g_79f574;
    if (o->f7c == 2 && (!(o->f54 & 1) || !o->f94))
        return;
    float t = o->f74 + 0.016666668f;
    o->f7c = 2;
    o->f80 = -1;
    o->f74 = t;
    float y = t * 25.0f - t * t * 39.2f + cam->f18;
    if (t > 0.31887755f)
    {
        float s = o->f50 - 0.03f;
        o->f50 = s;
        if (0.0f > s)
        {
            o->f50 = 0.0f;
            o->f94 = 0;
        }
    }
    o->f6c += 20.0f;
    o->f40 = cam->f14;
    o->f44 = y;
    o->f48 = cam->f1c;
    FUN_409f30();
    FUN_40a2d0(&o->f40);
    FUN_40a410(o->f6c);
    FUN_40a3e0(o->f68);
    FUN_40a440(o->f70);
    FUN_40a360(o->f50, o->f50, o->f50);
    FUN_40a0d0(o);
    FUN_40a010();
    FUN_409f90(sc->f140);
    Vec3_4aafc0 out;
    FUN_449940(sc->fb0, sc->fb4, &o->f40, &out);
    FUN_40a010();
    FUN_429530(0x2c0000, out.x, -out.y, 5, o->f98);
    o->f98++;
    if (o->f98 >= o->fa0)
        o->f98 = o->fa0 + 1;
}
KEEP_FUNCTION(FUN_4aafc0)
