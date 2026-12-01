// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screen constructors built with exception handling, outside LTCG.
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Screen_4ee5d0
{
    Screen_4ee5d0();
    virtual ~Screen_4ee5d0();
    int f4;
    int f8;
    char padc[0x56c - 0xc];
    int f56c;
    char b570;
    char pad571[0xa8c - 0x571];
};

struct Member_48c490
{
    Member_48c490();
    ~Member_48c490();
    int pad[0x12b0 / 4];
};

struct State_4ed950
{
    State_4ed950();
    ~State_4ed950();
    int pad[0x3c / 4];
};

struct Member_48e310
{
    Member_48e310();
    ~Member_48e310();
    int pad[0x47c / 4];
};

struct Scr_5c97fc : Screen_4ee5d0
{
    char ba8c;
    int fa90;
    Member_48c490 m;
    State_4ed950 state;
    Member_48e310 panel;
    char b21fc;
    char b21fd;

    __declspec(dllexport) Scr_5c97fc();
    virtual ~Scr_5c97fc();
};

Scr_5c97fc::Scr_5c97fc()
{
    ba8c = 0;
    b21fd = 0;
    f8 = 0xb;
}

struct Elem_m5_48e590
{
    Elem_m5_48e590();
    virtual ~Elem_m5_48e590();
    int pad[(0x48c - 4) / 4];
};

struct Scr_5cda88 : Task_48f480
{
    int f34;
    State_4ed950 state;
    Elem_m5_48e590 elem;
    Member_48c490 m;
    char b17b0;
    int f17b4;

    __declspec(dllexport) Scr_5cda88();
    virtual ~Scr_5cda88();
};

Scr_5cda88::Scr_5cda88()
{
    f8 = 0x16;
    b17b0 = 0;
    f17b4 = 2;
    f34 = 0;
}

struct Part_570ac0
{
    Part_570ac0();
    ~Part_570ac0();
    int pad[0x8c / 4];
};

struct Scr_5cdb60 : Task_48f480
{
    State_4ed950 state;
    Part_570ac0 a;
    Part_570ac0 b;
    int f188;
    Member_48c490 m;
    char b143c;
    int f1440;

    __declspec(dllexport) Scr_5cdb60();
    virtual ~Scr_5cdb60();
};

Scr_5cdb60::Scr_5cdb60()
{
    f8 = 0x1f;
    b143c = 0;
    f1440 = 2;
    f188 = 0;
}

struct Pair_4df820
{
    State_4ed950 state;
    Member_48c490 m;
    int pad[(0x13ec - 0x3c - 0x12b0) / 4];
};

struct Scr_5cdadc : Task_48f480
{
    State_4ed950 state;
    int f70;
    Member_48c490 m;
    Pair_4df820 pair;
    char b2710;
    int f2714;

    __declspec(dllexport) Scr_5cdadc();
    virtual ~Scr_5cdadc();
};

Scr_5cdadc::Scr_5cdadc()
{
    f8 = 0x1d;
    b2710 = 0;
    f2714 = 2;
    f70 = 0;
}

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();
    int pad[0xa0 / 4];
};

struct Elem_48e630
{
    Elem_48e630();
    virtual ~Elem_48e630();
    int pad[(0x48c - 4) / 4];
};

struct Scr_5cdf08 : Task_48f480
{
    Sprite_465160 s34;
    Sprite_465160 arr[4];
    Sprite_465160 s354;
    Elem_48e630 elem;
    Member_48c490 m;

    virtual ~Scr_5cdf08();
};

struct Part_468e40
{
    Part_468e40();
    ~Part_468e40();
    char bytes[0x71c];
};

struct Screen_4c5120 : Task_48f480
{
    Part_468e40 part;
    char b750;
    char pad751[7];

    __declspec(dllexport) Screen_4c5120();
    virtual ~Screen_4c5120();
    void FUN_4c5350();
};

Screen_4c5120::Screen_4c5120()
{
    f8 = 0;
    b750 = 0;
}

struct Scr_5cdef0 : Task_48f480
{
    Member_48c490 m;
    char b12e4;
    int f12e8;
    Sprite_465160 a[8];
    Sprite_465160 b[8];

    __declspec(dllexport) Scr_5cdef0();
    virtual ~Scr_5cdef0();
};
extern int g_84b344;

Scr_5cdef0::Scr_5cdef0()
{
    b12e4 = 0;
    f8 = 0x2a;
    g_84b344 = -1;
}

struct Part2_468e40
{
    Part2_468e40();
    ~Part2_468e40();
    int pad[0x70c / 4];
};

struct Scr_5cdb44 : Task_48f480
{
    int f34;
    State_4ed950 state;
    Part2_468e40 part;
    Member_48c490 m;
    Part_570ac0 a;
    Part_570ac0 b;
    char pad1b48[0x19];
    char b1b61;
    char b1b62;
    char b1b63;
    int f1b64;

    __declspec(dllexport) Scr_5cdb44();
    virtual ~Scr_5cdb44();
};

Scr_5cdb44::Scr_5cdb44()
{
    b1b63 = 0;
    f34 = 0;
    b1b61 = 0;
    b1b62 = 0;
    f8 = 0x1e;
    f1b64 = 2;
}

struct Row_m1_51c000
{
    Row_m1_51c000();
    ~Row_m1_51c000();
    int pad[0x3c / 4];
};

struct Page_m1_4e32a0
{
    Page_m1_4e32a0();
    ~Page_m1_4e32a0();
    int pad[0x9e4 / 4];
};

struct Scr_5cdd20 : Task_48f480
{
    int f34[3];
    Row_m1_51c000 rows[3];
    Row_m1_51c000 row;
    Member_48c490 m;
    Page_m1_4e32a0 pages[3];
    char b318c;
    int f3190;
    Member_48c490 m2;
    State_4ed950 state;

    __declspec(dllexport) Scr_5cdd20();
    virtual ~Scr_5cdd20();
};

Scr_5cdd20::Scr_5cdd20()
{
    f8 = 0x20;
    b318c = 0;
    f3190 = 2;
}

struct Page_m1_4e4330
{
    Page_m1_4e4330();
    ~Page_m1_4e4330();
    int pad[0x9e4 / 4];
};

struct Scr_5cdd84 : Task_48f480
{
    int f34[3];
    Row_m1_51c000 rows[3];
    Row_m1_51c000 row;
    Member_48c490 m;
    Page_m1_4e4330 pages[3];
    char b318c;
    int f3190;
    Member_48c490 m2;
    int f4444[4];
    State_4ed950 state;

    __declspec(dllexport) Scr_5cdd84();
    virtual ~Scr_5cdd84();
};

Scr_5cdd84::Scr_5cdd84()
{
    f8 = 0x21;
    b318c = 0;
    f3190 = 2;
}

struct Scr_5c9a28 : Screen_4ee5d0
{
    char ba8c;
    int fa90;
    Sprite_465160 a[6];
    Sprite_465160 b[6];
    Sprite_465160 c[6];
    Row_m1_51c000 rows[6];
    Part_570ac0 parts[6];
    Elem_m5_48e590 elem;

    __declspec(dllexport) Scr_5c9a28();
    virtual ~Scr_5c9a28();
    void FUN_4c87f0();
};

Scr_5c9a28::Scr_5c9a28()
{
    b570 = 0;
    ba8c = 0;
    f56c = 0;
    f8 = 0xd;
}

struct Scr_5c9920 : Screen_4ee5d0
{
    char ba8c;
    int fa90;
    Sprite_465160 a[6];
    Sprite_465160 b[6];
    Sprite_465160 c[6];
    Row_m1_51c000 rows[6];
    Part_570ac0 parts[6];
    int f1a84;
    Elem_m5_48e590 elem;
    Member_48c490 m;

    __declspec(dllexport) Scr_5c9920();
    virtual ~Scr_5c9920();
    void FUN_4c7ab0();
};

Scr_5c9920::Scr_5c9920()
{
    b570 = 0;
    ba8c = 0;
    f1a84 = 0;
    f8 = 0xc;
}

struct Elem_48e490
{
    Elem_48e490();
    ~Elem_48e490();
    int pad[0x478 / 4];
};
void FUN_43f9e0(char value);
char FUN_42f320(char v);

struct Scr_5ccbb4 : Task_48f480
{
    Elem_48e490 elem;
    Part_570ac0 parts[4];
    int pad6dc[(0x740 - 0x6dc) / 4];
    Sprite_465160 a;
    Sprite_465160 b;
    Sprite_465160 c;
    int pad960[(0x9bc - 0x960) / 4];
    Member_48c490 m;
    State_4ed950 state;
    int f1ca8;
    Sprite_465160 d;

    virtual ~Scr_5ccbb4();
};

struct Scr_5cdf20 : Task_48f480
{
    State_4ed950 state;
    Sprite_465160 s70;
    Elem_48e630 elem;
    int pad59c[(0x68c - 0x59c) / 4];
    Part_570ac0 parts[12];
    int fd1c;
    Member_48c490 m;
    int pad1fd0[(0x1fe4 - 0x1fd0) / 4];
    Part2_468e40 input;

    virtual ~Scr_5cdf20();
};

