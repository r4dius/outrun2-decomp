// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Game functions, m3 share (built with exception handling).
#include "matching.h"

struct Base_m3gs
{
    virtual ~Base_m3gs();
    char pad4[0x30];
};

struct Sprite_m3gs
{
    ~Sprite_m3gs();
    void FUN_465250();
    char pad[0xa0];
};

struct Menu_m3gs : Base_m3gs
{
    Sprite_m3gs items[7];
    Sprite_m3gs a;
    Sprite_m3gs b;
    Sprite_m3gs c;

    void FUN_4e8a30();
    virtual ~Menu_m3gs();
};

Menu_m3gs::~Menu_m3gs()
{
    FUN_4e8a30();
}

struct Base2_m3gs
{
    virtual ~Base2_m3gs();
    char pad4[0x38];
};

struct Elem_48e630
{
    virtual ~Elem_48e630();
    char pad[0x48c - 4];
};

struct Shop_m3gs : Base2_m3gs
{
    Sprite_m3gs s3c;
    Sprite_m3gs sdc;
    Sprite_m3gs s17c;
    Sprite_m3gs s21c;
    Sprite_m3gs a2bc[5];
    Sprite_m3gs a5dc[5];
    Sprite_m3gs a8fc[5];
    Sprite_m3gs ac1c[40];
    Sprite_m3gs a251c[40];
    Sprite_m3gs s3e1c;
    Sprite_m3gs s3ebc;
    Sprite_m3gs s3f5c;
    Elem_48e630 e3ffc;

    void FUN_4e9bb0();
    virtual ~Shop_m3gs();
};

Shop_m3gs::~Shop_m3gs()
{
    FUN_4e9bb0();
}

struct Shop2_m3gs : Base2_m3gs
{
    Sprite_m3gs s3c;
    Sprite_m3gs sdc;
    Sprite_m3gs s17c;
    Sprite_m3gs s21c;
    Sprite_m3gs a2bc[4];
    Sprite_m3gs a53c[4];
    Sprite_m3gs a7bc[4];
    Sprite_m3gs aa3c[15];
    Sprite_m3gs a139c[15];
    Sprite_m3gs s1cfc;
    Sprite_m3gs s1d9c;
    Sprite_m3gs s1e3c;
    Sprite_m3gs s1edc;
    Elem_48e630 e1f7c;

    void FUN_4eaeb0();
    virtual ~Shop2_m3gs();
};

Shop2_m3gs::~Shop2_m3gs()
{
    FUN_4eaeb0();
}

struct Part_m3gs
{
    ~Part_m3gs();
    int f0;
};

struct Elem_m3gs
{
    virtual ~Elem_m3gs();
    char pad[0x48c - 4];
};

struct Emp_m3gs
{
    ~Emp_m3gs();
    void FUN_48c450();
    char pad[0x8c];
};

struct List_m3gs
{
    ~List_m3gs();
    char pad[0x3c];
};

struct Part2_m3gs
{
    ~Part2_m3gs();
    int f0;
};

struct Scr1_m3gs : Base_m3gs
{
    Sprite_m3gs s34;
    Sprite_m3gs ad4[4];
    Sprite_m3gs s354;
    Elem_m3gs e3f4;
    Part_m3gs p880;

    virtual ~Scr1_m3gs();
};

Scr1_m3gs::~Scr1_m3gs()
{
}

struct Scr2_m3gs : Base_m3gs
{
    List_m3gs l34;
    Sprite_m3gs s70;
    Elem_m3gs e110;
    char pad59c[0x68c - 0x59c];
    Emp_m3gs a68c[12];
    char padd1c[4];
    Part_m3gs pd20;
    char padd24[0x1fe4 - 0xd24];
    Part2_m3gs p1fe4;

    virtual ~Scr2_m3gs();
};

Scr2_m3gs::~Scr2_m3gs()
{
}

struct Mover_m3gs
{
    ~Mover_m3gs();
    char pad[0x3c];
};

struct Card3320_m3gs
{
    ~Card3320_m3gs();
    char pad[0x9e4];
};

struct Card43b0_m3gs
{
    ~Card43b0_m3gs();
    char pad[0x9e4];
};

struct Scr3_m3gs : Base_m3gs
{
    char pad34[0x40 - 0x34];
    Mover_m3gs m40[3];
    Mover_m3gs mf4;
    Part_m3gs p130;
    char pad134[0x13e0 - 0x134];
    Card3320_m3gs cards[3];
    char pad318c[0x3194 - 0x318c];
    Part_m3gs p3194;
    char pad3198[0x4444 - 0x3198];
    List_m3gs l4444;

    virtual ~Scr3_m3gs();
};

Scr3_m3gs::~Scr3_m3gs()
{
}

struct Scr4_m3gs : Base_m3gs
{
    char pad34[0x40 - 0x34];
    Mover_m3gs m40[3];
    Mover_m3gs mf4;
    Part_m3gs p130;
    char pad134[0x13e0 - 0x134];
    Card43b0_m3gs cards[3];
    char pad318c[0x3194 - 0x318c];
    Part_m3gs p3194;
    char pad3198[0x4454 - 0x3198];
    List_m3gs l4454;

    virtual ~Scr4_m3gs();
};

Scr4_m3gs::~Scr4_m3gs()
{
}

struct Text490_m3gs
{
    ~Text490_m3gs();
    char pad[0x4ac - 0x34];
};

void FUN_43f9e0(int);
void FUN_42f320(int);

struct Scr5_m3gs : Base_m3gs
{
    Text490_m3gs t34;
    Emp_m3gs a4ac[4];
    char pad6dc[0x740 - 0x6dc];
    Sprite_m3gs s740;
    char pad7e0[0x800 - 0x7e0];
    Sprite_m3gs s800;
    char pad8a0[0x8c0 - 0x8a0];
    Sprite_m3gs s8c0;
    char pad960[0x9bc - 0x960];
    Part_m3gs p9bc;
    char pad9c0[0x1c6c - 0x9c0];
    List_m3gs l1c6c;
    char pad1ca8[0x1cac - 0x1ca8];
    Sprite_m3gs s1cac;

    virtual ~Scr5_m3gs();
};

Scr5_m3gs::~Scr5_m3gs()
{
    FUN_43f9e0(0);
    FUN_42f320(0);
}

struct Base3_m3gs
{
    virtual ~Base3_m3gs();
    char pad4[0xa94 - 4];
};

struct Scr6_m3gs : Base3_m3gs
{
    Sprite_m3gs aa94[6];
    Sprite_m3gs ae54[6];
    Sprite_m3gs a1214[6];
    Mover_m3gs a15d4[6];
    Emp_m3gs a173c[6];
    Elem_m3gs e1a84;

    void FUN_4c87f0();
    virtual ~Scr6_m3gs();
};

Scr6_m3gs::~Scr6_m3gs()
{
    FUN_4c87f0();
}

struct Scr7_m3gs : Base3_m3gs
{
    Sprite_m3gs aa94[6];
    Sprite_m3gs ae54[6];
    Sprite_m3gs a1214[6];
    Mover_m3gs a15d4[6];
    Emp_m3gs a173c[6];
    char pad1a84[4];
    Elem_m3gs e1a88;
    Part_m3gs p1f14;

    void FUN_4c7ab0();
    virtual ~Scr7_m3gs();
};

Scr7_m3gs::~Scr7_m3gs()
{
    FUN_4c7ab0();
}

struct Big_m3gs
{
    ~Big_m3gs();
    char pad[0x225c];
};

struct Scr8_m3gs : Base_m3gs
{
    char pad34[0x1b8 - 0x34];
    Sprite_m3gs s1b8;
    Sprite_m3gs s258;
    Sprite_m3gs s2f8;
    Sprite_m3gs s398;
    Sprite_m3gs s438;
    Sprite_m3gs s4d8;
    char pad578[0x57c - 0x578];
    Elem_m3gs e57c;
    Elem_m3gs ea08;
    Elem_m3gs ee94;
    char pad1320[4];
    Big_m3gs b1324;
    Big_m3gs a3580[3];
    char pad9c94[0x9d54 - 0x9c94];
    Part_m3gs p9d54;
    char pad9d58[0xb004 - 0x9d58];
    List_m3gs lb004;
    Part_m3gs pb040;
    char padb044[0xc2f0 - 0xb044];
    Text490_m3gs tc2f0;

    void FUN_4e1ac0();
    virtual ~Scr8_m3gs();
};

Scr8_m3gs::~Scr8_m3gs()
{
    FUN_4e1ac0();
}

struct Ctl_m3gs
{
    void FUN_51bc30();
    int f0;
    Sprite_m3gs s;
};

extern char g_84b0ea;
void FUN_4c5110();

struct Scr9_m3gs : Base_m3gs
{
    Emp_m3gs e34;
    char padc0[0xc8 - 0xc0];
    Ctl_m3gs cc8;
    char pad16c[0x1e0 - 0x16c];
    Part_m3gs p1e0;
    char pad1e4[0x1490 - 0x1e4];
    Sprite_m3gs s1490;
    Sprite_m3gs s1530;
    char on;
    char pad15d1[3];
    Sprite_m3gs s15d4;

    virtual ~Scr9_m3gs();
};

Scr9_m3gs::~Scr9_m3gs()
{
    g_84b0ea = 0;
    e34.FUN_48c450();
    s1530.FUN_465250();
    cc8.FUN_51bc30();
    if (on)
        s15d4.FUN_465250();
    on = 0;
    FUN_4c5110();
}

