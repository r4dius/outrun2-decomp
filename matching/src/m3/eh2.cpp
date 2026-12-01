// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screens and nodes from 0x4b99e0 upwards (exception handling, second file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Elem2_48e630
{
    Elem2_48e630();
    virtual ~Elem2_48e630();
    char pad[0x48c - 4];
};

struct Row_51c000
{
    Row_51c000();
    int f0;
    char pad[0x3c - 4];
};

struct Page_4e32a0
{
    Elem2_48e630 a;
    Elem2_48e630 b;
    char pad918[0x92c - 0x918];
    Row_51c000 rows[3];

    __declspec(dllexport) Page_4e32a0();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Page_4e32a0::Page_4e32a0()
{
}

struct Page_4e4330
{
    Elem2_48e630 a;
    Elem2_48e630 b;
    char pad918[0x92c - 0x918];
    Row_51c000 r0;
    Row_51c000 r1;
    Row_51c000 r2;

    __declspec(dllexport) Page_4e4330();
};

// NONMATCHING: the EXE loads the member address before storing the unwind state.
Page_4e4330::Page_4e4330()
{
}

struct State2_4ed950
{
    ~State2_4ed950();
    void FUN_4eda60();
    int f0;
    char pad[0x40 - 4];
};

struct Member2_48c490
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    ~Member2_48c490();
};

struct Scr2_5ce094 : Task_48f480
{
    int f34;
    int f38;
    State2_4ed950 state;
    Member2_48c490 m;

    virtual ~Scr2_5ce094();
};

Scr2_5ce094::~Scr2_5ce094()
{
    state.FUN_4eda60();
    m.v4();
}
