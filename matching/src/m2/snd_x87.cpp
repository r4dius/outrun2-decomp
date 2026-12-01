// flags: /O2 /Ob1 /GL /Gy
// Engine sound cluster 427320: per-frame engine, tyre and wind voices (x87).
#include "matching.h"
#include <math.h>

struct Wheel_4256f0
{
    int surface;
    int prev;
    short slip;
    char pad0a[2];
    float a;
    float b;
    float c;
};

struct Snd_956148
{
    float pos[3];
    float vel[3];
    float *mat;
    float rpm;
    float throttle;
    float prevThrottle;
    float brake;
    char pad2c[4];
    float speed;
    float f34;
    int f38;
    int f3c;
    unsigned int gear;
    int gears;
    int f48;
    float f4c;
    int f50;
    Wheel_4256f0 wheel[4];
    char padb4[0xc8 - 0xb4];
    int fc8;
    int fcc;
};

struct Part_82e7f0
{
    float c;
    char pad4[4];
    float a;
    float b;
    char pad10[6];
    short w;
    char pad18[0xf4 - 0x18];
};

struct Race_82e7f0
{
    char pad0[0x244];
    unsigned int flags;
    char pad248[0x330 - 0x248];
    Part_82e7f0 part[4];
};

struct Params_4256f0
{
    char pad0[0x10a0];
    int f10a0;
};

struct Car_4256f0
{
    char pad0[0x13];
    unsigned char b13;
    float pos[3];
    float vel[3];
    char pad2c[0x34 - 0x2c];
    int f34;
    int f38;
    char pad3c[0x48 - 0x3c];
    unsigned int f48;
    char pad4c[0x70 - 0x4c];
    float mat[16];
    char padb0[0x1c4 - 0xb0];
    float speed;
    char pad1c8[4];
    int f1cc;
    char pad1d0[0x208 - 0x1d0];
    int f208;
    char pad20c[0x24c - 0x20c];
    int surface[4];
    char pad25c[0x281 - 0x25c];
    unsigned char b281;
    char pad282[0x2a8 - 0x282];
    int f2a8;
    char pad2ac[0x2b4 - 0x2ac];
    Params_4256f0 *params;
    char pad2b8[0x2c8 - 0x2b8];
    float f2c8;
    char pad2cc[0x2f0 - 0x2cc];
    unsigned int f2f0;
    int f2f4;
    float f2f8;
    char pad2fc[0xd9c - 0x2fc];
    int fd9c;
    char padda0[0xe68 - 0xda0];
    int fe68;
};

struct Command_424820
{
    int ch;
    int command;
    int value;
};

extern Command_424820 g_955ca0[0x58];
extern int g_955ae0[][6];
extern int g_956140;
extern int g_955c78;
extern float g_624038[0x80];
extern float g_9560cc;
int FUN_427a20(int ch, int value);
float FUN_449380(float x);
float FUN_449390(float x);

static __forceinline void Send_4252e0(int ch, int command, int value)
{
    int tail = g_955c78;
    if (tail == g_956140)
        return;
    if (command == 0)
        value = FUN_427a20(ch, value);
    if (g_955ae0[ch][command] == value)
        return;
    g_955ae0[ch][command] = value;
    g_955ca0[tail].ch = ch;
    g_955ca0[tail].command = command;
    g_955ca0[tail].value = value;
    tail++;
    g_955c78 = tail;
    if (tail == 0x58)
        g_955c78 = 0;
}

// NONMATCHING: register allocation and block order differ (0.86)
void FUN_4256f0(Snd_956148 *s, Car_4256f0 *car, Race_82e7f0 *r)
{
    s->prevThrottle = s->throttle;
    s->wheel[0].prev = s->wheel[0].surface;
    s->wheel[1].prev = s->wheel[1].surface;
    s->wheel[2].prev = s->wheel[2].surface;
    s->wheel[3].prev = s->wheel[3].surface;
    s->mat = car->mat;
    s->pos[0] = car->pos[0];
    s->pos[1] = car->pos[1];
    s->pos[2] = car->pos[2];
    s->vel[0] = car->vel[0] * 60.0f;
    s->vel[1] = car->vel[1] * 60.0f;
    s->vel[2] = car->vel[2] * 60.0f;
    s->rpm = (float)car->f48;
    s->throttle = (float)car->f34 * 0.00390625f;
    s->brake = (float)car->f38 * 0.00390625f;
    s->speed = car->speed * 60.0f;
    *(int *)&s->f34 = car->f1cc;
    if (car->f2c8 > 0.0f || car->f2f8 > 0.0f)
        *(int *)&s->f34 = 0;
    s->f38 = car->b281;
    s->f3c = car->f2a8;
    s->gear = car->f208;
    s->gears = car->params->f10a0;
    s->f48 = car->b13;
    *(int *)&s->f4c = car->fe68;
    s->f50 = (r->flags >> 4) & 1;
    for (int i = 0; i < 4; i++)
    {
        s->wheel[i].slip = r->part[i].w;
        s->wheel[i].a = r->part[i].a;
        s->wheel[i].b = r->part[i].b;
        s->wheel[i].c = r->part[i].c;
        s->wheel[i].surface = car->surface[i];
    }
    int n = car->fd9c;
    if (n > 0)
    {
        s->wheel[2].b = s->wheel[2].b - (float)n * 0.016611295f;
        s->wheel[3].b = s->wheel[2].b;
        s->wheel[2].a = 1.0f - s->wheel[2].b;
        s->wheel[3].a = 1.0f - s->wheel[2].b;
    }
    s->fc8 = 0;
    s->fcc = 0;
    if (car->f2f0 & 2)
    {
        int m = (car->f2f0 >> 2) & 0x1f;
        if (m != 2 && m != 5 && m != 0xf && m != 0xc && m != 0x11 && m != 0x12 && m != 0x13 && m != 0xd)
            s->fc8 = 1;
        switch ((car->f2f0 >> 2) & 0x1f)
        {
        case 1:
            if (car->f2f4 == 0x70)
                s->fcc = 1;
            break;
        case 2:
            if (car->f2f4 == 1)
                s->fcc = 3;
            break;
        case 3:
            if (car->f2f4 == 0x29)
                s->fcc = 6;
            break;
        case 5:
            if (car->f2f4 == 0x2d)
                s->fcc = 4;
            break;
        case 7:
            if (car->f2f4 == 0x2f)
                s->fcc = 5;
            break;
        }
    }
}

// NONMATCHING: register allocation and block order differ (0.74)
void FUN_4252e0(Snd_956148 *s, int ch, int ch2)
{
    int i;
    for (i = 0; i < 0x80; i++)
    {
        if (s->rpm >= g_624038[i])
            break;
    }
    if (i < 2)
        i = 2;
    else if (i > 0x7f)
        i = 0x7f;
    Send_4252e0(ch, 2, i);
    Send_4252e0(ch2, 2, i);
    float va = ((float)i * 0.40000001f + 80.0f) * 0.0078740157f;
    float vb = va;
    if (va > 1.0f)
        va = 1.0f;
    else if (va < 0.40000001f)
        va = 0.40000001f;
    if (vb > 1.0f)
        vb = 1.0f;
    else if (vb < 0.80000001f)
        vb = 0.80000001f;
    float t = s->throttle;
    if (s->speed > 10.0f && s->rpm > 8400.0f && s->gear == (unsigned int)s->gears)
        t = 1.0f;
    va = pow(t, 0.3f) * va;
    vb = pow(1.0f - t, 0.25f) * vb;
    float q;
    if (s->f34 < 0.0f)
        q = FUN_449380(FUN_449390(s->f34));
    else
        q = s->f34 * s->f34;
    q *= 0.059999999f;
    if (s->gear <= 1)
        q *= 1.4299999f;
    q += 1.0f;
    if (s->f48 == 1 && s->rpm > 8500.0f && s->gear < (unsigned int)s->gears)
        q += q;
    else if (s->f4c > 0.0f)
        q *= s->f4c + 1.0f;
    float m = g_9560cc * q;
    int v = (int)(m * va * 51.5f);
    if (v > 0x7f)
        v = 0x7f;
    Send_4252e0(ch, 0, v);
    v = (int)(m * vb * 51.5f);
    if (v > 0x7f)
        v = 0x7f;
    Send_4252e0(ch2, 0, v);
}

static __forceinline void SendLate_4264c0(int ch, int command, int value)
{
    int tail = g_955c78;
    if (tail == g_956140)
        return;
    if (command == 0)
        value = FUN_427a20(ch, value);
    if (g_955ae0[ch][command] == value)
        return;
    g_955ca0[tail].ch = ch;
    g_955ca0[tail].command = command;
    g_955ae0[ch][command] = value;
    g_955ca0[tail].value = value;
    tail++;
    g_955c78 = tail;
    if (tail == 0x58)
        g_955c78 = 0;
}

struct Skid_623fb0
{
    unsigned int mask;
    int sample;
    float volume;
};

struct Wind_956148
{
    char pad0[0x30];
    float speed;
    char pad34[4];
    int f38;
    unsigned int f3c;
    char pad40[0x50 - 0x40];
    int f50;
    char pad54[0x290 - 0x54];
    int sample;
    float volume;
    float pan;
    float level;
};

extern Skid_623fb0 g_623fb0[6];

// NONMATCHING: register allocation and block order differ (0.63)
void FUN_4264c0(Wind_956148 *s, int ch)
{
    s->level -= 0.050000001f;
    if (s->level < 0.0f)
    {
        s->level = 0.0f;
        s->sample = -1;
    }
    unsigned int m = s->f3c;
    if (m && s->speed > 0.27000001f)
    {
        int i;
        for (i = 0; i < 6; i++)
        {
            if (g_623fb0[i].mask & m)
                break;
        }
        if (i < 6)
        {
            float pan;
            switch (s->f38)
            {
            case 0:
                pan = -0.40000001f;
                break;
            case 1:
                pan = -0.60000002f;
                break;
            case 2:
                pan = 0.60000002f;
                break;
            case 3:
                pan = 0.40000001f;
                break;
            default:
                pan = 0.0f;
                break;
            }
            s->level = 1.0f;
            if (pan < -1.0f)
                pan = -1.0f;
            else if (pan > 1.0f)
                pan = 1.0f;
            s->pan = pan;
            s->sample = g_623fb0[i].sample;
            s->volume = g_623fb0[i].volume;
            if (s->f50)
                s->volume = 1.0f;
        }
    }
    if (s->sample < 0)
    {
        Send_4252e0(ch, 2, 0);
        return;
    }
    SendLate_4264c0(ch, 5, s->sample);
    SendLate_4264c0(ch, 0, (int)(s->volume * 127.0f));
    Send_4252e0(ch, 2, (int)(s->level * 127.0f));
    Send_4252e0(ch, 1, (int)(s->pan * 63.0f));
}

struct Near_4267c0
{
    struct Car_4267c0 *car;
    float pos[3];
    float vel[3];
    float dist;
    float throttle;
    float rpm;
    char pad28[4];
};

struct Car_4267c0
{
    int id;
    unsigned int f4;
    char pad8[0x14 - 8];
    float pos[3];
    float vel[3];
    char pad2c[0x34 - 0x2c];
    int f34;
    char pad38[0x48 - 0x38];
    unsigned int f48;
    char pad4c[0x31c - 0x4c];
    int lane;
};

struct Slot_4267c0
{
    Car_4267c0 *car;
    char pad4[0x38];
};

struct Pair_4267c0
{
    Near_4267c0 v[2];
};

struct Near_956148
{
    char pad0[0xd0];
    Pair_4267c0 group[1];
};

extern Slot_4267c0 g_799d54[];
extern Slot_4267c0 g_79a2b8[];
extern unsigned char g_79fb48[];
extern float g_802af0[24][24];

inline void Fill_4267c0(Near_4267c0 *v)
{
    Car_4267c0 *c = v->car;
    v->pos[0] = c->pos[0];
    v->pos[1] = c->pos[1];
    v->pos[2] = c->pos[2];
    v->vel[0] = c->vel[0] * 60.2f;
    v->vel[1] = c->vel[1] * 60.2f;
    v->vel[2] = c->vel[2] * 60.2f;
    v->rpm = (float)c->f48;
    v->throttle = (float)c->f34 * 0.0039215689f;
}

// NONMATCHING: register allocation and block order differ (0.56)
void FUN_4267c0(Near_956148 *s, Car_4267c0 *lead, int k)
{
    Car_4267c0 *ids[4];
    float dist[4];
    int i;
    int j;
    ids[0] = (Car_4267c0 *)-1;
    dist[0] = 3.4028235e+38f;
    ids[1] = (Car_4267c0 *)-1;
    dist[1] = 3.4028235e+38f;
    ids[2] = (Car_4267c0 *)-1;
    dist[2] = 3.4028235e+38f;
    ids[3] = (Car_4267c0 *)-1;
    dist[3] = 3.4028235e+38f;
    i = 9;
    for (Slot_4267c0 *slot = g_799d54; slot < g_79a2b8; slot++, i++)
    {
        Car_4267c0 *c = slot->car;
        if ((g_79fb48[i] & 3) != 2 || c->lane != k || !(c->f4 & 1))
            continue;
        float d = g_802af0[lead->id][c->id];
        for (j = 0; j < 4; j++)
        {
            if (d < dist[j])
                break;
        }
        if (j == 4)
            continue;
        for (int m = 2; m >= j; m--)
        {
            ids[m + 1] = ids[m];
            dist[m + 1] = dist[m];
        }
        ids[j] = c;
        dist[j] = d;
    }
    Near_4267c0 *v = s->group[k].v;
    int n;
    for (n = 0; n < 2; n++)
    {
        for (j = 0; j < 2; j++)
        {
            if (v[n].car == ids[j])
            {
                v[n].dist = dist[j];
                ids[j] = (Car_4267c0 *)-1;
                break;
            }
        }
        if (j == 2)
            v[n].car = 0;
    }
    for (n = 0; n < 2; n++)
    {
        if (v[n].car)
            continue;
        for (j = 0; j < 2; j++)
        {
            if (ids[j] != (Car_4267c0 *)-1)
            {
                v[n].car = ids[j];
                v[n].dist = dist[j];
                ids[j] = (Car_4267c0 *)-1;
                break;
            }
        }
    }
    if (v[0].car)
        Fill_4267c0(&v[0]);
    if (v[1].car)
        Fill_4267c0(&v[1]);
}

void FUN_4247b0(int ch, int command, int value);

static __forceinline float Grip_4260e0(float a)
{
    if (a < 0.0f)
        return sqrt(-a);
    return a * 0.60000002f;
}

// NONMATCHING: register allocation and block order differ (0.72)
void FUN_4260e0(Snd_956148 *s, int ch)
{
    if (s->speed < 0.2f && !s->fc8)
    {
        float x0 = Grip_4260e0(s->wheel[0].a);
        float x1 = Grip_4260e0(s->wheel[1].a);
        float x2 = Grip_4260e0(s->wheel[2].a);
        float x3 = Grip_4260e0(s->wheel[3].a);
        float t0 = s->wheel[0].b < 0.99900001f ? 1.0f - s->wheel[0].b + x0 : 0.0f;
        float t1 = s->wheel[1].b < 0.99900001f ? 1.0f - s->wheel[1].b + x1 : 0.0f;
        float t2 = s->wheel[2].b < 0.99900001f ? 1.0f - s->wheel[2].b + x2 : 0.0f;
        float t3 = s->wheel[3].b < 0.99900001f ? 1.0f - s->wheel[3].b + x3 : 0.0f;
        float top = t0;
        if (top < t1)
            top = t1;
        if (top < t2)
            top = t2;
        if (top < t3)
            top = t3;
        if (top > 1.0f)
            top = 1.0f;
        float sum = t3 + t2 + t1 + t0;
        float bal;
        if (sum < 0.001f)
            bal = 0.0f;
        else
            bal = (t3 + t1) / sum * 2.0f - 1.0f;
        float m = 0.0f;
        if (s->wheel[0].surface & 0xf00402)
            m = 0.1f;
        if (s->wheel[1].surface & 0xf00402)
            m += 0.1f;
        if (s->wheel[2].surface & 0xf00402)
            m += 0.1f;
        if (s->wheel[3].surface & 0xf00402)
            m += 0.1f;
        if (m > 0.0099999998f)
        {
            FUN_4247b0(ch, 0, (int)(sqrt(m + 0.60000002f) * g_9560cc * 151.2f));
            FUN_4247b0(ch, 2, (int)(top * 126.0f));
            FUN_4247b0(ch, 1, (int)(bal * 62.0f));
            return;
        }
        FUN_4247b0(ch, 0, 0);
        Send_4252e0(ch, 2, 0);
        return;
    }
    SendLate_4264c0(ch, 0, 0);
    SendLate_4264c0(ch, 2, 0);
}

extern Skid_623fb0 g_623f38[10];
extern int g_780028;
extern int g_780024;

static __forceinline void Tyre_425a40(int ch, int sample, int *last, float volume, float k, int pan)
{
    if (sample == -1)
    {
        SendLate_4264c0(ch, 0, 0);
        SendLate_4264c0(ch, 2, 0);
        return;
    }
    if (*last != sample)
    {
        *last = sample;
        SendLate_4264c0(ch, 0, 0);
        SendLate_4264c0(ch, 2, 0);
    }
    float r = sqrt(0.8f);
    SendLate_4264c0(ch, 5, sample);
    SendLate_4264c0(ch, 0, (int)(g_9560cc * r * volume * 110.0f));
    SendLate_4264c0(ch, 2, (int)(k * 120.0f));
    SendLate_4264c0(ch, 1, pan);
}

// NONMATCHING: register allocation and block order differ (0.48)
void FUN_425a40(Snd_956148 *s, int ch, int ch2)
{
    float v2 = 1.0f;
    float v1 = 1.0f;
    float k = (((fabs(s->wheel[3].a) + fabs(s->wheel[2].a)) + fabs(s->wheel[1].a) + fabs(s->wheel[0].a)) * 0.80000001f + 1.0f) * s->speed;
    k = fabs(k) * 0.039999999f;
    if (k > 1.0f)
        k = 1.0f;
    int sample1 = -1;
    unsigned int i;
    for (i = 0; i < 10; i++)
    {
        if (g_623f38[i].mask & s->wheel[0].surface)
        {
            sample1 = g_623f38[i].sample;
            v1 = g_623f38[i].volume;
            break;
        }
    }
    int sample2 = -1;
    for (i = 0; i < 10; i++)
    {
        if (g_623f38[i].mask & s->wheel[1].surface)
        {
            sample2 = g_623f38[i].sample;
            v2 = g_623f38[i].volume;
            break;
        }
    }
    Tyre_425a40(ch, sample1, &g_780028, v1, k, -36);
    Tyre_425a40(ch2, sample2, &g_780024, v2, k, 36);
}

struct Race_m3go;
struct Horn_m3go;
struct Racer_m3go;
extern Race_82e7f0 g_82e7f0;
extern Snd_956148 g_956148;
extern int g_955c9c;
extern unsigned int g_9560c8;
extern unsigned char g_79fb50;
extern int g_956214;
extern int g_623ff8[];
extern Wind_956148 g_956148_w;
extern Near_956148 g_956148_n;
extern Near_4267c0 g_956218;
extern Near_4267c0 g_956244;
struct Slot_425100
{
    Car_4256f0 *car;
    char pad4[0x38];
};
extern Slot_425100 g_799d18_s425100[];
void FUN_426f50(Racer_m3go *me, Horn_m3go *h);
void FUN_424940(int id);
void FUN_426b10(Snd_956148 *s, Near_4267c0 *v, float range, float gain, int ch);

// NONMATCHING: register allocation and block order differ (0.79)
void FUN_425100()
{
    if ((g_79fb50 & 3) != 2)
        return;
    Car_4256f0 *lead = g_799d18_s425100[0].car;
    if (g_955c9c)
    {
        g_955c9c--;
        g_9560cc += 0.0040000002f;
    }
    FUN_4256f0(&g_956148, lead, &g_82e7f0);
    switch (g_9560c8++ & 3)
    {
    case 0:
        FUN_425a40(&g_956148, 5, 4);
        FUN_4260e0(&g_956148, 3);
        if (g_956148_w.sample < 0)
            FUN_4264c0(&g_956148_w, 6);
        break;
    case 1:
        FUN_4252e0(&g_956148, 0, 1);
        if (g_956148_w.sample < 0)
            FUN_4264c0(&g_956148_w, 6);
        FUN_4267c0(&g_956148_n, (Car_4267c0 *)lead, 0);
        FUN_426b10(&g_956148, &g_956218, 20.0f, 1.0f, 10);
        break;
    case 2:
        FUN_425a40(&g_956148, 5, 4);
        FUN_4260e0(&g_956148, 3);
        FUN_4264c0(&g_956148_w, 6);
        break;
    case 3:
        FUN_4252e0(&g_956148, 0, 1);
        if (g_956148_w.sample < 0)
            FUN_4264c0(&g_956148_w, 6);
        FUN_4267c0(&g_956148_n, (Car_4267c0 *)lead, 0);
        FUN_426b10(&g_956148, &g_956244, 20.0f, 1.0f, 11);
        break;
    }
    FUN_426f50((Racer_m3go *)lead, (Horn_m3go *)&g_956148);
    if (g_956214 > 0 && g_956214 <= 6)
        FUN_424940(g_623ff8[g_956214]);
}

struct Vec_426ac0;
struct Vec3_40f480;
int FUN_426ac0(const Vec_426ac0 *v);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void __stdcall FUN_4393e8(float *out, const float *in);

static __forceinline int Clamp64_426b10(int v)
{
    if (v < -64)
        return -64;
    if (v > 0x3f)
        return 0x3f;
    return v;
}

// NONMATCHING: register allocation and block order differ (0.77)
void FUN_426b10(Snd_956148 *s, Near_4267c0 *v, float range, float gain, int ch)
{
    float d[3];
    if (!v->car || v->dist > range)
    {
        SendLate_4264c0(ch, 0, 0);
        SendLate_4264c0(ch, 2, 0);
        return;
    }
    if (FUN_426ac0((const Vec_426ac0 *)s->pos) || FUN_426ac0((const Vec_426ac0 *)s->vel) || FUN_426ac0((const Vec_426ac0 *)v->pos) || FUN_426ac0((const Vec_426ac0 *)v->vel))
        return;
    FUN_40efa0((Vec3_40f480 *)d, (const Vec3_40f480 *)v->pos, (const Vec3_40f480 *)s->pos);
    FUN_4393e8(d, d);
    float q = (d[1] * s->vel[1] + d[2] * s->vel[2] + d[0] * s->vel[0] + 340.0f) / (d[1] * v->vel[1] + d[2] * v->vel[2] + d[0] * v->vel[0] + 340.0f);
    float p;
    if (FUN_449390(q) < 1.1920929e-07f)
        p = 0.0f;
    else
        p = log(q) / log(2.0);
    p *= 2.5f;
    int c1 = Clamp64_426b10((int)(12.0f * p));
    int c2 = Clamp64_426b10((int)((p - (float)c1 * 0.083333336f) * 768.0f));
    FUN_4247b0(ch, 3, c1);
    FUN_4247b0(ch, 4, c2);
    float rpm = v->rpm;
    int i;
    for (i = 0; i < 0x80; i++)
    {
        if (rpm >= g_624038[i])
            break;
    }
    if (i < 1)
        i = 1;
    else if (i > 0x7f)
        i = 0x7f;
    FUN_4247b0(ch, 2, i);
    float *m = s->mat;
    FUN_4247b0(ch, 1, Clamp64_426b10((int)((d[1] * m[1] + d[2] * m[2] + d[0] * m[0]) * 64.0f)));
    float f = (1.0f - v->dist / range) * 1.1f;
    if (f < 0.0f)
        f = 0.0f;
    else if (f > 1.0f)
        f = 1.0f;
    float g = f * f * ((float)i * 0.0031496063f + 0.60000002f) * sqrt((v->throttle + 1.0f) * 0.5f) * gain;
    if (g < 0.0099999998f)
        g = 0.0f;
    else if (g > 1.0f)
        g = 1.0f;
    FUN_4247b0(ch, 0, (int)(g * 127.0f));
}
