// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, eleventh file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct SpriteB_465160
{
    ~SpriteB_465160();
    void FUN_465250();
    int f0;
    int f4;
    int handle;
    char pad[0xa0 - 0xc];
};

struct HolderB_51bc30
{
    int f0;
    SpriteB_465160 sprite;

    bool FUN_51bc30();
};

struct Scr_5c9f3c : Task_48f480
{
    char pad34[8];
    SpriteB_465160 s3c;
    SpriteB_465160 sdc;
    SpriteB_465160 s17c;
    SpriteB_465160 s21c;
    SpriteB_465160 s2bc;
    HolderB_51bc30 holder;

    virtual ~Scr_5c9f3c();
};

Scr_5c9f3c::~Scr_5c9f3c()
{
    holder.FUN_51bc30();
    s3c.FUN_465250();
    if (s21c.handle != -1)
        s21c.FUN_465250();
}
