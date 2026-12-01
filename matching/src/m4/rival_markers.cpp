#include "matching.h"
// Rival position markers drawn over visible opponents.

struct Vec3_4babf0
{
    float x;
    float y;
    float z;
};

struct Matrix_4babf0
{
    float m[4][4];
};

struct View_4babf0
{
    char pad0[0xb0];
    float screenX;
    float screenY;
    char padb8[0x1c];
    Vec3_4babf0 eye;
    char pade0[0x60];
    Matrix_4babf0 view;
};

struct Car_4babf0
{
    char pad0[8];
    unsigned char flags8;
    char pad9[0xb];
    Vec3_4babf0 pos;
    char pad20[0x90];
    Matrix_4babf0 world;
    char padf0[0x170];
    unsigned short course;
    char pad262[0xc2];
    int state;
    char pad328[0x934];
    unsigned int flags;
    char padc60[0x3f4];
    int driver;
};

struct Hit_4babf0
{
    unsigned char flags;
    char pad1[3];
    Vec3_4babf0 pos;

    Hit_4babf0()
    {
        *(int *)&pos.x = 0;
    }
};

struct Slot_4bb640
{
    Car_4babf0 *car;
    char pad4[0x38];
};

void FUN_409f90(const Matrix_4babf0 *m);
void FUN_40a170(const Matrix_4babf0 *m);
void FUN_40a7d0(Vec3_4babf0 *out, const Vec3_4babf0 *v);
void FUN_40a010();
void FUN_40efa0(Vec3_4babf0 *out, const Vec3_4babf0 *a, const Vec3_4babf0 *b);
void FUN_40ef40(Vec3_4babf0 *out, const Vec3_4babf0 *a, const Vec3_4babf0 *b);
void FUN_40f050(Vec3_4babf0 *out, const Vec3_4babf0 *v, float s);
int FUN_43eb60(int mask, Vec3_4babf0 *p, int *a, int *b, Hit_4babf0 *hit);
float FUN_449940(float sx, float sy, const Vec3_4babf0 *p, Vec3_4babf0 *out);
void FUN_429580(unsigned int id, float x, float y, int colour, int frame, float alpha);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42cca0(int);
void FUN_42cc00(int, int);
void FUN_42c360(int);
void FUN_42ccb0(int);
void FUN_42cdd0(const char *, ...);
const char *FUN_457a20(int driver);
extern Car_4babf0 *g_799d18;
extern int g_689208;
extern int g_689204;
extern unsigned int g_5c6fa0[];
extern const char g_626468[];

extern View_4babf0 *g_79f574;
extern Slot_4bb640 g_799d18_slots[24];
extern unsigned char g_79fb50[];
extern int g_689210;
extern int g_68920c;

// NONMATCHING: the EXE keeps the visible flag in ebx and lays out the locals hit, p, r, d upwards
int FUN_4babf0(View_4babf0 *v, Car_4babf0 *car)
{
    Hit_4babf0 hit;
    Vec3_4babf0 p = car->pos;
    Vec3_4babf0 r;
    Vec3_4babf0 d;
    FUN_409f90(&v->view);
    FUN_40a7d0(&p, &p);
    FUN_40a010();
    if (p.z > 0.0f)
        return 0;
    bool visible = true;
    FUN_40efa0(&d, &car->pos, &v->eye);
    for (int i = 0; i < 10; i++)
    {
        FUN_40f050(&hit.pos, &d, (i + 1) * 0.1f);
        FUN_40ef40(&hit.pos, &hit.pos, &v->eye);
        hit.pos.y += 2.0f;
        r = hit.pos;
        FUN_43eb60(0x100, &r, 0, 0, &hit);
        if (!(visible & hit.flags) && r.y > hit.pos.y)
            return 0;
    }
    return visible;
}

// NONMATCHING: the EXE frame has one more stack slot (register allocation)
void FUN_4bb640()
{
    View_4babf0 *v = g_79f574;
    int seen = 0;
    float nearest;
    for (int idx = 1; idx < 24; idx++)
    {
        if ((g_79fb50[idx] & 3) != 2)
            continue;
        Car_4babf0 *car = g_799d18_slots[idx].car;
        if (car->state != 5 || (car->flags & 0x800000))
            continue;
        if (!FUN_4babf0(v, car))
            continue;
        Vec3_4babf0 p;
        p.x = 0.0f;
        p.y = 0.0f;
        p.z = 0.0f;
        FUN_409f90(&car->world);
        FUN_40a7d0(&p, &p);
        FUN_40a170(&v->view);
        FUN_449940(v->screenX, v->screenY, &p, &p);
        FUN_40a010();
        float z = p.z;
        int h = g_689210 - (int)(z * (-2.0f));
        if (h < g_68920c)
            h = g_68920c;
        p.x += 320.0f;
        p.y = 240.0f - p.y - (float)h;
        int mode;
        if (!seen)
        {
            seen = 1;
            mode = 1;
            nearest = z;
        }
        else if (z > nearest)
            mode = 2;
        else
            mode = 0;
        FUN_429580(0x2c00cb, p.x, p.y, mode, 0, 0.8f);
    }
}
KEEP_FUNCTION(FUN_4bb640)

// NONMATCHING: the EXE keeps the view in ebx with a stack copy and converts the name alpha on x87
void FUN_4bb300()
{
    Car_4babf0 *me = g_799d18;
    View_4babf0 *v = g_79f574;
    int seen = 0;
    float nearest;
    for (int idx = 1; idx < 24; idx++)
    {
        if ((g_79fb50[idx] & 3) != 2)
            continue;
        Car_4babf0 *car = g_799d18_slots[idx].car;
        if (car->state != 5 || (car->flags8 & 1))
            continue;
        int gap = me->course - car->course;
        if (gap > 50 || gap < -50)
            continue;
        Vec3_4babf0 p;
        p.x = 0.0f;
        p.y = 0.0f;
        p.z = 0.0f;
        FUN_409f90(&car->world);
        FUN_40a7d0(&p, &p);
        FUN_40a170(&v->view);
        FUN_449940(v->screenX, v->screenY, &p, &p);
        FUN_40a010();
        if (-500.0f > p.z)
            continue;
        if (!FUN_4babf0(v, car))
            continue;
        int h = g_689208 - (int)(p.z * (-2.0f));
        if (h < g_689204)
            h = g_689204;
        p.x += 320.0f;
        p.y = 240.0f - p.y - (float)h;
        int mode;
        if (!seen)
        {
            seen = 1;
            mode = 1;
            nearest = p.z;
        }
        else if (p.z > nearest)
            mode = 2;
        else
            mode = 0;
        float d = 0.0f - p.z;
        float marker = 0.8f;
        if (d > 400.0f)
            marker = (1.0f - (d - 400.0f) * 0.01f) * 0.8f;
        float name = 0.0f;
        if (d < 150.0f)
        {
            if (d < 100.0f)
            {
                name = 1.0f;
                goto draw_name;
            }
            name = 1.0f - (d - 100.0f) * 0.02f;
            marker = (1.0f - name) * 0.8f;
        }
        if (marker > 0.0f)
            FUN_429580(g_5c6fa0[car->driver], p.x, p.y, mode, 0, marker);
        if (name > 0.0f)
        {
        draw_name:
            unsigned int colours[6];
            colours[0] = 0xff0000;
            colours[1] = 0xefcc00;
            colours[2] = 0x191919;
            colours[3] = 0xffffff;
            colours[4] = 0x3bc729;
            colours[5] = 0x29a0c7;
            FUN_42ca60(9);
            FUN_42cc60(1.0f, 1.0f);
            FUN_42cca0(((int)(long)(name * (double)255.0f) << 24) | colours[car->driver]);
            FUN_42cc00((int)p.x, (int)p.y);
            FUN_42c360(4);
            FUN_42ccb0(0);
            FUN_42ccb0(mode);
            FUN_42cdd0(g_626468, FUN_457a20(car->driver));
        }
    }
}
KEEP_FUNCTION(FUN_4bb300)
