// Game functions of the m3 share (hundred-and-twenty-fifth batch).
#include "matching.h"

struct Vec3_m3du
{
    float x, y, z;
};

struct Mat_m3du
{
    float m[16];
};

struct Mdl_m3du
{
    int *FUN_4f1ef0();
    Mat_m3du *FUN_4f1ec0(int);
    char pad[0xa4];
};

struct Ent_m3du
{
    int model;
    unsigned int flags;
    int type;
    char padc[4];
    Mat_m3du world;
};

extern Mdl_m3du g_82f5f0[];
extern int g_82f388[];
extern int g_712e30;
extern int g_712e34;
extern int g_78024c;

void FUN_4052b0();
void FUN_4052c0();
void FUN_409f90(Mat_m3du *);
void FUN_409ef0();
void FUN_40a010();
void FUN_40a250(Vec3_m3du *);
void FUN_40a290(float, float, float);
void FUN_40a360(float, float, float);
void FUN_410670();
void FUN_404540();
void FUN_405350();
void FUN_4044f0(int, int, int, int, int);
void FUN_405360(int, int, int, int, int, int);
void FUN_514700(int *);
int FUN_514eb0(Ent_m3du *);
void FUN_513e90(Mdl_m3du *, int, int);
void FUN_514280(Mdl_m3du *, int, int, int, int);
void FUN_514b60(Ent_m3du *, Mdl_m3du *);

struct Drawer_514c30
{
    int f0;
    char pad4[0x4c];
    int f50;
    int f54;
    int f58;
    int f5c;

    void FUN_513d10(Mdl_m3du *);
    void FUN_513e40(Mdl_m3du *, int, int);
    void FUN_514c30(Ent_m3du *e);
};

void Drawer_514c30::FUN_514c30(Ent_m3du *e)
{
    Mdl_m3du *mdl = &g_82f5f0[e->model];
    unsigned int fl = e->flags;
    if (!(fl & 0x8000))
        return;
    if ((fl & 8) && !(fl & 4))
        return;
    FUN_4052b0();
    FUN_409f90(&e->world);
    FUN_409ef0();
    int t = e->type;
    if (t == 16 || t == 13 || t == 14 || t == 15)
        FUN_513d10(mdl);
    if (g_712e30 == 0)
        FUN_514700(mdl->FUN_4f1ef0());
    else if (g_712e30 == 1)
    {
        if (f0 == 0 && g_712e34 == 0)
            FUN_513e90(mdl, g_82f388[e->type], FUN_514eb0(e));
        else
        {
            FUN_514280(mdl, g_82f388[e->type], FUN_514eb0(e), 0, -1);
            FUN_4044f0(0, 0, 0, 0x80, 0);
            FUN_4044f0(1, 0, 0, 0x80, 0x10000007);
            FUN_405350();
            FUN_404540();
            FUN_4044f0(1, 0, 0, 0x80, 0x1000000f);
        }
    }
    FUN_40a010();
    FUN_410670();
    t = e->type;
    if (t == 3 || t == 4)
    {
        Mat_m3du *m = mdl->FUN_4f1ec0(0);
        Vec3_m3du v;
        FUN_409ef0();
        FUN_409f90(m);
        FUN_40a250(&v);
        FUN_40a010();
        FUN_40a290(v.x, 0.02f, v.z);
        FUN_40a360(20.0f, 1.0f, 20.0f);
        FUN_405360(g_78024c == 1 || g_78024c == 3 ? 0xc30023 : 0x12b0023, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
    FUN_409ef0();
    FUN_513e40(mdl, f50, f58);
    FUN_513e40(mdl, f54, f5c);
    t = e->type;
    if (t != 16 && t != 13 && t != 14 && t != 15)
        FUN_514b60(e, mdl);
    FUN_40a010();
    FUN_40a010();
    FUN_4052c0();
    FUN_404540();
}
KEEP_METHOD(void, Drawer_514c30, FUN_514c30, (Ent_m3du *))
