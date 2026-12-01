// Sprite setup helpers: reset a sprite and load an entry from an icon table.
#include "matching.h"

struct Icon_sprite
{
    int a;
    int b;
    int c;
};

struct Sprite_465860
{
    void FUN_465860(int, int, int, int, float, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

extern Icon_sprite g_5ca008[];
extern Icon_sprite g_5ca0e0[];
extern Icon_sprite g_5ca350[];
extern Icon_sprite g_5ca648[];
extern Icon_sprite g_5cad60[];
extern Icon_sprite g_5cd6e0[];
extern Icon_sprite g_5cd7c8[];

struct Menu_4ca9b0
{
    char pad0[0x150];
    Sprite_465860 s;

    void FUN_4ca9b0(int i);
};

void Menu_4ca9b0::FUN_4ca9b0(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5ca008[i].a, g_5ca008[i].b, g_5ca008[i].c, 15, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4ca9b0, FUN_4ca9b0, (int))

struct Menu_4cc5f0
{
    char pad0[0x150];
    Sprite_465860 s;

    void FUN_4cc5f0(int i);
};

void Menu_4cc5f0::FUN_4cc5f0(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5ca0e0[i].a, g_5ca0e0[i].b, g_5ca0e0[i].c, 15, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4cc5f0, FUN_4cc5f0, (int))

struct Menu_4ce540
{
    char pad0[0x150];
    Sprite_465860 s;

    void FUN_4ce540(int i);
};

void Menu_4ce540::FUN_4ce540(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5ca350[i].a, g_5ca350[i].b, g_5ca350[i].c, 4, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4ce540, FUN_4ce540, (int))

struct Menu_4cfdb0
{
    char pad0[0x1f0];
    Sprite_465860 s;

    void FUN_4cfdb0(int i);
};

void Menu_4cfdb0::FUN_4cfdb0(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5ca648[i].a, g_5ca648[i].b, g_5ca648[i].c, 15, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4cfdb0, FUN_4cfdb0, (int))

struct Menu_4d1cf0
{
    char pad0[0x1f0];
    Sprite_465860 s;

    void FUN_4d1cf0(int i);
};

void Menu_4d1cf0::FUN_4d1cf0(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5cad60[i].a, g_5cad60[i].b, g_5cad60[i].c, 15, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4d1cf0, FUN_4d1cf0, (int))

struct Menu_4d98b0
{
    char pad0[0x150];
    Sprite_465860 s;

    void FUN_4d98b0(int i);
};

void Menu_4d98b0::FUN_4d98b0(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5cd6e0[i].a, g_5cd6e0[i].b, g_5cd6e0[i].c, 15, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4d98b0, FUN_4d98b0, (int))

struct Menu_4db3a0
{
    char pad0[0x27000];
    Sprite_465860 s;

    void FUN_4db3a0(int i);
};

void Menu_4db3a0::FUN_4db3a0(int i)
{
    s.FUN_465250();
    s.FUN_465860(g_5cd7c8[i].a, g_5cd7c8[i].b, g_5cd7c8[i].c, 15, 0.0f, 25.0f, -338.0f, 1.0f, 1.0f, 1.0f, 0);
    s.FUN_465970();
}
KEEP_METHOD(void, Menu_4db3a0, FUN_4db3a0, (int))
