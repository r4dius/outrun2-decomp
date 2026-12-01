// Game functions from 0x4b99e0 upwards (fifty-second batch).
#include "matching.h"
#include <string.h>

struct Row_m3az
{
    char pad0[8];
    int f8;
};

struct List_m3az_4ed0d0
{
    int sel;

    Row_m3az *FUN_4ed0d0(int);
    void FUN_4f1ce0(int);
    void FUN_4ed360(int);
    void FUN_4ed390(int);
    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Text_m3az_48cbb0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    bool FUN_48cbb0();
};

struct Slot_m3az_830e00
{
    char pad0[0x2e];
    char locked;
    char pad2f[0xb8 - 0x2f];
};
extern Slot_m3az_830e00 g_830e00[];
extern int g_659940;
void FUN_492690(int, const char *, int, int);
const char *FUN_465eb0(int);

struct Screen_4e7ef0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int next;
    char pad8[0x34 - 8];
    char b34;
    char pad35[3];
    int f38;
    List_m3az_4ed0d0 list;
    char pad40[0x78 - 0x40];
    int f78;
    Text_m3az_48cbb0 text;

    int FUN_4e7ef0();
};

int Screen_4e7ef0::FUN_4e7ef0()
{
    text.v2();
    if (!text.FUN_48cbb0())
        return 0;
    if (b34)
    {
        b34 = 0;
        return f38;
    }
    if (!g_830e00[g_659940].locked)
    {
        if (list.FUN_4ed0d0(2)->f8)
        {
            if (list.sel == 2)
            {
                if (list.FUN_4ed0d0(1)->f8)
                {
                    list.FUN_4f1ce0(1);
                    list.FUN_4ed360(2);
                    goto input;
                }
                list.FUN_4f1ce0(0);
            }
            list.FUN_4ed360(2);
        }
    }
    else if (!list.FUN_4ed0d0(2)->f8)
        list.FUN_4ed390(2);
input:
    switch (v5(1))
    {
    case 0:
        switch (list.sel)
        {
        case 0:
            next = 0x15;
            f38 = 1;
            b34 = 1;
            return 0;
        case 1:
        {
            const char *msg = FUN_465eb0(0x46a);
            FUN_492690(0x16, msg, -1, 10);
        }
            next = 0x2e;
            return 4;
        }
        break;
    case 1:
        return 2;
    case 2:
        list.FUN_4ed250();
        f78 = list.sel;
        break;
    case 4:
        list.FUN_4ed2a0();
        f78 = list.sel;
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4e7ef0, FUN_4e7ef0, ())

struct Stream_m3az
{
    virtual void v0(void *, int);

    void FUN_491b60(void *, int, int);
    void FUN_491890();
};

struct Net_4f4d80
{
    char pad0[0x244];
    char f244[0x48];
    int f28c;
    char pad290[8];
    Stream_m3az stream;
    char *buf;
    int used;
    int size;
    int mark;
    char pad2ac[0x7c4 - 0x2ac];
    int values[9];
    int count;
    char data[0x68];
    char tag;
    char pad855[3];
    int extra;

    void FUN_4f4d80();
};

// NONMATCHING: byte local at slot offset 0 and add eax,-2 in the EXE
void Net_4f4d80::FUN_4f4d80()
{
    int w;
    char b[1];
    mark = used;
    while (count)
    {
        int v = values[count];
        if (v < 0x100)
        {
            b[0] = v;
            stream.v0(b, 1);
        }
        else
        {
            w = v;
            stream.v0(&w, 2);
        }
        count--;
    }
    w = used - sizeof(short);
    mark = 0;
    w = w > 0 ? w : 0;
    stream.v0(&w, 2);
    if (extra && extra + used + 1 <= size)
    {
        buf[used] = tag;
        used++;
        memcpy(buf + used, data, extra);
        used += extra;
        extra = 0;
    }
    stream.FUN_491b60(f244, 0, 0);
    stream.FUN_491890();
    f28c = 0;
}
KEEP_METHOD(void, Net_4f4d80, FUN_4f4d80, ())
