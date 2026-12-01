// Course progress flags set when a car reaches a checkpoint.
#include "matching.h"

struct Vec3_4513c0
{
    float x;
    float y;
    float z;
};

struct Car_4513c0
{
    char pad0[0x5c];
    int f5c;
    char pad60[4];
    short f64;
    char pad66[2];
    int course;
    char pad6c[0x184 - 0x6c];
    int f184;
    char pad188[4];
    short f18c;
    char pad18e[0xd28 - 0x18e];
    Vec3_4513c0 pos;
};

struct Menu_7f9460
{
    int FUN_55a930();
};

extern unsigned int g_7d39f0;
extern float g_7d39f8;
extern float g_7d3888;
extern float g_7d3838[];
extern int g_780258;
extern Menu_7f9460 g_7f9460;
extern int g_7f95a8;
extern int g_7d3188;

bool FUN_48b350();
int FUN_46c500();
int FUN_44c940(int);
int FUN_44c940_s(int);
void *FUN_44bec0();
void FUN_409f90(void *);
void FUN_40a240();
void FUN_40a7d0(Vec3_4513c0 *out, const Vec3_4513c0 *v);
void FUN_40a010();
void FUN_44b900(int);
void FUN_451140(int, int);
void FUN_46c410(int);
int FUN_451350(int);
void FUN_46c400(int);
bool FUN_44b7b0(int);

void FUN_4513c0(Car_4513c0 *car)
{
    int variant;
    if (g_7d39f0 & 4)
        return;
    variant = g_780258;
    if ((g_7f9460.FUN_55a930() && g_7f95a8) || (variant == 7 && FUN_48b350()))
    {
        if (!FUN_46c500() && variant != 7)
        {
            if (car->f5c && !car->f184)
            {
                g_7d39f0 |= 4;
                g_7d39f8 = g_7d3888;
                g_7d3838[FUN_44c940_s(car->course)] = g_7d39f8;
            }
        }
        else
        {
            int course = FUN_44c940_s(car->course);
            int r;
            if (car->f5c && car->f64 == 0x38 && car->f18c != 0x38)
            {
                Vec3_4513c0 v;
                FUN_409f90(FUN_44bec0());
                FUN_40a240();
                FUN_40a7d0(&v, &car->pos);
                FUN_40a010();
                if (0.0f > v.x)
                {
                    FUN_44b900(0);
                    FUN_451140(course, 0);
                    FUN_46c410(1);
                }
                else
                {
                    FUN_44b900(1);
                    FUN_451140(course, 1);
                    FUN_46c410(2);
                }
            }
            r = FUN_451350(course);
            if (car->f5c && r == 1 && car->f64 > 0x96)
            {
                g_7d39f0 |= 4;
                FUN_46c400(r);
                g_7d39f8 = g_7d3888;
                g_7d3838[FUN_44c940_s(car->course)] = g_7d39f8;
            }
        }
    }
    if (g_7d3188 && FUN_44b7b0(0) && car->f5c && !car->f184)
    {
        g_7d39f0 |= 4;
        g_7d39f8 = g_7d3888;
        g_7d3838[FUN_44c940_s(car->course)] = g_7d39f8;
    }
}

struct Car_450ac0
{
    char pad0[0x5c];
    int f5c;
    char pad60[4];
    short f64;
    char pad66[2];
    int course;
    char pad6c[0x1c4 - 0x6c];
    float speed;
};

extern int g_78026c;
extern int g_78024c;
extern Car_450ac0 *g_799d18_s;
extern char g_637911;
extern int g_7d394c;
extern int g_7d39dc;
extern int g_7d3930;
extern float g_7d3938;
extern short g_7d3940;
extern int g_7d3740;
extern float g_7d3878;

short FUN_49b2d0();
int FUN_456d50();
int FUN_456d40();
int FUN_456de0(int);
unsigned short FUN_43d470(int);
void FUN_4aeef0(int, int, float);
void FUN_49a650_f(int, int, int, int, int, float);
void FUN_458450();

// NONMATCHING: the s64/ratio division is x87 in the EXE (fild/fdivr); source form of the conversion not found
void FUN_450ac0()
{
    int mode = g_78026c;
    Car_450ac0 *car = g_799d18_s;
    int done;
    if (FUN_49b2d0() > 0x3c)
        return;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
    {
        if (g_780258 == 4)
            goto timed;
        if (g_7d39f0 & 4)
            return;
        if (g_637911)
            g_7d394c--;
        done = g_7d394c <= 0;
    }
    else
    {
        if (g_780258 != 4)
            return;
    timed:
        if (g_637911)
            g_7d394c--;
        if (FUN_456d50() == 1)
        {
            int t = FUN_456d40();
            g_7d394c = t;
            done = t <= 0;
        }
        else
        {
            if (g_7d39f0 & 4)
                return;
            done = FUN_456de0(g_7d394c);
        }
    }
    if (g_7d39dc < 0x57e3f)
        g_7d39dc++;
    else
        g_7d39dc = 0x57e3f;
    if (g_7d3930 < 0x57e3f)
    {
        g_7d3938 += car->speed;
        g_7d3930++;
        g_7d3888 = g_7d3938 / (float)g_7d3930 * 216.72f;
    }
    else
        g_7d3930 = 0x57e3f;
    if (done)
    {
        Car_450ac0 *c = g_799d18_s;
        int course = c->course;
        int index = FUN_44c940(course);
        int id = c->f5c;
        float pos = c->f64;
        float ratio = (float)(pos / (double)FUN_43d470(id));
        FUN_4aeef0(id, index, ratio);
        if (!(g_7d39f0 & 1))
        {
            float pct = ratio * 100.0f;
            int player = id == 0;
            FUN_49a650_f(g_780258, g_78024c, course, player, (g_7d39f0 >> 4) & 1, pct);
            g_7d3940 = (short)course;
            g_7d3740 = player;
            g_7d3878 = pct;
            FUN_458450();
        }
        g_7d39f0 = (g_7d39f0 & ~8) | 1;
    }
}
KEEP_FUNCTION(FUN_450ac0)
