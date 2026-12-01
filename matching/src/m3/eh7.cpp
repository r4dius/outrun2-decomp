// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, seventh file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Sprite7_465160
{
    ~Sprite7_465160();
    char data[0xa0];
};

struct Elem7_48e630
{
    virtual ~Elem7_48e630();
    char pad[0x48c - 4];
};

struct Board7_4cae00
{
    ~Board7_4cae00();
    int f0;
};

struct Scr_5ca3b0 : Task_48f480
{
    char pad34[8];
    Sprite7_465160 s3c;
    char paddc[0x150 - 0xdc];
    Sprite7_465160 s150;
    Sprite7_465160 s1f0;
    char pad290[8];
    Board7_4cae00 board;
    char pad29c[0x27144 - 0x29c];
    Elem7_48e630 e1;
    Elem7_48e630 e2;

    virtual ~Scr_5ca3b0();
};

Scr_5ca3b0::~Scr_5ca3b0()
{
}
