#include "matching.h"
// Course select screen: direction arrows and branch signs around the course map.

struct Matrix_44e290
{
    float m[4][4];
};

struct Range_44e290
{
    int kind;
    int bank;
    int *models;
    char padc[0x50];
    short lo;
    short hi;
    char pad60[0x10];
    int frames;
};

struct Race_44e290
{
    char pad0[0x5c];
    int rival;
    char pad60[4];
    short pos;
    char pad66[2];
    int course;
};

struct Entry_44e290
{
    int f0;
    int id;
    int value;
    char padc[0x6c];
};

struct Map_44e290
{
    char pad0[8];
    int f8;
    char padc[8];
    Range_44e290 *range;
    char pad18[0xc];
    int f24;
    int f28;
    int f2c;
    int f30;
};

struct Menu_55a930
{
    int FUN_55a930();
};

extern int g_780258;
extern int g_635f2c;
extern int g_635f30;
extern int g_7d33c4;
extern Entry_44e290 *g_7d33bc_e;
extern int g_7d2e88;
extern Matrix_44e290 g_7d3190;
extern char g_7d33d0;
extern Map_44e290 *g_7d3188;
extern Menu_55a930 g_7f9460;
extern int g_7f95a8;
extern int g_7d2e78;
extern char g_6368b0[];
extern Race_44e290 *g_799d18;

int FUN_4872e0();
int FUN_487320();
int FUN_451350(int);
void FUN_40a170(const Matrix_44e290 *m);
void FUN_4052b0();
void FUN_4052c0();
int FUN_46c500();
char FUN_4957f0();
bool FUN_48b310();
char FUN_495490();
void FUN_409ef0();
void FUN_4044e0(int v);
void FUN_40a010();
void FUN_405360(int id, int temporary, int list, int count, int frames, int flag);

static inline Entry_44e290 *Find_44e290(int id)
{
    for (int i = 0; i < g_7d33c4; i++)
    {
        if (g_7d33bc_e[i].id == id)
            return &g_7d33bc_e[i];
    }
    return 0;
}

void FUN_44e290(Race_44e290 *race, Range_44e290 *range)
{
    int variant = g_780258;
    int id = race->course;
    if (id == g_635f2c)
        id = g_635f30;
    else
    {
        Entry_44e290 *e = Find_44e290(id);
        int v = 0;
        if (e)
            v = e->value;
        g_635f2c = id;
        g_635f30 = v;
        id = v;
    }
    if (g_7d2e88 != 0x14)
        return;
    int rival = race->rival;
    short pos = race->pos;
    int dir = 0;
    if (!rival)
    {
        if (FUN_4872e0() == 1)
        {
            pos = FUN_487320();
            if (pos == 0xffff)
                pos = race->pos;
        }
        if (pos >= range->lo && pos <= range->hi)
            return;
        if (pos < range->lo)
            dir = -1;
    }
    int mode = FUN_451350(id + dir);
    FUN_40a170(&g_7d3190);
    FUN_4052b0();
    if (!g_7d33d0 || rival)
    {
        if (g_7d3188->f2c == -1 && g_7d3188->f30 == -1 && !rival)
            g_7d33d0 = 1;
        else if (!dir)
        {
            if (!g_7f9460.FUN_55a930() || !g_7f95a8 || FUN_46c500() == 1)
                FUN_405360(0x670000, 0, 0, (int)g_6368b0, 1, 0);
        }
    }
    int base = g_7d2e78 << 16;
    if ((pos < 0xe4 && rival) || (!rival && !dir))
        FUN_405360(base, 0, 0, 0, -1, 0);
    if ((pos > 0x1c && rival) || dir == -1)
    {
        if (g_7f9460.FUN_55a930() && g_7f95a8 && FUN_46c500())
        {
            FUN_405360(base | 2, 0, 0, 0, -1, 0);
            FUN_405360(base | 1, 0, 0, 0, -1, 0);
        }
        else if (mode == 1)
            FUN_405360(base | 2, 0, 0, 0, -1, 0);
        else if (mode == 0)
            FUN_405360(base | 1, 0, 0, 0, -1, 0);
    }
    if ((variant == 3 || variant == 4 || FUN_4957f0() || FUN_48b310() || FUN_495490()) && (!g_7d33d0 || rival))
    {
        if (g_7d3188->f2c == -1 && g_7d3188->f30 == -1 && !rival)
            g_7d33d0 = 1;
        else if (mode == 0)
            FUN_405360(0x570018, 0, 0, 0, -1, 0);
        else if (mode == 1)
            FUN_405360(0x57004c, 0, 0, 0, -1, 0);
    }
    FUN_4052c0();
}

struct Bank_44de10
{
    char pad0[0xc];
    int count;
};

struct Anim_44de10
{
    int f0;
};

extern int g_7d2e80;
extern float g_7d3184;
extern Matrix_44e290 g_7d2da0;
extern Anim_44de10 **g_7d306c;
extern int g_7d3064;
extern int g_5d4dc8[];
extern int g_5d5408[][5];
extern char g_63687c[];
extern int g_78026c;
extern int g_636bb8;
extern const float g_62813c;

void FUN_40a360(float x, float y, float z);
void FUN_40a290(float x, float y, float z);
Bank_44de10 *FUN_448810_s(int i);
unsigned int FUN_40ecb0();
short FUN_43d470(int i);
short FUN_49b2d0();
unsigned int FUN_44ff10();
int FUN_43f960();
bool FUN_48b350();

// NONMATCHING: register allocation of the frame index and the three light model ids
void FUN_44de10(Race_44e290 *race, Range_44e290 *map)
{
    FUN_4052b0();
    if (g_7d2e80 > 11 && !(g_62813c > g_7d3184))
    {
        FUN_40a170(&g_7d2da0);
        if (1.0f > g_7d3184)
            FUN_40a360(1.0f, g_7d3184, 1.0f);
        if (!g_7d306c)
        {
            if (map->models[0] != -1)
            {
                for (int i = 0; map->models[i] != -1; i++)
                    FUN_405360(map->models[i], 1, 0, 0, -1, 0);
            }
        }
        else
        {
            unsigned short frame;
            if (FUN_4872e0() != 1 || (frame = FUN_487320()) == 0xffff)
            {
                if (race->rival)
                    frame = g_7d3064 ? 0 : FUN_43d470(0);
                else
                    frame = race->pos;
            }
            char *anim = (char *)*g_7d306c;
            if (*(int *)anim)
                FUN_405360(map->models[0], 0, (int)(anim + ((int *)anim)[frame]), 0, -1, 0);
            else
            {
                int count = FUN_448810_s(map->bank)->count;
                int base = map->bank << 16;
                char frames = (char)(FUN_40ecb0() % 40 + 1);
                for (int i = 0; i < count; i++)
                {
                    char *part = anim + ((int *)(anim + 8))[i];
                    FUN_405360(base | i, 0, (int)(part + ((int *)part)[frame]), map->frames, frames, 0);
                }
            }
            int id = g_5d4dc8[map->kind];
            if (id != -1)
                FUN_405360(id, 0, 0, 0, -1, 0);
            int sign = g_5d5408[map->kind][0];
            if (sign != -1 && !race->rival && !g_7d33d0)
            {
                if (g_7d3188->f2c == -1 && g_7d3188->f30 == -1)
                    g_7d33d0 = 1;
                else if ((!g_7f9460.FUN_55a930() || !g_7f95a8 || FUN_46c500() == 1) && g_7d2e88 == 0x14 &&
                         race->pos > map->hi)
                    FUN_405360(sign, 0, 0, (int)g_63687c, 1, 0);
            }
            if (g_7d3188->f8 && (map->kind == 0 || map->kind == 15))
            {
                int kind = map->kind;
                int a;
                int b;
                int c;
                if (kind == 0)
                {
                    a = 0x580002;
                    b = 0x580003;
                    c = 0x580004;
                }
                else if (kind == 15)
                {
                    a = 0xfe0001;
                    b = 0xfe0002;
                    c = 0xfe0003;
                }
                else
                {
                    a = 0x1ef0001;
                    b = 0x1ef0002;
                    c = 0x1ef0003;
                }
                int light = -1;
                if (g_78026c == 3)
                    light = c;
                else if (FUN_49b2d0() <= 60)
                    light = c;
                else if (FUN_49b2d0() <= 120)
                    light = b;
                else if (FUN_49b2d0() <= 180)
                    light = a;
                if (map->kind != 0 && map->kind != 15)
                {
                    FUN_409ef0();
                    FUN_40a290(0.0f, 0.0f, -25.0f);
                    FUN_405360(0x1ef0004, 1, 0, 0, -1, 0);
                    if (light != -1)
                        FUN_405360(light, 0, 0, 0, -1, 0);
                    FUN_40a010();
                }
                else
                    FUN_405360(light, 0, 0, 0, -1, 0);
            }
            if (map->kind == 11 && FUN_44ff10())
                FUN_405360(0x630001, 0, 0, 0, -1, 0);
            if (map->kind == 28 && !FUN_43f960())
            {
                if (FUN_46c500() || (FUN_48b310() && FUN_48b350()))
                    g_636bb8 = 2;
                else if ((g_7d3188->f24 == -1 || g_7d33bc_e[g_7d3188->f24].f0 == 0x42) &&
                         (g_7d3188->f28 == -1 || g_7d33bc_e[g_7d3188->f28].f0 == 0x42))
                {
                    if (!FUN_44ff10() && !race->rival && race->pos >= 400)
                        FUN_405360(0x1010002, 0, 0, 0, -1, 0);
                    else if (FUN_44ff10() && g_636bb8)
                    {
                        FUN_405360(0x1010002, 0, 0, 0, -1, 0);
                        g_636bb8--;
                    }
                }
            }
        }
    }
    FUN_4052c0();
}
KEEP_FUNCTION(FUN_44de10)

void FUN_44f120()
{
    Race_44e290 *race = g_799d18;
    Range_44e290 *range = g_7d3188->range;
    FUN_409ef0();
    FUN_4044e0(6);
    if (!race->rival)
    {
        FUN_44de10(race, range);
        FUN_44e290(race, range);
    }
    else
    {
        FUN_44e290(race, range);
        FUN_44de10(race, range);
    }
    FUN_4044e0(7);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_44f120)
