// flags: /O2 /Ob1 /Gy /arch:SSE
// Compiled without whole program optimisation: callers do not see the
// registers these functions leave untouched.

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

void Inner_48f8e0::FUN_48f8e0()
{
    value = 0;
    a4 = 0;
    a8 = -1;
}

struct Obj_48f900
{
    int pad;
    int a4;
    int a8;
    int ac;

    void FUN_48f900();
};

void Obj_48f900::FUN_48f900()
{
    a4 = 0;
    a8 = 0;
    ac = -1;
}

