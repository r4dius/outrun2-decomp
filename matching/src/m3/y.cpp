// Game functions from 0x4b99e0 upwards (twenty-fifth batch).
#include "matching.h"

struct Obj_m3y_659930
{
    int FUN_56ee70();
};
extern Obj_m3y_659930 g_659930;
extern int g_659a54;

struct Game_m3y_4035f0
{
    char pad[0x208];
    bool FUN_4412f0();
    int FUN_443040();
    void FUN_440df0(int);
};
Game_m3y_4035f0 *FUN_4035f0();

struct Slot_m3y_520840
{
    void FUN_520840(int);
    char data[0x88];
};

struct Player_4f4590
{
    int f0;
    int f4;
    int state;
    char padc[0xc];
    int count;
    int f1c;
    Slot_m3y_520840 slots[4];
    char pad240[0x250 - 0x240];
    int f250;

    void FUN_4f4590();
};

void Player_4f4590::FUN_4f4590()
{
    int i;
    if (state != 0 && state != 7)
    {
        if (g_659930.FUN_56ee70() & 2)
        {
            if (FUN_4035f0()->FUN_4412f0() || FUN_4035f0()->FUN_443040() == 0x15)
                state = 2;
            else
                state = 1;
        }
        else if (g_659930.FUN_56ee70() & 4)
            state = 4;
        else if (g_659930.FUN_56ee70() & 1)
            state = 3;
        else if (g_659930.FUN_56ee70() & 8)
            state = 5;
        else if (g_659930.FUN_56ee70() & 0x10)
            state = 6;
    }
    count = 1;
    f250 = g_659a54;
    for (i = 0; i < count; i++)
        slots[i].FUN_520840(i);
}
KEEP_METHOD(void, Player_4f4590, FUN_4f4590, ())

struct Text_m3y_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cef0(int, int);
    int FUN_48ca90();
    float FUN_48caf0();
    float FUN_48cad0(float);
};
extern char g_6255d5[];
extern float g_6976bc;
extern float g_6976c0;
extern float g_6976c4;
extern float g_6976c8;
const char *FUN_465eb0(int);

struct Dialog_4df6c0
{
    char pad0[0x13];
    char b13;
    char pad14[0x3c - 0x14];
    Text_m3y_48d0c0 text;

    void FUN_4ecfb0(int, float, int, int, int);
    void FUN_4ed8a0(float);
    void FUN_4ed880(float);
    void FUN_4ed8c0(int);
    void FUN_4ed160(const char *, int);
    void FUN_4f1ce0(int);
    bool FUN_4df6c0(const char *);
};

bool Dialog_4df6c0::FUN_4df6c0(const char *msg)
{
    text.v1();
    text.FUN_48d0c0(g_6255d5, msg, 0, g_6976bc, g_6976c0, g_6976c4, g_6976c8, 10, 0);
    text.FUN_48cef0(1, 0x19);
    FUN_4ecfb0(0, (float)text.FUN_48ca90(), 1, 0, 0);
    b13 = 0;
    FUN_4ed8a0(text.FUN_48cad0(text.FUN_48caf0() + 12.0f));
    FUN_4ed880(17.0f);
    FUN_4ed8c0(0xb);
    FUN_4ed160(FUN_465eb0(0x1f1), 0);
    FUN_4ed160(FUN_465eb0(0x1f2), 0);
    FUN_4f1ce0(1);
    return true;
}
KEEP_METHOD(bool, Dialog_4df6c0, FUN_4df6c0, (const char *))

void FUN_42d300(int, int, int, int, float, float, int, float, int);

struct Arrow_51f5b0
{
    float x;
    float y;
    char pad8[0x28 - 8];
    int width;
    int height;
    char shown;
    char active;

    void FUN_51f5b0();
};

void Arrow_51f5b0::FUN_51f5b0()
{
    int color;
    if (!shown)
        return;
    color = 0xff8b9091;
    if (active)
        color = 0xffffce0a;
    FUN_42d300(0, 0x30048, (int)x, (int)y, 14.0f, 15.0f, 0, (float)height, color);
    FUN_42d300(1, 0x30049, (int)(x + 14.0f), (int)y, (float)(width - 0x1c), 15.0f, 0, (float)height, color);
    FUN_42d300(0, 0x30047, (int)((float)(width - 0x1c) + x + 14.0f), (int)y, 14.0f, 15.0f, 0, (float)height, color);
}
KEEP_METHOD(void, Arrow_51f5b0, FUN_51f5b0, ())

struct Cfg_m3y_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
};

struct Game2_m3y_4035f0
{
    Cfg_m3y_535ef0 *FUN_535ef0();
};
Game2_m3y_4035f0 *FUN_4035f0_y();
extern char g_7d68bc;
void FUN_48ee80(char *, const char *);

struct Panel_m3y_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};

struct Menu_4d9fc0
{
    char pad0[0x334];
    char b334;
    char pad335[0x33c - 0x335];
    Panel_m3y_51c600 panel;
    char pad33d[0x26459 - 0x33d];
    signed char page;
    char pad2645a[0x271e0 - 0x2645a];
    int f271e0;
    char b271e4;
    char pad271e5[3];
    char name[0x40];

    void FUN_4d9750(int);
    void FUN_4d9230(int, int, int);
    void FUN_4d94a0();
    void FUN_4d9fc0(int);
};

// NONMATCHING: the EXE places the keep-page block after the returns.
void Menu_4d9fc0::FUN_4d9fc0(int keep)
{
    int saved;
    b271e4 = 0;
    FUN_48ee80(name, g_6255d5);
    saved = page;
    f271e0 = 0;
    panel.FUN_51c600();
    panel.FUN_51c440(1, 1);
    if (keep)
        goto keep_page;
    b334 = b334 == 0;
    page = 0;
    FUN_4d9750(1);
resume:
    if (g_7d68bc && page < 7 && page != 1 && page != 2 && page != 3)
    {
        FUN_4d9230(FUN_4035f0_y()->FUN_535ef0()->laps, 0, 5);
        return;
    }
    FUN_4d94a0();
    panel.FUN_51f280(page, (unsigned char)f271e0, 0);
    return;
keep_page:
    page = saved;
    goto resume;
}
KEEP_METHOD(void, Menu_4d9fc0, FUN_4d9fc0, (int))

struct Snd_m3y_520750
{
    char data[0x48];
};
struct Hdr_m3y_520750
{
    char data[0x18];
};
extern char *g_84dd68[];

struct Rec_m3y_84d970
{
    int f0;
    int *names;
    int f8;
    int fc;
};
extern Rec_m3y_84d970 *g_84d970;
void FUN_51b3f0(Snd_m3y_520750 *, float);
int FUN_520750(Snd_m3y_520750 *, Hdr_m3y_520750 *, char *);

struct Voice_4f2320
{
    int f0;
    int id;
    unsigned int flags;
    float fc;
    float f10;
    char pad14[4];
    int f18;
    char pad1c[4];
    int lastId;
    int nextId;
    float f28;
    float f2c;
    float f30;
    int f34;
    float f38;
    float f3c;
    float f40;
    float f44;
    float f48;
    float f4c;
    float f50;
    char pad54[4];
    Snd_m3y_520750 snd;
    int name;

    void FUN_4f2280(int);
    void FUN_4f2320(int, float, float);
};

// NONMATCHING: the EXE schedules the name lookup before the volume stores.
void Voice_4f2320::FUN_4f2320(int sound, float volume, float pitch)
{
    char *bank;
    if (1.0f > pitch)
    {
        FUN_4f2280(sound);
        return;
    }
    lastId = id;
    nextId = sound;
    FUN_51b3f0(&snd, fc);
    bank = g_84dd68[sound >> 16];
    FUN_520750(&snd, (Hdr_m3y_520750 *)(bank + (sound & 0x7fff) * 0x18), bank);
    id = sound;
    fc = volume;
    f10 = volume;
    f30 = volume;
    name = g_84d970[(unsigned int)sound >> 16].names[sound & 0xffff];
    f28 = 0.0f;
    f2c = 0.0f;
    flags = (flags & ~0x2d) | 0x10;
    f38 = pitch;
    f34 = f18;
    f3c = 0.0f;
    f40 = 0.0f;
    f44 = 0.0f;
    f48 = 0.0f;
    f4c = 0.0f;
    f50 = 0.0f;
}
KEEP_METHOD(void, Voice_4f2320, FUN_4f2320, (int, float, float))

struct Anim_m3y_51be30
{
    void FUN_51be30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct Sprite_m3y_4659f0
{
    void FUN_4659f0();
    int FUN_4652e0();
    char data[0xa0];
};
void FUN_48b170(unsigned char);

struct Screen_4dd4a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x30];
    Anim_m3y_51be30 anim;
    char pad35[0xe8 - 0x35];
    unsigned char choice;
    char pade9[0x14c - 0xe9];
    Sprite_m3y_4659f0 sprite;
    char b1ec;
    char b1ed;

    void FUN_4dd300();
    int FUN_4dd4a0();
};

int Screen_4dd4a0::FUN_4dd4a0()
{
    sprite.FUN_4659f0();
    if (!sprite.FUN_4652e0())
        return 0;
    if (b1ed)
    {
        if (b1ec)
        {
            FUN_4035f0()->FUN_440df0(0);
            return 1;
        }
        return 2;
    }
    anim.FUN_51be30();
    switch (v5(1))
    {
    case 0:
        b1ed = 1;
        b1ec = 1;
        FUN_48b170(choice);
        FUN_4dd300();
        return 0;
    case 1:
        b1ed = 1;
        b1ec = 0;
        FUN_4dd300();
        return 0;
    case 3:
        anim.FUN_51bba0();
        return 0;
    case 5:
        anim.FUN_51bb10();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4dd4a0, FUN_4dd4a0, ())
