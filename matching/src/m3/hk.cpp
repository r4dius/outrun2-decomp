// Game functions of the m3 share (online mini game camera checks).
#include "matching.h"
#include <math.h>

struct Vec3_m3hk
{
    float x, y, z;
};

struct Car_m3hk
{
    char pad0[0xb0];
    Vec3_m3hk side;
    char padbc[4];
    Vec3_m3hk up;
    char padcc[4];
    Vec3_m3hk fwd;
    char paddc[4];
    Vec3_m3hk pos;
};

struct Obj_m3hk
{
    char pad0[0x188];
    int f188;
    char pad18c[0x7660 - 0x18c];
    Car_m3hk *car;
};

struct Ent_m3hk
{
    char pad0[0x28];
    float score;
};

extern float g_6addc4;
extern const float g_62813c;
extern const float g_628244;
extern const float g_62806c;

void FUN_424940(int);
void FUN_440a30(int, int);
void FUN_440a10(int, int);
void FUN_449040(int);
void FUN_42efc0();
void FUN_42ef70();
void FUN_40f050(Vec3_m3hk *out, const Vec3_m3hk *v, float s);
void FUN_40ef10(Vec3_m3hk *a, const Vec3_m3hk *b);
void FUN_40efa0(Vec3_m3hk *out, const Vec3_m3hk *a, const Vec3_m3hk *b);
float FUN_40eeb0(Vec3_m3hk *v);
float FUN_40efd0(const Vec3_m3hk *a, const Vec3_m3hk *b);
void *FUN_44bea0();
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_m3hk *, Vec3_m3hk *);
void FUN_40a010();
unsigned int FUN_4536f0(unsigned int);

struct Mini_m3hk
{
    char pad0[4];
    Obj_m3hk *obj;
    char pad8[0x10 - 8];
    int target;
    int f14;
    int timer;
    char pad1c[4];
    int f20;
    int facing;
    int f28;
    unsigned char grade;
    char pad2d[0x58 - 0x2d];
    int f58;
    int f5c;
    int f60;
    float angle;
    float f68;
    char pad6c[4];
    int f70;
    int f74;
    int f78;

    void FUN_507240(Vec3_m3hk *);
    void FUN_507950(Ent_m3hk *e);
};

void Mini_m3hk::FUN_507950(Ent_m3hk *e)
{
    if (timer)
    {
        timer--;
        if (f78-- == 0)
            FUN_424940(0x1e0);
        if (!timer)
        {
            FUN_440a30(0x18d, 1);
            FUN_440a30(0x187, 1);
            FUN_440a30(0x20, 0xfa);
            FUN_440a30(0x11a, 0x1a);
            FUN_440a30(0x16a, 0x15);
            FUN_440a30(8, 0x18);
            FUN_440a30(0x167, 1);
            FUN_440a30(0x181, 1);
            obj->f188 = 0;
            FUN_449040(0);
            float t = g_6addc4 / ((float)f14 * 0.798f);
            e->score += t * ((float)f28 * g_62813c);
            grade = 0;
            FUN_42efc0();
        }
        if (2.4e+02f - (float)f60 - (float)f58 * 0.5f > f68)
            f68 = (float)f5c + f68;
        return;
    }
    facing = 0;
    if (target < 0)
        return;
    Car_m3hk *c = obj->car;
    Vec3_m3hk d, t, a, b, f, p;
    a.x = c->pos.x;
    a.y = c->pos.y;
    a.z = c->pos.z;
    b.x = c->side.x;
    b.y = c->side.y;
    b.z = c->side.z;
    f.x = c->up.x;
    f.y = c->up.y;
    f.z = c->up.z;
    d.x = c->fwd.x;
    d.y = c->fwd.y;
    d.z = c->fwd.z;
    FUN_40f050(&t, &b, -0.353f);
    FUN_40ef10(&a, &t);
    FUN_40f050(&t, &f, 0.99f);
    FUN_40ef10(&a, &t);
    FUN_40f050(&t, &d, -0.345f);
    FUN_40ef10(&a, &t);
    FUN_507240(&p);
    FUN_409f90(FUN_44bea0());
    FUN_40a7d0(&p, &p);
    FUN_40a010();
    FUN_40efa0(&t, &p, &a);
    t.y = 0.0f;
    d.x = 0.0f - d.x;
    d.y = 0.0f;
    d.z = 0.0f - d.z;
    FUN_40eeb0(&t);
    FUN_40eeb0(&d);
    if (FUN_40efd0(&d, &t) > 0.5f)
        facing = 1;
    float ang = (float)(atan2(d.x, d.z) - atan2(t.x, t.z));
    angle = ang;
    if ((-3.1415927f) > ang)
        angle = ang + 6.2831855f;
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    if (0.50265485f > fabs(angle))
        grade = (unsigned char)(int)((g_62806c - fabs(angle) * 1.9894367f) * g_628244 + 0.5f);
    if (FUN_4536f0(0x10))
    {
        f28 = grade;
        int n = f58;
        timer = (n - n / 2 + 240) / f5c + 0x68;
        f68 = (float)-(f60 + n);
        FUN_440a10(0x18d, 1);
        FUN_440a10(0x187, 1);
        FUN_440a10(0x20, 0xfa);
        FUN_440a10(0x11a, 0x1a);
        FUN_440a10(0x16a, 0x15);
        FUN_440a10(8, 0x18);
        FUN_440a10(0x167, 1);
        FUN_440a10(0x181, 1);
        FUN_449040(1);
        obj->f188 = 1;
        FUN_424940(0x174);
        f20 = 1;
        f70 = 1;
        f74 = 1;
        f78 = 20;
        FUN_42ef70();
    }
}
KEEP_METHOD(void, Mini_m3hk, FUN_507950, (Ent_m3hk *))

struct Honk_m3hk
{
    int pad0;
    int pitch;
    int coli0;
    float sub0;
    float sub1;
    int coli1;
};

extern Honk_m3hk g_854d1c[];
extern char g_5e5a10[];
extern char g_5e5a0c[];
extern char g_5e59d4[];
extern char g_5e59c0[];
extern char g_5e59a8[];
extern char g_5e598c[];
extern char g_5e5978[];
extern char g_5e5964[];
extern char g_5e594c[];
extern char g_5e5934[];
extern char g_5e5920[];
extern char g_5e5914[];
extern char g_5e5908[];
extern double g_628090;

extern "C" int sprintf(char *, const char *, ...);
extern "C" size_t strlen(const char *);
void *FUN_4239c0(const char *, const char *);
void FUN_423f40(const void *, int, int, void *);
void FUN_423bd0(void *);

struct HonkSaver_m3hk
{
    char pad0[0xc];
    int count;

    void FUN_508b00();
};

void HonkSaver_m3hk::FUN_508b00()
{
    char name[15] = "SavedHornHonks";
    char line[0x200];
    char path[0x50];
    sprintf(path, g_5e5a10, name);
    void *f = FUN_4239c0(path, g_5e5a0c);
    if (!f)
        return;
    sprintf(line, g_5e59d4);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e59c0);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e59d4);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e59a8, name);
    FUN_423f40(line, strlen(line), 1, f);
    Honk_m3hk *h = g_854d1c;
    for (int i = 0; i < count; i++, h++)
    {
        sprintf(line, g_5e598c);
        FUN_423f40(line, strlen(line), 1, f);
        sprintf(line, g_5e5978, h->pitch);
        FUN_423f40(line, strlen(line), 1, f);
        sprintf(line, g_5e5964, h->coli0);
        FUN_423f40(line, strlen(line), 1, f);
        sprintf(line, g_5e594c, (double)h->sub0);
        FUN_423f40(line, strlen(line), 1, f);
        sprintf(line, g_5e5934, (double)h->sub1);
        FUN_423f40(line, strlen(line), 1, f);
        sprintf(line, g_5e5920, h->coli1);
        FUN_423f40(line, strlen(line), 1, f);
        sprintf(line, g_5e5914);
        FUN_423f40(line, strlen(line), 1, f);
    }
    sprintf(line, g_5e598c);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e5978, -1);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e5964, -1);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e594c, g_628090);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e5934, g_628090);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e5920, 0);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e5914);
    FUN_423f40(line, strlen(line), 1, f);
    sprintf(line, g_5e5908);
    FUN_423f40(line, strlen(line), 1, f);
    FUN_423bd0(f);
}
KEEP_METHOD(void, HonkSaver_m3hk, FUN_508b00, ())

struct Surf_m3hk;

struct SurfVt_m3hk
{
    void *q;
    void *a;
    unsigned long(__stdcall *Release)(Surf_m3hk *self);
};

struct Surf_m3hk
{
    SurfVt_m3hk *vt;
};

struct View_m3hk
{
    unsigned int x, y, w, h;
    float zmin, zmax;
};

struct Dev_m3hk;

struct DevVt_m3hk
{
    char pad0[0x94];
    long(__stdcall *SetRenderTarget)(Dev_m3hk *self, unsigned int i, Surf_m3hk *s);
    long(__stdcall *GetRenderTarget)(Dev_m3hk *self, unsigned int i, Surf_m3hk **s);
    char pad9c[0xbc - 0x9c];
    long(__stdcall *SetViewport)(Dev_m3hk *self, View_m3hk *v);
    long(__stdcall *GetViewport)(Dev_m3hk *self, View_m3hk *v);
};

struct Dev_m3hk
{
    DevVt_m3hk *vt;
};

struct __declspec(align(16)) Mat_m3hk
{
    float m[16];
};

struct Cam_m3hk
{
    char pad0[0xa0];
    float fa0;
    float fov;
    char pada8[4];
    float fac;
    char padb0[0xf8 - 0xb0];
    Vec3_m3hk eye;
    Vec3_m3hk at;
    char pad110[0x140 - 0x110];
    Mat_m3hk m;
};

struct Info2_m3hk
{
    int id;
};

struct Ent2_m3hk
{
    char pad0[0x58];
    Info2_m3hk *info;
};

struct Obj2_m3hk
{
    char pad0[0x80];
    Ent2_m3hk *ent;
    char pad84[0x7660 - 0x84];
    void *car;
};

struct Vec4_m3hk
{
    float x, y, z, w;
};

extern Dev_m3hk *g_89bd60_hk;
extern Cam_m3hk *g_79f574;
extern Car_m3hk *g_799d18_hk;
extern int g_5e5850[2];

void FUN_40ef40(Vec3_m3hk *out, const Vec3_m3hk *a, const Vec3_m3hk *b);
void FUN_40eff0(Vec3_m3hk *out, const Vec3_m3hk *a, const Vec3_m3hk *b);
float FUN_40f0e0(const Vec3_m3hk *v);
float FUN_449320(float);
float FUN_449350(float);
void FUN_484df0(Cam_m3hk *);
void FUN_484c90(Cam_m3hk *, int, int);
void FUN_449220();
void FUN_483c10(Cam_m3hk *);
char *FUN_4082b0(int, int, int);

struct Mirror_m3hk
{
    char pad0[4];
    Obj2_m3hk *obj;
    int id;
    char padc[0x10 - 0xc];
    int f10;
    char pad14[0x1c - 0x14];
    int f1c;
    int pending;
    char pad24[0x30 - 0x24];
    int colours;
    Vec4_m3hk col[2];
    unsigned int w;
    unsigned int h;
    char pad5c[0x64 - 0x5c];
    float zoom;
    char pad68[0x80 - 0x68];
    Surf_m3hk *target;

    void FUN_507240(Vec3_m3hk *);
    void FUN_507de0();
};

// NONMATCHING: only the reload of the device pointer before the saved render target is scheduled the other way round
void Mirror_m3hk::FUN_507de0()
{
    Obj2_m3hk *o = obj;
    if (!o || !o->ent || !o->car || !o->ent->info || o->ent->info->id != id)
        return;
    if (pending)
    {
        Surf_m3hk *old;
        g_89bd60_hk->vt->GetRenderTarget(g_89bd60_hk, 0, &old);
        g_89bd60_hk->vt->SetRenderTarget(g_89bd60_hk, 0, target);
        View_m3hk vp;
        g_89bd60_hk->vt->GetViewport(g_89bd60_hk, &vp);
        View_m3hk nv = vp;
        nv.h = h;
        nv.w = w;
        g_89bd60_hk->vt->SetViewport(g_89bd60_hk, &nv);
        Cam_m3hk *cam = g_79f574;
        float fov = cam->fov;
        Car_m3hk *c = g_799d18_hk;
        Vec3_m3hk eye = cam->eye;
        Vec3_m3hk at = cam->at;
        float fac = cam->fac;
        Mat_m3hk m = cam->m;
        Vec3_m3hk pos, side, up, fwd, t, e;
        pos.x = c->pos.x;
        pos.y = c->pos.y;
        pos.z = c->pos.z;
        side.x = c->side.x;
        side.y = c->side.y;
        side.z = c->side.z;
        up.x = c->up.x;
        up.y = c->up.y;
        up.z = c->up.z;
        fwd.x = c->fwd.x;
        fwd.y = c->fwd.y;
        fwd.z = c->fwd.z;
        FUN_40f050(&t, &side, -0.353f);
        FUN_40ef40(&e, &pos, &t);
        FUN_40f050(&t, &up, 0.99f);
        FUN_40ef10(&e, &t);
        FUN_40f050(&t, &fwd, -0.345f);
        FUN_40ef10(&e, &t);
        cam->eye = e;
        FUN_507240(&cam->at);
        FUN_409f90(FUN_44bea0());
        FUN_40a7d0(&cam->at, &cam->at);
        FUN_40a010();
        up.x = 0.0f;
        up.y = g_62806c;
        up.z = 0.0f;
        FUN_40efa0(&fwd, &cam->at, &cam->eye);
        FUN_40eeb0(&fwd);
        FUN_40eff0(&side, &up, &fwd);
        FUN_40eeb0(&side);
        float z = zoom * 1.2732395f;
        if (z > g_62806c)
            z = g_62806c;
        else if ((-1.0f) > z)
            z = (-1.0f);
        FUN_40f050(&side, &side, z * 5.0f);
        FUN_40ef10(&cam->at, &side);
        FUN_40efa0(&t, &cam->at, &cam->eye);
        float len = FUN_40f0e0(&t);
        float a = (float)atan2(FUN_40f0e0(&t) * 0.5f, len);
        cam->fov = a;
        cam->fac = a;
        cam->fa0 = FUN_449350(FUN_449320(a * 0.5f)) * 2.0f;
        FUN_484df0(cam);
        FUN_484c90(cam, 1, 0);
        FUN_449220();
        cam->eye = eye;
        cam->at = at;
        cam->fac = fac;
        cam->fov = fov;
        cam->m = m;
        FUN_483c10(cam);
        FUN_484df0(cam);
        FUN_484c90(cam, 0, 1);
        g_89bd60_hk->vt->SetViewport(g_89bd60_hk, &vp);
        g_89bd60_hk->vt->SetRenderTarget(g_89bd60_hk, 0, old);
        old->vt->Release(old);
        if (pending)
        {
            f10 = -1;
            f1c = 2;
            pending = 0;
        }
    }
    if (colours == 1)
    {
        for (int i = 0; i < 2; i++)
            *(Vec4_m3hk *)(FUN_4082b0(g_5e5850[i], 0, 0) + 0x28) = col[i];
        colours = 2;
    }
}
KEEP_METHOD(void, Mirror_m3hk, FUN_507de0, ())
