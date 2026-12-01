// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screen and panel constructors and destructors (built with exception handling).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Base_5c1888
{
    virtual ~Base_5c1888();

    char data[0x40];
};

struct Sprite_465160
{
    char data[0xa0];

    ~Sprite_465160();
};

struct Elem2_48e630
{
    Elem2_48e630();
    virtual ~Elem2_48e630();

    char data[0x488];
};

struct Member_48e310
{
    Member_48e310();
    ~Member_48e310();
    void FUN_48e440();

    char data[0x478];
};

struct StateM2_4ed950
{
    StateM2_4ed950();
    ~StateM2_4ed950();

    char data[0x3c];
};

struct Item_49a650
{
    ~Item_49a650();

    char data[0x8c];
};

struct Panel4_48c490 : Task_48f480
{
    char pad34[0x48 - 0x34];
    Elem2_48e630 e48;
    Elem2_48e630 e4d4;
    Elem2_48e630 e960;
    Elem2_48e630 edec;
    char pad1278[0x12a5 - 0x1278];
    char b12a5;
    char pad12a6[2];

    __declspec(dllexport) Panel4_48c490();
    __declspec(dllexport) virtual ~Panel4_48c490();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Panel4_48c490::Panel4_48c490()
{
    b12a5 = 0;
    f8 = 0x2d;
}

Panel4_48c490::~Panel4_48c490()
{
}

struct Screen_4926f0 : Task_48f480
{
    StateM2_4ed950 state;
    Panel4_48c490 panel;

    __declspec(dllexport) Screen_4926f0();
    __declspec(dllexport) virtual ~Screen_4926f0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Screen_4926f0::Screen_4926f0()
{
    f8 = 0x2e;
}

Screen_4926f0::~Screen_4926f0()
{
}

struct Input_4690a0 : Base_5c1888
{
    char pad44[0x4c - 0x44];
    Sprite_465160 s4c;
    char padec[4];
    Sprite_465160 slots[7];
    char pad550[4];
    Sprite_465160 s554;

    void FUN_468f20();
    __declspec(dllexport) virtual ~Input_4690a0();
};

Input_4690a0::~Input_4690a0()
{
    FUN_468f20();
}

struct Race_482de0
{
    char pad[0x5828];
    Sprite_465160 small[15];
    Sprite_465160 large[31];
    Sprite_465160 extra;

    void FUN_482cf0();
    __declspec(dllexport) ~Race_482de0();
};

Race_482de0::~Race_482de0()
{
    FUN_482cf0();
}

struct Hud_48da20
{
    char pad[0x10];
    Sprite_465160 s10;
    Sprite_465160 sb0;
    Elem2_48e630 e150;

    __declspec(dllexport) ~Hud_48da20();
};

Hud_48da20::~Hud_48da20()
{
}

struct Screen_4930d0 : Task_48f480
{
    Member_48e310 m34;
    Sprite_465160 s4ac;
    Elem2_48e630 e54c;
    char pad9d8[0xaa0 - 0x9d8];
    Item_49a650 items[10];
    char pad1018[4];
    Panel4_48c490 panel;

    __declspec(dllexport) virtual ~Screen_4930d0();
};

Screen_4930d0::~Screen_4930d0()
{
}

struct Screen_48d650 : Task_48f480
{
    char pad34[4];
    Member_48e310 m38;
    char pad4b0[0x4d0 - 0x4b0];
    int f4d0;
    Elem2_48e630 e4d4;
    Panel4_48c490 panel;

    __declspec(dllexport) Screen_48d650();
    virtual ~Screen_48d650();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Screen_48d650::Screen_48d650() : f4d0(0)
{
    f4d0 = 0;
}

struct Slots_48d8a0
{
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
};

// NONMATCHING: first pass
Screen_48d650::~Screen_48d650()
{
    m38.FUN_48e440();
    f4d0 = 0;
    ((Slots_48d8a0 *)&e4d4)->s4();
    ((Slots_48d8a0 *)&panel)->s4();
}
