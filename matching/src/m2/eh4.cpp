// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screen constructors (exception handling, built without /GL).
#include "matching.h"

#define AT(t, o) (*(t *)((char *)this + (o)))

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad[0xa0];
};

struct Part_570ac0
{
    Part_570ac0();
    ~Part_570ac0();

    char pad[0x8c];
};

struct Panels_4e0ab0
{
    Panels_4e0ab0();
    ~Panels_4e0ab0();

    char pad[0x225c];
};

#define MEMBER(T) struct T { T(); ~T(); int f0; };
MEMBER(List_48e590)
MEMBER(Big_51e080)
MEMBER(Panel_48e310)
MEMBER(Obj_48bf00)
MEMBER(StateM2_4ed950)
MEMBER(Input_4690a0)
MEMBER(Hud_442ac0)

struct Panel4_48c490
{
    Panel4_48c490();
    virtual ~Panel4_48c490();
};

struct Cfg_535ef0
{
    char pad[0x208];
    unsigned int f208;
};

struct App_4035f0
{
    Cfg_535ef0 *FUN_535ef0();
};

App_4035f0 *FUN_4035f0();
void FUN_43f9e0_s(int);
void FUN_42f320_s(int);
extern char g_85b317;
extern char g_84b20d;
extern char g_694099;
extern int g_68fa84;
extern int g_69012c;
extern int g_690e7c;
extern int g_6939f4;
extern char g_6319a1;

struct Scr_442b20
{
    int f0;
    int f4;
    int f8;
    int fc[0x80];
    int f20c;
    int f210;
    int f214;
    int f218;
    int f21c;
    char b220;
    char name[0x20];
    char text[0x20];
    char pad261[0x484 - 0x261];
    int f484;
    char pad488[0x518 - 0x488];
    int f518;
    Hud_442ac0 m51c;
    char pad520[0xba8 - 0x520];
    Sprite_465160 mba8;
    Sprite_465160 mc48;
    char padce8[0xcf4 - 0xce8];
    Sprite_465160 mcf4;
    char padd94[4];
    float fd98;
    float fd9c;
    float fda0;

    Scr_442b20();
};

// NONMATCHING: the EXE stores f484 before pushing edi and loads g_6319a1 into cl (0.86)
Scr_442b20::Scr_442b20() : f484(0), f518(0)
{
    f218 = 0;
    f214 = 0;
    f4 = 5;
    f8 = 0;
    f20c = 0;
    for (int i = 0; i < 0x80; i++)
        fc[i] = 0x53;
    b220 = 0;
    f0 = g_6319a1 ? 0 : 3;
    for (int i = 0; i < 0x20; i++)
    {
        name[i] = 0;
        text[i] = 0;
    }
    f21c = -1;
    fd98 = 0.0f;
    fd9c = 0.0f;
    fda0 = 0.0f;
}

struct Scr_4cb300 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    char paddc[0x150 - 0xdc];
    Sprite_465160 m150;
    Sprite_465160 m1f0;
    Sprite_465160 m290;
    char pad330[0x33c - 0x330];
    Big_51e080 m33c;
    char pad340[0x271e4 - 0x340];
    List_48e590 m271e4;
    char pad271e8[0x27670 - 0x271e8];
    List_48e590 m27670;
    char pad27674[0x27afc - 0x27674];
    List_48e590 m27afc;
    char pad27b00[0x100];

    __declspec(dllexport) Scr_4cb300();
    virtual ~Scr_4cb300();
};

// NONMATCHING: screen constructor, first pass
Scr_4cb300::Scr_4cb300()
{
    f8 = 0x24;
    AT(char, 0x334) = 0;
    AT(char, 0x331) = 0;
    if ((FUN_4035f0()->FUN_535ef0()->f208 & 0xe0) == 0xa0 || (FUN_4035f0()->FUN_535ef0()->f208 & 0xe0) == 0x40 || (FUN_4035f0()->FUN_535ef0()->f208 & 0xe0) == 0x60)
    {
        AT(int, 0x27f98) = 5;
        g_68fa84 = 4;
    }
    else
    {
        AT(int, 0x27f98) = 6;
        g_68fa84 = 5;
    }
    AT(int, 0x27f94) = 5;
    g_85b317 = 0;
}

struct Scr_4ccfc0 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    char paddc[0x150 - 0xdc];
    Sprite_465160 m150;
    Sprite_465160 m1f0;
    Sprite_465160 m290;
    char pad330[0x33c - 0x330];
    Big_51e080 m33c;
    char pad340[0x271e4 - 0x340];
    List_48e590 m271e4;
    char pad271e8[0x27670 - 0x271e8];
    List_48e590 m27670;
    char pad27674[0x27afc - 0x27674];
    List_48e590 m27afc;
    char pad27b00[0x100];

    __declspec(dllexport) Scr_4ccfc0();
    virtual ~Scr_4ccfc0();
};

// NONMATCHING: screen constructor, first pass
Scr_4ccfc0::Scr_4ccfc0()
{
    f8 = 0x39;
    AT(char, 0x333) = 0;
    AT(char, 0x330) = 0;
    if ((FUN_4035f0()->FUN_535ef0()->f208 & 0xe0) == 0xa0 || (FUN_4035f0()->FUN_535ef0()->f208 & 0xe0) == 0x40 || (FUN_4035f0()->FUN_535ef0()->f208 & 0xe0) == 0x60)
    {
        AT(int, 0x27f98) = 5;
        g_69012c = 4;
    }
    else
    {
        AT(int, 0x27f98) = 6;
        g_69012c = 5;
    }
    AT(int, 0x27f94) = 5;
    g_85b317 = 0;
}

struct Scr_4ce170 : Task_48f480
{
    char pad34[0x38 - 0x34];
    Sprite_465160 m38;
    char padd8[0x14c - 0xd8];
    Sprite_465160 m14c;
    char pad1ec[0x1f4 - 0x1ec];
    Big_51e080 m1f4;
    char pad1f8[0x270a0 - 0x1f8];
    List_48e590 m270a0;
    char pad270a4[0x2752c - 0x270a4];
    List_48e590 m2752c;
    char pad27530[0x100];

    __declspec(dllexport) Scr_4ce170();
    virtual ~Scr_4ce170();
};

// NONMATCHING: screen constructor, first pass
Scr_4ce170::Scr_4ce170()
{
    f8 = 0x33;
    AT(char, 0x1ec) = 0;
    g_85b317 = 0;
}

struct Scr_4cebf0 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    char paddc[0x150 - 0xdc];
    Sprite_465160 m150;
    Sprite_465160 m1f0;
    char pad290[0x298 - 0x290];
    Big_51e080 m298;
    char pad29c[0x27144 - 0x29c];
    List_48e590 m27144;
    char pad27148[0x275d0 - 0x27148];
    List_48e590 m275d0;
    char pad275d4[0x100];

    __declspec(dllexport) Scr_4cebf0();
    virtual ~Scr_4cebf0();
};

// NONMATCHING: screen constructor, first pass
Scr_4cebf0::Scr_4cebf0()
{
    AT(char, 0x292) = 0;
    AT(char, 0x34) = 0;
    f8 = 0x25;
    AT(char, 0x27a65) = 6;
    g_85b317 = 0;
    g_690e7c = 5;
}

struct Scr_4d05e0 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    char paddc[0x150 - 0xdc];
    Sprite_465160 m150;
    Sprite_465160 m1f0;
    Sprite_465160 m290;
    Sprite_465160 m330;
    char pad3d0[0x3dc - 0x3d0];
    Big_51e080 m3dc;
    char pad3e0[0x27288 - 0x3e0];
    List_48e590 m27288;
    char pad2728c[0x27714 - 0x2728c];
    List_48e590 m27714;
    char pad27718[0x100];

    __declspec(dllexport) Scr_4d05e0();
    virtual ~Scr_4d05e0();
};

// NONMATCHING: screen constructor, first pass
Scr_4d05e0::Scr_4d05e0()
{
    f8 = 0x26;
    AT(char, 0x3d4) = 0;
    AT(char, 0x3d3) = 0;
}

struct Scr_4d2710 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    char paddc[0x150 - 0xdc];
    Sprite_465160 m150;
    Sprite_465160 m1f0;
    Sprite_465160 m290;
    Sprite_465160 m330;
    Sprite_465160 m3d0;
    Sprite_465160 m470;
    char pad510[0x51c - 0x510];
    Big_51e080 m51c;
    char pad520[0x273c8 - 0x520];
    List_48e590 m273c8;
    char pad273cc[0x27854 - 0x273cc];
    List_48e590 m27854;
    char pad27858[0x100];

    __declspec(dllexport) Scr_4d2710();
    virtual ~Scr_4d2710();
};

// NONMATCHING: screen constructor, first pass
Scr_4d2710::Scr_4d2710()
{
    f8 = 0x27;
    AT(char, 0x512) = 0;
    AT(char, 0x514) = 0;
}

struct Scr_4d4230 : Task_48f480
{
    char pad34[0x380 - 0x34];
    Panel_48e310 m380;
    char pad384[0x7f8 - 0x384];
    Sprite_465160 m7f8;
    Sprite_465160 m898;
    Sprite_465160 m938;
    char pad9d8[0x9f0 - 0x9d8];
    Sprite_465160 m9f0;
    char pada90[0xaa4 - 0xa90];
    Obj_48bf00 maa4;
    char padaa8[0xb3c - 0xaa8];
    Sprite_465160 mb3c;
    char padbdc[0xbec - 0xbdc];
    Panel4_48c490 mbec;
    char padbf0[0x1e9c - 0xbf0];
    Sprite_465160 m1e9c;
    char pad1f3c[0x1f40 - 0x1f3c];
    Sprite_465160 m1f40;
    List_48e590 m1fe0;
    char pad1fe4[0x246c - 0x1fe4];
    List_48e590 m246c;
    char pad2470[0x100];

    __declspec(dllexport) Scr_4d4230();
    virtual ~Scr_4d4230();
};

// NONMATCHING: screen constructor, first pass
Scr_4d4230::Scr_4d4230()
{
    AT(int, 0xbe0) = 0;
    AT(int, 0x37c) = 0;
    AT(char, 0xbdc) = 0;
    f8 = 0x2b;
}

struct Scr_4d7140 : Task_48f480
{
    Panel_48e310 m34;
    char pad38[0x4ac - 0x38];
    Part_570ac0 m4ac[4];
    char pad6dc[0x740 - 0x6dc];
    Sprite_465160 m740;
    char pad7e0[0x800 - 0x7e0];
    Sprite_465160 m800;
    char pad8a0[0x8c0 - 0x8a0];
    Sprite_465160 m8c0;
    char pad960[0x9bc - 0x960];
    Panel4_48c490 m9bc;
    char pad9c0[0x1c6c - 0x9c0];
    StateM2_4ed950 m1c6c;
    char pad1c70[0x1cac - 0x1c70];
    Sprite_465160 m1cac;
    char pad1d4c[0x100];

    __declspec(dllexport) Scr_4d7140();
    virtual ~Scr_4d7140();
};

// NONMATCHING: screen constructor, first pass
Scr_4d7140::Scr_4d7140()
{
    f8 = 0x2c;
    AT(int, 0x9ac) = 0;
    FUN_43f9e0_s(1);
    FUN_42f320_s(1);
}

struct Scr_4da2f0 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    char paddc[0x150 - 0xdc];
    Sprite_465160 m150;
    Sprite_465160 m1f0;
    Sprite_465160 m290;
    char pad330[0x33c - 0x330];
    Big_51e080 m33c;
    char pad340[0x271e8 - 0x340];
    List_48e590 m271e8;
    char pad271ec[0x27674 - 0x271ec];
    List_48e590 m27674;
    char pad27678[0x100];

    __declspec(dllexport) Scr_4da2f0();
    virtual ~Scr_4da2f0();
};

// NONMATCHING: the EXE compares g_84b20d before the f8 store (0.92)
Scr_4da2f0::Scr_4da2f0()
{
    f8 = 0x35;
    g_85b317 = 0;
    if (g_84b20d)
        g_85b317 = 1;
    AT(char, 0x334) = 0;
    AT(char, 0x332) = 0;
    AT(char, 0x34) = 0;
    g_6939f4 = 5;
}

struct Scr_4db680 : Task_48f480
{
    char pad34[0x44 - 0x34];
    Big_51e080 m44;
    char pad48[0x26eec - 0x48];
    Sprite_465160 m26eec;
    char pad26f8c[0x27000 - 0x26f8c];
    Sprite_465160 m27000;
    Sprite_465160 m270a0;
    char pad27140[0x27144 - 0x27140];
    List_48e590 m27144;
    char pad27148[0x100];

    __declspec(dllexport) Scr_4db680();
    virtual ~Scr_4db680();
};

// NONMATCHING: 4db680 is 160 bytes, the last 30 are its deleting destructor (split requested)
Scr_4db680::Scr_4db680()
{
    f8 = 0x34;
    AT(char, 0x34) = 0;
    AT(char, 0x3d) = 0;
    g_694099 = 5;
}

struct Scr_4dd5c0 : Task_48f480
{
    char pad34[0x4c - 0x34];
    Sprite_465160 m4c;
    Sprite_465160 mec;
    Sprite_465160 m18c;
    Sprite_465160 m22c;
    Sprite_465160 m2cc;
    Sprite_465160 m36c;
    Sprite_465160 m40c;
    Sprite_465160 m4ac;
    Sprite_465160 m54c;
    List_48e590 m5ec;
    char pad5f0[0xa78 - 0x5f0];
    Input_4690a0 ma78;
    char pada7c[0x100];

    __declspec(dllexport) Scr_4dd5c0();
    virtual ~Scr_4dd5c0();
};

// NONMATCHING: screen constructor, first pass
Scr_4dd5c0::Scr_4dd5c0()
{
    f8 = 0x18;
    f4 = 1;
}

struct Scr_4e1890 : Task_48f480
{
    char pad34[0x1b8 - 0x34];
    Sprite_465160 m1b8;
    Sprite_465160 m258;
    Sprite_465160 m2f8;
    Sprite_465160 m398;
    Sprite_465160 m438;
    Sprite_465160 m4d8;
    char pad578[0x57c - 0x578];
    List_48e590 m57c;
    char pad580[0xa08 - 0x580];
    List_48e590 ma08;
    char pada0c[0xe94 - 0xa0c];
    List_48e590 me94;
    char pade98[0x1324 - 0xe98];
    Panels_4e0ab0 m1324;
    Panels_4e0ab0 m3580[3];
    char pad9c94[0x9d54 - 0x9c94];
    Panel4_48c490 m9d54;
    char pad9d58[0xb004 - 0x9d58];
    StateM2_4ed950 mb004;
    char padb008[0xb040 - 0xb008];
    Panel4_48c490 mb040;
    char padb044[0xc2f0 - 0xb044];
    Panel_48e310 mc2f0;
    char padc2f4[0x100];

    __declspec(dllexport) Scr_4e1890();
    virtual ~Scr_4e1890();
};

// NONMATCHING: screen constructor, first pass
Scr_4e1890::Scr_4e1890()
{
    f8 = 0x15;
}

struct Scr_4e5590 : Task_48f480
{
    Sprite_465160 m34;
    Sprite_465160 md4;
    Sprite_465160 m174;
    char pad214[0x224 - 0x214];
    List_48e590 m224;
    char pad228[0x6b0 - 0x228];
    StateM2_4ed950 m6b0;
    char pad6b4[0x6f0 - 0x6b4];
    Panel4_48c490 m6f0;
    char pad6f4[0x19a4 - 0x6f4];
    Input_4690a0 m19a4;
    char pad19a8[0x100];

    __declspec(dllexport) Scr_4e5590();
    virtual ~Scr_4e5590();
};

// NONMATCHING: screen constructor, first pass
Scr_4e5590::Scr_4e5590()
{

}

struct Scr_4e60c0 : Task_48f480
{
    Sprite_465160 m34;
    Sprite_465160 md4[4];
    Sprite_465160 m354;
    List_48e590 m3f4;
    char pad3f8[0x880 - 0x3f8];
    Panel4_48c490 m880;
    char pad884[0x100];

    __declspec(dllexport) Scr_4e60c0();
    virtual ~Scr_4e60c0();
};

// NONMATCHING: screen constructor, first pass
Scr_4e60c0::Scr_4e60c0()
{

}

struct Scr_4e6220 : Task_48f480
{
    StateM2_4ed950 m34;
    char pad38[0x70 - 0x38];
    Sprite_465160 m70;
    List_48e590 m110;
    char pad114[0x68c - 0x114];
    Part_570ac0 m68c[12];
    char padd1c[0xd20 - 0xd1c];
    Panel4_48c490 md20;
    char padd24[0x1fe4 - 0xd24];
    Input_4690a0 m1fe4;
    char pad1fe8[0x100];

    __declspec(dllexport) Scr_4e6220();
    virtual ~Scr_4e6220();
};

// NONMATCHING: screen constructor, first pass
Scr_4e6220::Scr_4e6220()
{
    AT(char, 0x26f0) = 0;
    AT(char, 0x1fe2) = 0;
    AT(char, 0x1fe1) = 0;
    AT(char, 0x1fe3) = 0;
    f8 = 0x19;
}

struct Scr_4e8130 : Task_48f480
{
    Sprite_465160 m34[7];
    Sprite_465160 m494;
    Sprite_465160 m534;
    Sprite_465160 m5d4;
    char pad674[0x100];

    __declspec(dllexport) Scr_4e8130();
    virtual ~Scr_4e8130();
};

// NONMATCHING: screen constructor, first pass
Scr_4e8130::Scr_4e8130()
{
    f8 = 0x3a;
}

struct Scr_4e9160 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    Sprite_465160 mdc;
    Sprite_465160 m17c;
    Sprite_465160 m21c;
    Sprite_465160 m2bc[5];
    Sprite_465160 m5dc[5];
    Sprite_465160 m8fc[5];
    Sprite_465160 mc1c[40];
    Sprite_465160 m251c[40];
    Sprite_465160 m3e1c;
    Sprite_465160 m3ebc;
    Sprite_465160 m3f5c;
    List_48e590 m3ffc;
    char pad4000[0x100];

    __declspec(dllexport) Scr_4e9160();
    virtual ~Scr_4e9160();
};

// NONMATCHING: screen constructor, first pass
Scr_4e9160::Scr_4e9160()
{
    f8 = 0x3b;
}

struct Scr_4e9e50 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    Sprite_465160 mdc;
    Sprite_465160 m17c;
    Sprite_465160 m21c;
    Sprite_465160 m2bc[4];
    Sprite_465160 m53c[4];
    Sprite_465160 m7bc[4];
    Sprite_465160 ma3c[15];
    Sprite_465160 m139c[15];
    Sprite_465160 m1cfc;
    Sprite_465160 m1d9c;
    Sprite_465160 m1e3c;
    Sprite_465160 m1edc;
    List_48e590 m1f7c;
    char pad1f80[0x100];

    __declspec(dllexport) Scr_4e9e50();
    virtual ~Scr_4e9e50();
};

// NONMATCHING: screen constructor, first pass
Scr_4e9e50::Scr_4e9e50()
{
    f8 = 0x3c;
}

struct Scr_493020 : Task_48f480
{
    Panel_48e310 m34;
    char pad38[0x4ac - 0x38];
    Sprite_465160 m4ac;
    List_48e590 m54c;
    char pad550[0xaa0 - 0x550];
    Part_570ac0 maa0[10];
    char pad1018[0x101c - 0x1018];
    Panel4_48c490 m101c;
    char pad1020[0x100];

    __declspec(dllexport) Scr_493020();
    virtual ~Scr_493020();
};

// NONMATCHING: screen constructor, first pass
Scr_493020::Scr_493020()
{
    f8 = 0x1a;
    AT(char, 0x22cd) = 0;
}

struct Scr_4c8de0 : Task_48f480
{
    Obj_48bf00 m34;
    char pad38[0xcc - 0x38];
    Sprite_465160 mcc;
    char pad16c[0x1e0 - 0x16c];
    Panel4_48c490 m1e0;
    char pad1e4[0x1490 - 0x1e4];
    Sprite_465160 m1490;
    Sprite_465160 m1530;
    char pad15d0[0x15d4 - 0x15d0];
    Sprite_465160 m15d4;
    char pad1674[0x100];

    __declspec(dllexport) Scr_4c8de0();
    virtual ~Scr_4c8de0();
};

// NONMATCHING: screen constructor, first pass
Scr_4c8de0::Scr_4c8de0()
{
    f8 = 0xa;
    AT(char, 0x15d1) = 0;
    AT(char, 0x15d0) = 0;
}

struct Scr_4c9a90 : Task_48f480
{
    char pad34[0x3c - 0x34];
    Sprite_465160 m3c;
    Sprite_465160 mdc;
    Sprite_465160 m17c;
    Sprite_465160 m21c;
    Sprite_465160 m2bc;
    char pad35c[0x360 - 0x35c];
    Sprite_465160 m360;
    char pad400[0x100];

    __declspec(dllexport) Scr_4c9a90();
    virtual ~Scr_4c9a90();
};

// NONMATCHING: screen constructor, first pass
Scr_4c9a90::Scr_4c9a90()
{
    f8 = 4;
}
