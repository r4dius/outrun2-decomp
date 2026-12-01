#include "matching.h"

struct Slot_m3gp
{
    int used;
    char pad4[0x78];
};

extern int g_956500[21];
extern float g_956558[21];
extern Slot_m3gp g_95e028[21][64];
extern unsigned int g_7551b4;
extern int g_95b214;

// NONMATCHING: the float array zero goes through eax (short mov encodings) where the EXE uses edx and loads the slot pointer into eax early
void FUN_427e30()
{
    int i;
    for (i = 0; i < 21; i++)
    {
        g_956500[i] = 0;
        g_956558[i] = 0.0f;
    }
    for (i = 0; i < 21; i++)
    {
        for (int j = 0; j < 64; j++)
            g_95e028[i][j].used = 0;
    }
    g_7551b4 = 0xffffffff;
    g_95b214 = 0;
}

KEEP_FUNCTION(FUN_427e30)

struct Car_m3gp
{
    char pad0[6];
    unsigned char status;
    char pad7[0x1c4 - 7];
    float speed;
    char pad1c8[0x282 - 0x1c8];
    unsigned char air0;
    unsigned char air1;
    char pad284[0x2c8 - 0x284];
    float slip0;
    char pad2cc[0x2f8 - 0x2cc];
    float slip1;
    char pad2fc[0xdb4 - 0x2fc];
    float gain;
    char paddb8[4];
    float boost;
    char paddc0[0xe04 - 0xdc0];
    float scale;
    float delta;
    char pade0c[0xe64 - 0xe0c];
    float target;
};

unsigned char FUN_456d60();
int FUN_453720(int);

// NONMATCHING: final boost add: the EXE copies d and adds the stored boost from memory; ours loads boost and adds d (operand order)
void FUN_4a4ba0(Car_m3gp *c)
{
    if (FUN_456d60() <= 1)
    {
        c->delta = 0.0f;
        return;
    }
    float d = 0.0f;
    if (!(9.9999997e-05f >= c->speed) && !(c->air0 > 0) && !(c->air1 > 0) && !(c->slip0 > 0.0f) && !(c->slip1 > 0.0f) && !(c->status & 1))
    {
        float v = (c->target * c->boost - c->speed) / c->speed + 1.0f - c->boost;
        if (0.0f > v)
            v = 0.0f;
        else
        {
            float lim = 2.0f - c->boost;
            if (v > lim)
                v = lim;
        }
        float k = c->gain * v;
        k *= c->scale;
        float a = (float)FUN_453720(1) * k * 0.0039215689f;
        float step = (1.0f - (float)FUN_453720(2) * 0.0039215689f) * a - c->delta;
        if (-0.02f > step)
            step = -0.02f;
        else if (step > 0.003f)
            step = 0.003f;
        d = c->delta + step;
    }
    c->delta = d;
    c->boost = d + c->boost;
}

struct Mat_m3gp
{
    float m[16];
};

struct Cmd_m3gp
{
    int f0;
    unsigned int colour;
    unsigned int flags;
    int tex;
    int one;
    Mat_m3gp mat;
    float verts[12];
    float uv[8];
    float sx;
    float sy;
    int three0;
    int three1;
    int zero;
};

struct CmdEx_m3gp
{
    Cmd_m3gp c;
    Cmd_m3gp *link;
};

int FUN_47f110();
void FUN_42d0c0(CmdEx_m3gp *, float);

struct __declspec(align(16)) MatA_m3gp
{
    Mat_m3gp v;
};

// NONMATCHING: the command block sits 8 bytes lower in our frame (EXE frame 0x108 has a gap after the identity matrix); uv/vertex stores reorder
void FUN_4af280()
{
    MatA_m3gp a;
    Mat_m3gp &m = a.v;
    m.m[1] = 0.0f;
    m.m[2] = 0.0f;
    m.m[3] = 0.0f;
    m.m[4] = 0.0f;
    m.m[5] = 1.0f;
    m.m[6] = 0.0f;
    m.m[7] = 0.0f;
    m.m[8] = 0.0f;
    m.m[9] = 0.0f;
    m.m[10] = 1.0f;
    m.m[11] = 0.0f;
    m.m[12] = 0.0f;
    m.m[13] = 0.0f;
    m.m[14] = 0.0f;
    m.m[15] = 1.0f;
    m.m[0] = 1.0f;
    CmdEx_m3gp ex;
    ex.c.mat = m;
    ex.c.colour = 0xffffffff;
    ex.c.zero = 0;
    ex.c.flags = 0x18010;
    ex.c.one = 1;
    ex.c.tex = FUN_47f110();
    if (!ex.c.tex)
        return;
    ex.c.uv[2] = 1.0f;
    ex.c.uv[3] = 1.0f;
    ex.c.uv[5] = 1.0f;
    ex.c.uv[1] = 0.0f;
    ex.c.uv[4] = 0.0f;
    ex.c.uv[6] = 0.0f;
    ex.c.uv[7] = 0.0f;
    ex.c.verts[0] = 0.0f;
    ex.c.verts[1] = 0.0f;
    ex.c.verts[2] = 0.0f;
    ex.c.verts[3] = 0.0f;
    ex.c.verts[4] = 480.0f;
    ex.c.verts[5] = 0.0f;
    ex.c.verts[6] = 640.0f;
    ex.c.verts[7] = 0.0f;
    ex.c.verts[8] = 0.0f;
    ex.c.verts[9] = 640.0f;
    ex.c.verts[10] = 480.0f;
    ex.c.verts[11] = 0.0f;
    ex.c.uv[0] = 1.0f;
    FUN_42d0c0(&ex, 0.0f);
}

KEEP_FUNCTION(FUN_4af280)

struct Vec3_m3gp
{
    float x, y, z;
};

struct Pop_m3gp
{
    char pad0[0x40];
    Vec3_m3gp pos;
    char pad4c[4];
    float scale;
    unsigned int flags;
    char pad58[0x10];
    float pitch;
    float yaw;
    float roll;
    float t;
    char pad78[4];
    int state;
    int f80;
    char pad84[0x10];
    int active;
    int frame;
    char pad9c[4];
    int frames;
};

struct Cam_m3gp
{
    char pad0[0xb0];
    float sx;
    float sy;
    char padb8[0x140 - 0xb8];
    char view[0x40];
};

struct Pos_m3gp
{
    char pad0[0x14];
    float x;
    float y;
    float z;
};

struct Obj_7f9460_m3gp
{
    int FUN_55a930();
};

extern Cam_m3gp *g_79f574;
extern Pos_m3gp *g_799d18_m3gp;
extern Obj_7f9460_m3gp g_7f9460;

int FUN_45c440();
void FUN_409f30();
void FUN_409f90(void *);
void FUN_40a010();
void FUN_40a0d0(void *);
void FUN_40a2d0(const Vec3_m3gp *);
void FUN_40a360(float, float, float);
void FUN_40a3e0(float);
void FUN_40a410(float);
void FUN_40a440(float);
float FUN_449940(float sx, float sy, const Vec3_m3gp *p, Vec3_m3gp *out);
void FUN_429530(int, float, float, int, int);

void FUN_4aa620(Pop_m3gp *o)
{
    Cam_m3gp *cam = g_79f574;
    Pos_m3gp *car = g_799d18_m3gp;
    if (!g_7f9460.FUN_55a930() && FUN_45c440() != 15)
        return;
    if (!o->state && (!(o->flags & 1) || !o->active))
        return;
    float t = o->t + 0.016666668f;
    o->state = 0;
    o->f80 = -1;
    o->t = t;
    float y = t * 25.0f - t * t * 39.200001f + car->y;
    if (t > 0.31887755f)
    {
        o->scale -= 0.015f;
        if (0.0f > o->scale)
        {
            o->scale = 0.0f;
            o->active = 0;
        }
    }
    o->yaw += 20.0f;
    o->pos.x = car->x;
    o->pos.y = y;
    o->pos.z = car->z;
    Vec3_m3gp *p = &o->pos;
    FUN_409f30();
    FUN_40a2d0(p);
    FUN_40a410(o->yaw);
    FUN_40a3e0(o->pitch);
    FUN_40a440(o->roll);
    FUN_40a360(o->scale, o->scale, o->scale);
    FUN_40a0d0(o);
    FUN_40a010();
    FUN_409f90(cam->view);
    Vec3_m3gp s;
    FUN_449940(cam->sx, cam->sy, p, &s);
    FUN_40a010();
    FUN_429530(0x2c0000, s.x, -s.y, 5, o->frame);
    if (++o->frame >= o->frames)
        o->frame = o->frames + 1;
}

KEEP_FUNCTION(FUN_4aa620)
