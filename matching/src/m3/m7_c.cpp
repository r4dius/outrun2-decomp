// Game functions of the m7 share (third batch).
#include "matching.h"
#include <string.h>

struct Vec3_m7c
{
    float x, y, z;
};

void FUN_409f90(void *);
void FUN_409ef0();
void FUN_40a010();
double FUN_4af500_d();

// ---------------------------------------------------------------- 51c600

struct Sprite_51c600
{
    int f0;

    void FUN_465250();
};

struct Row_51c600
{
    char pad0[0x30];
    int state;
    char pad34[0xe38 - 0x34];
    Sprite_51c600 s0;
    char pade3c[0xf78 - 0xe3c];
    Sprite_51c600 s2;
    char padf7c[0x1018 - 0xf7c];
    Sprite_51c600 s3;
    char pad101c[0x10b8 - 0x101c];
    Sprite_51c600 s4;
    char pad10bc[0x1158 - 0x10bc];
    Sprite_51c600 s5;
    char pad115c[0x11f8 - 0x115c];
    Sprite_51c600 s6;
    char pad11fc[0x1298 - 0x11fc];
    Sprite_51c600 s7;
    char pad129c[0x1338 - 0x129c];
    Sprite_51c600 s8;
    char pad133c[0x13d8 - 0x133c];
    Sprite_51c600 s9;
    char pad13dc[0x144c - 0x13dc];

    __forceinline void reset()
    {
        s0.FUN_465250();
        s4.FUN_465250();
        s2.FUN_465250();
        s3.FUN_465250();
        s5.FUN_465250();
        s6.FUN_465250();
        s7.FUN_465250();
        s8.FUN_465250();
        s9.FUN_465250();
        state = 0;
    }
};

struct Menu_51c600
{
    int count;
    Row_51c600 rows[15];
    Row_51c600 rows2[14];
    char pad[0x26120 - 4 - 29 * 0x144c];
    Sprite_51c600 title;

    void FUN_51c600();
};

void Menu_51c600::FUN_51c600()
{
    title.FUN_465250();
    for (int i = 0; i < count; i++)
    {
        rows[i].reset();
        rows2[i].reset();
    }
}
KEEP_METHOD(void, Menu_51c600, FUN_51c600, ())

// ---------------------------------------------------------------- 520840

struct Net_520840
{
    int f0;
};

struct Cfg_520840
{
    int FUN_56ee70();
};

struct Car_520840
{
    float FUN_447400();
};

extern char g_830c10[];
extern Net_520840 *g_7d68ac;
Net_520840 **g_7d68ac_addr_m7_c = &g_7d68ac;
extern Net_520840 g_98a650;
extern __int64 g_98ab20;
extern char g_7c23e0[];
extern Car_520840 g_7c23e0_car;
extern Cfg_520840 g_659930;
extern float g_7c24e8;
extern float g_7c24e4;
extern float g_7c2404;
extern float g_7c24f0;
extern int g_7c24ec;
extern int g_7c23fc;
extern int g_7c2400;
extern int g_7c23f8;
char FUN_48b140();
char FUN_48b160();
char FUN_48b180();

struct Entry_520840
{
    char name[0x18];
    __int64 score;
    int f20;
    char pad24[4];
    unsigned short points;
    char f2a;
    char f2b;
    char pad2c[0x14];
    float time;
    float speed;
    float f48;
    char car[0x14];
    float f60;
    int f64;
    int f68;
    int f6c;
    int f70;
    int f74;
    int f78;
    int f7c;

    void FUN_520840(int unused);
};

// NONMATCHING: 0.88: EXE keeps zero in ebx for the inlined strcpy loops (cmp cl,bl) and the field clears; 3052 uses test cl,cl and immediates
void Entry_520840::FUN_520840(int unused)
{
    strcpy(name, g_830c10);
    if (g_7d68ac == &g_98a650)
        score = g_98ab20;
    else
        score = points;
    f20 = 0;
    f2a = 0;
    f2b = 0;
    strcpy(car, g_7c23e0);
    if (g_659930.FUN_56ee70() == 2)
        time = g_7c23e0_car.FUN_447400();
    float s = 0.0f;
    if (g_7c24e8 != 0.0f)
        s = g_7c24e4 / g_7c24e8 * 100.0f;
    speed = s;
    f48 = g_7c2404;
    f60 = g_7c24f0;
    f64 = g_7c24ec;
    f68 = g_7c23fc;
    f6c = g_7c2400;
    f70 = g_7c23f8;
    f74 = FUN_48b140();
    f78 = FUN_48b160();
    f7c = FUN_48b180();
}
KEEP_METHOD(void, Entry_520840, FUN_520840, (int))

// ---------------------------------------------------------------- 4fb280

struct Key_4fb280
{
    int set;
    int mask;
    short id;
    int pad;
};

struct Info_4fb280
{
    char pad0[0x24];
    Vec3_m7c a;
    Vec3_m7c b;
    Vec3_m7c c;
    char pad48[0x1c];
};

void FUN_43e570(Info_4fb280 *out, Key_4fb280 *key, int flags);
void *FUN_44bea0();
void *FUN_44bec0();
float FUN_40f140(const Vec3_m7c *a, const Vec3_m7c *b);
float FUN_449330(float y, float x);
void FUN_40efa0(Vec3_m7c *out, const Vec3_m7c *a, const Vec3_m7c *b);
float FUN_40eeb0(Vec3_m7c *v);
void FUN_40a820(Vec3_m7c *, const Vec3_m7c *);

struct Track_4fb280
{
    float FUN_4fb280(short id, int set, Vec3_m7c *dir, int keepY);
};

// NONMATCHING: 0.87: EXE pops the FUN_409f90 argument in the middle of the vector copies; ours defers it past the FUN_40f140 call
float Track_4fb280::FUN_4fb280(short id, int set, Vec3_m7c *dir, int keepY)
{
    float angle;
    Vec3_m7c to;
    Vec3_m7c from;
    Key_4fb280 key;
    Info_4fb280 info;
    key.set = set;
    key.mask = set ? 0x65 : 0;
    key.id = id;
    FUN_43e570(&info, &key, -1);
    FUN_409f90(key.mask == 0 ? FUN_44bea0() : FUN_44bec0());
    from = info.a;
    to = info.b;
    angle = FUN_449330(info.a.y - info.c.y, FUN_40f140(&info.a, &info.c));
    if (!keepY)
        to.y = from.y;
    FUN_40efa0(dir, &to, &from);
    FUN_40eeb0(dir);
    FUN_40a820(dir, dir);
    FUN_40a010();
    return angle;
}
KEEP_METHOD(float, Track_4fb280, FUN_4fb280, (short, int, Vec3_m7c *, int))

// ---------------------------------------------------------------- 51b7b0 / 51b8d0 / 51b9f0

struct Sprite_51b7b0
{
    int f0;

    void FUN_465250();
};

void FUN_40f050(Vec3_m7c *out, const Vec3_m7c *v, float s);
void FUN_40ef10(Vec3_m7c *, const Vec3_m7c *);

struct Anim_51b7b0
{
    void *keys;
    Sprite_51b7b0 sprite;
    char pad8[0x9c];
    int first;
    int last;
    int count;
    int cur;
    int next;
    int flags;
    Vec3_m7c pos;
    Vec3_m7c posTarget;
    Vec3_m7c posVel;
    Vec3_m7c scale;
    Vec3_m7c scaleTarget;
    Vec3_m7c scaleVel;
    int posMoving;
    int scaleMoving;
    float f10c;
    float f110;
    float dt;

    void FUN_51b7b0(void *k, int lo, int hi);
    void FUN_51b8d0();
    void FUN_51b9f0();
};

void Anim_51b7b0::FUN_51b7b0(void *k, int lo, int hi)
{
    keys = k;
    sprite.FUN_465250();
    first = lo;
    last = hi;
    count = (hi - lo - 1) / 2;
    cur = 0;
    next = 0;
    flags = 0;
    scale.x = 1.0f;
    scale.y = 1.0f;
    scale.z = 0.0f;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    posTarget.x = 0.0f;
    posTarget.y = 0.0f;
    posTarget.z = 0.0f;
    posVel.x = 0.0f;
    posVel.y = 0.0f;
    posVel.z = 0.0f;
    scaleTarget.x = 1.0f;
    scaleTarget.y = 1.0f;
    scaleTarget.z = 1.0f;
    scaleVel.x = 0.0f;
    scaleVel.y = 0.0f;
    scaleVel.z = 0.0f;
    posMoving = 0;
    scaleMoving = 0;
    f10c = FUN_4af500_d();
    f110 = FUN_4af500_d();
    dt = 0.0f;
}
KEEP_METHOD(void, Anim_51b7b0, FUN_51b7b0, (void *, int, int))

void Anim_51b7b0::FUN_51b8d0()
{
    if (!scaleMoving)
        return;
    volatile int doneX = 1;
    if (scaleVel.x != 0.0f)
        doneX = 0;
    int doneY = 0;
    if (scaleVel.y == 0.0f)
        doneY = 1;
    Vec3_m7c step;
    FUN_40f050(&step, &scaleVel, dt);
    FUN_40ef10(&scale, &step);
    if (0.0f > scaleVel.x && scaleTarget.x >= scale.x || scaleVel.x > 0.0f && scale.x >= scaleTarget.x)
        doneX = 1;
    if (0.0f > scaleVel.y && scaleTarget.y >= scale.y || scaleVel.y > 0.0f && scale.y >= scaleTarget.y)
        doneY = 1;
    if (doneX && doneY)
    {
        scale = scaleTarget;
        scaleMoving = 0;
    }
}
KEEP_METHOD(void, Anim_51b7b0, FUN_51b8d0, ())

void Anim_51b7b0::FUN_51b9f0()
{
    if (!posMoving)
        return;
    volatile int doneX = 1;
    if (posVel.x != 0.0f)
        doneX = 0;
    int doneY = 0;
    if (posVel.y == 0.0f)
        doneY = 1;
    Vec3_m7c step;
    FUN_40f050(&step, &posVel, dt);
    FUN_40ef10(&pos, &step);
    if (0.0f > posVel.x && posTarget.x >= pos.x || posVel.x > 0.0f && pos.x >= posTarget.x)
        doneX = 1;
    if (0.0f > posVel.y && posTarget.y >= pos.y || posVel.y > 0.0f && pos.y >= posTarget.y)
        doneY = 1;
    if (doneX && doneY)
    {
        pos = posTarget;
        posMoving = 0;
    }
}
KEEP_METHOD(void, Anim_51b7b0, FUN_51b9f0, ())

// ---------------------------------------------------------------- 513d10

struct Shape_513d10
{
    float *FUN_4f1ec0(int key);
};

void FUN_40a220(void *);
void FUN_406800(float);
void FUN_405450(int, int, int, int, int);
void FUN_40a2d0(void *);
void FUN_40a440(float);
void FUN_40a3e0(float);
void FUN_405360(int, int, int, int, int, int);

struct Prop_513d10
{
    int f0;
    int total;
    int left;
    int key;
    int texA;
    int texB;
    int modelA;
    int modelB;
    Vec3_m7c posA;
    Vec3_m7c posB;
    float rotA;
    float f3c;
    float yawA;
    float rotB;
    float f48;
    float yawB;

    void FUN_513d10(Shape_513d10 *shape);
};

void Prop_513d10::FUN_513d10(Shape_513d10 *shape)
{
    float *m = shape->FUN_4f1ec0(key);
    if (!m)
        return;
    FUN_409ef0();
    FUN_40a220(m);
    if (!((texA ^ texB) & 0xffff0000) && total)
    {
        FUN_406800(1.0f - (float)left / (float)total);
        if (texA != -1 && texB != -1)
            FUN_405450(texA, texB, 1, 0, -1);
    }
    else
    {
        FUN_406800(1.0f);
        if (texA != -1)
            FUN_405450(texA, texA, 1, 0, -1);
    }
    if (modelA != -1)
    {
        FUN_409ef0();
        FUN_40a2d0(&posA);
        FUN_40a440(yawA);
        FUN_40a3e0(rotA);
        FUN_405360(modelA, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
    if (modelB != -1)
    {
        FUN_409ef0();
        FUN_40a2d0(&posB);
        FUN_40a440(yawB);
        FUN_40a3e0(rotB);
        FUN_405360(modelB, 1, 0, 0, -1, 0);
        FUN_40a010();
    }
    FUN_40a010();
}
KEEP_METHOD(void, Prop_513d10, FUN_513d10, (Shape_513d10 *))
