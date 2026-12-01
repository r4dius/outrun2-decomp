// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, sixth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Sprite6_465160
{
    ~Sprite6_465160();
    char data[0xa0];
};

struct Elem6_48e630
{
    virtual ~Elem6_48e630();
    char pad[0x48c - 4];
};

struct Board6_4cae00
{
    ~Board6_4cae00();
    int f0;
};

struct Member6_48c490
{
    ~Member6_48c490();
    int f0;
};

struct Scr_5cd81c : Task_48f480
{
    char pad34[0x10];
    Board6_4cae00 board;
    char pad48[0x26eec - 0x48];
    Sprite6_465160 s1;
    char pad[0x27000 - 0x26eec - 0xa0];
    Sprite6_465160 s2;
    Sprite6_465160 s3;
    char pad27140[4];
    Elem6_48e630 e;

    virtual ~Scr_5cd81c();
};

Scr_5cd81c::~Scr_5cd81c()
{
}

struct Scr_5cdef0 : Task_48f480
{
    Member6_48c490 m;
    char pad38[0x12e4 - 0x38];
    char b12e4;
    char pad12e5[7];
    Sprite6_465160 a[8];
    Sprite6_465160 b[8];

    virtual ~Scr_5cdef0();
};

Scr_5cdef0::~Scr_5cdef0()
{
    b12e4 = 0;
}
