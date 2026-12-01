#include "matching.h"

struct Buffer_430ac0
{
    char *buffer;
    int pos;
    int capacity;
    int length;

    Buffer_430ac0(char *buf, int size)
    {
        buffer = buf;
        capacity = size;
        length = 0;
        pos = 0;
    }
};

struct Writer_430ac0 : Buffer_430ac0
{
    virtual void write(const void *p, int size);

    char storage[0x518];

    __declspec(dllexport) Writer_430ac0();
};

// NONMATCHING: 3052 schedules the zero register before the capacity store (same as m5 FUN_490670)
Writer_430ac0::Writer_430ac0() : Buffer_430ac0(storage, 0x518)
{
}
