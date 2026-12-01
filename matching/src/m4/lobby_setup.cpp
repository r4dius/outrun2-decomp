#include "matching.h"
#include <string.h>
// Network lobby screens: setup of the title icon, the course wheel and the
// player name text.

const char *FUN_465eb0(int id);

struct Sprite_4c8140
{
    char pad0[0xa0];

    void FUN_465250();
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465970();
};

struct Style_4c8140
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

struct Wheel_4c8140
{
    char pad0[0x1b];
    char f1b;

    void FUN_48d970(void *items, int a, int b, int c, int d, int e, Style_4c8140 *st, int f);
    void FUN_48e260(float x, float y);
    void FUN_48e280(float x, float y);
    void FUN_48e250(float w);
    void FUN_48e2a0(int n);
    void FUN_48db30(const char *s);
};

struct Text_4c8140
{
    virtual void v0();
    virtual void v1();

    void FUN_48f2d0(Style_4c8140 *st);
    void FUN_48e530(float x, float y);
    void FUN_48ef40(int v);
};
void FUN_48ee80(Text_4c8140 *t, const char *fmt, ...);

struct Names_4c8140
{
    void FUN_48f930();
    char FUN_48fea0(const char *name);
    void FUN_48f940();
};

extern Names_4c8140 g_659930;
extern int g_659940;
extern char g_84b3a0[];
extern char g_68dc4c[];
extern char g_68e33c[];
extern const char g_65a7b8[];
extern unsigned char g_68f370;
extern const float g_5b4394;
extern const float g_5c1c70;

void FUN_4ee930();
signed char FUN_48b1e0();
void FUN_48b1d0(unsigned char v);

struct Lobby_4c8140
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();

    char pad4[0x34];
    Sprite_4c8140 icon;
    char padd8[0x49c];
    Wheel_4c8140 wheel;
    char pad590[0x45c];
    Sprite_4c8140 arrow;
    char pada8c[0xff8];
    Text_4c8140 text;

    void FUN_4ee2e0();
    void FUN_4c8140();
};

struct Lobby_4c70f0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();

    char pad4[0x34];
    Sprite_4c8140 icon;
    char padd8[0x49c];
    Wheel_4c8140 wheel;
    char pad590[0x45c];
    Sprite_4c8140 arrow;
    char pada8c[0xffc];
    Text_4c8140 text;

    void FUN_4ee2e0();
    void FUN_4c70f0();
};

void Lobby_4c70f0::FUN_4c70f0()
{
    Style_4c8140 st;
    g_659940 = 0;
    g_659930.FUN_48f930();
    if (strlen(g_84b3a0) && !g_659930.FUN_48fea0(g_84b3a0))
        memset(g_84b3a0, 0, 17);
    g_659930.FUN_48f940();
    icon.FUN_465250();
    icon.FUN_465860(0x440001, 0x52, 0x74, 1, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon.FUN_465970();
    st.FUN_48d570();
    memset(st.text, 0, sizeof(st.text));
    st.f42c = g_5b4394;
    st.f400 = 9;
    st.f404 = 0xd;
    st.f420 = -1;
    st.f430 = g_5c1c70;
    wheel.FUN_48d970(g_68dc4c, 0, 2, 1, 0, 0x60, &st, 1);
    wheel.f1b = 0;
    wheel.FUN_48e260(-195.0f, 135.0f);
    wheel.FUN_48e280(-50.0f, -8.0f);
    wheel.FUN_48e250(129.0f);
    wheel.FUN_48e2a0(2);
    wheel.f1b = 1;
    for (int i = 0x2a; i <= 0x2e; i++)
    {
        if (i != 0x2b)
            wheel.FUN_48db30(FUN_465eb0(i));
    }
    arrow.FUN_465860(0x440064, 0, 0x2d, 1, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    arrow.FUN_4653c0(0.0f, 135.0f, 0.0f, 0);
    arrow.FUN_465970();
    text.v1();
    st.f420 = 0xff3f474a;
    text.FUN_48f2d0(&st);
    text.FUN_48e530(70.0f, 96.0f);
    text.FUN_48ef40(2);
    FUN_48ee80(&text, g_65a7b8);
    FUN_4ee2e0();
    v9();
    FUN_4ee930();
    if (FUN_48b1e0() == -1 || FUN_48b1e0() >= 0x43)
        FUN_48b1d0(g_68f370);
}
KEEP_METHOD(void, Lobby_4c70f0, FUN_4c70f0, ())

void Lobby_4c8140::FUN_4c8140()
{
    Style_4c8140 st;
    g_659940 = 0;
    icon.FUN_465250();
    icon.FUN_465860(0x440001, 0x52, 0x74, 1, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon.FUN_465970();
    st.FUN_48d570();
    memset(st.text, 0, sizeof(st.text));
    st.f42c = g_5b4394;
    st.f400 = 9;
    st.f404 = 0xd;
    st.f420 = -1;
    st.f430 = g_5c1c70;
    wheel.FUN_48d970(g_68e33c, 0, 2, 1, 0, 0x60, &st, 1);
    wheel.f1b = 0;
    wheel.FUN_48e260(-195.0f, 135.0f);
    wheel.FUN_48e280(-50.0f, -8.0f);
    wheel.FUN_48e250(129.0f);
    wheel.FUN_48e2a0(3);
    wheel.f1b = 1;
    for (int i = 0x2a; i <= 0x2e; i++)
    {
        if (i == 0x2b || i == 0x2c)
            wheel.FUN_48db30(FUN_465eb0(i));
    }
    arrow.FUN_465860(0x440064, 0, 0x2d, 1, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    arrow.FUN_4653c0(0.0f, 135.0f, 0.0f, 0);
    arrow.FUN_465970();
    text.v1();
    st.f420 = 0xff3f474a;
    text.FUN_48f2d0(&st);
    text.FUN_48e530(70.0f, 96.0f);
    text.FUN_48ef40(2);
    FUN_48ee80(&text, g_65a7b8);
    FUN_4ee2e0();
    v9();
    FUN_4ee930();
    if (FUN_48b1e0() == -1 || FUN_48b1e0() >= 0x43)
        FUN_48b1d0(g_68f370);
}
KEEP_METHOD(void, Lobby_4c8140, FUN_4c8140, ())
