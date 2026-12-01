// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x4b99e0 upwards (fourth batch).
#include "matching.h"

struct Voice_51b6d0
{
    char pad0[0x16];
    unsigned short id;
    char pad18[4];
    int bank;
};
extern int g_85b2e8;
extern float g_85b2d4;
extern float g_85b2d8;
extern float g_85b2dc;
void FUN_409f30();
void FUN_40a010();
void FUN_51b420(int, float, unsigned short);

void FUN_51b6d0(Voice_51b6d0 *v, float volume)
{
    g_85b2e8 = 0;
    if (v)
    {
        g_85b2d4 = 0.0f;
        g_85b2d8 = 0.0f;
        g_85b2dc = 0.0f;
        FUN_409f30();
        FUN_51b420(v->bank, volume * (1.0f / 60.0f), v->id);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_51b6d0)

struct Game_m3d_4035f0
{
    int FUN_443040();
    int FUN_442ec0();
};
Game_m3d_4035f0 *FUN_4035f0();
extern char g_7d68d1;

struct Screen_4eb6a0
{
    int f0;
    int next;

    void FUN_4eb6a0();
};

void Screen_4eb6a0::FUN_4eb6a0()
{
    int mode;
    int sub;
    g_7d68d1 = 0;
    mode = FUN_4035f0()->FUN_443040();
    sub = 0;
    if (mode)
        sub = FUN_4035f0()->FUN_442ec0();
    if (mode == 7 || mode == 8 || mode == 0xb || mode == 0xc || mode == 0xd
        || (mode == 0x15 && (sub == 0xc || sub == 0xd)))
        next = 6;
    else
        next = mode;
}
KEEP_METHOD(void, Screen_4eb6a0, FUN_4eb6a0, ())

struct Pair_5136c0
{
    float a;
    float b;
};
float FUN_513650(Pair_5136c0 *, int);

void FUN_5136c0(Pair_5136c0 *src, int t, float *a, float *b)
{
    a[0] = FUN_513650(&src[0], t);
    a[1] = FUN_513650(&src[1], t);
    a[2] = FUN_513650(&src[2], t);
    b[0] = FUN_513650(&src[3], t);
    b[1] = FUN_513650(&src[4], t);
    b[2] = FUN_513650(&src[5], t);
}
KEEP_FUNCTION(FUN_5136c0)

int FUN_44fe40();
int FUN_456d50();
int FUN_428320(int, int, int);
void FUN_4bd9b0(int);
extern int g_78026c;
extern int g_780258;
extern int g_8446c8;
extern int g_842c14;

void FUN_4bda30()
{
    int v = FUN_44fe40();
    if (v < 0)
        v = 0;
    if (g_78026c != 0x10)
        return;
    if (g_780258 >= 3 && g_780258 <= 4 && FUN_456d50())
    {
        if (g_8446c8 == 1)
            return;
        g_842c14 = FUN_428320(0x2d0000, 9, 3);
        g_8446c8 = 1;
        return;
    }
    FUN_4bd9b0(v);
}
KEEP_FUNCTION(FUN_4bda30)

struct Sprite_m3d_465860
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Text_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
};
extern char g_5c9760[];

struct Screen_4c5fe0
{
    int f0;
    int f4;
    char pad8[0x2c];
    Text_51b7b0 text;
    char pad35[0x14c - 0x35];
    Sprite_m3d_465860 sprite;
    char b1ec;
    char pad1ed[3];
    int f1f0;

    bool FUN_4c5fe0();
};

bool Screen_4c5fe0::FUN_4c5fe0()
{
    b1ec = 0;
    f1f0 = 0;
    f4 = 0x53;
    text.FUN_51b7b0(g_5c9760, 0, 4);
    sprite.FUN_465860(0x4400df, 0, 0xe, 4, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    return true;
}
KEEP_METHOD(bool, Screen_4c5fe0, FUN_4c5fe0, ())

void FUN_42d280(int, int, int, int, int, int);

struct List_4ec220
{
    char pad[0x78];
    int count;

    void FUN_4ec220(int, int, int, int, int);
};

void List_4ec220::FUN_4ec220(int index, int x, int y, int width, int color)
{
    if (index > 0)
        FUN_42d280(0x3004a, x - 0xc, y + 3, 0, color, -1);
    if (index < count - 1)
        FUN_42d280(0x3004a, x + width - 0xc, y + 3, 1, color, -1);
}
KEEP_METHOD(void, List_4ec220, FUN_4ec220, (int, int, int, int, int))
