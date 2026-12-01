// Game functions of the m7 share (sixth batch).
#include "matching.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef unsigned long DWORD;

struct Vec3_m7f
{
    float x, y, z;
};

const char *FUN_465eb0(int);
void FUN_409f90(void *);
void FUN_40a010();
void FUN_40a020();
void FUN_4249f0(int);
void FUN_4401d0(int);

// ---------------------------------------------------------------- 4e16a0

struct Box_4e16a0
{
    int f0;

    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};

struct Style_4e16a0
{
    char text[0x400];
    int f400;
    int f404;
    char pad408[0x14];
    char f41c;
    char pad41d[3];
    unsigned int f420;
    char pad424[8];
    float f42c;
    float f430;
    char pad434[4];

    void FUN_48d570();
};

struct Wheel_4e16a0
{
    char pad0[0x1b];
    char f1b;

    void FUN_48d970(void *, int, int, int, int, int, Style_4e16a0 *, int);
    void FUN_48e260(float, float);
    void FUN_48e250(float);
    void FUN_48e2a0(int);
    void FUN_48db30(const char *);
    void FUN_48e2b0();
};

extern float g_698b1c;
extern float g_698b20;
extern float g_698b24;
extern float g_698b28;
extern char g_5cdc20[];

struct Scr_4e16a0
{
    char pad0[0xb040];
    Box_4e16a0 box;
    char padb044[0xc2f0 - 0xb044];
    Wheel_4e16a0 wheel;

    void FUN_4e16a0();
};

void Scr_4e16a0::FUN_4e16a0()
{
    Style_4e16a0 st;
    box.FUN_48d0c0(FUN_465eb0(0x3a6), FUN_465eb0(0x3a7), 0, g_698b1c, g_698b20, g_698b24, g_698b28, 4, 0);
    st.FUN_48d570();
    memset(st.text, 0, sizeof(st.text));
    st.f42c = -122.0f;
    st.f400 = 9;
    st.f404 = 6;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    st.f430 = -8.0f;
    wheel.FUN_48d970(g_5cdc20, 1, 2, 1, 0, 0x60, &st, 1);
    wheel.f1b = 0;
    wheel.FUN_48e260(0.0f, -30.0f);
    wheel.FUN_48e250(17.0f);
    wheel.FUN_48e2a0(5);
    wheel.FUN_48db30(FUN_465eb0(0x1f2));
    wheel.FUN_48db30(FUN_465eb0(0x1f1));
    wheel.FUN_48e2b0();
}
KEEP_METHOD(void, Scr_4e16a0, FUN_4e16a0, ())

// ---------------------------------------------------------------- 521ae0

struct Hook_521ae0
{
    float time;
    int value;
    int f8;
    int fc;
    int type;
    int slot;
    int f18;
    int f1c;
    int f20;
    char pad[8];

    void FUN_520e60(void *src);
};

struct Clock_521ae0
{
    char pad[0x64];
    short time;
};

struct Race_521ae0
{
    char pad[0x7660];
    Clock_521ae0 *clock;
};

struct Car_521ae0
{
    char pad[0x40];
    int pos;
};

struct Rec_521ae0
{
    Car_521ae0 *car;
    char pad[0x38];
};

struct Src_521ae0
{
    char data[40];
};

extern int g_85b350;
extern Hook_521ae0 g_85b358_hooks[];
extern Rec_521ae0 g_799b38_recs[];
extern unsigned char g_79fb68[];
unsigned short FUN_43f370(void *);
Src_521ae0 *FUN_4f03e0(int);
void FUN_4f0d70(int, int);

struct Hooks_521ae0
{
    int f0;
    Race_521ae0 *race;

    void FUN_521ae0(int unused);
};

// NONMATCHING: 0.95 after the split: register choice of the car pointer push (EXE eax, ours ecx) and the t + add operand order
void Hooks_521ae0::FUN_521ae0(int unused)
{
    for (int i = 0; i < g_85b350; i++)
    {
        if (race->clock->time > g_85b358_hooks[i].value + 4 && g_85b358_hooks[i].slot >= 0)
        {
            int t = FUN_43f370(&g_799b38_recs[g_85b358_hooks[i].slot].car->pos);
            int add = 4;
            if (g_85b358_hooks[i].type == 8 || g_85b358_hooks[i].type == 10)
                add = 30;
            if (race->clock->time > add + t)
            {
                FUN_4401d0(g_85b358_hooks[i].slot);
                g_85b358_hooks[i].slot = -2;
            }
        }
        int lead = 50;
        if (g_85b358_hooks[i].type == 9)
            lead = 40;
        if (race->clock->time > g_85b358_hooks[i].value - lead && g_85b358_hooks[i].slot == -1)
        {
            for (int j = 0; j < 250; j++)
            {
                if (g_79fb68[j] & 3)
                    continue;
                Src_521ae0 *s = FUN_4f03e0(0);
                if (s)
                {
                    g_85b358_hooks[i].FUN_520e60(&s[j]);
                    FUN_4f0d70(j, 0);
                    g_85b358_hooks[i].slot = j + 32;
                    g_85b358_hooks[i].f20 = 0;
                    break;
                }
            }
        }
    }
}
KEEP_METHOD(void, Hooks_521ae0, FUN_521ae0, (int))

// ---------------------------------------------------------------- 509e50

void FUN_409f30();
void FUN_4044a0();
void FUN_4044e0(int);
void FUN_409df0(int);
void FUN_4052b0();
void FUN_4052c0();
void FUN_4044c0();
void FUN_40a2d0(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a360(float, float, float);
void FUN_405360(void *, int, int, int, int, int);
void FUN_40f180(Vec3_m7f *, const Vec3_m7f *, float, const Vec3_m7f *, float);
extern char g_570038[];
extern char g_57002f[];

struct Item_509e50
{
    int a;
    int b;
    Vec3_m7f pos;
    Vec3_m7f pos2;
    float rotY;
    float rotX;
    float f28;
    float scale;
    float size;
    float f34;
};

struct Pool_509e50
{
    char pad0[0xc];
    Item_509e50 items[20];
    char pad[0x470 - 0xc - 20 * 0x38];
    float spin;

    void FUN_509e50();
};

// NONMATCHING: 0.77: EXE keeps 0x19a in ebp and the loop counter in its stack slot (later-compiler pattern), and bases the item pointer at rotX
void Pool_509e50::FUN_509e50()
{
    FUN_409f30();
    FUN_4044a0();
    FUN_4044e0(9);
    FUN_409df0(6);
    FUN_4052b0();
    for (int i = 0; i < 20; i++)
    {
        if (items[i].a == 0x19a || items[i].b == 0x19a)
            continue;
        FUN_40a020();
        FUN_40a2d0(&items[i].pos);
        FUN_40a410(items[i].rotX);
        FUN_40a3e0(items[i].rotY);
        FUN_40a360(1.0f, 2.0f, items[i].scale);
        FUN_405360(g_570038, 0, 0, 0, -1, 0);
        Vec3_m7f mid;
        FUN_40f180(&mid, &items[i].pos, 0.5f, &items[i].pos2, 0.5f);
        float s = (items[i].size + 1.0f) * 0.25f;
        mid.y += 1.5f;
        FUN_40a020();
        FUN_40a2d0(&mid);
        FUN_40a360(s, s, s);
        FUN_40a410(spin);
        FUN_405360(g_57002f, 0, 0, 0, -1, 0);
    }
    FUN_4052c0();
    FUN_4044c0();
    FUN_40a010();
}
KEEP_METHOD(void, Pool_509e50, FUN_509e50, ())

// ---------------------------------------------------------------- 5178f0

struct Body_5178f0
{
    char pad[0x10];
    char matrix[0x40];
};

struct Pts_5178f0
{
    int count;
    Vec3_m7f in[26];
    Vec3_m7f out[26];
};

struct Box_5178f0
{
    Vec3_m7f normal;
    Vec3_m7f lo;
    Vec3_m7f hi;
};

void FUN_40a7f0(Vec3_m7f *out, const Vec3_m7f *in, int n);
float FUN_40efd0(const Vec3_m7f *a, const Box_5178f0 *b);

int FUN_5178f0(Body_5178f0 *b, Box_5178f0 *box, Pts_5178f0 *p, float *depth)
{
    FUN_409f90(b->matrix);
    FUN_40a7f0(p->out, p->in, p->count);
    int mask = 0;
    int bit = 1;
    float best = 0.0f;
    for (int i = 0; i < p->count; i++)
    {
        Vec3_m7f d1;
        Vec3_m7f d2;
        d1.x = p->out[i].x - box->lo.x;
        d1.y = p->out[i].y - box->lo.y;
        d1.z = p->out[i].z - box->lo.z;
        d2.x = p->out[i].x - box->hi.x;
        d2.y = p->out[i].y - box->hi.y;
        d2.z = p->out[i].z - box->hi.z;
        float a = FUN_40efd0(&d1, box);
        float c = FUN_40efd0(&d2, box);
        if (0.0f > a)
        {
            mask |= bit;
            if (best > c)
                best = c;
        }
        bit <<= 1;
    }
    FUN_40a010();
    *depth = (float)fabs(best);
    return mask;
}
KEEP_FUNCTION(FUN_5178f0)

// ---------------------------------------------------------------- 4d6900

struct Dev_4d6900
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual int key(int i);
};

extern "C" __declspec(dllimport) void *__stdcall GetKeyboardLayout(DWORD);
extern "C" __declspec(dllimport) unsigned int __stdcall MapVirtualKeyExA(unsigned int, unsigned int, void *);
extern "C" __declspec(dllimport) int __stdcall ToAscii(unsigned int, unsigned int, const unsigned char *,
                                                        unsigned short *, unsigned int);

extern char g_84b100[];
extern int g_95aec4;
extern const char g_626460[];
void FUN_445e30(unsigned short *, const char *, int);
void FUN_445da0(unsigned short *);
void FUN_445e10(char *, const unsigned short *, int);

struct Keys_4d6900
{
    char pad[0x1d6c];
    int row;

    void FUN_4d68b0(unsigned int);
    void FUN_4d6860(int);
    char *FUN_4d6900(int i, Dev_4d6900 *dev);
};

// NONMATCHING: 0.88: stack layout: EXE frame is 8 bytes smaller (this spill at +8, char at +0xc, key state at +0x10)
char *Keys_4d6900::FUN_4d6900(int i, Dev_4d6900 *dev)
{
    g_84b100[0] = 0;
    if (row == g_95aec4 - 1)
    {
        int scan = dev->key(i);
        unsigned int vk = MapVirtualKeyExA(scan, 3, GetKeyboardLayout(0));
        unsigned short ch;
        unsigned char state[256] = {0};
        if (vk)
        {
        FUN_4d68b0(vk);
        if (g_84b100[0])
            return g_84b100;
        ToAscii(vk, scan, state, &ch, 0);
        sprintf(g_84b100, g_626460, (char)ch);
        unsigned short w[256] = {0};
        FUN_445e30(w, g_84b100, 4);
        FUN_445da0(w);
        FUN_445e10(g_84b100, w, 4);
        return g_84b100;
        }
        FUN_4d6860(scan);
        return g_84b100;
    }
    sprintf(g_84b100, FUN_465eb0(0x4a0), dev->key(i) + 1);
    return g_84b100;
}
KEEP_METHOD(char *, Keys_4d6900, FUN_4d6900, (int, Dev_4d6900 *))

// ---------------------------------------------------------------- 4d46e0

struct Car_4d46e0
{
    bool FUN_4474e0(int);
};

struct List_4d46e0
{
    int FUN_48c360();
    void FUN_48c260();
};

struct Box_4d46e0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};

struct Sprite_4d46e0
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

extern Car_4d46e0 g_7c23e0_c;
extern const char g_6255d5[];
extern float g_7c2404;
int FUN_4ef4d0(int);

struct Menu_4d46e0
{
    char pad0[0x37c];
    int next;
    char pad380[0xaa4 - 0x380];
    List_4d46e0 list;
    char padaa5[0xbe4 - 0xaa5];
    int car;
    int back;
    Box_4d46e0 box;
    char padbed[0x1e9c - 0xbed];
    Sprite_4d46e0 icon;
    char pad1e9d[0x1f3c - 0x1e9d];
    int f1f3c;
    char pad1f40[0x28f8 - 0x1f40];
    char locked;

    void FUN_4d46e0(int c, int b);
};

void Menu_4d46e0::FUN_4d46e0(int c, int b)
{
    car = c;
    back = b;
    if (g_7c23e0_c.FUN_4474e0(c))
    {
        next = back;
        return;
    }
    if (list.FUN_48c360())
        list.FUN_48c260();
    box.FUN_48d0c0(FUN_465eb0(0x3a5), g_6255d5, 0, 330.0f, 180.0f, 239.0f, 130.0f, 0xc, 0);
    float limit = g_7c2404;
    if (FUN_4ef4d0(car) > (int)limit)
    {
        icon.FUN_465250();
        icon.FUN_465860(0x4400d1, 4, 4, 0xd, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        locked = 0;
        FUN_4249f0(3);
    }
    else
    {
        icon.FUN_465250();
        icon.FUN_465860(0x4400d1, 0, 0, 0xd, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        icon.FUN_465970();
        locked = 1;
        FUN_4249f0(0x40);
    }
    f1f3c = 3;
    next = 0x16;
}
KEEP_METHOD(void, Menu_4d46e0, FUN_4d46e0, (int, int))
