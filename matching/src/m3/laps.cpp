// Race HUD lap time list (FUN_4be4b0).
#include "matching.h"
#include <stdio.h>

struct Car_m3lp
{
    char pad0[0x13];
    char kind;
    char pad14[0x68 - 0x14];
    int course;
};

struct Pos_m3lp
{
    int x;
    int y;
};

extern char g_8448a6;
extern float g_8448ac;
extern char g_844895[];
extern Pos_m3lp g_5c7080[];
extern int g_5c7058[];
extern int g_689220;
extern int g_68921c;
extern char g_5c7048[];

void FUN_4be020();
void FUN_4be150();
bool FUN_48b310();
bool FUN_48b350();
char FUN_48b1a0();
void FUN_429530(int id, float x, float y, int a, int b);
void FUN_428980(int id, int a, int b);
int FUN_44c940(int course);
void FUN_42d280(int id, int x, int y, int a, float s, unsigned int color);
void FUN_4297f0(unsigned int color);
int FUN_4505a0(int lap);
int FUN_450570();
void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, int t);
void FUN_449b30(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, int t, int u);
unsigned int FUN_467840(int, int, int);
void FUN_4ba9d0(int x, int w, int y, char *text, int font, float scale);

struct Vec3_m3lp
{
    float x, y, z;
};

struct Cam_m3lp
{
    char pad0[0xb0];
    int fb0;
    int fb4;
    char padb8[0x140 - 0xb8];
    float m140[16];
};

struct Obj_m3lp
{
    char pad0[0xb0];
    float mb0[16];
    char padf0[0xb68 - 0xf0];
    float speed;
    char padb6c[0xc5c - 0xb6c];
    unsigned int flags;
};

extern Cam_m3lp *g_79f574;
extern const float g_628244;

Obj_m3lp *FUN_47f120();
int FUN_4ba0e0(Obj_m3lp *o);
void FUN_409f90(const float *m);
void FUN_40a7d0(Vec3_m3lp *out, const Vec3_m3lp *v);
void FUN_40a170(const float *m);
float FUN_449940(int, int, Vec3_m3lp *, Vec3_m3lp *);
void FUN_40a010();
void FUN_429580(int id, float x, float y, int, int, float a);

// NONMATCHING: written with its caller FUN_4be4b0 (obj in eax, needle in ebx), not compared in detail yet
void FUN_4bbaf0(Car_m3lp *car, Obj_m3lp *o, float *cur)
{
    Cam_m3lp *cam = g_79f574;
    if (!o || !(o->flags & 0x2000))
        return;
    float target = o->speed;
    if (!FUN_4ba0e0(o))
        target = 0.0f;
    Vec3_m3lp p;
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f;
    FUN_409f90(o->mb0);
    FUN_40a7d0(&p, &p);
    FUN_40a170(cam->m140);
    FUN_449940(cam->fb0, cam->fb4, &p, &p);
    FUN_40a010();
    float t;
    if (p.z > g_628244)
        t = 0.0f;
    else
    {
        if ((-7e+02f) > p.z)
            target = 0.0f;
        t = target;
    }
    if (p.z > 0.0f || (-2.4e+02f) > p.y)
        p.y = (-2.4e+02f);
    float c = *cur;
    if (c > t)
    {
        c -= 0.05f;
        *cur = c;
        if (t > c)
            *cur = t;
    }
    else
    {
        c += 0.05f;
        *cur = c;
        if (c > t)
            *cur = t;
    }
    FUN_429580(0x2c0023, p.x + 3.2e+02f, 2.4e+02f - p.y - 32.0f, 0, 0, *cur);
}

// NONMATCHING: not compared in detail yet
void FUN_4be4b0(Car_m3lp *car)
{
    unsigned short h, m, ms, s;
    char buf[32];
    FUN_4be020();
    FUN_4be150();
    if (g_8448a6)
    {
        FUN_4bbaf0(car, FUN_47f120(), &g_8448ac);
    }
    if (FUN_48b310())
    {
        if (car->kind == 1)
            FUN_429530(0x2c00aa, -110.0f, 2.0f, 5, 1);
        else
            FUN_429530(0x2c00a9, -110.0f, 2.0f, 5, 1);
    }
    else
    {
        int id;
        switch (FUN_48b1a0())
        {
        case 0:
            id = 0x2c00ad;
            break;
        case 1:
            id = 0x2c00ab;
            break;
        default:
            id = 0x2c00ac;
            break;
        }
        FUN_428980(id, 5, 0);
        if (car->kind == 1)
            FUN_428980(0x2c00aa, 5, 0);
        else
            FUN_428980(0x2c00a9, 5, 0);
    }
    int first = FUN_44c940(car->course) - 4;
    if (first < 0)
        first = 0;
    int i = first;
    if (i < FUN_44c940(car->course))
    {
        int n = first + 1;
        int y = 0x53;
        Pos_m3lp *p = g_5c7080;
        do
        {
            FUN_42d280(0x2c0042, p->x, p->y, 0, 5.0f, 0xffffffff);
            int tens = n / 10;
            int ones = n % 10;
            if (tens > 0)
                FUN_42d280(g_5c7058[tens], p->x + g_689220, p->y, 0, 5.0f, 0xffffffff);
            FUN_42d280(g_5c7058[ones], p->x + g_68921c + g_689220, p->y, 0, 5.0f, 0xffffffff);
            if (g_844895[n])
            {
                FUN_4297f0(0xff00ff00);
                FUN_42d280(0x2c0059, p->x + 0x42, p->y - 6, 0, 5.0f, 0xff00ff00);
                FUN_42d280(0x2c0010, p->x + 0x74, p->y - 8, 0, 5.0f, 0xff00ff00);
            }
            else
            {
                FUN_42d280(0x2c0059, p->x + 0x42, p->y - 6, 0, 5.0f, 0xffffffff);
                FUN_42d280(0x2c0010, p->x + 0x74, p->y - 8, 0, 5.0f, 0xffffffff);
            }
            FUN_449ac0(&h, &m, &s, &ms, FUN_4505a0(i));
            if (h > 0 || m >= 10)
            {
                h = 0;
                m = 9;
                s = 59;
                ms = 999;
            }
            sprintf(buf, g_5c7048, m, s, ms);
            FUN_4ba9d0(10, 0x1cc, y, buf, 9, 1.0f);
            FUN_4297f0(0xffffffff);
            y += 0x15;
            i++;
            p++;
            n++;
        } while (i < FUN_44c940(car->course));
    }
    int nn = i + 1;
    if (FUN_48b310() && FUN_48b350())
    {
        unsigned int t = FUN_467840(1, 0, 3);
        if (t > 0)
        {
            FUN_42d280(0x2c0049, 0x193, 0x5f, 0, 5.0f, 0xffffffff);
            FUN_42d280(0x2c0059, 0x1cd, 0x5d, 0, 5.0f, 0xffffffff);
            FUN_42d280(0x2c0010, 0x1ff, 0x5b, 0, 5.0f, 0xffffffff);
            FUN_449ac0(&h, &m, &s, &ms, t);
            if (h > 0 || m >= 10)
            {
                h = 0;
                m = 9;
                s = 59;
                ms = 999;
            }
            sprintf(buf, g_5c7048, m, s, ms);
            FUN_4ba9d0(10, 0x1cc, 0x68, buf, 9, 1.0f);
        }
    }
    else
    {
        FUN_42d280(0x2c0042, g_5c7080[i - first].x, g_5c7080[i - first].y, 0, 5.0f, 0xffffffff);
        int tens = nn / 10;
        int ones = nn % 10;
        if (tens > 0)
            FUN_42d280(g_5c7058[tens], g_5c7080[i - first].x + g_689220, g_5c7080[i - first].y, 0, 5.0f, 0xffffffff);
        FUN_42d280(g_5c7058[ones], g_5c7080[i - first].x + g_68921c + g_689220, g_5c7080[i - first].y, 0, 5.0f, 0xffffffff);
    }
    int row = i - first;
    FUN_42d280(0x2c0059, g_5c7080[row].x + 0x42, g_5c7080[row].y - 6, 0, 5.0f, 0xffffffff);
    FUN_42d280(0x2c0010, g_5c7080[row].x + 0x74, g_5c7080[row].y - 8, 0, 5.0f, 0xffffffff);
    FUN_449b30(&h, &m, &s, &ms, FUN_450570(), 0);
    if (h > 0 || m >= 10)
    {
        h = 0;
        m = 9;
        s = 59;
        ms = 999;
    }
    sprintf(buf, g_5c7048, m, s, ms);
    FUN_4ba9d0(10, 0x1cc, row * 0x15 + 0x53, buf, 9, 1.0f);
}
