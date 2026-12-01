#include "matching.h"
// Course and scene helpers from the former Matching 4 clusters.

struct Vec3_40f480
{
    float x;
    float y;
    float z;
};

struct Key_43d4d0
{
    int block;
    int kind;
    short line;
    signed char lane;
    char padb;
    int course;
};

struct Info_43e6c0
{
    int first;
    int last;
    Vec3_40f480 center;
    char pad14[0x24 - 0x14];
    Vec3_40f480 v24;
    Vec3_40f480 v30;
    Vec3_40f480 a;
    Vec3_40f480 b;
    float len;
};

struct Slice_43f3d0
{
    Vec3_40f480 a;
    Vec3_40f480 b;
    Vec3_40f480 c;
    Vec3_40f480 n;
};

struct FVec3_43f370;
int FUN_43eb60(int a, Vec3_40f480 *pos, int *outIdx, int *outIdx2, int *outMask);
short FUN_43f370(const FVec3_43f370 *v);
int FUN_43e570(Info_43e6c0 *out, Key_43d4d0 *key, int hint);
void FUN_40f180(Vec3_40f480 *out, const Vec3_40f480 *a, float s, const Vec3_40f480 *b, float t);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40eeb0(Vec3_40f480 *v);
void FUN_40eff0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_40ef40(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40efd0(const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_449390(float x);

float FUN_40eeb0_o(Vec3_40f480 *v);
void FUN_40eff0_o(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_40f180_o(Vec3_40f480 *out, const Vec3_40f480 *a, float s, const Vec3_40f480 *b, float t);
float FUN_449390_o(float x);
// NONMATCHING: register allocation and block order differ (0.56)
int FUN_43f3d0(Vec3_40f480 *pos)
{
    Info_43e6c0 info;
    Key_43d4d0 key;
    Vec3_40f480 m0;
    Vec3_40f480 m1;
    Vec3_40f480 m2;
    Vec3_40f480 m3;
    Vec3_40f480 d1;
    Vec3_40f480 d2;
    Vec3_40f480 nrm;
    Slice_43f3d0 s[8];
    float t = 0.0f;
    int idx = -1;
    FUN_43eb60(0x100, pos, 0, &idx, 0);
    key.block = 0;
    key.kind = 0;
    key.line = FUN_43f370((const FVec3_43f370 *)pos);
    FUN_43e570(&info, &key, idx);
    int n = (int)(info.len * 0.25f + 0.00050000002f);
    float step = 1.0f / (float)n;
    FUN_40f180_o(&m0, &info.v24, 0.5f, &info.a, 0.5f);
    FUN_40f180_o(&m1, &info.v30, 0.5f, &info.b, 0.5f);
    FUN_40f180_o(&m2, &info.v24, 0.5f, &info.v30, 0.5f);
    FUN_40f180_o(&m3, &info.a, 0.5f, &info.b, 0.5f);
    FUN_40efa0(&d1, &m1, &m0);
    FUN_40efa0(&d2, &m3, &m2);
    FUN_40eeb0_o(&d1);
    FUN_40eeb0_o(&d2);
    FUN_40eff0_o(&nrm, &d2, &d1);
    int i;
    if (n >= 0)
    {
        Slice_43f3d0 *r = s;
        for (i = n + 1; i; i--, r++)
        {
            float u = 1.0f - t;
            FUN_40f180_o(&r->a, &info.v24, u, &info.v30, t);
            FUN_40f180_o(&r->b, &info.a, u, &info.b, t);
            FUN_40ef40(&r->c, &nrm, &r->a);
            FUN_40efa0(&d1, &r->b, &r->a);
            FUN_40efa0(&d2, &r->c, &r->b);
            FUN_40eeb0_o(&d1);
            FUN_40eeb0_o(&d2);
            FUN_40eff0_o(&r->n, &d2, &d1);
            t = step + t;
        }
    }
    for (i = 0; i < n; i++)
    {
        float s1 = FUN_40efd0(&s[i].n, &s[i].a) - FUN_40efd0(&s[i].n, pos);
        float s2 = FUN_40efd0(&s[i + 1].n, &s[i + 1].a) - FUN_40efd0(&s[i + 1].n, pos);
        if (0.00050000002f > FUN_449390_o(s1))
            s1 = 0.0f;
        if (0.00050000002f > FUN_449390_o(s2))
            s2 = 0.0f;
        if (!(0.0f < s1) && s2 > 0.0f)
            return i;
    }
    return -1;
}

struct Rgba_43fb40
{
    float r;
    float g;
    float b;
    float a;
};

struct Entry_899b98
{
    char pad0[8];
    Rgba_43fb40 ambient;
    Rgba_43fb40 diffuse;
    Rgba_43fb40 specular;
};

struct Obj_43fb40
{
    char pad0[0xd10];
    int team;
};

struct Draw_799b30
{
    void *self;
    int kind;
    Obj_43fb40 *obj;
    unsigned int mask;
    char pad10[8];
    void (*draw)(Obj_43fb40 *obj);
    char pad1c[0x3c - 0x1c];
};

struct Net_7f9460
{
    int FUN_55a930();
};

struct Light_40d840;
extern int g_780258;
extern Net_7f9460 g_7f9460;
extern Draw_799b30 g_799b30[];
extern unsigned char g_79fb48[];
extern Draw_799b30 *g_7a01d0;
extern Rgba_43fb40 g_7a0ddc;
extern Rgba_43fb40 g_7a0dcc;
extern Rgba_43fb40 g_7a0dbc;
extern float g_7a0db8;
extern float g_7a0db4;
int FUN_45c440();
Entry_899b98 *FUN_4082b0(int a, int kind, int b);
char FUN_43f9c0();
float FUN_449360(float x);
void FUN_410740();
struct Light_4a8d80;
void FUN_4107a0(Light_4a8d80 *l);
void FUN_405830(int);

static __forceinline void Save_43fb40(Entry_899b98 *l)
{
    g_7a0ddc = l->ambient;
    g_7a0dcc = l->diffuse;
    g_7a0dbc = l->specular;
}

static __forceinline void Restore_43fb40(Entry_899b98 *l)
{
    l->ambient = g_7a0ddc;
    l->diffuse = g_7a0dcc;
    l->specular = g_7a0dbc;
}

static __forceinline void Tint_43fb40(Entry_899b98 *l, float r, float g, float b)
{
    l->ambient.r = r;
    l->ambient.g = g;
    l->ambient.b = b;
    l->diffuse.r = r;
    l->diffuse.g = g;
    l->diffuse.b = b;
    l->specular.r = r;
    l->specular.g = g;
    l->specular.b = b;
}

// NONMATCHING: register allocation and block order differ (0.31)
void FUN_43fb40(unsigned int mask, int from, int to)
{
    int tinted = 0;
    int i;
    if (g_780258 == 2)
    {
        int mode = FUN_45c440();
        Entry_899b98 *l = FUN_4082b0(2, 0, 0);
        Save_43fb40(l);
        if (mask == 0x40 && (mode == 2 || mode == 6 || mode == 0x14))
        {
            float wb;
            float wr;
            if (mode == 0x14)
            {
                wb = 0.0f;
                wr = 1.0f;
            }
            else
            {
                wb = 1.0f;
                wr = 0.0f;
            }
            tinted = 1;
            if (!FUN_43f9c0())
                g_7a0db8 = g_7a0db8 + 0.10471975f;
            float c = FUN_449360(g_7a0db8);
            Tint_43fb40(l, c * wr, c * 0.0f, c * wb);
            FUN_410740();
            FUN_4107a0((Light_4a8d80 *)l);
        }
        for (i = from; i <= to; i++)
        {
            g_7a01d0 = &g_799b30[i];
            if ((g_79fb48[i] & 2) && (g_799b30[i].mask & mask) && g_799b30[i].draw)
                g_799b30[i].draw(g_799b30[i].obj);
        }
    }
    else if (g_7f9460.FUN_55a930())
    {
        Entry_899b98 *l = FUN_4082b0(2, 0, 0);
        Save_43fb40(l);
        if (!FUN_43f9c0())
            g_7a0db4 = g_7a0db4 + 0.020943951f;
        float c = FUN_449360(g_7a0db4);
        for (i = from; i <= to; i++)
        {
            Draw_799b30 *d = &g_799b30[i];
            g_7a01d0 = d;
            if (!(g_79fb48[i] & 2) || !(d->mask & mask))
                continue;
            int team = d->obj->team;
            if (d->kind >= 8 && d->kind <= 0x1f && mask == 0x40 && (unsigned int)(team - 1) <= 4)
            {
                float r;
                float g;
                float b;
                switch (team)
                {
                case 1:
                case 3:
                    b = 0.0f;
                    g = 0.0f;
                    r = 1.0f;
                    break;
                case 4:
                    b = 0.0f;
                    r = 0.0f;
                    g = 1.0f;
                    break;
                default:
                    g = 0.0f;
                    r = 0.0f;
                    b = 1.0f;
                    break;
                }
                tinted = 1;
                if (team < 3)
                {
                    r *= c;
                    g *= c;
                    b *= c;
                }
                Tint_43fb40(l, r, g, b);
                FUN_405830(0);
                FUN_410740();
                FUN_4107a0((Light_4a8d80 *)l);
                if (d->draw)
                    d->draw(d->obj);
                FUN_405830(0);
                Restore_43fb40(l);
                FUN_410740();
                FUN_4107a0((Light_4a8d80 *)l);
            }
            else if (d->draw)
                d->draw(d->obj);
        }
    }
    else
    {
        for (i = from; i <= to; i++)
        {
            g_7a01d0 = &g_799b30[i];
            if ((g_79fb48[i] & 2) && (g_799b30[i].mask & mask) && g_799b30[i].draw)
                g_799b30[i].draw(g_799b30[i].obj);
        }
        return;
    }
    if (tinted)
        Restore_43fb40(FUN_4082b0(2, 0, 0));
}
KEEP_FUNCTION(FUN_43fb40)

struct Block1c
{
    int w[7];
};

struct Fog_7d28e0
{
    char pad0[8];
    float a;
    float b;
    float c;
    char pad14[4];
    unsigned char r;
    unsigned char g;
    unsigned char b2;
    char pad1b;
};

struct LightSave_7d26d0
{
    float f[40];
};

struct FogSet_44ab10
{
    char pad0[0x34];
    int mode;
    float a;
    float b;
    float c;
    char pad44[4];
    unsigned char r;
    unsigned char g;
    unsigned char bl;
};

struct LightSet_44ab10
{
    float f[28];
};

struct Vec3_44a480;
extern int g_7d28c8;
extern short g_7d2934_s;
extern float g_7d28d8;
extern LightSave_7d26d0 g_7d26d0[];
extern LightSave_7d26d0 g_7d28bc[];
extern Fog_7d28e0 g_7d28e0[];
extern Fog_7d28e0 g_7d2934[];
Block1c *FUN_451880(int i);
void FUN_451840(int i, unsigned char r, unsigned char g, unsigned char b);
void FUN_451800(int i, int a, float b, float c, float d);
void *FUN_44bea0();
void FUN_409f90(const void *m);
void FUN_409f30();
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a820(Vec3_40f480 *out, const Vec3_40f480 *v);
void FUN_40a010();
void FUN_44a480(const Vec3_44a480 *dir, float *pitch, float *yaw);
void FUN_407f40(int a, int kind, int b, float yaw, float pitch);
void FUN_408030(int a, int kind, int b, int v);
void FUN_407cf0(int a, int kind, int b, int x, int y, int z);
void FUN_407dd0(int a, int kind, int b, int x, int y, int z);
void FUN_407d60(int a, int kind, int b, int v);
void FUN_408390(int i, int a, int b, int c);
void FUN_4083c0(int i, int a, int b, int c);

static __forceinline int Bits_44ab10(float f)
{
    return *(int *)&f;
}

// NONMATCHING: register allocation and block order differ (0.67)
void FUN_44ab10(void **sets, int kind)
{
    int i;
    switch (g_7d28c8)
    {
    case 0:
        for (i = 0; i < 3; i++)
        {
            if (kind == 0)
                *(Block1c *)&g_7d28e0[i] = *FUN_451880(i);
            else if (kind == 1)
                g_7d26d0[i] = *(LightSave_7d26d0 *)FUN_4082b0(i, 0, 0);
        }
        break;
    case 2:
    for (i = 0; i < 3; i++)
    {
        Fog_7d28e0 *fog = &g_7d28e0[i];
        LightSave_7d26d0 *li = &g_7d26d0[i];
        if (!sets[i])
            continue;
        float t = (float)g_7d2934_s / g_7d28d8;
        float u = 1.0f - t;
        switch (kind)
        {
        case 0:
        {
            FogSet_44ab10 *s = (FogSet_44ab10 *)sets[i];
            unsigned char r = (unsigned char)(int)((float)fog->r * t + (float)s->r * u);
            unsigned char g = (unsigned char)(int)((float)s->g * u + (float)fog->g * t);
            unsigned char b = (unsigned char)(int)((float)fog->b2 * t + (float)s->bl * u);
            FUN_451840(i, r, g, b);
            FUN_451800(i, s->mode, fog->a * t + s->a * u, fog->b * t + s->b * u, fog->c * t + s->c * u);
            break;
        }
        case 1:
        {
            float *s = ((LightSet_44ab10 *)sets[i])->f;
            float *l = li->f;
            float m[12];
            m[0] = l[2] * t + s[12] * u;
            m[1] = s[13] * u + l[3] * t;
            m[2] = l[4] * t + s[14] * u;
            m[3] = l[6] * t + s[15] * u;
            m[4] = l[7] * t + s[16] * u;
            m[5] = l[8] * t + s[17] * u;
            m[6] = l[0x1b] * t + s[18] * u;
            m[7] = l[0x1c] * t + s[19] * u;
            m[8] = l[0x1d] * t + s[20] * u;
            m[9] = l[0x1e] * t + s[21] * u;
            m[10] = l[0x1f] * t + s[22] * u;
            m[11] = l[0x20] * t + s[23] * u;
            FUN_409f90(FUN_44bea0());
            float yaw = s[25] * 0.017453292f;
            float pitch = s[24] * 0.017453292f;
            FUN_409f30();
            FUN_40a410(yaw);
            FUN_40a3e0(pitch);
            Vec3_40f480 dir;
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = -1.0f;
            FUN_40a820(&dir, &dir);
            FUN_40a010();
            FUN_40a820(&dir, &dir);
            float p;
            float y;
            FUN_44a480((const Vec3_44a480 *)&dir, &p, &y);
            float a = t * l[0x21] + p * u;
            float b = t * l[0x22] + y * u;
            FUN_40a010();
            float c = t * l[0x23] + u * s[26];
            float d = l[0x24] * t + s[27] * u;
            FUN_407f40(i, 0, 0, a, b);
            FUN_408030(i, 0, 0, Bits_44ab10(c));
            FUN_407cf0(i, 0, 0, Bits_44ab10(m[0]), Bits_44ab10(m[1]), Bits_44ab10(m[2]));
            FUN_407dd0(i, 0, 0, Bits_44ab10(m[3]), Bits_44ab10(m[4]), Bits_44ab10(m[5]));
            FUN_407d60(i, 0, 0, Bits_44ab10(d));
            FUN_408390(i, Bits_44ab10(m[6]), Bits_44ab10(m[7]), Bits_44ab10(m[8]));
            FUN_4083c0(i, Bits_44ab10(m[9]), Bits_44ab10(m[10]), Bits_44ab10(m[11]));
            break;
        }
        }
    }
        break;
    }
}

struct Global_77ffec
{
    int active;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    int f34;

    void FUN_434f70();
};

extern int g_8360d8;
extern int g_8360dc;
extern int g_8360e0;
extern int g_8360e4;
extern int g_8360e8;
extern int g_8360ec;
extern int g_8360f0;
extern int g_8360f4;
extern int g_8360f8;
extern int g_8360fc;

// NONMATCHING: register allocation and block order differ (0.66)
void Global_77ffec::FUN_434f70()
{
    active = 1;
    switch (g_8360d8)
    {
    case 0:
        f4 = -1;
        break;
    case 1:
        f4 = 0;
        break;
    case 2:
        f4 = 1;
        break;
    }
    switch (g_8360dc)
    {
    case 0:
        f8 = -1;
        break;
    case 1:
        f8 = 1;
        break;
    case 2:
        f8 = 2;
        break;
    case 3:
        f8 = 3;
        break;
    case 4:
        f8 = 4;
        break;
    case 5:
        f8 = 5;
        break;
    case 6:
        f8 = 6;
        break;
    case 7:
        f8 = 7;
        break;
    case 8:
        f8 = 8;
        break;
    case 9:
        f8 = 9;
        break;
    case 10:
        f8 = 10;
        break;
    case 11:
        f8 = 11;
        break;
    case 12:
        f8 = 12;
        break;
    case 13:
        f8 = 13;
        break;
    case 14:
        f8 = 14;
        break;
    case 15:
        f8 = 15;
        break;
    case 16:
        f8 = 16;
        break;
    case 17:
        f8 = 17;
        break;
    case 18:
        f8 = 18;
        break;
    case 19:
        f8 = 19;
        break;
    case 20:
        f8 = 20;
        break;
    case 21:
        f8 = 21;
        break;
    case 22:
        f8 = 22;
        break;
    case 23:
        f8 = 23;
        break;
    case 24:
        f8 = 24;
        break;
    case 25:
        f8 = 25;
        break;
    }
    switch (g_8360e4)
    {
    case 0:
        fc = -1;
        break;
    case 1:
        fc = 0;
        break;
    case 2:
        fc = 1;
        break;
    case 3:
        fc = 2;
        break;
    case 4:
        fc = 3;
        break;
    case 5:
        fc = 4;
        break;
    case 6:
        fc = 5;
        break;
    }
    switch (g_8360e0)
    {
    case 0:
        f10 = -1;
        break;
    case 1:
        f10 = 0;
        break;
    case 2:
        f10 = 1;
        break;
    case 3:
        f10 = 2;
        break;
    case 4:
        f10 = 3;
        break;
    case 5:
        f10 = 4;
        break;
    }
    switch (g_8360e8)
    {
    case 0:
        f14 = -1;
        f18 = -1;
        break;
    case 1:
        f14 = 0;
        switch (g_8360ec)
        {
        case 0:
            f18 = -1;
            break;
        case 1:
            f18 = 0;
            break;
        case 2:
            f18 = 1;
            break;
        }
        break;
    case 2:
        f14 = 1;
        switch (g_8360ec)
        {
        case 0:
            f18 = -1;
            break;
        case 1:
            f18 = 2;
            break;
        case 2:
            f18 = 3;
            break;
        case 3:
            f18 = 4;
            break;
        case 4:
            f18 = 5;
            break;
        case 5:
            f18 = 6;
            break;
        case 6:
            f18 = 7;
            break;
        case 7:
            f18 = 8;
            break;
        case 8:
            f18 = 9;
            break;
        case 9:
            f18 = 10;
            break;
        case 10:
            f18 = 11;
            break;
        case 11:
            f18 = 12;
            break;
        case 12:
            f18 = 13;
            break;
        case 13:
            f18 = 14;
            break;
        case 14:
            f18 = 15;
            break;
        case 15:
            f18 = 16;
            break;
        case 16:
            f18 = 17;
            break;
        case 17:
            f18 = 18;
            break;
        case 18:
            f18 = 19;
            break;
        case 19:
            f18 = 20;
            break;
        case 20:
            f18 = 21;
            break;
        }
        f18 -= 2;
        break;
    case 3:
        f14 = 2;
        switch (g_8360ec)
        {
        case 0:
            f18 = -1;
            break;
        case 1:
            f18 = 22;
            break;
        case 2:
            f18 = 23;
            break;
        case 3:
            f18 = 24;
            break;
        case 4:
            f18 = 25;
            break;
        }
        f18 -= 0x16;
        break;
    case 4:
        f14 = 3;
        switch (g_8360ec)
        {
        case 0:
            f18 = -1;
            break;
        case 1:
            f18 = 26;
            break;
        case 2:
            f18 = 27;
            break;
        case 3:
            f18 = 28;
            break;
        }
        f18 -= 0x1a;
        break;
    }
    f1c = -1;
    switch (g_8360f4)
    {
    case 0:
        f20 = -1;
        break;
    case 1:
        f20 = 0;
        break;
    case 2:
        f20 = 1;
        break;
    case 3:
        f20 = 2;
        break;
    case 4:
        f20 = 3;
        break;
    case 5:
        f20 = 4;
        break;
    }
    switch (g_8360f0)
    {
    case 0:
        f24 = -1;
        break;
    case 2:
        f24 = 0;
        break;
    case 3:
        f24 = 1;
        break;
    }
    switch (g_8360f8)
    {
    case 0:
        f28 = -1;
        break;
    case 1:
        f28 = 0;
        break;
    case 2:
        f28 = 1;
        break;
    }
    f2c = -1;
    f34 = -1;
    switch (g_8360fc)
    {
    case 0:
        f30 = -1;
        break;
    case 1:
        f30 = 0;
        break;
    case 2:
        f30 = 1;
        break;
    }
}
KEEP_METHOD(void, Global_77ffec, FUN_434f70, ())

struct Frame_457010
{
    int tick;
    float x;
    float y;
    float dx;
    float dy;
    float z;
    float dz;
    int flag;
    int bits;
};

static inline float Half_457010(unsigned short h)
{
    unsigned int m = h & 0x3ff;
    unsigned int bits = ((((h & 0xffff8000) << 3) | m) << 13) | ((((h >> 10) & 0x1f) + 0x66) << 23);
    if (m & 1)
        bits |= 0x1fff;
    return *(float *)&bits;
}

static inline unsigned int U32_457010(const unsigned char *p)
{
    return ((((unsigned int)p[3] << 8 | p[2]) << 8 | p[1]) << 8) | p[0];
}

// NONMATCHING: register allocation and block order differ (0.90)
int FUN_457010(const unsigned char *src, Frame_457010 *out, int tick)
{
    const unsigned char *start = src;
    int i;
    for (i = 0; i < 4; i++)
    {
        Frame_457010 *f = &out[i];
        f->tick = tick + i - 4;
        unsigned short h = src[0] | src[1] << 8;
        src += 2;
        f->dx = h ? Half_457010(h) : 0.0f;
        h = src[0] | src[1] << 8;
        src += 2;
        f->dy = h ? Half_457010(h) : 0.0f;
        f->dz = (float)(unsigned short)(src[0] | src[1] << 8);
        unsigned int v = U32_457010(src + 2);
        src += 6;
        f->flag = (v >> 24) & 1;
        f->bits = v & 0xefffffff;
    }
    unsigned int x = U32_457010(src);
    out[3].x = *(float *)&x;
    unsigned int y = U32_457010(src + 4);
    out[3].y = *(float *)&y;
    src += 8;
    out[3].z = (float)(unsigned short)(src[0] | src[1] << 8);
    src += 2;
    for (i = 3; i > 0; i--)
    {
        out[i - 1].x = out[i].x - out[i].dx;
        out[i - 1].y = out[i].y - out[i].dy;
        out[i - 1].z = (float)(short)(int)out[i].z - (float)(short)(int)out[i].dz;
    }
    return src - start;
}

struct Peer_7de420
{
    int id;
    char pad4[0x20 - 4];
    unsigned int tick;
    int base;
    char pad28[0x40 - 0x28];
    int f40;
    int f44;
    int f48;
    int f4c;
    int f50;
    char pad54[2];
    short speed;
    char pad58[4];
    char gear;
    char pad5d[7];
    float rate;
    char pad68[4];
};

struct Peers_7de418
{
    unsigned int count;
    int f4;
    Peer_7de420 peers[1];

    void FUN_4567d0(int slot, unsigned int v, int t);
};

extern Peers_7de418 g_7de418;
extern Frame_457010 g_7ee240[];
extern int g_7f1954;
extern int g_7df334[];
extern int g_7f1938;

// NONMATCHING: register allocation and block order differ (0.66)
void FUN_457210(char *data, int len, int id)
{
    int slot;
    for (slot = 0; slot < (int)g_7de418.count; slot++)
    {
        if (id == g_7de418.peers[slot].id)
            break;
    }
    if (slot >= (int)g_7de418.count || slot == -1)
        return;
    const unsigned char *p = (const unsigned char *)data;
    unsigned char flags = p[len - 1];
    unsigned int tick = U32_457010(p);
    const unsigned char *s = p + 4;
    int ring = g_7f1954;
    s += FUN_457010(s, &g_7ee240[slot * 64 + ring], tick);
    g_7df334[slot] = 3;
    g_7f1954 = (ring + 4) & 0x3f;
    int base = tick - (signed char)*s++;
    unsigned int raw = s[0] | s[1] << 8 | s[2] << 16;
    s += 3;
    float rate = raw * 0.00390625f;
    short speed = (short)(raw >> 8);
    unsigned char gear = *s++;
    int t1;
    unsigned int v1;
    if (flags & 1)
    {
        t1 = tick - (signed char)*s++;
        v1 = U32_457010(s);
        s += 4;
    }
    int t2;
    int a2;
    int b2;
    if (flags & 2)
    {
        t2 = tick - (signed char)s[0];
        a2 = s[1];
        b2 = s[2];
    }
    Peer_7de420 *pe = &g_7de418.peers[slot];
    if (tick <= pe->tick)
        return;
    pe->speed = speed;
    pe->base = base;
    pe->f50 = g_7f1938;
    pe->gear = gear;
    pe->tick = tick;
    pe->f4c = 0;
    pe->rate = rate;
    if (flags & 1)
        g_7de418.FUN_4567d0(slot, v1, t1);
    if (flags & 2)
    {
        pe->f48 = t2;
        pe->f40 = a2;
        pe->f44 = b2;
    }
}
KEEP_FUNCTION(FUN_457210)

struct Pos_469ff0
{
    float x, y, z;
};

struct D3DXVECTOR3
{
    float x, y, z;
};

struct Key_458460
{
    int block;
    int side;
    short seg;
    signed char lane;
    char padb;
    int id;
};

int FUN_44bdd0();
int FUN_44be00();
int FUN_450560(int);
void *FUN_470210(int kind, int, int b);
void FUN_46ffc0(void *, float *);
void *FUN_44bea0();
void *FUN_44bec0();
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_40f480 *out, const Vec3_40f480 *v);
void FUN_40a010();
int FUN_46fe70(Key_458460 *k, int n);
int FUN_458410(Key_458460 *k);
void FUN_456290(int select, D3DXVECTOR3 *value);
float FUN_40efd0(const Vec3_40f480 *a, const Vec3_40f480 *b);

// NONMATCHING: register allocation and block order differ (0.43)
float FUN_458460(int *mode, Pos_469ff0 *pos)
{
    Key_458460 k = *(Key_458460 *)mode;
    if (k.id != FUN_450560(k.block ? FUN_44be00() : FUN_44bdd0()))
        return 0.0f;
    char *p = (char *)FUN_470210(k.block, 0, k.lane);
    if (*(short *)p != 0x4f53)
        return 0.0f;
    Vec3_40f480 a;
    FUN_46ffc0(p + k.seg * 6 + 4, &a.x);
    FUN_409f90(k.side ? FUN_44bec0() : FUN_44bea0());
    FUN_40a7d0(&a, &a);
    FUN_40a010();
    if (!FUN_46fe70(&k, 1))
        return 0.0f;
    if (!FUN_458410(&k))
        return 0.0f;
    p = (char *)FUN_470210(k.block, 0, k.lane);
    if (*(short *)p != 0x4f53)
        return 0.0f;
    Vec3_40f480 b;
    FUN_46ffc0(p + k.seg * 6 + 4, &b.x);
    FUN_456290(k.side, (D3DXVECTOR3 *)&b);
    Vec3_40f480 d;
    d.x = b.x - a.x;
    d.y = b.y - a.y;
    d.z = b.z - a.z;
    float len = d.z * d.z + d.y * d.y + d.x * d.x;
    Vec3_40f480 e;
    e.x = pos->x - a.x;
    e.y = pos->y - a.y;
    e.z = pos->z - a.z;
    float t = FUN_40efd0(&d, &e) / len;
    if (t >= 1.0f)
        return 1.0f;
    if (!(0.0f <= t))
        return 0.0f;
    return t;
}
