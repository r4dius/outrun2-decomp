// Player profile record constructor.
#include "matching.h"


struct Name_433270
{
    short length;

    Name_433270()
    {
        length = 0;
    }
};

extern char g_627c48[];

struct Code_433270
{
    short value;

    Code_433270()
    {
        value = (short)0xa1ef;
    }
};

struct Slot_433270
{
    char pad0[0x28];
    short count;
    char pad2a[0x5e];

    Slot_433270()
    {
        count = 0;
    }
};

struct Writer_433270
{
    void *vtable;
    char *buffer;
    int pos;
    int capacity;
    int length;
    char storage[0x518];
};

struct Profile_433270
{
    Name_433270 name;
    char pad2[0x1e];
    Slot_433270 slots[4];
    char pad240[8];
    Code_433270 code;
    char pad24a[0x1a];
    Name_433270 tags[4];
    char pad26c[0x2c];
    Writer_433270 writer;
    char pad7c4[0x24];
    int extra;

    __declspec(dllexport) Profile_433270();
};

// NONMATCHING: the EXE stores the capacity before taking the buffer address
Profile_433270::Profile_433270()
{
    writer.capacity = 0x518;
    writer.buffer = writer.storage;
    writer.length = 0;
    writer.pos = 0;
    writer.vtable = g_627c48;
    extra = 0;
}
