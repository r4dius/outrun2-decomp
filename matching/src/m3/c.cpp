// Game functions from 0x4b99e0 upwards (third batch).
#include "matching.h"

struct Rec_4f3810
{
    int a;
    int b;
    int c;
    int d;
};
extern Rec_4f3810 g_84df40[][5][10];
extern Rec_4f3810 g_84fe80[][10];

Rec_4f3810 FUN_4f3810(int mode, int group, int index)
{
    if (mode == 2 || mode == 3)
        return g_84fe80[mode - 2][index];
    return g_84df40[mode][group][index];
}
KEEP_FUNCTION(FUN_4f3810)

struct Vec3_5180b0
{
    float x;
    float y;
    float z;
};

struct Car_5180b0
{
    char pad0[0x40];
    Vec3_5180b0 pos;
    char pad4c[0x98 - 0x4c];
    float speed;
    char pad9c[0x628 - 0x9c];
    Vec3_5180b0 dir;
};
Vec3_5180b0 *FUN_40f050(Vec3_5180b0 *, const Vec3_5180b0 *, float);
void FUN_517010(Car_5180b0 *, Vec3_5180b0 *, Vec3_5180b0 *, int);

void FUN_5180b0(Car_5180b0 *car)
{
    Vec3_5180b0 pos;
    Vec3_5180b0 step;
    FUN_40f050(&step, &car->dir, car->speed * (-5.0f));
    pos = car->pos;
    FUN_517010(car, &step, &pos, 1);
}
KEEP_FUNCTION(FUN_5180b0)

struct Sprite_m3c_465250
{
    void FUN_465250();
    int FUN_4652e0();
    char data[0xa0];
};

struct Net_7d68ac
{
    char pad[5];
    char active;
};
extern Net_7d68ac *g_7d68ac;
Net_7d68ac **g_7d68ac_addr_c = &g_7d68ac;

struct Iface_4c8d00
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Part_48dda0
{
    void FUN_48dda0();
};
void FUN_4465e0(int, int, int);

struct Screen_4c8d00
{
    char pad0[0x38];
    Sprite_m3c_465250 sprite;
    char padd8[0x574 - 0xd8];
    Part_48dda0 part;
    char pad575[0xa8c - 0x575];
    char busy;
    char pada8d[0x1a84 - 0xa8d];
    Iface_4c8d00 iface;

    void FUN_4ee090();
    void FUN_4c8c80();
    void FUN_4c8d00();
};

void Screen_4c8d00::FUN_4c8d00()
{
    if (sprite.FUN_4652e0() && !busy)
    {
        if (g_7d68ac && g_7d68ac->active)
            FUN_4ee090();
        part.FUN_48dda0();
        iface.v3();
        FUN_4c8c80();
        FUN_4465e0(0, 0, 2);
    }
}
KEEP_METHOD(void, Screen_4c8d00, FUN_4c8d00, ())

struct Obj_m3_51bc30
{
    bool FUN_51bc30();
};

struct Obj_m3_51c600
{
    void FUN_51c600();
};

struct Screen_4d1c80
{
    char pad0[0x38];
    Obj_m3_51bc30 obj;
    char pad39[0x150 - 0x39];
    Sprite_m3c_465250 s150;
    Sprite_m3c_465250 s1f0;
    Sprite_m3c_465250 s290;
    Sprite_m3c_465250 s330;
    Sprite_m3c_465250 s3d0;
    Sprite_m3c_465250 s470;
    char pad510[2];
    char b512;
    char pad513[0x51c - 0x513];
    Obj_m3_51c600 obj2;

    void FUN_4d1c80();
};

void Screen_4d1c80::FUN_4d1c80()
{
    obj.FUN_51bc30();
    s330.FUN_465250();
    s3d0.FUN_465250();
    s470.FUN_465250();
    s150.FUN_465250();
    s290.FUN_465250();
    s1f0.FUN_465250();
    obj2.FUN_51c600();
    b512 = 0;
}
KEEP_METHOD(void, Screen_4d1c80, FUN_4d1c80, ())

struct Entry_4ff5a0
{
    int value;
    char pad4[0x1c];
    int parts[4];
    char pad30[0x44];
};

struct Mgr_7c23e0
{
    int FUN_4e9de0(int, int);
    void FUN_4fed60(int, int, int);
};
extern Mgr_7c23e0 g_7c23e0;
extern int g_6ade08[];
void FUN_4ef4f0(int);

struct Race_4ff5a0
{
    char pad0[0x100];
    int ids[0x18];
    int f160;
    int pad164[2];
    int last;
    char pad170[0x3a20 - 0x170];
    Entry_4ff5a0 entries[0x40];
    char pad[0x57fc - 0x3a20 - 0x40 * 0x74];
    int total;
    char pad5800[0x580c - 0x5800];
    int score;

    int FUN_4ff5a0();
    int FUN_500070(int);
    void FUN_5000e0(int);
};

int Race_4ff5a0::FUN_500070(int index)
{
    int sum = 0;
    int i;
    int *part;
    i = 0;
    part = entries[index].parts;
    for (; i < 4; i++, part++)
    {
        int best = g_7c23e0.FUN_4e9de0(index, i);
        if (*part != 7 && (best == 7 || *part > best))
        {
            g_7c23e0.FUN_4fed60(index, i, *part);
            sum += (i + 1) * g_6ade08[*part];
        }
    }
    return sum;
}
KEEP_METHOD(int, Race_4ff5a0, FUN_500070, (int))

void Race_4ff5a0::FUN_5000e0(int all)
{
    int sum = 0;
    int i;
    int t;
    if (all)
    {
        for (i = 0; i < 0x42; i++)
            sum += FUN_500070(i);
    }
    t = total / 10;
    t -= t % 10;
    FUN_4ef4f0(t + sum);
    score += t + sum;
}
KEEP_METHOD(void, Race_4ff5a0, FUN_5000e0, (int))

int Race_4ff5a0::FUN_4ff5a0()
{
    int i;
    total = 0;
    for (i = 0; i <= last; i++)
        total += entries[ids[i]].value;
    total += f160;
    return total;
}
KEEP_METHOD(int, Race_4ff5a0, FUN_4ff5a0, ())

struct Game_m3c_4035f0
{
    void FUN_4413f0(int);
    void FUN_442f20(int, int);
};
Game_m3c_4035f0 *FUN_4035f0();
void FUN_4285a0(int);
void FUN_414790(int);
void FUN_401000(int, int, int);

struct Screen_4c5350
{
    char pad0[0x740];
    int f740;
    int sound;
    char pad748[0x750 - 0x748];
    char playing;

    void FUN_4c5350();
};

void Screen_4c5350::FUN_4c5350()
{
    if (playing)
    {
        FUN_4285a0(sound);
        FUN_414790(-1);
        f740 = 2;
        FUN_4035f0()->FUN_4413f0(1);
        FUN_401000(0, 0x1e, 1);
        playing = 0;
    }
    FUN_4035f0()->FUN_442f20(1, 1);
}
KEEP_METHOD(void, Screen_4c5350, FUN_4c5350, ())
