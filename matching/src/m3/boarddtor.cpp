// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Lobby board destructor: member arrays torn down in reverse order.
#include "matching.h"

struct Row_m3bd
{
    char data[0x144c];
    ~Row_m3bd();
};

struct Sprite_m3bd
{
    char data[0xa0];
    ~Sprite_m3bd();
};

struct Text_m3bd
{
    char data[0x4b0];
    ~Text_m3bd();
};

struct Cell_m3bd
{
    char data[0x8c];
    ~Cell_m3bd();
};

struct Board_m3bd
{
    char pad0[0x30];
    Row_m3bd rows[15];
    Row_m3bd rows2[15];
    char pad26118[0x26120 - 0x26118];
    Sprite_m3bd cursor;
    Text_m3bd text;
    Cell_m3bd cells[15];

    __declspec(dllexport) ~Board_m3bd();
};

Board_m3bd::~Board_m3bd()
{
}

