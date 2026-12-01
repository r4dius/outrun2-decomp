#include "matching.h"

struct Vec3_b23
{
    float x, y, z;
};

struct Cam_487320
{
    char pad[0xf8];
    Vec3_b23 eye;
};

struct Pick_487320
{
    int index;
    int kind;
};

struct Spot_780110
{
    char pad[0x30];
    Vec3_b23 pos;
    char pad3c[0x40 - 0x3c];
};

struct Table_780140_b23
{
    char pad[0xc];
    int count;
};

extern int g_82e7e4;
extern int g_82e7dc;
extern void *g_799d18_v487320;
extern Cam_487320 *g_79f574_c487320;
extern Spot_780110 *g_780110;
extern Table_780140_b23 *g_780140_t487320;
int FUN_44b8d0(void *);
void FUN_43eb60(int, Vec3_b23 *, int *, int, int *);
int FUN_401810(int, int);

// NONMATCHING: EXE pushes ebx/esi in the prologue and walks g_780110 with a +0x34 pointer; 3052 shrink-wraps the pushes into case 1
int FUN_487320()
{
    int i;
    int n;
    switch (g_82e7e4)
    {
    case 0:
        return FUN_44b8d0(g_799d18_v487320);
    case 1:
    {
        Vec3_b23 eye = g_79f574_c487320->eye;
        int kind;
        int idx;
        FUN_43eb60(0x100, &eye, &idx, 0, &kind);
        if (kind != 1)
            return FUN_401810(0, idx);
        Spot_780110 *s = g_780110;
        float best = 3.4028235e+38f;
        int result = 0xffff;
        if (s && g_780140_t487320)
        {
            n = g_780140_t487320->count;
            for (i = 0; i < n; i++, s++)
            {
                float dy = s->pos.y - eye.y;
                float dx = s->pos.x - eye.x;
                float dz = s->pos.z - eye.z;
                float d = dz * dz + dy * dy + dx * dx;
                if (best >= d)
                {
                    best = d;
                    result = FUN_401810(0, i);
                }
            }
        }
        return result;
    }
    case 3:
        return g_82e7dc;
    case 2:
        return 0xffff;
    }
    return 0xffff;
}

KEEP_FUNCTION(FUN_487320)

extern int g_83dafc;
extern int g_83daf4;
void FUN_43f950(int);
void FUN_44da00(int, int);
int FUN_4532e0();
void FUN_42deb0(int, int);
void FUN_429920(int, int);
void FUN_49a650();
void FUN_4276b0();
void FUN_4b72f0(int);

void FUN_49ea20()
{
    g_83dafc = -1;
    switch (g_83daf4)
    {
    case 1:
        if (FUN_4532e0() == 1)
        {
            FUN_42deb0(0x20, 9);
            FUN_429920(0x20, 9);
        }
        else
        {
            FUN_42deb0(0x21, 9);
            FUN_429920(0x21, 9);
        }
        FUN_42deb0(0x22, 9);
        FUN_429920(0x22, 9);
        FUN_42deb0(0x32, 9);
        FUN_429920(0x32, 9);
        break;
    case 2:
    case 3:
    case 4:
        if (g_83daf4 == 2 || g_83daf4 == 3 || g_83daf4 == 4)
        {
            FUN_43f950(0);
            FUN_44da00(0, 0);
        }
        else
        {
            FUN_43f950(1);
            FUN_44da00(1, 0);
        }
        if (FUN_4532e0() == 1)
        {
            FUN_42deb0(0x20, 9);
            FUN_429920(0x20, 9);
        }
        else
        {
            FUN_42deb0(0x21, 9);
            FUN_429920(0x21, 9);
        }
        FUN_42deb0(0x22, 9);
        FUN_429920(0x22, 9);
        FUN_42deb0(0x32, 9);
        FUN_429920(0x32, 9);
        FUN_429920(0x3d, 9);
        FUN_42deb0(0x3d, 9);
        FUN_42deb0(0x36, 9);
        FUN_429920(0x36, 9);
        FUN_42deb0(0x14, 9);
        FUN_42deb0(0x15, 9);
        FUN_49a650();
        FUN_4276b0();
        if (g_83daf4 == 4)
            FUN_4b72f0(2);
        else
            FUN_4b72f0(1);
        break;
    }
}

KEEP_FUNCTION(FUN_49ea20)

extern int g_836ce4;
extern unsigned short g_8367f0;
extern int g_67f618;
extern int g_67f61c;
extern int g_67f620;
extern int g_67f624;
extern int g_67f648[];
extern int g_67f6c0[];
char FUN_43f860();
void FUN_429530(int, float, float, int, int);
unsigned char FUN_456d60();
signed char FUN_455ae0(int);
void FUN_45a2b0(int);
signed char FUN_4591f0(int);
signed char FUN_4591c0(int);
void FUN_4bb7c0();

void FUN_499a30()
{
    if (!FUN_43f860())
        return;
    int t = ++g_836ce4;
    int width = 0;
    char done = 0;
    if (t > 50)
    {
        width = t - 50;
        int limit = g_8367f0 * 5;
        if (width > limit)
        {
            width = limit;
            done = 1;
        }
    }
    FUN_429530(0x490001, 0.0f, 0.0f, 4, width);
    g_8367f0 = FUN_456d60();
    if (g_8367f0 <= 1)
        return;
    if (done)
    {
        for (unsigned short i = 0; i < g_8367f0; i++)
        {
            signed char rank = FUN_455ae0(i);
            if (rank < 0)
                continue;
            FUN_45a2b0(i);
            signed char face = FUN_4591f0(i);
            signed char flag = FUN_4591c0(i);
            FUN_429530(g_67f648[face], (float)g_67f618, (float)(i * g_67f624 + g_67f620), 5, g_67f6c0[(signed char)(flag - 1)]);
            FUN_429530(0x490000, (float)(g_67f61c - 0x140), (float)(i * g_67f624 + g_67f620 - 0xf0), 5, rank);
        }
    }
    FUN_4bb7c0();
}

KEEP_FUNCTION(FUN_499a30)

extern int g_83db28;
int FUN_453310();
int FUN_4bfb20();
void FUN_43f8c0(int);
void FUN_4249f0(int);
int FUN_42df90();
int FUN_4299a0();
int FUN_4552f0();
int FUN_458c10();
int FUN_43f910();
int FUN_453300();
unsigned int FUN_455b20();
void FUN_401000(int, int, int);
float FUN_427aa0(int);
void FUN_42e020(int, float, int);
int FUN_43fa90();

// NONMATCHING: same (A || B) block placement issue as FUN_49e8b0
void FUN_49f040()
{
    switch (g_83db28)
    {
    case 0:
        if (FUN_453310() || FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            FUN_4b72f0(1);
            return;
        }
        if (FUN_42df90() && FUN_4299a0())
        {
            g_83db28 = 2;
            FUN_4b72f0(1);
        }
        return;
    case 2:
        if (FUN_453310() || FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            g_83db28 = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_4552f0())
        {
            FUN_43f8c0(1);
            g_83db28 = 0;
            FUN_4b72f0(1);
            return;
        }
        if (FUN_458c10())
        {
            FUN_43f8c0(2);
            g_83db28 = 0;
            return;
        }
        int left = 900 - FUN_43f910();
        if (FUN_453300() && FUN_455b20() <= 0)
        {
            switch (left)
            {
            case 60:
                FUN_401000(1, 0x20, 0);
                FUN_42e020(1, FUN_427aa0(0x20), 0);
                break;
            case 480:
                FUN_401000(0, 2, 1);
                FUN_42e020(0, FUN_427aa0(2), 0);
                break;
            }
        }
        if (FUN_43fa90())
        {
            FUN_43f8c0(3);
            g_83db28 = 0;
        }
        return;
    }
}

KEEP_FUNCTION(FUN_49f040)

struct Item_493e50
{
    int id;
    int kind;
    char used;
    char pad9[3];
    int a;
    int b;
};

struct Point_493e50
{
    char pad[0x38];
    int x;
    int y;
};

struct Menu_98a708
{
    void FUN_437110(int, int, int, int, int, int);
};

extern Menu_98a708 g_98a708;
extern int g_98ab20;
extern int g_98ab24;

struct Lobby_493e50
{
    Point_493e50 points[0x13d20 / 0x40];
    char pad13d00[0x20];
    int npoints;
    char pad13d24[4];
    int last;
    int last2;
    char pad13d30[6];
    char first;
    char pad13d37[0x1d9f4 - 0x13d37];
    Item_493e50 items[(0x1db20 - 0x1d9f4) / 0x14];
    int count;

    bool FUN_493e50();
};

// NONMATCHING: EXE loads points[n-1].x/y as [ecx+esi-8]/[ecx+esi-4] with ecx = n<<6; 3052 forms the address with lea first
bool Lobby_493e50::FUN_493e50()
{
    for (int i = 0; i < count; i++)
    {
        if (items[i].used)
            continue;
    int kind = items[i].kind;
    if (kind == 0)
        g_98a708.FUN_437110(3, items[i].id, 0, 0, 1, 1);
    else if (kind == 1)
        g_98a708.FUN_437110(3, items[i].id, 0, 0, items[i].a, items[i].b);
    else if (kind == 2)
        g_98a708.FUN_437110(4, items[i].id, 0, 0, items[i].a, items[i].b);
    else if (kind == 3)
        g_98a708.FUN_437110(1, items[i].id, g_98ab20, g_98ab24, 0, items[i].b);
    else if (kind == 4)
    {
        int x;
        int y;
        if (items[i].a <= 1)
        {
            x = 0;
            y = 0;
            first = 0;
        }
        else if (items[i].a > last)
        {
            Point_493e50 *p = &points[npoints - 1];
            x = p->x;
            y = p->y;
            first = 0;
        }
        else
        {
            x = points[0].x;
            y = points[0].y;
            first = 1;
        }
        last = items[i].a;
        g_98a708.FUN_437110(6, items[i].id, x, y, 0, items[i].b);
    }
    if (items[i].kind != 4)
    {
        last = 0;
        last2 = 0;
    }
    items[i].used = 1;
    return true;
    }
    return false;
}

KEEP_METHOD(bool, Lobby_493e50, FUN_493e50, ())

extern int g_8420fc;
extern int g_8420f8;
extern int g_78024c;
extern int g_6840f0;
extern int g_6840ec;
extern float g_6840f4;
extern int g_5c4b08[];
char FUN_48b140();
void FUN_428320(int, int, int);
int FUN_4506a0(int);
int FUN_428460(int, int, int, int, int);

void FUN_4aed50()
{
    char course = FUN_48b140();
    int total = 0;
    g_8420fc = 0;
    if (g_78024c == 2)
    {
        FUN_428320(0x340001, 1, total);
        FUN_428320(0x34000c, 5, total);
    }
    else
    {
        FUN_428320(0x340000, 1, total);
        FUN_428320(0x34000b, 5, 0);
    }
    FUN_428320(0x34001d, 6, 1);
    if (FUN_4506a0(0xe))
        total = 510;
    else
    {
        int n = g_6840f0;
        for (int i = 0; i < n; i++)
            total += (i == 5 || i == 10) ? 60 : 30;
        if (g_6840ec == 0)
        {
            if (n == 14)
                total += (int)(g_6840f4 * 30.0f);
            else
            {
                float k = (n + 1 == 5 || n + 1 == 10) ? 46.0f : 23.0f;
                total += (int)(g_6840f4 * k);
            }
        }
        else
        {
            float k1 = (n + 1 == 5 || n + 1 == 10) ? 46.0f : 23.0f;
            float k2 = (n + 1 == 5 || n + 1 == 10) ? 14.0f : 7.0f;
            total += (int)(g_6840f4 * k2 + k1);
        }
    }
    g_8420f8 = FUN_428460(g_5c4b08[course], 4, 1, 0, total);
}

KEEP_FUNCTION(FUN_4aed50)

struct Clip_4a9c80
{
    void *data;
    int pad;
};

struct Anim_4a9c80
{
    Clip_4a9c80 clips[1];
};

struct Mat_b23
{
    float m[16];
};

struct Obj_4a9c80_full
{
    Mat_b23 mat;
    Vec3_b23 pos;
    char pad4c[0x58 - 0x4c];
    int group;
    char pad5c[0x68 - 0x5c];
    Vec3_b23 rot;
    float time;
    float length;
    int clip;
    int hidden;
    int playing;
    int fixed;
    int loop;
    char pad90[0x92 - 0x90];
    short reset;
    char pad94[0xa0 - 0x94];
    Mat_b23 base;
    Mat_b23 prev;
};

Anim_4a9c80 *FUN_4f0650(int);
void FUN_5136c0(void *, float, Vec3_b23 *, Vec3_b23 *);
void *FUN_44bea0();
void *FUN_44bec0();
void FUN_409f90(void *);
void FUN_40a2d0(Vec3_b23 *);
void FUN_40a440(float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a250(Vec3_b23 *);
void FUN_40a0d0(Mat_b23 *);
void FUN_40a010();

void FUN_4a9c80(Obj_4a9c80_full *o)
{
    if (o->hidden || !o->playing)
        return;
    Anim_4a9c80 *anim = FUN_4f0650(o->group);
    if (anim)
    {
        float t = 0.0f > o->time ? 0.0f : o->time;
        FUN_5136c0(anim->clips[o->clip].data, t, &o->pos, &o->rot);
    }
    else
    {
        o->pos.x = 0.0f;
        o->pos.y = 0.0f;
        o->pos.z = 0.0f;
        o->rot.x = 0.0f;
        o->rot.y = 0.0f;
        o->rot.z = 0.0f;
    }
    o->time += 0.016611295f;
    if (o->time > o->length)
    {
        if (o->loop)
            o->time = 0.0f;
        else
            o->time = o->length;
    }
    if (o->fixed)
        FUN_409f90(&o->base);
    else
        FUN_409f90(!o->group ? FUN_44bea0() : FUN_44bec0());
    FUN_40a2d0(&o->pos);
    FUN_40a440(o->rot.z);
    FUN_40a410(o->rot.y);
    FUN_40a3e0(o->rot.x);
    FUN_40a250(&o->pos);
    if (o->reset)
    {
        o->reset = 0;
        FUN_40a0d0(&o->prev);
    }
    else
        o->prev = o->mat;
    FUN_40a0d0(&o->mat);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4a9c80)
