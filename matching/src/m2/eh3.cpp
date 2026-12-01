// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Sprite constructor and the screen constructors built around it (exception handling).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Vec3_465160
{
    float x, y, z;
};

struct Sprite_465160
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    char pad2c[0x40 - 0x2c];
    Vec3_465160 pos;
    Vec3_465160 pos0;
    char pad58[0x64 - 0x58];
    Vec3_465160 scale;
    Vec3_465160 scale0;
    char pad7c[0x88 - 0x7c];
    int f88;
    int f8c;
    int f90;
    int f94;
    int f98;
    int f9c;

    Sprite_465160();
    ~Sprite_465160();
};

struct Elem2_48e630
{
    Elem2_48e630();
    virtual ~Elem2_48e630();

    char pad[0x48c - 4];
};

struct Ctor_4c5550 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;

    __declspec(dllexport) Ctor_4c5550();
    virtual ~Ctor_4c5550();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4c5550::Ctor_4c5550()
{
    f8 = 1;
}

struct Ctor_4c5980 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;

    __declspec(dllexport) Ctor_4c5980();
    virtual ~Ctor_4c5980();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4c5980::Ctor_4c5980()
{
    f8 = 2;
}

struct Ctor_4c5cd0 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;

    __declspec(dllexport) Ctor_4c5cd0();
    virtual ~Ctor_4c5cd0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4c5cd0::Ctor_4c5cd0()
{
    f8 = 6;
}

struct Ctor_4c5ef0 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;

    __declspec(dllexport) Ctor_4c5ef0();
    virtual ~Ctor_4c5ef0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4c5ef0::Ctor_4c5ef0()
{
    f8 = 7;
}

struct Ctor_4dc080 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;

    __declspec(dllexport) Ctor_4dc080();
    virtual ~Ctor_4dc080();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4dc080::Ctor_4dc080()
{
    f8 = 0xe;
}

struct Ctor_4c60b0 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;
    char padd8[0x14c - 0xd8];
    Sprite_465160 sprite2;

    __declspec(dllexport) Ctor_4c60b0();
    virtual ~Ctor_4c60b0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4c60b0::Ctor_4c60b0()
{
    f8 = 8;
}

struct Ctor_4d9010 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;
    char padd8[0x14d - 0xd8];
    char b14d;
    char pad14e[0x158 - 0x14e];
    Elem2_48e630 item;

    __declspec(dllexport) Ctor_4d9010();
    virtual ~Ctor_4d9010();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4d9010::Ctor_4d9010()
{
    f8 = 0x31;
    b14d = 0;
}

struct Ctor_4de9d0 : Task_48f480
{
    Sprite_465160 sprite;
    Sprite_465160 sprite2;
    char b174;

    __declspec(dllexport) Ctor_4de9d0();
    virtual ~Ctor_4de9d0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4de9d0::Ctor_4de9d0()
{
    f8 = 0x14;
    b174 = 0;
}

struct Ctor_4dd410 : Task_48f480
{
    int f34;
    Sprite_465160 sprite;
    char padd8[0x14c - 0xd8];
    Sprite_465160 sprite2;
    char b1ec;
    char b1ed;

    __declspec(dllexport) Ctor_4dd410();
    virtual ~Ctor_4dd410();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_4dd410::Ctor_4dd410()
{
    f8 = 0x10;
    b1ed = 0;
    b1ec = 0;
}

struct Group_48dad0
{
    char pad[0x10];
    Sprite_465160 a;
    Sprite_465160 b;
    Elem2_48e630 item;

    __declspec(dllexport) Group_48dad0();
};

Group_48dad0::Group_48dad0()
{
}

struct Part_51f560
{
    Part_51f560();
    ~Part_51f560();

    char pad[0x34];
};

struct Part_570ac0
{
    Part_570ac0();
    ~Part_570ac0();

    char pad[4];
};

struct Group_4ed100
{
    char pad[0x14];
    Sprite_465160 sprite;
    Part_51f560 part;
    Part_570ac0 part2;

    __declspec(dllexport) Group_4ed100();
};

Group_4ed100::Group_4ed100()
{
}

struct StateM2_4ed950
{
    StateM2_4ed950();
    ~StateM2_4ed950();

    char data[0x3c];
};

struct Member_48c490
{
    Member_48c490();
    ~Member_48c490();

    char data[4];
};

struct Ctor_442a60 : Task_48f480
{
    StateM2_4ed950 state;
    Member_48c490 member;

    __declspec(dllexport) Ctor_442a60();
    virtual ~Ctor_442a60();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Ctor_442a60::Ctor_442a60()
{
}

struct Item_49a650
{
    ~Item_49a650();

    char data[0x8c];
};

struct Scr_4435a0 : Task_48f480
{
    char pad34[0x1a8 - 0x34];
    StateM2_4ed950 state;
    Member_48c490 member;
    char pad1e8[0x1494 - 0x1e8];
    Item_49a650 items[4];
    char pad16c4[0x174c - 0x16c4];
    Elem2_48e630 elems[4];

    virtual ~Scr_4435a0();
};

// NONMATCHING: 3052 keeps the vptr store in the empty destructor
Scr_4435a0::~Scr_4435a0()
{
}
