// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, eighth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Sprite8_465160
{
    ~Sprite8_465160();
    char data[0xa0];
};

struct Elem8_48e630
{
    virtual ~Elem8_48e630();
    char pad[0x48c - 4];
};

struct Board8_4cae00
{
    ~Board8_4cae00();
    int f0;
};

struct State8_4ed950
{
    ~State8_4ed950();
    int f0;
};

struct Member8_48c490
{
    ~Member8_48c490();
    int f0;
};

struct Part8_468e40
{
    ~Part8_468e40();
    int f0;
};

struct Scr_5cd788 : Task_48f480
{
    char pad34[8];
    Sprite8_465160 s3c;
    char paddc[0x150 - 0xdc];
    Sprite8_465160 s150;
    Sprite8_465160 s1f0;
    Sprite8_465160 s290;
    char pad330[0xc];
    Board8_4cae00 board;
    char pad340[0x271e8 - 0x340];
    Elem8_48e630 e1;
    Elem8_48e630 e2;

    virtual ~Scr_5cd788();
};

Scr_5cd788::~Scr_5cd788()
{
}

struct Scr_5cdd9c : Task_48f480
{
    Sprite8_465160 s34;
    Sprite8_465160 sd4;
    Sprite8_465160 s174;
    char pad214[0x10];
    Elem8_48e630 e;
    State8_4ed950 state;
    char pad6b4[0x6f0 - 0x6b4];
    Member8_48c490 m;
    char pad6f4[0x19a4 - 0x6f4];
    Part8_468e40 part;

    virtual ~Scr_5cdd9c();
};

Scr_5cdd9c::~Scr_5cdd9c()
{
}

struct Label_m3eh8
{
    void FUN_4edaf0(const char *s, int x, int y, int w, unsigned int colour);
};

struct Node_4ed100
{
    Node_4ed100();
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    char pad14[0xe8 - 0x14];
    Label_m3eh8 label;
    char pad[0x178 - 0xe9];
};
void FUN_440d50(int);
void FUN_440d70();

struct Guard_440d50
{
    int unused;

    Guard_440d50()
    {
        FUN_440d50(1);
    }
    ~Guard_440d50()
    {
        FUN_440d70();
    }
};

struct List_4ed9b0
{
    int current;
    int count;
    char pad8[0x18 - 8];
    float w;
    float h;
    float x;

    void FUN_4ed080(Node_4ed100 *) throw();
    int FUN_4ed9b0(int, int);
    int FUN_4ed160(const char *text, int b);
};

int List_4ed9b0::FUN_4ed9b0(int a, int b)
{
    Guard_440d50 guard;
    Node_4ed100 *n = new Node_4ed100;
    n->f0 = count;
    n->f4 = b;
    n->f10 = a;
    n->fc = 1;
    n->f8 = 1;
    FUN_4ed080(n);
    if (++count == 1)
        current = 0;
    return count - 1;
}
KEEP_METHOD(int, List_4ed9b0, FUN_4ed9b0, (int, int))

int List_4ed9b0::FUN_4ed160(const char *text, int b)
{
    Guard_440d50 guard;
    Node_4ed100 *n = new Node_4ed100;
    n->f0 = count;
    n->f4 = b;
    n->fc = 1;
    n->f8 = 1;
    n->f10 = -1;
    if (text)
        n->label.FUN_4edaf0(text, (int)x, (int)(count * h + x), (int)w, 0xff3f474a);
    FUN_4ed080(n);
    if (++count == 1)
        current = 0;
    return count - 1;
}
KEEP_METHOD(int, List_4ed9b0, FUN_4ed160, (const char *, int))
