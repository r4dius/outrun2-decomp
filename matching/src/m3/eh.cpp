// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screens and nodes from 0x4b99e0 upwards (built with exception handling).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct B_48d650
{
    B_48d650();
    virtual ~B_48d650();
    int f4;
    int f8;
};

struct Member_48c490
{
    Member_48c490();
    ~Member_48c490();
    int f0;
};

struct Sprite_m3_465160
{
    ~Sprite_m3_465160();
    int f0;
};

struct State_m3_4ed950
{
    State_m3_4ed950();
    ~State_m3_4ed950();
    int f0;
};

struct Scr_5cd84c : Task_48f480
{
    int f34;
    Member_48c490 m;

    __declspec(dllexport) Scr_5cd84c();
    virtual ~Scr_5cd84c();
};

Scr_5cd84c::Scr_5cd84c()
{
    f8 = 0xf;
}

Scr_5cd84c::~Scr_5cd84c()
{
}

struct Scr_5cd834 : Task_48f480
{
    char b34;
    Sprite_m3_465160 sprite;

    virtual ~Scr_5cd834();
};

Scr_5cd834::~Scr_5cd834()
{
    b34 = 0;
}

struct Scr_5cda30 : Task_48f480
{
    int f34;
    Member_48c490 m;
    char pad[0x12e8 - 0x3c];
    char b12e8;

    __declspec(dllexport) Scr_5cda30();
    virtual ~Scr_5cda30();
};

Scr_5cda30::Scr_5cda30()
{
    f8 = 0x3d;
    b12e8 = 0;
}

Scr_5cda30::~Scr_5cda30()
{
}

struct Scr_5cec34 : B_48d650
{
    char pad[0x1c10 - 0xc];
    State_m3_4ed950 state;

    __declspec(dllexport) Scr_5cec34();
    virtual ~Scr_5cec34();
};

Scr_5cec34::Scr_5cec34()
{
    f8 = 0x41;
}

Scr_5cec34::~Scr_5cec34()
{
}

struct Scr_5ce094 : Task_48f480
{
    int f34;
    int f38;
    State_m3_4ed950 state;
    char pad[0x7c - 0x40];
    Member_48c490 m;

    __declspec(dllexport) Scr_5ce094();
};

Scr_5ce094::Scr_5ce094()
{
    f8 = 0x22;
}

struct Elem_48e630
{
    virtual ~Elem_48e630();
    char pad[0x48c - 4];
};

struct Scr_5ce07c : Task_48f480
{
    int f34;
    Elem_48e630 items[30];

    virtual ~Scr_5ce07c();
};

Scr_5ce07c::~Scr_5ce07c()
{
}

struct Empty_49a650
{
    ~Empty_49a650();
};

struct Part_51f570
{
    ~Part_51f570();
    int f0;
};

struct Node_m3_4ed020
{
    char pad[0x14];
    Sprite_m3_465160 sprite;
    char pad18[0xb4 - 0x18];
    Part_51f570 part;
    char padb8[0xe8 - 0xb8];
    Empty_49a650 tail;

    __declspec(dllexport) ~Node_m3_4ed020();
};

Node_m3_4ed020::~Node_m3_4ed020()
{
}

struct Scr_5ccc54 : Task_48f480
{
    int f34;
    Sprite_m3_465160 sprite;
    char pad[0x158 - 0x3c];
    Elem_48e630 item;

    virtual ~Scr_5ccc54();
};

Scr_5ccc54::~Scr_5ccc54()
{
}

struct Scr_5cd8d4 : Task_48f480
{
    int f34;
    Sprite_m3_465160 sprite;
    char pad[0x14c - 0x3c];
    Sprite_m3_465160 sprite2;

    virtual ~Scr_5cd8d4();
};

Scr_5cd8d4::~Scr_5cd8d4()
{
}

struct Scr_5cda6c : Task_48f480
{
    Sprite_m3_465160 sprite;
    char pad[0xd4 - 0x38];
    Sprite_m3_465160 sprite2;

    virtual ~Scr_5cda6c();
};

Scr_5cda6c::~Scr_5cda6c()
{
}

struct Member_48e310
{
    Member_48e310();
    ~Member_48e310();
    int f0;
};

struct Scr_5cddb4 : Task_48f480
{
    Member_48c490 m;
    char pad[0x12ec - 0x38];
    Member_48e310 m2;

    __declspec(dllexport) Scr_5cddb4();
    virtual ~Scr_5cddb4();
};

Scr_5cddb4::Scr_5cddb4()
{
    f8 = 0x29;
}

Scr_5cddb4::~Scr_5cddb4()
{
}

struct C_m3_5ea328
{
    __declspec(dllexport) C_m3_5ea328();
    virtual ~C_m3_5ea328();
    int f4;
    int f8;
};

C_m3_5ea328::C_m3_5ea328()
{
    f8 = 0;
}

struct Sprite160_m3
{
    Sprite160_m3();
    ~Sprite160_m3();
    char data[0xa0];
};

struct Scr_5e5d64 : C_m3_5ea328
{
    char pad[0x1208 - 0xc];
    Sprite160_m3 sprites[10];

    __declspec(dllexport) Scr_5e5d64();
    virtual ~Scr_5e5d64();
    void FUN_50bf30();
};

Scr_5e5d64::Scr_5e5d64()
{
    f8 = 0x10;
    FUN_50bf30();
}

Scr_5e5d64::~Scr_5e5d64()
{
}

struct Holder_m3_51bc30
{
    int f0;
    Sprite_m3_465160 sprite;

    bool FUN_51bc30();
};

struct Scr_5c966c : Task_48f480
{
    Holder_m3_51bc30 holder;

    virtual ~Scr_5c966c();
};

Scr_5c966c::~Scr_5c966c()
{
    holder.FUN_51bc30();
}

struct Scr_5c96c0 : Task_48f480
{
    Holder_m3_51bc30 holder;

    virtual ~Scr_5c96c0();
};

Scr_5c96c0::~Scr_5c96c0()
{
    holder.FUN_51bc30();
}

struct Scr_5c9744 : Task_48f480
{
    Holder_m3_51bc30 holder;

    virtual ~Scr_5c9744();
};

Scr_5c9744::~Scr_5c9744()
{
    holder.FUN_51bc30();
}

struct Elem2_48e630
{
    Elem2_48e630();
    virtual ~Elem2_48e630();
    char pad[0x48c - 4];
};

struct Scr2_5ce07c : Task_48f480
{
    int f34;
    Elem2_48e630 items[30];

    __declspec(dllexport) Scr2_5ce07c();
};

Scr2_5ce07c::Scr2_5ce07c()
{
    f8 = 0x1c;
}

struct Cell_4f15f0
{
    ~Cell_4f15f0();
    char data[0x20];
};

struct Grid_4f1650
{
    Cell_4f15f0 cells[0x20];
    Grid_4f1650 *next;

    __declspec(dllexport) ~Grid_4f1650();
};

Grid_4f1650::~Grid_4f1650()
{
    delete next;
}

struct Cell_4f1620
{
    ~Cell_4f1620();
    char data[0x20];
};

struct Grid_4f16c0
{
    Cell_4f1620 cells[0x14];
    Grid_4f16c0 *next;

    __declspec(dllexport) ~Grid_4f16c0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Grid_4f16c0::~Grid_4f16c0()
{
    delete next;
}

struct Scr_5c95cc : Task_48f480
{
    Holder_m3_51bc30 holder;
    char pad[0x14c - 0x3c];
    char b14c;

    virtual ~Scr_5c95cc();
};

Scr_5c95cc::~Scr_5c95cc()
{
    holder.FUN_51bc30();
    b14c = 0;
}

struct Scr_5cdf3c : Task_48f480
{
    int f34;
    Elem_48e630 items[0x42];
    Elem_48e630 last;

    virtual ~Scr_5cdf3c();
};

struct Scr2_5cdf3c : Task_48f480
{
    int f34;
    Elem2_48e630 items[0x42];
    Elem2_48e630 last;

    __declspec(dllexport) Scr2_5cdf3c();
};

Scr2_5cdf3c::Scr2_5cdf3c()
{
    f8 = 0x1b;
}

Scr_5cdf3c::~Scr_5cdf3c()
{
}

struct Scr_5c97a8 : Task_48f480
{
    Holder_m3_51bc30 holder;
    char pad[0x14c - 0x3c];
    Sprite_m3_465160 sprite;

    virtual ~Scr_5c97a8();
};

Scr_5c97a8::~Scr_5c97a8()
{
    holder.FUN_51bc30();
}
