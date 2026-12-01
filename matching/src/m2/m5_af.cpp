// Game functions from 0x482f20 upwards (thirtieth batch).
#include "matching.h"
#include <string.h>

struct Txt_48cef0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    char pad4[0x480 - 4];
    int f480;
    char pad484[0x48c - 0x484];

    void FUN_48e530(float, float);
    int FUN_48ef90();
    void FUN_48ef40(int);
};

struct Rect_48f1b0
{
    int x0, y0, x1, y1;
};

void FUN_48f280(Txt_48cef0 *t, const char *format, int a, int b, ...);
void FUN_48f1b0(Txt_48cef0 *t, const char *fmt, int timer, Rect_48f1b0 box, char wrap, int font, int align, int color, float scale_x, float scale_y, ...);
const char *FUN_465eb0(int);
extern float g_62806c;

struct Vec3_48d0c0
{
    float x, y, z;
};

struct Box_48cef0
{
    char pad0[0x34];
    char f34;
    char pad35;
    short f36;
    short f38;
    char pad3a[2];
    int f3c;
    char f40;
    char f41;
    char f42;
    char f43;
    char pad44[4];
    Txt_48cef0 t48;
    Txt_48cef0 t4d4;
    Txt_48cef0 t960;
    Txt_48cef0 tdec;
    int f1278;
    int f127c;
    float f1280;
    float f1284;
    float f1288;
    float f128c;
    float f1290;
    float f1294;
    float f1298;
    float f129c;
    float f12a0;
    char f12a4;
    char pad12a5;
    char f12a6;
    char pad12a7;
    int f12a8;
    int f12ac;

    void FUN_48cef0(char, int);
    void FUN_48c5f0();
    __forceinline void InitAnim(float px, float py)
    {
        memset(&f1280, 0, sizeof(Vec3_48d0c0));
        memset(&f128c, 0, sizeof(Vec3_48d0c0));
        memset(&f1298, 0, sizeof(Vec3_48d0c0));
        f1288 = 0.0f;
        f1294 = 0.0f;
        f1298 = 0.0f;
        f129c = 0.0f;
        f12a0 = 0.0f;
        f1280 = px;
        f1284 = py;
        f128c = px;
        f1290 = py;
        f12a4 = 1;
    }
    bool FUN_48d0c0(const char *title, const char *text, unsigned int flags, float x, float y, float w, float h, int font, char f43_);
};

void Box_48cef0::FUN_48cef0(char vis, int w)
{
    f12a6 = vis;
    f12a8 = w;
    int pad = 0;
    if (f42 == 1 || f41 == 1)
        pad = 0x1e;
    int old = f38;
    int h = t4d4.FUN_48ef90();
    f38 = f12a8 + pad + h + 0x4c;
    if (f12a6)
    {
        if (old != f38)
        {
        float d = (old - f38) / 2;
        f1284 += d;
        f1290 += d;
        t48.FUN_48e530(f1280 + 6.0f, f1284 + 5.0f);
        t4d4.FUN_48e530(f1280 + 14.0f, f1284 + 38.0f);
        t960.FUN_48e530(f36 + f1280 - 45.0f, f38 + f1284 - 38.0f);
        tdec.FUN_48e530(f1280 + 45.0f, f38 + f1284 - 38.0f);
        }
    }
    else
        f38 = old;
    f12ac = (int)(h + f1284 + 38.0f);
}
KEEP_METHOD(void, Box_48cef0, FUN_48cef0, (char, int))

// NONMATCHING: the EXE loads x and y into xmm1/xmm2 before the memsets and passes the two 1.0 scales through 8 bytes of stack temporaries (0.83)
bool Box_48cef0::FUN_48d0c0(const char *title, const char *text, unsigned int flags, float x, float y, float w, float h, int font, char f43_)
{
    f34 = 1;
    f40 = 1;
    InitAnim(x, y);
    if (116.0f > w)
        w = 116.0f;
    f36 = (short)(int)w;
    f38 = (short)(int)h;
    f3c = font;
    if (flags & 7)
        f38 += 0x20;
    t48.v1();
    FUN_48f280(&t48, title, 9, -1);
    t48.FUN_48e530(x + 6.0f, y + 5.0f);
    t48.FUN_48ef40(f3c);
    t4d4.v1();
    int ix = (int)(x + 14.0f);
    int iy = (int)(y + 38.0f);
    int iw = (int)(w - 28.0f);
    int ih = (int)(h - 76.0f);
    Rect_48f1b0 r;
    r.y0 = iy;
    r.x1 = ix + iw;
    r.y1 = iy + ih;
    r.x0 = ix;
    float one = g_62806c;
    FUN_48f1b0(&t4d4, text, 0xff, r, 1, 9, f3c, 0xff000000, one, one);
    t4d4.FUN_48e530((float)ix, (float)iy);
    t4d4.FUN_48ef40(f3c);
    t960.v1();
    FUN_48f280(&t960, FUN_465eb0(0x1f2), 9, -1);
    t960.FUN_48e530(f36 + x - 45.0f, f38 + y - 38.0f);
    t960.FUN_48ef40(f3c);
    t960.f480 = 2;
    tdec.v1();
    FUN_48f280(&tdec, FUN_465eb0(0x1f1), 9, -1);
    tdec.FUN_48e530(x + 45.0f, f38 + y - 38.0f);
    tdec.FUN_48ef40(f3c);
    f42 = 0;
    f127c = 5;
    f1278 = 1;
    f41 = 0;
    if (flags & 5)
    {
        f42 = 1;
        if (flags & 1)
            f127c = 5;
        else
            f127c = 9;
    }
    if (flags & 2)
    {
        f1278 = 1;
        f41 = 1;
    }
    f43 = f43_;
    FUN_48cef0(0, 0);
    return true;
}
KEEP_METHOD(bool, Box_48cef0, FUN_48d0c0, (const char *, const char *, unsigned int, float, float, float, float, int, char))

struct Snd_5c1e58
{
    int id;
    int x;
    int y;

    int get() const { return id; }
};

struct Set_5c1e58
{
    Snd_5c1e58 s[6];
};
extern Set_5c1e58 g_5c1e58_tbl[];
extern int g_67ee50;
extern int g_67ee4c;
extern int g_8366ac;
extern int g_8366b0;
extern int g_8366b4;
extern int g_8366b8;
extern int g_8366bc;
extern int g_8366b0_arr[4];
int FUN_428880(int);
void FUN_4285a0(int);
int FUN_428460(int, int, int, int, int);
int FUN_428320(int, int, int);
int FUN_4536f0(int);
void FUN_4249f0(int);
void FUN_4278c0(int);
void FUN_401030(int);
void FUN_43f8c0(int);
void FUN_4999d0();
int FUN_42df90();
int FUN_4299a0();
int FUN_427700(int);
void FUN_4999f0();
void FUN_440110(int, int);
void FUN_401000(int, int, int);

// NONMATCHING: the EXE takes the address of each sound entry before loading its id
void FUN_4981f0()
{
    switch (g_67ee50)
    {
    case 2:
    {
        Snd_5c1e58 *s = &g_5c1e58_tbl[g_67ee4c].s[1];
        if (s->id >= 0 && g_8366b4 < 0 && FUN_428880(g_8366b0) == 4)
        {
            FUN_4285a0(g_8366b0);
            g_8366b0 = -1;
            g_8366b4 = FUN_428460(s->id, 5, 0, s->x, s->y);
        }
        if (FUN_4536f0(4))
        {
            int i;
            for (i = 0; i < 4; i++)
            {
                if (g_8366b0_arr[i] >= 0)
                {
                    FUN_4285a0(g_8366b0_arr[i]);
                    g_8366b0_arr[i] = -1;
                }
            }
            FUN_4249f0(0x40);
            FUN_4278c0(0x80a6);
            FUN_401030(0);
            FUN_43f8c0(0x20);
            FUN_4999d0();
        }
        return;
    }
    case 1:
        if (g_8366ac > 0)
            g_8366ac--;
        else
            g_67ee50 = 2;
        return;
    case 0:
        if (FUN_42df90() && FUN_4299a0() && !FUN_427700(0x80a6))
        {
            FUN_4999f0();
            FUN_440110(0x199, 0x53);
            g_67ee50 = 1;
            Snd_5c1e58 *p = &g_5c1e58_tbl[g_67ee4c].s[0];
            int v = p->id;
            if (v >= 0)
                g_8366b0 = FUN_428320(v, 5, 5);
            p = &g_5c1e58_tbl[g_67ee4c].s[2];
            v = p->id;
            if (v >= 0)
                g_8366b8 = FUN_428320(v, 6, 5);
            p = &g_5c1e58_tbl[g_67ee4c].s[3];
            v = p->id;
            if (v >= 0)
                g_8366bc = FUN_428320(v, 7, 5);
            FUN_4249f0(0x16b);
            FUN_401000(0, 0x1c, 1);
        }
        return;
    }
}
KEEP_FUNCTION(FUN_4981f0)

void FUN_42d300_b(int layer, int id, int x, int y, float w, float h, int flags, float font, int color);
void FUN_429530_b(int id, float x, float y, int font, int prio);
extern int g_5c17a8[][3];

void Box_48cef0::FUN_48c5f0()
{
    if (!f34)
        return;
    int x = (int)f1280;
    int y = (int)f1284;
    int ytop = y + 0x1a;
    FUN_42d300_b(3, 0x3004d, x + 3, ytop, (float)(f36 - 9), (float)(f38 - 0x2a), 0, (float)f3c, -1);
    FUN_42d300_b(1, 0x3004c, x + 3, y + 0x20, (float)(f36 - 9), 6.0f, 0, (float)f3c, -1);
    if (f42 == 1 || f41 == 1)
        FUN_42d300_b(1, 0x30040, x + 3, f38 + y - 0x2e, (float)(f36 - 9), 30.0f, 0, (float)f3c, -1);
    if (f43 == 1)
    {
        FUN_42d300_b(1, 0x30040, x + 3, ytop, (float)(f36 - 9), 30.0f, 0, (float)f3c, -1);
        FUN_42d300_b(1, 0x30040, x + 3, f38 + y - 0x2e, (float)(f36 - 9), 30.0f, 0, (float)f3c, -1);
    }
    FUN_42d300_b(1, 0x30043, x + 9, y, (float)(f36 - 0x73), 26.0f, 0, (float)f3c, -1);
    FUN_42d300_b(1, 0x30046, x + 9, f38 + y - 0x10, (float)(f36 - 0x14), 16.0f, 0, (float)f3c, -1);
    FUN_42d300_b(0, 0x30042, x, y, 9.0f, 26.0f, 0, (float)f3c, -1);
    FUN_42d300_b(0, 0x30041, f36 + x - 0x6a, y, 106.0f, 26.0f, 0, (float)f3c, -1);
    FUN_42d300_b(0, 0x30045, x, f38 + y - 0x10, 9.0f, 16.0f, 0, (float)f3c, -1);
    FUN_42d300_b(0, 0x30044, f36 + x - 0xb, f38 + y - 0x10, 11.0f, 16.0f, 0, (float)f3c, -1);
    FUN_42d300_b(2, 0x3004f, x, ytop, 3.0f, (float)(f38 - 0x2a), 0, (float)f3c, -1);
    FUN_42d300_b(2, 0x3004e, f36 + x - 6, ytop, 6.0f, (float)(f38 - 0x2a), 0, (float)f3c, -1);
    t48.v3();
    t4d4.v3();
    if (f41)
    {
        t960.v3();
        FUN_429530_b(0x2c013a, f36 + f1280 - 27.0f - 320.0f, f38 + f1284 - 30.0f - 240.0f, f3c + 1, 0x19);
    }
    if (f42)
    {
        tdec.v3();
        FUN_429530_b(g_5c17a8[f127c][0], f1280 + 27.0f - 320.0f, f38 + f1284 - 30.0f - 240.0f, f3c + 1, 0x19);
    }
}
KEEP_METHOD(void, Box_48cef0, FUN_48c5f0, ())
