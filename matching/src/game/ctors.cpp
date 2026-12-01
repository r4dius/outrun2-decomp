// Constructors that call a base constructor and set the vtable.
#include "matching.h"

struct B_48f910
{
    B_48f910();
    virtual ~B_48f910();

    int f4;
    int f8;
    int fc;
    int f10;
};

struct C_490000 : B_48f910
{
    char b14;

    __declspec(dllexport) C_490000();
};

C_490000::C_490000()
{
    b14 = 0;
}

struct C_430ac0
{
    virtual ~C_430ac0();

    char *buffer;
    int pos;
    int capacity;
    int length;
    char storage[0x518];

    __declspec(dllexport) C_430ac0();
};

// NONMATCHING: the EXE stores the vtable after the members.
C_430ac0::C_430ac0()
{
    buffer = storage;
    capacity = 0x518;
    length = 0;
    pos = 0;
}

struct C_627c08
{
    virtual ~C_627c08()
    {
    }
};

void *matching_new_627c08()
{
    return new C_627c08;
}

struct Buffer_413a60
{
    int pad0;
    void *data;
    char pad8[8];
    char tail[4];

    void FUN_413a60();
};
void FUN_549a60(void *);

void Buffer_413a60::FUN_413a60()
{
    operator delete(data);
    data = 0;
    FUN_549a60(tail);
}
KEEP_METHOD(void, Buffer_413a60, FUN_413a60, ())
