#include "matching.h"
#include <string.h>

struct Vec4_46c140
{
    float x, y, z, w;
};

struct Light_46c140
{
    int pad[2];
    Vec4_46c140 color;
};

struct Car_46c140
{
    char pad[0x11];
    char kind;
    char pad12[0x58 - 0x12];
    float shade;
    char pad5c[0xb0 - 0x5c];
    char matrix[0x40];
};

Light_46c140 *FUN_4082b0(int, int, int);
void FUN_40d840(int);
void FUN_409f90(void *);
void FUN_46ae70(Car_46c140 *, int, int);
void FUN_40a010();

void FUN_46c140(Car_46c140 *c)
{
    Light_46c140 *l = FUN_4082b0(2, 0, 0);
    float s = c->shade;
    Vec4_46c140 *col = &l->color;
    Vec4_46c140 saved = *col;
    col->x *= s;
    col->y *= s;
    col->z *= s;
    FUN_40d840(2);
    FUN_409f90(c->matrix);
    FUN_46ae70(c, c->kind, 0);
    FUN_40a010();
    *col = saved;
    FUN_40d840(2);
}

KEEP_FUNCTION(FUN_46c140)

struct Net_7b17f8
{
    void FUN_4483d0(int, int, bool, bool, int);
};

extern int g_836174;
extern int g_8361b8;
extern int g_836178;
extern int g_836154;
extern int g_836158;
extern int g_83615c;
extern int g_836160;
extern Net_7b17f8 g_7b17f8;
int FUN_451350(int);
void FUN_44fef0(int);
char FUN_48b140();
char FUN_48b180();
char FUN_48b1a0();

void FUN_495610()
{
    if (g_836174 < 60)
    {
        if (FUN_451350(0) == 1)
            FUN_44fef0(1);
        int a = FUN_48b140();
        bool b = FUN_48b180() == 1;
        bool c = FUN_48b1a0() == 1;
        g_7b17f8.FUN_4483d0(g_836174, g_8361b8, b, c, a);
        g_836178 = g_8361b8;
        g_8361b8 = 0;
    }
    memset(&g_836154, 0, 16);
}

KEEP_FUNCTION(FUN_495610)

extern char *g_659890[];

bool FUN_48fdf0(char *name, int len)
{
    char text[20];
    char key[32];
    int k = 0;
    if (g_659890[0])
    {
        do
        {
            char *word = g_659890[k];
            int n = strlen(word);
            if (n)
            {
                strcpy(key, word);
                for (int i = 0; i < n; i++)
                    key[i]--;
                strcpy(text, name);
                _strupr(text);
                if (strstr(text, key))
                    return true;
            }
        } while (g_659890[++k]);
    }
    return false;
}

KEEP_FUNCTION(FUN_48fdf0)

struct Func_8369b4
{
    int pad;
    void (*callback)();
};

extern int g_8369b8;
extern int g_780258;
extern int g_8369bc;
extern Func_8369b4 *g_8369b4;
void FUN_49a650(int);
void FUN_440a10(int, int);

void FUN_49b2e0()
{
    if (g_8369b8 == 0x24e && (g_780258 == 3 || g_780258 == 4 || g_780258 == 6))
    {
        FUN_49a650(1);
        FUN_440a10(8, 0x18);
        FUN_440a10(0x186, 1);
        FUN_440a10(0x187, 1);
        FUN_440a10(0x182, 1);
        FUN_440a10(0x20, 0xfa);
        FUN_440a10(0x11a, 0x1a);
        FUN_440a10(0x16a, 0x15);
        FUN_440a10(0x18d, 1);
        g_8369bc = 1;
    }
    if (g_8369b4->callback)
        g_8369b4->callback();
    g_8369b8++;
}

KEEP_FUNCTION(FUN_49b2e0)

extern int g_64f090[14];
int FUN_448960(int);
void FUN_448ad0(int, int);

struct Fade_481590
{
    char pad[0xb0];
    int flags[14];
    int state;

    int FUN_481590();
};

int Fade_481590::FUN_481590()
{
    if (state > 1)
        return 1;
    switch (state)
    {
    case 0:
    {
        for (int i = 0; i < 14; i++)
        {
            if (flags[i] == 1)
                FUN_448ad0(g_64f090[i], 7);
        }
        state++;
        break;
    }
    case 1:
    {
        int done = 1;
        for (int i = 0; i < 14; i++)
        {
            if (flags[i] == 1 && !FUN_448960(g_64f090[i]))
                done = 0;
        }
        if (done)
        {
            state++;
            return 1;
        }
        break;
    }
    }
    return 0;
}

KEEP_METHOD(int, Fade_481590, FUN_481590, ())

extern int g_836848;
extern int g_8367a0;
extern int g_8367a4;
void FUN_452b10();
int FUN_428320(int, int, int);
void FUN_429a10();
void FUN_42dfd0();
void FUN_4489c0();
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_43de50(int);
void FUN_4f11b0(int);
void FUN_4f0600(int);
void FUN_46fc30(int);
void FUN_4f2210();

void FUN_49a660()
{
    FUN_452b10();
    g_836848 = 8;
    g_8367a0 = FUN_428320(0x330001, 1, 0);
    g_8367a4 = FUN_428320(0x330000, 1, 0);
    FUN_429a10();
    FUN_42dfd0();
    FUN_4489c0();
    FUN_44c3d0();
    FUN_44a1a0();
    FUN_43de50(0);
    FUN_43de50(1);
    FUN_43de50(2);
    FUN_43de50(3);
    FUN_4f11b0(0);
    FUN_4f11b0(1);
    FUN_4f11b0(2);
    FUN_4f0600(0);
    FUN_4f0600(1);
    FUN_4f0600(2);
    FUN_46fc30(0);
    FUN_46fc30(1);
    FUN_4f2210();
}

KEEP_FUNCTION(FUN_49a660)

struct Timer_45bd30
{
    int id;
    unsigned int delay;
    short priority;
    short pad;
};

extern int g_7f1c64;
extern int g_7f1994;
extern int g_7f8b40;
extern Timer_45bd30 g_7f1998[];
int FUN_46c530();
double FUN_4af500();
void FUN_424940(int);

int FUN_45bd30(int id, short delay, short priority)
{
    if (FUN_46c530())
        return 0;
    int t = (int)FUN_4af500();
    Timer_45bd30 *cur = &g_7f1998[g_7f1c64];
    if ((unsigned int)(t - g_7f8b40) > cur->delay)
    {
        g_7f8b40 = t;
        cur->delay = delay;
        cur->priority = priority;
        cur->id = id;
        if (id == -1)
            goto done;
        FUN_424940(id);
        return 1;
    }
    if (g_7f1998[g_7f1994].priority < priority)
    {
        g_7f1994 = (g_7f1994 + 1) & 7;
        Timer_45bd30 *e = &g_7f1998[g_7f1994];
        e->id = id;
        e->priority = priority;
        e->delay = delay;
    done:
        return 1;
    }
    return 0;
}

KEEP_FUNCTION(FUN_45bd30)

struct Obj_4acb00
{
    char pad[0x40];
    char pos[0x10];
    float scale;
    unsigned char flags;
    char pad55[0x68 - 0x55];
    float rx;
    float ry;
    float rz;
    char pad74[0x7c - 0x74];
    int f7c;
    char pad80[0x94 - 0x80];
    int f94;
    char pad98[0xbc - 0x98];
    int spin;
};

void FUN_409f30();
void FUN_40a290(float, float, float);
void FUN_40a2d0(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a360(float, float, float);
void FUN_40a0d0(Obj_4acb00 *);
int FUN_4aa140(Obj_4acb00 *);
void FUN_4ab960();
void FUN_440b90(void (*)());

void FUN_4acb00(Obj_4acb00 *o)
{
    if (o->spin)
        o->ry += 0.1f;
    FUN_409f30();
    FUN_40a290(0.0f, 2.0f, 0.0f);
    FUN_40a2d0(o->pos);
    FUN_40a410(o->ry);
    FUN_40a3e0(o->rx);
    FUN_40a440(o->rz);
    float s = o->scale * 1.5f;
    FUN_40a360(s, s, s);
    FUN_40a0d0(o);
    FUN_40a010();
    if ((o->flags & 1) && o->f94 && FUN_4aa140(o))
    {
        o->f7c = 1;
        FUN_440b90(FUN_4ab960);
    }
}

KEEP_FUNCTION(FUN_4acb00)

struct Entry_5c5b78
{
    int a;
    int b;
    char pad[0x10];
};

extern int g_842704;
extern int g_842700;
extern Entry_5c5b78 g_5c5b78[];
extern int g_842288;
extern int g_84228c;
extern int g_842290;
extern int g_842294;
extern int g_842298;
extern int g_84229c;
extern int g_8422a0;
extern int g_8422ac;
extern int g_8422b4;
extern int g_8422bc;
extern int g_8422c0;
extern int g_8423a0;
extern short g_8423a4;
extern short g_8423a6;
extern int g_8423ac;
extern int g_8423a8;
extern int g_8422b8;
extern int g_842390;
int FUN_450560(int);
void FUN_44dc50(int);
int FUN_428460(int, int, int, int, int);

void FUN_4b0cc0()
{
    FUN_44dc50(FUN_450560(4));
    g_842288 = 0;
    g_84228c = 0;
    g_842290 = 0;
    g_842294 = 0;
    g_842298 = 0;
    g_84229c = 0;
    g_8422a0 = 0;
    g_8422ac = -1;
    g_8422b8 = FUN_428460(g_842700, 5, 1, g_5c5b78[g_842704].a, g_5c5b78[g_842704].b);
    g_8422b4 = -1;
    g_8422bc = -1;
    g_8422c0 = -1;
    g_8423a0 = 0;
    g_8423a4 = 0;
    g_8423a6 = 0;
    g_8423ac = 0;
    g_8423a8 = 0;
    g_842390 = 50;
}

KEEP_FUNCTION(FUN_4b0cc0)

struct Sound2_465970
{
    int id;
    int pad4;
    int handle;
    int fc;
    int f10;
    int pad14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int pad28;
    int f2c;
    int f30;
    int f34;
    int f38;
    int f3c;
    char pad40[0x88 - 0x40];
    int f88;
    int f8c;
    char pad90[0x9c - 0x90];
    int f9c;

    int FUN_4652e0();
    void FUN_465250();
    void FUN_465970();
    void FUN_465590();
    void FUN_465460();
    void FUN_4656b0();
    void FUN_4659f0();
};

void Sound2_465970::FUN_4659f0()
{
    if (handle != -1)
    {
        if (!f24 && f18 == 1 && f1c && FUN_4652e0())
        {
            int restart = f2c;
            FUN_465250();
            if (restart)
            {
                int a = f34;
                int c = f38;
                int b = f30;
                f10 = a;
                f18 = 0;
                fc = b;
                fc = b; // repeated store: 3052 then schedules the copies like the EXE
                f3c = c;
                FUN_465970();
            }
        }
        if (!f20 && (f9c || f88 || f8c))
        {
            if (f88)
                FUN_465590();
            if (f8c)
                FUN_465460();
            FUN_4656b0();
        }
    }
}

KEEP_METHOD(void, Sound2_465970, FUN_4659f0, ())
