// Game functions of the m7 share (seventeenth batch: options menu).
#include "matching.h"
#include <string.h>

const char *FUN_465eb0(int);

struct Game_m7q
{
    char pad[0x218];
    int f218;
};

Game_m7q *FUN_4035f0();

// ---------------------------------------------------------------- 4d7440

struct Style_4d7440
{
    char text[0x400];
    int f400;
    int f404;
    int f408;
    char pad40c[0x10];
    char f41c;
    char pad41d[3];
    unsigned int f420;
    float f424;
    float f428;
    float f42c;
    float f430;
    char pad434[4];

    void FUN_48d570();
};

struct Wheel_4d7440
{
    int sel;

    void FUN_48d970(void *, int, int, int, int, int, Style_4d7440 *, int);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Pick_4d7440
{
    char pad[0x18];

    void FUN_445fe0(int, int, int, int);
    void FUN_446100(int);
    int FUN_446420();
    void FUN_446a20();
    void FUN_4469f0();
    void FUN_446050();
    void FUN_446010();
};

struct Box_4d7440
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbe0(const char *);
};

struct Item_4d7440
{
    char pad[0x8c];

    void FUN_4edaf0(const char *, int, int, int, int);
    void FUN_4f1ce0(int);
};

extern char g_5cbf10[];
extern int g_692b30;
extern float g_692bbc;
extern float g_692bc0;
extern int g_692b2c;
extern int g_7c24b8;
extern int g_7c24bc;
extern int g_7c24c0;
extern char g_7c24c9;
extern int g_692b28;
extern int g_692c10;
extern int g_692c20;
extern int g_692c24;
extern int g_692c28;
extern float g_692be4;
extern float g_692be8;
extern const char g_6255d5[];

struct Scr_4d7440
{
    char pad0[0x34];
    Wheel_4d7440 wheel;
    char pad38[0x4ac - 0x38];
    Item_4d7440 items[4];
    Pick_4d7440 p1;
    Pick_4d7440 p2;
    Pick_4d7440 p3;
    Pick_4d7440 p4;
    char pad73c[0x9ac - 0x73c];
    int count;
    char pad9b0[0xc];
    Box_4d7440 box;

    char FUN_4d7440();
};

char Scr_4d7440::FUN_4d7440()
{
    Style_4d7440 st;
    st.FUN_48d570();
    memset(st.text, 0, sizeof(st.text));
    st.f424 = 1.0f;
    st.f428 = 1.0f;
    st.f42c = -150.0f;
    st.f400 = 9;
    st.f404 = g_692b30;
    st.f408 = 0x20;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    st.f430 = -7.0f;
    wheel.FUN_48d970(g_5cbf10, 1, 2, 1, 0, 0x60, &st, 1);
    wheel.FUN_48e260(g_692bbc, g_692bc0);
    wheel.FUN_48e2a0(g_692b2c);
    int i;
    for (i = 15; i <= 18; i++)
    {
        if (FUN_4035f0()->f218 == 3 && (i == 15 || i == 17))
            continue;
        wheel.FUN_48e390(i);
    }
    p1.FUN_445fe0(3, 5, 0, g_692b30);
    p2.FUN_445fe0(6, 7, 0, g_692b30);
    p3.FUN_445fe0(8, 0xc, 0, g_692b30);
    p4.FUN_445fe0(0x12, 0x13, 0, g_692b30);
    if (FUN_4035f0()->f218 == 2)
        p1.FUN_446100(g_7c24b8);
    p2.FUN_446100(g_7c24bc);
    p3.FUN_446100(g_7c24c0);
    p4.FUN_446100(g_7c24c9);
    box.FUN_48d0c0(g_6255d5, g_6255d5, 2, (float)g_692c20, (float)g_692c10, (float)g_692c24, (float)g_692c28,
                   g_692b28, 0);
    box.FUN_48cbe0(FUN_465eb0(0x296));
    count++;
    for (i = 0; i < 4; i++)
    {
        items[i].FUN_4edaf0(FUN_465eb0(0), (int)g_692be4, (int)((float)i * 16.0f + (float)(int)g_692be8), 0x83,
                            0xff3f474a);
        items[i].FUN_4f1ce0(g_692b30);
    }
    return 1;
}
KEEP_METHOD(char, Scr_4d7440, FUN_4d7440, ())

// ---------------------------------------------------------------- 4d89b0

int FUN_4536f0(int);
void FUN_42efa0(int);
void FUN_42e020(int, float, int);
void FUN_42fc90(float);

struct Scr_4d89b0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);

    char pad4[0x30];
    Wheel_4d7440 wheel;
    char pad38[0x7fc - 0x38];
    Pick_4d7440 vol;
    char pad814[0x8bc - 0x814];
    Pick_4d7440 music;
    char pad8d4[0x97c - 0x8d4];
    Pick_4d7440 pick;
    char pad994[0x9ac - 0x994];
    int count;
    int f9b0;
    int f9b4;

    void FUN_4d7ab0();
    int FUN_4d89b0();
};

int Scr_4d89b0::FUN_4d89b0()
{
    switch (poll(0))
    {
    case 0:
        if (FUN_4536f0(1))
        {
            count++;
            f9b0 = 2;
        }
        return 0;
    case 1:
        FUN_42efa0((int)(((float)vol.FUN_446420() * 0.1f) * 128.0f));
        FUN_4d7ab0();
        count++;
        f9b4 = 0;
        f9b0 = 1;
        return 0;
    case 2:
        FUN_42efa0((int)(((float)vol.FUN_446420() * 0.1f) * 128.0f));
        wheel.FUN_48dc10(1);
        if (wheel.sel == 1)
            FUN_42e020(0, 1.0f, 1);
        return 0;
    case 4:
        FUN_42efa0((int)(((float)vol.FUN_446420() * 0.1f) * 128.0f));
        wheel.FUN_48dc60(1);
        if (wheel.sel == 1)
            FUN_42e020(0, 1.0f, 1);
        return 0;
    case 3:
        switch (wheel.sel)
        {
        case 0:
            vol.FUN_446a20();
            FUN_42efa0((int)(((float)vol.FUN_446420() * 0.1f) * 128.0f));
            return 0;
        case 1:
            music.FUN_446a20();
            FUN_42fc90((float)music.FUN_446420() * 0.1f);
            FUN_42efa0((int)(((float)music.FUN_446420() * 0.1f) * 128.0f));
            return 0;
        case 2:
            pick.FUN_446050();
            return 0;
        }
        return 0;
    case 5:
        switch (wheel.sel)
        {
        case 0:
            vol.FUN_4469f0();
            FUN_42efa0((int)(((float)vol.FUN_446420() * 0.1f) * 128.0f));
            return 0;
        case 1:
            music.FUN_4469f0();
            FUN_42fc90((float)music.FUN_446420() * 0.1f);
            FUN_42efa0((int)(((float)music.FUN_446420() * 0.1f) * 128.0f));
            return 0;
        case 2:
            pick.FUN_446010();
            return 0;
        }
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d89b0, FUN_4d89b0, ())
