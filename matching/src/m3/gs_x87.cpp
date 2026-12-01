// flags: /O2 /Ob1 /GL /Gy
// m3 functions built without /arch:SSE (x87).
#include "matching.h"
#include <math.h>

struct Track_m3gsx
{
    char pad0[0xc];
    float rate;
};

// sound voices, viewed from the position field (the in-use flag sits 0xc bytes before it)
struct Voice_m3gsx
{
    float x;
    int state;
    char pad8[4];
    float lo;
    float hi;
    float speed;
    int mode;
    char pad1c[0x68 - 0x1c];
    Track_m3gsx *track;
    int f6c;
    int used_next;
    char pad74[0x7c - 0x74];
};

extern Voice_m3gsx g_95e034[21 * 64 + 1];
extern int g_956558[21];
extern int g_95b214;
extern int g_740ca4;
extern int g_8a8ca8;
extern int g_8a8cdc;

#define USED_M3GSX(v) (((int *)(v))[-3])

// NONMATCHING: count/index registers swapped (EXE n in edi, i in esi); also the end-of-array reloc (0x986b34) lands past the 64 KiB stub of g_95e034 in the checker
void FUN_427f70()
{
    for (int g = 0; g < 21; g++)
    {
        int n = g_956558[g];
        int active = 0;
        int i = 0;
        Voice_m3gsx *v = &g_95e034[g * 64];
        while (n > active && i < 64)
        {
            if (!USED_M3GSX(v) || v->state == 2 || (g_95b214 && v->f6c != 1))
                goto next;
            {
                float lo = v->lo;
                float hi = v->hi;
                float r = v->track->rate;
                if (!g_740ca4)
                {
                    if (g_8a8cdc >= g_8a8ca8)
                        v->x += r * v->speed * 0.0199999996f;
                }
                else
                    v->x += r * v->speed * 0.0166666675f;
                if (lo > hi)
                {
                    float t = lo;
                    lo = hi;
                    hi = t;
                }
                switch (v->state)
                {
                case 0:
                    if (v->x > hi)
                    {
                        v->x = lo;
                        v->mode = 2;
                    }
                    else if (v->x < lo)
                    {
                        v->x = hi;
                        v->mode = 2;
                    }
                    break;
                case 1:
                    if (v->x > hi)
                    {
                        v->x = hi;
                        v->mode = 3;
                    }
                    else if (v->x < lo)
                    {
                        v->x = lo;
                        v->mode = 3;
                    }
                    break;
                case 5:
                    if (v->x > hi)
                    {
                        v->x = hi;
                        v->mode = 4;
                    }
                    else if (v->x < lo)
                    {
                        v->x = lo;
                        v->mode = 4;
                    }
                    break;
                case 3:
                    if (v->x > hi || v->x < lo)
                    {
                        USED_M3GSX(v) = 0;
                        g_956558[g]--;
                    }
                    break;
                }
                active++;
            }
        next:
            i++;
            v++;
        }
    }
}

KEEP_FUNCTION(FUN_427f70)

struct Cmd_m3gsx
{
    int ch;
    int command;
    int value;
};

struct Car_m3gsx
{
    char pad0[0x5c];
    int f5c;
    char pad60[4];
    short lap;
    char pad66[0x68 - 0x66];
    int track;
};

extern unsigned char g_79fb50;
extern Car_m3gsx *g_799d18;
extern Cmd_m3gsx g_955ca0[0x58];
extern int g_955c78;
extern int g_956140;
extern int g_955ae0[][6];

int FUN_44dc50(int);
void FUN_4247b0(int ch, int command, int value);

void FUN_427110()
{
    if ((g_79fb50 & 3) != 2)
        return;
    Car_m3gsx *car = g_799d18;
    int id = FUN_44dc50(car->track);
    int lap = car->lap;
    int f5c = car->f5c;
    float v;
    if (id != 0x11)
    {
        if (id != 0x16 || f5c)
            return;
        if (lap >= 0x96 && lap < 0xbe)
        {
            v = (lap - 150.0f) * 0.025f;
            v *= 127.0f;
        }
        else if (lap >= 0xbe && lap < 0xe6)
        {
            v = 1.0f - (lap - 0xbe) * 0.025f;
            v *= 127.0f;
            if (v < 0.0f)
                v = 0.0f;
        }
        else
            v = 0.0f;
        FUN_4247b0(15, 2, (int)v);
        FUN_4247b0(15, 5, 0xc);
        FUN_4247b0(15, 0, 0x7f);
        return;
    }
    if (f5c)
        return;
    if (lap < 0x11f)
        v = 30.0f;
    else if (lap < 0x1e7)
    {
        v = (lap - 287.0f) * 0.005f;
        v *= 70.0f;
        v += 30.0f;
    }
    else
    {
        v = 1.0f - (lap - 0x1e7) * 0.005f;
        v *= 70.0f;
        if (v < 0.0f)
            v = 0.0f;
    }
    int vol = (int)v;
    int tail = g_955c78;
    if (tail != g_956140 && g_955ae0[15][2] != vol)
    {
        g_955ca0[tail].ch = 15;
        g_955ca0[tail].command = 2;
        g_955ae0[15][2] = vol;
        g_955ca0[tail].value = vol;
        tail++;
        g_955c78 = tail;
        if (tail == 0x58)
            g_955c78 = tail = 0;
    }
    if (tail != g_956140 && g_955ae0[15][5] != 0xd)
    {
        g_955ca0[tail].ch = 15;
        g_955ca0[tail].command = 5;
        g_955ae0[15][5] = 0xd;
        g_955ca0[tail].value = 0xd;
        tail++;
        g_955c78 = tail;
        if (tail == 0x58)
            g_955c78 = 0;
    }
    FUN_4247b0(15, 0, 0x7f);
}

KEEP_FUNCTION(FUN_427110)

struct D3DXMATRIX
{
    float m[16];
};

struct Vec3_m3gsx
{
    float x;
    float y;
    float z;
};

struct View_m3gsx
{
    char pad0[0xb0];
    float width;
    float height;
    char padb8[0xbc - 0xb8];
    float znear;
    char padc0[0x140 - 0xc0];
    D3DXMATRIX view;
};

extern View_m3gsx *g_79f574;
extern float g_780068;
extern int g_89b568;
extern int g_89b56c;
extern D3DXMATRIX *g_89b564;
extern D3DXMATRIX g_95d8a0;
extern D3DXMATRIX g_780030;

float FUN_449940(float w, float h, const float *in, Vec3_m3gsx *out);
D3DXMATRIX *__stdcall FUN_439394(D3DXMATRIX *out, const D3DXMATRIX *a, const D3DXMATRIX *b);
Vec3_m3gsx *__stdcall FUN_43939a(Vec3_m3gsx *out, const Vec3_m3gsx *v, const D3DXMATRIX *m);
D3DXMATRIX *__stdcall FUN_4393a6(D3DXMATRIX *out, float x, float y, float z);
void FUN_428af0(unsigned int id, const D3DXMATRIX *m, int frame, float alpha, float scale, float angle, int mode);

void FUN_4295d0(unsigned int id, const float *pos, int mode3d, int frame, float size, float tag, float angle, int mode, float min)
{
    Vec3_m3gsx v;
    Vec3_m3gsx o;
    D3DXMATRIX r;
    D3DXMATRIX m;
    g_780068 = tag;
    View_m3gsx *t = g_79f574;
    if (++g_89b568 < g_89b56c)
        *++g_89b564 = t->view;
    FUN_449940(t->width, t->height, pos, &v);
    if (--g_89b568 >= 0)
        g_89b564--;
    float sz = -v.z;
    if (sz < t->znear)
        return;
    if (fabsf(v.z) < 1.1920929e-07f)
        sz = 0.0f;
    else
    {
        float k = size * t->height;
        sz = k / sz * 0.03125f;
    }
    float lim = min * 20.0f;
    lim *= 0.03125f;
    if (sz < lim)
        sz = lim;
    o.z = 0.0f;
    if (mode3d < 0)
    {
        r = g_95d8a0;
        FUN_439394(&r, &r, &g_780030);
        FUN_43939a(&o, &v, &r);
    }
    FUN_4393a6(&m, v.x, -v.y, o.z);
    FUN_428af0(id, &m, frame, 1.0f, sz, angle, mode);
}

KEEP_FUNCTION(FUN_4295d0)
