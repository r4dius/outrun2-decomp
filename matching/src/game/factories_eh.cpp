// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screen factories (built with exception handling).
#include "matching.h"
#include <new>

struct B_48d650
{
    B_48d650();
    virtual ~B_48d650();
    int f4;
    int f8;
};

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct C_48e4d0 : Task_48f480
{
    float a;
    float b;
    float c;
    float d;

    __declspec(dllexport) C_48e4d0();
};

C_48e4d0::C_48e4d0()
{
    a = 0.0f;
    b = 0.0f;
    c = 0.0f;
    d = 0.0f;
}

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

Screen_4c5120::~Screen_4c5120()
{
    FUN_4c5350();
}



void *FUN_441450()
{
    return new Screen_4c5120;
}
KEEP_FUNCTION(FUN_441450)

struct Screen_4c5550
{
    char bytes[0x154];

    Screen_4c5550();
};

void *FUN_4414b0()
{
    return new Screen_4c5550;
}
KEEP_FUNCTION(FUN_4414b0)

struct Screen_4c5980
{
    char bytes[0x154];

    Screen_4c5980();
};

void *FUN_441510()
{
    return new Screen_4c5980;
}
KEEP_FUNCTION(FUN_441510)

struct Screen_4c5cd0
{
    char bytes[0x14c];

    Screen_4c5cd0();
};

void *FUN_441570()
{
    return new Screen_4c5cd0;
}
KEEP_FUNCTION(FUN_441570)

struct Screen_4c5ef0
{
    char bytes[0x14c];

    Screen_4c5ef0();
};

void *FUN_4415d0()
{
    return new Screen_4c5ef0;
}
KEEP_FUNCTION(FUN_4415d0)

struct Screen_4c60b0
{
    char bytes[0x1f4];

    Screen_4c60b0();
};

void *FUN_441630()
{
    return new Screen_4c60b0;
}
KEEP_FUNCTION(FUN_441630)

struct Screen_4c6300
{
    char bytes[0x2200];

    Screen_4c6300();
};

void *FUN_441690()
{
    return new Screen_4c6300;
}
KEEP_FUNCTION(FUN_441690)

struct Screen_4c6fd0
{
    char bytes[0x31c8];

    Screen_4c6fd0();
};

void *FUN_4416f0()
{
    return new Screen_4c6fd0;
}
KEEP_FUNCTION(FUN_4416f0)

struct Screen_4c8030
{
    char bytes[0x1f10];

    Screen_4c8030();
};

void *FUN_441750()
{
    return new Screen_4c8030;
}
KEEP_FUNCTION(FUN_441750)

struct Screen_4c8de0
{
    char bytes[0x1674];

    Screen_4c8de0();
};

void *FUN_4417b0()
{
    return new Screen_4c8de0;
}
KEEP_FUNCTION(FUN_4417b0)

struct Screen_4c9a90
{
    char bytes[0x474];

    Screen_4c9a90();
};

void *FUN_441810()
{
    return new Screen_4c9a90;
}
KEEP_FUNCTION(FUN_441810)

struct Screen_4cb300
{
    char bytes[0x27f9c];

    Screen_4cb300();
};

void *FUN_441870()
{
    return new Screen_4cb300;
}
KEEP_FUNCTION(FUN_441870)

struct Screen_4ccfc0
{
    char bytes[0x27f9c];

    Screen_4ccfc0();
};

void *FUN_4418d0()
{
    return new Screen_4ccfc0;
}
KEEP_FUNCTION(FUN_4418d0)

struct Screen_4ce170
{
    char bytes[0x279c4];

    Screen_4ce170();
};

void *FUN_441930()
{
    return new Screen_4ce170;
}
KEEP_FUNCTION(FUN_441930)

struct Screen_4cebf0
{
    char bytes[0x27a68];

    Screen_4cebf0();
};

void *FUN_441990()
{
    return new Screen_4cebf0;
}
KEEP_FUNCTION(FUN_441990)

struct Screen_4d05e0
{
    char bytes[0x27ba8];

    Screen_4d05e0();
};

void *FUN_4419f0()
{
    return new Screen_4d05e0;
}
KEEP_FUNCTION(FUN_4419f0)

struct Screen_4d2710
{
    char bytes[0x27ce8];

    Screen_4d2710();
};

void *FUN_441a50()
{
    return new Screen_4d2710;
}
KEEP_FUNCTION(FUN_441a50)

struct Screen_4d4230
{
    char bytes[0x28fc];

    Screen_4d4230();
};

void *FUN_441ab0()
{
    return new Screen_4d4230;
}
KEEP_FUNCTION(FUN_441ab0)

struct Screen_4d7140
{
    char bytes[0x1d90];

    Screen_4d7140();
};

void *FUN_441b10()
{
    return new Screen_4d7140;
}
KEEP_FUNCTION(FUN_441b10)

struct Screen_4d9010
{
    char bytes[0x5ec];

    Screen_4d9010();
};

void *FUN_441b70()
{
    return new Screen_4d9010;
}
KEEP_FUNCTION(FUN_441b70)

struct Screen_4da2f0
{
    char bytes[0x27b08];

    Screen_4da2f0();
};

void *FUN_441bd0()
{
    return new Screen_4da2f0;
}
KEEP_FUNCTION(FUN_441bd0)

struct Screen_4db680
{
    char bytes[0x275d8];

    Screen_4db680();
};

void *FUN_441c30()
{
    return new Screen_4db680;
}
KEEP_FUNCTION(FUN_441c30)

struct Screen_4926f0
{
    char bytes[0x1324];

    Screen_4926f0();
};

void *FUN_441c90()
{
    return new Screen_4926f0;
}
KEEP_FUNCTION(FUN_441c90)

struct Screen_48c490
{
    char bytes[0x12b0];

    Screen_48c490();
};

void *FUN_441cf0()
{
    return new Screen_48c490;
}
KEEP_FUNCTION(FUN_441cf0)

struct Screen_4dc080
{
    char bytes[0xd8];

    Screen_4dc080();
};

void *FUN_441d50()
{
    return new Screen_4dc080;
}
KEEP_FUNCTION(FUN_441d50)

struct Screen_4dcc00
{
    char bytes[0x12e8];

    Screen_4dcc00();
};

void *FUN_441db0()
{
    return new Screen_4dcc00;
}
KEEP_FUNCTION(FUN_441db0)

struct Screen_4dd410
{
    char bytes[0x1f4];

    Screen_4dd410();
};

void *FUN_441e10()
{
    return new Screen_4dd410;
}
KEEP_FUNCTION(FUN_441e10)

struct Screen_4dd5c0
{
    char bytes[0x11a4];

    Screen_4dd5c0();
};

void *FUN_441e70()
{
    return new Screen_4dd5c0;
}
KEEP_FUNCTION(FUN_441e70)

struct Screen_4de6f0
{
    char bytes[0x12ec];

    Screen_4de6f0();
};

void *FUN_441ed0()
{
    return new Screen_4de6f0;
}
KEEP_FUNCTION(FUN_441ed0)

struct Screen_4de9d0
{
    char bytes[0x17c];

    Screen_4de9d0();
};

void *FUN_441f30()
{
    return new Screen_4de9d0;
}
KEEP_FUNCTION(FUN_441f30)

struct Screen_4dec60
{
    char bytes[0x17b8];

    Screen_4dec60();
};

void *FUN_441f90()
{
    return new Screen_4dec60;
}
KEEP_FUNCTION(FUN_441f90)

struct Screen_4df820
{
    char bytes[0x271c];

    Screen_4df820();
};

void *FUN_441ff0()
{
    return new Screen_4df820;
}
KEEP_FUNCTION(FUN_441ff0)

struct Screen_4dfaf0
{
    char bytes[0x1b68];

    Screen_4dfaf0();
};

void *FUN_442050()
{
    return new Screen_4dfaf0;
}
KEEP_FUNCTION(FUN_442050)

struct Screen_4e0680
{
    char bytes[0x1444];

    Screen_4e0680();
};

void *FUN_4420b0()
{
    return new Screen_4e0680;
}
KEEP_FUNCTION(FUN_4420b0)

struct Screen_4e1890
{
    char bytes[0xc768];

    Screen_4e1890();
};

void *FUN_442110()
{
    return new Screen_4e1890;
}
KEEP_FUNCTION(FUN_442110)

struct Screen_4e3ac0
{
    char bytes[0x448c];

    Screen_4e3ac0();
};

void *FUN_442170()
{
    return new Screen_4e3ac0;
}
KEEP_FUNCTION(FUN_442170)

struct Screen_4e4c60
{
    char bytes[0x449c];

    Screen_4e4c60();
};

void *FUN_4421d0()
{
    return new Screen_4e4c60;
}
KEEP_FUNCTION(FUN_4421d0)

struct Screen_4e5590
{
    char bytes[0x20b0];

    Screen_4e5590();
};

void *FUN_442230()
{
    return new Screen_4e5590;
}
KEEP_FUNCTION(FUN_442230)

struct Screen_4e5720
{
    char bytes[0x1768];

    Screen_4e5720();
};

void *FUN_442290()
{
    return new Screen_4e5720;
}
KEEP_FUNCTION(FUN_442290)

struct Screen_4e5b20
{
    char bytes[0x1dec];

    Screen_4e5b20();
};

void *FUN_4422f0()
{
    return new Screen_4e5b20;
}
KEEP_FUNCTION(FUN_4422f0)

struct Screen_4e60c0
{
    char bytes[0x1b48];

    Screen_4e60c0();
};

void *FUN_442350()
{
    return new Screen_4e60c0;
}
KEEP_FUNCTION(FUN_442350)

struct Screen_4e6220
{
    char bytes[0x26f8];

    Screen_4e6220();
};

void *FUN_4423b0()
{
    return new Screen_4e6220;
}
KEEP_FUNCTION(FUN_4423b0)

struct Screen_493020
{
    char bytes[0x22d4];

    Screen_493020();
};

void *FUN_442410()
{
    return new Screen_493020;
}
KEEP_FUNCTION(FUN_442410)

struct Screen_4e7600
{
    char bytes[0x130e8];

    Screen_4e7600();
};

void *FUN_442470()
{
    return new Screen_4e7600;
}
KEEP_FUNCTION(FUN_442470)

struct Screen_4e7a90
{
    char bytes[0x88a8];

    Screen_4e7a90();
};

void *FUN_4424d0()
{
    return new Screen_4e7a90;
}
KEEP_FUNCTION(FUN_4424d0)

struct Screen_4e7d60
{
    char bytes[0x132c];

    Screen_4e7d60();
};

void *FUN_442530()
{
    return new Screen_4e7d60;
}
KEEP_FUNCTION(FUN_442530)

struct Screen_4e8130
{
    char bytes[0x674];

    Screen_4e8130();
};

void *FUN_442590()
{
    return new Screen_4e8130;
}
KEEP_FUNCTION(FUN_442590)

struct Screen_4e9160
{
    char bytes[0x4488];

    Screen_4e9160();
};

void *FUN_4425f0()
{
    return new Screen_4e9160;
}
KEEP_FUNCTION(FUN_4425f0)

struct Screen_4e9e50
{
    char bytes[0x2408];

    Screen_4e9e50();
};

void *FUN_442650()
{
    return new Screen_4e9e50;
}
KEEP_FUNCTION(FUN_442650)

struct Screen_4eb100
{
    char bytes[0x1c4c];

    Screen_4eb100();
};

void *FUN_4426b0()
{
    return new Screen_4eb100;
}
KEEP_FUNCTION(FUN_4426b0)

struct Screen_4302c0 : B_48d650
{
    char rest[0x1c04];

    __declspec(dllexport) Screen_4302c0();
};

Screen_4302c0::Screen_4302c0()
{
    f8 = 0x42;
}

void *FUN_442710()
{
    return new Screen_4302c0;
}
KEEP_FUNCTION(FUN_442710)

struct Screen_4afe30 : B_48d650
{
    char rest[0x1c04];

    __declspec(dllexport) Screen_4afe30();
};

Screen_4afe30::Screen_4afe30()
{
    f8 = 0x44;
}

void *FUN_442770()
{
    return new Screen_4afe30;
}
KEEP_FUNCTION(FUN_442770)

struct Screen_4eb2e0 : B_48d650
{
    char rest[0x1c08];

    __declspec(dllexport) Screen_4eb2e0();
};

Screen_4eb2e0::Screen_4eb2e0()
{
    f8 = 0x46;
}

void *FUN_4427d0()
{
    return new Screen_4eb2e0;
}
KEEP_FUNCTION(FUN_4427d0)

struct Screen_4eb5b0 : B_48d650
{
    char rest[0x1c04];

    __declspec(dllexport) Screen_4eb5b0();
};

Screen_4eb5b0::Screen_4eb5b0()
{
    f8 = 0x47;
}

void *FUN_442830()
{
    return new Screen_4eb5b0;
}
KEEP_FUNCTION(FUN_442830)

struct Screen_4eb8d0 : B_48d650
{
    char rest[0x1c04];

    __declspec(dllexport) Screen_4eb8d0();
};

Screen_4eb8d0::Screen_4eb8d0()
{
    f8 = 0x48;
}

void *FUN_442890()
{
    return new Screen_4eb8d0;
}
KEEP_FUNCTION(FUN_442890)

struct Screen_4eb9e0 : B_48d650
{
    char rest[0x1c04];

    __declspec(dllexport) Screen_4eb9e0();
};

Screen_4eb9e0::Screen_4eb9e0()
{
    f8 = 0x49;
}

void *FUN_4428f0()
{
    return new Screen_4eb9e0;
}
KEEP_FUNCTION(FUN_4428f0)

struct Screen_4ebd10 : B_48d650
{
    char rest[0x1c04];

    __declspec(dllexport) Screen_4ebd10();
};

Screen_4ebd10::Screen_4ebd10()
{
    f8 = 0x4a;
}

void *FUN_442950()
{
    return new Screen_4ebd10;
}
KEEP_FUNCTION(FUN_442950)

struct Base_4429b0
{
    Base_4429b0();
    virtual ~Base_4429b0();
    char pad4[0x1a8 - 4];
};

struct M1a8_4429b0
{
    M1a8_4429b0();
    ~M1a8_4429b0();
    char data[0x3c];
};

struct M1e4_4429b0
{
    M1e4_4429b0();
    ~M1e4_4429b0();
    char data[0x1494 - 0x1e4];
};

struct A_4429b0
{
    A_4429b0();
    ~A_4429b0();
    char data[0x8c];
};

struct M16c4_4429b0
{
    M16c4_4429b0(int n);
    char data[0x174c - 0x16c4];
};

struct B_4429b0
{
    B_4429b0();
    ~B_4429b0();
    char data[0x48c];
};

// Screen with member objects and two arrays of four sub-objects (constructor 4429b0).
struct Screen_4429b0 : Base_4429b0
{
    M1a8_4429b0 m1a8;
    M1e4_4429b0 m1e4;
    A_4429b0 a[4];
    M16c4_4429b0 m16c4;
    B_4429b0 b[4];
    char pad297c[4];

    Screen_4429b0();
};

// NONMATCHING: the EH state store and lea ecx,[esi+0x1a8] after the base call are swapped (0.905)
Screen_4429b0::Screen_4429b0() : m16c4(0)
{
}

void *FUN_4434c0()
{
    return new Screen_4429b0;
}
KEEP_FUNCTION(FUN_4434c0)

struct Screen_442a60
{
    char bytes[0x1320];

    Screen_442a60();
};

void *FUN_443520()
{
    return new Screen_442a60;
}
KEEP_FUNCTION(FUN_443520)

struct Elem_521ce0
{
    char bytes[0x78];

    Elem_521ce0();
};

Elem_521ce0 *FUN_51f8f0(int n)
{
    return new Elem_521ce0[n];
}
KEEP_FUNCTION(FUN_51f8f0)

struct Elem_521d20
{
    char bytes[0x7c];

    Elem_521d20();
};

Elem_521d20 *FUN_51f970(int n)
{
    return new Elem_521d20[n];
}
KEEP_FUNCTION(FUN_51f970)

struct Elem_521d60
{
    char bytes[0x7c];

    Elem_521d60();
};

Elem_521d60 *FUN_51f9f0(int n)
{
    return new Elem_521d60[n];
}
KEEP_FUNCTION(FUN_51f9f0)

struct Elem_521f70
{
    char bytes[0x78];

    Elem_521f70();
};

Elem_521f70 *FUN_51fe00(int n)
{
    return new Elem_521f70[n];
}
KEEP_FUNCTION(FUN_51fe00)

struct Elem_521fb0
{
    char bytes[0x78];

    Elem_521fb0();
};

Elem_521fb0 *FUN_51fe80(int n)
{
    return new Elem_521fb0[n];
}
KEEP_FUNCTION(FUN_51fe80)

struct Elem_522140
{
    char bytes[0x78];

    Elem_522140();
};

Elem_522140 *FUN_520190(int n)
{
    return new Elem_522140[n];
}
KEEP_FUNCTION(FUN_520190)

struct Elem_522200
{
    char bytes[0x78];

    Elem_522200();
};

Elem_522200 *FUN_520310(int n)
{
    return new Elem_522200[n];
}
KEEP_FUNCTION(FUN_520310)

struct Elem_522240
{
    char bytes[0x2c];

    Elem_522240();
};

Elem_522240 *FUN_5205a0(int n)
{
    return new Elem_522240[n];
}
KEEP_FUNCTION(FUN_5205a0)

struct Elem_521ca0
{
    char bytes[0x88];

    Elem_521ca0();
};

Elem_521ca0 *FUN_51f860(int n)
{
    return new Elem_521ca0[n];
}
KEEP_FUNCTION(FUN_51f860)

struct Elem_521ff0
{
    char bytes[0x84];

    Elem_521ff0();
};

Elem_521ff0 *FUN_51ff00(int n)
{
    return new Elem_521ff0[n];
}
KEEP_FUNCTION(FUN_51ff00)

struct Sprite_465160
{
    char data[0xa0];

    Sprite_465160();
    ~Sprite_465160();
};

struct Row_442ac0
{
    int a[4];
    int b[4];

    Row_442ac0()
    {
        int *p = a;
        for (int n = 4; n; n--)
        {
            p[0] = -1;
            p[4] = -1;
            p++;
        }
    }
};

struct Hud_442ac0
{
    char active;
    char pad1[7];
    Row_442ac0 rows[32];
    int count;
    Sprite_465160 sprites[4];

    __declspec(dllexport) Hud_442ac0();
};

Hud_442ac0::Hud_442ac0() : active(0), count(0)
{
}

struct List_4edab0
{
    ~List_4edab0();
    char bytes[0x3c];
};

struct Part_48c520
{
    ~Part_48c520();
    char bytes[4];
};

struct Screen_443640 : Task_48f480
{
    List_4edab0 list;
    Part_48c520 part;

    virtual ~Screen_443640();
};

Screen_443640::~Screen_443640()
{
}

struct Game_442b20
{
    Game_442b20();
    char bytes[0xda4];
};
extern Game_442b20 *g_7b17e8;

Game_442b20 *FUN_4035f0()
{
    if (!g_7b17e8)
        g_7b17e8 = new Game_442b20;
    return g_7b17e8;
}
KEEP_FUNCTION(FUN_4035f0)

struct B_527b20
{
    B_527b20();
    virtual ~B_527b20();
};

struct C_627d20 : B_527b20
{
    __declspec(dllexport) C_627d20();
    virtual ~C_627d20();
    static void operator delete(void *p);
};

C_627d20::C_627d20()
{
}

struct C_5eb5d0_m
{
    virtual ~C_5eb5d0_m();
};

struct C_627c78_m : C_5eb5d0_m
{
    virtual ~C_627c78_m()
    {
    }
};

struct Ref_435cf0
{
    virtual ~Ref_435cf0();
    int refs;
};

struct RefPtr_435cf0
{
    Ref_435cf0 *p;

    ~RefPtr_435cf0()
    {
        Ref_435cf0 *q = p;
        if (q && --q->refs == 0)
        {
            delete p;
            p = 0;
        }
    }
};

struct Holder_435cf0
{
    RefPtr_435cf0 ref;
    int a4;
    int a8;
    C_627c78_m m;

    __declspec(dllexport) ~Holder_435cf0();
};

Holder_435cf0::~Holder_435cf0()
{
}

struct Reader_4325b0
{
    virtual ~Reader_4325b0();
    int refs;

    char FUN_523580(int kind);
    char FUN_523300(void *out, int bits);
};

struct ReaderPtr_4325b0
{
    Reader_4325b0 *p;

    ReaderPtr_4325b0(const ReaderPtr_4325b0 &o) : p(o.p)
    {
        if (p)
            p->refs++;
    }
    ~ReaderPtr_4325b0()
    {
        Reader_4325b0 *q = p;
        if (q && --q->refs == 0)
        {
            delete p;
            p = 0;
        }
    }
};

char __stdcall FUN_4325b0(ReaderPtr_4325b0 r, int *out)
{
    int v = 0;
    char ok;
    ok = r.p->FUN_523580(7) && r.p->FUN_523300(&v, 0x20);
    if (ok)
        *out = v;
    return ok;
}

struct Item_437dc0
{
    virtual void f0();
    virtual void f1();
    virtual char load(ReaderPtr_4325b0 r);
    char pad4[0x7c];
};

struct List_437dc0
{
    int pad0;
    unsigned count;
    Item_437dc0 items[1];

    char FUN_437dc0(unsigned n, ReaderPtr_4325b0 r);
};

char List_437dc0::FUN_437dc0(unsigned n, ReaderPtr_4325b0 r)
{
    char ok = 1;
    if (n > 0)
    {
        count = n;
        for (unsigned i = 0; i < n && ok; i++)
            ok = items[i].load(r);
    }
    return ok;
}
KEEP_METHOD(char, List_437dc0, FUN_437dc0, (unsigned, ReaderPtr_4325b0))

struct Car_4471a0
{
    Car_4471a0();
    char pad[0x40c];
};

struct Obj_8a8c7c_n
{
    Obj_8a8c7c_n()
    {
        data = 0;
        size = 0;
        flag = 0;
    }
    char pad[0x130];
    char *data;
    int size;
    char flag;
};

extern Car_4471a0 *g_7b17f0_a;
extern Obj_8a8c7c_n *g_8a8c7c_n;
void FUN_416610();

void FUN_4162d0()
{
    g_7b17f0_a = new Car_4471a0[4];
    g_8a8c7c_n = new Obj_8a8c7c_n;
    FUN_416610();
}
KEEP_FUNCTION(FUN_4162d0)
