// Game functions from 0x482f20 upwards (sixteenth batch).
#include "matching.h"

struct Game_m5g
{
    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5g *FUN_4035f0_m5g();
int FUN_465eb0(int);
extern char g_6255d5[];
extern char g_5cdaac[];
extern float g_6976ac;
extern float g_6976b0;
extern float g_6976b4;
extern float g_6976b8;
extern char g_659952_rows[16][16];

struct Db_98ab00
{
    void FUN_438900(void *);
};
extern Db_98ab00 g_98ab00;
extern int g_98ab18;

struct Win_4df4e0
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0();
    void FUN_48cac0(int);
};

struct Text_4df4e0
{
    void FUN_4ecfb0(const char *, float, char, char, int);
    void FUN_4ed8a0(float, float);
    void FUN_4ed880(float);
    void FUN_4ed8c0(int);
    int FUN_4ed810();
    void FUN_4ed160(const char *, int);
};

struct Scr_4df4e0
{
    char pad0[0x34];
    Text_4df4e0 text;
    char pad35[0x47 - 0x35];
    char f47;
    char pad48;
    char f49;
    char pad4a[0x70 - 0x4a];
    int f70;
    Win_4df4e0 win;
    char pad78[0x2710 - 0x78];
    char f2710;
    char pad2711[7];
    char f2718;

    bool FUN_4df4e0();
};

bool Scr_4df4e0::FUN_4df4e0()
{
    f2710 = 0;
    f2718 = 0;
    f70 = 0;
    FUN_4035f0_m5g()->FUN_440f70(1, 0x1e, 7);
    g_98ab00.FUN_438900(g_659952_rows);
    f70 = g_98ab18;
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x39b), g_6255d5, 0, g_6976ac, g_6976b0, g_6976b4, g_6976b8, 7, 0);
    text.FUN_4ecfb0(g_5cdaac, (float)win.FUN_48ca90(), 1, 1, 8);
    f47 = 0;
    text.FUN_4ed8a0(win.FUN_48cad0(), win.FUN_48cae0() + 6.0f);
    text.FUN_4ed880(17.0f);
    text.FUN_4ed8c0(8);
    f49 = 1;
    int i;
    for (i = 0; i < f70; i++)
    {
        if (i >= 16)
            break;
        text.FUN_4ed160(g_659952_rows[i], 0);
    }
    win.FUN_48cac0((int)(text.FUN_4ed810() * 17.0f));
    FUN_4035f0_m5g()->FUN_442f20(0, 0);
    FUN_4035f0_m5g()->FUN_440ea0(4, 0x2af, -1, -1, -1, -1, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Scr_4df4e0, FUN_4df4e0, ())

struct Snd_4ad380
{
    char pad0[0x98];
    int f98;
};

struct Fx_4ad380
{
    char pad0[0x64];
    int f64;
};

struct Pair_4ad380
{
    Snd_4ad380 *a;
    Fx_4ad380 *b;
};

struct Ref_4866c0
{
    Pair_4ad380 **pp;
};
Ref_4866c0 *FUN_4866c0(int);
void FUN_405360(int, int, int, int, int, int);
void FUN_409ef0();
void FUN_40a220(void *);
void FUN_40a010();

struct Car_4adac0
{
    int f0;
    unsigned int f4;
    unsigned char f8;
    char pad9[8];
    signed char f11;
    char pad12[0x5c - 0x12];
    char f5c[0xb0 - 0x5c];
    char fb0[0x260 - 0xb0];
    unsigned short f260;
    char pad262[0xc5c - 0x262];
    unsigned int fc5c;
    char padc60[0xc90 - 0xc60];
    char fc90[0xd14 - 0xc90];
    int fd14;
};

void FUN_4ad380(Car_4adac0 *c)
{
    Snd_4ad380 *a = (*FUN_4866c0(c->f11)->pp)->a;
    Fx_4ad380 *b = (*FUN_4866c0(c->f11)->pp)->b;
    if (a->f98 != -1)
        FUN_405360(a->f98, 1, 0, 0, -1, 0);
    if (b && b->f64 != -1)
    {
        FUN_409ef0();
        FUN_40a220(c->fc90);
        FUN_405360(b->f64, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
}

extern char g_7c24c9;
extern Car_4adac0 *g_799d18_car;
extern int g_78026c;
extern int g_780258;
int FUN_49eed0();
int FUN_46f990(void *, void *);
void FUN_409f90(void *);
void FUN_40a360(float, float, float);

struct Net_7f9460
{
    int FUN_55a930();
};
extern Net_7f9460 g_7f9460;

void FUN_4adac0(Car_4adac0 *c)
{
    Car_4adac0 *me = g_799d18_car;
    if (g_7c24c9)
        return;
    if (!(c->f4 & 0x80))
        return;
    if (c->f8 & 1)
        return;
    if (c->f4 & 0x40)
    {
        if (!(c->fc5c & 0x2000))
            return;
    }
    else
    {
        int d;
        if (g_78026c == 3 && FUN_49eed0() == 4)
        {
            if (c->f0 == 8)
                return;
            d = c->f260 - me->f260;
        }
        else
            d = FUN_46f990(c->f5c, me->f5c);
        if (d >= 0x3c || d <= -3)
            return;
    }
    if (g_780258 == 2 && (c->fc5c & 0x80000))
        return;
    if (g_7f9460.FUN_55a930() && c->fd14 == 1)
        return;
    if (g_7f9460.FUN_55a930() && (c->fd14 == 2 || c->fd14 == 3))
        return;
    FUN_409f90(c->fb0);
    FUN_40a360(1.1f, 1.1f, 1.1f);
    FUN_4ad380(c);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4adac0)

struct Part_4d4840
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Fx_4d4840
{
    void FUN_465250();
    void FUN_465860(void *, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Db_7c23e0
{
    bool FUN_447460(int, int);
};
extern Db_7c23e0 g_7c23e0;
extern unsigned char g_7c27d4;
extern char g_4400d1[];
int FUN_4ef4d0(int);

struct Scr_4d4840
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x37c - 4];
    int f37c;
    char pad380[0xbdc - 0x380];
    char fbdc;
    char padbdd[7];
    int fbe4;
    char padbe8[4];
    Part_4d4840 fbec;
    char padbf0[0x1e9c - 0xbf0];
    Fx_4d4840 fx;
    char pad1e9d[0x1f3c - 0x1e9d];
    int f1f3c;
    char pad1f40[0x28f8 - 0x1f40];
    char f28f8;

    int FUN_4d4840();
};

int Scr_4d4840::FUN_4d4840()
{
    fbec.v2();
    fbec.v3();
    if (f28f8)
    {
        switch (v5(1))
        {
        case 0:
            switch (f1f3c)
            {
            case 3:
            {
                int s = FUN_4ef4d0(fbe4);
                bool ok = g_7c23e0.FUN_447460(fbe4, s);
                fbdc = 1;
                if (ok)
                    g_7c27d4 |= 2;
                f37c++;
                break;
            }
            case 5:
                f37c++;
                break;
            }
            break;
        case 1:
            f37c++;
            break;
        case 3:
            if (f1f3c != 3)
            {
                fx.FUN_465250();
                fx.FUN_465860(g_4400d1, 0, 0, 0xd, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
                fx.FUN_465970();
                f1f3c = 3;
            }
            break;
        case 5:
            if (f1f3c != 5)
            {
                fx.FUN_465250();
                fx.FUN_465860(g_4400d1, 1, 1, 0xd, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
                fx.FUN_465970();
                f1f3c = 5;
            }
            break;
        }
    }
    else
    {
        int r = v5(1);
        if (r >= 0 && r <= 1)
            f37c++;
    }
    return 2;
}
KEEP_METHOD(int, Scr_4d4840, FUN_4d4840, ())
