// Game functions from 0x4b99e0 upwards (second batch).
#include "matching.h"
#include <stdlib.h>

struct Stream_m3_491860
{
    char *data;
    int size;
    int f8;
    int pos;

    void FUN_491860(void *, int);
    unsigned char FUN_491840(int, int);
};
void FUN_457210(char *, int, int);

void FUN_4f5910(Stream_m3_491860 *s, unsigned short *check)
{
    unsigned char c;
    int pos = s->pos;
    s->pos = s->size - 1;
    s->FUN_491860(&c, 1);
    if (c == s->FUN_491840(0, s->pos - 1))
    {
        s->pos = pos;
        FUN_457210(s->data + pos, s->size - pos - 1, *check);
    }
}
KEEP_FUNCTION(FUN_4f5910)

struct Anim_4f2410
{
    int f0;
    int f4;
    unsigned int flags;
    char padc[0x24 - 0xc];
    int f24;
    int f28;
    float time;
    int f30;
    int f34;
    float end;
    char pad3c[0x9c - 0x3c];
    int f9c;

    void FUN_4f2280(int);
    void FUN_4f1d30(int);
    void FUN_4f2410(float);
};

void Anim_4f2410::FUN_4f2410(float t)
{
    int saved = f9c;
    time = t;
    flags = (flags & ~9) | ((saved != 0) & 1);
    if (t >= end)
    {
        flags &= ~0x10;
        FUN_4f2280(f24);
        FUN_4f1d30(f30);
        f9c = saved;
    }
}
KEEP_METHOD(void, Anim_4f2410, FUN_4f2410, (float))

struct Vec3_51bf50
{
    float x;
    float y;
    float z;
};

struct Move_51bf50
{
    Vec3_51bf50 pos;
    Vec3_51bf50 prev;
    char pad18[0xc];
    char b24;
    char pad25[3];
    int f28;
    int f2c;
    int f30;
    int f34;

    void FUN_51bf50(int, int, int, float, float, int);
};

void Move_51bf50::FUN_51bf50(int a, int b, int c, float x, float y, int d)
{
    f28 = a;
    f30 = b;
    f2c = d;
    f34 = c;
    pos.x = x;
    pos.y = y;
    pos.z = 0.0f;
    prev = pos;
    b24 = 0;
}
KEEP_METHOD(void, Move_51bf50, FUN_51bf50, (int, int, int, float, float, int))

struct Item_4c02e0
{
    char pad0[8];
    unsigned short flags;
    unsigned char b0a;
    char pad0b[5];
    short timer;
    short count;
    char pad14;
    unsigned char b15;
    char pad16[6];
    char b1c;
};
int FUN_4bfb20();

void FUN_4c02e0(Item_4c02e0 *p)
{
    if (!(p->flags & 3))
    {
        if (FUN_4bfb20())
            p->timer = 0;
        if (p->timer <= 0 && !(p->flags & 3))
            p->flags = (p->flags & ~2) | 1;
        p->b1c = 0;
        return;
    }
    if (--p->count <= 0)
    {
        p->b0a |= 1;
        p->b15++;
    }
}
KEEP_FUNCTION(FUN_4c02e0)

struct Sprite_m3_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Game_m3_4035f0
{
    char pad[0x518];
    int f518;

    void FUN_440f70(int, int, int);
    void FUN_441130();
};
Game_m3_4035f0 *FUN_4035f0();

struct Screen_4dc140
{
    int f0;
    int f4;
    char pad8[0x2c];
    char b34;
    char pad35[3];
    Sprite_m3_465860 sprite;

    bool FUN_4dc140();
};

bool Screen_4dc140::FUN_4dc140()
{
    b34 = 0;
    f4 = 0x53;
    FUN_4035f0()->FUN_440f70(1, 0x1e, 7);
    sprite.FUN_465250();
    sprite.FUN_465860(0x2c00fe, 0, 0x14, 0xf, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    return true;
}
KEEP_METHOD(bool, Screen_4dc140, FUN_4dc140, ())

int FUN_453720(int);
extern int g_84a9ac;

int FUN_4bfac0()
{
    int v;
    if (FUN_4035f0()->f518 > 0)
        return 0;
    v = FUN_453720(4);
    g_84a9ac++;
    if (abs(v) < 0x40)
    {
        g_84a9ac = 0x12;
        return 0;
    }
    if (g_84a9ac % 20 != 19)
        return 0;
    return v > 0 ? 1 : -1;
}
KEEP_FUNCTION(FUN_4bfac0)

struct Sprite_m3b_4659f0
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    int FUN_4652e0();
    int f0;
    int f4;
    int handle;
    char pad[0xa0 - 0xc];
};
bool FUN_4164f0();

struct Screen_4deb60
{
    int f0;
    int f4;
    char pad8[0x2c];
    Sprite_m3b_4659f0 sprite;
    Sprite_m3b_4659f0 sprite2;
    char b174;
    char pad175[3];
    int f178;

    void FUN_4deb60();
    int FUN_4debe0();
};

int Screen_4deb60::FUN_4debe0()
{
    sprite.FUN_4659f0();
    if (sprite.FUN_4652e0())
    {
        if (b174)
            return f178;
        if (sprite2.handle == -1)
            sprite2.FUN_465970();
        sprite2.FUN_4659f0();
        if (FUN_4164f0())
        {
            f4 = 0x17;
            f178 = 4;
            FUN_4deb60();
        }
    }
    return 0;
}
KEEP_METHOD(int, Screen_4deb60, FUN_4debe0, ())

void Screen_4deb60::FUN_4deb60()
{
    sprite2.FUN_465250();
    FUN_4035f0()->FUN_441130();
    sprite.FUN_465250();
    sprite.FUN_465860(0x440003, 0xe, 0, 9, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    sprite.FUN_465970();
    b174 = 1;
}
KEEP_METHOD(void, Screen_4deb60, FUN_4deb60, ())
