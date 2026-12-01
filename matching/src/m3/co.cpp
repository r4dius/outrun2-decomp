// Game functions of the m3 share (ninety-third batch).
#include "matching.h"

struct Model_514680;

struct Vec3_m3co
{
    float x, y, z;
};

struct Def_m3co
{
    int id;
    int name0;
    int name1;
    int name2;
    Vec3_m3co a;
    Vec3_m3co b;
    Vec3_m3co c;
    Vec3_m3co d;
};

struct Ev_m3co
{
    int f0;
    int f4;
    int type;
};

extern Def_m3co g_5e62f0;
extern Def_m3co g_5e6330;
extern Def_m3co g_5e6370;
extern Def_m3co g_5e63b0;
extern Model_514680 *g_82f388[];
int FUN_448cd0(int v);
int FUN_4066d0(unsigned int id, int v);
void FUN_4103f0(int, int);
void FUN_514680(Model_514680 *m);

struct Fx_514910
{
    int none;
    int f4;
    int f8;
    int id;
    int tex0;
    int tex1;
    int tex2;
    int tex3;
    Vec3_m3co a;
    Vec3_m3co b;
    Vec3_m3co c;
    Vec3_m3co d;
    int w;
    int h;

    void FUN_513840(int);
    void FUN_514910(Ev_m3co *e);
};

void Fx_514910::FUN_514910(Ev_m3co *e)
{
    Def_m3co *def = 0;
    none = 0;
    switch (e->type)
    {
    case 16:
        def = &g_5e62f0;
        w = 0x27;
        h = 0x38;
        break;
    case 13:
        def = &g_5e6330;
        w = 0x28;
        h = 0x38;
        break;
    case 14:
        def = &g_5e6370;
        w = 0x28;
        h = 0x38;
        break;
    case 15:
        def = &g_5e63b0;
        w = 0x28;
        h = 0x38;
        break;
    case 11:
    case 12:
    case 17:
    case 18:
        w = 0x15;
        h = 0x20;
        none = 1;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 19:
        w = 0x2d;
        h = 0x1d;
    default:
        none = 1;
        break;
    }
    FUN_513840(e->type);
    if (def)
    {
        id = def->id;
        tex0 = tex1 = FUN_448cd0(def->name0);
        tex2 = FUN_448cd0(def->name1);
        tex3 = FUN_448cd0(def->name2);
        a = def->a;
        b = def->b;
        c = def->c;
        d = def->d;
        f8 = 0;
        f4 = 0;
        if (tex0 != -1)
        {
            FUN_4066d0(tex0, 2);
            FUN_4103f0(tex0, 1);
        }
    }
    FUN_514680(g_82f388[e->type]);
}
KEEP_METHOD(void, Fx_514910, FUN_514910, (Ev_m3co *))
